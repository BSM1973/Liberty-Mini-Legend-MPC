#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Stats {double rms=0,peak=0;std::vector<float> signal;};
Stats render(int rate,int source,int mode){
 MiniLegend p;p.setProgram(0);p.set(MixerEngine,float(mode));p.set(Noise,7);p.set(Feedback,5);
 for(int j=0;j<5;j++)p.set(On1+j,source==4||source==j?1:0);
 p.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 Stats s;double power=0;
 for(int b=0;b<rate/128/3;b++){
  p.process(ctx);ctx.midi=nullptr;ctx.numMidiEvents=0;
  for(float v:l){check(std::isfinite(v)&&std::abs(v)<=1,"mixer audio bounds");s.signal.push_back(v);power+=double(v)*v;s.peak=std::max(s.peak,std::abs(double(v)));}
 }
 check(power>1e-8,"isolated source silent");s.rms=std::sqrt(power/s.signal.size());
 // Preserve note, turn all five channels off and exercise mode switching.
 for(int j=0;j<5;j++)p.set(On1+j,0);
 p.set(MixerEngine,float(1-mode));
 double tail=0;
 for(int b=0;b<rate/128;b++){
  p.process(ctx);
  for(float v:l){check(std::isfinite(v)&&std::abs(v)<=1,"muted transition bounds");if(b>=rate/128-10)tail+=double(v)*v;}
 }
 check(tail<1e-7,"muted mixer leakage");
 return s;
}
int main(){
 std::ofstream spectrum("mixer-foundation-spectrum.csv"),audio("mixer-foundation-routing.csv");
 check(bool(spectrum)&&bool(audio),"report open");
 spectrum<<std::setprecision(12)<<"host_rate,source,amplitude,mode,rms,peak,h1,h3,h5\n";
 audio<<std::setprecision(12)<<"host_rate,source,mode,rms_dbfs,peak_dbfs\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(int j=0;j<5;j++){
   check(AnalogMixer::channel(0,j)==0,"zero source");
   check(std::abs(AnalogMixer::channel(.00001,j)/.00001-1)<1e-9,"small signal gain");
   for(double a:{.1,.5,1.}){
    for(int mode=0;mode<2;mode++){
     double power=0,peak=0,h[3]{};
     // Coherent tone, prefilter isolated channel and common bus.
     for(int i=0;i<fs/10;i++){
      double phase=2*pi64*1000*i/fs,x=a*std::sin(phase);
      double y=mode==0?double(clip(float(x)*.45f)):double(AnalogMixer::bus(AnalogMixer::channel(x,j),1));
      check(std::isfinite(y)&&std::abs(y)<=1,"core bounds");power+=y*y;peak=std::max(peak,std::abs(y));
      for(int n=0;n<3;n++)h[n]+=y*std::sin((2*n+1)*phase);
     }
     int n=fs/10;
     spectrum<<rate<<','<<j<<','<<a<<','<<mode<<','<<std::sqrt(power/n)<<','<<peak;
     for(double value:h)spectrum<<','<<2*std::abs(value)/n;spectrum<<'\n';
    }
   }
   for(double x:{.1,.5,1.,2.,4.}){
    double y=AnalogMixer::channel(x,j);
    check(y>0&&y<x&&AnalogMixer::channel(-x,j)==-y,"channel compression");
   }
  }
  for(int source=0;source<5;source++){
   auto old=render(rate,source,0),now=render(rate,source,1);
   check(old.signal!=now.signal,"mixer mode inactive");
   for(int mode=0;mode<2;mode++){auto& s=mode==0?old:now;audio<<rate<<','<<source<<','<<mode<<','<<20*std::log10(s.rms)<<','<<20*std::log10(s.peak)<<'\n';}
  }
  MiniLegend p;p.set(MixerEngine,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(MixerEngine)==1,"mixer state");
  restored.setProgram(4);check(restored.getInt(MixerEngine)==1,"project preference");
  std::cout<<"PASS five channel curves, four isolated sources, full mix, mute, state at "<<rate<<" Hz\n";
 }
 check(bool(spectrum)&&bool(audio),"report write");
}
