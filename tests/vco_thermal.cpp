#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
 std::ofstream out("vco-thermal.csv");check(bool(out),"thermal report");
 out<<std::setprecision(12)<<"host_rate,oscillator,seconds,depth_cents,tolerance_cents,thermal_cents,instability_cents,total_cents\n";
 for(int rate:{44100,48000,96000}){
  const int fs=rate*2;
  for(double depth:{0.,10.,20.})for(int j=0;j<3;j++)for(double time:{0.,1.,5.,15.,30.,60.,90.,120.}){
   double fixed=depth*ThermalVco::tolerance(j),cold=depth*ThermalVco::thermal(j,time),wander=depth*ThermalVco::instability(j,time),total=fixed+cold+wander;
   check(std::abs(total)<=depth+1e-10,"thermal bound");
   check(std::abs(wander)<=depth*.2+1e-10,"instability bound");
   if(time==120.)check(std::abs(cold)<=depth*.01,"warm convergence");
   out<<rate<<','<<j+1<<','<<time<<','<<depth<<','<<fixed<<','<<cold<<','<<wander<<','<<total<<'\n';
  }
  // Sample the actual interpolator, including disabled time and deterministic reset.
  ThermalVco a,b;
  for(int i=0;i<fs;i++){a.step(fs,false);b.step(fs,false);}
  for(int i=0;i<fs*2;i++){
   auto aa=a.step(fs,true),bb=b.step(fs,true);
   for(int j=0;j<3;j++){
    check(aa[j]==bb[j],"determinism");
    check(std::abs(aa[j]-ThermalVco::model(j,double(fs+i)/fs))<1e-6,"interpolation");
    check(std::abs(aa[j])<=1,"unit bounds");
   }
  }
  // Mode switch ramp and exact zero-depth classic/stable/thermal path.
  float correction=0,d=.01f;
  for(int mode=0;mode<3;mode++)check(thermalIncrement(d,correction,mode,0,0,0,1)==double(d),"zero depth");
  float step=40.f/(fs*.03f);
  for(int i=0;i<fs/10;i++){
   float prev=correction;thermalIncrement(d,correction,1,20.f,0,20,step);
   check(std::abs(correction-prev)<=step+2e-6,"ramp");
  }
  check(correction==-20.f,"stable correction");
  for(int i=0;i<fs/10;i++)thermalIncrement(d,correction,2,20.f,.5,20,step);
  check(correction==-10.f,"thermal correction");
  for(int i=0;i<fs/10;i++)thermalIncrement(d,correction,0,20.f,0,20,step);
  check(correction==0.f,"classic restored");
  // Exercise the plugin, isolate each oscillator, and distinguish modes.
  auto render=[&](int engine,int mode,float depth,int osc){
   MiniLegend s;s.setProgram(0);s.set(VcoEngine,float(engine));s.set(VcoBehaviour,float(mode));s.set(Drift,depth);
   for(int k=0;k<5;k++)s.set(On1+k,k==osc?1:0);
   s.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx;ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,60,100);ctx.midi=&on;ctx.numMidiEvents=1;
   std::vector<float> signal;signal.reserve(128*120);
   double energy=0;
   for(int k=0;k<120;k++){
    s.process(ctx);ctx.numMidiEvents=0;
    for(float x:l){check(std::isfinite(x)&&std::abs(x)<=1,"plugin thermal output");signal.push_back(x);energy+=double(x)*x;}
   }
   check(energy>.001,"silent oscillator");
   return signal;
  };
  for(int j=0;j<3;j++){
   auto classic=render(1,0,20,j),stable=render(1,1,20,j),thermal=render(1,2,20,j);
   check(classic!=stable&&stable!=thermal&&classic!=thermal,"audible mode distinction");
   auto zero=render(1,0,0,j);
   check(zero==render(1,1,0,j)&&zero==render(1,2,0,j),"zero depth exact neutral");
   auto legacy=render(0,0,20,j);
   check(legacy==render(0,1,20,j)&&legacy==render(0,2,20,j),"legacy unaffected");
  }
  MiniLegend s;s.set(VcoBehaviour,2);s.set(VcoEngine,1);
  auto data=s.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(data.data(),data.size())&&restored.getInt(VcoBehaviour)==2,"state restoration");
  restored.setProgram(4);check(restored.getInt(VcoBehaviour)==2,"project preference");
  std::cout<<"PASS thermal model, bounds, interpolation, ramp, three VCO, zero depth, legacy and state at "<<rate<<" Hz\n";
 }
 check(bool(out),"thermal report write");
}
