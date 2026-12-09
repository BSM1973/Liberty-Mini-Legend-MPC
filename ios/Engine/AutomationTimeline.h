#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#ifndef ML_AUTOMATION_QUANTUM
#define ML_AUTOMATION_QUANTUM 16
#endif
namespace mlauto {
// Preallocated active index list; render-thread ownership only.
// Active addresses are kept in ascending order for deterministic updates.
class Timeline {
    struct Ramp {
        float from=0,to=0;
        uint32_t elapsed=0,duration=0;
        bool active=false;
    };
    std::vector<Ramp> ramps;
    std::vector<unsigned> indices;
    unsigned activeCount=0;
public:
    static constexpr uint32_t quantum=ML_AUTOMATION_QUANTUM;
    static_assert(quantum==1||quantum==4||quantum==8||quantum==16);
    explicit Timeline(unsigned count):ramps(count),indices(count){}
    bool active()const noexcept{return activeCount!=0;}
    void cancel(unsigned i) noexcept {
        if(i>=ramps.size()||!ramps[i].active)return;
        auto at=std::lower_bound(indices.begin(),indices.begin()+activeCount,i);
        std::move(at+1,indices.begin()+activeCount,at);
        --activeCount;ramps[i].active=false;
    }
    void clear() noexcept {
        for(unsigned j=0;j<activeCount;++j)ramps[indices[j]].active=false;
        activeCount=0;
    }
    bool start(unsigned i,float from,float to,uint32_t duration) noexcept {
        if(i>=ramps.size()||!std::isfinite(from)||!std::isfinite(to)||
           from<0||from>1||to<0||to>1||duration==0)return false;
        if(!ramps[i].active){
            auto at=std::lower_bound(indices.begin(),indices.begin()+activeCount,i);
            std::move_backward(at,indices.begin()+activeCount,indices.begin()+activeCount+1);
            *at=i;++activeCount;
        }
        ramps[i]={from,to,0,duration,true};
        return true;
    }
    unsigned next(unsigned limit)const noexcept {
        for(unsigned j=0;j<activeCount;++j){
            const auto& r=ramps[indices[j]];
            const auto tick=quantum-r.elapsed%quantum;
            limit=std::min(limit,std::min(tick,r.duration-r.elapsed));
        }
        return limit;
    }
    template<class Set> void advance(unsigned n,Set&& set) noexcept {
        unsigned kept=0;
        for(unsigned j=0;j<activeCount;++j){
            const unsigned i=indices[j];auto& r=ramps[i];
            r.elapsed+=std::min(n,r.duration-r.elapsed);
            if(r.elapsed==r.duration){
                set(i,r.to);r.active=false;
            }else{
                if(r.elapsed%quantum==0){
                    const double fraction=double(r.elapsed)/r.duration;
                    set(i,float(double(r.from)+(double(r.to)-r.from)*fraction));
                }
                indices[kept++]=i;
            }
        }
        activeCount=kept;
    }
};
}
