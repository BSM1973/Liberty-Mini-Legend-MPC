#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
#include <complex>
#include <sys/resource.h>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Host {
 std::vector<float> l,r;float* out[2];mpc::ProcessContext c{};
 Host(int rate,int block):l(block),r(block){out[0]=l.data();out[1]=r.data();c.outputs=out;c.numOutputs=2;c.numFrames=block;c.sampleRate=rate;}
 void run(MiniLegend& p,const mpc::MidiEvent* e=nullptr){
  c.midi=e;c.numMidiEvents=e?1:0;p.process(c);c.midi=nullptr;c.numMidiEvents=0;
  check(!p.testLadderRecoveries()&&!p.testNonlinearRecoveries()&&!p.testFeedbackRecoveries(),"final solver recovery");
  for(int k=0;k<c.numFrames;k++)check(std::isfinite(l[k])&&std::isfinite(r[k])&&std::abs(l[k])<=1&&std::abs(r[k])<=1,"final audio bounds");
 }
};
void config(MiniLegend& p,int mode){
 const bool full=mode>=4;
 p.set(VcoEngine,full?1:0);p.set(VcoBehaviour,full?2:0);p.set(VcoCharacter,full?1:0);
 p.set(FilterEngine,full?1:0);p.set(LadderSaturation,full?1:0);p.set(LadderCompensation,full?1:0);
 p.set(MixerEngine,full?1:0);p.set(MixerCalibration,full?1:0);p.set(FeedbackEngine,full?1:0);p.set(NoiseEngine,full?1:0);
 int m=mode%4;p.set(ContourEngine,m?1:0);p.set(ContourCurve,m>=2?1:0);p.set(VcaEngine,m==3?1:0);p.set(NoteEngine,m==3?1:0);
}
struct Stats {double power=0,peak=0,elapsed=0;int samples=0;void add(const Host& h){for(int k=0;k<h.c.numFrames;k++){power+=.5*(double(h.l[k])*h.l[k]+double(h.r[k])*h.r[k]);peak=std::max(peak,std::max(std::abs(double(h.l[k])),std::abs(double(h.r[k]))));++samples;}}};
int main(){
 std::ofstream factory("contour-final-factory.csv"),stress("contour-final-endurance.csv"),spectra("contour-final-spectrum.csv"),cache("contour-final-cache.csv");
 check(bool(factory)&&bool(stress)&&bool(spectra)&&bool(cache),"final reports open");
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,delta_db,ns_per_host_sample\n";
 stress<<std::setprecision(12)<<"host_rate,block_size,simulated_seconds,peak,rms_dbfs,ns_per_host_sample,max_block_ns,tail_energy,recoveries,held_after_panic,process_peak_rss_kib\n";
 spectra<<std::setprecision(12)<<"host_rate,mode,centroid_hz,low_band_ratio,mid_band_ratio,high_band_ratio\n";
 cache<<std::setprecision(12)<<"host_rate,profile,changing,reference_ns,cached_ns,cache_bytes\n";
 for(int rate:{44100,48000,96000}){
  const int fs=rate*2;
  for(int v=0;v<2;v++)for(int changing=0;changing<2;changing++){
   ContourCache c;volatile double sink=0;constexpr int N=100000;
   auto value=[&](int n){return changing?float(1+(n/17)%500):50.f;};
   for(int n=0;n<2048;n++){
    float a=value(n);const auto ref=v?vintageTimes(fs,a,80,40,true):ContourTimes(fs,a,80,40);
    const auto& got=c.get(fs,a,80,40,v,v);
    check(ref.delta==got.delta&&ref.pole==got.pole&&ref.norm==got.norm,"cache exact coefficients");
   }
   auto begin=std::chrono::steady_clock::now();
   for(int n=0;n<N;n++){float a=value(n);const auto t=v?vintageTimes(fs,a,80,40,true):ContourTimes(fs,a,80,40);sink+=t.pole[n%3]+t.norm[n%3];}
   double ref=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-begin).count()/N;
   begin=std::chrono::steady_clock::now();
   for(int n=0;n<N;n++){const auto& t=c.get(fs,value(n),80,40,v,v);sink+=t.pole[n%3]+t.norm[n%3];}
   double now=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-begin).count()/N;
   check(ref>0&&now>0&&std::isfinite(double(sink)),"cache timing");cache<<rate<<','<<v<<','<<changing<<','<<ref<<','<<now<<','<<4*sizeof(ContourCache)<<'\n';
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),off=mpc::MidiEvent::noteOff(0,55);
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<8;mode++){
    p.setProgram(program);config(p,mode);p.prepare(rate,128);
    Stats s;const int blocks=rate/128/4;
    for(int n=0;n<blocks;n++){
     auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:n==blocks/3?&b:n==2*blocks/3?&off:nullptr);
     s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
    }
    if(s.power<=1e-8||s.elapsed<=0){std::cerr<<"final invalid factory "<<rate<<" "<<program<<" "<<mode<<"\n";throw std::runtime_error("final factory");}
    double db=10*std::log10(s.power/s.samples);if(mode==0)ref=db;
    factory<<rate<<','<<program<<','<<mode<<','<<db<<','<<20*std::log10(s.peak)<<','<<db-ref<<','<<s.elapsed/s.samples<<'\n';
   }
  }
  // Instrument spectrum: windowed actual output, not a pure circuit THD claim.
  for(int mode=0;mode<8;mode++){
   p.setProgram(0);config(p,mode);p.set(FxBypass,1);p.set(ArpOn,0);p.set(AS,80);p.prepare(rate,128);
   for(int n=0;n<rate/128/2;n++)h.run(p,n==0?&on:nullptr);
   constexpr int N=2048;std::array<double,N> x{};int pos=0;
   while(pos<N){h.run(p);for(int k=0;k<128;k++)x[pos++]=.5*(double(h.l[k])+h.r[k]);}
   double total=0,moment=0,band[3]{},pi=std::acos(-1.);
   for(int k=1;k<=N/2;k++){
    std::complex<double> z{};
    for(int n=0;n<N;n++){double a=2*pi*k*n/N,w=.5-.5*std::cos(2*pi*n/(N-1));z+=x[n]*w*std::complex<double>(std::cos(a),-std::sin(a));}
    double hz=double(k)*rate/N,e=std::norm(z);total+=e;moment+=hz*e;band[hz<500?0:hz<5000?1:2]+=e;
   }
   check(total>0&&std::isfinite(moment),"final spectrum");
   spectra<<rate<<','<<mode<<','<<moment/total<<','<<band[0]/total<<','<<band[1]/total<<','<<band[2]/total<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend q;q.setProgram(0);config(q,7);q.set(FxBypass,1);q.set(ArpOn,0);q.prepare(rate,size);Host h2(rate,size);
   Stats s;double maxBlock=0,tail=0;int active=10*rate/size,release=2*rate/size;
   auto a=mpc::MidiEvent::noteOn(0,60,100),higher=mpc::MidiEvent::noteOn(1,67,90),offHigh=mpc::MidiEvent::noteOff(1,67),panic=mpc::MidiEvent::cc(0,123,0);
   for(int n=0;n<active;n++){
    if(n%17==0){q.set(AA,float(1+n%300));q.set(AD,float(10+n%400));q.set(FA,float(1+n%200));q.set(FD,float(10+n%500));q.set(AS,float(n%101));q.set(FS,float(n%101));q.set(DecayOn,float((n/17)%2));q.set(ContourEngine,float((n/17)%2));q.set(ContourCurve,float((n/34)%2));q.set(VcaEngine,float((n/51)%2));q.set(VcaDrive,float(n%11));q.set(Glide,float(n%200));q.set(Priority,float((n/17)%3));q.set(Legato,float((n/17)%2));q.set(Cut,float(100+n%7000));q.set(Res,float(n%8));}
    auto start=std::chrono::steady_clock::now();h2.run(q,n%97==0?&a:n%97==32?&higher:n%97==64?&offHigh:nullptr);
    double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.elapsed+=ns;maxBlock=std::max(maxBlock,ns);s.add(h2);
   }
   q.set(AD,80);q.set(FD,80);q.set(DecayOn,1);for(int j=0;j<5;j++)q.set(On1+j,0);q.set(Feedback,0);
   for(int n=0;n<release;n++){h2.run(q,n==0?&panic:nullptr);if(n>=release-10)for(int k=0;k<size;k++)tail+=double(h2.l[k])*h2.l[k]+double(h2.r[k])*h2.r[k];}
   check(s.power>1e-8&&s.elapsed>0&&tail<1e-7&&q.testHeldCount()==0&&q.testSelectedKey()==-1,"final endurance or tail");
   struct rusage usage{};check(getrusage(RUSAGE_SELF,&usage)==0,"host memory observation");
   stress<<rate<<','<<size<<','<<double(active*size)/rate<<','<<s.peak<<','<<10*std::log10(s.power/s.samples)<<','<<s.elapsed/s.samples<<','<<maxBlock<<','<<tail<<','<<q.testLadderRecoveries()+q.testNonlinearRecoveries()+q.testFeedbackRecoveries()<<','<<q.testHeldCount()<<','<<usage.ru_maxrss<<'\n';
  }
  std::cout<<"PASS final contour qualification: 1608 factory renders, 8 spectra, 4 endurance cases and 4 cache timings at "<<rate<<" Hz\n";
 }
 check(bool(factory)&&bool(stress)&&bool(spectra)&&bool(cache),"final reports write");
}
