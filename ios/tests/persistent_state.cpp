#include "../Engine/MiniLegendBridge.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>
int main(){
    auto* a=ml_create();auto* b=ml_create();
    assert(a&&b&&ml_select_program(a,2)&&ml_select_program(b,2));
    std::vector<float> values(ml_parameter_count(a),-1.f);
    std::set<std::string> internal;
    unsigned exposed=0;
    for(int i=0;i<ml_parameter_count(a);++i){
        const std::string id=ml_parameter_id(a,i);
        if(!ml_parameter_persistent(a,i))continue;
        if(ml_parameter_automatable(a,i))++exposed;
        else {internal.insert(id);assert(ml_set_normalized(a,i,.75f));}
        values[i]=ml_get_normalized(a,i);
        assert(std::isfinite(values[i])&&values[i]>=0&&values[i]<=1);
    }
    assert(exposed>300&&internal.count("analogage")&&internal.count("vcoengine")&&internal.count("outputtrim"));
    assert(!internal.count("meterpeak")&&!internal.count("presetload")&&!internal.count("arpcurrent"));
    for(int i=0;i<ml_parameter_count(b);++i)if(values[i]>=0)assert(ml_set_normalized(b,i,values[i]));
    for(int i=0;i<ml_parameter_count(b);++i)if(values[i]>=0)assert(std::abs(ml_get_normalized(b,i)-values[i])<1e-6);
    assert(ml_prepare(b,48000,128));
    for(int i=0;i<ml_parameter_count(b);++i)if(values[i]>=0)assert(std::abs(ml_get_normalized(b,i)-values[i])<1e-6);
    std::printf("PASS persistent state: %u exposed + %zu internal parameters\n",exposed,internal.size());
    ml_destroy(a);ml_destroy(b);
}
