#include "../Engine/MiniLegendBridge.h"
#include "../Engine/PresetTransition.h"
#include <cassert>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

int main(){
    for(double rate:{44100.,48000.,96000.})for(int n:{32,64,128,256,512}){
        auto* s=ml_create();auto* ref=ml_create();
        assert(s&&ref&&ml_select_program(s,0)&&ml_prepare(s,rate,n));
        mlpreset::Transition fade;fade.prepare(rate);
        std::array<float,512> l{},r{};
        MLMidi on{0,0x90,48,100,3};
        double energy=0;
        for(int b=0;b<32;++b){
            assert(ml_render(s,l.data(),r.data(),n,b==0?&on:nullptr,b==0?1:0,nullptr));
            for(int i=0;i<n;++i)energy+=double(l[i])*l[i];
        }
        assert(energy>1e-8);
        int blocks=0;
        while(!fade.silent()){
            assert(ml_render(s,l.data(),r.data(),n,nullptr,0,nullptr));
            fade.process(l.data(),r.data(),n,true);
            assert(++blocks<100);
        }
        assert(l[n-1]==0&&r[n-1]==0);
        assert(ml_select_program_live(s,2)&&ml_select_program(ref,2));
        for(int p=0;p<ml_parameter_count(s);++p)if(ml_parameter_automatable(s,p))
            assert(std::abs(ml_get_normalized(s,p)-ml_get_normalized(ref,p))<1e-6);
        blocks=0;energy=0;
        while(fade.gain()<1.f||blocks<32){
            assert(ml_render(s,l.data(),r.data(),n,nullptr,0,nullptr));
            fade.process(l.data(),r.data(),n,false);
            for(int i=0;i<n;++i){assert(std::isfinite(l[i])&&std::isfinite(r[i]));energy+=double(l[i])*l[i];}
            assert(++blocks<100);
        }
        assert(energy>1e-8); // held note survives the program update
        assert(!ml_select_program_live(s,-1)&&!ml_select_program_live(s,201));
        ml_destroy(s);ml_destroy(ref);
        std::printf("PASS live program %.0f Hz / %d frames\n",rate,n);
    }
}
