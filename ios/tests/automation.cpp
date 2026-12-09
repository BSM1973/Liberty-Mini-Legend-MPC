#include "../Engine/AutomationTimeline.h"
#include "../Engine/MiniLegendBridge.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

static int param(MLInstrument* s,const char* id){
    for(int i=0;i<ml_parameter_count(s);++i)
        if(std::strcmp(ml_parameter_id(s,i),id)==0)return i;
    return -1;
}
int main(){
    using mlauto::Timeline;
    for(int buffer:{32,64,128,256,512}){
        Timeline t(3);
        std::array<float,3> values{.2f,.9f,.4f};
        auto set=[&](unsigned i,float v){values[i]=v;};
        assert(!t.start(3,0,1,1)&&!t.start(0,0,NAN,1)&&!t.start(0,0,1,0));
        assert(t.start(0,.2f,.8f,101)&&t.start(1,.9f,.1f,47));
        unsigned pos=0;
        while(pos<160){
            const unsigned n=t.next(std::min(unsigned(buffer)-pos%buffer,160-pos));
            assert(n>0);t.advance(n,set);pos+=n;
            unsigned a=pos>=101?101:pos/Timeline::quantum*Timeline::quantum;
            unsigned b=pos>=47?47:pos/Timeline::quantum*Timeline::quantum;
            assert(std::abs(values[0]-(.2+.6*a/101.))<1e-6);
            assert(std::abs(values[1]-(.9-.8*b/47.))<1e-6);
        }
        assert(!t.active()&&values[0]==.8f&&values[1]==.1f);
        assert(t.start(2,.4f,.9f,100));
        unsigned elapsed=0;
        while(elapsed<16){auto n=t.next(16-elapsed);t.advance(n,set);elapsed+=n;}
        const float current=values[2];
        assert(t.start(2,current,.2f,19));
        elapsed=0;
        while(elapsed<19){auto n=t.next(19-elapsed);t.advance(n,set);elapsed+=n;}
        assert(values[2]==.2f&&!t.active());
        assert(t.start(0,.8f,.1f,100));t.cancel(0);assert(!t.active());
        assert(t.start(1,.1f,.9f,100));t.clear();assert(!t.active());
    }
    for(double rate:{44100.,48000.,96000.})for(int buffer:{32,64,128,256,512}){
        auto* s=ml_create();assert(s&&ml_select_program(s,0)&&ml_prepare(s,rate,buffer));
        const int volume=param(s,"volume"),arp=param(s,"arpon");
        assert(volume>=0&&arp>=0&&ml_parameter_continuous(s,volume)&&!ml_parameter_continuous(s,arp));
        assert(ml_set_normalized(s,volume,.8f));
        Timeline t(unsigned(ml_parameter_count(s)));
        assert(t.start(unsigned(volume),.8f,.1f,511));
        std::array<float,512> l{},r{};
        unsigned pos=0;double energy=0;
        while(pos<1024){
            const unsigned n=t.next(std::min(unsigned(buffer)-pos%buffer,1024-pos));
            MLMidi on{0,0x90,48,100,3};
            assert(ml_render(s,l.data(),r.data(),int(n),pos==0?&on:nullptr,pos==0?1:0,nullptr));
            for(unsigned i=0;i<n;++i){assert(std::isfinite(l[i])&&std::isfinite(r[i]));energy+=l[i]*l[i];}
            t.advance(n,[&](unsigned i,float v){assert(ml_set_normalized(s,int(i),v));});pos+=n;
        }
        assert(!t.active()&&std::abs(ml_get_normalized(s,volume)-.1f)<1e-6&&energy>.001);
        ml_destroy(s);
        std::printf("PASS automation %.0f Hz / %d frames\n",rate,buffer);
    }
}
