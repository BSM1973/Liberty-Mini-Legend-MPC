#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
using namespace ml;
int main(){
 for(int rate:{44100,48000,96000}){
  float alpha=float(-std::expm1(-1./(rate*.01)));
  MatrixRoute route;
  for(int i=0;i<rate;i++){float m[5]={};route.add(m,0,1,1,0,alpha);}
  // Once gain has settled, a 20 Hz signal must pass with no additional low pass.
  double error=0;
  for(int i=0;i<rate/10;i++){
   float signal=std::sin(2*pi*20*i/rate),m[5]={};
   route.add(m,0,signal,1,0,alpha);error=std::max(error,double(std::abs(m[0]-signal)));
  }
  if(error>.00001){std::cerr<<"FAIL matrix precision "<<rate<<" Hz, error="<<error<<"\n";return 1;}
  if(route.gains[0]!=1.){std::cerr<<"FAIL gain convergence "<<rate<<" Hz\n";return 11;}
  for(int i=0;i<rate;i++){float m[5]={};route.add(m,0,1,0,0,alpha);}
  if(route.tail())return 2;
  WaveMorph morph;morph.reset(0);
  float before=morph.step(.25,0,alpha),after=morph.step(.25,3,alpha);
  if(std::abs(after-before)>.01)return 3;
  for(int i=0;i<rate;i++)after=morph.step(.25,3,alpha);
  if(std::abs(after-lfoWave(.25,3))>.00001){std::cerr<<"FAIL waveform convergence "<<rate<<" Hz\n";return 4;}
  if(morph.weights[3]!=1.||morph.weights[0]!=0.)return 12;
  MiniLegend s;s.set(lfoParam(0,Sync),1);s.set(PhaseLockBase,1);s.set(lfoParam(0,Retrigger),1);
  s.set(matrixParam(0,MatrixOn),1);s.set(matrixParam(0,MatrixSource),8);s.set(matrixParam(0,MatrixDepth),100);
  s.prepare(rate,128);
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  c.transport.valid=true;c.transport.playing=true;c.transport.tempoValid=true;c.transport.ppqValid=true;c.transport.bpm=120;
  auto on=mpc::MidiEvent::noteOn(0,48,100),cc=mpc::MidiEvent::cc(0,1,127);
  mpc::MidiEvent events[]={on,cc};c.midi=events;c.numMidiEvents=2;
  for(int j=0;j<100;j++){
   c.transport.ppqPos=.25+j*128*2./rate;
   s.process(c);c.numMidiEvents=0;
   float expected=lfoWave(wrapPhase(c.transport.ppqPos+127*2./rate),0);
   if(std::abs(s.get(LfoReadBase)-expected)>.0001)return 5;
  }
  if(s.get(MatrixReadBase)<90||s.param(MatrixReadBase).automatable)return 6;
  c.transport.ppqPos=-.5;s.process(c);
  if(std::abs(s.get(LfoReadBase)-lfoWave(wrapPhase(-.5+127*2./rate),0))>.0001)return 7;
  s.set(matrixParam(0,MatrixOn),0);
  for(int j=0;j<rate/128+1;j++)s.process(c);
  if(std::abs(s.get(MatrixReadBase))>.001)return 8;
  auto bytes=s.internalSaveState();MiniLegend restored;
  if(!restored.internalLoadState(bytes.data(),bytes.size())||!restored.getBool(PhaseLockBase))return 9;
  for(int p=0;p<4;p++){restored.setProgram(p);for(int j=0;j<4;j++)if(restored.getBool(PhaseLockBase+j))return 10;}
  std::cout<<"PASS 20 Hz precision, shape morph, PPQ seek/negative position, telemetry, restore "<<rate<<" Hz\n";
 }
}
