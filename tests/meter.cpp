#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
int main(){
 using namespace ml;
 for(int rate:{44100,48000,96000}){
  MiniLegend s;s.prepare(rate,128);
  if(s.param(PeakMeter).automatable||s.param(RmsMeter).automatable)return 1;
  if(s.get(PeakMeter)!=-60||s.get(RmsMeter)!=-60)return 2;
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;
  float expectPeak=-60;double power=0,dt=128./rate;double alpha=-std::expm1(-dt/.1);
  for(int b=0;b<200;b++){
   s.process(c);c.numMidiEvents=0;float peak=0;double sum=0;
   for(int i=0;i<128;i++){if(!std::isfinite(l[i])||l[i]!=r[i])return 3;peak=std::max(peak,std::abs(l[i]));sum+=double(l[i])*l[i];}
   expectPeak=std::clamp(std::max(20.f*std::log10(std::max(.001f,peak)),expectPeak-24.f*float(dt)),-60.f,0.f);
   power+=alpha*(sum/128-power);
   double expectedRms=std::clamp(10.*std::log10(std::max(1e-6,power)),-60.,0.);
   if(std::abs(s.get(PeakMeter)-expectPeak)>.002||std::abs(s.get(RmsMeter)-expectedRms)>.002)return 4;
  }
  if(s.get(PeakMeter)<=-60||s.get(RmsMeter)<=-60)return 5;
  s.set(PeakMeter,0);s.set(RmsMeter,0);s.process(c);
  if(s.get(PeakMeter)>=-.001||s.get(RmsMeter)>=-.001)return 11;
  // Actual note release, decay to floor without mutating the synth or meter state.
  auto off=mpc::MidiEvent::noteOff(0,48);c.midi=&off;c.numMidiEvents=1;
  for(int b=0;b<rate*4/128;b++){s.process(c);c.numMidiEvents=0;}
  if(s.get(PeakMeter)>-59.9||s.get(RmsMeter)>-59.9)return 12;
  s.set(PeakMeter,0);s.set(RmsMeter,0);s.reset();
  if(s.get(PeakMeter)!=-60||s.get(RmsMeter)!=-60)return 6;
  std::cout<<"PASS meter against output samples "<<rate<<" Hz\n";
 }
 // Legacy MPCP v2 state containing only the original 38 parameters.
 MiniLegend src;src.set(Volume,-19);auto bytes=src.internalSaveState();
 size_t pos=12;for(int k=0;k<38;k++){if(pos>=bytes.size())return 7;pos+=1+bytes[pos]+8;}
 bytes.resize(pos);bytes[8]=38;bytes[9]=bytes[10]=bytes[11]=0;bytes.insert(bytes.end(),4,0);
 MiniLegend dst;if(!dst.internalLoadState(bytes.data(),bytes.size())||std::abs(dst.get(Volume)+19)>.001)return 8;
 for(int i=On1;i<=OnFeedback;i++)if(!dst.getBool(i))return 9;
 if(dst.get(PeakMeter)!=-60||dst.get(RmsMeter)!=-60)return 10;
 std::cout<<"PASS original 38-ID state on a new instance\n";
}
