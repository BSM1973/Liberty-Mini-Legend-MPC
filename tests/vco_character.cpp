#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <filesystem>
using namespace ml;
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
int main(){
 std::filesystem::create_directories("vco-listening");
 std::ofstream report("vco-character.csv"),trans("vco-transitions.csv");
 check(bool(report)&&bool(trans),"report open");
 report<<std::setprecision(12)<<"host_rate,shape,midi_note,character,mean,ac_rms,ac_peak,matched_gain_db\n";
 trans<<std::setprecision(12)<<"host_rate,from_shape,to_shape,phase_error_cycles,max_sample_delta\n";
 for(int rate:{44100,48000,96000}){
  int fs=rate*2;
  for(int shape=0;shape<6;shape++)for(int note:{36,60,84}){
   double hz=440.*std::exp2((note-69)/12.);
   std::vector<float> neutral;
   for(int character=0;character<2;character++){
    PrecisionVco v;std::vector<float> signal;signal.reserve(rate);
    double d=hz/fs;
    // Oscillator before mixer/filter, downsampled by the same 7-tap FIR.
    std::array<float,7> hist{};
    for(int i=0;i<fs+256;i++){
     double p=v.phase;float a=v.next(d,shape);
     float y=float(PrecisionVco::character(a,p,d,shape,float(character)));
     check(std::isfinite(y)&&std::abs(y)<=1.00001f,"character bounds");
     for(int k=6;k>0;k--)hist[k]=hist[k-1];hist[0]=y;
     if(i>=256&&i%2==1)signal.push_back(-.0456359f*(hist[0]+hist[6])+.2956359f*(hist[2]+hist[4])+.5f*hist[3]);
    }
    check(signal.size()==size_t(rate),"render length");
    auto st=stats(signal);check(st.rms>.05,"character RMS");
    if(character==0)neutral=signal;else check(neutral!=signal,"character not active");
    report<<rate<<','<<shape<<','<<note<<','<<character<<','<<st.mean<<','<<st.rms<<','<<st.peak<<','<<20*std::log10(std::pow(10.,-18./20.)/st.rms)<<'\n';
    if(rate==48000&&note==60)wav("vco-listening/forme-"+std::to_string(shape)+"-"+(character?"vintage":"neutre")+".wav",signal,rate,st);
   }
  }
  // All 30 ordered waveform transitions with continuous phase at a low test pitch.
  for(int from=0;from<6;from++)for(int to=0;to<6;to++)if(from!=to){
   VcoPair v;float d=110.f/fs,ramp=100.f/fs;
   for(int i=0;i<fs/20;i++)v.next(d,from,true,ramp);
   const double start=v.precision.phase;
   float last=v.next(d,from,true,ramp),maxDelta=0;
   int count=fs/100;
   for(int i=0;i<count;i++){float y=v.next(d,to,true,ramp);check(std::isfinite(y),"transition finite");maxDelta=std::max(maxDelta,std::abs(y-last));last=y;}
   double err=std::abs(std::remainder(v.precision.phase-start-(count+1)*double(d),1.));
   check(err<1e-8&&v.shapeBlend==1.f,"phase or transition settling");
   check(maxDelta<=2.00001f,"transition bound");
   trans<<rate<<','<<from<<','<<to<<','<<err<<','<<maxDelta<<'\n';
  }
  // Rapid reselection must keep a convex blend and never reset oscillator phase.
  VcoPair v;float d=220.f/fs,ramp=100.f/fs;
  for(int i=0;i<fs/10;i++){
   float y=v.next(d,(i/17)%6,true,ramp,double(d),1);
   check(std::isfinite(y)&&std::abs(y)<=1.21f,"rapid waveform change");
  }
  MiniLegend s;s.set(VcoCharacter,1);s.set(VcoEngine,1);
  auto state=s.internalSaveState();MiniLegend restored;
  check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(VcoCharacter)==1,"character persistence");
  restored.setProgram(4);check(restored.getInt(VcoCharacter)==1,"project setting");
  std::cout<<"PASS character spectra, listening renders, all 30 shape transitions and state "<<rate<<" Hz\n";
 }
 check(bool(report)&&bool(trans),"report write");
}
