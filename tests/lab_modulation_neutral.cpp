#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v062.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <cstdio>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000})for(int program=0;program<4;program++)for(int mode=0;mode<3;mode++){
  MiniLegend p;p.setProgram(program);p.set(ContourEngine,mode?1:0);p.set(ContourCurve,mode==2?1:0);p.set(VcaEngine,1);p.set(NoteEngine,1);
  p.set(FilterEngine,1);p.set(LadderSaturation,1);p.set(Priority,2);p.set(AnalogAge,70);p.set(CircuitProfile,2);p.set(Tolerance1,7);p.set(HeatDepth,10);p.set(WanderDepth,3);
  for(int j=0;j<4;j++){p.set(lfoParam(j,Depth),30);p.set(lfoParam(j,Destination),j%3);p.set(adsrParam(j,EnvDepth),25);p.set(adsrParam(j,EnvDest),j%3);}
  for(int j=0;j<16;j++){p.set(matrixParam(j,MatrixOn),1);p.set(matrixParam(j,MatrixSource),j%12);p.set(matrixParam(j,MatrixDest),j%5);p.set(matrixParam(j,MatrixDepth),j%2?15:-15);}
  p.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};mpc::ProcessContext c{};c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),off=mpc::MidiEvent::cc(0,123,0);
  for(int n=0;n<160;n++){
   if(n%11==0)for(int j=0;j<4;j++){p.set(adsrParam(j,Attack),float(10+n));p.set(adsrParam(j,Release),float(20+n));p.set(lfoParam(j,Destination),(j+n)%3);}
   if(n%7==0){p.set(AA,float(1+n));p.set(FD,float(20+n));p.set(AD,float(30+n));}
   if(n%13==0)p.set(DecayOn,float((n/13)%2));
   if(n%19==0)p.set(ContourCurve,float((n/19)%2));
   if(n%31==0)p.set(ContourEngine,float((n/31+mode)%2));
   c.midi=n==0?&on:n==40?&b:n==100?&off:nullptr;c.numMidiEvents=c.midi?1:0;p.process(c);
   if(std::fwrite(l,sizeof(float),128,stdout)!=128||std::fwrite(r,sizeof(float),128,stdout)!=128)return 1;
  }
 }
}
