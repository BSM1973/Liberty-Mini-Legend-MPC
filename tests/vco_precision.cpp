#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <stdexcept>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
 // Coherent periods: DC and level checks, all six waveforms, three internal rates.
 for(int rate:{88200,96000,192000}){
  for(int period:{32,96,512,8192}){
   for(int shape=0;shape<6;shape++){
    PrecisionVco v;double sum=0,power=0;
    for(int i=0;i<period*2;i++){
     float y=v.next(1./period,shape);
     check(std::isfinite(y)&&std::abs(y)<=1.00001f,"oscillator bounds");
     if(i>=period){sum+=y;power+=double(y)*y;}
    }
    const double dc=shape==4?.4:shape==5?-.5:0.;
    check(std::abs(sum/period-dc)<1e-5,"DC/width");
    check(power/period>.05,"nonzero oscillator");
    check(std::abs(v.phase)<1e-10||std::abs(v.phase-1)<1e-10,"phase accuracy");
   }
  }
  // Exact legacy compatibility, then smooth switching in either direction.
  Vco old;VcoPair pair;
  float d=440.f/rate,ramp=100.f/rate;
  for(int i=0;i<rate/10;i++)check(old.next(d,2)==pair.next(d,2,false,ramp),"legacy identity");
  for(int i=0;i<rate/10;i++)check(std::isfinite(pair.next(d,0,true,ramp)),"transition");
  check(pair.mix==1.f,"precision settled");
  for(int i=0;i<rate/10;i++)pair.next(d,0,false,ramp);
  check(pair.mix==0.f,"legacy settled");
  // Exercise actual plugin signal path in both modes, persistence, program changes.
  MiniLegend s;s.setProgram(0);s.set(VcoEngine,1);s.prepare(rate/2,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext ctx;ctx.outputs=out;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate/2;
  auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
  double energy=0;
  for(int b=0;b<100;b++){
   s.process(ctx);ctx.numMidiEvents=0;
   for(float x:l){check(std::isfinite(x)&&std::abs(x)<=1,"plugin bounds");energy+=double(x)*x;}
  }
  check(energy>.001,"precision output");
  auto state=s.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(VcoEngine)==1,"engine state");
  restored.setProgram(3);check(restored.getInt(VcoEngine)==1,"project setting");
  std::cout<<"PASS precision VCO six waveforms, four periods, legacy identity, state and plugin at "<<rate/2<<" Hz\n";
 }
}
