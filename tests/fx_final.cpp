#pragma push_macro("main")
#undef main
#define main contour_final_main
#include "contour_final.cpp"
#pragma pop_macro("main")
void setupFx(FxConfig* c,double sr){
 for(int i=0;i<8;i++){c[i]=FxConfig{};c[i].mix=.7f;}
 c[0].rate=.8f;c[0].depth=.8f;c[0].delay=13;c[0].width=.7f;
 c[1].rate=.47f;c[1].delay=20;c[1].feedback=.72f;c[1].sat=.45f;c[1].wow=.7f;c[1].flutter=.7f;c[1].width=.2f;
 c[2].rate=.6f;c[2].depth=.9f;c[2].feedback=.5f;c[2].width=.5f;c[2].stages=6;
 c[3].rate=.4f;c[3].depth=.85f;c[3].delay=7;c[3].feedback=.55f;c[3].width=.5f;
 c[4].drive=3;c[4].tone=.2f;c[4].output=.8f;
 c[5].lowGain=1.6f;c[5].midGain=.65f;c[5].highGain=1.4f;c[5].lowCoeff=float(1-std::exp(-2*pi*200/sr));c[5].highCoeff=float(1-std::exp(-2*pi*3000/sr));
 c[6].threshold=.1f;c[6].ratio=4;c[6].attackCoeff=.01f;c[6].releaseCoeff=.001f;c[6].makeup=1.2f;
 c[7].ceiling=.25f;c[7].drive=3;c[7].releaseCoeff=.001f;
}
Stereo signal(int n,int rate){return {.32f*float(std::sin(2*pi*173*n/rate))+.08f*float(std::sin(2*pi*2200*n/rate)),.29f*float(std::cos(2*pi*307*n/rate))};}
void bounds(Stereo x,double& peak){check(std::isfinite(x.l)&&std::isfinite(x.r),"fx final finite");peak=std::max({peak,std::abs(double(x.l)),std::abs(double(x.r))});check(peak<16,"fx internal bound");}
float referenceRead(const DelayLine& l,float delay){
 delay=std::clamp(delay,1.f,float(l.data.size()-2));size_t d=size_t(delay);float frac=delay-float(d);
 auto at=[&](size_t k){return k>l.valid?0.f:l.data[(l.head+l.data.size()-k)%l.data.size()];};
 return at(d)+(at(d+1)-at(d))*frac;
}
int main(){
 std::ofstream modules("fx-final-modules.csv"),routes("fx-final-routing.csv"),delays("fx-final-delay.csv");
 check(bool(modules)&&bool(routes)&&bool(delays),"fx reports");
 modules<<std::setprecision(12)<<"host_rate,effect,order,difference,peak,bypass_exact,reset_exact,ns_per_sample\n";
 routes<<std::setprecision(12)<<"host_rate,order,dry_transition,tail_cleared,capacity_stable,peak\n";
 delays<<std::setprecision(12)<<"host_rate,comparisons,max_error,reference_ns,optimized_ns\n";
 for(int rate:{44100,48000,96000}){
  Effects e;e.prepare(rate);FxConfig c[8];
  for(int id=0;id<8;id++)for(int order=0;order<3;order++){
   setupFx(c,rate);c[id].on=true;e.clear();double peak=0,difference=0;const int n=rate/4;
   auto start=std::chrono::steady_clock::now();
   for(int i=0;i<n;i++){auto in=signal(i,rate),out=e.process(in,c,order,false);bounds(out,peak);difference+=std::abs(out.l-in.l)+std::abs(out.r-in.r);}
   double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/n;
   check(difference>1e-6,"fx active differs");
   for(int i=0;i<rate/10;i++)e.process(signal(i,rate),c,order,true);
   auto dry=signal(13,rate),out=e.process(dry,c,order,true);check(out.l==dry.l&&out.r==dry.r&&!e.running(),"fx hard bypass exact");
   e.clear();auto x=e.process(dry,c,order,false);e.clear();auto y=e.process(dry,c,order,false);
   check(x.l==y.l&&x.r==y.r,"fx reset exact");
   modules<<rate<<','<<id<<','<<order<<','<<difference/n<<','<<peak<<",1,1,"<<ns<<'\n';
  }
  for(int order=0;order<3;order++){
   setupFx(c,rate);for(auto& x:c)x.on=true;e.clear();size_t caps[16];for(int j=0;j<8;j++)for(int k=0;k<2;k++)caps[j*2+k]=e.mod[j].lines[k].data.capacity();
   double peak=0;
   for(int i=0;i<rate/5;i++)bounds(e.process(signal(i,rate),c,order,false),peak);
   bool dry=false;int next=(order+1)%3;
   for(int i=0;i<rate/5;i++){auto in=signal(i,rate);auto out=e.process(in,c,next,false);bounds(out,peak);if(e.routeGain==0){check(out.l==in.l&&out.r==in.r,"fx route exact dry");dry=true;}}
   check(dry&&e.currentOrder==next&&e.routeGain==1,"fx route complete");
   for(auto& x:c)x.on=false;
   for(int i=0;i<rate*4;i++)bounds(e.process({0,0},c,next,false),peak);
   check(!e.running(),"fx all tails cleared");auto x=e.process({.125f,-.25f},c,next,false);check(x.l==.125f&&x.r==-.25f,"fx idle exact");
   for(int j=0;j<8;j++)for(int k=0;k<2;k++)check(caps[j*2+k]==e.mod[j].lines[k].data.capacity(),"fx no realloc");
   routes<<rate<<','<<order<<",1,1,1,"<<peak<<'\n';
  }
  DelayLine line;line.prepare(size_t(rate*.065)+4);double error=0;constexpr int N=200000;
  for(int i=0;i<N;i++){if(i%13001==0)line.clear();line.push(signal(i,rate).l);float d=float((i*37)%int(line.data.size()-2))+.375f;error=std::max(error,std::abs(double(line.read(d))-referenceRead(line,d)));}
  check(error==0,"fx delay exact");volatile double sink=0;auto t=std::chrono::steady_clock::now();
  for(int i=0;i<N;i++)sink+=referenceRead(line,float((i*37)%int(line.data.size()-2))+.375f);
  double ref=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/N;t=std::chrono::steady_clock::now();
  for(int i=0;i<N;i++)sink+=line.read(float((i*37)%int(line.data.size()-2))+.375f);
  double opt=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/N;
  delays<<rate<<','<<N<<','<<error<<','<<ref<<','<<opt<<'\n';
  std::cout<<"PASS 24 effects cases, 3 routes, "<<N<<" delay comparisons at "<<rate<<" Hz\n";
 }
 check(bool(modules)&&bool(routes)&&bool(delays),"fx reports write");
}
