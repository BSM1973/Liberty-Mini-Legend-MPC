#define main fx_final_main
#include "fx_final.cpp"
#undef main
int main(){
 std::ofstream out("fx-advanced.csv");
 check(bool(out),"advanced report");
 out<<std::setprecision(12)<<"host_rate,effect,order,peak,max_delta,ns_per_sample,reset_exact,capacity_stable\n";
 for(int rate:{44100,48000,96000})for(int id=0;id<8;id++)for(int order=0;order<3;order++){
  Effects e;e.prepare(rate);FxConfig c[8];setupFx(c,rate);c[id].on=true;
  size_t caps[16];for(int j=0;j<8;j++)for(int k=0;k<2;k++)caps[j*2+k]=e.mod[j].lines[k].data.capacity();
  double peak=0,delta=0;Stereo prev{0,0};int n=rate;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<n;i++){
   if(i%257==0){
    float u=float((i/257)%13)/12.f;auto& v=c[id];v.mix=.1f+.9f*u;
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
   auto y=e.process(signal(i,rate),c,order,false);bounds(y,peak);
   delta=std::max({delta,std::abs(double(y.l-prev.l)),std::abs(double(y.r-prev.r))});prev=y;
  }
  double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/n;
  for(int j=0;j<8;j++)for(int k=0;k<2;k++)check(caps[j*2+k]==e.mod[j].lines[k].data.capacity(),"advanced capacity");
  for(int i=0;i<rate/10;i++)e.process(signal(i,rate),c,order,true);
  auto dry=signal(23,rate),y=e.process(dry,c,order,true);check(y.l==dry.l&&y.r==dry.r&&!e.running(),"advanced bypass");
  e.clear();auto x=e.process(dry,c,order,false);e.clear();y=e.process(dry,c,order,false);check(x.l==y.l&&x.r==y.r,"advanced reset");
  out<<rate<<','<<id<<','<<order<<','<<peak<<','<<delta<<','<<ns<<",1,1\n";
 }
 check(bool(out),"advanced report write");std::cout<<"PASS 72 advanced effect automation scenarios\n";
}
