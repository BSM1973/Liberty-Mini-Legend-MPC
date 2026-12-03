#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream grid("arp-transport-grid.csv"),host("arp-transport-host.csv"),clock("arp-transport-clock.csv");
 check(bool(grid)&&bool(host)&&bool(clock),"arp transport reports");
 grid<<std::setprecision(16)<<"host_rate,division,swing_percent,bpm,checks,max_fraction_error\n";
 host<<"host_rate,block_size,checks,state_ok\n";
 clock<<std::setprecision(16)<<"host_rate,bpm,legacy_error_beats,precise_error_beats\n";
 for(int rate:{44100,48000,96000}){
  for(int d=0;d<7;d++)for(int sw:{0,25,50,75})for(int bpm:{60,120,180}){
   const double div=divisionBeats(d),s=sw*.01,inc=bpm/(60.*rate);
   double maxError=0;int cases=0;
   for(int pair=-8;pair<8;pair++)for(int parity=0;parity<2;parity++)for(int sub=0;sub<3;sub++){
    const double length=div*(parity?1.-s:1.+s);
    const double start=div*(2*pair+(parity?1.+s:0.));
    const double fraction=sub*.25;
    const auto loc=arpPositionPrecise(start+fraction*length,div,s,inc);
    check(loc.index==2*pair+parity,"arp precise step boundary");
    maxError=std::max(maxError,std::abs(loc.fraction-fraction));++cases;
   }
   check(maxError<1e-7&&cases==96,"arp precise fraction");
   grid<<rate<<','<<d<<','<<sw<<','<<bpm<<','<<cases<<','<<maxError<<'\n';
  }
  for(int bpm:{60,120,180}){
   ArpState a,b;const double inc=bpm/(60.*rate);const int n=120*rate;
   for(int i=0;i<n;i++){a.advance(inc,false);b.advance(inc,true);}
   double expected=double(n)*inc,oldErr=std::abs(a.beats-expected),newErr=std::abs(b.beats-expected);
   check(newErr<1e-9&&newErr<=oldErr+1e-12,"arp compensated clock");
   clock<<rate<<','<<bpm<<','<<oldErr<<','<<newErr<<'\n';
  }
  for(int size:{32,64,128,512}){
   MiniLegend p;p.setProgram(0);p.set(ArpOn,1);p.set(ArpHost,1);p.set(ArpMode,3);p.set(ArpLength,32);p.set(ArpGate,100);p.set(ArpRandomRepeatable,1);p.set(ArpPreciseClock,1);p.set(ArpSwing,50);p.set(ArpDiv,2);p.prepare(rate,size);
   Host h(rate,size);auto& t=h.c.transport;t.valid=t.playing=t.tempoValid=t.ppqValid=true;t.bpm=120;t.ppqPos=0;
   for(int note:{48,55,60}){auto e=mpc::MidiEvent::noteOn(0,note,100);h.run(p,&e);}
   int cases=0;const double div=divisionBeats(p.getInt(ArpDiv)),s=p.get(ArpSwing)*.01;
   for(int tempo:{60,180})for(int step:{-4,-1,0,1,7,31}){
    t.bpm=tempo;const int pair=int(std::floor(step*.5));const bool odd=step-2*pair!=0;
    const double pos=div*(2*pair+(odd?1.+s:0.))+.1*div*(odd?1.-s:1.+s);
    t.ppqPos=pos;h.run(p);int first=p.getInt(ArpReadBase+1);
    check(first>0&&p.getInt(ArpReadBase)==(step%32+32)%32+1,"arp host step");
    t.ppqPos=pos+16*div;h.run(p);t.ppqPos=pos;h.run(p);
    check(p.getInt(ArpReadBase+1)==first,"arp host loop repeat");
    t.playing=false;h.run(p);check(p.getInt(ArpReadBase)==0&&p.getInt(ArpReadBase+1)==0,"arp host stop");
    t.playing=true;h.run(p);check(p.getInt(ArpReadBase+1)==first,"arp host resume");++cases;
   }
   auto state=p.internalSaveState();MiniLegend q;check(q.internalLoadState(state.data(),state.size())&&q.getBool(ArpPreciseClock),"arp clock state");
   q.setProgram(4);check(q.getBool(ArpPreciseClock),"arp clock preference");
   MiniLegend legacy;check(!legacy.getBool(ArpPreciseClock),"arp clock default");
   host<<rate<<','<<size<<','<<cases<<','<<1<<'\n';
  }
  std::cout<<"PASS arp transport: 84 grids, 3 compensated clocks, 4 host cases at "<<rate<<" Hz\n";
 }
 check(bool(grid)&&bool(host)&&bool(clock),"arp transport reports write");
}
