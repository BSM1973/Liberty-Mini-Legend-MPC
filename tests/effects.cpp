#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
using Frames=std::vector<std::array<float,2>>;
Frames render(MiniLegend& s,int rate){
 s.prepare(rate,128);
 float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
 c.midi=&on;c.numMidiEvents=1;
 Frames v;
 for(int b=0;b<rate*2/128;b++){
  if(b==rate/256){c.midi=&off;c.numMidiEvents=1;}
  s.process(c);c.numMidiEvents=0;
  for(int i=0;i<128;i++){if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>1||std::abs(r[i])>1)throw 1;v.push_back({l[i],r[i]});}
 }
 return v;
}
double diff(const Frames& a,const Frames& b){double d=0;for(size_t i=0;i<a.size();i++)for(int ch=0;ch<2;ch++)d+=std::abs(a[i][ch]-b[i][ch]);return d;}
int main(){
 const int on[]={ChOn,EcOn,PhOn,FlOn},mix[]={ChMix,EcMix,PhMix,FlMix};
 for(int rate:{44100,48000,96000}){
  MiniLegend base;auto dry=render(base,rate);
  for(int j=0;j<4;j++){
   MiniLegend s;s.set(on[j],1);s.set(FxBypass,1);if(render(s,rate)!=dry)return 1;
   s.set(FxBypass,0);s.set(mix[j],0);if(render(s,rate)!=dry)return 2;
   s.set(mix[j],60);auto wet=render(s,rate);if(diff(wet,dry)<.01)return 3;
   auto bytes=s.internalSaveState();MiniLegend dst;if(!dst.internalLoadState(bytes.data(),bytes.size())||!dst.getBool(on[j])||std::abs(dst.get(mix[j])-60)>.001)return 4;
   if(render(dst,rate)!=wet)return 5;
  }
  MiniLegend all;for(int j=0;j<4;j++)all.set(on[j],1);
  auto a=render(all,rate);all.set(FxOrder,2);auto b=render(all,rate);if(diff(a,b)<.01)return 6;
  all.setProgram(0);if(render(all,rate)!=dry)return 7;
  // Fractional delay, stale-history invalidation and zero mix behavior.
  DelayLine line;line.prepare(32);line.push(1);line.push(.5f);
  if(std::abs(line.read(1.5f)-.75f)>1e-6)return 8;
  line.clear();if(line.read(1.5f)!=0)return 9;
  std::cout<<"PASS 4 effects, exact bypass/zero mix, order, state and reset "<<rate<<" Hz\n";
 }
}
