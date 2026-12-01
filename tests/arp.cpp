#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000}){
  auto p=arpPosition(.15,.25,.5);if(p.index!=0||std::abs(p.fraction-.4)>1e-9)return 1;
  p=arpPosition(.4,.25,.5);if(p.index!=1||std::abs(p.fraction-.2)>1e-9)return 2;
  ArpState a;a.input(mpc::MidiEvent::noteOn(0,60,100),false);a.input(mpc::MidiEvent::noteOn(0,48,100),false);
  if(a.choose(0,0,1)!=48||a.choose(0,1,1)!=60||a.choose(0,4,1)!=60||a.choose(2,0,2)!=60)return 3;
  MiniLegend s;s.set(ArpOn,1);s.set(ArpHost,0);s.set(ArpLength,32);s.set(ArpTempo,240);s.set(ArpGate,50);s.set(stepParam(1,StepTranspose),12);s.set(stepParam(2,StepOn),0);
  s.prepare(rate,1);float l[1],r[1];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=1;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;
  int stride=rate/16;bool seen[32]={};double energy=0;
  for(int i=0;i<stride*33+100;i++){
   s.process(c);c.numMidiEvents=0;
   if(!std::isfinite(l[0])||l[0]!=r[0]||std::abs(l[0])>1)return 4;
   energy+=l[0]*l[0];int step=s.getInt(ArpReadBase),note=s.getInt(ArpReadBase+1);
   if(step>0)seen[step-1]=true;
   if(step==2&&note!=0&&note!=61)return 5;
   if(step==3&&note!=0)return 6;
  }
  for(bool v:seen)if(!v)return 7;
  if(energy<.001)return 8;
  auto off=mpc::MidiEvent::noteOff(0,48);c.midi=&off;c.numMidiEvents=1;s.process(c);c.numMidiEvents=0;
  if(s.getInt(ArpReadBase)!=0||s.getInt(ArpReadBase+1)!=0)return 9;
  auto bytes=s.internalSaveState();MiniLegend restored;if(!restored.internalLoadState(bytes.data(),bytes.size())||!restored.getBool(ArpOn)||restored.getInt(ArpLength)!=32||restored.getInt(stepParam(1,StepTranspose))!=12)return 10;
  restored.setProgram(0);if(restored.getBool(ArpOn))return 11;
  std::cout<<"PASS 32 steps, modes, swing, gate, transposition, rest, audio and state "<<rate<<" Hz\n";
 }
}
