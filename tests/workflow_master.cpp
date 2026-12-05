#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream out("workflow-master.csv");check(bool(out),"master report");
 out<<std::setprecision(12)<<"source_rate,host_rate,block_size,profile,peak,energy,state_exact,isolation\n";
 for(int src:{44100,48000,96000})for(int rate:{44100,48000,96000})for(int block:{32,64,128,256,512,1024})for(int profile=0;profile<6;profile++){
  MiniLegend a,b;a.prepare(src,128);Host h0(src,128);
  a.setProgram(0);config(a,profile?7:0);
  // 0: dry, 1: chorus+echo, 2-4: full chain (all routes), 5: full chain bypass.
  const int full=profile>=2?1:0, enabled=profile!=0?1:0;
  const int order=profile==0?0:profile==1?2:profile==5?2:profile-2;
  const int bypass=profile==5?1:0;
  a.set(ArpOn,0);a.set(ChOn,enabled);a.set(EcOn,enabled);a.set(FxBypass,bypass);a.set(FxOrder,order);
  for(int id:std::array<int,6>{int(PhOn),int(FlOn),int(SatOn),int(EqOn),int(CoOn),int(LiOn)})a.set(id,full);
  if(full){a.set(ChMix,35);a.set(EcMix,30);a.set(PhMix,25);a.set(FlMix,25);a.set(SatMix,30);a.set(EqMix,50);a.set(CoMix,50);a.set(LiMix,100);}
  a.set(Cut,777);a.set(OutputTrim,-3);a.set(FavoriteBase,1);h0.run(a);
  a.set(PresetAB,1);h0.run(a);a.set(Cut,1234);h0.run(a);
  a.set(PresetAB,0);h0.run(a);check(std::abs(a.get(Cut)-777)<.03,"source A");
  check(a.getInt(FxOrder)==order&&a.getInt(FxBypass)==bypass&&a.getInt(ChOn)==enabled&&a.getInt(EcOn)==enabled,"source routing and bypass");
  for(int id:std::array<int,6>{int(PhOn),int(FlOn),int(SatOn),int(EqOn),int(CoOn),int(LiOn)})check(a.getInt(id)==full,"source full-chain mode");
  auto bytes=a.internalSaveState();check(!bytes.empty(),"source state");
  b.prepare(rate,block);check(b.internalLoadState(bytes.data(),bytes.size()),"cross rate restore");
  Host h(rate,block);h.run(b);
  check(std::abs(b.get(Cut)-777)<.03&&std::abs(b.get(OutputTrim)+3)<.001&&b.getInt(FavoriteBase)==1,"restored project");
  for(int id:std::array<int,14>{int(ArpOn),int(ChOn),int(EcOn),int(FxBypass),int(FxOrder),int(VcoEngine),int(FilterEngine),int(VcaEngine),int(PhOn),int(FlOn),int(SatOn),int(EqOn),int(CoOn),int(LiOn)})check(b.getInt(id)==a.getInt(id),"restored mode");
  for(int id:std::array<int,8>{int(ChMix),int(EcMix),int(PhMix),int(FlMix),int(SatMix),int(EqMix),int(CoMix),int(LiMix)})check(std::abs(b.get(id)-a.get(id))<.001f,"restored effect mix");
  b.set(PresetAB,1);h.run(b);check(std::abs(b.get(Cut)-1234)<.03,"restored B");
  b.set(PresetAB,0);h.run(b);check(std::abs(b.get(Cut)-777)<.03,"restored A");
  b.set(Cut,1500);b.set(FavoriteBase,2);h.run(b);
  check(std::abs(a.get(Cut)-777)<.03&&a.getInt(FavoriteBase)==1,"independent source");
  b.reset();auto on=mpc::MidiEvent::noteOn(0,48,100),off=mpc::MidiEvent::noteOff(0,48);
  Stats stats;int n=std::max(4,rate/block/4);
  for(int i=0;i<n;i++){h.run(b,i==0?&on:i==n*3/4?&off:nullptr);stats.add(h);}
  check(stats.power>1e-8&&stats.peak>0&&stats.peak<=1,"restored audio");
  out<<src<<','<<rate<<','<<block<<','<<profile<<','<<stats.peak<<','<<stats.power<<",1,1\n";
 }
 check(bool(out),"master report write");std::cout<<"PASS 324 cross-rate workflow master scenarios\n";
}
