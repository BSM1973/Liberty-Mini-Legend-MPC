#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
#include <filesystem>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
float transfer(float x,float env,float drive,int mode){return mode?AnalogVca::step(x,env,drive):clip(x*env*drive);}
struct Host {
 float l[128]{},r[128]{};float* out[2]={l,r};mpc::ProcessContext c{};
 Host(int rate){c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;}
 void run(MiniLegend& p,const mpc::MidiEvent* e=nullptr){
  c.midi=e;c.numMidiEvents=e?1:0;p.process(c);c.midi=nullptr;c.numMidiEvents=0;
  check(!p.testLadderRecoveries()&&!p.testNonlinearRecoveries()&&!p.testFeedbackRecoveries(),"VCA filter recovery");
  for(int k=0;k<c.numFrames;k++)check(std::isfinite(l[k])&&std::isfinite(r[k])&&std::abs(l[k])<=1&&std::abs(r[k])<=1,"VCA output bounds");
 }
};
void bytes(std::ofstream& f,uint32_t v,int n){for(int i=0;i<n;i++)f.put(char((v>>(8*i))&255));}
void wav(const std::string& path,const std::vector<float>& data){
 std::ofstream f(path,std::ios::binary);check(bool(f),"VCA WAV open");
 f.write("RIFF",4);bytes(f,uint32_t(36+data.size()*2),4);f.write("WAVEfmt ",8);bytes(f,16,4);bytes(f,1,2);bytes(f,2,2);
 bytes(f,48000,4);bytes(f,192000,4);bytes(f,4,2);bytes(f,16,2);f.write("data",4);bytes(f,uint32_t(data.size()*2),4);
 for(float v:data)bytes(f,uint16_t(int16_t(std::lround(std::clamp(v,-1.f,1.f)*32767.f))),2);
 check(bool(f),"VCA WAV write");
}
int main(){
 std::ofstream tr("vca-transfer.csv"),harm("vca-harmonics.csv"),routing("vca-routing.csv"),factory("vca-factory.csv");
 check(bool(tr)&&bool(harm)&&bool(routing)&&bool(factory),"VCA report open");
 std::filesystem::create_directories("vca-listening");
 tr<<std::setprecision(12)<<"host_rate,mode,drive,envelope,input,output\n";
 harm<<std::setprecision(12)<<"host_rate,mode,drive,input_peak,frequency_hz,fundamental,thd,peak,dc\n";
 routing<<std::setprecision(12)<<"host_rate,contour,mode,rms_dbfs,peak_dbfs,tail_energy\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,delta_db,ns_per_host_sample\n";
 for(int rate:{44100,48000,96000}){
  for(int mode=0;mode<2;mode++)for(float drive:{1.f,2.f,3.f})for(float env:{0.f,.1f,.4f,.7f,1.f}){
   float prev=-1;
   for(float x:{-2.f,-.5f,0.f,.5f,2.f}){
    float y=transfer(x,env,drive,mode);
    check(std::isfinite(y)&&std::abs(y)<=1&&y>=prev,"VCA transfer bounds or monotonicity");
    if(mode)check(std::abs(y)<=AnalogVca::headroom&&std::abs(y+transfer(-x,env,drive,mode))<1e-7,"VCA headroom or symmetry");
    if(env==0)check(y==0,"VCA zero envelope");
    prev=y;tr<<rate<<','<<mode<<','<<drive<<','<<env<<','<<x<<','<<y<<'\n';
   }
  }
  constexpr int N=2048,cycles=13;
  const double omega=2*std::acos(-1.)*cycles/N;
  for(int mode=0;mode<2;mode++)for(float drive:{1.f,2.f,3.f}){
   double prevGain=1e9;
   for(float amp:{.05f,.5f,1.5f}){
    double re[10]{},im[10]{},dc=0,peak=0;
    for(int n=0;n<N;n++){
     double y=transfer(float(amp*std::sin(omega*n)),1,drive,mode);dc+=y;peak=std::max(peak,std::abs(y));
     for(int k=1;k<10;k++){re[k]+=y*std::cos(k*omega*n);im[k]+=y*std::sin(k*omega*n);}
    }
    const double fundamental=2*std::hypot(re[1],im[1])/N;double h2=0,even=0;
    for(int k=2;k<10;k++){double a=2*std::hypot(re[k],im[k])/N;h2+=a*a;if(k%2==0)even+=a*a;}
    check(fundamental>0&&std::abs(dc/N)<1e-6&&even<1e-10,"VCA harmonic symmetry");
    double gain=fundamental/amp;check(gain<prevGain,"VCA progressive compression");prevGain=gain;
    harm<<rate<<','<<mode<<','<<drive<<','<<amp<<','<<2.*rate*cycles/N<<','<<fundamental<<','<<std::sqrt(h2)/fundamental<<','<<peak<<','<<dc/N<<'\n';
   }
  }
  for(int contour=0;contour<3;contour++)for(int mode=0;mode<2;mode++){
   MiniLegend p;p.setProgram(0);p.set(ContourEngine,contour?1:0);p.set(ContourCurve,contour==2?1:0);p.set(VcaEngine,float(mode));p.set(VcaDrive,5);
   p.set(FilterEngine,1);p.set(LadderSaturation,1);p.set(FxBypass,1);p.set(ArpOn,0);
   p.set(AA,15);p.set(AD,80);p.set(AS,80);p.set(DecayOn,1);p.prepare(rate,128);
   Host h(rate);auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
   double power=0,peak=0;int samples=0;std::vector<float> recording;
   // Identical 1-second note/release listening sequence, no level matching.
   for(int pos=0;pos<rate;){
    const int boundary=pos<rate/2?rate/2:rate;
    h.c.numFrames=std::min(128,boundary-pos);
    h.run(p,pos==0?&on:pos==rate/2?&off:nullptr);
    for(int n=0;n<h.c.numFrames;n++){
     if(pos<rate/2){power+=.5*(double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n]);peak=std::max(peak,std::max(std::abs(double(h.l[n])),std::abs(double(h.r[n]))));++samples;}
     if(rate==48000){recording.push_back(h.l[n]);recording.push_back(h.r[n]);}
    }
    pos+=h.c.numFrames;
   }
   check(power>1e-8,"VCA routed note silent");
   h.c.numFrames=128;for(int n=0;n<rate/128+1;n++)h.run(p);double tail=0;
   for(int n=0;n<128;n++)tail+=double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n];
   check(tail<1e-7,"VCA release leakage");
   if(rate==48000)wav("vca-listening/vca-"+std::to_string(contour)+"-"+std::to_string(mode)+".wav",recording);
   routing<<rate<<','<<contour<<','<<mode<<','<<10*std::log10(power/samples)<<','<<20*std::log10(peak)<<','<<tail<<'\n';
   // Verify actual mode blend and drive slew in the instrument, including both directions.
   p.set(VcaEngine,1);h.run(p,&on);for(int n=0;n<rate/128/20+2;n++)h.run(p);
   check(p.testVcaBlend()==1.f,"VCA blend did not engage");
   const float before=p.testVcaDrive();p.set(VcaDrive,10);h.c.numFrames=1;h.run(p);
   check(p.testVcaDrive()>before&&p.testVcaDrive()<3.f,"VCA drive slew");
   h.c.numFrames=128;for(int n=0;n<rate/128/20+2;n++)h.run(p);
   check(std::abs(p.testVcaDrive()-3.f)<1e-6,"VCA drive settled");
   p.set(VcaEngine,0);h.c.numFrames=1;h.run(p);check(p.testVcaBlend()>0&&p.testVcaBlend()<1,"VCA blend off slew");
   h.c.numFrames=128;for(int n=0;n<rate/128/20+2;n++)h.run(p);
   check(p.testVcaBlend()==0.f,"VCA blend did not disengage");
   p.set(VcaEngine,1);auto state=p.internalSaveState();MiniLegend restored;
   check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(VcaEngine)==1,"VCA state");
   restored.setProgram(4);check(restored.getInt(VcaEngine)==1,"VCA project preference");
  }
  MiniLegend p;Host h(rate);auto on=mpc::MidiEvent::noteOn(0,48,100);
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<2;mode++){
    p.setProgram(program);p.set(ContourEngine,1);p.set(ContourCurve,1);p.set(FilterEngine,1);p.set(LadderSaturation,1);p.set(VcaEngine,float(mode));p.prepare(rate,128);
    double power=0,peak=0,elapsed=0;int samples=0;
    for(int b=0;b<rate/128/4;b++){
     auto start=std::chrono::steady_clock::now();h.run(p,b==0?&on:nullptr);
     elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
     for(int n=0;n<128;n++){power+=.5*(double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n]);peak=std::max(peak,std::max(std::abs(double(h.l[n])),std::abs(double(h.r[n]))));++samples;}
    }
    if(power<=1e-8||elapsed<=0){std::cerr<<"VCA invalid factory "<<rate<<" "<<program<<" "<<mode<<"\n";throw std::runtime_error("VCA factory");}
    double db=10*std::log10(power/samples);if(mode==0)ref=db;
    factory<<rate<<','<<program<<','<<mode<<','<<db<<','<<20*std::log10(peak)<<','<<db-ref<<','<<elapsed/samples<<'\n';
   }
  }
  std::cout<<"PASS analog VCA transfer, harmonics, 6 routing cases and 402 factory renders at "<<rate<<" Hz\n";
 }
 check(bool(tr)&&bool(harm)&&bool(routing)&&bool(factory),"VCA report write");
}
