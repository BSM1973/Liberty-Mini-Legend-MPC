#include "../Engine/MiniLegendBridge.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

int main(){
    for(double rate:{44100.,48000.,96000.})for(int n:{32,64,128,256,512}){
        auto* a=ml_create();auto* b=ml_create();assert(a&&b);
        assert(ml_prepare(a,rate,n)&&ml_prepare(b,rate,n));
        std::array<float,512> l{},r{},l2{},r2{};
        MLMidi notes[]={{n/4,0x90,48,100,3},{n/2,0x91,55,90,3},
            {n*3/4,0xE0,0,80,3},{n-1,0xD0,64,0,2}};
        assert(ml_render(a,l.data(),r.data(),n,notes,4,nullptr));
        assert(ml_render(b,l2.data(),r2.data(),n,notes,4,nullptr));
        for(int i=0;i<n;++i){assert(std::isfinite(l[i])&&std::isfinite(r[i]));
            assert(l[i]==l2[i]&&r[i]==r2[i]);if(i<n/4)assert(l[i]==0&&r[i]==0);}
        MLMidi invalid[]={{n-1,0x90,60,100,3},{0,0x80,60,0,3}};
        assert(!ml_render(a,l.data(),r.data(),n,invalid,2,nullptr));
        MLMidi wrong{0,0x90,128,100,3};
        assert(!ml_render(a,l.data(),r.data(),n,&wrong,1,nullptr));
        MLMidi tooLate{n,0x90,60,100,3};
        assert(!ml_render(a,l.data(),r.data(),n,&tooLate,1,nullptr));
        std::vector<MLMidi> overflow(1025,MLMidi{0,0xB0,1,1,3});
        assert(!ml_render(a,l.data(),r.data(),n,overflow.data(),int(overflow.size()),nullptr));
        MLMidi offs[]={{0,0x90,48,0,3},{n-1,0x81,55,0,3}};
        assert(ml_render(a,l.data(),r.data(),n,offs,2,nullptr));
        assert(ml_render(b,l2.data(),r2.data(),n,offs,2,nullptr));
        for(int i=0;i<n;++i)assert(l[i]==l2[i]&&r[i]==r2[i]);
        MLMidi on{0,0x90,48,100,3};
        assert(ml_render(a,l.data(),r.data(),n,&on,1,nullptr));
        MLMidi panic{0,0xB0,123,0,3};
        assert(ml_render(a,l.data(),r.data(),n,&panic,1,nullptr));
        ml_reset(a);
        for(int k=0;k<8;++k){
            assert(ml_render(a,l.data(),r.data(),n,nullptr,0,nullptr));
            for(int i=0;i<n;++i)assert(l[i]==0&&r[i]==0);
        }
        ml_destroy(a);ml_destroy(b);
        std::printf("PASS MIDI %.0f Hz / %d frames\n",rate,n);
    }
}
