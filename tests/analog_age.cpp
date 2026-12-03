#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream profiles("analog-age-profiles.csv"),trans("analog-age-transitions.csv"),factory("analog-age-factory.csv");
 check(bool(profiles)&&bool(trans)&&bool(factory),"age reports open");
 profiles<<std::setprecision(12)<<"host_rate,profile,age_percent,component,expected_ratio,actual_ratio,error\n";
 trans<<std::setprecision(12)<<"host_rate,block_size,max_step,final_error\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,ns_per_host_sample,profile_state_bytes,process_peak_rss_kib\n";
 constexpr double coeff[3][5]={{-3.,2.,-1.,-.025,.025},{-6.,4.,-3.,-.075,.10},{-12.,8.,-6.,-.12,.18}};
 for(int rate:{44100,48000,96000}){
  for(int profile=0;profile<3;profile++)for(int age:{0,50,100}){
   MiniLegend p;p.setProgram(0);config(p,7);p.set(AnalogAge,float(age));p.set(CircuitProfile,float(profile));p.set(Tolerance2,7);p.prepare(rate,128);
   Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,60,100);h.run(p,&on);
   double actualAge=p.get(AnalogAge)*.01;
   for(int j=0;j<5;j++){
    double expected=j<3?std::exp2(actualAge*coeff[profile][j]/1200.):1+actualAge*coeff[profile][j];
    double actual=p.testAgeGain(j),error=actual-expected;
    check(std::abs(error)<1e-12,"age profile ratio");
    profiles<<rate<<','<<profile<<','<<age<<','<<j<<','<<expected<<','<<actual<<','<<error<<'\n';
   }
   check(std::abs(p.get(Tolerance2)-7)<.001&&std::abs(p.testToleranceGain(1)-std::exp2(double(p.get(Tolerance2))/1200.))<1e-12,"age independent manual tolerance");
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);config(p,7);p.set(AnalogAge,0);p.prepare(rate,size);
   Host h(rate,size);auto on=mpc::MidiEvent::noteOn(0,60,100);h.run(p,&on);
   double step=0;
   for(int k=0;k<4;k++){
    p.set(CircuitProfile,float(k%3));p.set(AnalogAge,k==3?0.f:100.f);h.c.numFrames=1;
    for(int n=0;n<int(rate*.031)+2;n++){
     std::array<double,5> prev{};for(int j=0;j<5;j++)prev[j]=p.testAgeGain(j);
     h.run(p);
     for(int j=0;j<5;j++)step=std::max(step,std::abs(p.testAgeGain(j)-prev[j]));
    }
    const auto expected=AgeProfile::target(p.get(AnalogAge),p.getInt(CircuitProfile));
    for(int j=0;j<5;j++)check(std::abs(p.testAgeGain(j)-expected[j])<1e-12,"age transition settled");
    h.c.numFrames=size;h.run(p);
   }
   double err=0;for(int j=0;j<5;j++)err=std::max(err,std::abs(p.testAgeGain(j)-1.));
   check(step<=.18/(rate*.03)+1e-12&&err==0,"age transition bound");
   p.set(AnalogAge,70);p.set(CircuitProfile,2);auto state=p.internalSaveState();MiniLegend restored;
   check(restored.internalLoadState(state.data(),state.size())&&std::abs(restored.get(AnalogAge)-70)<.001&&restored.getInt(CircuitProfile)==2,"age state");
   restored.setProgram(4);check(std::abs(restored.get(AnalogAge)-70)<.001&&restored.getInt(CircuitProfile)==2,"age project preference");
   trans<<rate<<','<<size<<','<<step<<','<<err<<'\n';
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100);
  check(p.numParams()==Count&&p.numPrograms()==201,"age contract");
  for(int program=0;program<201;program++)for(int mode=0;mode<4;mode++){
   p.setProgram(program);config(p,7);p.set(CircuitProfile,float(std::max(0,mode-1)));p.set(AnalogAge,mode?100.f:0.f);p.prepare(rate,128);
   Stats s;
   for(int n=0;n<rate/128/4;n++){
    auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
   }
   check(s.power>1e-8&&s.elapsed>0,"age factory energy");
   struct rusage usage{};check(getrusage(RUSAGE_SELF,&usage)==0,"age RSS");
   factory<<rate<<','<<program<<','<<mode<<','<<10*std::log10(s.power/s.samples)<<','<<20*std::log10(s.peak)<<','<<s.elapsed/s.samples<<','<<sizeof(AgeProfile)<<','<<usage.ru_maxrss<<'\n';
  }
  std::cout<<"PASS analog age: 45 profile ratios, 4 transition cases and 804 factory renders at "<<rate<<" Hz\n";
 }
 check(bool(profiles)&&bool(trans)&&bool(factory),"age reports write");
}
