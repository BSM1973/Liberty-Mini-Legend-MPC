#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
 std::ofstream timing("contour-foundation-timing.csv"),routing("contour-foundation-routing.csv"),cpu("contour-foundation-cpu.csv");
 check(bool(timing)&&bool(routing)&&bool(cpu),"reports open");
 timing<<std::setprecision(12)<<"host_rate,contour,ms,sustain,attack_samples,decay_samples,release_samples,max_error_ms\n";
 routing<<std::setprecision(12)<<"host_rate,decay_enabled,mode,rms_dbfs,peak_dbfs,tail_energy\n";
 cpu<<std::setprecision(12)<<"host_rate,contour,mode,ns_per_internal_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(int j=0;j<2;j++)for(float ms:{1.f,5.f,50.f,5000.f})for(float sustain:{0.f,.4f,1.f}){
   // Use differing release times to cover the linked and short-release paths.
   float release=j==0?ms:3.f;
   ContourTimes times(fs,ms,ms,release);
   AnalogContour e;e.on();
   auto measure=[&](int stage,bool rising,float target,int expected){
    int n=0;float prev=e.value;
    while(e.stage==stage&&n<=expected+1){
     float v=e.step(times,sustain);++n;
     check(std::isfinite(v)&&v>=0&&v<=1,"contour bounds");
     check(rising?v>=prev:v<=prev,"contour monotonic");
     prev=v;
    }
    check(n==expected&&e.value==target,"contour endpoint or duration");
    return n;
   };
   int expected=int(std::ceil(double(ms)*fs/1000.-1e-9));
   int expectedRelease=int(std::ceil(double(release)*fs/1000.-1e-9));
   int a=measure(1,true,1.f,expected),d=measure(2,false,sustain,expected);
   for(int n=0;n<64;n++)check(e.step(times,sustain)==sustain,"contour sustain");
   e.off();int r=measure(4,false,0.f,expectedRelease);
   check(e.stage==0&&e.step(times,sustain)==0,"contour idle");
   double error=std::max({std::abs(1000.*a/fs-ms),std::abs(1000.*d/fs-ms),std::abs(1000.*r/fs-release)});
   check(error<=1000./fs+1e-9,"contour time error");
   timing<<rate<<','<<j<<','<<ms<<','<<sustain<<','<<a<<','<<d<<','<<r<<','<<error<<'\n';
  }
  // Check interruption/retrigger without resetting the instantaneous value.
  ContourTimes shortTimes(fs,50,80,40);AnalogContour e;e.on();
  for(int n=0;n<fs/100;n++)e.step(shortTimes,.4f);
  float start=e.value;e.off();check(e.value==start&&e.start==start,"release continuity");
  e.step(shortTimes,.4f);start=e.value;e.on();
  check(e.value==start&&e.start==start&&e.step(shortTimes,.4f)>=start,"retrigger continuity");
  for(int j=0;j<2;j++)for(int mode=0;mode<2;mode++){
   Env old;AnalogContour now;ContourTimes times(fs,5,30,30);
   float a=1.f-std::exp(-4.6f/(fs*.005f)),d=1.f-std::exp(-4.6f/(fs*.03f));
   volatile double sink=0;constexpr int count=400000;
   auto start=std::chrono::steady_clock::now();
   for(int n=0;n<count;n++){
    if(n%4096==0){old.on();now.on();}
    if(n%4096==2048){old.off();now.off();}
    sink+=mode?now.step(times,.5f):old.step(a,d,.5f,d);
   }
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
   check(ns>0&&std::isfinite(double(sink)),"contour timing");
   cpu<<rate<<','<<j<<','<<mode<<','<<ns<<'\n';
  }
  // Actual instrument: existing envelopes, linked/short release,
  // mode switching and release through the existing MIDI path.
  for(int decay=0;decay<2;decay++)for(int mode=0;mode<2;mode++){
   MiniLegend p;p.setProgram(0);p.set(ContourEngine,float(mode));p.set(DecayOn,float(decay));
   p.set(AA,100);p.set(FA,100);p.set(AD,200);p.set(FD,200);p.set(AS,40);p.set(FS,40);
   p.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
   double power=0,peak=0,tail=0;int samples=0;
   auto run=[&](int n,const mpc::MidiEvent* event,bool measure){
    ctx.midi=event;ctx.numMidiEvents=event?1:0;
    while(n>0){
     ctx.numFrames=std::min(n,128);p.process(ctx);ctx.midi=nullptr;ctx.numMidiEvents=0;
     for(int k=0;k<ctx.numFrames;k++){
      check(std::isfinite(l[k])&&std::isfinite(r[k])&&std::abs(l[k])<=1&&std::abs(r[k])<=1,"contour audio bounds");
      if(measure){power+=.5*(double(l[k])*l[k]+double(r[k])*r[k]);peak=std::max(peak,std::max(std::abs(double(l[k])),std::abs(double(r[k]))));++samples;}
     }
     n-=ctx.numFrames;
    }
   };
   if(mode){
    // SDK log parameters round-trip through normalized float values.
    // Calculate exact expected boundaries from the effective plain values,
    // not the nominal literals passed to set(). The host processes pairs
    // of internal samples, so observe the last host frame before and the
    // first host frame containing each boundary.
    const double attackMs=p.get(AA),decayMs=p.get(AD);
    const double releaseMs=decay?decayMs:3.;
    check(std::abs(attackMs-100.)<.001&&std::abs(decayMs-200.)<.001,"SDK duration mapping");
    check(p.get(AA)==p.get(FA)&&p.get(AD)==p.get(FD),"matched contour durations");
    const auto count=[&](double ms){return int(std::ceil(ms*fs/1000.*(1.-1e-10)));};
    const int attackSamples=count(attackMs),decaySamples=count(decayMs),releaseSamples=count(releaseMs);
    const int attackFrames=(attackSamples+1)/2;
    const int decayEndFrames=(attackSamples+decaySamples+1)/2;
    const int releaseFrames=(releaseSamples+1)/2;
    auto requireStage=[&](int expected,const char* why){
     for(int j=0;j<2;j++)if(p.testContourStage(j)!=expected){
      std::cerr<<std::setprecision(12)<<"rate="<<rate<<" decayEnabled="<<decay<<" contour="<<j<<" attackMs="<<attackMs<<" decayMs="<<decayMs<<" releaseMs="<<releaseMs<<" expectedStage="<<expected<<" actualStage="<<p.testContourStage(j)<<" value="<<p.testContourValue(j)<<"\n";
      throw std::runtime_error(why);
     }
    };
    run(attackFrames-1,&on,true);
    requireStage(1,"actual attack ended early");
    run(1,nullptr,true);
    requireStage(2,"actual attack duration");
    // An odd internal attack length leaves one internal decay sample
    // in the same host frame. Verify its actual exponential value.
    const int extra=2*attackFrames-attackSamples;
    for(int j=0;j<2;j++){
     const float sustain=p.get(j==0?AS:FS)*.01f;
     const double fraction=(1.-std::exp(-4.6*extra*1000./(fs*decayMs)))/(1.-std::exp(-4.6));
     const float expected=float(1.+(double(sustain)-1.)*fraction);
     check(std::abs(p.testContourValue(j)-expected)<2e-7f,"actual attack endpoint");
    }
    run(decayEndFrames-attackFrames-1,nullptr,true);
    requireStage(2,"actual decay ended early");
    run(1,nullptr,true);
    requireStage(3,"actual decay duration");
    for(int j=0;j<2;j++)check(p.testContourValue(j)==p.get(j==0?AS:FS)*.01f,"actual sustain endpoint");
    run(releaseFrames-1,&off,true);
    requireStage(4,"actual release ended early");
    run(1,nullptr,true);
    requireStage(0,"actual release duration");
    for(int j=0;j<2;j++)check(p.testContourValue(j)==0,"actual release endpoint");
    std::cout<<std::setprecision(12)<<"PASS exact host boundary bracket rate="<<rate<<" attackMs="<<attackMs<<" decayMs="<<decayMs<<" releaseMs="<<releaseMs<<" internal samples="<<attackSamples<<','<<decaySamples<<','<<releaseSamples<<"\n";
   }else{
    run(rate/10,&on,true);
    run(rate/5,nullptr,true);
    run(decay?rate/5:(rate*3+999)/1000,&off,true);
   }
   run(rate,nullptr,false);ctx.numFrames=128;p.process(ctx);
   for(int k=0;k<128;k++)tail+=double(l[k])*l[k]+double(r[k])*r[k];
   check(power>1e-8&&tail<1e-7,"contour audio or tail");
   // A new note and both directions of live mode switching.
   run(rate/20,&on,false);p.set(ContourEngine,float(1-mode));run(rate/20,nullptr,false);
   p.set(ContourEngine,float(mode));run(rate/20,nullptr,false);run(rate,&off,false);
   routing<<rate<<','<<decay<<','<<mode<<','<<10*std::log10(power/samples)<<','<<20*std::log10(peak)<<','<<tail<<'\n';
  }
  MiniLegend p;p.set(ContourEngine,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(ContourEngine)==1,"contour restore");
  restored.setProgram(4);check(restored.getInt(ContourEngine)==1,"contour project preference");
  std::cout<<"PASS calibrated contour durations, continuity, actual MIDI routing and state at "<<rate<<" Hz\n";
 }
 check(bool(timing)&&bool(routing)&&bool(cpu),"report write");
}
