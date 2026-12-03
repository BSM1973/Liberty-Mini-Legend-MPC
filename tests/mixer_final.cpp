#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct ReferenceNoise403 {
 static constexpr int bands=13;
 std::array<double,bands> state{},alpha{},weight{};
 double rate=0,scale=0;
 void configure(double fs){
  if(rate==fs)return;
  rate=fs;state={};
  for(int j=0;j<bands;j++){
   const double hz=10.*double(1u<<j);
   alpha[j]=-std::expm1(-2.*3.14159265358979323846*hz/fs);
   weight[j]=std::sqrt(10./hz);
  }
  double variance=0;
  for(int j=0;j<bands;j++)for(int k=0;k<bands;k++)
   variance+=weight[j]*weight[k]*alpha[j]*alpha[k]/(alpha[j]+alpha[k]-alpha[j]*alpha[k]);
  scale=.25/std::sqrt(variance/3.);
 }
 float step(float white,bool rose){
  double sum=0;
  for(int j=0;j<bands;j++){
   state[j]+=alpha[j]*(double(white)-state[j]);
   sum+=weight[j]*state[j];
  }
  return rose?float(std::clamp(scale*sum,-1.,1.)):float(double(white)*.43301270189221932338);
 }
};

float white(uint32_t& rng){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(double(rng)/4294967295.0*2.0-1.0);}
struct Stats {double rms=0,peak=0,ns=0;};
void config(MiniLegend& p,int mode){
 bool full=mode==5||mode==6;
 p.set(MixerEngine,mode==1||mode==2||mode==4||full?1:0);
 p.set(MixerCalibration,mode==2||mode==4||full?1:0);
 p.set(FeedbackEngine,mode==3||mode==4||full?1:0);
 p.set(NoiseEngine,mode==6||mode==7?1:0);
 p.set(FilterEngine,full?1:0);p.set(LadderSaturation,full?1:0);p.set(LadderCompensation,full?1:0);
 p.set(VcoEngine,full?1:0);p.set(VcoBehaviour,full?2:0);p.set(VcoCharacter,full?1:0);
}
Stats render(MiniLegend& p,int rate,int program,int mode){
 p.setProgram(program);config(p,mode);p.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 Stats s;double power=0,elapsed=0;int samples=0;
 for(int b=0;b<rate/128/4;b++){
  auto start=std::chrono::steady_clock::now();p.process(ctx);
  elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
  ctx.midi=nullptr;ctx.numMidiEvents=0;
  if(p.testLadderRecoveries()||p.testNonlinearRecoveries()||p.testFeedbackRecoveries()){
   std::cerr<<"recovery rate="<<rate<<" program="<<program<<" mode="<<mode<<" block="<<b<<"\n";throw std::runtime_error("combined recovery");
  }
  for(int n=0;n<128;n++){
   check(std::isfinite(l[n])&&std::isfinite(r[n])&&std::abs(l[n])<=1&&std::abs(r[n])<=1,"factory output bounds");
   power+=.5*(double(l[n])*l[n]+double(r[n])*r[n]);s.peak=std::max(s.peak,std::max(std::abs(double(l[n])),std::abs(double(r[n]))));++samples;
  }
 }
 if(power<1e-8){std::cerr<<"silent rate="<<rate<<" program="<<program<<" mode="<<mode<<"\n";throw std::runtime_error("combined factory silent");}
 s.rms=std::sqrt(power/samples);s.ns=elapsed/samples;return s;
}
int main(){
 std::ofstream factory("mixer-final-factory.csv"),stress("mixer-final-stress.csv"),cpu("mixer-final-noise-cpu.csv");
 check(bool(factory)&&bool(stress)&&bool(cpu),"reports open");
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,relative_rms_db,ns_per_host_sample\n";
 stress<<std::setprecision(12)<<"host_rate,block_size,blocks,peak,energy,muted_tail_energy,recoveries\n";
 cpu<<std::setprecision(12)<<"host_rate,color,version,ns_per_internal_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  // Exact equivalence across repeated color changes, including pink
  // filter state evolution during white mode.
  ReferenceNoise403 before;PrecisionNoise now;before.configure(fs);now.configure(fs);uint32_t rng=1234567;
  for(int n=0;n<200000;n++){
   float w=white(rng);bool rose=(n/137)%2!=0;
   check(before.step(w,rose)==now.step(w,rose),"noise optimization changed output");
   check(before.state==now.state,"noise optimization changed pink state");
  }
  for(int color=0;color<2;color++)for(int version=0;version<2;version++){
   ReferenceNoise403 ref;PrecisionNoise opt;ref.configure(fs);opt.configure(fs);uint32_t seed=1234567;volatile double sink=0;
   constexpr int count=400000;auto start=std::chrono::steady_clock::now();
   if(version==0)for(int n=0;n<count;n++)sink+=ref.step(white(seed),color!=0);
   else for(int n=0;n<count;n++)sink+=opt.step(white(seed),color!=0);
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
   check(ns>0&&std::isfinite(double(sink)),"noise timing");cpu<<rate<<','<<color<<','<<version<<','<<ns<<'\n';
  }
  MiniLegend p;check(p.numParams()==Count&&p.numPrograms()==201,"factory count");
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<8;mode++){
    auto s=render(p,rate,program,mode);if(mode==0)ref=s.rms;
    check(s.rms>0&&ref>0&&s.ns>0,"factory stats");
    factory<<rate<<','<<program<<','<<mode<<','<<20*std::log10(s.rms)<<','<<20*std::log10(s.peak)<<','<<20*std::log10(s.rms/ref)<<','<<s.ns<<'\n';
   }
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);config(p,6);p.prepare(rate,size);
   std::vector<float> l(size),r(size);float* outputs[]={l.data(),r.data()};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=size;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,60,100),off=mpc::MidiEvent::cc(0,123,0);
   double peak=0,power=0,tail=0;uint64_t recoveries=0;
   int activeBlocks=360,tailBlocks=rate/size;
   for(int b=0;b<activeBlocks+tailBlocks;b++){
    if(b<activeBlocks){
     config(p,(b/31)%8);
     p.set(Cut,float(20*std::pow(900.,double(b%47)/46.)));p.set(Res,float(b%11));
     p.set(Drive,float(b%11));p.set(Feedback,float((b/7)%11));p.set(Noise,float((b/3)%11));p.set(NoiseType,float((b/17)%2));
     p.set(V1,float(b%11));p.set(V2,float((b/2)%11));p.set(V3,float((b/3)%11));
     for(int j=0;j<5;j++)p.set(On1+j,float((b/(11+j*2))%2));
    }else if(b==activeBlocks){
     for(int j=0;j<5;j++)p.set(On1+j,0);
     p.set(Feedback,0);config(p,6);
    }
    ctx.midi=b==0?&on:b==activeBlocks?&off:nullptr;ctx.numMidiEvents=b==0||b==activeBlocks?1:0;
    p.process(ctx);
    recoveries+=p.testLadderRecoveries()+p.testNonlinearRecoveries()+p.testFeedbackRecoveries();
    for(int n=0;n<size;n++){
     check(std::isfinite(l[n])&&std::isfinite(r[n])&&std::abs(l[n])<=1&&std::abs(r[n])<=1,"combined stress bounds");
     peak=std::max(peak,std::max(std::abs(double(l[n])),std::abs(double(r[n]))));
     double energy=.5*(double(l[n])*l[n]+double(r[n])*r[n]);power+=energy;
     if(b>=activeBlocks+tailBlocks-10)tail+=energy;
    }
   }
   if(recoveries||power<=1e-8||tail>=1e-7)std::cerr<<"stress rate="<<rate<<" size="<<size<<" energy="<<power<<" tail="<<tail<<" recoveries="<<recoveries<<"\n";
   check(power>1e-8&&recoveries==0&&tail<1e-7,"combined stress or mute tail");
   stress<<rate<<','<<size<<','<<activeBlocks+tailBlocks<<','<<peak<<','<<power<<','<<tail<<','<<recoveries<<'\n';
  }
  // Project settings are independent of program changes.
  MiniLegend saved;config(saved,6);auto state=saved.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size()),"combined state restore");
  restored.setProgram(4);
  for(int id:{MixerEngine,MixerCalibration,FeedbackEngine,NoiseEngine,FilterEngine,LadderSaturation,LadderCompensation,VcoEngine,VcoCharacter})check(restored.getInt(id)==1,"combined project setting");
  check(restored.getInt(VcoBehaviour)==2,"thermal project setting");
  std::cout<<"PASS 201 factory programs in eight mixer configurations, combined stress, exact noise optimization and state at "<<rate<<" Hz\n";
 }
 check(bool(factory)&&bool(stress)&&bool(cpu),"reports write");
}
