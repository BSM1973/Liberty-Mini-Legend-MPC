#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v064.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int mode=0;mode<5;mode++)for(int cat:{0,3}){
  MiniLegend p;p.setProgram(0);p.set(ArpOn,1);p.set(ArpMode,mode);p.set(ArpCategory,cat);p.set(ArpHost,0);p.set(ArpTempo,240);p.set(ArpLength,8);p.set(ArpSwing,25);p.set(ArpGate,65);p.set(ArpOct,2);p.set(ArpHold,1);p.set(stepParam(1,StepGlide),1);p.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};mpc::ProcessContext c{};c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),off=mpc::MidiEvent::noteOff(0,48),panic=mpc::MidiEvent::cc(0,123,0);
  for(int n=0;n<rate/128;n++){
   c.midi=n==0?&on:n==2?&b:n==80?&off:n==rate/128-10?&panic:nullptr;c.numMidiEvents=c.midi?1:0;p.process(c);
   if(std::fwrite(l,sizeof(float),128,stdout)!=128||std::fwrite(r,sizeof(float),128,stdout)!=128)return 1;
  }
 }
}
