#include "../Engine/AutomationTimeline.h"
#include "../Engine/MiniLegendBridge.h"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <random>
#include <algorithm>

int main(){
    using mlauto::Timeline;
    constexpr unsigned count=384;
    std::mt19937 rng(12345);
    Timeline timeline(count);
    std::array<float,count> values{},from{},to{};
    std::array<unsigned,count> elapsed{},duration{};
    auto put=[&](unsigned i,float v){values[i]=v;};
    // Independent full-scan oracle: start, cancel, replace and overlap.
    for(unsigned iteration=0;iteration<20000;++iteration){
        unsigned i=rng()%count;
        if(iteration%29==0){timeline.clear();duration.fill(0);}
        if(iteration%5==0){timeline.cancel(i);duration[i]=0;}
        else {
            const float target=float(rng()%1001)/1000.f;
            const unsigned d=1+rng()%300;
            assert(timeline.start(i,values[i],target,d));
            from[i]=values[i];to[i]=target;elapsed[i]=0;duration[i]=d;
        }
        unsigned limit=1+rng()%64;
        unsigned expected=limit;
        for(unsigned k=0;k<count;++k)if(duration[k])
            expected=std::min(expected,std::min(Timeline::quantum-elapsed[k]%Timeline::quantum,duration[k]-elapsed[k]));
        const unsigned n=timeline.next(limit);assert(n==expected&&n>0);
        timeline.advance(n,put);
        bool any=false;
        for(unsigned k=0;k<count;++k)if(duration[k]){
            elapsed[k]+=n;
            unsigned sample=elapsed[k]==duration[k]?elapsed[k]:elapsed[k]/Timeline::quantum*Timeline::quantum;
            const float reference=float(double(from[k])+(double(to[k])-from[k])*double(sample)/duration[k]);
            assert(std::abs(values[k]-reference)<1e-6);
            if(elapsed[k]==duration[k])duration[k]=0;else any=true;
        }
        assert(timeline.active()==any);
    }
    std::puts("quantum,rate,buffer,ramps,mean_us,p95_us,max_us,budget_us,overruns,max_normalized_error_bound");
    for(double rate:{44100.,48000.,96000.})for(int buffer:{32,64,128,256,512})for(int ramps:{1,8,32}){
        auto* s=ml_create();assert(s&&ml_select_program(s,0)&&ml_prepare(s,rate,buffer));
        std::vector<int> addresses;
        for(int i=0;i<ml_parameter_count(s);++i)if(ml_parameter_continuous(s,i)&&
            (std::strncmp(ml_parameter_id(s,i),"lfo",3)==0||std::strncmp(ml_parameter_id(s,i),"env",3)==0||
             std::strncmp(ml_parameter_id(s,i),"matrix",6)==0))addresses.push_back(i);
        assert(addresses.size()>=unsigned(ramps));
        Timeline t(unsigned(ml_parameter_count(s)));
        std::array<float,512> l{},r{};
        std::vector<double> timings;timings.reserve(160);
        const unsigned duration=unsigned(buffer*180+3);
        for(int j=0;j<ramps;++j){
            const int a=addresses[j];const float v=ml_get_normalized(s,a);
            assert(t.start(unsigned(a),v,v>.5f?.2f:.8f,duration));
        }
        double energy=0;
        for(int b=0;b<180;++b){
            auto begin=std::chrono::steady_clock::now();
            unsigned pos=0;
            while(pos<unsigned(buffer)){
                unsigned n=t.next(unsigned(buffer)-pos);
                MLMidi on{0,0x90,48,100,3};
                const bool first=b==0&&pos==0;
                assert(ml_render(s,l.data()+pos,r.data()+pos,int(n),first?&on:nullptr,first?1:0,nullptr));
                t.advance(n,[&](unsigned i,float v){assert(ml_set_normalized(s,int(i),v));});
                pos+=n;
            }
            auto end=std::chrono::steady_clock::now();
            if(b>=20)timings.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
            for(int i=0;i<buffer;++i){assert(std::isfinite(l[i])&&std::isfinite(r[i]));energy+=double(l[i])*l[i];}
        }
        assert(energy>.001);
        std::sort(timings.begin(),timings.end());
        double sum=0,budget=buffer/rate*1e6;unsigned overruns=0;
        for(double v:timings){sum+=v;if(v>budget)++overruns;}
        // Hosted runner timings are recorded, not used as hardware realtime certification.
        std::printf("%u,%.0f,%d,%d,%.3f,%.3f,%.3f,%.3f,%u,%.9f\n",Timeline::quantum,rate,buffer,ramps,
            sum/timings.size(),timings[151],timings.back(),budget,overruns,double(Timeline::quantum-1)/duration);
        ml_destroy(s);
    }
}
