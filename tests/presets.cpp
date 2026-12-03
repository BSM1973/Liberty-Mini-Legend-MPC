#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <set>
using namespace ml;
int main(){
 MiniLegend s;if(s.numPrograms()!=201||s.numParams()!=Count)return 1;
 std::set<std::string> names;std::set<std::vector<float>> signatures;
 for(int p=0;p<201;p++){
  s.setProgram(p);if(!names.insert(s.programName(p)).second)return 2;
  std::vector<float> sig;for(int i=0;i<PresetCurrent;i++)sig.push_back(s.getNormalised(i));
  if(!signatures.insert(sig).second)return 3;
 }
 for(int rate:{44100,48000,96000}){
  s.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,48,100);
  for(int p=0;p<201;p++){
   s.setProgram(p);s.reset();c.midi=&on;c.numMidiEvents=1;
   double energy=0;
   for(int b=0;b<rate/128/4;b++){
    s.process(c);c.numMidiEvents=0;
    for(int i=0;i<128;i++){if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>1||std::abs(r[i])>1)return 4;energy+=double(l[i])*l[i]+double(r[i])*r[i];}
   }
   if(energy<1e-8){std::cerr<<"Silent "<<p<<" "<<rate<<"\n";return 5;}
  }
  s.setProgram(0);s.reset();s.set(PresetCategory,1);s.set(PresetPage,1);s.set(PresetRow,0);s.process(c);
  if(s.getInt(PresetMatches)!=40||s.getInt(PresetNames)!=1)return 6;
  s.set(PresetFavorite,1);s.process(c);s.set(PresetCategory,12);s.process(c);
  if(s.getInt(PresetMatches)!=1||s.getInt(PresetNames)!=1)return 7;
  s.set(PresetLoad,1);s.process(c);if(s.getInt(PresetCurrent)!=1)return 8;
  s.set(PresetAB,0);s.process(c);s.set(Cut,777);s.set(PresetAB,1);s.process(c);s.set(Cut,1234);
  s.set(PresetAB,0);s.process(c);if(std::abs(s.get(Cut)-777)>.01)return 9;
  auto bytes=s.internalSaveState();MiniLegend dst;if(!dst.internalLoadState(bytes.data(),bytes.size()))return 10;
  dst.prepare(rate,128);dst.process(c);dst.set(PresetAB,1);dst.process(c);
  if(std::abs(dst.get(Cut)-1234)>.01||dst.getInt(PresetMatches)!=1)return 11;
  dst.set(PresetInit,1);dst.process(c);if(dst.getInt(PresetCurrent)!=0||std::abs(dst.get(Cut)-2200)>.02)return 12;
  std::cout<<"PASS 201 unique programs, audio finite/nonzero, category, favorites, A/B and init "<<rate<<" Hz\n";
  s.set(FavoriteBase,0);
 }
}
