#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Coeff {double dc,low,gain;explicit Coeff(int fs):dc(-std::expm1(-2*pi64*15/fs)),low(-std::expm1(-2*pi64*6000/fs)),gain(-std::expm1(-1./(fs*.005))){}};
struct Stats{double rms=0,peak=0,ns=0,tail=0;std::vector<float> signal;};
Stats render(int rate,int configuration,int mode,int level){
 MiniLegend p;p.setProgram(0);
 p.set(MixerEngine,configuration>=1?1:0);p.set(MixerCalibration,configuration==2?1:0);
 p.set(FilterEngine,configuration==0?0:1);p.set(LadderSaturation,configuration==2?1:0);
 p.set(LadderCompensation,configuration==2?1:0);
 p.set(FeedbackEngine,float(mode));p.set(Feedback,float(level));p.set(Drive,10);p.set(Res,8);
 p.set(OnFeedback,1);p.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 Stats s;double power=0,elapsed=0;
 for(int b=0;b<rate/128/3;b++){
  auto start=std::chrono::steady_clock::now();p.process(ctx);
  elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
  ctx.midi=nullptr;ctx.numMidiEvents=0;
  check(!p.testFeedbackRecoveries()&&!p.testLadderRecoveries()&&!p.testNonlinearRecoveries(),"feedback recovery");
  for(float v:l){check(std::isfinite(v)&&std::abs(v)<=1,"feedback output");s.signal.push_back(v);power+=double(v)*v;s.peak=std::max(s.peak,std::abs(double(v)));}
 }
 check(power>1e-8,"feedback render silent");s.rms=std::sqrt(power/s.signal.size());s.ns=elapsed/s.signal.size();
 // Mute the direct sources AND the feedback switch; then verify settling
 // and mode switching without any residual self-excitation.
 for(int j=0;j<5;j++)p.set(On1+j,0);
 p.set(FeedbackEngine,float(1-mode));
 for(int b=0;b<rate/128;b++){
  p.process(ctx);
  check(!p.testFeedbackRecoveries()&&!p.testLadderRecoveries()&&!p.testNonlinearRecoveries(),"feedback tail recovery");
  for(float v:l){check(std::isfinite(v)&&std::abs(v)<=1,"feedback tail bounds");if(b>=rate/128-10)s.tail+=double(v)*v;}
 }
 check(s.tail<1e-7,"feedback mute leakage");return s;
}
int main(){
 std::ofstream core("feedback-circuit-response.csv"),stress("feedback-circuit-stress.csv"),audio("feedback-circuit-routing.csv");
 check(bool(core)&&bool(stress)&&bool(audio),"report open");
 core<<std::setprecision(12)<<"host_rate,frequency_hz,level,amplitude,rms,peak,gain_db,h3_h1_db\n";
 stress<<std::setprecision(12)<<"host_rate,scenario,samples,peak,tail_rms,recoveries,ns_per_internal_sample\n";
 audio<<std::setprecision(12)<<"host_rate,configuration,level,mode,rms_dbfs,peak_dbfs,tail_energy,ns_per_host_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;Coeff a(fs);
  for(double hz:{20.,100.,1000.,6000.,12000.})for(double gain:{.45,.9})for(double amp:{.01,.8}){
   FeedbackCircuit f;double power=0,peak=0,h1s=0,h1c=0,h3s=0,h3c=0;
   for(int i=0;i<fs;i++){
    double phase=2*pi64*hz*i/fs,y=f.step(amp*std::sin(phase),gain,a.dc,a.low,a.gain);
    check(std::isfinite(y)&&std::abs(y)<=.9/1.6+1e-12,"return bound");
    if(i>=fs/2){power+=y*y;peak=std::max(peak,std::abs(y));h1s+=y*std::sin(phase);h1c+=y*std::cos(phase);h3s+=y*std::sin(3*phase);h3c+=y*std::cos(3*phase);}
   }
   double rms=std::sqrt(power/(fs/2)),h1=std::hypot(h1s,h1c),h3=std::hypot(h3s,h3c);
   check(rms>0&&h1>0&&f.recoveries==0,"response recovery");
   core<<rate<<','<<hz<<','<<gain<<','<<amp<<','<<rms<<','<<peak<<','<<20*std::log10(rms/(amp/std::sqrt(2.)))<<','<<20*std::log10(std::max(1e-15,h3/h1))<<'\n';
  }
  for(int scenario=0;scenario<3;scenario++){
   FeedbackCircuit f;double y=0,peak=0,power=0;
   auto start=std::chrono::steady_clock::now();
   for(int i=0;i<2*fs;i++){
    // Constant input verifies AC coupling; alternating excitation and
    // extreme synthetic recurrence are deliberately separate from plugin tests.
    double input=scenario==0?.8:scenario==1?(i%17-8)*.25:(i<fs?.3*std::sin(i*.1)+3*y:3*y);
    double target=scenario==1?((i/127)%2)*.9:.9;
    if(scenario==2&&i>=fs)target=0.;
    y=f.step(input,target,a.dc,a.low,a.gain);
    check(std::isfinite(y)&&std::abs(y)<=.9/1.6+1e-12,"stress bound");
    peak=std::max(peak,std::abs(y));if(i>=2*fs-fs/10)power+=y*y;
   }
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/(2*fs);
   double tail=std::sqrt(power/(fs/10));
   check(f.recoveries==0&&ns>0&&(scenario==1||tail<1e-7),"return decay");
   stress<<rate<<','<<scenario<<','<<2*fs<<','<<peak<<','<<tail<<','<<f.recoveries<<','<<ns<<'\n';
  }
  for(int cfg=0;cfg<3;cfg++)for(int level:{0,5,10}){
   auto old=render(rate,cfg,0,level),analog=render(rate,cfg,1,level);
   if(level==0)check(old.signal==analog.signal,"zero feedback changed output");
   else check(old.signal!=analog.signal,"analog feedback inactive");
   for(int mode=0;mode<2;mode++){auto& s=mode==0?old:analog;audio<<rate<<','<<cfg<<','<<level<<','<<mode<<','<<20*std::log10(s.rms)<<','<<20*std::log10(s.peak)<<','<<s.tail<<','<<s.ns<<'\n';}
  }
  MiniLegend p;p.set(FeedbackEngine,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(FeedbackEngine)==1,"return state");
  restored.setProgram(4);check(restored.getInt(FeedbackEngine)==1,"project preference");
  std::cout<<"PASS bounded AC feedback, zero equivalence, decay, routing and state at "<<rate<<" Hz\n";
 }
 check(bool(core)&&bool(stress)&&bool(audio),"report write");
}
