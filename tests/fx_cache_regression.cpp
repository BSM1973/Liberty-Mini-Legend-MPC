#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v081.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int order=0;order<3;order++)for(int mode=0;mode<3;mode++){
  Effects e;e.prepare(rate);FxConfig c[8]{};
  c[4].on=true;c[4].mix=.8f;c[4].drive=3;c[4].tone=.2f;c[4].output=.8f;
  if(mode==2){c[1].on=true;c[1].mix=.4f;c[1].delay=25;c[1].rate=.47f;c[1].feedback=.6f;c[1].sat=.3f;c[6].on=true;c[6].mix=.7f;c[6].threshold=.1f;c[6].ratio=4;c[6].attackCoeff=.01f;c[6].releaseCoeff=.001f;}
  for(int i=0;i<rate/2;i++){
   if(mode&&i%97==0)c[4].drive=1.f+float(i/97%31)*.2f;
   if(i==rate/4)e.clear();
   Stereo x{.3f*float(std::sin(2*pi*173*i/rate)),.29f*float(std::cos(2*pi*307*i/rate))};
   auto y=e.process(x,c,order,i>rate*2/5);
   float b[]={y.l,y.r};if(std::fwrite(b,sizeof(float),2,stdout)!=2)return 1;
  }
 }
}
