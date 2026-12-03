#define main contour_final_main
#include "contour_final.cpp"
#undef main
void setupLab(MiniLegend& p,int mode){
 config(p,7);p.set(AnalogAge,mode?70.f:0.f);p.set(CircuitProfile,2);p.set(Tolerance1,mode?7.f:0.f);p.set(HeatDepth,mode?10.f:0.f);p.set(WanderDepth,mode?3.f:0.f);
 for(int j=0;j<4;j++){
  p.set(lfoParam(j,Depth),mode==2?20.f:0.f);p.set(lfoParam(j,Destination),j%3);
  p.set(adsrParam(j,EnvDepth),mode==2?15.f:0.f);p.set(adsrParam(j,EnvDest),j%3);
 }
 for(int j=0;j<16;j++){
  p.set(matrixParam(j,MatrixOn),mode==2?1.f:0.f);
  p.set(matrixParam(j,MatrixSource),j%12);p.set(matrixParam(j,MatrixDest),j%5);
  p.set(matrixParam(j,MatrixDepth),mode==2?(j%2?12.f:-12.f):0.f);
 }
}

#include <filesystem>
void finalConfig(MiniLegend& p,int profile,int age,bool full){
 setupLab(p,full?2:0);p.set(CircuitProfile,profile);p.set(AnalogAge,age);
 p.set(HeatDepth,full?15.f:0.f);p.set(WanderDepth,full?5.f:0.f);
 p.set(Tolerance1,full?7.f:0.f);p.set(Tolerance2,full?-5.f:0.f);p.set(Tolerance3,full?3.f:0.f);
}
void writeLE(std::ofstream& f,uint32_t v,int n){for(int i=0;i<n;i++)f.put(char((v>>(8*i))&255));}
void finalWav(const std::string& path,const std::vector<float>& data,double gain){
 std::ofstream f(path,std::ios::binary);check(bool(f),"lab final WAV");
 f.write("RIFF",4);writeLE(f,uint32_t(36+data.size()*3),4);f.write("WAVEfmt ",8);writeLE(f,16,4);writeLE(f,1,2);writeLE(f,2,2);
 writeLE(f,48000,4);writeLE(f,288000,4);writeLE(f,6,2);writeLE(f,24,2);f.write("data",4);writeLE(f,uint32_t(data.size()*3),4);
 for(float x:data){double v=x*gain;check(std::isfinite(v)&&std::abs(v)<=1,"lab WAV bounds");writeLE(f,uint32_t(int32_t(std::llround(v*8388607))),3);}
 check(bool(f),"lab WAV write");
}
double dbRms(const Stats& s){return 10*std::log10(std::max(s.power/s.samples,1e-15));}
double dbPeak(const Stats& s){return 20*std::log10(std::max(s.peak,1e-15));}
long rss(){struct rusage u{};check(getrusage(RUSAGE_SELF,&u)==0,"lab RSS");return u.ru_maxrss;}
int main(){
 std::ofstream factory("lab-final-factory.csv"),end("lab-final-endurance.csv"),pitch("lab-final-pitch.csv"),listen("lab-final-listening.csv");
 std::ofstream retry("lab-final-extended.csv");
 check(bool(factory)&&bool(end)&&bool(pitch)&&bool(listen)&&bool(retry),"lab final reports");
 retry<<std::setprecision(12)<<"host_rate,program,profile,age_percent,seconds,rms_dbfs,peak_dbfs,delta_db,first_audible_seconds\n";
 factory<<std::setprecision(12)<<"host_rate,program,profile,age_percent,rms_dbfs,peak_dbfs,delta_db,ns_per_host_sample,process_peak_rss_kib\n";
 end<<std::setprecision(12)<<"host_rate,block_size,seconds,max_thermal_cents,warm_error_cents,peak,tail_energy,held_after_panic,ns_per_host_sample,process_peak_rss_kib\n";
 pitch<<std::setprecision(12)<<"host_rate,oscillator,profile,age_percent,expected_cents,measured_cents,error_cents\n";
 listen<<std::setprecision(12)<<"program,a_rms_dbfs,b_rms_dbfs,matched_delta_db,matched_peak_dbfs\n";
 for(int rate:{44100,48000,96000}){
  MiniLegend p;Host h(rate,128);
  auto on=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),off=mpc::MidiEvent::noteOff(0,55);
  for(int program=0;program<201;program++)for(int profile=0;profile<3;profile++){
   double ref=0;
   for(int age:{0,25,50,75,100}){
    p.setProgram(program);finalConfig(p,profile,age,true);p.prepare(rate,128);Stats s;
    const int blocks=rate/128/8;
    for(int n=0;n<blocks;n++){
     auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:n==blocks/3?&b:n==2*blocks/3?&off:nullptr);
     s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
    }
    check(s.samples>0&&s.elapsed>0,"lab factory timing");
    const double db=dbRms(s);if(age==0)ref=db;
    factory<<rate<<','<<program<<','<<profile<<','<<age<<','<<db<<','<<dbPeak(s)<<','<<db-ref<<','<<s.elapsed/s.samples<<','<<rss()<<'\n';
   }
  }
  // The short phrase reaches the measurement floor for two Clockwork programs.
  // Repeat all 90 configurations with the original arp settings and longer held notes.
  for(int program:{134,138})for(int profile=0;profile<3;profile++){
   double ref=0;
   for(int age:{0,25,50,75,100}){
    p.setProgram(program);finalConfig(p,profile,age,true);p.prepare(rate,128);
    Stats s;double first=-1;
    auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),offB=mpc::MidiEvent::noteOff(0,55),offA=mpc::MidiEvent::noteOff(0,48);
    for(int pos=0;pos<2*rate;){
     int boundary=pos<rate/2?rate/2:pos<rate?rate:pos<rate+rate/2?rate+rate/2:2*rate;
     h.c.numFrames=std::min(128,boundary-pos);
     h.run(p,pos==0?&a:pos==rate/2?&b:pos==rate?&offB:pos==rate+rate/2?&offA:nullptr);
     s.add(h);
     if(first<0)for(int k=0;k<h.c.numFrames;k++)if(std::max(std::abs(h.l[k]),std::abs(h.r[k]))>1e-5f){first=double(pos+k)/rate;break;}
     pos+=h.c.numFrames;
    }
    const double db=dbRms(s);if(age==0)ref=db;
    if(db<=-100||first<0)std::cerr<<"extended silent program="<<program<<" rate="<<rate<<" profile="<<profile<<" age="<<age<<" RMS="<<db<<"\n";
    check(s.samples==2*rate&&db>-100&&first>=0,"lab extended audible");
    retry<<rate<<','<<program<<','<<profile<<','<<age<<','<<2<<','<<db<<','<<dbPeak(s)<<','<<db-ref<<','<<first<<'\n';
   }
  }
  h.c.numFrames=128;
  constexpr double coeff[3][3]={{-3.,2.,-1.},{-6.,4.,-3.},{-12.,8.,-6.}};
  for(int profile=0;profile<3;profile++)for(int age:{0,25,50,75,100})for(int j=0;j<3;j++){
   MiniLegend q,ref;Host a(rate,128),bHost(rate,128);
   for(auto* s:{&q,&ref}){
    s->setProgram(0);setupLab(*s,0);s->set(VcoEngine,1);s->set(VcoBehaviour,0);s->set(Drift,0);s->set(ArpOn,0);s->set(OscMod,0);
    s->set(Tolerance1+j,7);s->set(CircuitProfile,profile);
   }
   q.set(AnalogAge,age);q.prepare(rate,128);ref.prepare(rate,128);
   auto note=mpc::MidiEvent::noteOn(0,60,100);a.run(q,&note);bHost.run(ref,&note);
   for(int n=0;n<40;n++){a.run(q);bHost.run(ref);}
   a.c.numFrames=bHost.c.numFrames=1;
   double x=q.testVcoPhase(j),y=ref.testVcoPhase(j);a.run(q);bHost.run(ref);
   double dx=wrapPhase(q.testVcoPhase(j)-x),dy=wrapPhase(ref.testVcoPhase(j)-y);
   check(dx>0&&dy>0,"lab final phase increment");
   double measured=1200*std::log2(dx/dy),expected=coeff[profile][j]*q.get(AnalogAge)*.01,error=measured-expected;
   check(std::abs(error)<.02,"lab final pitch");
   pitch<<rate<<','<<j<<','<<profile<<','<<age<<','<<expected<<','<<measured<<','<<error<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend q;q.setProgram(0);finalConfig(q,2,100,true);q.set(ArpOn,0);q.set(FxBypass,1);q.prepare(rate,size);
   Host sh(rate,size);Stats s;double maxCents=0,tail=0;int blocks=(size==512?120:10)*rate/size;
   auto a=mpc::MidiEvent::noteOn(0,60,100),higher=mpc::MidiEvent::noteOn(1,67,90),offHigh=mpc::MidiEvent::noteOff(1,67),panic=mpc::MidiEvent::cc(0,123,0);
   for(int n=0;n<blocks;n++){
    if(n%97==0)for(int j=0;j<16;j++){q.set(matrixParam(j,MatrixDest),(j+n)%5);q.set(matrixParam(j,MatrixSource),(j+n)%12);}
    auto start=std::chrono::steady_clock::now();sh.run(q,n%97==0?&a:n%97==32?&higher:n%97==64?&offHigh:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(sh);
    for(int j=0;j<3;j++)maxCents=std::max(maxCents,std::abs(1200*std::log2(q.testLabThermalRatio(j))));
   }
   double warm=0;for(int j=0;j<3;j++){
    const double expected=LabThermal::cents(j,q.testLabThermalSeconds(),q.get(HeatDepth),q.get(WanderDepth),q.get(AnalogAge)*.01);
    warm=std::max(warm,std::abs(1200*std::log2(q.testLabThermalRatio(j))-expected));
   }
   q.set(AD,80);q.set(FD,80);q.set(DecayOn,1);for(int j=0;j<5;j++)q.set(On1+j,0);q.set(Feedback,0);
   for(int n=0;n<2*rate/size;n++){
    sh.run(q,n==0?&panic:nullptr);
    if(n>=2*rate/size-10)for(int k=0;k<size;k++)tail+=double(sh.l[k])*sh.l[k]+double(sh.r[k])*sh.r[k];
   }
   check(maxCents<=25.000001&&warm<.05&&tail<1e-7&&q.testHeldCount()==0&&q.testSelectedKey()==-1,"lab final endurance");
   end<<rate<<','<<size<<','<<double(blocks*size)/rate<<','<<maxCents<<','<<warm<<','<<s.peak<<','<<tail<<','<<q.testHeldCount()<<','<<s.elapsed/s.samples<<','<<rss()<<'\n';
  }
  std::cout<<"PASS lab final: 3015 factory, 45 pitch, 4 endurance at "<<rate<<" Hz\n";
 }
 std::filesystem::create_directories("lab-final-listening");
 for(int program:{0,152,157,183,187,194}){
  std::array<Stats,2> stats{};std::array<std::vector<float>,2> data;
  for(int mode=0;mode<2;mode++){
   MiniLegend p;p.setProgram(program);finalConfig(p,2,mode?100:0,mode!=0);p.prepare(48000,128);
   Host h(48000,128);auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),offB=mpc::MidiEvent::noteOff(0,55),offA=mpc::MidiEvent::noteOff(0,48);
   for(int pos=0;pos<96000;){
    int boundary=pos<24000?24000:pos<48000?48000:pos<72000?72000:96000;
    h.c.numFrames=std::min(128,boundary-pos);
    h.run(p,pos==0?&a:pos==24000?&b:pos==48000?&offB:pos==72000?&offA:nullptr);stats[mode].add(h);
    for(int n=0;n<h.c.numFrames;n++){data[mode].push_back(h.l[n]);data[mode].push_back(h.r[n]);}pos+=h.c.numFrames;
   }
   check(stats[mode].power>1e-8,"lab listening silence");
  }
  double a=dbRms(stats[0]),b=dbRms(stats[1]),pa=dbPeak(stats[0]),pb=dbPeak(stats[1]),target=std::min({a,b,a-pa-3,b-pb-3});
  double ga=target-a,gb=target-b,peak=std::max(pa+ga,pb+gb),delta=(b+gb)-(a+ga);
  check(ga<=1e-9&&gb<=1e-9&&peak<=-3+1e-8&&std::abs(delta)<1e-6,"lab matched listening");
  std::string prefix="lab-final-listening/p"+std::to_string(program)+"-";
  finalWav(prefix+"A-brut.wav",data[0],1);finalWav(prefix+"B-brut.wav",data[1],1);
  finalWav(prefix+"A-egalise.wav",data[0],std::pow(10.,ga/20));finalWav(prefix+"B-egalise.wav",data[1],std::pow(10.,gb/20));
  listen<<program<<','<<a<<','<<b<<','<<delta<<','<<peak<<'\n';
 }
 check(bool(factory)&&bool(end)&&bool(pitch)&&bool(listen)&&bool(retry),"lab final reports write");
}
