#include "mpc_plugin.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ml {
enum P { Tune, Glide, ModMix, OscMod, FilterMod, Legato, Priority,
 R1,W1,R2,W2,T2,R3,W3,T3,Track3,
 V1,V2,V3,Noise,Feedback,NoiseType,
 Cut,Res,Contour,FA,FD,FS,AA,AD,AS,Tracking,DecayOn,Volume,
 Drift,Drive,VcaDrive,BendRange, On1,On2,On3,OnNoise,OnFeedback, PeakMeter,RmsMeter, LfoBase, LfoReadBase=LfoBase+28, AdsrBase=LfoReadBase+4, AdsrReadBase=AdsrBase+28, MatrixBase=AdsrReadBase+4, PhaseLockBase=MatrixBase+64, MatrixReadBase=PhaseLockBase+4, ArpBase=MatrixReadBase+16, ArpSteps=ArpBase+10, ArpReadBase=ArpSteps+160, ArpCategory=ArpReadBase+2, ArpVariation, ArpMarkerBase, ArpHoldBase=ArpMarkerBase+32, ArpRoot=ArpHoldBase+32, ArpSelected, ArpCopy, Count };
enum MatrixField { MatrixOn, MatrixSource, MatrixDest, MatrixDepth, MatrixStride };
inline int matrixParam(int i,int field){return MatrixBase+i*MatrixStride+field;}
constexpr int matrixSources=12,matrixDests=5;
// Smooth routing coefficients, not the LFO/ADSR waveform.
struct MatrixRoute {
 std::array<double,matrixDests> gains{}; // Prevent floating-point convergence stalls.
 float value=0,previousInput=0,offset=0;
 int source=-1;
 bool tail() const {for(double v:gains)if(v!=0)return true;return false;}
 void add(float* out,int dest,float input,float depth,int src,float alpha){
  if(source!=src){offset=source<0?0.f:previousInput-input;source=src;}
  const float signal=std::clamp(input+offset,-1.f,1.f);
  previousInput=signal;offset*=1.f-alpha;if(std::abs(offset)<1e-6f)offset=0;
  value=0;
  for(int k=0;k<matrixDests;k++){
   const double target=k==dest?double(depth):0.;
   double& v=gains[k];
   if(v!=target){v+=alpha*(target-v);if(std::abs(v-target)<1e-6f)v=target;}
   if(v!=0){float contribution=float(v*signal);out[k]+=contribution;value+=contribution;}
  }
  value=std::clamp(value,-1.f,1.f);
 }
};
enum ArpField { ArpOn=ArpBase, ArpMode, ArpDiv, ArpLength, ArpOct, ArpGate, ArpSwing, ArpHold, ArpTempo, ArpHost };
enum StepField { StepOn, StepTranspose, StepVelocity, StepAccent, StepGlide, StepStride };
inline int stepParam(int i,int f){return ArpSteps+i*StepStride+f;}
struct ArpStep {bool on;int transpose,velocity;bool accent,glide;float hold=1.f;};
// Ten distinct musical families, ten variations each; independent of the custom step buffer.
inline ArpStep factoryStep(int category,int variation,int step){
 constexpr int melodic[10][8]={
  {0,0,12,0,7,0,12,7},{0,7,12,7,0,3,7,10},{0,0,0,12,0,7,0,-12},
  {0,12,7,12,0,12,5,7},{0,3,7,10,12,10,7,3},{0,0,7,0,12,0,5,7},
  {0,12,0,-12,7,0,12,0},{0,5,7,12,14,12,7,5},{0,7,14,12,5,10,12,7},{0,12,19,24,12,7,0,-12}};
 constexpr unsigned masks[10]={0xff,0xff,0xdb,0x6d,0xff,0xb7,0x95,0xff,0xd7,0xef};
 category=std::clamp(category,0,9);variation=std::clamp(variation,0,9);
 const int j=(step+variation%4)%8;
 const int phrase=step/8;
 const bool on=(masks[category]&(1u<<j))!=0;
 const int pitch=std::clamp(melodic[category][j]+((phrase+variation)%3==2&&j==7?12:0),-24,24);
 const int vel=std::clamp(76+variation*3+((j*5+category*3)%17)+(j==0?12:0),1,127);
 return {on,pitch,vel,(j+variation)%4==0,(category==2||category==5||category==6)&&((j+variation)%4==2),float(65+(j+variation)%8*5)*.01f};
}
struct ArpState {
 std::array<std::array<uint8_t,128>,16> keys{};
 std::array<uint8_t,128> notes{},vel{},played{};
 std::array<uint32_t,128> order{};
 uint32_t serial=0,random=1981;
 int count=0,physical=0,generated=-1,step=-1;
 int64_t lastStep=-9223372036854775807LL;
 double beats=0,previousEnd=0;
 bool wasOn=false,wasLocked=false,wasHold=false,wasStopped=false;
 int previousCategory=-1,previousVariation=-1,previousMode=-1,previousLength=-1,previousOct=-1,previousDiv=-1,previousRoot=-1;
 double previousSwing=-1;
 float gain=1;
 bool glide=false,previousSounded=false;
 void rebuild(bool hold){
  if(hold&&physical==0)return;
  count=0;
  for(int n=0;n<128;n++){
   int v=0;for(int ch=0;ch<16;ch++)v=std::max(v,int(keys[ch][n]));
   if(v){vel[n]=uint8_t(v);notes[count]=played[count]=uint8_t(n);++count;}
  }
  // Insertion sort once when MIDI input changes, never during note selection.
  for(int j=1;j<count;j++){uint8_t n=played[j];int k=j;while(k>0&&order[played[k-1]]>order[n]){played[k]=played[k-1];--k;}played[k]=n;}
 }
 void input(const mpc::MidiEvent& e,bool hold){
  if(e.isAllNotesOff()){keys={};count=physical=0;lastStep=-9223372036854775807LL;return;}
  if(!e.isNoteOn()&&!e.isNoteOff())return;
  auto& v=keys[e.channel()][e.note()];
  if(e.isNoteOn()){
   if(physical==0){beats=0;lastStep=-9223372036854775807LL;}
   if(v==0)++physical;
   v=uint8_t(e.velocity());order[e.note()]=++serial;
  }else if(v){v=0;--physical;}
  rebuild(hold);
 }
 int choose(int64_t index,int mode,int octaves){
  const int total=count*octaves;if(total<1)return -1;
  int p=int((index%total+total)%total);
  if(mode==1)p=total-1-p;
  else if(mode==2&&total>1){int period=2*total-2;p=int((index%period+period)%period);if(p>=total)p=period-p;}
  else if(mode==3){random^=random<<13;random^=random>>17;random^=random<<5;p=int(random%uint32_t(total));}
  int n=mode==4?played[p%count]:notes[p%count];
  return std::clamp(n+12*(p/count),0,127);
 }
};
struct ArpPosition {int64_t index;double fraction;};
inline ArpPosition arpPosition(double beats,double division,double swing){
 double pair=std::floor(beats/(2*division));
 double within=beats-pair*2*division;
 double first=division*(1+swing);
 if(within<first)return {int64_t(pair)*2,std::clamp(within/first,0.,1.)};
 return {int64_t(pair)*2+1,std::clamp((within-first)/(division*(1-swing)),0.,1.)};
}
constexpr float pi=3.14159265358979323846f;
enum LfoField { Rate, Shape, Sync, Division, Retrigger, Depth, Destination, LfoStride };
inline int lfoParam(int i,int field){return LfoBase+i*LfoStride+field;}
enum AdsrField { Attack, Decay, Sustain, Release, EnvRetrig, EnvDepth, EnvDest, EnvStride };
inline int adsrParam(int i,int field){return AdsrBase+i*EnvStride+field;}
struct ModEnvelope {
 float value=0,start=0; double progress=0; int stage=0;
 void begin(int s){stage=s;start=value;progress=0;}
 void on(){begin(1);}
 void off(){if(stage!=0&&stage!=4)begin(4);}
 float step(double sr,float a,float d,float s,float r){
  if(stage==0)return 0;
  if(stage==3){value=s;return value;}
  const float ms=stage==1?a:stage==2?d:r;
  const float target=stage==1?1.f:stage==2?s:0.f;
  progress=std::min(1.,progress+1000./(sr*std::max(1.f,ms)));
  value=std::clamp(start+(target-start)*float(progress),0.f,1.f);
  if(progress>=1.-1e-10){value=target;if(stage==1)begin(2);else if(stage==2)stage=3;else stage=0;}
  return value;
 }
};
struct Route {
 std::array<float,3> weights{1,0,0};
 void reset(int dest){for(int k=0;k<3;k++)weights[k]=k==dest?1.f:0.f;}
 void add(float* out,int dest,float signal,float alpha){
  for(int k=0;k<3;k++){
   const float target=k==dest?1.f:0.f;
   float& w=weights[k];if(w!=target){w+=alpha*(target-w);if(std::abs(w-target)<1e-6f)w=target;}
   if(signal!=0&&w!=0)out[k]+=signal*w;
  }
 }
};
inline float lfoWave(double phase,int shape){
 const float p=float(phase);
 switch(shape){case 0:return std::sin(2*pi*p);case 1:return 1.f-4.f*std::abs(p-.5f);case 2:return 2*p-1;case 3:return 1-2*p;default:return p<.5f?1.f:-1.f;}
}
inline double divisionBeats(int division){constexpr double beats[]={4,2,1,.5,.25,1./3.,.75};return beats[std::clamp(division,0,6)];}
inline double wrapPhase(double p){return p-std::floor(p);}
inline double lfoRate(double freeHz,bool sync,int division,double bpm){
 return sync?std::clamp(bpm,20.,400.)/60./divisionBeats(division):freeHz;
}
struct WaveMorph {
 std::array<double,5> weights{1,0,0,0,0};
 void reset(int shape){for(int k=0;k<5;k++)weights[k]=k==shape?1.f:0.f;}
 float step(double phase,int shape,float alpha){
  if(weights[shape]==1.f)return lfoWave(phase,shape);
  float out=0;
  for(int k=0;k<5;k++){
   float target=k==shape?1.f:0.f;
   double& w=weights[k];w+=alpha*(target-w);if(std::abs(w-target)<1e-6f)w=target;
   if(w!=0)out+=float(w*lfoWave(phase,k));
  }
  return std::clamp(out,-1.f,1.f);
 }
};
inline float clip(float x){return std::tanh(x);}
inline float blep(float t,float d){
 if(t<d){float x=t/d;return x+x-x*x-1;}
 if(t>1-d){float x=(t-1)/d;return x*x+x+x+1;} return 0;
}
struct Vco{
 float phase=0,tri=0;
 float next(float d,int shape){
 d=std::clamp(d,0.0000001f,.45f);
 float p=phase,saw=2*p-1-blep(p,d);
 float width=shape==4?.7f:shape==5?.25f:.5f;
 float q=p-width;if(q<0)q+=1;
 float square=(p<width?1.f:-1.f)+blep(p,d)-blep(q,d);
 float q50=p-.5f;if(q50<0)q50+=1;
 float sq=(p<.5f?1.f:-1.f)+blep(p,d)-blep(q50,d);
 tri=std::clamp((1.f-d)*tri+4.f*d*sq,-1.2f,1.2f);
 phase+=d;if(phase>=1)phase-=1;
 switch(shape){case 0:return tri;case 1:return .5f*(tri+saw);case 2:return saw;default:return square;}
 }
};
struct Env {
 float val=0; int stage=0;
 void on(){stage=1;} void off(){if(stage)stage=4;}
 float step(float a,float d,float s,float rel){
 switch(stage){case 1:val+=(1.04f-val)*a;if(val>=1){val=1;stage=2;}break;
 case 2:val+=(s-val)*d;if(std::abs(s-val)<.0001f){val=s;stage=3;}break;
 case 3:val=s;break;case 4:val-=val*rel;if(val<.00001f){val=0;stage=0;}break;
 default:val=0;}return val;
 }
};
}
class MiniLegend final: public mpc::Plugin {
 using P=ml::P;
 static mpc::PluginInfo info(){mpc::PluginInfo p;p.name="Liberty Mini Legend";p.vendor="Liberty Music Software";p.uniqueId=MPC_FOURCC('L','M','l','g');p.version=114;p.isInstrument=true;p.numInputs=0;p.numOutputs=2;p.tailSamples=192000*5;return p;}
public:
 MiniLegend():mpc::Plugin(info()){
 using namespace ml;
 auto f=[&](const char* id,const char* name,float lo,float hi,float def,const char* unit,int decimals=1){addParam(mpc::floatParam(id,name,lo,hi,def,unit,decimals));};
 auto log=[&](const char* id,const char* name,float lo,float hi,float def,const char* unit){addParam(mpc::logParam(id,name,lo,hi,def,unit,1));};
 auto b=[&](const char* id,const char* name,bool def){addParam(mpc::boolParam(id,name,def));};
 auto range=[&](const char* id,const char* name,int def){addParam(mpc::choiceParam(id,name,{"LO","32'","16'","8'","4'","2'"},def));};
 auto wave=[&](const char* id,const char* name,int def){addParam(mpc::choiceParam(id,name,{"Triangle","Tri / Scie","Dent de scie","Carré","Impulsion large","Impulsion étroite"},def));};
 f("tune","Accord général",-100,100,0,"cents");f("glide","Glissé",0,2000,0,"ms");
 f("modmix","Mélange mod.",0,100,0,"%");b("oscmod","Mod. oscillateurs",false);b("filtermod","Mod. filtre",false);
 b("legato","Legato",true);addParam(mpc::choiceParam("priority","Priorité",{"Grave","Aiguë","Dernière"},0));
 range("r1","Octave 1",3);wave("w1","Forme 1",2);
 range("r2","Octave 2",3);wave("w2","Forme 2",2);f("t2","Accord 2",-7,7,.05f,"st",2);
 range("r3","Octave 3",2);wave("w3","Forme 3",0);f("t3","Accord 3",-7,7,-.04f,"st",2);
 b("track3","Suivi OSC 3",true);
 f("v1","OSC 1",0,10,7,"");f("v2","OSC 2",0,10,5,"");f("v3","OSC 3",0,10,4,"");
 f("noise","Bruit",0,10,0,"");f("feedback","Boucle",0,10,0,"");
 addParam(mpc::choiceParam("noisetype","Type de bruit",{"Blanc","Rose"},0));
 log("cut","Coupure",20,18000,2200,"Hz");f("res","Résonance",0,10,2,"");
 f("contour","Contour",0,10,3,"");log("fa","Attaque filtre",1,5000,8,"ms");log("fd","Déclin filtre",1,5000,300,"ms");f("fs","Maintien filtre",0,100,35,"%");
 log("aa","Attaque ampli",1,5000,5,"ms");log("ad","Déclin ampli",1,5000,200,"ms");f("as","Maintien ampli",0,100,80,"%");
 f("tracking","Suivi clavier",0,100,33,"%");b("decayon","Déclin actif",true);f("volume","Volume",-48,0,-12,"dB");
 f("drift","Dérive VCO",0,20,2,"cents");f("drive","Saturation mixeur",0,10,2,"");f("vcadrive","Saturation VCA",0,10,1,"");f("bend","Course Pitch Bend",1,12,2,"st",0);
 b("on1","OSC 1 actif",true);b("on2","OSC 2 actif",true);b("on3","OSC 3 actif",true);
 b("onnoise","Bruit actif",true);b("onfeedback","Boucle active",true);
 auto peak=mpc::floatParam("meterpeak","Crête sortie",-60,0,-60,"dBFS",1);peak.automatable=false;addParam(peak);
 auto rms=mpc::floatParam("meterrms","RMS sortie",-60,0,-60,"dBFS",1);rms.automatable=false;addParam(rms);
 for(int i=0;i<4;i++){
  const auto id=std::string("lfo")+std::to_string(i+1);
  const auto name=std::string("LFO ")+std::to_string(i+1)+" ";
  addParam(mpc::logParam((id+"rate").c_str(),(name+"Hz").c_str(),.05f,20.f,1.f,"Hz",2));
  addParam(mpc::choiceParam((id+"shape").c_str(),(name+"forme").c_str(),{"Sinus","Triangle","Dent de scie","Dent inversée","Carré"},i));
  addParam(mpc::boolParam((id+"sync").c_str(),(name+"synchro").c_str(),false));
  addParam(mpc::choiceParam((id+"div").c_str(),(name+"division").c_str(),{"1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"},2));
  addParam(mpc::boolParam((id+"retrigger").c_str(),(name+"redécl.").c_str(),false));
  addParam(mpc::floatParam((id+"depth").c_str(),(name+"prof.").c_str(),-100,100,0,"%",1));
  addParam(mpc::choiceParam((id+"dest").c_str(),(name+"dest.").c_str(),{"Hauteur","Coupure","Amplitude"},i==0?0:i==1?1:2));
 }
 for(int i=0;i<4;i++){
  auto id=std::string("lfo")+std::to_string(i+1)+"out";
  auto p=mpc::floatParam(id.c_str(),"Sortie LFO",-1,1,0,"",2);p.automatable=false;addParam(p);
 }
 for(int i=0;i<4;i++){
  const auto id=std::string("env")+std::to_string(i+1);
  const auto name=std::string("ENV ")+std::to_string(i+1)+" ";
  log((id+"a").c_str(),(name+"attaque").c_str(),1,5000,10,"ms");
  log((id+"d").c_str(),(name+"déclin").c_str(),1,5000,250,"ms");
  f((id+"s").c_str(),(name+"maintien").c_str(),0,100,60,"%");
  log((id+"r").c_str(),(name+"relâch.").c_str(),1,5000,300,"ms");
  b((id+"retrig").c_str(),(name+"redécl.").c_str(),false);
  f((id+"depth").c_str(),(name+"prof.").c_str(),-100,100,0,"%");
  addParam(mpc::choiceParam((id+"dest").c_str(),(name+"dest.").c_str(),{"Hauteur","Coupure","Amplitude"},i%3));
 }
 for(int i=0;i<4;i++){
  auto id=std::string("env")+std::to_string(i+1)+"out";
  auto p=mpc::floatParam(id.c_str(),"Sortie ENV",0,1,0,"",3);p.automatable=false;addParam(p);
 }
 for(int i=0;i<16;i++){
  const auto id=std::string("matrix")+std::to_string(i+1);
  const auto name=std::string("M")+std::to_string(i+1)+" ";
  b((id+"on").c_str(),(name+"actif").c_str(),false);
  addParam(mpc::choiceParam((id+"src").c_str(),(name+"source").c_str(),{"LFO 1","LFO 2","LFO 3","LFO 4","ENV 1","ENV 2","ENV 3","ENV 4","Modulation","Vélocité","Pitch Bend","Pression"},i%8));
  addParam(mpc::choiceParam((id+"dst").c_str(),(name+"cible").c_str(),{"Hauteur","Coupure","Amplitude","Résonance","Sat. mixeur"},i%5));
  f((id+"depth").c_str(),(name+"intensité").c_str(),-100,100,0,"%");
 }
 for(int i=0;i<4;i++){const auto id=std::string("lfo")+std::to_string(i+1)+"lock";b(id.c_str(),"Phase transport",false);}
 for(int i=0;i<16;i++){const auto id=std::string("matrix")+std::to_string(i+1)+"out";auto p=mpc::floatParam(id.c_str(),"Sortie route",-100,100,0,"%",1);p.automatable=false;addParam(p);}
 b("arpon","Arpégiateur",false);
 addParam(mpc::choiceParam("arpmode","Mode arp.",{"Montant","Descendant","Alterné","Aléatoire","Ordre joué"},0));
 addParam(mpc::choiceParam("arpdiv","Division arp.",{"1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"},4));
 addParam(mpc::intParam("arplen","Longueur",1,32,16,"pas"));
 addParam(mpc::intParam("arpoct","Octaves",1,4,1));
 f("arpgate","Gate",5,100,60,"%");f("arpswing","Swing",0,75,0,"%");
 b("arphold","Maintien",false);f("arptempo","Tempo libre",30,300,120,"BPM",0);b("arphost","Synchro hôte",true);
 for(int i=0;i<32;i++){
  const auto id=std::string("arpstep")+std::to_string(i+1);
  b((id+"on").c_str(),"Pas actif",true);
  addParam(mpc::intParam((id+"pitch").c_str(),"Transposition",-24,24,0,"st"));
  addParam(mpc::intParam((id+"vel").c_str(),"Vélocité",1,127,100));
  b((id+"accent").c_str(),"Accent",false);b((id+"glide").c_str(),"Glissé pas",false);
 }
 auto stepRead=mpc::intParam("arpcurrent","Pas joué",0,32,0);stepRead.automatable=false;addParam(stepRead);
 auto noteRead=mpc::intParam("arpnote","Note jouée",0,128,0);noteRead.automatable=false;addParam(noteRead);
 addParam(mpc::choiceParam("arpcategory","Catégorie motif",{"Personnalisé","Classique","Funk","Acid","Disco","Jazz","Séquences","Basses","Ciné","Progressif","Expérimental"},0));
 addParam(mpc::choiceParam("arpvariation","Variation",{"01","02","03","04","05","06","07","08","09","10"},0));
 for(int i=0;i<32;i++){const auto id=std::string("arpmarker")+std::to_string(i+1);auto p=mpc::choiceParam(id.c_str(),"Pas actif",{" ","●"},0);p.automatable=false;addParam(p);}
 for(int i=0;i<32;i++){const auto id=std::string("arphold")+std::to_string(i+1);f(id.c_str(),"Tenue du pas",5,100,100,"%");}
 addParam(mpc::intParam("arproot","Fondamentale",0,128,0));
 std::vector<std::string> selections;for(int i=1;i<=16;i++)selections.push_back((i<10?"0":"")+std::to_string(i));
 auto selected=mpc::choiceParam("arpselected","Pas sélectionné",selections,0);selected.automatable=false;addParam(selected);
 auto copy=mpc::boolParam("arpcopy","Copier motif",false);copy.automatable=false;addParam(copy);
 std::vector<float> p={0,0,0,0,0,1,0,3,2,3,2,.05f,2,0,-.04f,1,7,5,4,0,0,0,2200,2,3,8,300,35,5,200,80,33,1,-12,2,2,1,2,1,1,1,1,1,-60,-60};
 for(int i=0;i<4;i++)p.insert(p.end(),{1.f,float(i),0.f,2.f,0.f,0.f,float(i==0?0:i==1?1:2)});
 p.insert(p.end(),4,0.f);
 for(int i=0;i<4;i++)p.insert(p.end(),{10.f,250.f,60.f,300.f,0.f,0.f,float(i%3)});
 p.insert(p.end(),4,0.f);
 for(int i=0;i<16;i++)p.insert(p.end(),{0.f,float(i%8),float(i%5),0.f});
 p.insert(p.end(),20,0.f);
 p.insert(p.end(),{0.f,0.f,4.f,16.f,1.f,60.f,0.f,0.f,120.f,1.f});
 for(int i=0;i<32;i++)p.insert(p.end(),{1.f,0.f,100.f,0.f,0.f});
 p.insert(p.end(),2,0.f);
 p.insert(p.end(),34,0.f);
 p.insert(p.end(),32,100.f);p.insert(p.end(),3,0.f);
 addProgram("Init",p);
 p[Cut]=420;p[Contour]=5;p[FD]=160;p[FS]=5;p[AS]=70;p[R3]=1;p[Drive]=4;addProgram("01 Basement Current",p);
 p[Cut]=2800;p[Contour]=2;p[Glide]=90;p[R3]=3;p[T2]=.12f;p[T3]=-.08f;p[Res]=3;p[AS]=95;addProgram("02 Walnut Lead",p);
 p[Cut]=800;p[Res]=6;p[Contour]=7;p[FD]=240;p[W1]=3;p[W2]=4;p[Feedback]=2;p[Glide]=0;addProgram("03 Copper Funk",p);
 }
 void prepare(double rate,int)override{sr=std::clamp(rate,8000.,192000.);reset();}
 void reset()override{held={};ages={};clock=0;note=-1;key=-1;bend=wheel=0;pitch=target=60;osc={};filter={};ae={};fe={};pink=last=lastOsc=0;driftPhase=0;hist={};rng=1234567;for(int j=0;j<5;j++)sourceGate[j]=getBool(ml::On1+j)?1.f:0.f;meterPeak=-60;meterPower=0;set(ml::PeakMeter,-60);set(ml::RmsMeter,-60);lfoPhase={};lfoOut={};for(int i=0;i<4;i++){lfoAmount[i]=get(ml::lfoParam(i,ml::Depth))*.01f;set(ml::LfoReadBase+i,0);lfoRoute[i].reset(getInt(ml::lfoParam(i,ml::Destination)));waveMorph[i].reset(getInt(ml::lfoParam(i,ml::Shape)));envRoute[i].reset(getInt(ml::adsrParam(i,ml::EnvDest)));extraEnv[i]={};envAmount[i]=get(ml::adsrParam(i,ml::EnvDepth))*.01f;set(ml::AdsrReadBase+i,0);}heldCount=0;matrix={};velocities={};matrixVelocity=matrixBend=matrixPressure=0;for(int j=0;j<16;j++)set(ml::MatrixReadBase+j,0);arp={};set(ml::ArpReadBase,0);set(ml::ArpReadBase+1,0);for(int j=0;j<32;j++)set(ml::ArpMarkerBase+j,0);}
 void process(mpc::ProcessContext& ctx)override{
 using namespace ml; const float fs=float(sr*2);
 auto coef=[&](float ms){return 1.f-std::exp(-4.6f/(fs*.001f*std::max(ms,1.f)));};
 float a=coef(get(AA)),d=coef(get(AD)),fa=coef(get(FA)),fd=coef(get(FD)),as=get(AS)*.01f,ss=get(FS)*.01f;
 bool decay=getBool(DecayOn);float ar=decay?d:coef(3),fr=decay?fd:coef(3);
 float glide= get(Glide)>0?1-std::exp(-1.f/(fs*get(Glide)*.001f)):1;
 float volume=std::pow(10.f,get(Volume)*.05f)*.65f;
 float drive=1+get(Drive)*.25f,vca=1+get(VcaDrive)*.2f;
 float cutoff=get(Cut),res=get(Res)*.38f,cont=get(Contour)*.42f,tracking=get(Tracking)*.01f;
 float mix=get(ModMix)*.01f,drift=get(Drift)*.01f,gl=get(Feedback)*.09f;
 float v[3]={get(V1)*.1f,get(V2)*.1f,get(V3)*.1f};
 int ranges[3]={getInt(R1),getInt(R2),getInt(R3)},waves[3]={getInt(W1),getInt(W2),getInt(W3)};
 float tuning[3]={0,get(T2),get(T3)},master=get(Tune)*.01f,noiseGain=get(Noise)*.1f;
 bool track3=getBool(Track3),om=getBool(OscMod),fm=getBool(FilterMod),legato=getBool(Legato),rose=getInt(NoiseType)==1;
 float gateTarget[5];for(int j=0;j<5;j++)gateTarget[j]=getBool(On1+j)?1.f:0.f;
 const float gateStep=1.f/(fs*.005f);
 struct Config{double increment;int shape,dest;bool retrig;float amount;bool locked;double phaseStart;};
 Config lc[4];
 const double bpm=ctx.transport.tempoValid&&std::isfinite(ctx.transport.bpm)?ctx.transport.bpm:120.;
 for(int j=0;j<4;j++){
  const bool sync=getBool(lfoParam(j,Sync));const int div=getInt(lfoParam(j,Division));
  const bool lock=sync&&getBool(PhaseLockBase+j)&&ctx.transport.playing&&ctx.transport.ppqValid&&ctx.transport.tempoValid&&std::isfinite(ctx.transport.ppqPos)&&std::isfinite(ctx.transport.bpm)&&ctx.transport.bpm>0;
  const double inc=lock?ctx.transport.bpm/60./divisionBeats(div)/sr:lfoRate(get(lfoParam(j,Rate)),sync,div,bpm)/sr;
  lc[j]={inc,getInt(lfoParam(j,Shape)),getInt(lfoParam(j,Destination)),getBool(lfoParam(j,Retrigger)),get(lfoParam(j,Depth))*.01f,lock,lock?wrapPhase(ctx.transport.ppqPos/divisionBeats(div)):0.};
 }
 struct EnvConfig{float a,d,s,r,amount;int dest;bool retrig;};
 EnvConfig ec[4];
 for(int j=0;j<4;j++)ec[j]={get(adsrParam(j,Attack)),get(adsrParam(j,Decay)),get(adsrParam(j,Sustain))*.01f,get(adsrParam(j,Release)),get(adsrParam(j,EnvDepth))*.01f,getInt(adsrParam(j,EnvDest)),getBool(adsrParam(j,EnvRetrig))};
 const float routeAlpha=float(-std::expm1(-1./(sr*.01)));
 const float amountStep=1.f/float(sr*.01);
 struct MatrixConfig{int slot,src,dest;float depth;};
 MatrixConfig active[16];int activeCount=0;
 for(int j=0;j<16;j++){
  float depth=getBool(matrixParam(j,MatrixOn))?get(matrixParam(j,MatrixDepth))*.01f:0.f;
  if(depth!=0||matrix[j].tail())active[activeCount++]={j,std::clamp(getInt(matrixParam(j,MatrixSource)),0,matrixSources-1),std::clamp(getInt(matrixParam(j,MatrixDest)),0,matrixDests-1),depth};
 }
 const bool arpOn=getBool(ArpOn),arpHold=getBool(ArpHold),arpHost=getBool(ArpHost);
 const bool arpLocked=arpOn&&arpHost&&ctx.transport.playing&&ctx.transport.ppqValid&&ctx.transport.tempoValid&&std::isfinite(ctx.transport.ppqPos)&&std::abs(ctx.transport.ppqPos)<1e10&&std::isfinite(ctx.transport.bpm)&&ctx.transport.bpm>0;
 const bool arpStopped=arpHost&&ctx.transport.valid&&!ctx.transport.playing;
 const double arpBpm=arpLocked?std::clamp(ctx.transport.bpm,1.,1000.):get(ArpTempo);
 const double arpInc=arpBpm/(60.*sr),arpDiv=divisionBeats(getInt(ArpDiv)),swing=get(ArpSwing)*.01;
 const int arpLength=std::clamp(getInt(ArpLength),1,32),arpMode=getInt(ArpMode),arpOct=getInt(ArpOct);
 // Explicit import, processed on the next audio block. No host callbacks.
 int category=std::clamp(getInt(ArpCategory),0,10);
 const int variation=std::clamp(getInt(ArpVariation),0,9),divisionIndex=getInt(ArpDiv),root=getInt(ArpRoot);
 if(getBool(ArpCopy)){
  if(category){
   for(int j=0;j<32;j++){
    const auto st=factoryStep(category-1,variation,j);
    set(stepParam(j,StepOn),st.on?1:0);set(stepParam(j,StepTranspose),st.transpose);
    set(stepParam(j,StepVelocity),st.velocity);set(stepParam(j,StepAccent),st.accent?1:0);
    set(stepParam(j,StepGlide),st.glide?1:0);set(ArpHoldBase+j,st.hold*100.f);
   }
   set(ArpCategory,0);category=0;
  }
  set(ArpCopy,0);
 }
 const double gate=get(ArpGate)*.01;
 const float stepGlide=1-std::exp(-1.f/(fs*std::max(80.f,get(Glide))*.001f));
 ArpStep pattern[32]{};
 if(arpOn)for(int j=0;j<32;j++)pattern[j]=category?factoryStep(category-1,variation,j):ArpStep{getBool(stepParam(j,StepOn)),getInt(stepParam(j,StepTranspose)),getInt(stepParam(j,StepVelocity)),getBool(stepParam(j,StepAccent)),getBool(stepParam(j,StepGlide)),get(ArpHoldBase+j)*.01f};
 auto dispatch=[&](const mpc::MidiEvent& e){
  if(e.isNoteOn())for(int j=0;j<4;j++)if(lc[j].retrig&&!lc[j].locked)lfoPhase[j]=0.;
  if(e.isNoteOn()){
   velocities[e.channel()][e.note()]=uint8_t(e.velocity());
   bool fresh=heldCount==0;
   if(!held[e.channel()][e.note()])++heldCount;
   for(int j=0;j<4;j++)if(fresh||ec[j].retrig||!legato)extraEnv[j].on();
  }else if(e.isNoteOff()){
   if(held[e.channel()][e.note()]&&heldCount>0)--heldCount;
   if(heldCount==0)for(auto& env:extraEnv)env.off();
  }else if(e.isAllNotesOff()){heldCount=0;for(auto& env:extraEnv)env.off();}
  midi(e,legato);
  if(key>=0)matrixVelocity=velocities[key/128][key%128]/127.f;
  if(e.isPitchBend())matrixBend=e.pitchBend()/8192.f;
  if(e.isAftertouch())matrixPressure=e.data[1]/127.f;
 };
 auto releaseArp=[&](){if(arp.generated>=0){dispatch(mpc::MidiEvent::noteOff(0,arp.generated));arp.generated=-1;}};
 if(arpOn!=arp.wasOn){
  dispatch(mpc::MidiEvent::cc(0,123,0));arp={};arp.wasOn=arpOn;
 }
 if(arpOn){
  if(arpHold!=arp.wasHold){arp.rebuild(arpHold);arp.wasHold=arpHold;}
  const bool configChange=category!=arp.previousCategory||variation!=arp.previousVariation||arpMode!=arp.previousMode||arpLength!=arp.previousLength||arpOct!=arp.previousOct||divisionIndex!=arp.previousDiv||swing!=arp.previousSwing||root!=arp.previousRoot;
  const bool seek=arpLocked&&(!arp.wasLocked||std::abs(ctx.transport.ppqPos-arp.previousEnd)>std::max(arpInc*2,1e-6));
  if(!arpLocked&&arp.wasLocked)arp.beats=arp.previousEnd;
  if(configChange||seek||arpLocked!=arp.wasLocked||arpStopped!=arp.wasStopped){
   releaseArp();arp.lastStep=-9223372036854775807LL;arp.glide=false;arp.previousSounded=false;
  }
  arp.previousCategory=category;arp.previousVariation=variation;arp.previousMode=arpMode;arp.previousLength=arpLength;arp.previousOct=arpOct;arp.previousDiv=divisionIndex;arp.previousSwing=swing;arp.previousRoot=root;arp.wasStopped=arpStopped;
  arp.wasLocked=arpLocked;
  if(arpLocked)arp.previousEnd=ctx.transport.ppqPos+ctx.numFrames*arpInc;
 }
 float blockPeak=0;double sumSquares=0;
 int event=0;
 for(int i=0;i<ctx.numFrames;i++){
 while(event<ctx.numMidiEvents&&ctx.midi[event].sampleOffset<=i){
  const auto& e=ctx.midi[event++];
  if(arpOn&&(e.isNoteOn()||e.isNoteOff()||e.isAllNotesOff())){
   if(e.isAllNotesOff()){releaseArp();dispatch(e);}
   arp.input(e,arpHold);
  }else dispatch(e);
 }
 if(arpOn){
  if(arp.count==0||arpStopped){releaseArp();arp.step=-1;arp.previousSounded=false;arp.lastStep=-9223372036854775807LL;}
  else{
   double pos=arpLocked?ctx.transport.ppqPos+i*arpInc:arp.beats;
   auto loc=arpPosition(pos,arpDiv,swing);
   if(loc.index!=arp.lastStep){
    bool had=arp.previousSounded;float from=pitch;arp.previousSounded=false;
    releaseArp();arp.lastStep=loc.index;
    arp.step=int((loc.index%arpLength+arpLength)%arpLength);
    const auto& st=pattern[arp.step];
    arp.glide=st.glide&&had;
    if(st.on&&loc.fraction<gate*st.hold){
     int n=arp.choose(loc.index,arpMode,arpOct);
     if(n>=0){
      int velocity=st.velocity;
      arp.generated=std::clamp(n+st.transpose+(root?root-1-int(arp.notes[0]):0),0,127);
      arp.previousSounded=true;
      dispatch(mpc::MidiEvent::noteOn(0,arp.generated,velocity));
      if(arp.glide)pitch=from;
      arp.gain=float(velocity)/100.f*(st.accent?1.25f:1.f);
     }
    }
   }
   if(arp.step>=0&&loc.fraction>=gate*pattern[arp.step].hold)releaseArp();
   if(!arpLocked)arp.beats+=arpInc;
  }
 }
 // Independent LFOs run at the output sample rate, not at twice the rate.
 float modulation[matrixDests]={};
 for(int j=0;j<4;j++){
  const auto& cfg=lc[j];
  lfoAmount[j]+=std::clamp(cfg.amount-lfoAmount[j],-amountStep,amountStep);
  if(cfg.locked)lfoPhase[j]=wrapPhase(cfg.phaseStart+i*cfg.increment);
  lfoOut[j]=waveMorph[j].step(lfoPhase[j],std::clamp(cfg.shape,0,4),routeAlpha);
  lfoRoute[j].add(modulation,std::clamp(cfg.dest,0,2),lfoOut[j]*lfoAmount[j],routeAlpha);
  lfoPhase[j]+=cfg.increment;if(lfoPhase[j]>=1.)lfoPhase[j]-=1.;
 }
 for(int j=0;j<4;j++){
  const auto& cfg=ec[j];
  envAmount[j]+=std::clamp(cfg.amount-envAmount[j],-amountStep,amountStep);
  const float value=extraEnv[j].step(sr,cfg.a,cfg.d,cfg.s,cfg.r);
  envRoute[j].add(modulation,std::clamp(cfg.dest,0,2),value*envAmount[j],routeAlpha);
 }
 if(activeCount){
  float sources[matrixSources]={lfoOut[0],lfoOut[1],lfoOut[2],lfoOut[3],extraEnv[0].value,extraEnv[1].value,extraEnv[2].value,extraEnv[3].value,wheel,matrixVelocity,matrixBend,matrixPressure};
  for(int j=0;j<activeCount;j++){const auto& cfg=active[j];matrix[cfg.slot].add(modulation,cfg.dest,sources[cfg.src],cfg.depth,cfg.src,routeAlpha);}
 }
 const float effectiveRes=modulation[3]==0?res:std::clamp(res+std::clamp(modulation[3],-2.f,2.f)*1.9f,0.f,3.8f);
 const float effectiveDrive=modulation[4]==0?drive:std::clamp(drive+std::clamp(modulation[4],-2.f,2.f)*1.25f,1.f,3.5f);
 const float pitchMod=std::clamp(modulation[0],-2.f,2.f)*2.f;
 const float cutoffMod=std::clamp(modulation[1],-2.f,2.f)*2.f;
 const float ampMod=std::clamp(1.f+modulation[2]*.5f,0.f,2.f);
 float output=0;
 for(int sub=0;sub<2;sub++){
 for(int j=0;j<5;j++){float delta=gateTarget[j]-sourceGate[j];sourceGate[j]+=std::clamp(delta,-gateStep,gateStep);}
 pitch+=(target-pitch)*(arpOn&&arp.glide?stepGlide:glide);
 float env=ae.step(a,d,as,ar),fenv=fe.step(fa,fd,ss,fr);
 rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
 float white=float(double(rng)/4294967295.0*2.0-1.0);
 pink+=.035f*(white-pink);float noise=rose?std::clamp(pink*3.f,-1.f,1.f):white;
 driftPhase+=.37f/fs;if(driftPhase>=1)driftPhase-=1;
 float m=wheel*((1-mix)*lastOsc+mix*noise);
 float x=0;
 for(int j=0;j<3;j++){
 float nt=(j==2&&!track3)?60.f:pitch+bend;
 if(om&&j!=2)nt+=m*3;
 if(pitchMod!=0)nt+=pitchMod;
 float wobble=drift*std::sin(2*pi*(driftPhase*(j+1)+.27f*j));
 float freq=ranges[j]==0? .7f*std::exp2((nt-60+tuning[j])/12.f):440.f*std::exp2((nt-69+master+tuning[j]+12*(ranges[j]-3)+wobble)/12.f);
 float z=osc[j].next(freq/fs,waves[j]);if(j==2)lastOsc=z;x+=z*v[j]*sourceGate[j];
 }
 x=clip(effectiveDrive*(x+noiseGain*noise*sourceGate[3]+gl*last*sourceGate[4])*.45f);
 float hz=std::clamp(cutoff*std::exp2(cont*fenv+tracking*(pitch-60)/12.f+(fm?m*3.f:0)+cutoffMod),20.f,fs*.18f);
 float g=1-std::exp(-2*pi*hz/fs);
 float stage=clip(x-effectiveRes*filter[3]);
 for(auto& st:filter){st+=g*(clip(stage)-clip(st));stage=st;}
 last=clip(stage*env*vca)*volume;
 if(ampMod!=1.f)last*=ampMod;
 // Seven-tap halfband-like FIR; fixed short decimator, not final oversampling certification.
 for(int k=6;k>0;--k)hist[k]=hist[k-1];hist[0]=last;
 output=(-.0456359f*(hist[0]+hist[6])+.2956359f*(hist[2]+hist[4])+.5f*hist[3]);
 }
 if(arpOn)output*=arp.gain;
 output=std::clamp(output,-1.f,1.f);
 for(int ch=0;ch<ctx.numOutputs;ch++)ctx.outputs[ch][i]=output;
 if(ctx.numOutputs>0){blockPeak=std::max(blockPeak,std::abs(output));sumSquares+=double(output)*output;}
 }
 // Telemetry only: no host callbacks, locks, allocations or modification of output.
 if(ctx.numFrames>0){
  const float dt=float(ctx.numFrames/sr);
  float db=20.f*std::log10(std::max(.001f,blockPeak));
  meterPeak=std::clamp(std::max(db,meterPeak-24.f*dt),-60.f,0.f);
  const double alpha=-std::expm1(-double(dt)/.1);
  meterPower+=alpha*(sumSquares/ctx.numFrames-meterPower);
  set(PeakMeter,meterPeak);set(RmsMeter,float(std::clamp(10.*std::log10(std::max(1e-6,meterPower)),-60.,0.)));
  for(int j=0;j<4;j++){set(LfoReadBase+j,lfoOut[j]);set(AdsrReadBase+j,extraEnv[j].value);}
  for(int j=0;j<16;j++)set(MatrixReadBase+j,matrix[j].tail()?matrix[j].value*100.f:0.f);
  const int visibleStep=arpOn?arp.step+1:0;
  if(getInt(ArpReadBase)!=visibleStep){set(ArpReadBase,visibleStep);for(int j=0;j<32;j++)set(ArpMarkerBase+j,visibleStep==j+1?1:0);}
  set(ArpReadBase+1,arpOn?arp.generated+1:0);
 }
 }
private:
 ml::ArpState arp{};
 std::array<ml::MatrixRoute,16> matrix{};
 std::array<std::array<uint8_t,128>,16> velocities{};float matrixVelocity=0,matrixBend=0,matrixPressure=0;
 std::array<ml::ModEnvelope,4> extraEnv{};std::array<ml::Route,4> lfoRoute{},envRoute{};std::array<float,4> envAmount{};int heldCount=0;
 std::array<ml::WaveMorph,4> waveMorph{};
 std::array<double,4> lfoPhase{};std::array<float,4> lfoOut{},lfoAmount{};
 float meterPeak=-60;double meterPower=0;
 std::array<float,5> sourceGate{1,1,1,1,1};
 double sr=48000;std::array<ml::Vco,3> osc{};std::array<float,4> filter{};std::array<float,7> hist{};
 std::array<std::array<bool,128>,16> held{};std::array<std::array<uint32_t,128>,16> ages{};uint32_t clock=0,rng=1234567;
 int note=-1,key=-1;float pitch=60,target=60,bend=0,wheel=0,pink=0,last=0,lastOsc=0,driftPhase=0;ml::Env ae{},fe{};
 void select(bool legato){
 using namespace ml;
 int chosen=-1,nn=-1;uint32_t newest=0;int mode=getInt(Priority);
 for(int ch=0;ch<16;ch++)for(int n=0;n<128;n++)if(held[ch][n]){
 if(chosen<0||(mode==0&&n<nn)||(mode==1&&n>nn)||(mode==2&&ages[ch][n]>newest)){chosen=ch*128+n;nn=n;newest=ages[ch][n];}}
 if(chosen<0){if(key>=0){ae.off();fe.off();}key=-1;note=-1;return;}
 if(chosen!=key){bool fresh=key<0;if(fresh)pitch=float(nn);target=float(nn);if(fresh||!legato){ae.on();fe.on();}key=chosen;note=nn;}
 }
 void midi(const mpc::MidiEvent& e,bool legato){
 using namespace ml;
 if(e.isNoteOn()){held[e.channel()][e.note()]=true;ages[e.channel()][e.note()]=++clock;select(legato);}
 else if(e.isNoteOff()){held[e.channel()][e.note()]=false;select(legato);}
 else if(e.isAllNotesOff()){held={};key=-1;note=-1;ae.off();fe.off();}
 else if(e.isPitchBend())bend=e.pitchBend()*get(BendRange)/8192.f;
 else if(e.isController()&&e.controller()==1)wheel=e.controllerValue()/127.f;
 }
};
#ifndef MINI_LEGEND_TEST
MPC_PLUGIN_ENTRY(MiniLegend)
#endif
