#include "../Engine/MiniLegendBridge.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
int main(){
    auto* a=ml_create();auto* b=ml_create();assert(a&&b);
    assert(ml_program_count(a)==201);
    assert(ml_parameter_count(a)>300);
    assert(ml_parameter_id(a,0)&&ml_program_name(a,0));
    assert(!ml_set_normalized(a,-1,.2f));
    assert(!ml_set_normalized(a,0,NAN));
    for(double rate:{44100.,48000.,96000.}){
      for(int size:{32,64,128,256,512}){
        assert(ml_select_program(a,0)&&ml_prepare(a,rate,size));
        assert(ml_select_program(b,0)&&ml_prepare(b,rate,size));
        std::array<float,512> l{},r{},l2{},r2{};
        MLMidi on{size/2,0x90,48,100,3};
        double energy=0;
        for(int block=0;block<int(rate/size/4);++block){
          assert(ml_render(a,l.data(),r.data(),size,&on,block==0?1:0,nullptr));
          assert(ml_render(b,l2.data(),r2.data(),size,&on,block==0?1:0,nullptr));
          for(int i=0;i<size;++i){
            assert(std::isfinite(l[i])&&std::isfinite(r[i]));
            assert(l[i]==l2[i]&&r[i]==r2[i]);energy+=l[i]*l[i];
            if(block==0&&i<size/2)assert(l[i]==0&&r[i]==0);
          }
        }
        assert(energy>0.001);
        MLMidi off{0,0x80,48,0,3};
        assert(ml_render(a,l.data(),r.data(),size,&off,1,nullptr));
        MLMidi bad{size,0x90,48,100,3};
        assert(!ml_render(a,l.data(),r.data(),size,&bad,1,nullptr));
        assert(!ml_render(a,l.data(),r.data(),size+1,nullptr,0,nullptr));
        std::printf("PASS %.0f Hz / %d frames\n",rate,size);
      }
    }
    ml_destroy(a);ml_destroy(b);
}
