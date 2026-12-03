#define main contour_final_main
#include "contour_final.cpp"
#undef main
void advanced(MiniLegend& p,bool on){
 p.set(ArpRandomRepeatable,on);p.set(ArpPreciseClock,on);p.set(ArpLinkedGlide,on);p.set(ArpSyncPattern,on);p.set(ArpChordHold,on);
}
void setupFinal(MiniLegend& p,int mode){
 p.setProgram(0);config(p,7);advanced(p,true);p.set(ArpOn,1);p.set(ArpHost,1);p.set(ArpHold,1);p.set(ArpLength,32);p.set(ArpMode,mode);p.set(ArpOct,2);p.set(ArpDiv,4);p.set(ArpGate,100);p.set(ArpRoot,0);p.set(ArpSwing,0);p.set(FxBypass,1);
}
int expectedNote(int step,int mode){
 const int notes[]={48,55,60},played[]={55,48,60};
 int index=step%6;
 if(mode==1)index=5-index;
 if(mode==2){index=step%10;if(index>=6)index=10-index;}
 if(mode==3)index=int(ArpState::randomForStep(step)%6);
 return (mode==4?played[index%3]:notes[index%3])+12*(index/3);
}
double rmsDb(const Stats& s){return 10*std::log10(std::max(s.power/s.samples,1e-15));}
double peakDb(const Stats& s){return 20*std::log10(std::max(s.peak,1e-15));}
long rss(){struct rusage u{};check(getrusage(RUSAGE_SELF,&u)==0,"arp final RSS");return u.ru_maxrss;}
void timed(MiniLegend& p,Host& h,Stats& s,const mpc::MidiEvent* e=nullptr){
 auto start=std::chrono::steady_clock::now();h.run(p,e);s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.add(h);
}
void initTransport(Host& h,double bpm){
 auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=bpm;t.ppqPos=0;
}
void chord(MiniLegend& p,Host& h){
 for(int note:{55,48,60}){auto e=mpc::MidiEvent::noteOn(0,note,100);h.run(p,&e);}
 for(int note:{55,48,60}){auto e=mpc::MidiEvent::noteOff(0,note);h.run(p,&e);}
 check(p.testArpChordCount()==3&&p.testArpPhysicalCount()==0,"arp final chord latch");
}
int main(){
 std::ofstream patterns("arp-final-patterns.csv"),custom("arp-final-custom.csv"),presets("arp-final-presets.csv"),end("arp-final-endurance.csv");
 check(bool(patterns)&&bool(custom)&&bool(presets)&&bool(end),"arp final reports");
 patterns<<std::setprecision(12)<<"host_rate,category,variation,mode,steps_checked,peak,rms_dbfs,held_after_panic,ns_per_host_sample\n";
 custom<<"host_rate,mode,swing_percent,steps_checked,state_ok,held_after_panic\n";
 presets<<std::setprecision(12)<<"host_rate,program,mode,seconds,rms_dbfs,peak_dbfs,ns_per_host_sample,process_peak_rss_kib,held_after_panic\n";
 end<<std::setprecision(12)<<"host_rate,block_size,seconds,peak,ns_per_host_sample,max_block_ns,process_peak_rss_kib,max_ppq_error,held_after_panic,chord_after_panic,pending_after_stop\n";
 auto panic=mpc::MidiEvent::cc(0,123,0);
 for(int rate:{44100,48000,96000}){
  for(int mode=0;mode<5;mode++){
   MiniLegend p;setupFinal(p,mode);p.prepare(rate,128);Host h(rate,128);initTransport(h,120);
   const double div=divisionBeats(p.getInt(ArpDiv));
   for(int cat=1;cat<=10;cat++)for(int v=0;v<10;v++){
    p.set(ArpCategory,cat);p.set(ArpVariation,v);
    h.c.transport.ppqPos=-4;chord(p,h);Stats stats;
    for(int j=0;j<32;j++){
     h.c.transport.ppqPos=(j+.05)*div;timed(p,h,stats);
     auto st=factoryStep(cat-1,v,j);
     int expected=st.on?std::clamp(expectedNote(j,mode)+st.transpose,0,127)+1:0;
     if(p.getInt(ArpReadBase+1)!=expected)std::cerr<<"pattern "<<rate<<" "<<cat<<" "<<v<<" "<<mode<<" "<<j<<" expected "<<expected<<" got "<<p.getInt(ArpReadBase+1)<<"\n";
     check(p.getInt(ArpReadBase)==j+1&&p.getInt(ArpReadBase+1)==expected,"arp final pattern notes");
    }
    h.run(p,&panic);check(p.testHeldCount()==0&&p.testArpChordCount()==0&&p.testArpGenerated()==-1,"arp final pattern panic");
    patterns<<rate<<','<<cat<<','<<v<<','<<mode<<','<<32<<','<<stats.peak<<','<<rmsDb(stats)<<','<<p.testHeldCount()<<','<<stats.elapsed/stats.samples<<'\n';
   }
   for(int sw:{0,25,50,75}){
    p.set(ArpCategory,0);p.set(ArpSwing,sw);
    for(int j=0;j<32;j++){
     p.set(stepParam(j,StepOn),j%5!=4);p.set(stepParam(j,StepTranspose),j%7-3);
     p.set(stepParam(j,StepVelocity),50+j*2);p.set(stepParam(j,StepGlide),j%3==1);p.set(stepParam(j,StepAccent),j%4==0);p.set(ArpHoldBase+j,50+j%6*10);
    }
    h.c.transport.ppqPos=-4;chord(p,h);double s=p.get(ArpSwing)*.01;
    for(int j=0;j<32;j++){
     int pair=j/2;bool odd=j%2;double len=div*(odd?1-s:1+s);
     h.c.transport.ppqPos=div*(2*pair+(odd?1+s:0))+.05*len;h.run(p);
     int expected=j%5==4?0:1+std::clamp(expectedNote(j,mode)+j%7-3,0,127);
     check(p.getInt(ArpReadBase)==j+1&&p.getInt(ArpReadBase+1)==expected,"arp final custom step");
    }
    auto bytes=p.internalSaveState();MiniLegend q;check(q.internalLoadState(bytes.data(),bytes.size()),"arp custom state");
    for(int j=0;j<32;j++)check(q.getBool(stepParam(j,StepOn))==(j%5!=4)&&q.getInt(stepParam(j,StepTranspose))==j%7-3&&q.getInt(stepParam(j,StepVelocity))==50+j*2&&q.getBool(stepParam(j,StepGlide))==(j%3==1)&&q.getBool(stepParam(j,StepAccent))==(j%4==0)&&std::abs(q.get(ArpHoldBase+j)-(50+j%6*10))<.001,"arp custom state step");
    check(q.getBool(ArpRandomRepeatable)&&q.getBool(ArpPreciseClock)&&q.getBool(ArpLinkedGlide)&&q.getBool(ArpSyncPattern)&&q.getBool(ArpChordHold),"arp final options state");
    h.run(p,&panic);check(p.testHeldCount()==0&&p.testArpChordCount()==0,"arp custom panic");
    custom<<rate<<','<<mode<<','<<sw<<','<<32<<','<<1<<','<<p.testHeldCount()<<'\n';
   }
  }
  MiniLegend p;Host h(rate,128);auto on=mpc::MidiEvent::noteOn(0,48,100);
  for(int program=0;program<201;program++)for(int mode=0;mode<2;mode++){
   p.setProgram(program);config(p,7);advanced(p,mode!=0);p.prepare(rate,128);Stats stats;
   int target=rate/2;
   for(int pos=0;pos<target;){
    h.c.numFrames=std::min(128,target-pos);timed(p,h,stats,pos==0?&on:nullptr);pos+=h.c.numFrames;
    if(pos==target&&target<2*rate&&rmsDb(stats)<=-100)target=2*rate;
   }
   check(rmsDb(stats)>-100&&stats.elapsed>0,"arp final preset audible");
   h.run(p,&panic);check(p.testHeldCount()==0,"arp preset panic");
   presets<<rate<<','<<program<<','<<mode<<','<<double(stats.samples)/rate<<','<<rmsDb(stats)<<','<<peakDb(stats)<<','<<stats.elapsed/stats.samples<<','<<rss()<<','<<p.testHeldCount()<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend q;setupFinal(q,3);q.set(ArpLength,8);q.set(ArpCategory,1);q.prepare(rate,size);
   Host sh(rate,size);initTransport(sh,120);chord(q,sh);Stats s;double maxBlock=0,ppq=0,maxErr=0;
   long double referencePpq=0;
   int blocks=(size==512?30:10)*rate/size;
   for(int n=0;n<blocks;n++){
    if(n%97==0){sh.c.transport.bpm=60+30*(n/97%7);q.set(ArpCategory,1+n/97%10);q.set(ArpVariation,n/97%10);}
    if(n%251==0){q.set(ArpSwing,(n/251%4)*25);q.set(ArpMode,n/251%5);}
    sh.c.transport.ppqPos=ppq;
    if(n>0&&n%503==0){
     sh.c.transport.playing=false;sh.run(q);check(q.testHeldCount()==0&&q.testArpGenerated()==-1,"arp endurance stop");
     sh.c.transport.playing=true;
    }
    if(n>0&&n%701==0){
     sh.run(q,&panic);chord(q,sh);
    }
    auto start=std::chrono::steady_clock::now();sh.run(q);double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();s.elapsed+=ns;maxBlock=std::max(maxBlock,ns);s.add(sh);
    double inc=sh.c.transport.bpm/(60.*rate),div=divisionBeats(q.getInt(ArpDiv));
    auto loc=arpPositionPrecise(ppq+(size-1)*inc,div,q.get(ArpSwing)*.01,inc);
    check(q.testArpStepIndex()==loc.index,"arp final continuous position");
    check(q.testHeldCount()<=1,"arp final mono voice");
    referencePpq+=static_cast<long double>(size)*sh.c.transport.bpm/(60.L*rate);
    maxErr=std::max(maxErr,std::abs(q.testArpHostEnd()-double(referencePpq)));
    ppq+=size*inc;
   }
   sh.c.transport.ppqPos=ppq;sh.run(q,&panic);sh.c.transport.playing=false;sh.run(q);
   check(q.testHeldCount()==0&&q.testArpChordCount()==0&&!q.testArpPending()&&q.testArpGenerated()==-1,"arp final stop panic");
   end<<rate<<','<<size<<','<<double(blocks*size)/rate<<','<<s.peak<<','<<s.elapsed/s.samples<<','<<maxBlock<<','<<rss()<<','<<maxErr<<','<<q.testHeldCount()<<','<<q.testArpChordCount()<<','<<q.testArpPending()<<'\n';
  }
  std::cout<<"PASS arp final: 500 factory traversals, 20 custom, 402 preset renders, 4 endurance at "<<rate<<" Hz\n";
 }
 check(bool(patterns)&&bool(custom)&&bool(presets)&&bool(end),"arp final reports write");
}
