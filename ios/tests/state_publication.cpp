#include "../Engine/StatePublication.h"
#include "../Engine/MiniLegendBridge.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
int main(){
    using namespace mlpreset;
    {
        const std::vector<unsigned> all{0,1,2},exposed{0,1};
        std::array<float,3> v{.2f,.3f,.4f};
        mlauto::ParameterMailbox m(3);Requests q(3);StatePublication p(3);
        auto read=[&](unsigned i){return v[i];};
        int base=-1;std::array<float,3> received{};
        auto consume=[&](int b,const float* x){base=b;assert(x);std::copy_n(x,3,received.begin());};
        assert(p.publish(0,all,exposed,read,m,q));
        assert(q.consume(consume)&&base==0&&received==v);
        assert(!p.publish(0,all,exposed,read,m,q)&&!q.waiting());
        assert(m.request(0,.8f));
        assert(!p.publish(0,all,exposed,read,m,q)&&m.get(0)==.8f);
        float manual=0;assert(m.consume(0,manual));v[0]=manual;
        assert(p.publish(0,all,exposed,read,m,q));
        assert(q.consume(consume)&&received==v&&m.get(0)==.8f);
        v[2]=.75f;assert(p.publish(0,all,exposed,read,m,q));
        assert(q.consume(consume)&&received==v);
        assert(p.publish(1,all,exposed,read,m,q));
        assert(q.consume(consume)&&base==1);
        p.invalidate();assert(p.publish(1,all,exposed,read,m,q));
        assert(q.consume(consume)&&received==v);
        // Latest complete state wins; intermediate updates may coalesce.
        for(int i=0;i<1000;++i){v[1]=float(i)/1000.f;p.publish(1,all,exposed,read,m,q);}
        assert(q.consume(consume)&&received==v);
    }
    std::puts("rate,buffer,mode,mean_us,p95_us,max_us,budget_us,overruns,publications");
    for(double rate:{44100.,48000.,96000.,192000.})for(int buffer:{32,64})for(int mode:{0,1}){
        auto* s=ml_create();assert(s&&ml_select_program(s,2)&&ml_prepare(s,rate,buffer));
        const unsigned n=unsigned(ml_parameter_count(s));
        std::vector<unsigned> persistent,exposed;
        for(unsigned i=0;i<n;++i){
            if(ml_parameter_persistent(s,int(i)))persistent.push_back(i);
            if(ml_parameter_automatable(s,int(i)))exposed.push_back(i);
        }
        assert(persistent.size()==451&&exposed.size()==424);
        mlauto::ParameterMailbox m(n);Requests q(n);StatePublication pub(n);
        std::vector<float> scratch(n);std::vector<double> times;times.reserve(1000);
        std::array<float,64> l{},r{};
        unsigned publications=0;double energy=0;
        for(int block=0;block<1100;++block){
            auto begin=std::chrono::steady_clock::now();
            m.drain([&](unsigned i,float v){assert(ml_set_normalized(s,int(i),v));});
            MLMidi on{0,0x90,48,100,3};
            assert(ml_render(s,l.data(),r.data(),buffer,block==0?&on:nullptr,block==0?1:0,nullptr));
            if(mode==0){
                for(unsigned i:exposed)m.publish(i,ml_get_normalized(s,int(i)));
                for(unsigned i:persistent)scratch[i]=ml_get_normalized(s,int(i));
                assert(q.submit(2,scratch.data()));++publications;
            }else if(pub.publish(2,persistent,exposed,[&](unsigned i){return ml_get_normalized(s,int(i));},m,q))++publications;
            auto end=std::chrono::steady_clock::now();
            if(block>=100)times.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
            if(block%100==0)q.consume([&](int base,const float* v){
                assert(base==2&&v);
                for(unsigned i:persistent)assert(v[i]==ml_get_normalized(s,int(i)));
            });
            for(int i=0;i<buffer;++i){assert(std::isfinite(l[i])&&std::isfinite(r[i]));energy+=double(l[i])*l[i];}
        }
        assert(energy>.001);
        assert(publications>0);
        std::sort(times.begin(),times.end());double sum=0,budget=buffer/rate*1e6;unsigned overruns=0;
        for(auto x:times){sum+=x;if(x>budget)++overruns;}
        std::printf("%.0f,%d,%s,%.3f,%.3f,%.3f,%.3f,%u,%u\n",rate,buffer,mode?"combined":"two-scan",sum/times.size(),times[949],times.back(),budget,overruns,publications);
        ml_destroy(s);
    }
    std::puts("PASS state publication: unchanged suppression, pending edits, internal changes, base changes, invalidate, latest state");
}
