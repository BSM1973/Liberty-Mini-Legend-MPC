#define main contour_final_main
#include "contour_final.cpp"
#undef main
struct Render {std::vector<float> samples;Stats stats;};
Render render(MiniLegend& p,int rate,int program,int mode,float trim){
 p.setProgram(program);config(p,mode);p.set(OutputTrim,trim);p.prepare(rate,128);
 Host h(rate,128);Render out;const int blocks=rate/128/4;
 auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),off=mpc::MidiEvent::noteOff(0,55);
 for(int n=0;n<blocks;n++){
  h.run(p,n==0?&a:n==blocks/3?&b:n==2*blocks/3?&off:nullptr);
  out.stats.add(h);
  for(int k=0;k<128;k++){out.samples.push_back(h.l[k]);out.samples.push_back(h.r[k]);}
 }
 check(out.stats.power>1e-8,"gain render silent");
 return out;
}
double rmsDb(const Render& r){return 10*std::log10(r.stats.power/r.stats.samples);}
int main(){
 std::ofstream factory("analog-gain-factory.csv"),trans("analog-gain-transitions.csv");
 check(bool(factory)&&bool(trans),"gain reports open");
 factory<<std::setprecision(12)<<"host_rate,program,raw_delta_db,requested_gain_db,actual_gain_db,residual_db,peak_dbfs,waveform_error\n";
 trans<<std::setprecision(12)<<"host_rate,block_size,max_gain_step,final_gain\n";
 for(int rate:{44100,48000,96000}){
  MiniLegend p;
  check(p.numParams()==Count&&p.get(OutputTrim)==0&&!p.param(OutputTrim).automatable,"gain parameter contract");
  for(int program=0;program<201;program++){
   auto ref=render(p,rate,program,0,0),raw=render(p,rate,program,7,0);
   double delta=rmsDb(raw)-rmsDb(ref),peak=20*std::log10(raw.stats.peak);
   double requested=std::clamp(std::min(-delta,-3-peak),-9.,9.);
   auto corrected=render(p,rate,program,7,float(requested));
   float actual=p.get(OutputTrim),gain=std::pow(10.f,actual*.05f);
   check(raw.samples.size()==corrected.samples.size(),"gain sample count");
   double err=0;
   for(size_t n=0;n<raw.samples.size();n++)err=std::max(err,std::abs(double(corrected.samples[n])-double(raw.samples[n]*gain)));
   double residual=rmsDb(corrected)-rmsDb(ref),correctedPeak=20*std::log10(corrected.stats.peak);
   if(std::abs(residual)>=.06||correctedPeak>-3+1e-5||err>=2e-6){
    std::cerr<<"gain fail rate="<<rate<<" program="<<program<<" residual="<<residual<<" peak="<<correctedPeak<<" err="<<err<<"\n";
    throw std::runtime_error("gain candidate");
   }
   factory<<rate<<','<<program<<','<<delta<<','<<requested<<','<<actual<<','<<residual<<','<<correctedPeak<<','<<err<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);config(p,7);p.set(ArpOn,0);p.set(FxBypass,1);p.set(OutputTrim,-9);p.prepare(rate,size);
   Host h(rate,size);auto on=mpc::MidiEvent::noteOn(0,48,100);
   h.run(p,&on);double maxStep=0;
   for(float target:{9.f,-9.f,0.f}){
    p.set(OutputTrim,target);
    // Single-sample host calls expose actual maximum slew, then check settled block processing.
    h.c.numFrames=1;
    for(int n=0;n<int(rate*.021)+2;n++){
     float previous=p.testOutputGain();h.run(p);
     maxStep=std::max(maxStep,std::abs(double(p.testOutputGain())-previous));
    }
    check(p.testOutputGain()==std::pow(10.f,p.get(OutputTrim)*.05f),"gain settled");
    h.c.numFrames=size;h.run(p);
   }
   check(maxStep<.003&&p.testOutputGain()==1,"gain transition");
   p.set(OutputTrim,6);auto state=p.internalSaveState();MiniLegend restored;
   check(restored.internalLoadState(state.data(),state.size())&&std::abs(restored.get(OutputTrim)-6)<.01,"gain restore");
   restored.setProgram(4);check(std::abs(restored.get(OutputTrim)-6)<.01,"gain project preference");
   trans<<rate<<','<<size<<','<<maxStep<<','<<p.testOutputGain()<<'\n';
  }
  std::cout<<"PASS analog gain: 201 manual candidates and 4 transition cases at "<<rate<<" Hz\n";
 }
 check(bool(factory)&&bool(trans),"gain reports write");
}
