#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <vector>
#include <chrono>
using namespace ml;
static void route(MiniLegend& s,int slot,int src,int dst,float depth,bool on=true){
 s.set(matrixParam(slot,MatrixOn),on?1:0);s.set(matrixParam(slot,MatrixSource),src);
 s.set(matrixParam(slot,MatrixDest),dst);s.set(matrixParam(slot,MatrixDepth),depth);
}
static std::vector<float> render(MiniLegend& s,int rate,int blocks=100){
 s.prepare(rate,128);
 float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
 mpc::MidiEvent pressure;pressure.size=2;pressure.data[0]=0xd0;pressure.data[1]=100;
 mpc::MidiEvent pb;pb.size=3;pb.data[0]=0xe0;pb.data[1]=0;pb.data[2]=80;
 mpc::MidiEvent events[]={mpc::MidiEvent::noteOn(0,48,100),mpc::MidiEvent::cc(0,1,100),pressure,pb};
 c.midi=events;c.numMidiEvents=4;
 std::vector<float> v;v.reserve(blocks*128);
 for(int b=0;b<blocks;b++){s.process(c);c.numMidiEvents=0;for(int k=0;k<128;k++){if(!std::isfinite(l[k])||l[k]!=r[k]||std::abs(l[k])>1)throw 1;v.push_back(l[k]);}}
 return v;
}
static double difference(const std::vector<float>& a,const std::vector<float>& b){double d=0;for(size_t i=0;i<a.size();i++)d+=std::abs(a[i]-b[i]);return d;}
int main(){
 for(int rate:{44100,48000,96000}){
  MiniLegend base;auto dry=render(base,rate);
  for(int j=0;j<16;j++){
   MiniLegend s;route(s,j,j%12,j%5,60,false);if(render(s,rate)!=dry)return 1;
   route(s,j,j%12,j%5,60);if(difference(render(s,rate),dry)<.01)return 2;
   route(s,j,j%12,j%5,-60);if(difference(render(s,rate),dry)<.01)return 3;
  }
  MiniLegend cancel;route(cancel,0,8,1,80);route(cancel,1,8,1,-80);if(render(cancel,rate)!=dry)return 4;
  MiniLegend all;
  for(int j=0;j<16;j++)route(all,j,j%12,j%5,j%2?-100:100);
  auto wet=render(all,rate);if(difference(wet,dry)<.01)return 5;
  auto bytes=all.internalSaveState();MiniLegend restored;
  if(!restored.internalLoadState(bytes.data(),bytes.size()))return 6;
  for(int j=0;j<16;j++)for(int k=0;k<4;k++)if(std::abs(restored.get(matrixParam(j,k))-all.get(matrixParam(j,k)))>.001)return 7;
  if(render(restored,rate)!=wet)return 8;
  for(int p=0;p<4;p++){restored.setProgram(p);for(int j=0;j<16;j++)if(restored.getBool(matrixParam(j,MatrixOn))||restored.get(matrixParam(j,MatrixDepth))!=0)return 9;}
  MatrixRoute r;float m[5]={};r.add(m,0,1,1,0,.1f);if(std::abs(m[0]-.1f)>1e-6)return 10;
  float n[5]={};r.add(n,1,1,1,0,.1f);if(std::abs(n[0]-.09f)>1e-6||std::abs(n[1]-.1f)>1e-6)return 11;
  std::cout<<"PASS 16 slots, 12 sources, 5 destinations, signed depth, cancellation, save/restore and smoothing at "<<rate<<" Hz\n";
 }
}
