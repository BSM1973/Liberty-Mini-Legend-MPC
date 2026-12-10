#include "../Engine/MiniLegendBridge.h"
#include "../Engine/AutomationTimeline.h"
#include "../Engine/ParameterMailbox.h"
#include "../Engine/PresetRequests.h"
#include "../Engine/PresetTransition.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

struct Voice {
    MLInstrument* s=ml_create();
    int volume=-1,cut=-1,age=-1,arp=-1;
    std::array<float,512> l{},r{};
    mlauto::Timeline timeline{unsigned(ml_parameter_count(s))};
    mlauto::ParameterMailbox mailbox{unsigned(ml_parameter_count(s))};
    mlpreset::Requests requests{unsigned(ml_parameter_count(s))};
    mlpreset::Transition fade;
    int base=0;
    explicit Voice(int index,double rate,int n){
        assert(s);
        for(int p=0;p<ml_parameter_count(s);++p){
            const char* id=ml_parameter_id(s,p);
            if(!std::strcmp(id,"volume"))volume=p;
            if(!std::strcmp(id,"cut"))cut=p;
            if(!std::strcmp(id,"analogage"))age=p;
            if(!std::strcmp(id,"arpon"))arp=p;
        }
        assert(volume>=0&&cut>=0&&age>=0&&arp>=0);
        base=index*7%201;
        assert(ml_select_program(s,base)&&ml_prepare(s,rate,n));
        assert(ml_set_normalized(s,arp,0));
        assert(ml_set_normalized(s,age,float(index+1)/20.f));
        assert(ml_set_normalized(s,volume,.65f+float(index%4)*.08f));
        mailbox.initialize(unsigned(cut),ml_get_normalized(s,cut));
        fade.prepare(rate);
    }
    ~Voice(){ml_destroy(s);}
    void block(int index,int b,int n,double rate){
        if(b==24+index)assert(mailbox.request(unsigned(cut),.1f+float(index%8)*.1f));
        if(b==48+index)assert(timeline.start(unsigned(volume),ml_get_normalized(s,volume),.4f+float(index%5)*.1f,unsigned(n*3+7)));
        if(b==80+index)assert(requests.submit((base+17)%201));
        if(fade.silent())requests.consume([&](int p,const float*){
            assert(ml_select_program_live(s,p));base=p;timeline.clear();
            assert(ml_set_normalized(s,arp,0));
        });
        mailbox.drain([&](unsigned p,float v){timeline.cancel(p);assert(ml_set_normalized(s,int(p),v));});
        const MLMidi on{0,0x90,uint8_t(36+index),uint8_t(90+index),3};
        const MLMidi off{0,0x80,uint8_t(36+index),0,3};
        const MLMidi* event=b==0?&on:b==152?&off:nullptr;
        for(int offset=0;offset<n;){
            const int len=timeline.active()?int(timeline.next(unsigned(n-offset))):n-offset;
            MLTransport tr{120.,double(b*n+offset)/rate*2.,1,1,1,1};
            const MLMidi* m=offset==0?event:nullptr;
            assert(ml_render(s,l.data()+offset,r.data()+offset,len,m,m?1:0,&tr));
            timeline.advance(unsigned(len),[&](unsigned p,float v){assert(ml_set_normalized(s,int(p),v));});
            offset+=len;
        }
        fade.process(l.data(),r.data(),n,requests.waiting());
    }
};
int main(int argc,char** argv){
    assert(argc==2);
    const int count=std::atoi(argv[1]);
    assert(count==2||count==4||count==8||count==16);
    std::puts("instances,rate,buffer,blocks,p95_us,max_us,budget_us,overruns,max_error");
    for(double rate:{44100.,48000.,96000.})for(int n:{32,64,128,256,512}){
        constexpr int blocks=192;
        // Render references individually, before concurrent instance creation.
        // Store stereo outputs for deterministic cross-instance comparison.
        std::vector<std::vector<float>> reference(count);
        std::vector<std::vector<float>> expected(count);
        for(int i=0;i<count;++i){
            Voice v(i,rate,n);
            reference[i].reserve(blocks*n*2);
            for(int b=0;b<blocks;++b){
                v.block(i,b,n,rate);
                reference[i].insert(reference[i].end(),v.l.begin(),v.l.begin()+n);
                reference[i].insert(reference[i].end(),v.r.begin(),v.r.begin()+n);
            }
            for(int p=0;p<ml_parameter_count(v.s);++p)if(ml_parameter_persistent(v.s,p))expected[i].push_back(ml_get_normalized(v.s,p));
        }
        std::vector<std::unique_ptr<Voice>> live;
        for(int i=0;i<count;++i)live.emplace_back(new Voice(i,rate,n));
        std::vector<double> times;
        double maxError=0;unsigned overruns=0;
        const double budget=n/rate*1e6;
        // Serial host processing: all instances live, same host deadline.
        for(int b=0;b<blocks;++b){
            auto begin=std::chrono::steady_clock::now();
            for(int i=0;i<count;++i)live[i]->block(i,b,n,rate);
            auto end=std::chrono::steady_clock::now();
            const double us=std::chrono::duration<double,std::micro>(end-begin).count();
            if(b>=16){times.push_back(us);if(us>budget)++overruns;}
            for(int i=0;i<count;++i)for(int j=0;j<n;++j){
                const auto& v=*live[i];
                assert(std::isfinite(v.l[j])&&std::isfinite(v.r[j]));
                maxError=std::max(maxError,std::abs(double(v.l[j])-reference[i][(b*2)*n+j]));
                maxError=std::max(maxError,std::abs(double(v.r[j])-reference[i][(b*2+1)*n+j]));
            }
        }
        assert(maxError<1e-5);
        for(int i=0;i<count;++i){
            int k=0;
            for(int p=0;p<ml_parameter_count(live[i]->s);++p)if(ml_parameter_persistent(live[i]->s,p))
                assert(std::abs(ml_get_normalized(live[i]->s,p)-expected[i][k++])<1e-6);
            assert(k==int(expected[i].size()));
        }
        // Separate thread per instance, only DSP-local processing. Verify
        // same deterministic output for concurrent renders as well.
        live.clear();
        for(int i=0;i<count;++i)live.emplace_back(new Voice(i,rate,n));
        std::vector<std::thread> workers;
        std::vector<double> errors(count,0);
        for(int i=0;i<count;++i)workers.emplace_back([&,i]{
            auto& v=*live[i];
            for(int b=0;b<blocks;++b){
                v.block(i,b,n,rate);
                for(int j=0;j<n;++j){
                    assert(std::isfinite(v.l[j])&&std::isfinite(v.r[j]));
                    errors[i]=std::max(errors[i],std::abs(double(v.l[j])-reference[i][(b*2)*n+j]));
                    errors[i]=std::max(errors[i],std::abs(double(v.r[j])-reference[i][(b*2+1)*n+j]));
                }
            }
        });
        for(auto& w:workers)w.join();
        for(double e:errors)maxError=std::max(maxError,e);
        assert(maxError<1e-5);
        std::sort(times.begin(),times.end());
        std::printf("%d,%.0f,%d,%d,%.3f,%.3f,%.3f,%u,%.9f\n",count,rate,n,blocks,times[size_t(.95*(times.size()-1))],times.back(),budget,overruns,maxError);
    }
}
