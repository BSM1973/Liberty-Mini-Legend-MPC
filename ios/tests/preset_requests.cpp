#include "../Engine/PresetRequests.h"
#include <cassert>
#include <atomic>
#include <thread>
#include <array>
#include <cstdio>
int main(){
    constexpr unsigned count=384;
    mlpreset::Requests q(count);
    std::array<float,count> values{};
    values.fill(.25f);assert(q.submit(2,values.data()));
    values.fill(.75f);assert(q.submit(3,values.data()));
    assert(q.waiting());
    assert(q.consume([&](int base,const float* v){assert(base==3&&v);for(unsigned i=0;i<count;++i)assert(v[i]==.75f);}));
    assert(!q.waiting());
    assert(q.submit(5));assert(q.consume([](int b,const float* v){assert(b==5&&!v);}));
    std::atomic<bool> done{false};
    std::thread producer([&]{
        for(int i=0;i<100000;++i){values.fill(float(i%101)/100.f);assert(q.submit(i,values.data()));}
        values.fill(.625f);assert(q.submit(100000,values.data()));
        done.store(true,std::memory_order_release);
    });
    int last=-1;
    auto consume=[&](int b,const float* v){
        assert(b>last&&v);last=b;
        const float expect=b==100000?.625f:float(b%101)/100.f;
        for(unsigned i=0;i<count;++i)assert(v[i]==expect);
    };
    while(!done.load(std::memory_order_acquire))q.consume(consume);
    producer.join();q.consume(consume);
    assert(last==100000&&!q.waiting());
    std::puts("PASS 100000 snapshot requests: exclusive ownership, latest wins, no torn batch");
}
