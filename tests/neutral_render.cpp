#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v017.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
int main(){
 for(int rate:{44100,48000,96000})for(int p=0;p<4;p++){
  MiniLegend s;s.setProgram(p);s.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
  c.midi=&on;c.numMidiEvents=1;
  for(int b=0;b<120;b++){
   if(b==60){c.midi=&off;c.numMidiEvents=1;}
   s.process(c);c.numMidiEvents=0;
   if(std::fwrite(l,sizeof(float),128,stdout)!=128)return 1;
  }
 }
}
