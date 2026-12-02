#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <complex>
#include <chrono>
#include <stdexcept>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct ReferenceLadder300 {
 std::array<double,4> state{};
 double G=0,lastHz=-1,lastFs=0;
 uint64_t recoveries=0;
 double recover(){state={};lastHz=-1;++recoveries;return 0.;}
 double step(double input,double hz,double resonance,double fs){
  hz=std::clamp(hz,20.,fs*.18);
  if(hz!=lastHz||fs!=lastFs){
   constexpr double poleScale=2.2989592227534716; // composite -3 dB at cutoff, k=0
   const double g=poleScale*std::tan(3.14159265358979323846*hz/fs);
   G=g/(1.+g);lastHz=hz;lastFs=fs;
  }
  const double k=std::clamp(resonance,0.,3.8);
  const double G2=G*G,G3=G2*G,G4=G2*G2;
  const double S=(1.-G)*(G3*state[0]+G2*state[1]+G*state[2]+state[3]);
  double y=(input-k*S)/(1.+k*G4);
  for(double& z:state){
   const double v=G*(y-z);y=v+z;z=y+v;
  }
  // Emergency finite-state recovery only; normal operation is not clipped.
  if(!std::isfinite(y))return recover();
  for(double z:state)if(!std::isfinite(z)||std::abs(z)>128.)return recover();
  return y;
 }
};

