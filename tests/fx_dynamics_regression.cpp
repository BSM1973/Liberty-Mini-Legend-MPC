#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v083.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
#ifndef BASELINE
 Effects probe;
 for(int i=0;i<200000;i++){if(i%13001==0)probe.clear();float r=1.f+float(i/127%97)*.15f;if(probe.compressorExponent(r)!=1.f-1.f/r)return 4;}
#endif
 for(int rate:{44100,48000,96000})for(int order=0;order<3;order++)for(int profile=0;profile<6;profile++){
  Effects e;e.prepare(rate);FxConfig c[8]{};
  c[6].on=profile!=1;c[6].mix=1;c[6].threshold=.1f;c[6].ratio=4;c[6].attackCoeff=.01f;c[6].releaseCoeff=.001f;c[6].makeup=1.2f;
  c[7].on=profile!=0;c[7].mix=1;c[7].ceiling=.25f;c[7].drive=3;c[7].releaseCoeff=.001f;
  if(profile==5){c[4].on=true;c[4].mix=.7f;c[4].drive=3;c[4].tone=.2f;}
  for(int i=0;i<rate/2;i++){
   if(profile>=3&&i%257==0){float u=float(i/257%13)/12.f;c[6].ratio=1+15*u;c[6].threshold=.05f+.5f*u;c[6].attackCoeff=.001f+.03f*u;c[6].releaseCoeff=.0001f+.003f*u;c[7].ceiling=.2f+.7f*u;c[7].drive=1+3*u;}
   if(i==rate/4)e.clear();
   Stereo x=profile==4?(i%8192==0?Stereo{.9f,-.7f}:Stereo{0,0}):Stereo{.7f*float(std::sin(2*pi*173*i/rate)),.63f*float(std::cos(2*pi*307*i/rate))};
   bool bypass=i>rate*2/5;
   auto y=e.process(x,c,order,bypass);
   if(!std::isfinite(y.l)||!std::isfinite(y.r))return 2;
   if(profile==1&&!bypass&&e.globalGain==1&&e.mod[7].wetGain==1&&(std::abs(y.l)>.250001f||std::abs(y.r)>.250001f))return 3;
   float b[]={y.l,y.r};if(std::fwrite(b,sizeof(float),2,stdout)!=2)return 1;
  }
 }
}
