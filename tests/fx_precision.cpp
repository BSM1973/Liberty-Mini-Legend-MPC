#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
int main(){
 // 0.4 cycles/sample: third harmonic aliases at 0.2 cycles/sample.
 Saturator sat;double plainCos=0,plainSin=0,aaCos=0,aaSin=0;
 for(int i=0;i<10100;i++){
  float x=4.f*std::sin(2.*3.141592653589793*.4*i);
  float aa=sat.step(x),p=std::tanh(x);
  if(i>=100){double a=2.*3.141592653589793*.2*i;plainCos+=p*std::cos(a);plainSin+=p*std::sin(a);aaCos+=aa*std::cos(a);aaSin+=aa*std::sin(a);}
 }
 double ratio=std::hypot(aaCos,aaSin)/std::hypot(plainCos,plainSin);
 if(!(ratio<.8)){std::cerr<<"alias ratio "<<ratio<<"\n";return 1;}
 for(int rate:{44100,48000,96000}){
  Effects e;e.prepare(rate);FxConfig c[8];
  c[4].on=true;c[4].mix=1;c[4].drive=3;c[4].tone=.2;
  c[5].on=true;c[5].mix=1;c[5].lowGain=2;c[5].lowCoeff=.02;c[5].highCoeff=.4;
  for(int i=0;i<rate/10;i++)e.process({.15f,-.2f},c,0,false);
  auto a=e.process({.15f,-.2f},c,0,false),b=e.process({.15f,-.2f},c,2,false);
  if(std::abs(a.l-b.l)>.005)return 2;
  bool sawDry=false;
  for(int i=0;i<rate/10;i++){b=e.process({.15f,-.2f},c,2,false);if(e.routeGain==0){sawDry=true;if(b.l!=.15f||b.r!=-.2f)return 3;}}
  if(!sawDry||e.currentOrder!=2||e.routeGain!=1)return 4;
  c[4].drive=10;e.process({.15f,-.2f},c,2,false);
  if(!(e.smooth[4].drive>3&&e.smooth[4].drive<10))return 5;
  e.clear();for(auto& x:c)x=FxConfig{};
  c[7].on=true;c[7].mix=1;c[7].drive=4;c[7].ceiling=.3f;c[7].releaseCoeff=.001f;
  for(int i=0;i<rate/10;i++)e.process({.7f,-.8f},c,0,false);
  for(int i=0;i<1000;i++){auto y=e.process({i%2?.9f:.1f,-.7f},c,0,false);if(std::abs(y.l)>.300001f||std::abs(y.r)>.300001f)return 6;}
  e.clear();for(auto& x:c)x=FxConfig{};
  c[2].on=true;c[2].mix=.7;c[2].rate=.4;c[2].depth=.8;c[2].feedback=.6;c[2].stages=2;
  for(int i=0;i<rate/10;i++)e.process({.1f,.2f},c,0,false);
  c[2].stages=8;
  for(int i=0;i<rate/10;i++){auto y=e.process({.1f,.2f},c,0,false);if(!std::isfinite(y.l)||!std::isfinite(y.r))return 7;}
  if(e.smooth[2].stages!=8||std::abs(e.mod[2].wetGain-.7f)>.001)return 8;
  std::cout<<"PASS order fade, parameter slew, phaser stages, limiter ceiling "<<rate<<" Hz; alias ratio "<<ratio<<"\n";
 }
}
