#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
int main(){
 MiniLegend s; float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;
 for(int rate:{44100,48000,96000})for(int p=0;p<4;p++){
  s.setProgram(p);s.prepare(rate,128);c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
  c.midi=&on;c.numMidiEvents=1;double energy=0,tail=0;
  for(int b=0;b<rate/128;b++){s.process(c);c.numMidiEvents=0;for(int i=0;i<128;i++){if(!std::isfinite(l[i])||std::abs(l[i])>1||l[i]!=r[i])return 1;energy+=l[i]*l[i];}}
  if(energy<.001)return 2;
  c.midi=&off;c.numMidiEvents=1;
  for(int b=0;b<rate*4/128;b++){s.process(c);c.numMidiEvents=0;for(float x:l){if(!std::isfinite(x))return 3;if(b>rate*3/128)tail+=x*x;}}
  if(tail>.001)return 4;
  std::cout<<"PASS "<<rate<<" Hz, programme "<<p<<" energy="<<energy<<" tail="<<tail<<"\n";
 }
}
