#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream out("workflow-presets.csv");check(bool(out),"workflow report");
 out<<"host_rate,preset,browser_load,state_restore,favorite_restore,ab_restore,project_preference\n";
 for(int rate:{44100,48000,96000}){
  MiniLegend s,dst; s.prepare(rate,128);dst.prepare(rate,128);Host h(rate,128);
  for(int p=0;p<201;p++){
   s.set(PresetAB,0);h.run(s);s.set(PresetCategory,0);s.set(PresetPage,p/8+1);s.set(PresetRow,p%8);h.run(s);
   check(s.getInt(PresetMatches)==201&&s.getInt(PresetNames+p%8)==p,"factory browser index");
   s.set(PresetLoad,1);h.run(s);check(s.getInt(PresetCurrent)==p&&!s.getBool(PresetLoad),"browser load");
   for(int k=0;k<13;k++)s.set(FavoriteBase+k,0);
   s.set(PresetFavorite,1);h.run(s);
   check(s.getInt(FavoriteBase+p/16)==int(1u<<(p%16)),"favorite toggle");
   s.set(OutputTrim,3);s.set(Cut,777);h.run(s);
   s.set(PresetAB,1);h.run(s);s.set(Cut,1234);h.run(s);
   s.set(PresetAB,0);h.run(s);check(std::abs(s.get(Cut)-777)<.03,"A recall");
   auto bytes=s.internalSaveState();check(!bytes.empty(),"state bytes");
   check(dst.internalLoadState(bytes.data(),bytes.size()),"state load");h.run(dst);
   check(dst.getInt(PresetCurrent)==p&&std::abs(dst.get(Cut)-777)<.03,"state restored");
   check(std::abs(dst.get(OutputTrim)-3)<.001,"project preference");
   dst.set(PresetAB,1);h.run(dst);check(std::abs(dst.get(Cut)-1234)<.03,"B restored");
   dst.set(PresetCategory,12);dst.set(PresetPage,26);h.run(dst);
   check(dst.getInt(PresetMatches)==1&&dst.getInt(PresetPage)==1&&dst.getInt(PresetNames)==p,"favorite restored");
   dst.set(PresetRow,7);dst.set(PresetLoad,1);h.run(dst);
   check(std::abs(dst.get(Cut)-1234)<.03,"empty row no load");
   out<<rate<<','<<p<<",1,1,1,1,1\n";
  }
 }
 check(bool(out),"workflow report write");std::cout<<"PASS 603 factory browser/state/favorites/A-B/project preference scenarios\n";
}
