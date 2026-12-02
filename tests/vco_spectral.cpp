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
int main(){
 std::ofstream spec("vco-spectrum.csv"),pitch("vco-pitch.csv"),phase("vco-phase.csv"),cpu("vco-cpu.csv");
 check(bool(spec)&&bool(pitch)&&bool(phase)&&bool(cpu),"report output");
 spec<<std::setprecision(12)<<"host_rate,internal_rate,shape,bin,frequency_hz,mode,dc,ac_rms,nonharmonic_power_ratio,h1,h2,h3,h4,h5,h6,h7,h8\n";
 pitch<<std::setprecision(12)<<"host_rate,oscillator,midi_note,expected_hz,measured_hz,error_cents\n";
 phase<<std::setprecision(12)<<"host_rate,frequency_hz,mode,steps,phase_error_cycles,increment_error_cents\n";
 cpu<<std::setprecision(12)<<"host_rate,frequency_hz,mode,oscillator_samples,ns_per_oscillator_sample\n";
 constexpr int N=8192;
 for(int rate:{44100,48000,96000}){
  const int internal=rate*2;
  for(int bin:{11,47,181,563,977,1601})for(int shape=0;shape<6;shape++){
   double d=double(bin)/N;
   double before=0;
   for(int mode=0;mode<3;mode++){
    Vco old;PrecisionVco precise;double p=0;std::vector<double> x(N);
    for(int i=0;i<N*5;i++){
     double y;
     if(mode==0)y=old.next(float(d),shape);
     else if(mode==1){y=PrecisionVco::polynomial(p,d,shape);p+=d;if(p>=1)p-=1;}
     else y=precise.next(d,shape);
     check(std::isfinite(y)&&std::abs(y)<=1.21,"spectral waveform bounds");
     if(i>=N*4)x[i-N*4]=y;
    }
    const auto s=measure(x,bin);
    if(mode==1)before=s.residual;
    if(mode==2&&d>=.10){
     check(s.residual<1e-9&&s.residual<before*.01,"high-frequency residual did not improve");
     check(std::abs(s.dc-(shape==4?.4:shape==5?-.5:0.))<1e-5,"high-frequency DC");
    }
    spec<<rate<<','<<internal<<','<<shape<<','<<bin<<','<<d*internal<<','<<mode<<','<<s.dc<<','<<s.rms<<','<<s.residual;
    for(double h:s.harmonics)spec<<','<<h;spec<<'\n';
   }
  }
  // 4 seconds of non-coherent phase accumulation; separate the float increment
  // quantization from the phase accumulator itself.
  for(double hz:{.7,440.,8000.})for(int mode=0;mode<2;mode++){
   float d=float(hz/internal);Vco old;PrecisionVco precise;
   const int count=internal*4;
   for(int i=0;i<count;i++){if(mode==0)old.next(d,2);else precise.next(d,2);}
   const double actual=mode==0?old.phase:precise.phase;
   const double error=std::abs(std::remainder(actual-double(count)*double(d),1.));
   const double cents=1200*std::log2(double(d)*internal/hz);
   if(mode==1)check(error<1e-8&&std::abs(cents)<.001,"phase/step precision");
   phase<<rate<<','<<hz<<','<<mode<<','<<count<<','<<error<<','<<cents<<'\n';
  }
  // Actual instrument path: isolate each oscillator, set identical 8-foot tuning,
  // disable drift/modulation and estimate fundamental from Hann-windowed FFT.
  MiniLegend s;s.setProgram(0);s.set(VcoEngine,1);
  for(int osc=0;osc<3;osc++)for(int note:{48,60,72}){
   s.set(Drift,0);s.set(Tune,0);s.set(T2,0);s.set(T3,0);
   s.set(R1,3);s.set(R2,3);s.set(R3,3);s.set(W1,0);s.set(W2,0);s.set(W3,0);s.set(Track3,1);
   s.set(Cut,18000);s.set(Res,0);s.set(Contour,0);s.set(AS,100);
   for(int j=0;j<5;j++)s.set(On1+j,j==osc?1:0);
   s.prepare(rate,128);
   float l[128],r[128];float* out[]={l,r};
   mpc::ProcessContext ctx;ctx.outputs=out;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,note,100);ctx.midi=&on;ctx.numMidiEvents=1;
   constexpr int M=32768;std::vector<C> data(M);
   for(int b=0;b<64+M/128;b++){
    s.process(ctx);ctx.numMidiEvents=0;
    if(b>=64)for(int i=0;i<128;i++){int j=(b-64)*128+i;data[j]=double(l[i])*(.5-.5*std::cos(2*pi64*j/(M-1)));}
   }
   fft(data);
   const double expected=440.*std::exp2((note-69)/12.);
   const int k0=int(std::lround(expected*M/rate));
   int k=k0;
   for(int j=k0-2;j<=k0+2;j++)if(std::norm(data[j])>std::norm(data[k]))k=j;
   check(std::abs(data[k])>1e-4,"missing oscillator fundamental");
   const auto logmag=[&](int j){return std::log(std::max(1e-30,std::abs(data[j])));};
   double a=logmag(k-1),b=logmag(k),c=logmag(k+1);
   double delta=.5*(a-c)/(a-2*b+c);
   double measured=(k+delta)*rate/M;
   double cents=1200*std::log2(measured/expected);
   check(std::isfinite(cents)&&std::abs(cents)<3.,"plugin oscillator tuning");
   pitch<<rate<<','<<osc+1<<','<<note<<','<<expected<<','<<measured<<','<<cents<<'\n';
  }
  // Timing on CI host, not a hardware CPU budget or realtime deadline.
  for(double hz:{440.,internal*.12})for(int mode=0;mode<2;mode++){
   VcoPair oscillators[3];volatile double sink=0;
   float d=float(hz/internal),ramp=100.f/internal;
   for(int i=0;i<internal/20;i++)for(auto& osc:oscillators)sink+=osc.next(d,2,mode==1,ramp);
   constexpr int steps=200000;
   auto start=std::chrono::steady_clock::now();
   for(int i=0;i<steps;i++)for(int j=0;j<3;j++)sink+=oscillators[j].next(d,(i/4096+j)%6,mode==1,ramp);
   auto elapsed=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
   check(std::isfinite(double(sink))&&elapsed>0,"CPU timing");
   cpu<<rate<<','<<hz<<','<<mode<<','<<steps*3<<','<<elapsed/(steps*3)<<'\n';
  }
  std::cout<<"PASS spectral, phase and isolated oscillator tuning at "<<rate<<" Hz\n";
 }
 check(bool(spec)&&bool(pitch)&&bool(phase)&&bool(cpu),"report write");
}
