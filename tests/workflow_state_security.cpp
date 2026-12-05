#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream out("workflow-state-security.csv");check(bool(out),"security report");
 out<<"host_rate,block_size,case_id,flags_exact,active_sound_unchanged,recovery\n";
 constexpr size_t b=5+1+4*PresetCategory;
 for(int rate:{44100,48000,96000})for(int block:{32,64,128,256,512,1024}){
  Host h(rate,block);MiniLegend source;source.prepare(rate,block);
  source.set(Cut,777);h.run(source);source.set(PresetAB,1);h.run(source);
  source.set(Cut,1234);h.run(source);source.set(PresetAB,0);h.run(source);
  std::vector<uint8_t> good;source.saveExtraState(good);
  check(good.size()==b+1+4*PresetCategory&&good[5]==1&&good[b]==1,"canonical legacy state");
  for(int id=0;id<12;id++){
   MiniLegend dst;dst.prepare(rate,block);dst.set(Cut,888);h.run(dst);
   auto data=good;int fa=1,fb=1;
   auto bits=[&](size_t pos,uint32_t v){for(int k=0;k<4;k++)data[pos+k]=uint8_t(v>>(8*k));};
   switch(id){
    case 0:break;
    case 1:data[0]='X';fa=fb=0;break;
    case 2:data[4]=2;fa=fb=0;break;
    case 3:data.pop_back();fa=fb=0;break;
    case 4:data.push_back(0);fa=fb=0;break;
    case 5:data[5]=2;fa=0;break;
    case 6:data[b]=255;fb=0;break;
    case 7:bits(6+4*Cut,0x7fc00000u);fa=0;break;
    case 8:bits(b+1+4*Cut,0x7f800000u);fb=0;break;
    case 9:bits(b+1+4*Cut,0x40000000u);fb=0;break;
    case 10:bits(6+4*Cut,0xbf800000u);fa=0;break;
    case 11:fa=fb=0;break;
   }
   dst.loadExtraState(id==11?nullptr:data.data(),id==11?0:data.size());
   std::vector<uint8_t> saved;dst.saveExtraState(saved);
   check(saved[5]==fa&&saved[b]==fb,"malformed slot validity");
   h.run(dst);check(std::abs(dst.get(Cut)-888)<.03,"active sound preserved");
   dst.loadExtraState(good.data(),good.size());h.run(dst);
   dst.set(PresetAB,1);h.run(dst);check(std::abs(dst.get(Cut)-1234)<.03,"valid B recovery");
   dst.set(PresetAB,0);h.run(dst);check(std::abs(dst.get(Cut)-888)<.03,"active A recovery");
   out<<rate<<','<<block<<','<<id<<",1,1,1\n";
  }
 }
 check(bool(out),"security report write");std::cout<<"PASS 216 A/B extra-state security scenarios\n";
}
