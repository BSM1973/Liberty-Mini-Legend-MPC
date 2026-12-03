#define main contour_final_main
#include "contour_final.cpp"
#undef main
void setup(MiniLegend& p){
 p.setProgram(0);config(p,7);p.set(ArpOn,1);p.set(ArpMode,0);p.set(ArpOct,1);p.set(ArpLength,4);p.set(ArpGate,100);p.set(ArpSwing,0);p.set(ArpDiv,4);p.set(ArpPreciseClock,1);p.set(ArpLinkedGlide,1);p.set(ArpSyncPattern,1);p.set(ArpChordHold,1);p.set(ArpHold,1);p.set(ArpRoot,0);p.set(ArpCategory,1);p.set(FxBypass,1);
}
int main(){
 std::ofstream hold("arp-pattern-hold.csv"),transition("arp-pattern-transition.csv");
 check(bool(hold)&&bool(transition),"pattern reports");
 hold<<std::setprecision(12)<<"host_rate,block_size,checks,held_after_panic,peak,ns_per_host_sample,process_peak_rss_kib\n";
 transition<<std::setprecision(12)<<"host_rate,category,variation,deferred,committed,peak\n";
 for(int rate:{44100,48000,96000}){
  for(int size:{32,64,128,512}){
   MiniLegend p;setup(p);p.set(ArpHost,0);p.prepare(rate,size);Host h(rate,size);Stats stats;
   auto run=[&](const mpc::MidiEvent* e=nullptr){auto t=std::chrono::steady_clock::now();h.run(p,e);stats.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count();stats.add(h);};
   auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(1,55,90),c=mpc::MidiEvent::noteOn(0,60,90),d=mpc::MidiEvent::noteOn(0,67,100);
   auto oa=mpc::MidiEvent::noteOff(0,48),ob=mpc::MidiEvent::noteOff(1,55),oc=mpc::MidiEvent::noteOff(0,60),od=mpc::MidiEvent::noteOff(0,67),panic=mpc::MidiEvent::cc(0,123,0);
   run(&a);run(&b);run(&c);check(p.testArpChordCount()==3&&p.testArpPhysicalCount()==3,"hold chord build");
   run(&oa);check(p.testArpChordCount()==3&&p.testArpPhysicalCount()==2,"hold partial release");
   run(&ob);run(&oc);check(p.testArpChordCount()==3&&p.testArpPhysicalCount()==0,"hold latch");
   double beats=p.testArpBeats();run(&d);check(p.testArpChordCount()==1&&p.testArpPhysicalCount()==1&&p.testArpBeats()>beats,"hold replace continuous");
   p.set(ArpHold,0);run();check(p.testArpChordCount()==1,"hold off physical");
   run(&od);check(p.testArpChordCount()==0&&p.testHeldCount()==0,"hold off release");
   p.set(ArpHold,1);run(&a);run(&b);run(&panic);check(p.testArpChordCount()==0&&p.testHeldCount()==0&&p.testArpPhysicalCount()==0,"hold panic");
   auto bytes=p.internalSaveState();MiniLegend q;check(q.internalLoadState(bytes.data(),bytes.size())&&q.getBool(ArpSyncPattern)&&q.getBool(ArpChordHold),"hold state");q.setProgram(4);check(q.getBool(ArpSyncPattern)&&q.getBool(ArpChordHold),"hold preference");
   struct rusage u{};check(getrusage(RUSAGE_SELF,&u)==0,"hold rss");
   hold<<rate<<','<<size<<','<<8<<','<<p.testHeldCount()<<','<<stats.peak<<','<<stats.elapsed/stats.samples<<','<<u.ru_maxrss<<'\n';
  }
  // Continuous host clock: request once inside a cycle, commit at its next step 1.
  MiniLegend p;setup(p);p.set(ArpHost,1);p.set(ArpTempo,240);p.set(ArpHold,0);p.set(ArpCategory,0);p.prepare(rate,128);
  Host h(rate,128);auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=240;t.ppqPos=0;
  auto on=mpc::MidiEvent::noteOn(0,48,100);const int stride=rate/4; // cycle = 1 beat at 240 BPM
  int64_t cursor=0;
  auto advance=[&](int count,Stats& stats,const mpc::MidiEvent* e=nullptr){
   for(int i=0;i<count;){h.c.numFrames=std::min(128,count-i);t.ppqPos=double(cursor)*4./rate;h.run(p,i==0?e:nullptr);stats.add(h);cursor+=h.c.numFrames;i+=h.c.numFrames;}
  };
  Stats initial;advance(128,initial,&on);
  for(int cat=1;cat<=10;cat++)for(int v=0;v<10;v++){
   const int oldCat=p.testArpActiveCategory(),oldVar=p.testArpActiveVariation();
   p.set(ArpCategory,cat);p.set(ArpVariation,v);
   Stats s;advance(1,s);check(p.testArpPending()&&p.testArpActiveCategory()==oldCat&&p.testArpActiveVariation()==oldVar,"pattern deferred");
   int64_t next=(cursor/stride+1)*stride;
   advance(int(next-cursor),s);
   check(p.testArpActiveCategory()==oldCat&&p.testArpActiveVariation()==oldVar,"pattern retained until boundary");
   advance(1,s);
   check(!p.testArpPending()&&p.testArpActiveCategory()==cat&&p.testArpActiveVariation()==v,"pattern committed");
   transition<<rate<<','<<cat<<','<<v<<','<<1<<','<<1<<','<<s.peak<<'\n';
  }
  t.playing=false;h.run(p);check(p.testHeldCount()==0&&p.testArpGenerated()==-1,"pattern stop");
  std::cout<<"PASS pattern transition: 100 synchronized changes and 4 hold cases at "<<rate<<" Hz\n";
 }
 check(bool(hold)&&bool(transition),"pattern reports write");
}
