#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
#include <filesystem>
using namespace ml;
constexpr double pi64=3.14159265358979323846;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void le(std::ostream& f,uint32_t v,int n){for(int i=0;i<n;i++)f.put(char(v>>(8*i)));}
struct Stats {double mean,rms,peak;};
Stats stats(const std::vector<float>& x){
 double mean=0,power=0,peak=0;for(float v:x)mean+=v;mean/=x.size();
 for(float v:x){double a=v-mean;power+=a*a;peak=std::max(peak,std::abs(a));}
 return {mean,std::sqrt(power/x.size()),peak};
}
void wav(const std::string& path,const std::vector<float>& x,int rate,Stats s){
 std::ofstream out(path,std::ios::binary);check(bool(out),"wav open");
 double gain=std::pow(10.,-18./20.)/s.rms;
 check(gain*s.peak<1.,"normalized audio clips");
 out.write("RIFF",4);le(out,36+2*uint32_t(x.size()),4);out.write("WAVEfmt ",8);
 le(out,16,4);le(out,1,2);le(out,1,2);le(out,rate,4);le(out,rate*2,4);le(out,2,2);le(out,16,2);
 out.write("data",4);le(out,2*uint32_t(x.size()),4);
 for(float v:x)le(out,uint16_t(int16_t(std::lround((v-s.mean)*gain*32767))),2);
 check(bool(out),"wav write");
}

