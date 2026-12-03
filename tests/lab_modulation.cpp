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
struct RefEnv {
 float value=0,start=0;double progress=0;int stage=0;
 void begin(int s){stage=s;start=value;progress=0;}
 void step(double sr,float a,float d,float s,float r){
  if(stage==0)return;
  if(stage==3){value=s;return;}
  const float ms=stage==1?a:stage==2?d:r,target=stage==1?1.f:stage==2?s:0.f;
  progress=std::min(1.,progress+1000./(sr*std::max(1.f,ms)));
  value=std::clamp(start+(target-start)*float(progress),0.f,1.f);
  if(progress>=1.-1e-10){value=target;if(stage==1)begin(2);else if(stage==2)stage=3;else stage=0;}
 }
};
int main(){
 std::ofstream tempo("lab-modulation-tempo.csv"),adsr("lab-modulation-adsr.csv"),matrixReport("lab-modulation-matrix.csv"),stress("lab-modulation-stress.csv"),factory("lab-modulation-factory.csv");
 check(bool(tempo)&&bool(adsr)&&bool(matrixReport)&&bool(stress)&&bool(factory),"modulation reports");
 tempo<<std::setprecision(12)<<"host_rate,lfo,division,bpm,max_wave_error\n";
 adsr<<std::setprecision(12)<<"host_rate,envelope,duration_ms,max_value_error,final_value\n";
 matrixReport<<std::setprecision(12)<<"host_rate,route,destination,gain_error,max_gain_step\n";
 stress<<std::setprecision(12)<<"host_rate,block_size,peak,held_after_panic,max_route_gain,ns_per_host_sample,process_peak_rss_kib\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,ns_per_host_sample,process_peak_rss_kib\n";
 for(int rate:{44100,48000,96000}){
  for(int division=0;division<7;division++)for(int bpm:{60,120,180}){
   MiniLegend p;p.setProgram(0);setupLab(p,2);p.set(ArpOn,0);
   for(int j=0;j<4;j++){p.set(lfoParam(j,Shape),0);p.set(lfoParam(j,Sync),1);p.set(lfoParam(j,Division),division);p.set(PhaseLockBase+j,1);}
   p.prepare(rate,128);Host h(rate,128);
   auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=bpm;
   std::array<double,4> errors{};
   for(double ppq:{-.75,0.,.125,7.3}){
    t.ppqPos=ppq;h.run(p);
    const double phase=wrapPhase(ppq/divisionBeats(division)+127*bpm/(60.*divisionBeats(division)*rate));
    for(int j=0;j<4;j++)errors[j]=std::max(errors[j],std::abs(double(p.get(LfoReadBase+j))-lfoWave(phase,0)));
   }
   for(int j=0;j<4;j++){check(errors[j]<.0002,"mod tempo phase");tempo<<rate<<','<<j<<','<<division<<','<<bpm<<','<<errors[j]<<'\n';}
  }
  for(int duration:{10,30,70}){
   MiniLegend p;p.setProgram(0);setupLab(p,2);p.set(ArpOn,0);p.set(Legato,0);
   for(int j=0;j<4;j++){
    p.set(adsrParam(j,Attack),duration);p.set(adsrParam(j,Decay),duration);p.set(adsrParam(j,Sustain),40+10*j);p.set(adsrParam(j,Release),duration);
   }
   p.prepare(rate,128);Host h(rate,128);std::array<RefEnv,4> refs{};std::array<double,4> errors{};
   auto on=mpc::MidiEvent::noteOn(0,60,100),off=mpc::MidiEvent::noteOff(0,60);
   int blocks=rate/128/4+2;
   for(int n=0;n<2*blocks;n++){
    if(n==0||n==blocks)for(auto& e:refs)e.begin(n==0?1:4);
    h.run(p,n==0?&on:n==blocks?&off:nullptr);
    for(int j=0;j<4;j++){
     auto& e=refs[j];
     for(int k=0;k<128;k++)e.step(rate,p.get(adsrParam(j,Attack)),p.get(adsrParam(j,Decay)),p.get(adsrParam(j,Sustain))*.01f,p.get(adsrParam(j,Release)));
     errors[j]=std::max(errors[j],std::abs(double(p.get(AdsrReadBase+j))-e.value));
     check(p.testExtraStage(j)==e.stage,"mod ADSR stage");
    }
   }
   for(int j=0;j<4;j++){check(errors[j]<.00002&&p.get(AdsrReadBase+j)==0,"mod ADSR error");adsr<<rate<<','<<j<<','<<duration<<','<<errors[j]<<','<<p.get(AdsrReadBase+j)<<'\n';}
  }
  {
   MiniLegend p;p.setProgram(0);setupLab(p,2);p.set(ArpOn,0);p.prepare(rate,128);Host h(rate,128);
   for(int j=0;j<16;j++){p.set(matrixParam(j,MatrixSource),8);p.set(matrixParam(j,MatrixDepth),50);}
   auto cc=mpc::MidiEvent::cc(0,1,127);h.run(p,&cc);
   for(int dest=0;dest<5;dest++){
    std::array<double,16> maxStep{};
    for(int j=0;j<16;j++)p.set(matrixParam(j,MatrixDest),dest);
    h.c.numFrames=1;
    for(int n=0;n<rate/100;n++){
     std::array<std::array<double,5>,16> previous{};
     for(int j=0;j<16;j++)for(int k=0;k<5;k++)previous[j][k]=p.testMatrixGain(j,k);
     h.run(p);
     for(int j=0;j<16;j++)for(int k=0;k<5;k++)maxStep[j]=std::max(maxStep[j],std::abs(p.testMatrixGain(j,k)-previous[j][k]));
    }
    h.c.numFrames=128;
    for(int n=0;n<rate/128/4+1;n++)h.run(p);
    for(int j=0;j<16;j++){
     double error=0;for(int k=0;k<5;k++)error=std::max(error,std::abs(p.testMatrixGain(j,k)-(k==dest?.5:0.)));
     check(error<1e-6&&maxStep[j]<.002,"mod route convergence");
     matrixReport<<rate<<','<<j<<','<<dest<<','<<error<<','<<maxStep[j]<<'\n';
    }
   }
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);setupLab(p,2);p.set(ArpOn,0);p.set(FxBypass,1);p.prepare(rate,size);
   Host h(rate,size);Stats s;double maxGain=0;auto on=mpc::MidiEvent::noteOn(0,48,100),cc=mpc::MidiEvent::cc(0,123,0);
   for(int n=0;n<rate/size*2;n++){
    if(n%17==0){
     for(int j=0;j<4;j++){p.set(lfoParam(j,Destination),(j+n)%3);p.set(adsrParam(j,EnvDest),(j+n+1)%3);p.set(adsrParam(j,Attack),1+n%100);}
     for(int j=0;j<16;j++){p.set(matrixParam(j,MatrixDest),(j+n)%5);p.set(matrixParam(j,MatrixSource),(j+n)%12);p.set(matrixParam(j,MatrixDepth),j%2?80:-80);}
    }
    auto begin=std::chrono::steady_clock::now();h.run(p,n==0?&on:n==rate/size?&cc:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-begin).count();s.add(h);
    for(int j=0;j<16;j++)for(int k=0;k<5;k++){double g=std::abs(p.testMatrixGain(j,k));check(std::isfinite(g)&&g<=1+1e-8,"mod bounded gain");maxGain=std::max(maxGain,g);}
   }
   check(p.testHeldCount()==0,"mod panic");
   struct rusage usage{};check(getrusage(RUSAGE_SELF,&usage)==0,"mod RSS");
   stress<<rate<<','<<size<<','<<s.peak<<','<<p.testHeldCount()<<','<<maxGain<<','<<s.elapsed/s.samples<<','<<usage.ru_maxrss<<'\n';
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100);
  for(int program=0;program<201;program++)for(int mode=0;mode<3;mode++){
   p.setProgram(program);setupLab(p,mode);p.prepare(rate,128);Stats s;
   for(int n=0;n<rate/128/4;n++){
    auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
   }
   check(s.elapsed>0&&s.samples>0,"mod factory duration");struct rusage usage{};check(getrusage(RUSAGE_SELF,&usage)==0,"mod factory RSS");
   factory<<rate<<','<<program<<','<<mode<<','<<10*std::log10(std::max(s.power/s.samples,1e-15))<<','<<20*std::log10(std::max(s.peak,1e-15))<<','<<s.elapsed/s.samples<<','<<usage.ru_maxrss<<'\n';
  }
  std::cout<<"PASS LABO modulation: 84 tempo, 12 ADSR, 80 matrix, 4 stress and 603 factory cases at "<<rate<<" Hz\n";
 }
 check(bool(tempo)&&bool(adsr)&&bool(matrixReport)&&bool(stress)&&bool(factory),"modulation reports write");
}
