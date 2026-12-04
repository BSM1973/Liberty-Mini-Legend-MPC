#define main fx_final_main
#include "fx_final.cpp"
#undef main
#ifndef FX_QA_GROUP
#error FX_QA_GROUP required
#endif
int main(){
 constexpr int first[]={0,1,2,4,6},last[]={0,1,3,5,7};
 constexpr int group=FX_QA_GROUP;
 static_assert(group>=0&&group<5,"qualification group");
 std::ofstream out("fx-qa.csv");
 check(bool(out),"parallel QA report");
 out<<std::setprecision(12)<<"rate,effect,order,profile,samples,peak,max_delta,difference,ns_per_sample,reset_exact,bypass_exact,capacity_stable\n";
 int cases=0;
 for(int rate:{44100,48000,96000})for(int id=first[group];id<=last[group];id++)for(int order=0;order<3;order++)for(int profile=0;profile<3;profile++){
  Effects e;e.prepare(rate);FxConfig c[8];setupFx(c,rate);c[id].on=true;c[id].mix=1;
  size_t caps[16];for(int j=0;j<8;j++)for(int k=0;k<2;k++)caps[j*2+k]=e.mod[j].lines[k].data.capacity();
  double peak=0,delta=0,diff=0;Stereo prev{0,0};int n=rate;
  auto t=std::chrono::steady_clock::now();
  for(int i=0;i<n;i++){
   if(i%257==0&&profile!=0){
    float u=float((i/257)%13)/12.f;auto& v=c[id];
    switch(id){
     case 0:v.rate=.1f+4*u;v.depth=u;v.delay=2+25*u;v.width=u;break;
     case 1:v.delay=20+400*u;v.feedback=.85f*u;v.sat=u;v.wow=u;v.flutter=1-u;break;
     case 2:v.stages=2+2*((i/257)%4);v.depth=u;v.feedback=.7f*u;v.rate=.1f+3*u;break;
     case 3:v.delay=1+9*u;v.depth=u;v.feedback=.7f*u;v.rate=.1f+3*u;break;
     case 4:v.drive=1+8*u;v.tone=.01f+.6f*u;v.output=.5f+.5f*u;break;
     case 5:v.lowGain=.5f+1.5f*u;v.midGain=2-1.5f*u;v.highGain=.5f+u;break;
     case 6:v.threshold=.05f+.5f*u;v.ratio=1+15*u;v.attackCoeff=.001f+.03f*u;v.releaseCoeff=.0001f+.003f*u;break;
     case 7:v.ceiling=.2f+.7f*u;v.drive=1+3*u;v.releaseCoeff=.0001f+.003f*u;break;
    }
   }
   Stereo x=profile==2?(i%8192==0?Stereo{.75f,-.5f}:Stereo{0,0}):signal(i,rate);
   auto y=e.process(x,c,order,false);bounds(y,peak);
   delta=std::max({delta,std::abs(double(y.l-prev.l)),std::abs(double(y.r-prev.r))});prev=y;
   diff+=std::abs(y.l-x.l)+std::abs(y.r-x.r);
  }
  double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;
  check(std::isfinite(delta)&&std::isfinite(diff)&&ns>0,"parallel QA metrics");
  for(int j=0;j<8;j++)for(int k=0;k<2;k++)check(caps[j*2+k]==e.mod[j].lines[k].data.capacity(),"parallel QA capacity");
  for(int i=0;i<rate/10;i++)e.process(signal(i,rate),c,order,true);
  Stereo dry{.125f,-.25f};auto y=e.process(dry,c,order,true);
  check(y.l==dry.l&&y.r==dry.r&&!e.running(),"parallel QA bypass");
  e.clear();auto x=e.process(dry,c,order,false);e.clear();y=e.process(dry,c,order,false);
  check(x.l==y.l&&x.r==y.r,"parallel QA reset");
  out<<rate<<','<<id<<','<<order<<','<<profile<<','<<n<<','<<peak<<','<<delta<<','<<diff/n<<','<<ns<<",1,1,1\n";++cases;
 }
 check(cases==(last[group]-first[group]+1)*27&&bool(out),"parallel QA coverage");
 std::cout<<"PASS independent effect group "<<group<<": "<<cases<<" scenarios\n";
}
