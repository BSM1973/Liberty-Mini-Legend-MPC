#pragma once
#include <array>
#include <atomic>
#include <vector>
#include <algorithm>
namespace mlpreset {
// Single serialized control producer, single render consumer. Three
// preallocated slots: producer, pending latest request, audio-owned request.
// An atomic exchange transfers exclusive ownership, without a render lock.
class Requests {
    struct Slot {
        std::atomic<bool> used{false};
        int base=-1;
        bool custom=false;
        std::vector<float> values;
    };
    std::array<Slot,3> slots;
    std::atomic<int> pending{-1};
    unsigned size;
    static_assert(std::atomic<int>::is_always_lock_free);
    static_assert(std::atomic<bool>::is_always_lock_free);
public:
    explicit Requests(unsigned n):size(n){for(auto& s:slots)s.values.resize(n);}
    bool submit(int base,const float* values=nullptr) noexcept {
        if(base<0)return false;
        int index=-1;
        for(int i=0;i<3;++i){
            bool free=false;
            if(slots[i].used.compare_exchange_strong(free,true,std::memory_order_acq_rel)){index=i;break;}
        }
        if(index<0)return false;
        auto& s=slots[index];s.base=base;s.custom=values!=nullptr;
        if(values)std::copy_n(values,size,s.values.begin());
        const int old=pending.exchange(index,std::memory_order_acq_rel);
        if(old>=0)slots[old].used.store(false,std::memory_order_release);
        return true;
    }
    bool waiting()const noexcept{return pending.load(std::memory_order_acquire)>=0;}
    template<class Apply> bool consume(Apply&& apply) noexcept {
        const int index=pending.exchange(-1,std::memory_order_acq_rel);
        if(index<0)return false;
        auto& s=slots[index];apply(s.base,s.custom?s.values.data():nullptr);
        s.used.store(false,std::memory_order_release);return true;
    }
    void discard()noexcept{consume([](int,const float*){});}
};
}
