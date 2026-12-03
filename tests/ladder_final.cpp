#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <complex>
#include <chrono>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
double coeff(double hz,int fs){
 double g=2.2989592227534716*std::tan(pi64*std::clamp(hz,20.,fs*.18)/fs);return g/(1.+g);
}
struct ReferenceNonlinear302 {
 std::array<double,4> state{};
 static constexpr std::array<double,4> drive{.8,1.,1.15,1.3};
 uint64_t recoveries=0;
 int maxIterations=0;
 double maxResidual=0;
 struct Eval {std::array<double,4> y{};double derivative=1;};
 Eval evaluate(double input,double G)const{
  Eval e;double u=input;
  for(int j=0;j<4;j++){
   const double v=drive[j]*u,inv=1./std::sqrt(1.+v*v);
   u=(1.-G)*state[j]+G*u*inv;
   e.y[j]=u;e.derivative*=G*inv*inv*inv;
  }
  return e;
 }
 double recover(){state={};++recoveries;return 0.;}
 double step(double input,double G,double resonance){
  const double k=std::clamp(resonance,0.,3.8);
  const double a=(1.-G)*state[3],b=G/drive[3];
  double lo=input-k*(a+b),hi=input-k*(a-b),u=std::clamp(input,lo,hi);
  const double tolerance=1e-10*(1.+std::abs(input));
  Eval e;double residual=0;int n=0;
  for(;n<32;n++){
   e=evaluate(u,G);residual=u+k*e.y[3]-input;
   if(!std::isfinite(residual))return recover();
   if(std::abs(residual)<=tolerance)break;
   if(residual>0)hi=u;else lo=u;
   const double next=u-residual/(1.+k*e.derivative);
   u=next>lo&&next<hi?next:(lo+hi)*.5;
  }
  if(n==32)return recover();
  maxIterations=std::max(maxIterations,n+1);
  maxResidual=std::max(maxResidual,std::abs(residual));
  for(int j=0;j<4;j++){
   state[j]=2.*e.y[j]-state[j];
   if(!std::isfinite(state[j])||std::abs(state[j])>128.)return recover();
  }
  return e.y[3];
 }
};

