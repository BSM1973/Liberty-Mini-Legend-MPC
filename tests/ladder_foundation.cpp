#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
double response(int fs,double cutoff,double hz,double k){
 Ladder f;double in=0,out=0;
 // 0.5 seconds, discard first half, coherent test frequencies.
 for(int i=0;i<fs/2;i++){
  double x=.001*std::sin(2*pi64*hz*i/fs),y=f.step(x,cutoff,k,fs);
  check(std::isfinite(y),"response finite");
  if(i>=fs/4){in+=x*x;out+=y*y;}
 }
 check(f.recoveries==0&&out>0,"unexpected recovery or silence");
 return 10*std::log10(out/in);
}
int main(){
 std::ofstream report("ladder-response.csv"),stress("ladder-stress.csv");
 check(bool(report)&&bool(stress),"reports open");
 report<<std::setprecision(12)<<"host_rate,cutoff_hz,frequency_hz,resonance,gain_db\n";
 stress<<std::setprecision(12)<<"host_rate,mode,samples,peak,recoveries\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(double cutoff:{100.,1000.,8000.})for(double k:{0.,1.9,3.8}){
   for(double hz:{cutoff/2,cutoff,cutoff*2}){
    double db=response(fs,cutoff,hz,k);
    if(k==0&&hz==cutoff)check(std::abs(db+3.01029995664)<.02,"cutoff calibration");
    report<<rate<<','<<cutoff<<','<<hz<<','<<k<<','<<db<<'\n';
   }
  }
  // Low-cutoff asymptotic attenuation, and resonant gain near pole frequency.
  double a=response(fs,100.,4000.,0),b=response(fs,100.,8000.,0);
  check(b-a< -23.&&b-a> -27.,"four-pole slope");
  check(response(fs,1000.,2300.,3.8)>response(fs,1000.,2300.,0)+12.,"resonant feedback");
  for(int mode=0;mode<3;mode++){
   Ladder f;double peak=0;
   for(int i=0;i<fs;i++){
    double hz=20*std::pow((fs*.18)/20, double(i%2048)/2047);
    double k=mode==0?0:mode==1?3.8:((i/127)%2)*3.8;
    double y=f.step(.8*std::sin(i*.128),hz,k,fs);
    check(std::isfinite(y)&&std::abs(y)<32,"sweep instability");
    peak=std::max(peak,std::abs(y));
   }
   check(f.recoveries==0,"sweep emergency recovery");
   stress<<rate<<','<<mode<<','<<fs<<','<<peak<<','<<f.recoveries<<'\n';
  }
  // Actual instrument path; filter choice survives save/restore and program load.
  auto render=[&](int engine){
   MiniLegend p;p.setProgram(0);p.set(FilterEngine,float(engine));
   p.set(Cut,1200);p.set(Res,5);p.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
   std::vector<float> signal;double energy=0;
   for(int b=0;b<128;b++){
    if(b==64)p.set(FilterEngine,float(1-engine));
    p.process(ctx);ctx.numMidiEvents=0;ctx.midi=nullptr;
    for(float x:l){check(std::isfinite(x)&&std::abs(x)<=1,"plugin filter output");signal.push_back(x);energy+=double(x)*x;}
   }
   check(energy>1e-8,"plugin filter silence");return signal;
  };
  auto classic=render(0),ladder=render(1);
  check(classic!=ladder,"filter mode no effect");
  MiniLegend p;p.set(FilterEngine,1);auto state=p.internalSaveState();
  MiniLegend restored;check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(FilterEngine)==1,"filter restore");
  restored.setProgram(4);check(restored.getInt(FilterEngine)==1,"project filter preference");
  std::cout<<"PASS four-pole foundation, cutoff, resonance, sweeps and instrument switch "<<rate<<" Hz\n";
 }
 check(bool(report)&&bool(stress),"report write");
}
