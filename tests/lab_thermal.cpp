#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream model("lab-thermal-model.csv"),trans("lab-thermal-transitions.csv"),factory("lab-thermal-factory.csv"),spec("lab-thermal-spectrum.csv");
 check(bool(model)&&bool(trans)&&bool(factory)&&bool(spec),"thermal reports");
 model<<std::setprecision(12)<<"host_rate,oscillator,mode,age_percent,seconds,cents\n";
 trans<<std::setprecision(12)<<"host_rate,block_size,max_step,final_error\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,ns_per_host_sample,state_bytes,process_peak_rss_kib\n";
 spec<<std::setprecision(12)<<"host_rate,mode,centroid_hz,harmonic_band_ratio\n";
 for(int rate:{44100,48000,96000}){
  for(int j=0;j<3;j++)for(int mode=0;mode<4;mode++)for(int age:{0,100})for(int sec:{0,1,10,30,60,120}){
   double h=mode&1?15.:0.,w=mode&2?5.:0.;
   double c=LabThermal::cents(j,sec,h,w,age*.01);
   check(std::isfinite(c)&&std::abs(c)<=25+1e-10,"thermal model bound");
   if(mode==0)check(c==0.,"thermal neutral model");
   if(mode==1&&sec==120)check(std::abs(c)<.5,"warm convergence");
   if(mode==2)check(std::abs(c)<=6.25+1e-12,"wander bound");
   model<<rate<<','<<j<<','<<mode<<','<<age<<','<<sec<<','<<c<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);config(p,7);p.set(AnalogAge,100);p.set(Tolerance1,7);p.prepare(rate,size);
   Host h(rate,size);auto on=mpc::MidiEvent::noteOn(0,60,100);h.run(p,&on);
   double maxStep=0;
   for(int mode=0;mode<3;mode++){
    p.set(HeatDepth,mode==0?15.f:0.f);p.set(WanderDepth,mode==1?5.f:0.f);
    h.c.numFrames=1;
    for(int n=0;n<int(rate*.05)+2;n++){
     std::array<double,3> prev{};for(int j=0;j<3;j++)prev[j]=p.testLabThermalRatio(j);
     double t=p.testLabThermalSeconds();h.run(p);
     check(p.testLabThermalSeconds()>t,"thermal clock advance");
     for(int j=0;j<3;j++){
      double ratio=p.testLabThermalRatio(j);
      check(std::abs(1200*std::log2(ratio))<=25+1e-9,"integrated thermal bound");
      maxStep=std::max(maxStep,std::abs(ratio-prev[j]));
     }
    }
    h.c.numFrames=size;h.run(p);
    if(mode<2)check(p.testLabThermalRatio(0)!=1.,"active thermal engine");
   }
   double err=0;for(int j=0;j<3;j++)err=std::max(err,std::abs(p.testLabThermalRatio(j)-1.));
   check(err==0&&maxStep<=.05/(rate*.03)+1e-12,"thermal neutral return or slew");
   check(std::abs(p.get(Tolerance1)-7)<.001&&p.get(AnalogAge)==100,"thermal preserves independent controls");
   p.set(HeatDepth,12);p.set(WanderDepth,4);auto state=p.internalSaveState();MiniLegend restored;
   check(restored.internalLoadState(state.data(),state.size())&&std::abs(restored.get(HeatDepth)-12)<.001&&std::abs(restored.get(WanderDepth)-4)<.001,"thermal state");
   restored.setProgram(4);check(std::abs(restored.get(HeatDepth)-12)<.001&&std::abs(restored.get(WanderDepth)-4)<.001,"thermal project preference");
   trans<<rate<<','<<size<<','<<maxStep<<','<<err<<'\n';
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100);
  check(p.numParams()==Count&&p.numPrograms()==201,"thermal contract");
  for(int program=0;program<201;program++)for(int mode=0;mode<3;mode++){
   p.setProgram(program);config(p,7);p.set(AnalogAge,mode==2?100.f:0.f);p.set(HeatDepth,mode?15.f:0.f);p.set(WanderDepth,mode?5.f:0.f);p.prepare(rate,128);
   Stats s;
   for(int n=0;n<rate/128/4;n++){
    auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
   }
   check(s.power>1e-8&&s.elapsed>0,"thermal factory energy");
   struct rusage usage{};check(getrusage(RUSAGE_SELF,&usage)==0,"thermal RSS");
   factory<<rate<<','<<program<<','<<mode<<','<<10*std::log10(s.power/s.samples)<<','<<20*std::log10(s.peak)<<','<<s.elapsed/s.samples<<','<<sizeof(LabThermal)<<','<<usage.ru_maxrss<<'\n';
  }
  for(int mode=0;mode<3;mode++){
   MiniLegend q;q.setProgram(0);config(q,7);q.set(ArpOn,0);q.set(FxBypass,1);q.set(AS,80);q.set(AnalogAge,mode==2?100.f:0.f);q.set(HeatDepth,mode?15.f:0.f);q.set(WanderDepth,mode?5.f:0.f);q.prepare(rate,128);
   Host sh(rate,128);auto midi=mpc::MidiEvent::noteOn(0,48,100);
   for(int n=0;n<rate/128/2;n++)sh.run(q,n==0?&midi:nullptr);
   constexpr int N=4096;std::array<double,N> x{};
   for(int n=0;n<N;n+=128){sh.run(q);for(int k=0;k<128;k++)x[n+k]=.5*(sh.l[k]+sh.r[k])*(.5-.5*std::cos(2*3.141592653589793*(n+k)/(N-1)));}
   double total=0,weighted=0,harm=0;
   for(int bin=1;bin<=N/2;bin++){
    std::complex<double> z{};for(int k=0;k<N;k++)z+=x[k]*std::polar(1.,-2*3.141592653589793*bin*k/N);
    double power=std::norm(z),hz=double(bin)*rate/N;
    total+=power;weighted+=hz*power;
    double fundamental=440*std::exp2((48.-69.)/12.);
    if(std::abs(hz/fundamental-std::round(hz/fundamental))*fundamental<=2.*rate/N)harm+=power;
   }
   check(total>0&&std::isfinite(total)&&weighted>0&&harm<=total,"thermal spectrum");
   spec<<rate<<','<<mode<<','<<weighted/total<<','<<harm/total<<'\n';
  }
  std::cout<<"PASS lab thermal: 144 model points, 4 transition cases, 603 factory renders and 3 spectra at "<<rate<<" Hz\n";
 }
 check(bool(model)&&bool(trans)&&bool(factory)&&bool(spec),"thermal reports write");
}
