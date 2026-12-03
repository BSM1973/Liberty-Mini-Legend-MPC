#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream art("arp-articulation.csv"),factory("arp-articulation-factory.csv");
 check(bool(art)&&bool(factory),"arp articulation reports");
 art<<std::setprecision(12)<<"host_rate,block_size,note_engine,contour_mode,tie_checks,held_after_panic,peak,gain_error,ns_per_host_sample,process_peak_rss_kib\n";
 factory<<std::setprecision(12)<<"host_rate,category,variation,steps_checked,peak,held_after_stop\n";
 for(int rate:{44100,48000,96000}){
  for(int size:{32,64,128,512})for(int ne=0;ne<2;ne++)for(int contour=0;contour<3;contour++){
   MiniLegend p;p.setProgram(0);config(p,7);p.set(NoteEngine,ne);p.set(ContourEngine,contour?1:0);p.set(ContourCurve,contour==2?1:0);
   p.set(ArpOn,1);p.set(ArpHost,0);p.set(ArpTempo,60);p.set(ArpDiv,4);p.set(ArpLength,4);p.set(ArpGate,50);p.set(ArpSwing,0);p.set(ArpPreciseClock,1);p.set(ArpLinkedGlide,1);p.set(ArpCategory,0);p.set(ArpRoot,0);p.set(ArpMode,0);p.set(ArpOct,1);
   for(int j=0;j<4;j++){p.set(stepParam(j,StepOn),j==3?0:1);p.set(stepParam(j,StepGlide),j==1||j==2);p.set(stepParam(j,StepTranspose),j?12:0);p.set(stepParam(j,StepVelocity),j?80:100);p.set(stepParam(j,StepAccent),j==1);p.set(ArpHoldBase+j,100);}
   p.prepare(rate,size);Host h(rate,size);Stats stats;
   auto on=mpc::MidiEvent::noteOn(0,48,100),panic=mpc::MidiEvent::cc(0,123,0);
   const int stride=rate/4;
   auto process=[&](int count,const mpc::MidiEvent* e=nullptr){
    for(int i=0;i<count;){h.c.numFrames=std::min(size,count-i);auto t=std::chrono::steady_clock::now();h.run(p,i==0?e:nullptr);stats.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count();stats.add(h);i+=h.c.numFrames;}
   };
   process(stride,&on);check(p.testArpGenerated()==48&&p.testHeldCount()==1,"tie preceding gate extends");
   const auto triggers=p.testTriggerCount(),releases=p.testReleaseCount();
   process(1);check(p.testArpGenerated()==60&&p.testTarget()==60&&p.testPitch()<60&&p.testHeldCount()==1,"tie pitch retarget");
   check(p.testTriggerCount()==triggers&&p.testReleaseCount()==releases,"tie no main retrigger");
   check(std::abs(p.testArpVelocity()-80/127.f)<1e-6,"tie velocity");
   process(stride-1);double gainError=std::abs(p.testArpGain()-1.f);
   process(1);check(p.testArpGenerated()==60&&p.testTriggerCount()==triggers&&p.testReleaseCount()==releases,"same note tie");
   process(stride/2+2);gainError=std::max(gainError,std::abs(double(p.testArpGain())-.8));
   check(p.testArpGenerated()==-1&&p.testHeldCount()==0&&p.testReleaseCount()==releases+1,"gate release after tie");
   process(stride,&panic);check(p.testHeldCount()==0&&p.testArpGenerated()==-1,"tie panic");
   auto bytes=p.internalSaveState();MiniLegend q;check(q.internalLoadState(bytes.data(),bytes.size())&&q.getBool(ArpLinkedGlide),"tie state");q.setProgram(4);check(q.getBool(ArpLinkedGlide),"tie project preference");
   MiniLegend legacy;check(!legacy.getBool(ArpLinkedGlide),"tie default");
   struct rusage u{};check(getrusage(RUSAGE_SELF,&u)==0,"articulation RSS");
   check(gainError<1e-5,"tie accent gain");
   art<<rate<<','<<size<<','<<ne<<','<<contour<<','<<2<<','<<p.testHeldCount()<<','<<stats.peak<<','<<gainError<<','<<stats.elapsed/stats.samples<<','<<u.ru_maxrss<<'\n';
  }
  MiniLegend p;p.setProgram(0);config(p,7);p.set(ArpOn,1);p.set(ArpHost,1);p.set(ArpMode,0);p.set(ArpOct,1);p.set(ArpLength,32);p.set(ArpGate,100);p.set(ArpSwing,0);p.set(ArpRoot,0);p.set(ArpPreciseClock,1);p.set(ArpLinkedGlide,1);p.prepare(rate,128);
  Host h(rate,128);auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=120;
  auto on=mpc::MidiEvent::noteOn(0,48,100);h.run(p,&on);
  const double div=divisionBeats(p.getInt(ArpDiv));
  for(int cat=0;cat<10;cat++)for(int v=0;v<10;v++){
   p.set(ArpCategory,cat+1);p.set(ArpVariation,v);t.playing=true;Stats s;
   for(int j=0;j<32;j++){
    t.ppqPos=(j+.05)*div;h.run(p);s.add(h);auto st=factoryStep(cat,v,j);
    check(p.getInt(ArpReadBase)==j+1&&p.getInt(ArpReadBase+1)==(st.on?49+st.transpose:0),"articulation factory step");
   }
   t.playing=false;h.run(p);check(p.testHeldCount()==0&&p.testArpGenerated()==-1,"articulation factory stop");
   factory<<rate<<','<<cat<<','<<v<<','<<32<<','<<s.peak<<','<<p.testHeldCount()<<'\n';
  }
  std::cout<<"PASS arp articulation: 24 tie/gate cases and 100 pattern traversals at "<<rate<<" Hz\n";
 }
 check(bool(art)&&bool(factory),"articulation reports write");
}