std::vector<float> render(int rate,int source,int mode){
 MiniLegend p;p.setProgram(0);p.set(MixerEngine,mode==2?0:1);p.set(MixerCalibration,mode==0?0:1);
 p.set(Noise,7);p.set(Feedback,5);
 for(int j=0;j<5;j++)p.set(On1+j,source==4||source==j?1:0);
 p.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 std::vector<float> result;result.reserve(rate);
 int remaining=rate;
 while(remaining>0){
  ctx.numFrames=std::min(128,remaining);p.process(ctx);ctx.midi=nullptr;ctx.numMidiEvents=0;
  for(int j=0;j<ctx.numFrames;j++){check(std::isfinite(l[j])&&std::abs(l[j])<=1,"gain output bounds");result.push_back(l[j]);}
  remaining-=ctx.numFrames;
 }
 // Hold note, toggle calibration and change the four input levels.
 p.set(MixerCalibration,mode==0?1:0);p.set(V1,10);p.set(V2,2);p.set(V3,0);p.set(Noise,1);
 ctx.numFrames=128;
 for(int b=0;b<rate/128/4;b++){p.process(ctx);for(float x:l)check(std::isfinite(x)&&std::abs(x)<=1,"gain transition bounds");}
 check(stats(result).rms>1e-5,"gain render silent");return result;
}
int main(){
 std::filesystem::create_directories("mixer-listening");
 std::ofstream curve("mixer-gain-curve.csv"),harmonics("mixer-gain-harmonics.csv"),audio("mixer-gain-routing.csv"),cpu("mixer-gain-cpu.csv");
 check(bool(curve)&&bool(harmonics)&&bool(audio)&&bool(cpu),"reports open");
 curve<<std::setprecision(12)<<"host_rate,source,position,original,calibrated,headroom_db\n";
 harmonics<<std::setprecision(12)<<"host_rate,scenario,drive,mode,rms,peak,h1,h3,h5\n";
 audio<<std::setprecision(12)<<"host_rate,source,mode,rms_dbfs,peak_dbfs,matched_gain_db\n";
 cpu<<std::setprecision(12)<<"host_rate,drive,mode,ns_per_internal_sample\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(int j=0;j<4;j++){
   double previous=-1;
   for(int pos=0;pos<=10;pos++){
    double x=pos/10.,y=MixerGain::taper(x);
    check(y>previous&&y<=x&&y>=0,"taper monotonic");
    if(pos==0||pos==10)check(y==x,"taper endpoints");
    previous=y;curve<<rate<<','<<j<<','<<pos<<','<<x<<','<<y<<','<<20*std::log10(.75)<<'\n';
   }
  }
  MixerGain ctl;float alpha=1-std::exp(-1.f/(fs*.005f)),ramp=1.f/(fs*.020f);
  std::array<double,4> target{.7,.3,1,0};
  ctl.step(target,true,alpha,ramp);
  for(int i=0;i<fs/5;i++)ctl.step(target,true,alpha,ramp);
  check(ctl.blend==1&&ctl.headroom()==.75,"calibration ramp");
  target={0,1,.1,.8};
  for(int i=0;i<fs/5;i++)ctl.step(target,true,alpha,ramp);
  check(ctl.gains==target,"gain settled");
  for(int i=0;i<fs/5;i++)ctl.step(target,false,alpha,ramp);
  check(ctl.blend==0&&ctl.headroom()==1&&ctl.gain(.123,0)==.123,"neutral calibration");
  // One coherent tone per input, or all five at once (feedback is a
  // synthetic excitation here, not a closed feedback loop).
  for(int scenario=0;scenario<5;scenario++)for(float drive:{1.f,3.5f})for(int mode=0;mode<2;mode++){
   double power=0,peak=0,h[3]{};
   constexpr double gain=.8;
   for(int i=0;i<fs/10;i++){
    double phase=2*pi64*1000*i/fs,sum=0;
    for(int j=0;j<5;j++)if(scenario==4||scenario==j){
     double g=mode&&j<4?MixerGain::taper(gain):gain;
     sum+=AnalogMixer::channel(g*std::sin(phase),j);
    }
    double y=AnalogMixer::bus(sum*(mode?.75:1.),drive);
    check(std::isfinite(y)&&std::abs(y)<=1,"gain harmonic bounds");
    power+=y*y;peak=std::max(peak,std::abs(y));
    for(int n=0;n<3;n++)h[n]+=y*std::sin((2*n+1)*phase);
   }
   int n=fs/10;harmonics<<rate<<','<<scenario<<','<<drive<<','<<mode<<','<<std::sqrt(power/n)<<','<<peak;
   for(double v:h)harmonics<<','<<2*std::abs(v)/n;harmonics<<'\n';
  }
  for(int source=0;source<5;source++)for(int mode=0;mode<2;mode++){
   auto signal=render(rate,source,mode);auto st=stats(signal);
   audio<<rate<<','<<source<<','<<mode<<','<<20*std::log10(st.rms)<<','<<20*std::log10(st.peak)<<','<<-18-20*std::log10(st.rms)<<'\n';
   if(rate==48000)wav("mixer-listening/source-"+std::to_string(source)+"-"+(mode?"calibre":"original")+".wav",signal,rate,st);
  }
  // Old vs calibrated cost, including control smoothing and per-channel sum.
  for(float drive:{1.f,3.5f})for(int mode=0;mode<2;mode++){
   MixerGain gain;std::array<double,4> g{.7,.5,.4,.2},targets{};
   for(int j=0;j<4;j++)targets[j]=MixerGain::taper(g[j]);
   volatile double sink=0;constexpr int count=400000;
   auto start=std::chrono::steady_clock::now();
   for(int i=0;i<count;i++){
    if(mode)gain.step(targets,true,alpha,ramp);
    double sum=0,x=(i%101-50)/50.;
    for(int j=0;j<4;j++)sum+=AnalogMixer::channel(x*gain.gain(g[j],j),j);
    sum+=AnalogMixer::channel(.2*x,4);
    sink+=AnalogMixer::bus(sum*gain.headroom(),drive);
   }
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
   check(ns>0&&std::isfinite(double(sink)),"gain timing");cpu<<rate<<','<<drive<<','<<mode<<','<<ns<<'\n';
  }
  MiniLegend p;p.set(MixerCalibration,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(MixerCalibration)==1,"calibration persistence");
  restored.setProgram(4);check(restored.getInt(MixerCalibration)==1,"project preference");
  std::cout<<"PASS gain curves, transitions, harmonics, listening renders and CPU at "<<rate<<" Hz\n";
 }
 check(bool(curve)&&bool(harmonics)&&bool(audio)&&bool(cpu),"reports write");
}
