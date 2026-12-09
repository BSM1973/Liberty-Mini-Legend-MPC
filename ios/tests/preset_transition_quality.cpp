#include "../Engine/MiniLegendBridge.h"
#include "../Engine/PresetTransition.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

struct Stats {
    double maxBoundary=0, maxRawBoundary=0, maxEnvelopeStep=0;
    double maxSignal=0, maxSlope=0, maxSwitchUs=0, maxBlockUs=0;
    unsigned overruns=0, maxMuteSamples=0, maxTransitionSamples=0;
};

int main(int argc,char** argv){
    assert(argc==2);
    const double ms=std::atof(argv[1]);
    assert(ms==2||ms==5||ms==10);
    std::puts("fade_ms,rate,buffer,transitions,max_boundary_jump,max_raw_boundary_jump,max_envelope_step,max_signal,max_signal_slope,max_switch_us,max_block_us,deadline_us,overruns,max_mute_samples,max_transition_samples");
    for(double rate:{44100.,48000.,96000.})for(int n:{32,64,128,256,512}){
        auto* s=ml_create();auto* ref=ml_create();
        assert(s&&ref&&ml_select_program(s,0)&&ml_prepare(s,rate,n));
        mlpreset::Transition fade;fade.prepare(rate,ms);
        const unsigned length=unsigned(std::max(1.,std::round(rate*ms*.001)));
        const double step=1./length,budget=n/rate*1e6;
        std::array<float,512> l{},r{},rawL{},rawR{};
        Stats stats;
        float previousL=0,previousR=0,previousRawL=0,previousRawR=0;
        unsigned mute=0;
        auto block=[&](bool down,const MLMidi* event=nullptr,bool boundary=false){
            auto begin=std::chrono::steady_clock::now();
            assert(ml_render(s,l.data(),r.data(),n,event,event?1:0,nullptr));
            std::copy_n(l.begin(),n,rawL.begin());std::copy_n(r.begin(),n,rawR.begin());
            const float previousGain=fade.gain();
            fade.process(l.data(),r.data(),n,down);
            auto end=std::chrono::steady_clock::now();
            const double us=std::chrono::duration<double,std::micro>(end-begin).count();
            stats.maxBlockUs=std::max(stats.maxBlockUs,us);
            if(us>budget)++stats.overruns;
            if(boundary){
                assert(previousL==0&&previousR==0&&previousGain==0);
                const double jump=std::max(std::abs(double(l[0])),std::abs(double(r[0])));
                const double raw=std::max(std::abs(double(rawL[0])),std::abs(double(rawR[0])));
                assert(jump<=raw*step+1e-6);
                stats.maxBoundary=std::max(stats.maxBoundary,jump);
                stats.maxRawBoundary=std::max(stats.maxRawBoundary,
                    std::max(std::abs(double(rawL[0])-previousRawL),std::abs(double(rawR[0])-previousRawR)));
            }
            double g=previousGain;
            for(int i=0;i<n;++i){
                assert(std::isfinite(l[i])&&std::isfinite(r[i]));
                double peak=std::max(std::abs(double(rawL[i])),std::abs(double(rawR[i])));
                stats.maxSignal=std::max(stats.maxSignal,peak);
                stats.maxSlope=std::max(stats.maxSlope,std::max(std::abs(double(l[i])-previousL),std::abs(double(r[i])-previousR)));
                double next=down?std::max(0.,g-step):std::min(1.,g+step);
                stats.maxEnvelopeStep=std::max(stats.maxEnvelopeStep,peak*std::abs(next-g));
                assert(std::abs(double(l[i])-double(rawL[i])*next)<(1e-5+peak*2e-5));
                assert(std::abs(double(r[i])-double(rawR[i])*next)<(1e-5+peak*2e-5));
                if(next<1e-6){++mute;stats.maxMuteSamples=std::max(stats.maxMuteSamples,mute);}else mute=0;
                g=next;previousL=l[i];previousR=r[i];previousRawL=rawL[i];previousRawR=rawR[i];
            }
        };
        MLMidi on{0,0x90,48,100,3};
        block(false,&on);
        for(int b=0;b<32;++b)block(false);
        constexpr int sequence[]={1,2,3,40,80,120,160,200,0};
        for(int target:sequence){
            unsigned samples=0;
            while(!fade.silent()){block(true);samples+=n;assert(samples<=length+unsigned(n)+2);}
            auto begin=std::chrono::steady_clock::now();
            assert(ml_select_program_live(s,target));
            auto end=std::chrono::steady_clock::now();
            stats.maxSwitchUs=std::max(stats.maxSwitchUs,std::chrono::duration<double,std::micro>(end-begin).count());
            assert(ml_select_program(ref,target));
            for(int p=0;p<ml_parameter_count(s);++p)if(ml_parameter_automatable(s,p))
                assert(std::abs(ml_get_normalized(s,p)-ml_get_normalized(ref,p))<1e-6);
            bool first=true;
            while(fade.gain()<1.f){block(false,nullptr,first);first=false;samples+=n;assert(samples<=2*(length+unsigned(n)+2));}
            stats.maxTransitionSamples=std::max(stats.maxTransitionSamples,samples);
            for(int b=0;b<8;++b)block(false);
        }
        assert(stats.maxSignal>0&&stats.maxMuteSamples<=unsigned(n)+2);
        std::printf("%.0f,%.0f,%d,%zu,%.9f,%.9f,%.9f,%.9f,%.9f,%.3f,%.3f,%.3f,%u,%u,%u\n",
            ms,rate,n,sizeof(sequence)/sizeof(sequence[0]),stats.maxBoundary,stats.maxRawBoundary,
            stats.maxEnvelopeStep,stats.maxSignal,stats.maxSlope,stats.maxSwitchUs,stats.maxBlockUs,budget,
            stats.overruns,stats.maxMuteSamples,stats.maxTransitionSamples);
        ml_destroy(s);ml_destroy(ref);
    }
}
