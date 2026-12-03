#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
static double render(MiniLegend& s,int blocks,bool note){
 float l[128],r[128];float* out[]={l,r};
 mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=48000;
 auto on=mpc::MidiEvent::noteOn(0,48,100);c.midi=&on;c.numMidiEvents=note?1:0;
 double e=0;
 for(int b=0;b<blocks;b++){s.process(c);c.numMidiEvents=0;for(float x:l){if(!std::isfinite(x))return -1;if(b>=blocks/2)e+=x*x;}}
 return e;
}
int main(){
 using namespace ml;
 static_assert(ContourEngine==535&&ContourCurve==536&&VcaEngine==537&&NoteEngine==538&&OutputTrim==539&&Tolerance1==540&&Tolerance3==542&&AnalogAge==543&&CircuitProfile==544&&HeatDepth==545&&WanderDepth==546&&ArpRandomRepeatable==547&&ArpPreciseClock==548&&ArpLinkedGlide==549&&ArpSyncPattern==550&&ArpChordHold==551&&Count==552,"stable parameter ABI");
 MiniLegend s; if(s.numParams()!=Count){std::cerr<<"Mixer parameter count: expected "<<Count<<", got "<<s.numParams()<<"\n";return 1;}
 s.setProgram(0);
 for(int j=0;j<5;j++)if(!s.getBool(On1+j))return 2;
 s.prepare(48000,128);
 if(render(s,100,true)<.001)return 3;
 // Mute all sources while note is held, retaining actual levels.
 for(int j=0;j<5;j++)s.set(On1+j,0);
 if(std::abs(s.get(V1)-7)>1e-4||std::abs(s.get(V2)-5)>1e-4)return 4;
 double e=render(s,180,false);if(e<0||e>1e-7)return 5;
 // Isolate each of the four independent excitation sources.
 for(int j=0;j<4;j++){
  for(int k=0;k<5;k++)s.set(On1+k,k==j?1:0);
  s.set(Noise,7);s.reset();
  if(render(s,120,true)<.001)return 6+j;
 }
 // Feedback switch must change sound when feedback level is nonzero.
 auto feedbackEnergy=[&](bool on){s.setProgram(0);s.set(Feedback,10);s.set(OnFeedback,on?1:0);s.reset();return render(s,120,true);};
 double a=feedbackEnergy(false),b=feedbackEnergy(true);
 if(a<=0||b<=0||std::abs(a-b)<.00001)return 10;
 s.set(On2,0);s.set(OnNoise,0);
 auto bytes=s.internalSaveState();
 MiniLegend restore;if(!restore.internalLoadState(bytes.data(),bytes.size())||restore.getBool(On2)||restore.getBool(OnNoise)||!restore.getBool(On1))return 11;
 for(int p=0;p<4;p++){restore.setProgram(p);for(int j=0;j<5;j++)if(!restore.getBool(On1+j))return 12;}
 std::cout<<"PASS: 5 mixer switches, all mute, 4 source isolation cases, feedback, state and factory programs\n";
}