double theoretical(double hz,double cutoff,double k,int fs){
 double r=std::tan(pi64*hz/fs)/(2.2989592227534716*std::tan(pi64*cutoff/fs));
 auto z=std::complex<double>(1,r);
 return -20*std::log10(std::abs(z*z*z*z+k));
}
double response(int fs,double cutoff,double hz,double k){
 Ladder f;double in=0,out=0;
 int n=fs; // one second, coherent integer Hz, discard 0.5 s
 for(int i=0;i<n;i++){
  double x=.0001*std::sin(2*pi64*hz*i/fs),y=f.step(x,cutoff,k,fs);
  if(i>=n/2){in+=x*x;out+=y*y;}
 }
 check(f.recoveries==0&&out>0&&std::isfinite(out),"response recovery");
 return 10*std::log10(out/in);
}
int main(){
 std::ofstream map("ladder-cutoff-map.csv"),comp("ladder-compensation.csv"),mod("ladder-modulation.csv"),cpu("ladder-cpu.csv");
 check(bool(map)&&bool(comp)&&bool(mod)&&bool(cpu),"reports open");
 map<<std::setprecision(12)<<"host_rate,cutoff_hz,frequency_hz,resonance,gain_db,theoretical_db,error_db\n";
 comp<<std::setprecision(12)<<"host_rate,resonance,dc_gain_db,compensated_dc_db,makeup_db\n";
 mod<<std::setprecision(12)<<"host_rate,scenario,expected_hz,measured_hz,expected_k,measured_k,recoveries\n";
 cpu<<std::setprecision(12)<<"host_rate,scenario,version,ns_per_internal_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(double cutoff:{40.,100.,1000.,4000.,8000.})for(double k:{0.,.95,1.9,2.85,3.8})for(double ratio:{.5,1.,2.,3.}){
   double hz=cutoff*ratio;
   double db=response(fs,cutoff,hz,k),expected=theoretical(hz,cutoff,k,fs);
   if(std::abs(db-expected)>.05)std::cerr<<"map rate "<<rate<<" cutoff "<<cutoff<<" hz "<<hz<<" k "<<k<<" error "<<db-expected<<"\n";
   check(std::abs(db-expected)<.05,"response map tolerance");
   map<<rate<<','<<cutoff<<','<<hz<<','<<k<<','<<db<<','<<expected<<','<<db-expected<<'\n';
  }
  for(double k:{0.,.95,1.9,2.85,3.8}){
   Ladder f;double y=0;
   for(int i=0;i<fs;i++)y=f.step(.1,1000,k,fs);
   double gain=LadderControls::compensation(k,1);
   check(std::abs(y-.1/(1+k))<1e-8&&f.recoveries==0,"DC response");
   check(gain>=1&&gain<=1.95&&gain/(1+k)<=1,"bounded makeup");
   comp<<rate<<','<<k<<','<<20*std::log10(y/.1)<<','<<20*std::log10(y*gain/.1)<<','<<20*std::log10(gain)<<'\n';
  }
  // Check monotone base smoothing, exact target after settling, neutral compensation.
  LadderControls ctl;float alpha=1-std::exp(-1.f/(fs*.005f)),ramp=1.f/(fs*.020f);
  ctl.step(100,0,false,alpha,ramp);
  for(int n=0;n<fs/5;n++){
   float prev=ctl.cutoff,prevK=ctl.res;ctl.step(8000,3.8,true,alpha,ramp);
   check(ctl.cutoff>=prev&&ctl.cutoff<=8000&&ctl.res>=prevK&&ctl.res<=3.8f,"base smoothing");
  }
  if(ctl.cutoff!=8000||ctl.res!=3.8f||ctl.comp!=1)
   std::cerr<<std::setprecision(12)<<"smoothing rate="<<rate<<" cutoff="<<ctl.cutoff<<" k="<<ctl.res<<" comp="<<ctl.comp<<"\n";
  check(ctl.cutoff==8000&&ctl.res==3.8f&&ctl.comp==1,"smoothing settled");
  // Exercise downward and subsequent upward transitions, including extremes.
  for(float hz:{20.f,18000.f,100.f}){
   float k=hz==18000.f?3.8f:0.f;bool makeup=k>0;
   for(int n=0;n<fs/5;n++){
    float prev=ctl.cutoff,prevK=ctl.res;
    ctl.step(hz,k,makeup,alpha,ramp);
    check(ctl.cutoff>=std::min(prev,hz)&&ctl.cutoff<=std::max(prev,hz),"cutoff monotonic");
    check(ctl.res>=std::min(prevK,k)&&ctl.res<=std::max(prevK,k),"resonance monotonic");
   }
   check(ctl.cutoff==hz&&ctl.res==k&&ctl.comp==(makeup?1.f:0.f),"bidirectional smoothing settled");
   check(ctl.cutoffState==double(hz)&&ctl.resState==double(k),"accumulators settled");
  }
  // Actual instrument paths: base, keyboard tracking, CC1 to cutoff/resonance,
  // and changed controls. No test-only bypass of the DSP.
  for(int scenario=0;scenario<5;scenario++){
   MiniLegend p;p.setProgram(0);p.set(FilterEngine,1);p.set(Cut,1000);p.set(Res,2);p.set(Contour,0);p.set(Tracking,0);p.set(FilterMod,0);p.set(Glide,0);
   if(scenario==1)p.set(Tracking,100);
   if(scenario==2||scenario==3){p.set(matrixParam(0,MatrixOn),1);p.set(matrixParam(0,MatrixSource),8);p.set(matrixParam(0,MatrixDest),scenario==2?1:3);p.set(matrixParam(0,MatrixDepth),50);}
   p.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   mpc::MidiEvent events[]={mpc::MidiEvent::noteOn(0,scenario==1?72:60,100),mpc::MidiEvent::cc(0,1,127)};
   ctx.midi=events;ctx.numMidiEvents=2;
   for(int b=0;b<rate/128;b++){
    if(scenario==4&&b==20){p.set(Cut,4000);p.set(Res,8);p.set(LadderCompensation,1);}
    p.process(ctx);ctx.numMidiEvents=0;ctx.midi=nullptr;
    for(float x:l)check(std::isfinite(x)&&std::abs(x)<=1,"modulated output");
   }
   double hz=scenario==1||scenario==2?2000:scenario==4?4000:1000;
   double k=scenario==3?1.71:scenario==4?3.04:.76;
   if(std::abs(p.testLadderHz()-hz)>.5||std::abs(p.testLadderK()-k)>.001)std::cerr<<"mod "<<scenario<<" "<<p.testLadderHz()<<" "<<p.testLadderK()<<"\n";
   check(std::abs(p.testLadderHz()-hz)<.5&&std::abs(p.testLadderK()-k)<.001&&p.testLadderRecoveries()==0,"modulation routing");
   mod<<rate<<','<<scenario<<','<<hz<<','<<p.testLadderHz()<<','<<k<<','<<p.testLadderK()<<','<<p.testLadderRecoveries()<<'\n';
  }
  // Cache changes must preserve the numerical core exactly.
  Ladder current;ReferenceLadder300 ref;
  for(int i=0;i<100000;i++){
   double hz=40+(i/16)%18000,k=(i%39)*.1,x=std::sin(i*.1);
   check(current.step(x,hz,k,fs)==ref.step(x,hz,k,fs),"cached ladder changed response");
  }
  for(int scenario=0;scenario<2;scenario++)for(int version=0;version<2;version++){
   Ladder now;ReferenceLadder300 before;volatile double sink=0;
   constexpr int count=400000;auto start=std::chrono::steady_clock::now();
   for(int i=0;i<count;i++){
    double hz=scenario==0?1000:100+(i%8000),x=(i%13)*.02-.12;
    sink+=version==0?before.step(x,hz,2,fs):now.step(x,hz,2,fs);
   }
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
   check(ns>0&&std::isfinite(double(sink)),"timing");
   cpu<<rate<<','<<scenario<<','<<version<<','<<ns<<'\n';
  }
  MiniLegend p;p.set(LadderCompensation,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(LadderCompensation)==1,"compensation state");
  restored.setProgram(4);check(restored.getInt(LadderCompensation)==1,"project preference");
  std::cout<<"PASS cutoff map, DC compensation, base controls, modulation and exact core at "<<rate<<" Hz\n";
 }
 check(bool(map)&&bool(comp)&&bool(mod)&&bool(cpu),"report write");
}
