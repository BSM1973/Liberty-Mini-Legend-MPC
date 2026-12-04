#define main fx_final_main
#include "fx_final.cpp"
#undef main
int main(){
 std::ofstream out("fx-saturation-cache.csv");check(bool(out),"cache report");
 out<<std::setprecision(12)<<"host_rate,mode,comparisons,max_error,reference_ns,cached_ns\n";
 constexpr int N=200000;
 for(int rate:{44100,48000,96000})for(int mode=0;mode<4;mode++){
  Effects e;e.prepare(rate);
  std::vector<float> drive(N);for(int i=0;i<N;i++)drive[i]=mode==0?1.f:mode==1?3.f:mode==2?1.f+float(i/128%97)*.08f:1.f+float(i%997)*.008f;
  double error=0;for(int i=0;i<N;i++){if(i%13001==0)e.clear();error=std::max(error,std::abs(double(e.saturationNorm(drive[i]))-std::tanh(drive[i])));}
  check(error==0,"cache exact normalization");
  volatile float sink=0;auto t=std::chrono::steady_clock::now();
  for(float x:drive){sink+=std::tanh(x);sink+=std::tanh(x);}
  double ref=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/N;
  t=std::chrono::steady_clock::now();
  for(float x:drive){float norm=e.saturationNorm(x);sink+=norm;sink+=norm;}
  double opt=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/N;
  out<<rate<<','<<mode<<','<<N<<','<<error<<','<<ref<<','<<opt<<'\n';
 }
 check(bool(out),"cache report write");std::cout<<"PASS 2400000 exact saturation normalization comparisons\n";
}
