#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>
using namespace ml;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Host {
 float l[128]{},r[128]{};float* out[2]={l,r};mpc::ProcessContext c{};
 Host(int rate){c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;}
 void run(MiniLegend& p,const mpc::MidiEvent* e=nullptr,int count=1){
  c.midi=e;c.numMidiEvents=e?count:0;p.process(c);c.midi=nullptr;c.numMidiEvents=0;
  check(!p.testLadderRecoveries()&&!p.testNonlinearRecoveries()&&!p.testFeedbackRecoveries(),"note engine recovery");
  for(int k=0;k<c.numFrames;k++)check(std::isfinite(l[k])&&std::isfinite(r[k])&&std::abs(l[k])<=1&&std::abs(r[k])<=1,"note engine audio bounds");
 }
};
void analog(MiniLegend& p,int contour){
 p.set(VcoEngine,1);p.set(VcoBehaviour,2);p.set(VcoCharacter,1);
 p.set(FilterEngine,1);p.set(LadderSaturation,1);p.set(ContourEngine,contour?1:0);p.set(ContourCurve,contour==2?1:0);p.set(VcaEngine,1);
}
int main(){
 std::ofstream midi("precise-notes-midi.csv"),factory("precise-notes-factory.csv"),offsets("precise-notes-offsets.csv");
 check(bool(midi)&&bool(factory)&&bool(offsets),"note engine reports");
 midi<<std::setprecision(12)<<"host_rate,priority,legato,contour,glide_ms,triggers,releases,held_after_panic,max_pitch_error\n";
 factory<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,delta_db,ns_per_host_sample\n";
 offsets<<"host_rate,initial_offset,first_half_energy,second_half_energy\n";
 for(int rate:{44100,48000,96000}){
  for(int priority=0;priority<3;priority++)for(int legato=0;legato<2;legato++)for(int contour=0;contour<3;contour++)for(int glide:{0,100}){
   MiniLegend p;p.setProgram(0);analog(p,contour);p.set(NoteEngine,1);p.set(Priority,float(priority));p.set(Legato,float(legato));p.set(Glide,float(glide));
   p.set(AA,1000);p.set(FA,1000);p.set(AD,80);p.set(FD,80);p.set(DecayOn,1);p.set(FxBypass,1);p.set(ArpOn,0);
   p.set(adsrParam(0,Attack),1000);p.set(adsrParam(0,EnvRetrig),1);p.prepare(rate,128);
   Host h(rate);uint64_t triggers=0;double maxError=0;
   auto on60=mpc::MidiEvent::noteOn(0,60,100),on67=mpc::MidiEvent::noteOn(0,67,90),on48=mpc::MidiEvent::noteOn(0,48,80),off67=mpc::MidiEvent::noteOff(0,67);
   auto run=[&](const mpc::MidiEvent* e,int selected,bool trigger,int held,bool fresh=false){
    float prev=p.testPitch();h.run(p,e);if(trigger)++triggers;
    check(p.testSelectedKey()==selected&&p.testHeldCount()==held,"precise key or held count");
    check(p.testTriggerCount()==triggers,"precise main trigger count");
    if(selected>=0){
     const float target=float(selected%128),fs=float(rate*2);
     const float coef=glide?1-std::exp(-1.f/(fs*p.get(Glide)*.001f)):1;
     float expected=fresh?target:prev;
     for(int n=0;n<256;n++)expected+=(target-expected)*coef;
     double error=std::abs(double(p.testPitch())-expected);maxError=std::max(maxError,error);
     check(error<.0002&&p.testTarget()==target,"precise portamento");
    }
   };
   run(&on60,60,true,1,true);
   const int key2=priority==0?60:67;double progress=p.testExtraProgress(0);
   run(&on67,key2,!legato&&key2!=60,2);
   if(key2==60)check(p.testExtraProgress(0)>progress,"non-selected note reset modulation");
   const int key3=priority==1?67:48;
   run(&on48,key3,!legato&&key3!=key2,3);
   int selected=priority==1?60:48;
   run(&off67,selected,!legato&&selected!=key3,2);
   auto repeat=mpc::MidiEvent::noteOn(0,selected,120);
   run(&repeat,selected,!legato,2);
   auto absent=mpc::MidiEvent::noteOff(0,99);
   run(&absent,selected,false,2);check(p.testReleaseCount()==0,"unmatched note released");
   // Change priority during a held chord; the new winner is applied next block.
   const int alternate=selected==48?60:48;p.set(Priority,selected==48?1.f:0.f);
   run(nullptr,alternate,!legato,2);selected=alternate;
   // Same pitch on another channel: latest key wins, but one Note Off per key.
   auto tie=mpc::MidiEvent::noteOn(1,selected,110),tieOff=mpc::MidiEvent::noteOff(1,selected);
   run(&tie,128+selected,!legato,3);run(&tieOff,selected,!legato,2);
   auto offSelected=mpc::MidiEvent::noteOff(0,selected);int remaining=selected==48?60:48;
   run(&offSelected,remaining,!legato,1);
   auto last=mpc::MidiEvent::noteOff(0,remaining);run(&last,-1,false,0);
   check(p.testReleaseCount()==1,"last note did not release once");
   run(&on60,60,true,1,true);auto panic=mpc::MidiEvent::cc(0,123,0);
   run(&panic,-1,false,0);check(p.testReleaseCount()==2,"panic release count");
   for(int n=0;n<rate/128+1;n++)h.run(p);
   if(contour)check(p.testContourStage(0)==0&&p.testVintageStage(0)==0,"contours not idle");
   double tail=0;for(int n=0;n<128;n++)tail+=double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n];check(tail<1e-7,"note engine tail");
   auto state=p.internalSaveState();MiniLegend restored;check(restored.internalLoadState(state.data(),state.size())&&restored.getInt(NoteEngine)==1,"note engine state");
   restored.setProgram(4);check(restored.getInt(NoteEngine)==1,"note engine project preference");
   midi<<rate<<','<<priority<<','<<legato<<','<<contour<<','<<glide<<','<<triggers<<','<<p.testReleaseCount()<<','<<p.testHeldCount()<<','<<maxError<<'\n';
  }
  {
   MiniLegend p;p.setProgram(0);p.set(NoteEngine,1);p.set(Legato,0);p.set(Priority,2);p.set(ArpOn,0);p.set(FxBypass,1);p.prepare(rate,128);
   Host h(rate);mpc::MidiEvent events[3]={mpc::MidiEvent::noteOn(0,60,100),mpc::MidiEvent::noteOn(0,67,100),mpc::MidiEvent::noteOff(0,67)};
   for(auto& e:events)e.sampleOffset=64;
   h.run(p,events,3);check(p.testSelectedKey()==60&&p.testHeldCount()==1&&p.testTriggerCount()==3,"same-offset event order");
   double first=0,second=0;for(int n=0;n<128;n++){double e=double(h.l[n])*h.l[n]+double(h.r[n])*h.r[n];if(n<64)first+=e;else second+=e;}
   check(first==0&&second>0,"MIDI offset not sample accurate");
   offsets<<rate<<",64,"<<first<<','<<second<<'\n';
  }
  MiniLegend p;Host h(rate);auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,100),off=mpc::MidiEvent::noteOff(0,55);
  for(int program=0;program<201;program++){
   double ref=0;
   for(int mode=0;mode<2;mode++){
    p.setProgram(program);analog(p,2);p.set(NoteEngine,float(mode));p.prepare(rate,128);
    double power=0,peak=0,elapsed=0;int samples=0;const int blocks=rate/128/4;
    for(int n=0;n<blocks;n++){
     auto start=std::chrono::steady_clock::now();h.run(p,n==0?&a:n==blocks/3?&b:n==2*blocks/3?&off:nullptr);
     elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
     for(int k=0;k<128;k++){power+=.5*(double(h.l[k])*h.l[k]+double(h.r[k])*h.r[k]);peak=std::max(peak,std::max(std::abs(double(h.l[k])),std::abs(double(h.r[k]))));++samples;}
    }
    if(power<=1e-8||elapsed<=0){std::cerr<<"note engine invalid factory "<<rate<<" "<<program<<" "<<mode<<"\n";throw std::runtime_error("note engine factory");}
    double db=10*std::log10(power/samples);if(mode==0)ref=db;
    factory<<rate<<','<<program<<','<<mode<<','<<db<<','<<20*std::log10(peak)<<','<<db-ref<<','<<elapsed/samples<<'\n';
   }
  }
  std::cout<<"PASS precise notes 36 MIDI cases, one offset case and 402 factory renders at "<<rate<<" Hz\n";
 }
 check(bool(midi)&&bool(factory)&&bool(offsets),"note engine report write");
}
