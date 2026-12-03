#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v051.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int program=0;program<4;program++)for(int contour=0;contour<3;contour++){
  MiniLegend p;p.setProgram(program);p.set(ContourEngine,contour?1:0);p.set(ContourCurve,contour==2?1:0);
  p.set(FilterEngine,1);p.set(LadderSaturation,1);p.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};mpc::ProcessContext c{};c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
  for(int b=0;b<120;b++){
   c.midi=b==0?&on:b==60?&off:nullptr;c.numMidiEvents=c.midi?1:0;p.process(c);
   if(std::fwrite(l,sizeof(float),128,stdout)!=128||std::fwrite(r,sizeof(float),128,stdout)!=128)return 1;
  }
 }
}
