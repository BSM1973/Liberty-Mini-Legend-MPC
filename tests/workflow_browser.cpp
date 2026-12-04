#define main contour_final_main
#include "contour_final.cpp"
#undef main
int main(){
 std::ofstream out("workflow-browser.csv");check(bool(out),"browser report");
 out<<"host_rate,category,profile,pages,matches,rows_exact,favorite_exact,load_exact\n";
 const int counts[]={40,35,20,20,15,15,15,10,10,10,10};
 int families[201]={0,1,2,3};int next=4;
 for(int cat=1;cat<=11;cat++)for(int j=0;j<counts[cat-1]-(cat<=3?1:0);j++)families[next++]=cat;
 check(next==201,"family reference");
 for(int rate:{44100,48000,96000}){
  MiniLegend s;s.prepare(rate,128);Host h(rate,128);
  for(int profile=0;profile<4;profile++){
   auto fav=[&](int p){return profile==1||(profile==2&&p%7==0)||(profile==3&&(p==0||p==15||p==16||p==191||p==192||p==200));};
   for(int k=0;k<13;k++){unsigned word=0;for(int bit=0;bit<16;bit++){int p=k*16+bit;if(p<201&&fav(p))word|=1u<<bit;}if(k==12)word|=0xfe00u;s.set(FavoriteBase+k,float(word));}
   h.run(s);check((s.getInt(FavoriteBase+12)&0xfe00)==0,"spare favorite bits cleared");
   for(int cat=0;cat<13;cat++){
    std::vector<int> expected;for(int p=0;p<201;p++)if(cat==0||(cat==12?fav(p):families[p]==cat))expected.push_back(p);
    int pages=std::max(1,int(expected.size()+7)/8);
    s.set(PresetCategory,cat);s.set(PresetPage,26);h.run(s);
    check(s.getInt(PresetPage)==pages&&s.getInt(PresetPages)==pages&&s.getInt(PresetMatches)==int(expected.size()),"category count and clamp");
    for(int page=1;page<=pages;page++){
     s.set(PresetPage,page);h.run(s);
     for(int row=0;row<8;row++){
      int index=(page-1)*8+row,p=index<int(expected.size())?expected[index]:201;
      check(s.getInt(PresetNames+row)==p,"category row identity");
      check(s.getInt(PresetStars+row)==(p<201&&fav(p)?1:0),"category favorite marker");
      int before=s.getInt(PresetCurrent);s.set(PresetRow,row);s.set(PresetLoad,1);h.run(s);
      check(s.getInt(PresetCurrent)==(p<201?p:before)&&!s.getBool(PresetLoad),"category row load");
     }
    }
    out<<rate<<','<<cat<<','<<profile<<','<<pages<<','<<expected.size()<<",1,1,1\n";
   }
  }
 }
 check(bool(out),"browser report write");std::cout<<"PASS 156 exhaustive browser category/profile/rate scenarios\n";
}
