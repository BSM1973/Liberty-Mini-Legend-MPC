#include "../Engine/ParameterMailbox.h"
#include "../Engine/AutomationTimeline.h"
#include <cassert>
#include <thread>
#include <array>
#include <cstdio>
int main(){
    using namespace mlauto;
    ParameterMailbox m(384);Timeline t(384);
    m.initialize(0,.2f);assert(m.get(0)==.2f);
    assert(!m.request(384,.5f)&&!m.request(0,NAN)&&!m.request(0,2));
    assert(t.start(0,.2f,1,100));
    assert(m.request(0,.4f));m.publish(0,.8f);assert(m.get(0)==.4f);
    unsigned count=0;
    m.drain([&](unsigned i,float v){assert(i==0&&v==.4f);t.cancel(i);++count;});
    assert(count==1&&!t.active());m.drain([&](unsigned,float){assert(false);});
    m.publish(0,.7f);assert(m.get(0)==.7f);
    std::atomic<bool> done{false};
    std::thread producer([&]{
        for(unsigned j=0;j<100000;++j)assert(m.request(j%384,float(j%101)/100));
        for(unsigned i=0;i<384;++i)assert(m.request(i,.625f));
        done.store(true,std::memory_order_release);
    });
    std::array<float,384> applied{};
    auto apply=[&](unsigned i,float v){assert(v>=0&&v<=1);applied[i]=v;};
    while(!done.load(std::memory_order_acquire)){m.drain(apply);for(unsigned i=0;i<384;++i)m.publish(i,applied[i]);}
    producer.join();m.drain(apply);
    for(unsigned i=0;i<384;++i){assert(applied[i]==.625f);m.publish(i,applied[i]);assert(m.get(i)==.625f);}
    std::puts("PASS parameter mailbox: last-write wins, cancellation, concurrent stress");
}
