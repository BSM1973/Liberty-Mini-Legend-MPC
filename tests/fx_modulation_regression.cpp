#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v082.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int order=0;order<3;order++)for(int profile=0;profile<5;profile++){
  Effects e;e.prepare(rate);FxConfig c[8]{};
  c[0].on=profile==0||profile==4;c[0].mix=.7f;c[0].rate=.8f;c[0].depth=.8f;c[0].delay=13;c[0].width=.7f;
  c[1].on=profile==1||profile==4;c[1].mix=.7f;c[1].rate=.47f;c[1].delay=20;c[1].feedback=.72f;c[1].sat=.45f;c[1].wow=.7f;c[1].flutter=.7f;c[1].width=.2f;
  c[2].on=profile==2||profile==4;c[2].mix=.7f;c[2].rate=.6f;c[2].depth=.9f;c[2].feedback=.5f;c[2].width=.5f;c[2].stages=6;
  c[3].on=profile==3||profile==4;c[3].mix=.7f;c[3].rate=.4f;c[3].depth=.85f;c[3].delay=7;c[3].feedback=.55f;c[3].width=.5f;
  for(int i=0;i<rate/2;i++){
   if(i%257==0){float u=float(i/257%13)/12.f;c[0].depth=u;c[0].delay=2+25*u;c[1].delay=20+400*u;c[1].wow=u;c[1].flutter=1-u;c[2].stages=2+2*(i/257%4);c[3].depth=u;c[3].delay=1+9*u;}
   if(i==rate/4)e.clear();
   Stereo x{.32f*float(std::sin(2*pi*173*i/rate)),.29f*float(std::cos(2*pi*307*i/rate))};
   auto y=e.process(x,c,order,i>rate*2/5);
   if(!std::isfinite(y.l)||!std::isfinite(y.r))return 2;
   float b[]={y.l,y.r};if(std::fwrite(b,sizeof(float),2,stdout)!=2)return 1;
  }
 }
}