struct Stats{double rms=0,peak=0,ns=0;};
Stats render(MiniLegend& p,int rate,int program,int mode){
 p.setProgram(program);
 p.set(FilterEngine,mode==0?0:1);
 p.set(LadderCompensation,mode==2||mode==4||mode==5?1:0);
 p.set(LadderSaturation,mode>=3?1:0);
 p.set(VcoEngine,mode==5?1:0);
 p.set(VcoBehaviour,mode==5?2:0);
 p.set(VcoCharacter,mode==5?1:0);
 p.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 Stats s;double power=0,elapsed=0;int samples=0;
 for(int b=0;b<rate/128/4;b++){
  auto start=std::chrono::steady_clock::now();p.process(ctx);
  elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
  ctx.midi=nullptr;ctx.numMidiEvents=0;
  if(p.testLadderRecoveries()||p.testNonlinearRecoveries()){
   std::cerr<<"recovery rate="<<rate<<" program="<<program<<" mode="<<mode<<" block="<<b<<"\n";throw std::runtime_error("factory filter recovery");
  }
  for(int n=0;n<128;n++){
   check(std::isfinite(l[n])&&std::isfinite(r[n])&&std::abs(l[n])<=1&&std::abs(r[n])<=1,"factory output bounds");
   power+=.5*(double(l[n])*l[n]+double(r[n])*r[n]);s.peak=std::max(s.peak,std::max(std::abs(double(l[n])),std::abs(double(r[n]))));++samples;
  }
 }
 if(power<1e-8){std::cerr<<"silent rate="<<rate<<" program="<<program<<" mode="<<mode<<"\n";throw std::runtime_error("factory silent");}
 s.rms=std::sqrt(power/samples);s.ns=elapsed/samples;return s;
}
int main(){
 std::ofstream factory("ladder-final-factory.csv"),stress("ladder-final-stress.csv"),poles("ladder-pole-study.csv"),stages("ladder-stage-check.csv"),cpu("ladder-solver-cpu.csv");
 check(bool(factory)&&bool(stress)&&bool(poles)&&bool(stages)&&bool(cpu),"reports open");
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,relative_rms_db,ns_per_host_sample\n";
 stress<<std::setprecision(12)<<"host_rate,block_size,blocks,peak,energy,recoveries\n";
 poles<<std::setprecision(12)<<"host_rate,cutoff_hz,resonance,max_pole_radius,dominant_frequency_hz\n";
 stages<<std::setprecision(12)<<"host_rate,stage,input,drive,static_output,derivative\n";
 cpu<<std::setprecision(12)<<"host_rate,resonance,version,ns_per_internal_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  // Small-signal mathematical study only, never raise production feedback.
  for(double hz:{40.,1000.,8000.})for(double k:{0.,1.9,3.8,4.,4.2}){
   double g=2.2989592227534716*std::tan(pi64*hz/fs),radius=0,freq=0;
   for(int n=0;n<4;n++){
    auto p=std::complex<double>(-1,0)+std::polar(std::pow(k,.25),(2*n+1)*pi64/4);
    auto z=(1.+g*p)/(1.-g*p);double a=std::abs(z);
    if(a>radius){radius=a;freq=std::abs(std::arg(z))*fs/(2*pi64);}
   }
   check(k<4?radius<1:k==4?std::abs(radius-1)<1e-12:radius>1,"linear pole stability");
   poles<<rate<<','<<hz<<','<<k<<','<<radius<<','<<freq<<'\n';
  }
  // With zero integrator state, compare every stage against the static law.
  // G=1 is a test-only limit; the production coefficient remains bounded.
  for(double x:{-.8,-.1,0.,.1,.8,2.}){
   NonlinearLadder f;auto e=f.evaluate(x,1.);double u=x,product=1;
   for(int j=0;j<4;j++){
    double d=NonlinearLadder::drive[j],v=d*u,den=std::sqrt(1.+v*v),y=u/den,der=1./(den*den*den);
    check(std::abs(y-e.y[j])<1e-12&&std::abs(y)<=1./d&&der>0&&der<=1,"stage law");
    stages<<rate<<','<<j+1<<','<<u<<','<<d<<','<<y<<','<<der<<'\n';u=y;product*=der;
   }
   check(std::abs(product-e.derivative)<1e-12,"stage derivative");
  }
  for(double k:{0.,1.9,3.8}){
   ReferenceNonlinear302 before;NonlinearLadder now;
   for(int n=0;n<60000;n++){
    double g=coeff(40+(n/16)%18000,fs),x=.8*std::sin(n*.137);
    check(before.step(x,g,k)==now.step(x,g,k),"solver optimization changed output");
   }
   check(now.recoveries==0&&before.recoveries==0,"solver comparison recovery");
   for(int version=0;version<2;version++){
    ReferenceNonlinear302 ref;NonlinearLadder opt;volatile double sink=0;
    double g=coeff(1000,fs);constexpr int count=200000;
    auto start=std::chrono::steady_clock::now();
    if(version==0)for(int n=0;n<count;n++)sink+=ref.step((n%31)*.04-.6,g,k);
    else for(int n=0;n<count;n++)sink+=opt.step((n%31)*.04-.6,g,k);
    double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
    check(ns>0&&std::isfinite(double(sink))&&opt.recoveries==0&&ref.recoveries==0,"solver timing");
    cpu<<rate<<','<<k<<','<<version<<','<<ns<<'\n';
   }
  }
  MiniLegend p;check(p.numParams()==Count&&p.numPrograms()==201,"factory count");
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<6;mode++){
    auto s=render(p,rate,program,mode);if(mode==0)ref=s.rms;
    check(s.rms>0&&ref>0&&s.ns>0,"factory stats");
    factory<<rate<<','<<program<<','<<mode<<','<<20*std::log10(s.rms)<<','<<20*std::log10(s.peak)<<','<<20*std::log10(s.rms/ref)<<','<<s.ns<<'\n';
   }
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);p.prepare(rate,size);
   std::vector<float> l(size),r(size);float* outputs[]={l.data(),r.data()};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=size;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,60,100),off=mpc::MidiEvent::cc(0,123,0);
   double peak=0,power=0;uint64_t recoveries=0;
   for(int b=0;b<360;b++){
    if(b<300){
     p.set(FilterEngine,float((b/41)%2));p.set(LadderSaturation,float((b/17)%2));p.set(LadderCompensation,float((b/11)%2));
     p.set(Cut,float(20*std::pow(900.,double(b%47)/46.)));p.set(Res,float(b%11));p.set(Contour,float(b%10));
     p.set(Tracking,float((b%3)*50));p.set(VcoEngine,float((b/29)%2));
    }
    ctx.midi=b==0?&on:b==300?&off:nullptr;ctx.numMidiEvents=b==0||b==300?1:0;
    p.process(ctx);
    recoveries+=p.testLadderRecoveries()+p.testNonlinearRecoveries();
    for(int n=0;n<size;n++){
     check(std::isfinite(l[n])&&std::isfinite(r[n])&&std::abs(l[n])<=1&&std::abs(r[n])<=1,"stress bounds");
     peak=std::max(peak,std::max(std::abs(double(l[n])),std::abs(double(r[n]))));power+=.5*(double(l[n])*l[n]+double(r[n])*r[n]);
    }
   }
   check(power>1e-8&&recoveries==0,"stress recovery or silence");
   stress<<rate<<','<<size<<",360,"<<peak<<','<<power<<','<<recoveries<<'\n';
  }
  std::cout<<"PASS 201 factory programs in six configurations, four stage law, pole study, exact solver and stress "<<rate<<" Hz\n";
 }
 check(bool(factory)&&bool(stress)&&bool(poles)&&bool(stages)&&bool(cpu),"reports write");
}
