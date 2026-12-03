#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v052.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int priority=0;priority<3;priority++)for(int legato=0;legato<2;legato++)for(int contour=0;contour<3;contour++){
  MiniLegend p;p.setProgram(0);p.set(ContourEngine,contour?1:0);p.set(ContourCurve,contour==2?1:0);
  p.set(FilterEngine,1);p.set(LadderSaturation,1);p.set(VcaEngine,1);p.set(Legato,float(legato));p.set(Priority,float(priority));p.set(Glide,100);p.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};mpc::ProcessContext c{};c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto a=mpc::MidiEvent::noteOn(0,60,100),b=mpc::MidiEvent::noteOn(1,67,90),d=mpc::MidiEvent::noteOn(0,48,80),offA=mpc::MidiEvent::noteOff(0,60),offB=mpc::MidiEvent::noteOff(1,67),offD=mpc::MidiEvent::noteOff(0,48);
  for(int n=0;n<100;n++){
   c.midi=n==0?&a:n==10?&b:n==20?&d:n==30?&d:n==40?&offB:n==50?&offD:n==60?&offA:nullptr;c.numMidiEvents=c.midi?1:0;
   p.process(c);
   if(std::fwrite(l,sizeof(float),128,stdout)!=128||std::fwrite(r,sizeof(float),128,stdout)!=128)return 1;
  }
 }
}
