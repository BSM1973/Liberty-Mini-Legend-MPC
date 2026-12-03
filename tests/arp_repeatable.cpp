#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream patterns("arp-repeatable.csv"),seeks("arp-seek.csv");
 check(bool(patterns)&&bool(seeks),"arp repeatable reports");
 patterns<<"host_rate,category,variation,active_steps,notes_checked\n";
 seeks<<"host_rate,block_size,seek_checks,state_ok\n";
 for(int rate:{44100,48000,96000}){
  MiniLegend instrument;instrument.setProgram(0);instrument.set(ArpOn,1);instrument.set(ArpHost,1);instrument.set(ArpMode,3);instrument.set(ArpLength,32);instrument.set(ArpGate,100);instrument.set(ArpSwing,0);instrument.set(ArpOct,2);instrument.set(ArpRoot,0);instrument.set(ArpRandomRepeatable,1);instrument.prepare(rate,128);
  Host ph(rate,128);auto& pt=ph.c.transport;pt.valid=pt.playing=pt.tempoValid=pt.ppqValid=true;pt.bpm=120;
  ArpState ref;
  for(int note:{48,55,60}){auto e=mpc::MidiEvent::noteOn(0,note,100);ref.input(e,false);ph.run(instrument,&e);}
  const double div=divisionBeats(instrument.getInt(ArpDiv));
  const int oct=instrument.getInt(ArpOct);
  for(int cat=0;cat<10;cat++)for(int variation=0;variation<10;variation++){
   instrument.set(ArpCategory,cat+1);instrument.set(ArpVariation,variation);
   int active=0,checked=0;
   for(int pass=0;pass<2;pass++)for(int n=0;n<32;n++){
    int step=pass?31-n:n;auto pat=factoryStep(cat,variation,step);
    pt.ppqPos=(step+.05)*div;ph.run(instrument);
    int expected=pat.on?1+std::clamp(ref.choose(step,3,oct,true)+pat.transpose,0,127):0;
    check(instrument.getInt(ArpReadBase)==step+1&&instrument.getInt(ArpReadBase+1)==expected,"arp integrated factory note");
    if(!pass&&pat.on)++active;
    ++checked;
   }
   check(active>0&&checked==64,"arp pattern coverage");
   patterns<<rate<<','<<cat<<','<<variation<<','<<active<<','<<checked<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);p.set(ArpOn,1);p.set(ArpHost,1);p.set(ArpMode,3);p.set(ArpLength,32);p.set(ArpGate,100);p.set(ArpSwing,0);p.set(ArpRandomRepeatable,1);p.prepare(rate,size);
   Host h(rate,size);auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=120;t.ppqPos=0;
   for(int note:{48,55,60}){auto on=mpc::MidiEvent::noteOn(0,note,100);h.run(p,&on);}
   int count=0;
   for(int step:{-4,0,2,5,8,15}){
    const double pos=(step+.05)*divisionBeats(p.getInt(ArpDiv));
    t.ppqPos=pos;h.run(p);int first=p.getInt(ArpReadBase+1);
    t.ppqPos=pos+8;h.run(p);t.ppqPos=pos;h.run(p);
    check(first>0&&p.getInt(ArpReadBase+1)==first,"arp integrated repeatable seek");++count;
   }
   auto state=p.internalSaveState();MiniLegend q;
   check(q.internalLoadState(state.data(),state.size())&&q.getBool(ArpRandomRepeatable),"arp project state");
   q.setProgram(4);check(q.getBool(ArpRandomRepeatable),"arp project preference");
   MiniLegend legacy;check(!legacy.getBool(ArpRandomRepeatable),"arp default");
   ArpState a,b;for(auto* s:{&a,&b})for(int note:{48,55,60})s->input(mpc::MidiEvent::noteOn(0,note,100),false);
   for(int n=0;n<64;n++)check(a.choose(n,3,2)==b.choose(n,3,2,false),"arp historical sequence");
   seeks<<rate<<','<<size<<','<<count<<','<<1<<'\n';
  }
  std::cout<<"PASS arp repeatable: 100 pattern checks and 4 seek/buffer cases at "<<rate<<" Hz\n";
 }
 check(bool(patterns)&&bool(seeks),"arp repeatable reports write");
}
