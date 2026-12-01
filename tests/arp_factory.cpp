#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <set>
#include <string>
using namespace ml;
int main(){
 std::set<std::string> signatures;
 for(int cat=0;cat<10;cat++)for(int v=0;v<10;v++){
  std::string sig;int notes=0;
  for(int j=0;j<32;j++){
   auto s=factoryStep(cat,v,j);
   if(s.transpose<-24||s.transpose>24||s.velocity<1||s.velocity>127)return 1;
   sig+=std::to_string(s.on)+","+std::to_string(s.transpose)+","+std::to_string(s.velocity)+","+std::to_string(s.accent)+","+std::to_string(s.glide)+";";
   notes+=s.on;
  }
  if(!notes||!signatures.insert(sig).second)return 2;
 }
 for(int rate:{44100,48000,96000}){
  MiniLegend s;s.set(ArpOn,1);s.set(ArpHost,1);s.set(ArpCategory,1);s.set(ArpVariation,3);s.set(stepParam(0,StepTranspose),-11);
  s.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  c.transport.valid=true;c.transport.playing=true;c.transport.ppqValid=true;c.transport.tempoValid=true;c.transport.bpm=120;
  auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;
  s.process(c);c.numMidiEvents=0;
  auto step=factoryStep(0,3,0);
  if(s.getInt(ArpReadBase)!=1||s.getInt(ArpMarkerBase)!=1||s.getInt(ArpReadBase+1)!=49+step.transpose)return 3;
  c.transport.ppqPos=1.25;s.process(c);
  if(s.getInt(ArpReadBase)!=6||s.getInt(ArpMarkerBase+5)!=1||s.getInt(ArpMarkerBase)!=0)return 4;
  c.transport.playing=false;s.process(c);
  if(s.getInt(ArpReadBase)||s.getInt(ArpReadBase+1)||s.getInt(ArpMarkerBase+5))return 5;
  c.transport.playing=true;c.transport.ppqPos=0;s.set(ArpCategory,0);s.process(c);
  if(s.getInt(ArpReadBase+1)!=38||s.getInt(stepParam(0,StepTranspose))!=-11)return 6;
  auto off=mpc::MidiEvent::noteOff(0,48);c.midi=&off;c.numMidiEvents=1;s.process(c);c.numMidiEvents=0;
  if(s.getInt(ArpReadBase+1))return 7;
  s.set(ArpCategory,10);s.set(ArpVariation,9);auto bytes=s.internalSaveState();MiniLegend dst;
  if(!dst.internalLoadState(bytes.data(),bytes.size())||dst.getInt(ArpCategory)!=10||dst.getInt(ArpVariation)!=9||dst.getInt(stepParam(0,StepTranspose))!=-11)return 8;
  dst.setProgram(0);if(dst.getInt(ArpCategory)!=0||dst.getBool(ArpOn))return 9;
  std::cout<<"PASS 100 unique patterns, host seek/stop, markers, custom buffer and state "<<rate<<" Hz\n";
 }
}
