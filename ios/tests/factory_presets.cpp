#include "../Engine/MiniLegendBridge.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <array>
#include <set>
#include <string>
#include <vector>
int main(){
    auto* s=ml_create();assert(s&&ml_program_count(s)==201&&ml_prepare(s,44100,512));
    assert(!ml_select_program(s,-1)&&!ml_select_program(s,201));
    std::set<std::string> names;
    std::set<std::vector<float>> signatures;
    std::array<float,512> l{},r{};
    for(int i=0;i<201;++i){
        const char* name=ml_program_name(s,i);assert(name&&*name&&names.insert(name).second);
        assert(ml_select_program(s,i));
        std::vector<float> signature;
        for(int p=0;p<ml_parameter_count(s);++p)if(ml_parameter_automatable(s,p)){
            const float v=ml_get_normalized(s,p);assert(std::isfinite(v)&&v>=0&&v<=1);
            signature.push_back(v);
        }
        assert(signatures.insert(signature).second);
        MLMidi on{0,0x90,48,100,3};double energy=0;
        for(int b=0;b<96;++b){
            assert(ml_render(s,l.data(),r.data(),512,b==0?&on:nullptr,b==0?1:0,nullptr));
            for(int j=0;j<512;++j){assert(std::isfinite(l[j])&&std::isfinite(r[j]));energy+=double(l[j])*l[j]+double(r[j])*r[j];}
        }
        assert(energy>1e-8);
        std::printf("PASS preset %d / %s / energy %.8f\n",i,name,energy);
    }
    assert(names.size()==201&&signatures.size()==201);
    ml_destroy(s);
}
