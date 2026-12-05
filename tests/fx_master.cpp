#define main fx_final_main
#include "fx_final.cpp"
#undef main
int main(){
 std::ofstream out("fx-master.csv");check(bool(out),"master report");
 out<<std::setprecision(12)<<"host_rate,order,profile,simulated_seconds,peak,max_delta,ns_per_sample,bypass_exact,reset_exact,capacity_stable\n";
 for(int rate:{44100,48000,96000})for(int order=0;order<3;order++)for(int profile=0;profile<4;profile++){
  Effects e;e.prepare(rate);FxConfig c[8];setupFx(c,rate);for(auto& x:c)x.on=true;
  size_t caps[16];for(int j=0;j<8;j++)for(int k=0;k<2;k++)caps[j*2+k]=e.mod[j].lines[k].data.capacity();
  double peak=0,delta=0;Stereo prev{0,0};const int n=3*rate;
  auto t=std::chrono::steady_clock::now();
  for(int i=0;i<n;i++){
   if(profile>=1&&i%257==0){
    float u=float(i/257%13)/12.f;
    c[0].delay=2+25*u;c[0].depth=u;c[1].delay=20+400*u;c[1].feedback=.85f*u;c[1].flutter=u;
    c[2].stages=2+2*(i/257%4);c[2].depth=u;c[3].delay=1+9*u;c[3].feedback=.7f*u;
    c[4].drive=1+8*u;c[5].lowGain=.5f+1.5f*u;c[6].ratio=1+15*u;c[7].ceiling=.2f+.7f*u;
   }
   if(profile==3&&i%4096==0){for(int j=0;j<8;j++)c[j].on=((i/4096+j)%3!=0);}
   int route=profile==3?(order+i/(rate/3))%3:order;
   Stereo x=profile==2?(i%8192==0?Stereo{.75f,-.5f}:Stereo{0,0}):signal(i,rate);
   auto y=e.process(x,c,route,false);bounds(y,peak);
   delta=std::max({delta,std::abs(double(y.l-prev.l)),std::abs(double(y.r-prev.r))});prev=y;
  }
  double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;
  check(std::isfinite(delta)&&ns>0,"master metrics");
  for(int i=0;i<rate/10;i++)e.process(signal(i,rate),c,order,true);
  Stereo dry{.125f,-.25f};auto y=e.process(dry,c,order,true);
  check(y.l==dry.l&&y.r==dry.r&&!e.running(),"master bypass");
  e.clear();auto x=e.process(dry,c,order,false);e.clear();y=e.process(dry,c,order,false);
  check(x.l==y.l&&x.r==y.r,"master reset");
  for(int j=0;j<8;j++)for(int k=0;k<2;k++)check(caps[j*2+k]==e.mod[j].lines[k].data.capacity(),"master capacity");
  out<<rate<<','<<order<<','<<profile<<','<<double(n)/rate<<','<<peak<<','<<delta<<','<<ns<<",1,1,1\n";
 }
 check(bool(out),"master report write");std::cout<<"PASS 36 combined effects master scenarios (3 seconds each)\n";
}
