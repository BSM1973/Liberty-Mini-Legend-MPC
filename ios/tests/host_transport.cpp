#include "../Engine/HostTransport.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>

static int param(MLInstrument* s,const char* id){
    for(int i=0;i<ml_parameter_count(s);++i)
        if(std::strcmp(ml_parameter_id(s,i),id)==0)return i;
    std::fprintf(stderr,"Missing parameter %s\n",id);std::abort();
}
static void set(MLInstrument* s,const char* id,float v){
    assert(ml_set_normalized(s,param(s,id),v));
}
static int step(MLInstrument* s){return int(std::lround(32*ml_get_normalized(s,param(s,"arpcurrent"))));}
int main(){
    auto absent=mlhost::sanitize({120.,0.,1,1,1,0});
    assert(absent.tempoValid&&absent.ppqValid&&!absent.playing&&!absent.transportValid);
    auto invalid=mlhost::sanitize({INFINITY,NAN,1,1,1,1});
    assert(!invalid.tempoValid&&!invalid.ppqValid&&invalid.transportValid&&invalid.playing);
    assert(invalid.bpm==120.&&invalid.ppq==0.);
    auto bounds=mlhost::sanitize({1001.,1e10,1,1,1,1});
    assert(!bounds.tempoValid&&!bounds.ppqValid);
    for(double rate:{44100.,48000.,96000.})for(int n:{32,64,128,256,512}){
        auto* s=ml_create();assert(s&&ml_select_program(s,0));
        set(s,"arpon",1);set(s,"arphost",1);set(s,"arpdiv",2.f/6);
        set(s,"arplen",1);set(s,"arpgate",1);set(s,"arppreciseclock",1);
        set(s,"lfo1sync",1);set(s,"lfo1lock",1);set(s,"lfo1div",2.f/6);
        assert(ml_prepare(s,rate,n));
        std::array<float,512> l{},r{};
        auto render=[&](MLTransport t,const MLMidi* midi=nullptr,int count=0){
            assert(ml_render(s,l.data(),r.data(),n,midi,count,&t));
            for(int i=0;i<n;++i)assert(std::isfinite(l[i])&&std::isfinite(r[i]));
        };
        MLMidi on{0,0x90,48,100,3};
        render(absent,&on,1);
        assert(step(s)==1); // absent transport must not suppress the free arp
        for(double bpm:{60.,120.,180.})for(int pos:{-4,-1,0,1,7,31}){
            MLTransport t{bpm,double(pos)+.125,1,1,1,1};
            render(t);
            const int expected=(pos%32+32)%32+1;
            assert(step(s)==expected);
            const auto part=mlhost::segment(t,n/2,rate);
            assert(std::abs(part.ppq-(t.ppq+double(n/2)*bpm/(60.*rate)))<1e-12);
            const double lastPhase=t.ppq+double(n-1)*bpm/(60.*rate);
            const double lfo=2*ml_get_normalized(s,param(s,"lfo1out"))-1;
            assert(std::abs(lfo-std::sin(6.283185307179586*lastPhase))<.0002);
            auto stop=t;stop.playing=0;render(stop);assert(step(s)==0);
            assert(mlhost::segment(stop,n/2,rate).ppq==stop.ppq);
            render(t);assert(step(s)==expected);
        }
        ml_destroy(s);
        std::printf("PASS host context %.0f Hz / %d frames\n",rate,n);
    }
}
