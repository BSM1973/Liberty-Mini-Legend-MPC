#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <vector>
int main(){
 using namespace ml;
 for(int rate:{44100,48000,96000}){
  ModEnvelope e;e.on();
  for(int i=0;i<rate/100;i++)e.step(rate,10,20,.5,30);
  if(std::abs(e.value-1)>.0001)return 1;
  for(int i=0;i<rate/50;i++)e.step(rate,10,20,.5,30);
  if(std::abs(e.value-.5)>.0001)return 2;
  e.off();for(int i=0;i<rate*30/1000+1;i++)e.step(rate,10,20,.5,30);
  if(e.value!=0||e.stage!=0)return 3;
  MiniLegend s;float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),on2=mpc::MidiEvent::noteOn(0,52,100),off=mpc::MidiEvent::noteOff(0,48),off2=mpc::MidiEvent::noteOff(0,52);
  auto render=[&](const mpc::MidiEvent* event,int blocks){c.midi=event;c.numMidiEvents=event?1:0;std::vector<float> v;for(int b=0;b<blocks;b++){s.process(c);c.numMidiEvents=0;for(int k=0;k<128;k++){if(!std::isfinite(l[k])||l[k]!=r[k])throw 1;v.push_back(l[k]);}}return v;};
  s.prepare(rate,128);auto dry=render(&on,150);
  for(int j=0;j<4;j++){
   s.setProgram(0);s.set(adsrParam(j,EnvDepth),65);s.set(adsrParam(j,EnvDest),j%3);s.prepare(rate,128);
   auto wet=render(&on,150);double delta=0;for(size_t k=0;k<wet.size();k++)delta+=std::abs(wet[k]-dry[k]);if(delta<.01)return 4;
   if(s.get(AdsrReadBase+j)<=0||s.get(AdsrReadBase+j)>1)return 5;
   render(&on2,1);render(&off,1);if(s.get(AdsrReadBase+j)<=0)return 6;
   render(&off2,rate/128+1);if(s.get(AdsrReadBase+j)>.001)return 7;
   auto bytes=s.internalSaveState();MiniLegend restored;if(!restored.internalLoadState(bytes.data(),bytes.size())||std::abs(restored.get(adsrParam(j,EnvDepth))-65)>.001)return 8;
   for(int p=0;p<4;p++){restored.setProgram(p);for(int k=0;k<4;k++)if(restored.get(adsrParam(k,EnvDepth))!=0)return 9;}
  }
  Route route;route.reset(0);float mods[3]={};route.add(mods,1,1,.1f);if(std::abs(mods[0]-.9f)>.001||std::abs(mods[1]-.1f)>.001)return 10;
  std::cout<<"PASS ADSR timing, four real routes, held-note release, state and crossfade "<<rate<<" Hz\n";
 }
}
