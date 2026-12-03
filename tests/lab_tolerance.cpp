#define main contour_final_main
#include "contour_final.cpp"
#undef main
double wrap(double x){return x-std::floor(x);}
int main(){
 std::ofstream pitch("lab-tolerance-pitch.csv"),trans("lab-tolerance-transitions.csv"),factory("lab-tolerance-factory.csv");
 check(bool(pitch)&&bool(trans)&&bool(factory),"lab reports open");
 pitch<<std::setprecision(12)<<"host_rate,oscillator,requested_cents,actual_cents,phase_error_cents,other_gain_error\n";
 trans<<std::setprecision(12)<<"host_rate,block_size,max_step,final_gain\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,ns_per_host_sample\n";
 for(int rate:{44100,48000,96000}){
  for(int j=0;j<3;j++)for(int cents:{-20,-10,0,10,20}){
   MiniLegend p,ref;Host h(rate,128),hr(rate,128);
   for(auto* q:{&p,&ref}){
    q->setProgram(0);q->set(VcoEngine,1);q->set(VcoBehaviour,0);q->set(Drift,0);q->set(ArpOn,0);q->set(OscMod,0);
   }
   p.set(Tolerance1+j,float(cents));p.prepare(rate,128);ref.prepare(rate,128);
   auto on=mpc::MidiEvent::noteOn(0,60,100);h.run(p,&on);hr.run(ref,&on);
   for(int n=0;n<40;n++){h.run(p);hr.run(ref);}
   h.c.numFrames=hr.c.numFrames=1;
   double a=p.testVcoPhase(j),b=ref.testVcoPhase(j);
   h.run(p);hr.run(ref);
   double da=wrap(p.testVcoPhase(j)-a),db=wrap(ref.testVcoPhase(j)-b);
   check(da>0&&db>0,"lab phase increment");
   double measured=1200*std::log2(da/db),actual=p.get(Tolerance1+j),err=measured-actual,other=0;
   for(int k=0;k<3;k++)if(k!=j)other=std::max(other,std::abs(p.testToleranceGain(k)-1));
   check(std::abs(err)<.02&&other<1e-12,"lab pitch accuracy or isolation");
   pitch<<rate<<','<<j<<','<<cents<<','<<measured<<','<<err<<','<<other<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);p.set(VcoEngine,1);p.set(Tolerance1,-20);p.prepare(rate,size);
   Host h(rate,size);auto on=mpc::MidiEvent::noteOn(0,60,100);h.run(p,&on);
   double step=0;
   for(float target:{20.f,-20.f,0.f}){
    p.set(Tolerance1,target);h.c.numFrames=1;
    for(int n=0;n<int(rate*.031)+2;n++){
     double prev=p.testToleranceGain(0);h.run(p);
     step=std::max(step,std::abs(p.testToleranceGain(0)-prev));
    }
    check(std::abs(p.testToleranceGain(0)-std::exp2(double(p.get(Tolerance1))/1200.))<1e-12,"lab settled");
    h.c.numFrames=size;h.run(p);
   }
   // The harness observes one host sample, which contains two DSP steps.
   const double hostLimit=(std::exp2(20./1200.)-std::exp2(-20./1200.))/(rate*.030);
   if(step>hostLimit+1e-12||p.testToleranceGain(0)!=1.)
    std::cerr<<std::setprecision(17)<<"lab transition rate="<<rate<<" block="<<size<<" observed="<<step<<" hostLimit="<<hostLimit<<" final="<<p.testToleranceGain(0)<<" actual cents="<<p.get(Tolerance1)<<"\n";
   check(step<=hostLimit+1e-12&&p.testToleranceGain(0)==1.,"lab transition");
   p.set(Tolerance2,12);auto state=p.internalSaveState();MiniLegend restored;
   check(restored.internalLoadState(state.data(),state.size())&&std::abs(restored.get(Tolerance2)-12)<.001,"lab restore");
   restored.setProgram(4);check(std::abs(restored.get(Tolerance2)-12)<.001,"lab project preference");
   trans<<rate<<','<<size<<','<<step<<','<<p.testToleranceGain(0)<<'\n';
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100);
  check(p.numParams()==Count&&p.numPrograms()==201,"lab parameter contract");
  for(int program=0;program<201;program++)for(int mode=0;mode<3;mode++){
   p.setProgram(program);config(p,7);p.set(Tolerance1,mode==1?-20.f:mode==2?20.f:0.f);p.set(Tolerance2,mode==1?10.f:mode==2?-10.f:0.f);p.set(Tolerance3,mode==1?20.f:mode==2?-20.f:0.f);p.prepare(rate,128);
   Stats s;for(int n=0;n<rate/128/4;n++){
    auto start=std::chrono::steady_clock::now();h.run(p,n==0?&on:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
   }
   check(s.power>1e-8&&s.elapsed>0,"lab factory energy");
   factory<<rate<<','<<program<<','<<mode<<','<<10*std::log10(s.power/s.samples)<<','<<20*std::log10(s.peak)<<','<<s.elapsed/s.samples<<'\n';
  }
  std::cout<<"PASS lab tolerance: 15 pitch measurements, 4 transitions and 603 factory renders at "<<rate<<" Hz\n";
 }
 check(bool(pitch)&&bool(trans)&&bool(factory),"lab reports write");
}
