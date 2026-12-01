#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000}){
  MiniLegend s;s.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  for(int cat=1;cat<=10;cat++)for(int v=0;v<10;v++){
   s.set(ArpCategory,cat);s.set(ArpVariation,v);s.set(ArpCopy,1);s.process(c);
   if(s.getInt(ArpCategory)!=0||s.getBool(ArpCopy))return 1;
   for(int j=0;j<32;j++){
    auto p=factoryStep(cat-1,v,j);
    if(s.getBool(stepParam(j,StepOn))!=p.on||s.getInt(stepParam(j,StepTranspose))!=p.transpose||s.getInt(stepParam(j,StepVelocity))!=p.velocity||s.getBool(stepParam(j,StepAccent))!=p.accent||s.getBool(stepParam(j,StepGlide))!=p.glide||std::abs(s.get(ArpHoldBase+j)-p.hold*100)>.001)return 2;
   }
  }
  s.setProgram(0);s.set(ArpOn,1);s.set(ArpHost,1);s.set(ArpRoot,61);s.set(ArpGate,100);s.set(ArpHoldBase,25);s.set(ArpSelected,7);s.prepare(rate,128);
  c.transport.valid=true;c.transport.playing=true;c.transport.tempoValid=true;c.transport.ppqValid=true;c.transport.bpm=120;c.transport.ppqPos=0;
  auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;s.process(c);c.numMidiEvents=0;
  if(s.getInt(ArpReadBase+1)!=61)return 3;
  for(int j=1;j<=int(rate*.125*.25/128)+2;j++){c.transport.ppqPos=j*128*2./rate;s.process(c);}
  if(s.getInt(ArpReadBase)!=1||s.getInt(ArpReadBase+1)!=0)return 4;
  auto bytes=s.internalSaveState();MiniLegend dst;if(!dst.internalLoadState(bytes.data(),bytes.size())||dst.getInt(ArpRoot)!=61||std::abs(dst.get(ArpHoldBase)-25)>.001||dst.getInt(ArpSelected)!=7)return 5;
  dst.setProgram(0);if(dst.getInt(ArpRoot)||dst.get(ArpHoldBase)!=100||dst.getBool(ArpCopy))return 6;
  std::cout<<"PASS 100 complete factory imports, per-step hold, fixed root and editor state "<<rate<<" Hz\n";
 }
}
