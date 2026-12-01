#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
using Frames=std::vector<std::array<float,2>>;
Frames render(MiniLegend& s,int rate){
 s.prepare(rate,128);
 float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;
 Frames v;
 for(int b=0;b<rate/128;b++){
  s.process(c);c.numMidiEvents=0;
  for(int i=0;i<128;i++){if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>1||std::abs(r[i])>1)throw 1;v.push_back({l[i],r[i]});}
 }
 return v;
}
double diff(const Frames& a,const Frames& b){double d=0;for(size_t i=0;i<a.size();i++)for(int ch=0;ch<2;ch++)d+=std::abs(a[i][ch]-b[i][ch]);return d;}
int main(){
 const int on[]={SatOn,EqOn,CoOn,LiOn},mix[]={SatMix,EqMix,CoMix,LiMix};
 for(int rate:{44100,48000,96000}){
  MiniLegend base;auto dry=render(base,rate);
  for(int j=0;j<4;j++){
   MiniLegend s;s.set(on[j],1);s.set(EqLow,9);s.set(CoThreshold,-50);s.set(LiCeiling,-24);
   s.set(FxBypass,1);if(render(s,rate)!=dry)return 1;
   s.set(FxBypass,0);s.set(mix[j],0);if(render(s,rate)!=dry)return 2;
   s.set(mix[j],100);auto wet=render(s,rate);if(diff(wet,dry)<.01)return 3;
   auto bytes=s.internalSaveState();MiniLegend dst;if(!dst.internalLoadState(bytes.data(),bytes.size())||!dst.getBool(on[j])||render(dst,rate)!=wet)return 4;
  }
  MiniLegend eq;eq.set(EqOn,1);if(render(eq,rate)!=dry)return 5;
  Effects e;e.prepare(rate);FxConfig cfg[8];cfg[1].on=true;cfg[1].mix=.7f;cfg[1].delay=50;cfg[1].feedback=.7f;cfg[1].rate=.47f;
  for(int i=0;i<rate/10;i++)e.process({.5f,.5f},cfg,0,false);
  cfg[1].on=false;double tail=0;
  for(int i=0;i<rate/5;i++){auto y=e.process({0,0},cfg,0,false);tail+=std::abs(y.l);}
  if(tail<.001)return 6;
  for(int i=0;i<rate*4;i++)e.process({0,0},cfg,0,false);
  if(e.running())return 7;
  cfg[4].on=true;cfg[4].mix=1;cfg[4].drive=3;cfg[4].tone=.2;
  for(int i=0;i<rate/10;i++)e.process({.1f,.1f},cfg,0,false);
  auto a=e.process({.1f,.1f},cfg,0,false);
  auto b=e.process({.1f,.1f},cfg,0,true);
  if(std::abs(a.l-b.l)>.005)return 8;
  for(int i=0;i<rate/10;i++)b=e.process({.1f,.1f},cfg,0,true);
  if(b.l!=.1f||b.r!=.1f||e.running())return 9;
  std::cout<<"PASS 4 colour modules, exact neutral/bypass, state, fade and echo tail "<<rate<<" Hz\n";
 }
}
