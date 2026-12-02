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
struct Spectrum {double dc,rms,residual;std::array<double,8> harmonics;};
Spectrum measure(const std::vector<double>& signal,int bin){
 const int n=int(signal.size());
 std::vector<C> data(signal.begin(),signal.end());fft(data);
 std::vector<bool> harmonic(n/2+1,false);
 Spectrum s{};s.dc=data[0].real()/n;
 for(int h=1;h*bin<=n/2;h++){
  int k=h*bin;harmonic[k]=true;
  if(h<=8)s.harmonics[h-1]=std::abs(data[k])*(k==n/2?1.:2.)/n;
 }
 double power=0,other=0;
 for(int k=1;k<=n/2;k++){
  const double p=std::norm(data[k])*(k==n/2?1.:2.)/(double(n)*n);
  power+=p;if(!harmonic[k])other+=p;
 }
 check(power>1e-5&&std::isfinite(other),"invalid spectral power");
 s.rms=std::sqrt(power);s.residual=other/power;return s;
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

double coefficient(double hz,int fs){
 double g=2.2989592227534716*std::tan(pi64*std::clamp(hz,20.,fs*.18)/fs);return g/(1+g);
}
int main(){
 std::filesystem::create_directories("ladder-listening");
 std::ofstream spectrum("ladder-saturation-spectrum.csv"),stress("ladder-saturation-stress.csv"),decay("ladder-resonance-decay.csv"),listening("ladder-listening.csv");
 check(bool(spectrum)&&bool(stress)&&bool(decay)&&bool(listening),"reports open");
 spectrum<<std::setprecision(12)<<"host_rate,bin,amplitude,mode,ac_rms,nonharmonic_power_ratio,h1,h2,h3,h4,h5,h6,h7,h8\n";
 stress<<std::setprecision(12)<<"host_rate,scenario,samples,peak,iterations,max_residual,recoveries,ns_per_internal_sample\n";
 decay<<std::setprecision(12)<<"host_rate,resonance,peak,tail_rms,recoveries\n";
 listening<<std::setprecision(12)<<"resonance,mode,raw_rms,raw_peak,matched_gain_db\n";
 constexpr int N=8192;
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(int bin:{113,977})for(double amplitude:{.1,.8})for(int mode=0;mode<3;mode++){
   int os=mode==1?1:2,internal=rate*os;double G=coefficient(8000,internal);
   Ladder linear;NonlinearLadder nonlinear;
   std::array<double,7> history{};
   std::vector<double> signal;signal.reserve(N);
   for(int i=0;i<2*N*os;i++){
    double x=amplitude*std::sin(2*pi64*bin*i/(N*os));
    double y=mode==0?linear.step(x,8000,1.9,internal):nonlinear.step(x,G,1.9);
    check(std::isfinite(y),"spectrum finite");
    for(int j=6;j>0;j--)history[j]=history[j-1];history[0]=y;
    if(i>=N*os&&i%os==os-1){
     signal.push_back(os==1?y:-.0456359*(history[0]+history[6])+.2956359*(history[2]+history[4])+.5*history[3]);
    }
   }
   check(signal.size()==N&&nonlinear.recoveries==0&&linear.recoveries==0,"spectral recovery");
   const auto result=measure(signal,bin);
   if(mode==2&&amplitude==.8&&bin==113)check(result.harmonics[2]>1e-5,"missing saturation harmonics");
   spectrum<<rate<<','<<bin<<','<<amplitude<<','<<mode<<','<<result.rms<<','<<result.residual;
   for(double h:result.harmonics)spectrum<<','<<h;spectrum<<'\n';
  }
  for(int scenario=0;scenario<3;scenario++){
   NonlinearLadder f;double peak=0;auto start=std::chrono::steady_clock::now();
   for(int i=0;i<fs;i++){
    double hz=20*std::pow((fs*.18)/20,double(i%2048)/2047);
    double k=scenario==0?0:scenario==1?3.8:((i/127)%2)*3.8;
    double y=f.step(.8*std::sin(i*.128),coefficient(hz,fs),k);
    check(std::isfinite(y)&&std::abs(y)<32,"saturation sweep instability");
    peak=std::max(peak,std::abs(y));
   }
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/fs;
   check(f.recoveries==0&&f.maxIterations<=32&&f.maxResidual<=1.81e-10&&ns>0,"nonlinear solver");
   stress<<rate<<','<<scenario<<','<<fs<<','<<peak<<','<<f.maxIterations<<','<<f.maxResidual<<','<<f.recoveries<<','<<ns<<'\n';
  }
  // With k<=3.8, study ring-down rather than claim true self-oscillation.
  for(double k:{0.,1.9,3.8}){
   NonlinearLadder f;double G=coefficient(1000,fs),peak=0,power=0;
   for(int i=0;i<fs*2;i++){
    double y=f.step(i==0?.8:0.,G,k);
    peak=std::max(peak,std::abs(y));if(i>=fs)power+=y*y;
   }
   double rms=std::sqrt(power/fs);
   check(peak>0&&rms<1e-6&&f.recoveries==0,"resonant decay");
   decay<<rate<<','<<k<<','<<peak<<','<<rms<<','<<f.recoveries<<'\n';
  }
  // Exercise actual filter mode, switching and persistence in the plugin.
  auto render=[&](int mode){
   MiniLegend p;p.setProgram(0);p.set(FilterEngine,1);p.set(LadderSaturation,float(mode));p.set(Cut,1200);p.set(Res,8);p.prepare(rate,128);
   float l[128],r[128];float* outputs[]={l,r};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
   std::vector<float> signal;double power=0;
   for(int b=0;b<160;b++){
    if(b==80)p.set(LadderSaturation,float(1-mode));
    p.process(ctx);ctx.numMidiEvents=0;ctx.midi=nullptr;
    for(float x:l){check(std::isfinite(x)&&std::abs(x)<=1,"plugin saturation output");signal.push_back(x);power+=double(x)*x;}
    check(p.testNonlinearRecoveries()==0,"plugin nonlinear recovery");
   }
   check(power>1e-8,"plugin saturation silence");return signal;
  };
  auto neutral=render(0),analog=render(1);check(neutral!=analog,"saturation path inactive");
  MiniLegend p;p.set(LadderSaturation,1);auto state=p.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(LadderSaturation)==1,"saturation restore");
  restored.setProgram(4);check(restored.getInt(LadderSaturation)==1,"project preference");
  std::cout<<"PASS nonlinear ladder harmonics, stress, decay, switching and state at "<<rate<<" Hz\n";
 }
 // Isolated filter audio, shared input and cutoff, same 2x FIR, RMS matched.
 for(int kidx=0;kidx<3;kidx++)for(int mode=0;mode<2;mode++){
  constexpr int fs=96000,rate=48000;
  double k=kidx*1.9,G=coefficient(1000,fs);
  Ladder linear;NonlinearLadder nonlinear;std::array<float,7> history{};
  std::vector<float> signal;signal.reserve(rate);
  for(int i=0;i<fs+4096;i++){
   double x=.8*std::sin(2*pi64*250*i/fs)+.2*std::sin(2*pi64*500*i/fs);
   float y=float(mode==0?linear.step(x,1000,k,fs):nonlinear.step(x,G,k));
   for(int j=6;j>0;j--)history[j]=history[j-1];history[0]=y;
   if(i>=4096&&i%2==1)signal.push_back(-.0456359f*(history[0]+history[6])+.2956359f*(history[2]+history[4])+.5f*history[3]);
  }
  check(signal.size()==rate&&linear.recoveries==0&&nonlinear.recoveries==0,"listening render");
  auto st=stats(signal);check(st.rms>1e-5,"listening silence");
  wav("ladder-listening/res-"+std::to_string(kidx)+"-"+(mode?"analogique":"lineaire")+".wav",signal,rate,st);
  listening<<k<<','<<mode<<','<<st.rms<<','<<st.peak<<','<<20*std::log10(std::pow(10.,-18./20.)/st.rms)<<'\n';
 }
 check(bool(spectrum)&&bool(stress)&&bool(decay)&&bool(listening),"report write");
}
