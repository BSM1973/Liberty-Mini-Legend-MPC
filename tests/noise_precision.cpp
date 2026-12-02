#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <complex>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace ml;
using C=std::complex<double>;
constexpr double pi64=3.1415926535897932384626433832795;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void fft(std::vector<C>& a){
 const size_t n=a.size();
 for(size_t i=1,j=0;i<n;i++){
  size_t bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;
  if(i<j)std::swap(a[i],a[j]);
 }
 for(size_t len=2;len<=n;len<<=1){
  C wlen=std::polar(1.,-2*pi64/double(len));
  for(size_t i=0;i<n;i+=len){C w=1.;for(size_t j=0;j<len/2;j++){
   C u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=wlen;
  }}
 }
}

#include <filesystem>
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

float white(uint32_t& rng){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(double(rng)/4294967295.0*2.0-1.0);}
int main(){
 std::filesystem::create_directories("noise-listening");
 std::ofstream bands("noise-octaves.csv"),level("noise-levels.csv"),routing("noise-routing.csv"),cpu("noise-cpu.csv");
 check(bool(bands)&&bool(level)&&bool(routing)&&bool(cpu),"reports open");
 bands<<std::setprecision(12)<<"host_rate,mode,color,octave_low_hz,psd_db,delta_db\n";
 level<<std::setprecision(12)<<"host_rate,mode,color,rms,mean,peak,lag1\n";
 routing<<std::setprecision(12)<<"host_rate,mode,color,rms_dbfs,peak_dbfs,muted_tail_energy\n";
 cpu<<std::setprecision(12)<<"host_rate,mode,color,ns_per_internal_sample\n";
 constexpr int N=32768,segments=16;
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  // Promote BEFORE multiplying: the product exceeds INT32_MAX at all rates.
  // Keep the original two-sided periodogram convention and Hann normalization.
  const double psdNorm=double(segments)*double(fs)*double(N)*.375;
  check(std::isfinite(psdNorm)&&psdNorm>0,"invalid PSD normalization");
  check(psdNorm==double(uint64_t(segments)*uint64_t(fs)*uint64_t(N))*.375,"PSD product overflow");
  for(int mode=0;mode<2;mode++)for(int color=0;color<2;color++){
   PrecisionNoise gen;gen.configure(fs);uint32_t rng=1234567;
   float pink=0;double sum=0,power=0,peak=0,cross=0,prev=0;
   auto next=[&](){float w=white(rng);pink+=.035f*(w-pink);return mode?gen.step(w,color==1):color?std::clamp(pink*3.f,-1.f,1.f):w;};
   for(int i=0;i<fs;i++)next();
   std::vector<double> psd(N/2+1);
   for(int block=0;block<segments;block++){
    std::vector<C> data(N);
    for(int i=0;i<N;i++){
     double x=next();check(std::isfinite(x)&&std::abs(x)<=1,"noise bounds");
     sum+=x;power+=x*x;peak=std::max(peak,std::abs(x));cross+=x*prev;prev=x;
     data[i]=x*(.5-.5*std::cos(2*pi64*i/(N-1)));
    }
    fft(data);
    for(int i=1;i<=N/2;i++)psd[i]+=std::norm(data[i])/psdNorm;
   }
   double rms=std::sqrt(power/(N*segments)),mean=sum/(N*segments),lag=cross/power;
   if(mode){check(rms>.22&&rms<.28&&std::abs(mean)<.035,"precision noise RMS/DC");if(!color)check(std::abs(lag)<.015,"white correlation");}
   level<<rate<<','<<mode<<','<<color<<','<<rms<<','<<mean<<','<<peak<<','<<lag<<'\n';
   double previous=0;
   for(int lo:{125,250,500,1000,2000,4000}){
    double p=0;int count=0;
    for(int i=1;i<=N/2;i++)if(double(i)*fs/N>=lo&&double(i)*fs/N<2*lo){p+=psd[i];++count;}
    if(count==0||!std::isfinite(p)||p<=0)
     std::cerr<<"PSD rate="<<rate<<" mode="<<mode<<" color="<<color<<" octave="<<lo<<" bins="<<count<<" power="<<p<<" normalization="<<psdNorm<<"\n";
    check(count>0&&std::isfinite(p)&&p>0,"empty octave");
    double db=10*std::log10(p/count),delta=lo==125?0:db-previous;
    if(mode&&lo!=125){
     if((color&&(delta<=-4.6||delta>=-1.4))||(!color&&std::abs(delta)>=1.6))
      std::cerr<<"PSD slope rate="<<rate<<" color="<<color<<" octave="<<lo<<" delta="<<delta<<"\n";
     if(color)check(delta> -4.6&&delta< -1.4,"pink octave slope");
     else check(std::abs(delta)<1.6,"white octave flatness");
    }
    bands<<rate<<','<<mode<<','<<color<<','<<lo<<','<<db<<','<<delta<<'\n';previous=db;
   }
   volatile double sink=0;auto start=std::chrono::steady_clock::now();
   for(int i=0;i<300000;i++)sink+=next();
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/300000;
   check(ns>0&&std::isfinite(double(sink)),"noise timing");
   cpu<<rate<<','<<mode<<','<<color<<','<<ns<<'\n';
   // Render actual instrument with only the noise source enabled.
   MiniLegend p;p.setProgram(0);p.set(NoiseEngine,float(mode));p.set(NoiseType,float(color));p.set(Noise,10);
   for(int j=0;j<5;j++)p.set(On1+j,j==3?1:0);
   p.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
   std::vector<float> signal;signal.reserve(rate);int remaining=rate;
   while(remaining>0){
    ctx.numFrames=std::min(128,remaining);p.process(ctx);ctx.midi=nullptr;ctx.numMidiEvents=0;
    for(int j=0;j<ctx.numFrames;j++){check(std::isfinite(l[j])&&std::abs(l[j])<=1,"instrument noise bounds");signal.push_back(l[j]);}
    remaining-=ctx.numFrames;
   }
   auto st=stats(signal);check(st.rms>1e-5,"noise routing silent");
   p.set(OnNoise,0);p.set(NoiseEngine,float(1-mode));ctx.numFrames=128;
   double tail=0;
   for(int b=0;b<rate/128;b++){p.process(ctx);for(float x:l){check(std::isfinite(x)&&std::abs(x)<=1,"noise transition");if(b>=rate/128-10)tail+=double(x)*x;}}
   check(tail<1e-7,"noise mute leakage");
   routing<<rate<<','<<mode<<','<<color<<','<<20*std::log10(st.rms)<<','<<20*std::log10(st.peak)<<','<<tail<<'\n';
   if(rate==48000)wav("noise-listening/"+std::to_string(color)+"-"+(mode?"precision":"historique")+".wav",signal,rate,st);
  }
  PrecisionNoise a,b;a.configure(fs);b.configure(fs);uint32_t x=1234567,y=1234567;
  for(int i=0;i<100000;i++)check(a.step(white(x),true)==b.step(white(y),true),"noise repeatability");
  MiniLegend p;p.set(NoiseEngine,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(NoiseEngine)==1,"noise state");
  restored.setProgram(4);check(restored.getInt(NoiseEngine)==1,"project preference");
  std::cout<<"PASS white and pink spectrum, RMS, deterministic sequence, routing and state at "<<rate<<" Hz\n";
 }
 check(bool(bands)&&bool(level)&&bool(routing)&&bool(cpu),"report write");
}
