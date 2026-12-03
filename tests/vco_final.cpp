#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Stats {double rms=0,peak=0,elapsed=0;int samples=0;};
Stats render(MiniLegend& s,int rate,int program,int mode){
 s.setProgram(program);
 s.set(VcoEngine,mode==0?0:1);
 s.set(VcoBehaviour,mode==2?2:0);
 s.set(VcoCharacter,mode==2?1:0);
 s.prepare(rate,128);
 float l[128],r[128];float* outputs[]={l,r};
 mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=rate;
 auto on=mpc::MidiEvent::noteOn(0,48,100);ctx.midi=&on;ctx.numMidiEvents=1;
 Stats stats;double power=0;
 const int blocks=rate/128/4;
 for(int k=0;k<blocks;k++){
  auto t=std::chrono::steady_clock::now();
  s.process(ctx);
  stats.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count();
  ctx.numMidiEvents=0;ctx.midi=nullptr;
  for(int j=0;j<128;j++){
   if(!std::isfinite(l[j])||!std::isfinite(r[j])||std::abs(l[j])>1.f||std::abs(r[j])>1.f){
    std::cerr<<"Invalid render rate="<<rate<<" program="<<program<<" mode="<<mode<<"\n";
    throw std::runtime_error("factory output bounds");
   }
   power+=.5*(double(l[j])*l[j]+double(r[j])*r[j]);
   stats.peak=std::max(stats.peak,std::max(std::abs(double(l[j])),std::abs(double(r[j]))));
   ++stats.samples;
  }
 }
 if(power<1e-8){std::cerr<<"Silent render rate="<<rate<<" program="<<program<<" mode="<<mode<<"\n";throw std::runtime_error("factory output silent");}
 stats.rms=std::sqrt(power/stats.samples);return stats;
}
int main(){
 std::ofstream out("vco-final-factory.csv"),stress("vco-final-stress.csv");
 check(bool(out)&&bool(stress),"reports open");
 out<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,relative_rms_db,ns_per_host_sample\n";
 stress<<std::setprecision(12)<<"host_rate,block_size,blocks,peak,energy\n";
 for(int rate:{44100,48000,96000}){
  MiniLegend s;check(s.numParams()==Count&&s.numPrograms()==201,"factory count");
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<3;mode++){
    Stats x=render(s,rate,program,mode);
    if(mode==0)ref=x.rms;
    check(ref>0&&x.rms>0&&std::isfinite(x.elapsed),"invalid render statistics");
    out<<rate<<','<<program<<','<<mode<<','<<20*std::log10(x.rms)<<','<<20*std::log10(x.peak)<<','<<20*std::log10(x.rms/ref)<<','<<x.elapsed/x.samples<<'\n';
   }
  }
  // Exercise actual plugin transitions under a held note, then all-notes-off.
  // Includes all ranges, shapes, drift profiles, engine and tracking changes.
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);p.prepare(rate,size);
   std::vector<float> l(size),r(size);float* outputs[]={l.data(),r.data()};
   mpc::ProcessContext ctx{};ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=size;ctx.sampleRate=rate;
   auto on=mpc::MidiEvent::noteOn(0,60,100);auto off=mpc::MidiEvent::cc(0,123,0);
   double peak=0,energy=0;
   for(int block=0;block<360;block++){
    if(block<300){
     p.set(VcoEngine,float((block/17)%2));p.set(VcoCharacter,float((block/13)%2));p.set(VcoBehaviour,float((block/11)%3));p.set(Drift,float(block%21));
     p.set(W1,float(block%6));p.set(W2,float((block+2)%6));p.set(W3,float((block+4)%6));
     p.set(R1,float((block/7)%6));p.set(R2,float((block/9)%6));p.set(R3,float((block/5)%6));p.set(Track3,float((block/19)%2));
    }
    ctx.midi=block==0?&on:block==300?&off:nullptr;ctx.numMidiEvents=(block==0||block==300)?1:0;
    p.process(ctx);
    for(int i=0;i<size;i++){
     check(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i])<=1&&std::abs(r[i])<=1,"stress output");
     peak=std::max(peak,std::max(std::abs(double(l[i])),std::abs(double(r[i]))));energy+=.5*(double(l[i])*l[i]+double(r[i])*r[i]);
    }
   }
   check(energy>1e-8,"stress silent");
   stress<<rate<<','<<size<<",360,"<<peak<<','<<energy<<'\n';
  }
  std::cout<<"PASS 201 factory programs in all three configurations and 4 block sizes at "<<rate<<" Hz\n";
 }
 check(bool(out)&&bool(stress),"report write");
}
