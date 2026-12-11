#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <memory>
namespace mlauto {
// One atomic word per parameter. Control threads publish the most recent
// manual value; only the audio thread mutates DSP parameters. No retry loop
// on the audio thread. Pending writes cannot be overwritten by snapshots.
class ParameterMailbox {
    static constexpr uint64_t dirty=uint64_t(1)<<32;
    static_assert(std::atomic<uint64_t>::is_always_lock_free);
    unsigned count;
    std::unique_ptr<std::atomic<uint64_t>[]> slots;
    static uint64_t bits(float v) noexcept {uint32_t x;std::memcpy(&x,&v,4);return x;}
    static float value(uint64_t x) noexcept {uint32_t b=uint32_t(x);float v;std::memcpy(&v,&b,4);return v;}
public:
    explicit ParameterMailbox(unsigned n):count(n),slots(new std::atomic<uint64_t>[n]){
        for(unsigned i=0;i<n;++i)slots[i].store(0,std::memory_order_relaxed);
    }
    void initialize(unsigned i,float v) noexcept {if(i<count)slots[i].store(bits(v),std::memory_order_relaxed);}
    bool request(unsigned i,float v) noexcept {
        if(i>=count||!std::isfinite(v)||v<0||v>1)return false;
        slots[i].store(bits(v)|dirty,std::memory_order_release);return true;
    }
    float get(unsigned i)const noexcept {return i<count?value(slots[i].load(std::memory_order_acquire)):0;}
    bool consume(unsigned i,float& v) noexcept {
        if(i>=count)return false;
        auto old=slots[i].load(std::memory_order_acquire);
        if(!(old&dirty))return false;
        if(!slots[i].compare_exchange_strong(old,old&~dirty,std::memory_order_acq_rel))return false;
        v=value(old);return true;
    }
    void publish(unsigned i,float v) noexcept {
        if(i>=count)return;
        auto old=slots[i].load(std::memory_order_acquire);
        const auto next=bits(v);
        // An identical clean value needs no cache-line-invalidating RMW.
        // A concurrent request still wins: changed values use the same CAS.
        if(!(old&dirty)&&old!=next)slots[i].compare_exchange_strong(old,next,std::memory_order_acq_rel);
    }
    template<class Apply> void drain(Apply&& apply) noexcept {
        for(unsigned i=0;i<count;++i){float v;if(consume(i,v))apply(i,v);}
    }
};
}
