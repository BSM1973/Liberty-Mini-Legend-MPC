#define MINI_LEGEND_TEST
#ifdef BASELINE
#include "/tmp/mini_legend_v062.cpp"
#else
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#endif
#include <iostream>
#include <iomanip>
#include <chrono>
#include <sys/resource.h>
using namespace ml;
int main(){
 std::cout<<std::setprecision(12)<<"host_rate,mode,repeat,ns_per_host_sample,process_peak_rss_kib\n";
 for(int rate:{44100,48000,96000})for(int mode=0;mode<2;mode++)for(int rep=0;rep<3;rep++){
  MiniLegend p;p.setProgram(0);p.set(ArpOn,0);p.set(FxBypass,1);
  p.set(AnalogAge,70);p.set(HeatDepth,10);p.set(WanderDepth,3);p.set(VcoEngine,1);p.set(FilterEngine,1);p.set(VcaEngine,1);
  for(int j=0;j<4;j++){p.set(adsrParam(j,EnvDepth),mode?25.f:0.f);p.set(adsrParam(j,Attack),2000);p.set(adsrParam(j,Decay),2000);}
  p.prepare(rate,128);float l[128],r[128];float* out[]={l,r};mpc::ProcessContext c{};c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=mode?1:0;p.process(c);c.numMidiEvents=0;c.midi=nullptr;
  for(int n=0;n<8;n++)p.process(c);
  const int blocks=rate/128;auto start=std::chrono::steady_clock::now();
  for(int n=0;n<blocks;n++)p.process(c);
  double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/(blocks*128);
  struct rusage u{};if(getrusage(RUSAGE_SELF,&u)!=0||!std::isfinite(ns)||ns<=0)return 1;
  std::cout<<rate<<','<<mode<<','<<rep<<','<<ns<<','<<u.ru_maxrss<<'\n';
 }
}
