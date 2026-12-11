#include "../Engine/MiniLegendBridge.h"
#include "../Engine/AutomationTimeline.h"
#include "../Engine/StatePublication.h"
#include "../Engine/PresetTransition.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

int main(){
    std::puts("rate,buffer,seconds,frames,blocks,presets,ramps,snapshots,p95_us,max_us,budget_us,overruns,peak,energy");
    for(double rate:{44100.,48000.,96000.,192000.})for(int buffer:{32,64}){
        auto* s=ml_create();assert(s&&ml_select_program(s,0)&&ml_prepare(s,rate,buffer));
        const auto count=unsigned(ml_parameter_count(s));
        std::vector<unsigned> persistent,exposed;
        int cut=-1,volume=-1,age=-1,arp=-1;
        for(unsigned i=0;i<count;++i){
            if(ml_parameter_persistent(s,int(i)))persistent.push_back(i);
            if(ml_parameter_automatable(s,int(i)))exposed.push_back(i);
            const char* id=ml_parameter_id(s,int(i));
            if(!std::strcmp(id,"cut"))cut=int(i);
            if(!std::strcmp(id,"volume"))volume=int(i);
            if(!std::strcmp(id,"analogage"))age=int(i);
            if(!std::strcmp(id,"arpon"))arp=int(i);
        }
        assert(cut>=0&&volume>=0&&age>=0&&arp>=0);
        assert(persistent.size()==451&&exposed.size()==424);
        mlauto::ParameterMailbox mailbox(count);mlauto::Timeline automation(count);
        mlpreset::Requests requests(count),publications(count);
        mlpreset::StatePublication publication(count);
        mlpreset::Transition fade;fade.prepare(rate,5);
        std::vector<float> custom(count,-1.f),last(count,0.f);
        std::array<float,64> l{},r{};
        std::vector<double> timings;
        const int64_t total=int64_t(rate)*60;
        const int64_t blocks=(total+buffer-1)/buffer;
        timings.reserve(size_t(blocks));
        int base=0,lastBase=-1,previousSecond=-1,held=-1;
        unsigned changes=0,ramps=0,snapshots=0,overruns=0;
        double energy=0,peak=0;
        const double budget=double(buffer)/rate*1e6;
        auto publish=[&](){
            publication.publish(base,persistent,exposed,
                [&](unsigned i){return ml_get_normalized(s,int(i));},mailbox,publications);
        };
        auto consume=[&](){
            if(publications.consume([&](int b,const float* v){
                assert(v);lastBase=b;
                std::copy_n(v,count,last.begin());
                ++snapshots;
            })){}
            assert(lastBase==base);
            for(unsigned i:persistent)assert(last[i]==ml_get_normalized(s,int(i)));
        };
        assert(ml_set_normalized(s,arp,0));
        for(unsigned i:exposed)mailbox.initialize(i,ml_get_normalized(s,int(i)));
        publish();consume();
        for(int64_t block=0,frame=0;frame<total;++block){
            int n=int(std::min<int64_t>(buffer,total-frame));
            const int second=int(double(frame)/rate);
            std::array<MLMidi,2> midi{};int midiCount=0;
            if(second!=previousSecond){
                if(held>=0)midi[midiCount++]={0,0x80,uint8_t(held),0,3};
                held=36+(second*7)%36;
                midi[midiCount++]={0,0x90,uint8_t(held),uint8_t(80+second%40),3};
                if(second%4==0&&second>0){
                    const int next=(second*13)%201;
                    if(second%8==0){
                        std::fill(custom.begin(),custom.end(),-1.f);
                        custom[unsigned(age)]=float(second%11)/10.f;
                        custom[unsigned(volume)]=.8f;
                        assert(requests.submit(next,custom.data()));
                    }else assert(requests.submit(next));
                }
                assert(mailbox.request(unsigned(volume),.65f+.03f*float(second%6)));
                assert(automation.start(unsigned(cut),ml_get_normalized(s,cut),
                    second%2?.2f:.8f,unsigned(rate*.1)));
                ++ramps;previousSecond=second;
            }
            const auto start=std::chrono::steady_clock::now();
            if(fade.silent())requests.consume([&](int p,const float* values){
                assert(ml_select_program_live(s,p));base=p;++changes;automation.clear();
                if(values)for(unsigned i:persistent)if(values[i]>=0)assert(ml_set_normalized(s,int(i),values[i]));
                assert(ml_set_normalized(s,arp,0));
                for(unsigned i:exposed)mailbox.publish(i,ml_get_normalized(s,int(i)));
            });
            mailbox.drain([&](unsigned i,float v){automation.cancel(i);assert(ml_set_normalized(s,int(i),v));});
            for(int offset=0;offset<n;){
                const int size=automation.active()?int(automation.next(unsigned(n-offset))):n-offset;
                MLTransport transport{120.,double(frame+offset)/rate*2.,1,1,1,1};
                assert(ml_render(s,l.data()+offset,r.data()+offset,size,
                    offset==0&&midiCount?midi.data():nullptr,offset==0?midiCount:0,&transport));
                automation.advance(unsigned(size),[&](unsigned i,float v){assert(ml_set_normalized(s,int(i),v));});
                offset+=size;
            }
            fade.process(l.data(),r.data(),n,requests.waiting());
            publish();
            const auto stop=std::chrono::steady_clock::now();
            const double us=std::chrono::duration<double,std::micro>(stop-start).count();
            if(n==buffer){timings.push_back(us);if(us>budget)++overruns;}
            if(block%257==0)consume();
            for(int i=0;i<n;++i){
                assert(std::isfinite(l[i])&&std::isfinite(r[i]));
                peak=std::max(peak,std::max(std::abs(double(l[i])),std::abs(double(r[i]))));
                energy+=double(l[i])*l[i]+double(r[i])*r[i];
            }
            frame+=n;
        }
        consume();
        assert(changes==14&&ramps==60&&snapshots>0&&energy>.001&&std::isfinite(energy));
        assert(!requests.waiting());
        std::sort(timings.begin(),timings.end());
        std::printf("%.0f,%d,60,%lld,%lld,%u,%u,%u,%.3f,%.3f,%.3f,%u,%.9f,%.9f\n",
            rate,buffer,(long long)total,(long long)blocks,changes,ramps,snapshots,
            timings[size_t(.95*(timings.size()-1))],timings.back(),budget,overruns,peak,energy);
        ml_destroy(s);
    }
    std::puts("PASS final endurance: eight configurations, 480 seconds of rendered audio, coherent state, finite stereo output");
}
