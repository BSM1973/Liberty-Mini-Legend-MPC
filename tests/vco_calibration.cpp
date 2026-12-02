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

struct ReferenceVco023{
 float phase=0,tri=0;
 float next(float d,int shape){
 d=std::clamp(d,0.0000001f,.45f);
 float p=phase,saw=2*p-1-blep(p,d);
 float width=shape==4?.7f:shape==5?.25f:.5f;
 float q=p-width;if(q<0)q+=1;
 float square=(p<width?1.f:-1.f)+blep(p,d)-blep(q,d);
 float q50=p-.5f;if(q50<0)q50+=1;
 float sq=(p<.5f?1.f:-1.f)+blep(p,d)-blep(q50,d);
 tri=std::clamp((1.f-d)*tri+4.f*d*sq,-1.2f,1.2f);
 phase+=d;if(phase>=1)phase-=1;
 switch(shape){case 0:return tri;case 1:return .5f*(tri+saw);case 2:return saw;default:return square;}
 }
};

struct Fixture {
 MiniLegend s;int rate;
 float l[128]{},r[128]{};float* outputs[2]={l,r};
 mpc::ProcessContext ctx{};
 Fixture(int sampleRate,int character):rate(sampleRate){
  s.setProgram(0);s.set(VcoEngine,1);s.set(VcoCharacter,float(character));
  s.set(VcoBehaviour,1);s.set(Drift,0);s.set(Tune,100);s.set(T2,.25f);s.set(T3,-.25f);
  s.set(Glide,0);s.set(Track3,1);
  ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 }
 void process(int frames,const mpc::MidiEvent* events=nullptr,int n=0){
  ctx.numFrames=frames;ctx.midi=events;ctx.numMidiEvents=n;s.process(ctx);
  ctx.numMidiEvents=0;ctx.midi=nullptr;
 }
 void start(const mpc::MidiEvent* events,int n){
  s.prepare(rate,128);process(128,events,n);
  for(int j=0;j<rate/128/3;j++)process(128);
 }
 std::array<double,3> measureHz(){
  std::array<double,3> sum{};
  for(int i=0;i<128;i++){
   double old[3]={s.testVcoPhase(0),s.testVcoPhase(1),s.testVcoPhase(2)};
   process(1);
   for(int j=0;j<3;j++){
    double d=s.testVcoPhase(j)-old[j];if(d<0)d+=1.;
    sum[j]+=d;
   }
  }
  for(double& x:sum)x*=double(rate)/128.;
  return sum;
 }
};
int main(){
 std::ofstream spectrum("vco-vintage-spectrum.csv"),tuning("vco-calibration.csv"),routing("vco-osc3.csv"),cpu("vco-core-cpu.csv");
 check(bool(spectrum)&&bool(tuning)&&bool(routing)&&bool(cpu),"reports open");
 spectrum<<std::setprecision(12)<<"host_rate,shape,bin,character,frequency_hz,dc,ac_rms,nonharmonic_power_ratio,h1,h2,h3,h4,h5,h6,h7,h8\n";
 tuning<<std::setprecision(12)<<"host_rate,oscillator,range,midi_note,character,expected_hz,phase_measured_hz,error_cents\n";
 routing<<std::setprecision(12)<<"host_rate,character,range,tracking,expected_hz,phase_measured_hz,error_cents\n";
 cpu<<std::setprecision(12)<<"host_rate,frequency_hz,version,samples,ns_per_sample\n";
 constexpr int N=8192;
 for(int rate:{44100,48000,96000}){
  const int fs=rate*2;
  for(int bin:{11,47,181,563,977,1601})for(int shape=0;shape<6;shape++){
   double d=double(bin)/N;Spectrum neutral{};
   for(int character=0;character<2;character++){
    std::vector<double> x(N);PrecisionVco v;
    for(int i=0;i<N;i++){
     double p=v.phase;double a=v.next(d,shape);
     x[i]=PrecisionVco::character(a,p,d,shape,float(character));
     check(std::isfinite(x[i])&&std::abs(x[i])<=1.00001,"vintage bounds");
    }
    auto s=measure(x,bin);
    const double dc=shape==4?.4:shape==5?-.5:0.;
    check(std::abs(s.dc-dc)<1e-4,"vintage DC");
    if(character==0)neutral=s;
    else{
     check(s.rms/neutral.rms>.85&&s.rms/neutral.rms<1.15,"vintage level");
     if(s.residual>neutral.residual+1e-9)
      std::cerr<<std::setprecision(12)<<"Vintage residual: rate="<<rate<<" shape="<<shape<<" bin="<<bin<<" neutral="<<neutral.residual<<" vintage="<<s.residual<<"\n";
     check(s.residual<=neutral.residual+1e-9,"character introduced residual");
     if(d>=.10)check(s.residual<1e-9,"vintage high-band residual");
    }
    spectrum<<rate<<','<<shape<<','<<bin<<','<<character<<','<<d*fs<<','<<s.dc<<','<<s.rms<<','<<s.residual;
    for(double h:s.harmonics)spectrum<<','<<h;spectrum<<'\n';
   }
  }
  // All six ranges and all three VCOs: actual integrated phase after MIDI,
  // master tuning and independent oscillator tuning.
  for(int character=0;character<2;character++)for(int range=0;range<6;range++)for(int note:{36,60,72}){
   Fixture f(rate,character);
   f.s.set(R1,float(range));f.s.set(R2,float(range));f.s.set(R3,float(range));
   auto on=mpc::MidiEvent::noteOn(0,note,100);f.start(&on,1);
   auto hz=f.measureHz();
   const double offsets[3]={0,.25,-.25};
   for(int j=0;j<3;j++){
    double expected=range==0?.7*std::exp2((note-60+offsets[j]+character)/12.):
     440.*std::exp2((note-69+1+offsets[j]+12*(range-3))/12.);
    double cents=1200*std::log2(hz[j]/expected);
    check(std::isfinite(cents)&&std::abs(cents)<.05,"range calibration");
    tuning<<rate<<','<<j+1<<','<<range<<','<<note<<','<<character<<','<<expected<<','<<hz[j]<<','<<cents<<'\n';
   }
  }
  // OSC3, LO and 8-foot, with note + half-range pitch bend + CC1 -> pitch matrix.
  for(int character=0;character<2;character++)for(int range:{0,3})for(int tracking=0;tracking<2;tracking++){
   Fixture f(rate,character);f.s.set(R3,float(range));f.s.set(Track3,float(tracking));f.s.set(BendRange,2);
   f.s.set(matrixParam(0,MatrixOn),1);f.s.set(matrixParam(0,MatrixSource),8);
   f.s.set(matrixParam(0,MatrixDest),0);f.s.set(matrixParam(0,MatrixDepth),100);
   mpc::MidiEvent bend;bend.size=3;bend.data[0]=0xe0;bend.data[1]=0;bend.data[2]=96;
   mpc::MidiEvent events[]={mpc::MidiEvent::noteOn(0,72,100),bend,mpc::MidiEvent::cc(0,1,127)};
   f.start(events,3);
   double measured=f.measureHz()[2];
   double nt=tracking?75.:(character?60.:62.);
   double expected=range==0?.7*std::exp2((nt-60-.25+character)/12.):
      440.*std::exp2((nt-69+1-.25)/12.);
   double cents=1200*std::log2(measured/expected);
   check(std::isfinite(cents)&&std::abs(cents)<.05,"OSC3 routing calibration");
   routing<<rate<<','<<character<<','<<range<<','<<tracking<<','<<expected<<','<<measured<<','<<cents<<'\n';
  }
  // Exact reference/current legacy core check with every waveform and changing frequency.
  ReferenceVco023 ref;Vco current;
  for(int i=0;i<200000;i++){
   float d=float(30+(i%2000)*9)/fs;int shape=(i/257)%6;
   check(ref.next(d,shape)==current.next(d,shape),"legacy core regression");
  }
  // Same runner, same code path, identical inputs; timing is indicative.
  for(double hz:{440.,fs*.12})for(int version=0;version<2;version++){
   constexpr int count=1200000;float d=float(hz/fs);volatile double sink=0;
   ReferenceVco023 old;Vco now;
   auto start=std::chrono::steady_clock::now();
   if(version==0)for(int i=0;i<count;i++)sink+=old.next(d,(i/4096)%6);
   else for(int i=0;i<count;i++)sink+=now.next(d,(i/4096)%6);
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;
   check(ns>0&&std::isfinite(double(sink)),"core timing");
   cpu<<rate<<','<<hz<<','<<version<<','<<count<<','<<ns<<'\n';
  }
  std::cout<<"PASS vintage spectrum, six ranges, OSC3 MIDI isolation, exact legacy compatibility at "<<rate<<" Hz\n";
 }
 check(bool(spectrum)&&bool(tuning)&&bool(routing)&&bool(cpu),"reports write");
}
