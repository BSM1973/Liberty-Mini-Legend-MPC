#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Host {
 float l[128]{},r[128]{};float* out[2]={l,r};mpc::ProcessContext c{};
 Host(int rate){c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;}
 void run(MiniLegend& p,const mpc::MidiEvent* e=nullptr){
  c.midi=e;c.numMidiEvents=e?1:0;p.process(c);c.midi=nullptr;c.numMidiEvents=0;
  check(!p.testLadderRecoveries()&&!p.testNonlinearRecoveries(),"vintage ladder recovery");
  for(int k=0;k<c.numFrames;k++)check(std::isfinite(l[k])&&std::isfinite(r[k])&&std::abs(l[k])<=1&&std::abs(r[k])<=1,"vintage audio bounds");
 }
};
int main(){
 std::ofstream curves("vintage-contour-curves.csv"),midi("vintage-contour-midi.csv"),factory("vintage-contour-factory.csv");
 check(bool(curves)&&bool(midi)&&bool(factory),"vintage reports open");
 curves<<std::setprecision(12)<<"host_rate,contour,ms,stage,profile,samples,mid_fraction,expected_mid_fraction\n";
 midi<<std::setprecision(12)<<"host_rate,legato,progress_before,progress_after,release_value\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,delta_db,ns_per_host_sample\n";
 for(int rate:{44100,48000,96000}){
  const int fs=2*rate;
  for(int j=0;j<2;j++)for(float ms:{1.f,50.f,500.f,5000.f})for(int mode=0;mode<2;mode++){
   const std::array<double,3> k=mode?(j?std::array<double,3>{2.2,4.0,5.4}:std::array<double,3>{1.6,5.8,6.2}):std::array<double,3>{4.6,4.6,4.6};
   const auto t=mode?vintageTimes(fs,ms,ms,ms,j!=0):ContourTimes(fs,ms,ms,ms);
   const int count=int(std::ceil(double(ms)*fs/1000.-1e-9));
   AnalogContour e;e.on();constexpr float s=.4f;
   for(int stage:{1,2,4}){
    if(stage==4)e.off();
    check(e.stage==stage,"vintage segment start");
    const double from=e.value,to=stage==1?1.:stage==2?double(s):0.;
    const int mid=count/2;double measured=0,expected=0;float last=e.value;
    for(int n=1;n<=count;n++){
     const float v=e.step(t,s);check(std::isfinite(v)&&v>=0&&v<=1,"vintage envelope bounds");
     check(stage==1?v>=last:v<=last,"vintage monotonicity");
     if(n==mid){
      measured=(v-from)/(to-from);
      const double u=double(n)*1000./(fs*ms),shape=k[stage==1?0:stage==2?1:2];
      expected=-std::expm1(-shape*u)/-std::expm1(-shape);
      check(std::abs(measured-expected)<2e-6,"vintage analytic midpoint");
     }
     if(n<count)check(e.stage==stage,"vintage segment early endpoint");
     last=v;
    }
    check(e.stage==(stage==1?2:stage==2?3:0)&&e.value==float(to),"vintage segment endpoint");
    curves<<rate<<','<<j<<','<<ms<<','<<stage<<','<<mode<<','<<count<<','<<measured<<','<<expected<<'\n';
   }
  }
  for(int legato=0;legato<2;legato++){
   MiniLegend p;p.setProgram(0);p.set(ContourEngine,1);p.set(ContourCurve,1);p.set(FilterEngine,1);p.set(LadderSaturation,1);
   p.set(Legato,float(legato));p.set(Priority,2);p.set(AA,1000);p.set(FA,1000);p.set(AD,80);p.set(FD,80);p.set(DecayOn,1);p.prepare(rate,128);
   Host h(rate);auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,52,100),offA=mpc::MidiEvent::noteOff(0,48),offB=mpc::MidiEvent::noteOff(0,52);
   h.run(p,&a);for(int i=0;i<8;i++)h.run(p);
   const double before=p.testVintageProgress(0);const float value=p.testVintageValue(0);
   h.run(p,&b);const double after=p.testVintageProgress(0);
   check(p.testVintageStage(0)==1&&p.testVintageStage(1)==1,"vintage overlapping note stage");
   check(legato?after>before:after<before,"vintage legato/retrigger");
   check(p.testVintageValue(0)>=value,"vintage retrigger continuity");
   p.set(AA,200);p.set(FA,300);p.set(ContourCurve,0);h.run(p);p.set(ContourCurve,1);h.run(p);
   h.run(p,&offA);check(p.testVintageStage(0)!=4,"held note release");
   h.run(p,&offB);check(p.testVintageStage(0)==4,"last note release");
   for(int i=0;i<rate/128+1;i++)h.run(p);
   check(p.testVintageStage(0)==0&&p.testVintageStage(1)==0&&p.testVintageValue(0)==0&&p.testVintageValue(1)==0,"vintage exact idle");
   midi<<rate<<','<<legato<<','<<before<<','<<after<<','<<p.testVintageValue(0)<<'\n';
   auto state=p.internalSaveState();MiniLegend restored;check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(ContourEngine)==1&&restored.getInt(ContourCurve)==1,"vintage state");
   restored.setProgram(4);check(restored.getInt(ContourCurve)==1,"vintage project preference");
  }
  MiniLegend p;Host h(rate);auto on=mpc::MidiEvent::noteOn(0,48,100);
  for(int program=0;program<201;program++){
   double reference=0;
   for(int mode=0;mode<3;mode++){
    p.setProgram(program);p.set(ContourEngine,mode?1:0);p.set(ContourCurve,mode==2?1:0);
    p.set(FilterEngine,1);p.set(LadderSaturation,1);p.prepare(rate,128);
    double power=0,peak=0,elapsed=0;int samples=0;
    for(int b=0;b<rate/128/4;b++){
     auto start=std::chrono::steady_clock::now();h.run(p,b==0?&on:nullptr);
     elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
     for(int n=0;n<128;n++){power+=.5*(double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n]);peak=std::max(peak,std::max(std::abs(double(h.l[n])),std::abs(double(h.r[n]))));++samples;}
    }
    if(power<=1e-8||elapsed<=0){std::cerr<<"vintage silent or invalid timing "<<rate<<" "<<program<<" "<<mode<<"\n";throw std::runtime_error("vintage factory");}
    double db=10*std::log10(power/samples);if(mode==0)reference=db;
    factory<<rate<<','<<program<<','<<mode<<','<<db<<','<<20*std::log10(peak)<<','<<db-reference<<','<<elapsed/samples<<'\n';
   }
  }
  std::cout<<"PASS vintage curves, MIDI and 603 factory renders at "<<rate<<" Hz\n";
 }
 check(bool(curves)&&bool(midi)&&bool(factory),"vintage report write");
}
