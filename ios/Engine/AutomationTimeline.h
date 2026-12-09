#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mlauto {
// All storage allocated during construction; use only on the render thread
// (or while rendering is stopped). Continuous normalized values only.
class Timeline {
    struct Ramp {
        float from=0,to=0;
        uint32_t elapsed=0,duration=0;
        bool active=false;
    };
    std::vector<Ramp> ramps;
    unsigned activeCount=0;
public:
    static constexpr uint32_t quantum=16;
    explicit Timeline(unsigned count):ramps(count){}
    bool active()const noexcept{return activeCount!=0;}
    void cancel(unsigned i) noexcept {
        if(i<ramps.size()&&ramps[i].active){ramps[i].active=false;--activeCount;}
    }
    void clear() noexcept {
        for(auto& r:ramps)r.active=false;
        activeCount=0;
    }
    bool start(unsigned i,float from,float to,uint32_t duration) noexcept {
        if(i>=ramps.size()||!std::isfinite(from)||!std::isfinite(to)||
           from<0||from>1||to<0||to>1||duration==0)return false;
        cancel(i);
        ramps[i]={from,to,0,duration,true};++activeCount;
        return true;
    }
    // Stop at the next ramp update or exact endpoint, even across callbacks.
    unsigned next(unsigned limit)const noexcept {
        for(const auto& r:ramps)if(r.active){
            const auto tick=quantum-r.elapsed%quantum;
            limit=std::min(limit,std::min(tick,r.duration-r.elapsed));
        }
        return limit;
    }
    template<class Set> void advance(unsigned n,Set&& set) noexcept {
        for(unsigned i=0;i<ramps.size();++i){
            auto& r=ramps[i];if(!r.active)continue;
            r.elapsed+=std::min(n,r.duration-r.elapsed);
            if(r.elapsed==r.duration){
                set(i,r.to);cancel(i);
            }else if(r.elapsed%quantum==0){
                const double fraction=double(r.elapsed)/r.duration;
                set(i,float(double(r.from)+(double(r.to)-r.from)*fraction));
            }
        }
    }
};
}
