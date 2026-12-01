#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <vector>
static std::vector<float> render(MiniLegend& s,int rate,int blocks,double bpm=120){
 float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
 c.transport.tempoValid=true;c.transport.bpm=bpm;
 auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=1;
 std::vector<float> v;
 for(int b=0;b<blocks;b++){s.process(c);c.numMidiEvents=0;for(int i=0;i<128;i++){if(!std::isfinite(l[i])||std::abs(l[i])>1||l[i]!=r[i])throw 1;v.push_back(l[i]);}}
 return v;
}
int main(){
 using namespace ml;
 if(std::abs(lfoRate(1,true,2,120)-2)>1e-9||std::abs(lfoRate(1,true,5,120)-6)>1e-9)return 1;
 for(int shape=0;shape<5;shape++)for(int k=0;k<100;k++)if(std::abs(lfoWave(k*.01,shape))>1.00001)return 2;
 for(int rate:{44100,48000,96000}){
  MiniLegend base;base.prepare(rate,128);
  auto dry=render(base,rate,120);
  for(int j=0;j<4;j++){
   MiniLegend s;s.set(lfoParam(j,Rate),3);s.set(lfoParam(j,Shape),j);s.set(lfoParam(j,Destination),j%3);s.set(lfoParam(j,Sync),1);s.set(lfoParam(j,Retrigger),1);s.prepare(rate,128);
   if(render(s,rate,120)!=dry)return 3;
   s.set(lfoParam(j,Depth),60);s.prepare(rate,128);auto wet=render(s,rate,120);
   double diff=0;for(size_t k=0;k<wet.size();k++)diff+=std::abs(wet[k]-dry[k]);
   if(diff<.01)return 4;
   if(s.get(LfoReadBase+j)<-1||s.get(LfoReadBase+j)>1||s.param(LfoReadBase+j).automatable)return 5;
   auto bytes=s.internalSaveState();MiniLegend restored;
   if(!restored.internalLoadState(bytes.data(),bytes.size())||std::abs(restored.get(lfoParam(j,Depth))-60)>.001)return 6;
   for(int p=0;p<4;p++){restored.setProgram(p);for(int k=0;k<4;k++)if(restored.get(lfoParam(k,Depth))!=0)return 7;}
  }
  std::cout<<"PASS 4 LFOs: neutral, active, save/restore and factory defaults at "<<rate<<" Hz\n";
 }
}
