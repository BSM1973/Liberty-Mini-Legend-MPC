#include "mpc_plugin.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#if !defined(ML_CALIBRATION_PASS) && __has_include("preset_levels.generated.h")
#include "preset_levels.generated.h"
#define ML_CALIBRATED_PRESETS 1
#endif

namespace ml {
enum P { Tune, Glide, ModMix, OscMod, FilterMod, Legato, Priority,
 R1,W1,R2,W2,T2,R3,W3,T3,Track3,
 V1,V2,V3,Noise,Feedback,NoiseType,
 Cut,Res,Contour,FA,FD,FS,AA,AD,AS,Tracking,DecayOn,Volume,
 Drift,Drive,VcaDrive,BendRange, On1,On2,On3,OnNoise,OnFeedback, PeakMeter,RmsMeter, LfoBase, LfoReadBase=LfoBase+28, AdsrBase=LfoReadBase+4, AdsrReadBase=AdsrBase+28, MatrixBase=AdsrReadBase+4, PhaseLockBase=MatrixBase+64, MatrixReadBase=PhaseLockBase+4, ArpBase=MatrixReadBase+16, ArpSteps=ArpBase+10, ArpReadBase=ArpSteps+160, ArpCategory=ArpReadBase+2, ArpVariation, ArpMarkerBase, ArpHoldBase=ArpMarkerBase+32, ArpRoot=ArpHoldBase+32, ArpSelected, ArpCopy, FxBypass, FxOrder, ChOn,ChRate,ChDepth,ChDelay,ChWidth,ChMix, EcOn,EcTime,EcFeedback,EcSat,EcWow,EcFlutter,EcSync,EcMix, PhOn,PhStages,PhRate,PhDepth,PhFeedback,PhMix, FlOn,FlRate,FlDepth,FlFeedback,FlDelay,FlMix, SatOn,SatDrive,SatTone,SatOutput,SatMix, EqOn,EqLow,EqMid,EqHigh,EqLowFreq,EqHighFreq,EqMix, CoOn,CoThreshold,CoRatio,CoAttack,CoRelease,CoMakeup,CoMix, LiOn,LiCeiling,LiRelease,LiInput,LiMix, PresetCurrent, PresetCategory, PresetPage, PresetRow, PresetLoad, PresetFavorite, PresetInit, PresetAB, FavoriteBase, PresetNames=FavoriteBase+13, PresetStars=PresetNames+8, PresetMatches=PresetStars+8, PresetPages, VcoEngine, VcoBehaviour, VcoCharacter, FilterEngine, LadderCompensation, LadderSaturation, MixerEngine, MixerCalibration, FeedbackEngine, NoiseEngine, ContourEngine, ContourCurve, VcaEngine, NoteEngine, OutputTrim, Tolerance1, Tolerance2, Tolerance3, AnalogAge, CircuitProfile, HeatDepth, WanderDepth, ArpRandomRepeatable, ArpPreciseClock, ArpLinkedGlide, ArpSyncPattern, ArpChordHold, Count };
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
 double beats=0,previousEnd=0,beatError=0;
 bool previousPreciseClock=false,previousLinkedGlide=false,previousSyncPattern=false,previousChordHold=false;
 std::array<ArpStep,32> activePattern{};
 int activeCategory=-1,activeVariation=-1;
 bool pendingPattern=false;
 void advance(double inc,bool precise){if(!precise){beats+=inc;beatError=0;return;}const double y=inc-beatError,next=beats+y;beatError=(next-beats)-y;beats=next;}
 bool wasOn=false,wasLocked=false,wasHold=false,wasStopped=false;
 int previousCategory=-1,previousVariation=-1,previousMode=-1,previousLength=-1,previousOct=-1,previousDiv=-1,previousRoot=-1;
 double previousSwing=-1;
 float gain=1,gainTarget=1;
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
 void input(const mpc::MidiEvent& e,bool hold,bool chordHold=false){
  if(e.isAllNotesOff()){keys={};count=physical=0;lastStep=-9223372036854775807LL;return;}
  if(!e.isNoteOn()&&!e.isNoteOff())return;
  auto& v=keys[e.channel()][e.note()];
  if(e.isNoteOn()){
   if(physical==0){
    if(!(hold&&chordHold&&count>0)){beats=0;beatError=0;lastStep=-9223372036854775807LL;}
    if(hold&&chordHold)count=0;
   }
   if(v==0)++physical;
   v=uint8_t(e.velocity());order[e.note()]=++serial;
  }else if(v){v=0;--physical;}
  if(hold&&chordHold){
   // Preserve the union of notes until the next chord begins.
   if(e.isNoteOn()){
    const int n=e.note();int index=0;
    while(index<count&&notes[index]<n)++index;
    if(index==count||notes[index]!=n){
     for(int k=count;k>index;k--)notes[k]=notes[k-1];
     notes[index]=uint8_t(n);played[count++]=uint8_t(n);
    }
    vel[n]=uint8_t(e.velocity());
   }
  }else rebuild(hold);
 }
 static uint64_t randomForStep(int64_t index){
  // Stateless SplitMix64 finalizer: stable across seeks, architectures and blocks.
  uint64_t x=uint64_t(index)+UINT64_C(0x9e3779b97f4a7c15)+1981;
  x=(x^(x>>30))*UINT64_C(0xbf58476d1ce4e5b9);
  x=(x^(x>>27))*UINT64_C(0x94d049bb133111eb);
  return x^(x>>31);
 }
 int choose(int64_t index,int mode,int octaves,bool repeatable=false){
  const int total=count*octaves;if(total<1)return -1;
  int p=int((index%total+total)%total);
  if(mode==1)p=total-1-p;
  else if(mode==2&&total>1){int period=2*total-2;p=int((index%period+period)%period);if(p>=total)p=period-p;}
  else if(mode==3){if(repeatable)p=int(randomForStep(index)%uint64_t(total));else{random^=random<<13;random^=random>>17;random^=random<<5;p=int(random%uint32_t(total));}}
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
// Snap only floating-point roundoff close to a rhythmic boundary, never a
// substantial fraction of a sample. Negative PPQ uses floor, not truncation.
inline ArpPosition arpPositionPrecise(double beats,double division,double swing,double increment){
 const double unit=beats/division;
 double pair=std::floor(unit*.5);
 double within=std::fma(-2.,pair,unit);
 const double first=1.+swing;
 const double eps=std::min(std::abs(increment/division)*.125,8.*2.2204460492503131e-16*std::max(1.,std::abs(unit)));
 if(2.-within<=eps){++pair;within=0.;}
 else if(within<=eps)within=0.;
 if(std::abs(within-first)<=eps)within=first;
 if(within<first)return {int64_t(pair)*2,std::clamp(within/first,0.,1.)};
 return {int64_t(pair)*2+1,std::clamp((within-first)/(1.-swing),0.,1.)};
}
constexpr float pi=3.14159265358979323846f;
struct Stereo {float l,r;};
inline float mixWet(float dry,float wet,float mix){return mix==0?dry:mix==1?wet:dry+(wet-dry)*mix;}
struct DelayLine {
 std::vector<float> data;
 size_t head=0,valid=0;
 void prepare(size_t size){data.assign(size,0.f);clear();}
 void clear(){head=valid=0;}
 float read(float delay)const{
  if(data.size()<3)return 0;
  delay=std::clamp(delay,1.f,float(data.size()-2));
  size_t d=size_t(delay);float frac=delay-float(d);
  // k is bounded by size-1, so a single wrap is sufficient.
  auto at=[&](size_t k){return k>valid?0.f:data[head>=k?head-k:data.size()-(k-head)];};
  const float a=at(d),b=at(d+1);
  return a+(b-a)*frac;
 }
 void push(float x){if(data.empty())return;data[head]=x;if(++head==data.size())head=0;valid=std::min(valid+1,data.size()-1);}
};
// First-order antiderivative antialiasing of tanh. Driven signal is the integration variable.
struct Saturator {
 double previous=0,primitive=0;bool valid=false;
 static double integral(double x){double a=std::abs(x);return a+std::log1p(std::exp(-2*a))-.6931471805599453094;}
 void clear(){previous=primitive=0;valid=false;}
 float step(float x){
  const double v=x, next=integral(v), delta=v-previous;
  const double y=!valid?std::tanh(v):std::abs(delta)<1e-5?std::tanh((v+previous)*.5):(next-primitive)/delta;
  previous=v;primitive=next;valid=true;
  return float(std::clamp(y,-1.,1.));
 }
};
struct FxModule {
 DelayLine lines[2];
 std::array<std::array<float,8>,2> z{};
 float feedback[2]={},tone[2]={};
 double phase=0,fastPhase=0;
 bool active=false;
 float wetGain=0,inputGain=0,envelope=0,dynamicsGain=1;
 Saturator saturator[2];
 void clear(){for(auto& l:lines)l.clear();z={};feedback[0]=feedback[1]=tone[0]=tone[1]=0;phase=fastPhase=0;active=false;wetGain=inputGain=envelope=0;dynamicsGain=1;for(auto& a:saturator)a.clear();}
 void prepare(size_t size){for(auto& l:lines)l.prepare(size);clear();}
};
struct FxConfig {
 bool on=false;float rate=0,depth=0,delay=0,width=0,mix=0,feedback=0,sat=0,wow=0,flutter=0;int stages=6;
 float drive=1,tone=0,output=1,lowGain=1,midGain=1,highGain=1,lowCoeff=0,highCoeff=0,threshold=1,ratio=1,attackCoeff=1,releaseCoeff=1,makeup=1,ceiling=1;
};
inline float approach(float value,float target,float step){return value+std::clamp(target-value,-step,step);}
struct Effects {
 FxModule mod[8];double sr=48000;float globalGain=0,routeGain=1;
 int currentOrder=-1;
 FxConfig smooth[8]{};bool initialized[8]={};
 float saturationDriveCache=-1.f,saturationNormCache=1.f;
 float dynamicsRatioCache=-1.f,dynamicsExponentCache=0.f;
 float compressorExponent(float ratio){if(ratio!=dynamicsRatioCache){dynamicsRatioCache=ratio;dynamicsExponentCache=1.f-1.f/ratio;}return dynamicsExponentCache;}
 float saturationNorm(float drive){if(drive!=saturationDriveCache){saturationDriveCache=drive;saturationNormCache=std::tanh(drive);}return saturationNormCache;}
 static void slew(float& x,float y,float a){
  if(x==y)return;const float epsilon=std::max(1e-7f,std::abs(y)*1e-5f);
  x+=a*(y-x);if(std::abs(x-y)<=epsilon)x=y;
 }
 const FxConfig& update(int id,const FxConfig& target){
  auto& v=smooth[id];
  if(!initialized[id]){v=target;initialized[id]=true;return v;}
  v.on=target.on;v.mix=target.mix;
  const float a=1.f/float(sr*.02);
  auto s=[&](float FxConfig::* p){slew(v.*p,target.*p,a);};
  if(id<4){s(&FxConfig::rate);s(&FxConfig::depth);s(&FxConfig::delay);s(&FxConfig::width);s(&FxConfig::feedback);s(&FxConfig::sat);s(&FxConfig::wow);s(&FxConfig::flutter);}
  else if(id==4){s(&FxConfig::drive);s(&FxConfig::tone);s(&FxConfig::output);}
  else if(id==5){s(&FxConfig::lowGain);s(&FxConfig::midGain);s(&FxConfig::highGain);s(&FxConfig::lowCoeff);s(&FxConfig::highCoeff);}
  else if(id==6){s(&FxConfig::threshold);s(&FxConfig::ratio);s(&FxConfig::attackCoeff);s(&FxConfig::releaseCoeff);s(&FxConfig::makeup);}
  else{s(&FxConfig::ceiling);s(&FxConfig::drive);s(&FxConfig::releaseCoeff);}
  // Discrete stage changes are handled separately by a local dry transition.
  return v;
 }
 void prepare(double rate){sr=rate;mod[0].prepare(size_t(sr*.065)+4);mod[1].prepare(size_t(sr*2.15)+4);mod[2].clear();mod[3].prepare(size_t(sr*.04)+4);}
 void clear(){for(auto& m:mod)m.clear();globalGain=0;routeGain=1;currentOrder=-1;saturationDriveCache=-1.f;saturationNormCache=1.f;dynamicsRatioCache=-1.f;dynamicsExponentCache=0.f;for(auto& b:initialized)b=false;}
 bool running()const{if(globalGain>0)return true;for(const auto& m:mod)if(m.active)return true;return false;}
 Stereo step(int id,Stereo in,const FxConfig& target){
  auto& m=mod[id];
  const bool enabled=target.on&&target.mix>0;
  if(!enabled&&!m.active){initialized[id]=false;return in;}
  const auto& c=update(id,target);
  const float satNorm=id==4?saturationNorm(c.drive):1.f;
  const float ramp=1.f/float(sr*.02);
  const bool stageChange=id==2&&c.stages!=target.stages;
  if(stageChange){
   m.wetGain=approach(m.wetGain,0.f,ramp);
   if(m.wetGain==0){smooth[id].stages=target.stages;m.z={};m.feedback[0]=m.feedback[1]=0;return in;}
  }
  m.inputGain=approach(m.inputGain,enabled?1.f:0.f,ramp);
  // Echo input closes quickly, while existing repeats fade out over three seconds.
  const float wetRamp=!enabled&&id==1&&!c.on?1.f/float(sr*3.):ramp;
  if(!stageChange)m.wetGain=approach(m.wetGain,enabled?c.mix:0.f,wetRamp);
  if(!enabled&&m.wetGain==0){m.clear();initialized[id]=false;return in;}
  m.active=true;
  const float p=float(m.phase);
  // Shared stereo-invariant modulation terms: exact expressions, once per frame.
  const float flutter=id==1?std::sin(2*pi*float(m.fastPhase)):0.f;
  const float delayScale=float(sr*.001);
  const float chorusDepth=id==0?c.depth*std::min(8.f,c.delay*.8f):0.f;
  const float flangerDepth=id==3?c.depth*std::min(4.f,c.delay*.85f):0.f;
  float dry[2]={in.l,in.r},wet[2]={};
  if(id==6||id==7){
   float peak=std::max(std::abs(in.l),std::abs(in.r));
   if(id==6){
    float a=peak>m.envelope?c.attackCoeff:c.releaseCoeff;
    m.envelope+=a*(peak-m.envelope);
    float desired=m.envelope>c.threshold?std::pow(c.threshold/std::max(m.envelope,1e-12f),compressorExponent(c.ratio)):1.f;
    m.dynamicsGain=desired;
    wet[0]=in.l*desired*c.makeup;wet[1]=in.r*desired*c.makeup;
   }else{
    peak*=c.drive;float desired=peak>c.ceiling?c.ceiling/std::max(peak,1e-12f):1.f;
    if(desired<m.dynamicsGain)m.dynamicsGain=desired;else m.dynamicsGain+=c.releaseCoeff*(desired-m.dynamicsGain);
    m.dynamicsGain=std::clamp(m.dynamicsGain,0.f,desired);
    wet[0]=std::clamp(in.l*c.drive*m.dynamicsGain,-c.ceiling,c.ceiling);wet[1]=std::clamp(in.r*c.drive*m.dynamicsGain,-c.ceiling,c.ceiling);
   }
   return {mixWet(in.l,wet[0],m.wetGain),mixWet(in.r,wet[1],m.wetGain)};
  }
  for(int ch=0;ch<2;ch++){
   float w=id<4?std::sin(2*pi*(p+(ch?c.width*.5f:0.f))):0.f;
   if(id==0){
    float delay=(c.delay+chorusDepth*w)*delayScale;
    wet[ch]=m.lines[ch].read(delay);m.lines[ch].push(dry[ch]);
   }else if(id==1){
    float delay=c.delay*(1.f+.008f*c.wow*w+.002f*c.flutter*flutter)*delayScale;
    float delayed=m.lines[ch].read(delay);
    m.tone[ch]+=.18f*(delayed-m.tone[ch]);
    float loop=dry[ch]*m.inputGain+c.feedback*m.tone[ch];
    float sat=std::tanh(loop*(1.f+c.sat*3.f))/(1.f+c.sat);
    m.lines[ch].push(mixWet(loop,sat,c.sat));wet[ch]=m.tone[ch];
   }else if(id==2){
    float hz=std::min(float(sr*.35),250.f*std::exp2(2.5f*c.depth*w+2.f));
    float t=std::tan(pi*hz/float(sr)),a=(1.f-t)/(1.f+t);
    float x=dry[ch]+c.feedback*m.feedback[ch];
    for(int k=0;k<c.stages;k++){float y=-a*x+m.z[ch][k];m.z[ch][k]=x+a*y;x=y;}
    m.feedback[ch]=std::clamp(x,-2.f,2.f);wet[ch]=x;
   }else if(id==3){
    float delay=(c.delay+flangerDepth*w)*delayScale;
    wet[ch]=m.lines[ch].read(delay);m.lines[ch].push(std::clamp(dry[ch]+c.feedback*wet[ch],-2.f,2.f));
   }else if(id==4){
    float driven=m.saturator[ch].step(dry[ch]*c.drive)/satNorm;
    m.tone[ch]+=c.tone*(driven-m.tone[ch]);wet[ch]=m.tone[ch]*c.output;
   }else if(id==5){
    float& lo=m.z[ch][0];float& hi=m.z[ch][1];
    lo+=c.lowCoeff*(dry[ch]-lo);hi+=c.highCoeff*(dry[ch]-hi);
    wet[ch]=(c.lowGain==1&&c.midGain==1&&c.highGain==1)?dry[ch]:lo*c.lowGain+(hi-lo)*c.midGain+(dry[ch]-hi)*c.highGain;
   }
  }
  if(id<4){m.phase+=c.rate/sr;m.phase-=std::floor(m.phase);}
  if(id==1){m.fastPhase+=5.7/sr;m.fastPhase-=std::floor(m.fastPhase);}
  if(id==1&&!enabled&&!c.on){
   // Fade back the direct signal independently of the decaying echo return.
   float dryReduction=std::min(m.inputGain*c.mix,m.wetGain);
   return {in.l*(1-dryReduction)+wet[0]*m.wetGain,in.r*(1-dryReduction)+wet[1]*m.wetGain};
  }
  return {mixWet(in.l,wet[0],m.wetGain),mixWet(in.r,wet[1],m.wetGain)};
 }
 Stereo process(Stereo x,const FxConfig* c,int order,bool bypass){
  bool enabled=false;for(int j=0;j<8;j++)enabled|=c[j].on&&c[j].mix>0;
  // Keep the chain open for individual release tails; hard bypass becomes exact after fade.
  const float target=!bypass&&(enabled||running())?1.f:0.f;
  globalGain=approach(globalGain,target,1.f/float(sr*.02));
  if(bypass&&globalGain==0){clear();return x;}
  if(!enabled){bool tail=false;for(const auto& m:mod)tail|=m.active;if(!tail){globalGain=0;return x;}}
  const Stereo dry=x;
  constexpr int orders[3][8]={{0,1,2,3,4,5,6,7},{2,3,0,4,5,6,1,7},{7,6,5,4,3,2,1,0}};
  const int requested=std::clamp(order,0,2);
  if(currentOrder<0)currentOrder=requested;
  const float routeStep=1.f/float(sr*.01);
  if(requested!=currentOrder){
   routeGain=approach(routeGain,0.f,routeStep);
   if(routeGain==0)currentOrder=requested;
  }else routeGain=approach(routeGain,1.f,routeStep);
  for(int i:orders[currentOrder])x=step(i,x,c[i]);
  const float blend=globalGain*routeGain;
  return {mixWet(dry.l,x.l,blend),mixWet(dry.r,x.r,blend)};
 }
};
enum LfoField { Rate, Shape, Sync, Division, Retrigger, Depth, Destination, LfoStride };
inline int lfoParam(int i,int field){return LfoBase+i*LfoStride+field;}
enum AdsrField { Attack, Decay, Sustain, Release, EnvRetrig, EnvDepth, EnvDest, EnvStride };
inline int adsrParam(int i,int field){return AdsrBase+i*EnvStride+field;}
struct ModEnvelope {
 float value=0,start=0; double progress=0; int stage=0;
 void begin(int s){stage=s;start=value;progress=0;}
 void on(){begin(1);}
 void off(){if(stage!=0&&stage!=4)begin(4);}
 static std::array<double,3> increments(double sr,float a,float d,float r){
  return {1000./(sr*std::max(1.f,a)),1000./(sr*std::max(1.f,d)),1000./(sr*std::max(1.f,r))};
 }
 float step(double sr,float a,float d,float s,float r){return stepPrepared(s,increments(sr,a,d,r));}
 float stepPrepared(float s,const std::array<double,3>& delta){
  if(stage==0)return 0;
  if(stage==3){value=s;return value;}
  const float target=stage==1?1.f:stage==2?s:0.f;
  progress=std::min(1.,progress+delta[stage==4?2:stage-1]);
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
// v0.2 precision oscillator: analytical triangle with integrated PolyBLEP
// corrections at both slope discontinuities; double phase to avoid float drift.
inline double blamp(double p,double d){
 if(p<d){double x=1-p/d;return d*x*x*x/3;}
 if(p>1-d){double x=1+(p-1)/d;return d*x*x*x/3;}
 return 0;
}
inline double blep64(double p,double d){
 if(p<d){double x=p/d;return x+x-x*x-1;}
 if(p>1-d){double x=(p-1)/d;return x*x+x+x+1;}return 0;
}
struct PrecisionVco {
 double phase=0;
 // v0.2.0 polynomial core retained as an explicit spectral reference.
 static double polynomial(double p,double d,int shape){
  double y=0;
  if(shape<=1){
   const double q=p<.5?p+.5:p-.5;
   const double tri=(p<.5?4*p-1:3-4*p)+4*(blamp(p,d)-blamp(q,d));
   y=shape==0?tri:.5*(tri+2*p-1-blep64(p,d));
  }else if(shape==2)y=2*p-1-blep64(p,d);
  else{
   const double width=shape==4?.7:shape==5?.25:.5;
   double q=p-width;if(q<0)q+=1;
   y=(p<width?1.:-1.)+blep64(p,d)-blep64(q,d);
  }
  return y;
 }
 // Fejer-style spectral taper: continuous weights and no harmonics above
 // 0.49 cycles/sample. At most eight partials in the high-frequency branch.
 static double bandlimited(double p,double d,int shape){
  constexpr double pi64=3.1415926535897932384626433832795;
  const double a=2*pi64*p,ca=std::cos(a),sa=std::sin(a);
  const double wc=shape==4?-.30901699437494745:shape==5?0.:-1.;
  const double ws=shape==4?-.95105651629515357:shape==5?1.:0.;
  double cn=ca,sn=sa,cw=wc,sw=ws;
  double y=shape==4?.4:shape==5?-.5:0.;
  for(int n=1;n<=8&&n*d<.49;n++){
   const double weight=1.-n*d/.49;
   double v;
   if(shape<=1){
    const double tri=(n&1)?-8.*cn/(pi64*pi64*n*n):0.;
    v=shape==0?tri:.5*(tri-2.*sn/(pi64*n));
   }else if(shape==2)v=-2.*sn/(pi64*n);
   else v=2.*(sw*cn+(1.-cw)*sn)/(pi64*n);
   y+=weight*v;
   const double nextC=cn*ca-sn*sa;sn=sn*ca+cn*sa;cn=nextC;
   if(shape>=3){const double nextW=cw*wc-sw*ws;sw=sw*wc+cw*ws;cw=nextW;}
  }
  return y;
 }
 static double valueAt(double p,double d,int shape){
  if(d<=.06)return polynomial(p,d,shape);
  if(d>=.10)return bandlimited(p,d,shape);
  const double t=(d-.06)/.04,w=t*t*(3.-2.*t);
  const double a=polynomial(p,d,shape);
  return a+(bandlimited(p,d,shape)-a)*w;
 }
 // Experimental asymmetry: a bounded second harmonic with preserved DC.
 // Taper it out before its own Nyquist limit, without waveshaping aliasing.
 static double character(double y,double p,double d,int shape,float amount){
  if(amount==0||d>=.24)return y;
  // Wide pulse (70% duty) has a positive cosine coefficient at H2.
  // Align the experimental H2 with that component rather than cancelling
  // useful harmonic power and increasing the relative nonharmonic residue.
  constexpr double coeff[6]={.06,-.045,.04,.05,.05,.04};
  const double k=coeff[shape],t=std::clamp((.24-d)/.06,0.,1.);
  const double a=std::abs(k)*amount*t*t*(3.-2.*t);
  const double dc=shape==4?.4:shape==5?-.5:0.;
  const double h=dc+(1.-std::abs(dc))*(k<0?-1.:1.)*std::cos(12.56637061435917295385*p);
  return y+(h-y)*a;
 }
 float next(double d,int shape){
  d=std::clamp(d,0.0000001,.45);
  const double y=valueAt(phase,d,shape);
  phase+=d;if(phase>=1)phase-=1;
  return float(y);
 }
};
// Legacy runs continuously, precision only during use/transition. Seed on entry
// from the actual legacy phase; identical legacy path when mix is zero.
struct VcoPair {
 Vco legacy{};
 PrecisionVco precision{};
 float mix=0;
 int shapeTarget=-1;
 float shapeBlend=1;
 std::array<float,6> shapeFrom{};
 float next(float d,int shape,bool enabled,float ramp,double preciseD=-1.,float vintage=0){
  if(enabled&&mix==0){precision.phase=legacy.phase;shapeTarget=-1;shapeBlend=1;}
  const float a=legacy.next(d,shape);
  if(!enabled&&mix==0)return a;
  const double inc=std::clamp(preciseD<0?double(d):preciseD,0.0000001,.45);
  if(shapeTarget<0){shapeTarget=shape;shapeFrom={};shapeFrom[shape]=1;}
  if(shape!=shapeTarget){
   // Capture current blend on rapid reselection rather than jumping back.
   for(int k=0;k<6;k++)shapeFrom[k]=(1.f-shapeBlend)*shapeFrom[k]+(k==shapeTarget?shapeBlend:0.f);
   shapeTarget=shape;shapeBlend=0;
  }
  const double p=precision.phase;
  auto value=[&](int k){return PrecisionVco::character(PrecisionVco::valueAt(p,inc,k),p,inc,k,vintage);};
  double precise;
  if(shapeBlend==1)precise=value(shapeTarget);
  else{
   shapeBlend=approach(shapeBlend,1.f,ramp*2.f);
   precise=shapeBlend*value(shapeTarget);
   if(shapeBlend<1)for(int k=0;k<6;k++)if(shapeFrom[k]!=0)precise+=(1.f-shapeBlend)*shapeFrom[k]*value(k);
  }
  precision.phase+=inc;if(precision.phase>=1)precision.phase-=1;
  const float b=float(precise);
  mix=approach(mix,enabled?1.f:0.f,ramp);
  return mix==0?a:mix==1?b:a+(b-a)*mix;
 }
};
// Deterministic thermal model, not measured hardware coefficients.
// Each oscillator has its own fixed tolerance, thermal time constant and two
// slow fluctuations. All offsets are normalized to the user's Drift in cents.
// Time-dependent component offsets, separate from fixed tolerance and age profile.
struct LabThermal {
 double seconds=0.;
 int remaining=0;
 std::array<double,3> ratio{1.,1.,1.},target{1.,1.,1.};
 static double cents(int j,double t,double heat,double wander,double age){
  constexpr double cold[3]={1.,-.8,.65},tau[3]={14.,22.,32.};
  constexpr double periods[3]={7.,11.,16.},secondary[3]={2.9,4.1,5.7};
  constexpr double twopi=6.283185307179586476925286766559;
  const double drift=heat*cold[j]*std::exp(-t/tau[j]);
  const double variation=wander*(.65*std::sin(twopi*t/periods[j]+.7*j)+.35*std::sin(twopi*t/secondary[j]+1.1*j));
  return (drift+variation)*(1.+.25*age);
 }
 void step(double fs,double heat,double wander,double age){
  // Free-running thermal time; no restart on note or profile changes.
  if(heat==0.&&wander==0.){target={1.,1.,1.};remaining=0;}
  else if(remaining==0){
   for(int j=0;j<3;j++)target[j]=std::exp2(cents(j,seconds,heat,wander,age)/1200.);
   remaining=64;
  }
  constexpr double span=.05;
  for(int j=0;j<3;j++)if(ratio[j]!=target[j]){
   const double d=target[j]-ratio[j],s=span/(fs*.03);
   ratio[j]=std::abs(d)<=s?target[j]:ratio[j]+std::copysign(s,d);
  }
  if(remaining>0)--remaining;
  seconds+=1./fs;
 }
};
struct ThermalVco {
 uint64_t samples=0;
 int remaining=0;
 std::array<double,3> current{},delta{};
 static double thermal(int j,double seconds){
  constexpr double cold[3]={.55,-.48,.42},tau[3]={12.,18.,24.};
  return cold[j]*std::exp(-seconds/tau[j]);
 }
 static double tolerance(int j){
  constexpr double fixed[3]={.15,-.22,.31};return fixed[j];
 }
 static double instability(int j,double seconds){
  constexpr double p1[3]={9.,13.,17.},p2[3]={2.7,3.8,5.3};
  constexpr double twopi=6.283185307179586476925286766559;
  return .12*std::sin(twopi*seconds/p1[j]+.73*j)+.08*std::sin(twopi*seconds/p2[j]+1.17*j);
 }
 static double model(int j,double seconds){return tolerance(j)+thermal(j,seconds)+instability(j,seconds);}
 std::array<double,3> step(double fs,bool enabled){
  if(!enabled){remaining=0;++samples;return {};}
  if(remaining==0){
   const double t=double(samples)/fs,next=double(samples+64)/fs;
   for(int j=0;j<3;j++){current[j]=model(j,t);delta[j]=(model(j,next)-current[j])/64.;}
   remaining=64;
  }
  auto out=current;
  for(int j=0;j<3;j++)current[j]+=delta[j];
  --remaining;++samples;return out;
 }
};
// Preserve the exact float increment for the classic path; correction is
// independent of the legacy oscillator during the 10 ms engine crossfade.
inline double thermalIncrement(float legacyD,float& correction,int behaviour,
 float previousDriftCents,double thermalUnit,float depthCents,float maxStep){
 const float target=behaviour==0?0.f:behaviour==1?-previousDriftCents:
      float(thermalUnit*depthCents)-previousDriftCents;
 correction=approach(correction,target,maxStep);
 return correction==0.f?double(legacyD):double(legacyD)*std::exp2(double(correction)/1200.);
}
// Four trapezoidal integrators with an analytically solved instantaneous
// linear feedback loop. This is the ladder foundation, not a transistor model.
struct Ladder {
 std::array<double,4> state{};
 double G=0,lastHz=-1,lastFs=0,G2=0,G3=0,G4=0,Q=1,lastK=0;
 uint64_t recoveries=0;
 double recover(){state={};lastHz=-1;++recoveries;return 0.;}
 double step(double input,double hz,double resonance,double fs){
  hz=std::clamp(hz,20.,fs*.18);
  if(hz!=lastHz||fs!=lastFs){
   constexpr double poleScale=2.2989592227534716; // composite -3 dB at cutoff, k=0
   const double g=poleScale*std::tan(3.14159265358979323846*hz/fs);
   G=g/(1.+g);G2=G*G;G3=G2*G;G4=G2*G2;Q=1.-G;lastHz=hz;lastFs=fs;
  }
  const double k=std::clamp(resonance,0.,3.8);
  lastK=k;
  const double S=Q*(G3*state[0]+G2*state[1]+G*state[2]+state[3]);
  double y=(input-k*S)/(1.+k*G4);
  for(double& z:state){
   const double v=G*(y-z);y=v+z;z=y+v;
  }
  // Emergency finite-state recovery only; normal operation is not clipped.
  if(!std::isfinite(y))return recover();
  for(double z:state)if(!std::isfinite(z)||std::abs(z)>128.)return recover();
  return y;
 }
};
// Smooth, bounded stage saturation inspired by differential-pair compression.
// This is an experimental static characteristic, not a measured transistor model.
// The monotone algebraic feedback equation is solved with safeguarded Newton.
struct NonlinearLadder {
 std::array<double,4> state{};
 static constexpr std::array<double,4> drive{.8,1.,1.15,1.3};
 uint64_t recoveries=0;
 int maxIterations=0;
 double maxResidual=0;
 struct Eval {std::array<double,4> y{};double derivative=1;};
 template<bool Derivative=true> Eval evaluate(double input,double G)const{
  Eval e;double u=input;
  for(int j=0;j<4;j++){
   const double v=drive[j]*u,inv=1./std::sqrt(1.+v*v);
   u=(1.-G)*state[j]+G*u*inv;
   e.y[j]=u;if constexpr(Derivative)e.derivative*=G*inv*inv*inv;
  }
  return e;
 }
 double recover(){state={};++recoveries;return 0.;}
 double step(double input,double G,double resonance){
  const double k=std::clamp(resonance,0.,3.8);
  const double a=(1.-G)*state[3],b=G/drive[3];
  double lo=input-k*(a+b),hi=input-k*(a-b),u=std::clamp(input,lo,hi);
  const double tolerance=1e-10*(1.+std::abs(input));
  Eval e;double residual=0;int n=0;
  for(;n<32;n++){
   e=k==0.?evaluate<false>(u,G):evaluate<true>(u,G);residual=u+k*e.y[3]-input;
   if(!std::isfinite(residual))return recover();
   if(std::abs(residual)<=tolerance)break;
   if(residual>0)hi=u;else lo=u;
   const double next=u-residual/(1.+k*e.derivative);
   u=next>lo&&next<hi?next:(lo+hi)*.5;
  }
  if(n==32)return recover();
  maxIterations=std::max(maxIterations,n+1);
  maxResidual=std::max(maxResidual,std::abs(residual));
  for(int j=0;j<4;j++){
   state[j]=2.*e.y[j]-state[j];
   if(!std::isfinite(state[j])||std::abs(state[j])>128.)return recover();
  }
  return e.y[3];
 }
};
// Smooth only base control changes, not the audio-rate envelope or modulation.
struct LadderControls {
 float cutoff=1000,res=0,comp=0;
 double cutoffState=1000,resState=0;
 bool initialized=false;
 // Keep the 5 ms time constant and original convergence tolerance. Double
 // accumulators prevent a sub-ULP update from stalling a float indefinitely.
 static void settle(double& x,float target,float alpha){
  if(x==double(target))return;
  const double epsilon=std::max(1e-7,std::abs(double(target))*1e-5);
  x+=double(alpha)*(double(target)-x);
  if(std::abs(x-double(target))<=epsilon)x=double(target);
 }
 void step(float hz,float k,bool compensate,float alpha,float ramp){
  if(!initialized){cutoffState=hz;resState=k;comp=compensate?1.f:0.f;initialized=true;}
  settle(cutoffState,hz,alpha);settle(resState,k,alpha);
  cutoff=float(cutoffState);res=float(resState);
  comp=approach(comp,compensate?1.f:0.f,ramp);
 }
 static double compensation(double k,double amount){
  // Partial makeup only, bounded at 1.95x; do not restore the full DC loss.
  return 1.+.25*std::clamp(k,0.,3.8)*std::clamp(amount,0.,1.);
 }
};
// Experimental input-stage compression with unity small-signal slope.
struct AnalogMixer {
 static constexpr std::array<double,5> color{.18,.20,.22,.12,.25};
 static double channel(double x,int index){
  const double d=color[index]*x;
  return x/std::sqrt(1.+d*d);
 }
 static float bus(double sum,float drive){
  return clip(float(double(drive)*sum*.45));
 }
};
// Optional experimental gain staging. The legacy and first Vintage
// paths remain exact when the calibration is disabled.
struct MixerGain {
 std::array<double,4> gains{};
 bool initialized=false;
 float blend=0;
 static double taper(double x){x=std::clamp(x,0.,1.);return x*(.2+.8*x);}
 void step(const std::array<double,4>& targets,bool enabled,float alpha,float ramp){
  if(!initialized){gains=targets;initialized=true;}
  for(int j=0;j<4;j++){
   const double target=targets[j];
   gains[j]+=double(alpha)*(target-gains[j]);
   if(std::abs(gains[j]-target)<=1e-8)gains[j]=target;
  }
  blend=approach(blend,enabled?1.f:0.f,ramp);
  if(!enabled&&blend==0)initialized=false;
 }
 double gain(double original,int j)const{
  return blend==0?original:blend==1?gains[j]:original+(gains[j]-original)*blend;
 }
 double headroom()const{return 1.-.25*double(blend);}
};
// Experimental AC-coupled pre-FX feedback return. No additional gain
// beyond the existing feedback knob; the soft limiter bounds the return.
struct FeedbackCircuit {
 double dc=0,low=0,gain=0;
 bool initialized=false;
 uint64_t recoveries=0;
 double step(double input,double target,double dcAlpha,double lowAlpha,double gainAlpha){
  if(!std::isfinite(input)){dc=low=0;++recoveries;return 0.;}
  input=std::clamp(input,-2.,2.);
  target=std::clamp(target,0.,.9);
  if(!initialized){gain=target;initialized=true;}
  gain+=gainAlpha*(target-gain);
  if(std::abs(target-gain)<1e-8)gain=target;
  dc+=dcAlpha*(input-dc);
  low+=lowAlpha*(input-dc-low);
  const double v=1.6*low;
  if(!std::isfinite(dc)||!std::isfinite(low)||!std::isfinite(gain)){dc=low=gain=0;initialized=false;++recoveries;return 0.;}
  return gain*low/std::sqrt(1.+v*v);
 }
};
// Sample-rate calibrated pink filter bank. Shared uniform excitation;
// covariance of the parallel one-poles yields the unclipped RMS calibration.
struct PrecisionNoise {
 static constexpr int bands=13;
 std::array<double,bands> state{},alpha{},weight{};
 double rate=0,scale=0;
 void configure(double fs){
  if(rate==fs)return;
  rate=fs;state={};
  for(int j=0;j<bands;j++){
   const double hz=10.*double(1u<<j);
   alpha[j]=-std::expm1(-2.*3.14159265358979323846*hz/fs);
   weight[j]=std::sqrt(10./hz);
  }
  double variance=0;
  for(int j=0;j<bands;j++)for(int k=0;k<bands;k++)
   variance+=weight[j]*weight[k]*alpha[j]*alpha[k]/(alpha[j]+alpha[k]-alpha[j]*alpha[k]);
  scale=.25/std::sqrt(variance/3.);
 }
 float step(float white,bool rose){
  // The pink filter states must still evolve in white mode, but the
  // weighted sum is unused. Preserve the pink arithmetic exactly.
  if(!rose){
   for(int j=0;j<bands;j++)state[j]+=alpha[j]*(double(white)-state[j]);
   return float(double(white)*.43301270189221932338);
  }
  double sum=0;
  for(int j=0;j<bands;j++){
   state[j]+=alpha[j]*(double(white)-state[j]);
   sum+=weight[j]*state[j];
  }
  return float(std::clamp(scale*sum,-1.,1.));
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
// Optional duration-calibrated exponential contours. The historical Env
// continues to run, preserving its exact output when the new mode is off.
struct ContourTimes {
 std::array<double,3> delta{},pole{},norm{};
 ContourTimes(double fs,float a,float d,float r,std::array<double,3> shape={4.6,4.6,4.6}){
  const float ms[3]={a,d,r};
  for(int j=0;j<3;j++){
   delta[j]=1000./(fs*std::max(1.f,ms[j]));
   pole[j]=std::exp(-shape[j]*delta[j]);
   norm[j]=shape[j]==4.6?1./0.9899481642553665:1./(-std::expm1(-shape[j]));
  }
 }
};
// Experimental RC-inspired profiles, not measured Model D coefficients.
inline ContourTimes vintageTimes(double fs,float a,float d,float r,bool filter){
 return ContourTimes(fs,a,d,r,filter?std::array<double,3>{2.2,4.0,5.4}:std::array<double,3>{1.6,5.8,6.2});
}
// Cache exact existing coefficient calculations by sample rate and effective
// SDK parameter values. No dynamic allocation, no change to the DSP equations.
struct ContourCache {
 double rate=0;std::array<float,3> ms{};bool vintage=false,filter=false;
 ContourTimes times{48000.,1.f,1.f,3.f};
 const ContourTimes& get(double fs,float a,float d,float r,bool v=false,bool f=false){
  const std::array<float,3> next{a,d,r};
  if(rate!=fs||ms!=next||vintage!=v||filter!=f){
   times=v?vintageTimes(fs,a,d,r,f):ContourTimes(fs,a,d,r);
   rate=fs;ms=next;vintage=v;filter=f;
  }
  return times;
 }
};
// Optional, experimental memoryless VCA transfer. Small-signal gain is
// unchanged at full envelope; 0.95 internal headroom is before master/modulation.
// Experimental bounded component profiles, independent of manual tolerances.
struct AgeProfile {
 std::array<double,5> gain{1.,1.,1.,1.,1.};
 static std::array<double,5> target(float percent,int profile){
  constexpr double values[3][5]={{-3.,2.,-1.,-.025,.025},{-6.,4.,-3.,-.075,.10},{-12.,8.,-6.,-.12,.18}};
  const double a=std::clamp(double(percent)*.01,0.,1.);
  const auto& v=values[std::clamp(profile,0,2)];
  return {std::exp2(a*v[0]/1200.),std::exp2(a*v[1]/1200.),std::exp2(a*v[2]/1200.),1.+a*v[3],1.+a*v[4]};
 }
 void step(const std::array<double,5>& t,double fs){
  constexpr double spans[5]={.015,.015,.015,.12,.18};
  for(int j=0;j<5;j++)if(gain[j]!=t[j]){
   const double d=t[j]-gain[j],s=spans[j]/(fs*.03);
   gain[j]=std::abs(d)<=s?t[j]:gain[j]+std::copysign(s,d);
  }
 }
};
struct AnalogVca {
 static constexpr float headroom=.95f;
 static float gain(float env){const float e=std::clamp(env,0.f,1.f);return e*(.9f+.1f*e);}
 static float step(float signal,float env,float drive){
  const float x=signal*gain(env)*drive,q=x/headroom;
  return x/std::sqrt(1.f+q*q);
 }
};
struct AnalogContour {
 float value=0,start=0;
 double progress=0,remaining=1;
 int stage=0;
 static constexpr double normalizer=1./0.9899481642553665;
 void begin(int s){stage=s;start=value;progress=0;remaining=1;}
 void on(){begin(1);}
 void off(){if(stage&&stage!=4)begin(4);}
 void sync(const Env& e){value=std::clamp(e.val,0.f,1.f);begin(e.stage);}
 float step(const ContourTimes& times,float sustain){
  sustain=std::clamp(sustain,0.f,1.f);
  if(stage==0){value=0;return value;}
  if(stage==3){value=sustain;return value;}
  const int j=stage==1?0:stage==2?1:2;
  const float target=stage==1?1.f:stage==2?sustain:0.f;
  progress+=times.delta[j];remaining*=times.pole[j];
  if(progress>=1.-1e-10){
   value=target;
   if(stage==1)begin(2);else if(stage==2)stage=3;else stage=0;
  }else{
   const double fraction=std::clamp((1.-remaining)*times.norm[j],0.,1.);
   value=float(double(start)+(double(target)-start)*fraction);
  }
  return value;
 }
};
}
class MiniLegend final: public mpc::Plugin {
 using P=ml::P;
 static mpc::PluginInfo info(){mpc::PluginInfo p;p.name="Liberty Mini Legend";p.vendor="Liberty Music Software";p.uniqueId=MPC_FOURCC('L','M','l','g');p.version=1000;p.isInstrument=true;p.numInputs=0;p.numOutputs=2;p.tailSamples=192000*5;return p;}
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
 b("fxbypass","Bypass général",false);
 addParam(mpc::choiceParam("fxorder","Ordre effets",{"Console","Mod. puis écho","Inverse"},0));
 b("choruson","Chorus actif",false);f("chorusrate","Cadence chorus",.05f,5,.35f,"Hz",2);f("chorusdepth","Profondeur chorus",0,100,45,"%");f("chorusdelay","Délai chorus",5,40,18,"ms");f("choruswidth","Largeur chorus",0,100,80,"%");f("chorusmix","Mélange chorus",0,100,35,"%");
 b("echoon","Écho actif",false);f("echotime","Temps écho",20,2000,350,"ms");f("echofb","Rétroaction écho",0,90,35,"%");f("echosat","Saturation écho",0,100,25,"%");f("echowow","Pleurage",0,100,25,"%");f("echoflutter","Scintillement",0,100,15,"%");addParam(mpc::choiceParam("echosync","Synchro écho",{"Libre","1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"},0));f("echomix","Mélange écho",0,100,25,"%");
 b("phaseron","Phaser actif",false);addParam(mpc::choiceParam("phaserstages","Étages",{"2","4","6","8"},2));f("phaserrate","Cadence phaser",.05f,5,.3f,"Hz",2);f("phaserdepth","Profondeur phaser",0,100,60,"%");f("phaserfb","Rétroaction phaser",-75,75,25,"%");f("phasermix","Mélange phaser",0,100,50,"%");
 b("flangeron","Flanger actif",false);f("flangerrate","Cadence flanger",.05f,5,.2f,"Hz",2);f("flangerdepth","Profondeur flanger",0,100,50,"%");f("flangerfb","Rétroaction flanger",-85,85,30,"%");f("flangerdelay","Délai manuel",.5f,20,3,"ms",2);f("flangermix","Mélange flanger",0,100,50,"%");
 b("satfxon","Saturation active",false);f("satfxdrive","Gain saturation",0,24,6,"dB");f("satfxtone","Tonalité",0,100,65,"%");f("satfxout","Sortie saturation",-24,12,0,"dB");f("satfxmix","Mélange saturation",0,100,50,"%");
 b("eqfxon","Égaliseur actif",false);f("eqfxlow","Graves",-12,12,0,"dB");f("eqfxmid","Médiums",-12,12,0,"dB");f("eqfxhigh","Aigus",-12,12,0,"dB");log("eqfxlowfreq","Fréq. graves",80,500,200,"Hz");log("eqfxhighfreq","Fréq. aigus",1500,10000,3000,"Hz");f("eqfxmix","Mélange EQ",0,100,100,"%");
 b("cofxon","Compresseur actif",false);f("cofxthreshold","Seuil comp.",-60,0,-18,"dB");f("cofxratio","Ratio",1,20,4,":1",1);log("cofxattack","Attaque comp.",.5f,100,10,"ms");log("cofxrelease","Relâchement comp.",10,1000,120,"ms");f("cofxmakeup","Compensation",0,18,0,"dB");f("cofxmix","Mélange comp.",0,100,100,"%");
 b("lifxon","Limiteur actif",false);f("lifxceiling","Plafond",-24,0,-1,"dB");log("lifxrelease","Relâchement lim.",10,500,80,"ms");f("lifxinput","Gain entrée",0,18,3,"dB");f("lifxmix","Mélange limiteur",0,100,100,"%");
 const char* cats[]={"Tous les sons","Basses ana.","Leads vintage","Basses funk","Leads prog.","Synthwave","Séquences","Cinéma","Cuivres","Sons pincés","Nappes","Expérimental","Favoris"};
 const int counts[]={40,35,20,20,15,15,15,10,10,10,10};
 const char* roots[]={"Substation","Walnut","Funk Relay","Signal","Neon","Clockwork","Cinema","Brass","Pluck","Atmosphere","Circuit"};
 const char* colors[]={"Copper","Velvet","Ember","Midnight","Silver","Amber","Dust","Satin","Electric","Golden"};
 std::vector<std::string> names={"Init","01 Basement Current","02 Walnut Lead","03 Copper Funk"};
 presetFamilies[0]=0;presetFamilies[1]=1;presetFamilies[2]=2;presetFamilies[3]=3;
 for(int cat=0;cat<11;cat++)for(int j=0;j<counts[cat]-(cat<3?1:0);j++){
  names.push_back(std::string(colors[j%10])+" "+roots[cat]+" "+std::to_string(j/10+1));
  presetFamilies[names.size()-1]=cat+1;
 }
 auto addChoice=[&](const char* id,const char* name,std::vector<std::string> options,int def=0){auto q=mpc::choiceParam(id,name,std::move(options),def);q.automatable=false;addParam(q);};
 auto addInt=[&](const char* id,const char* name,int lo,int hi,int def){auto q=mpc::intParam(id,name,lo,hi,def);q.automatable=false;addParam(q);};
 auto addButton=[&](const char* id,const char* name){auto q=mpc::boolParam(id,name,false);q.automatable=false;addParam(q);};
 addChoice("presetcurrent","Son chargé",names);
 addChoice("presetcategory","Catégorie",std::vector<std::string>(cats,cats+13));
 addInt("presetpage","Page",1,26,1);addChoice("presetrow","Ligne",{"01","02","03","04","05","06","07","08"});
 addButton("presetload","Charger");addButton("presetfavorite","Basculer favori");addButton("presetinit","Initialiser");addChoice("presetab","Comparaison",{"A","B"});
 for(int i=0;i<13;i++){auto id="presetfav"+std::to_string(i);addInt(id.c_str(),"Favoris mémoire",0,65535,0);}
 auto rowNames=names;rowNames.push_back("—");
 for(int i=0;i<8;i++){auto id="presetname"+std::to_string(i);addChoice(id.c_str(),"Nom du son",rowNames,i);}
 for(int i=0;i<8;i++){auto id="presetstar"+std::to_string(i);addChoice(id.c_str(),"Favori",{" ","★"});}
 addInt("presetmatches","Sons disponibles",0,201,201);addInt("presetpages","Pages disponibles",1,26,26);
 // Project-wide engine preference; deliberately outside sound presets and A/B snapshots.
 auto engine=mpc::choiceParam("vcoengine","Moteur VCO",{"Historique","Précision"},0);engine.automatable=false;addParam(engine);
 auto behaviour=mpc::choiceParam("vcobehaviour","Comportement VCO",{"Classique","Stable","Thermique"},0);behaviour.automatable=false;addParam(behaviour);
 auto character=mpc::choiceParam("vcocharacter","Caractère VCO",{"Neutre","Vintage"},0);character.automatable=false;addParam(character);
 auto filterEngine=mpc::choiceParam("filterengine","Moteur filtre",{"Historique","Ladder"},0);filterEngine.automatable=false;addParam(filterEngine);
 auto compensation=mpc::choiceParam("laddercomp","Comp. graves",{"Non","Partielle"},0);compensation.automatable=false;addParam(compensation);
 auto saturation=mpc::choiceParam("laddersat","Sat. Ladder",{"Linéaire","Analogique"},0);saturation.automatable=false;addParam(saturation);
 auto mixerEngine=mpc::choiceParam("mixerengine","Moteur mixage",{"Historique","Vintage"},0);mixerEngine.automatable=false;addParam(mixerEngine);
 auto mixerCalibration=mpc::choiceParam("mixercalibration","Gain Vintage",{"Original","Calibré"},0);mixerCalibration.automatable=false;addParam(mixerCalibration);
 auto feedbackEngine=mpc::choiceParam("feedbackengine","Circuit retour",{"Historique","Analogique"},0);feedbackEngine.automatable=false;addParam(feedbackEngine);
 auto noiseEngine=mpc::choiceParam("noiseengine","Moteur bruit",{"Historique","Précision"},0);noiseEngine.automatable=false;addParam(noiseEngine);
 auto contourEngine=mpc::choiceParam("contourengine","Moteur contours",{"Historique","Analogique"},0);contourEngine.automatable=false;addParam(contourEngine);
 auto contourCurve=mpc::choiceParam("contourcurve","Courbes contours",{"Standard","Vintage"},0);contourCurve.automatable=false;addParam(contourCurve);
 auto vcaEngine=mpc::choiceParam("vcaengine","Moteur VCA",{"Historique","Analogique"},0);vcaEngine.automatable=false;addParam(vcaEngine);
 auto noteEngine=mpc::choiceParam("noteengine","Mode de jeu",{"Historique","Précis"},0);noteEngine.automatable=false;addParam(noteEngine);
 auto trim=mpc::floatParam("outputtrim","Gain sortie",-9,9,0,"dB",1);trim.automatable=false;addParam(trim);
 for(int j=0;j<3;j++){
  const auto id="tolerance"+std::to_string(j+1),name="Tolérance OSC "+std::to_string(j+1);
  auto tolerance=mpc::floatParam(id.c_str(),name.c_str(),-20,20,0,"ct",1);
  tolerance.automatable=false;addParam(tolerance);
 }
 auto age=mpc::floatParam("analogage","Âge analogique",0,100,0,"%",1);age.automatable=false;addParam(age);
 auto profile=mpc::choiceParam("circuitprofile","Profil circuit",{"Équilibré","Chaud","Usé"},0);profile.automatable=false;addParam(profile);
 auto heat=mpc::floatParam("heatdepth","Dérive thermique",0,15,0,"ct",1);heat.automatable=false;addParam(heat);
 auto wander=mpc::floatParam("wanderdepth","Instabilité lente",0,5,0,"ct",1);wander.automatable=false;addParam(wander);
 auto repeatable=mpc::boolParam("arprandomrepeatable","Aléatoire fixe",false);repeatable.automatable=false;addParam(repeatable);
 auto preciseClock=mpc::boolParam("arppreciseclock","Horloge précise",false);preciseClock.automatable=false;addParam(preciseClock);
 auto linkedGlide=mpc::boolParam("arplinkedglide","Liaison glissé",false);linkedGlide.automatable=false;addParam(linkedGlide);
 auto syncPattern=mpc::boolParam("arpsyncpattern","Motif synchro",false);syncPattern.automatable=false;addParam(syncPattern);
 auto chordHold=mpc::boolParam("arpchordhold","Hold accord",false);chordHold.automatable=false;addParam(chordHold);
 for(auto& slot:abSlots)for(auto& x:slot)x.store(0,std::memory_order_relaxed);for(auto& v:abValid)v.store(false,std::memory_order_relaxed);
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
 p.insert(p.end(),{0,0, 0,.35f,45,18,80,35, 0,350,35,25,25,15,0,25, 0,2,.3f,60,25,50, 0,.2f,50,30,3,50});
 p.insert(p.end(),{0,6,65,0,50, 0,0,0,0,200,3000,100, 0,-18,4,10,120,0,100, 0,-1,80,3,100});
 // Programs stop at current-program index to preserve browser preferences.
 const auto init=p;
 auto registerSound=[&](int i,std::vector<float> values){
  values.push_back(float(i));factorySounds.push_back(values);addProgram(names[i].c_str(),std::move(values));
 };
 registerSound(0,p);
 p[Cut]=420;p[Contour]=5;p[FD]=160;p[FS]=5;p[AS]=70;p[R3]=1;p[Drive]=4;registerSound(1,p);
 p[Cut]=2800;p[Contour]=2;p[Glide]=90;p[R3]=3;p[T2]=.12f;p[T3]=-.08f;p[Res]=3;p[AS]=95;registerSound(2,p);
 p[Cut]=800;p[Res]=6;p[Contour]=7;p[FD]=240;p[W1]=3;p[W2]=4;p[Feedback]=2;p[Glide]=0;registerSound(3,p);
 int ordinal[12]={};
 for(int i=4;i<int(names.size());i++){
  int cat=presetFamilies[i],j=ordinal[cat]++;
  p=init;
  p[W1]=float((j+cat)%6);p[W2]=float((j*3+cat+2)%6);p[W3]=float((j+2*cat)%6);
  p[T2]=float((j%9)-4)*.045f;p[T3]=float((j%7)-3)*.07f;
  p[V1]=8;p[V2]=float(3+j%5);p[V3]=float(1+j%4);p[Drift]=float(1+j%7);p[Drive]=float(1+j%5);
  p[Volume]=-10.f-float(j%3);p[Cut]=float(350+cat*140+j*37);p[Res]=float(1+j%5);p[Contour]=float(2+j%5);
  p[FA]=float(3+j%9);p[FD]=float(110+j*15);p[FS]=float(20+j%5*10);
  p[AA]=float(2+j%7);p[AD]=float(100+j*12);p[AS]=float(65+j%4*10);
  switch(cat){
   case 1:p[R1]=2;p[R2]=2;p[R3]=1;p[Cut]=float(220+j*29);p[FS]=20;p[Glide]=float(j%4*12);break;
   case 2:p[R1]=3;p[R2]=3;p[R3]=4;p[Cut]=float(1000+j*90);p[Glide]=float(10+j%5*25);p[AS]=90;break;
   case 3:p[R1]=2;p[R2]=3;p[R3]=2;p[Cut]=float(300+j*45);p[Contour]=8;p[FD]=float(80+j*9);p[FS]=5;p[AS]=55;p[Feedback]=float(j%4);break;
   case 4:p[R1]=3;p[R2]=4;p[Cut]=float(1500+j*100);p[Glide]=float(30+j*8);p[EcOn]=1;p[EcMix]=20;p[EcTime]=float(180+j*13);break;
   case 5:p[W1]=2;p[W2]=3;p[W3]=2;p[T2]=.11f+float(j)*.005f;p[ChOn]=1;p[ChMix]=35;p[ChRate]=.2f+float(j)*.04f;break;
   case 6:p[ArpOn]=1;p[ArpHost]=0;p[ArpCategory]=6;p[ArpVariation]=float(j%10);p[ArpMode]=float(j%5);p[ArpOct]=float(1+j%3);p[ArpGate]=float(40+j%5*10);p[ArpTempo]=float(90+j*4);break;
   case 7:p[AA]=float(100+j*40);p[AD]=float(500+j*80);p[FA]=float(200+j*45);p[EcOn]=1;p[EcMix]=25;p[EcTime]=float(280+j*23);p[ChOn]=1;break;
   case 8:p[W1]=2;p[W2]=2;p[R3]=3;p[FA]=float(30+j*9);p[Contour]=6;p[Cut]=float(600+j*70);p[AS]=85;break;
   case 9:p[AA]=2;p[AD]=float(80+j*16);p[AS]=0;p[FD]=float(60+j*12);p[FS]=0;p[Contour]=8;break;
   case 10:p[AA]=float(200+j*80);p[AD]=float(800+j*150);p[FA]=float(300+j*60);p[AS]=90;p[ChOn]=1;p[ChMix]=40;p[EcOn]=1;p[EcMix]=25;p[EcTime]=float(400+j*30);break;
   case 11:p[Noise]=float(1+j%6);p[Feedback]=float(j%5);p[Drift]=float(8+j);p[lfoParam(0,Depth)]=float(15+j*6);p[lfoParam(0,Rate)]=.5f+j*.7f;p[lfoParam(0,Destination)]=1;p[PhOn]=1;p[PhMix]=35;break;
  }
  // Calibration is generated offline from actual deterministic renders; never on the audio thread.
#ifdef ML_CALIBRATED_PRESETS
  p[Volume]=std::clamp(p[Volume]+mlPresetLevelCorrection[i],-48.f,0.f);
#endif
  registerSound(i,p);
 }

 }
 void prepare(double rate,int)override{sr=std::clamp(rate,8000.,192000.);effects.prepare(sr);reset();}
 void reset()override{held={};ages={};clock=0;lastPrecisePriority=-1;note=-1;key=-1;bend=wheel=0;pitch=target=60;osc={};thermalVco={};labThermal={};thermalCorrection={};ageProfile.gain=ml::AgeProfile::target(get(ml::AnalogAge),getInt(ml::CircuitProfile));for(int j=0;j<3;j++)toleranceGain[j]=std::exp2(double(get(ml::Tolerance1+j))/1200.);vintageMix=0;mixerBlend=0;mixerGain={};feedbackCircuit={};feedbackBlend=0;precisionNoise={};noiseBlend=0;filter={};ladder={};nonlinearLadder={};saturationMix=0;ladderControls={};ladderMix=0;ae={};fe={};analogAmp={};analogFilter={};vintageAmp={};vintageFilter={};contourBlend=vintageContourBlend=0;vcaBlend=0;vcaDriveSmoothed=1;outputGain=std::pow(10.f,get(ml::OutputTrim)*.05f);pink=last=lastOsc=0;driftPhase=0;hist={};rng=1234567;for(int j=0;j<5;j++)sourceGate[j]=getBool(ml::On1+j)?1.f:0.f;meterPeak=-60;meterPower=0;set(ml::PeakMeter,-60);set(ml::RmsMeter,-60);lfoPhase={};lfoOut={};for(int i=0;i<4;i++){lfoAmount[i]=get(ml::lfoParam(i,ml::Depth))*.01f;set(ml::LfoReadBase+i,0);lfoRoute[i].reset(getInt(ml::lfoParam(i,ml::Destination)));waveMorph[i].reset(getInt(ml::lfoParam(i,ml::Shape)));envRoute[i].reset(getInt(ml::adsrParam(i,ml::EnvDest)));extraEnv[i]={};envAmount[i]=get(ml::adsrParam(i,ml::EnvDepth))*.01f;set(ml::AdsrReadBase+i,0);}heldCount=0;matrix={};velocities={};matrixVelocity=matrixBend=matrixPressure=0;for(int j=0;j<16;j++)set(ml::MatrixReadBase+j,0);arp={};set(ml::ArpReadBase,0);set(ml::ArpReadBase+1,0);for(int j=0;j<32;j++)set(ml::ArpMarkerBase+j,0);effects.clear();
#ifdef MINI_LEGEND_TEST
 testMainOns=0;testMainOffs=0;
#endif
 }
 void process(mpc::ProcessContext& ctx)override{
 using namespace ml; presetBrowser();const float fs=float(sr*2);
 auto coef=[&](float ms){return 1.f-std::exp(-4.6f/(fs*.001f*std::max(ms,1.f)));};
 float a=coef(get(AA)),d=coef(get(AD)),fa=coef(get(FA)),fd=coef(get(FD)),as=get(AS)*.01f,ss=get(FS)*.01f;
 bool decay=getBool(DecayOn);float ar=decay?d:coef(3),fr=decay?fd:coef(3);
 const bool analogContours=getInt(ContourEngine)==1;
 const bool contourActive=analogContours||contourBlend!=0.f;
 const bool vintageContours=analogContours&&getInt(ContourCurve)==1;
 // Coefficients are prepared once per block, not per audio sample.
 const auto& ampTimes=ampCache.get(fs,contourActive?get(AA):1.f,contourActive?get(AD):1.f,contourActive&&decay?get(AD):3.f);
 const auto& filterTimes=filterCache.get(fs,contourActive?get(FA):1.f,contourActive?get(FD):1.f,contourActive&&decay?get(FD):3.f);
 const auto& vintageAmpTimes=contourActive?vintageAmpCache.get(fs,get(AA),get(AD),decay?get(AD):3.f,true,false):ampTimes;
 const auto& vintageFilterTimes=contourActive?vintageFilterCache.get(fs,get(FA),get(FD),decay?get(FD):3.f,true,true):filterTimes;
 float glide= get(Glide)>0?1-std::exp(-1.f/(fs*get(Glide)*.001f)):1;
 float volume=std::pow(10.f,get(Volume)*.05f)*.65f;
 float drive=1+get(Drive)*.25f,vca=1+get(VcaDrive)*.2f;
 const bool analogVca=getInt(VcaEngine)==1;
 const float trimTarget=std::pow(10.f,get(OutputTrim)*.05f);
 const float trimStep=(2.8183829f-.3548134f)/float(sr*.020);
 const float vcaDriveStep=2.f/(fs*.005f);
 float cutoff=get(Cut),res=get(Res)*.38f,cont=get(Contour)*.42f,tracking=get(Tracking)*.01f;
 float mix=get(ModMix)*.01f,drift=get(Drift)*.01f,gl=get(Feedback)*.09f;
 float v[3]={get(V1)*.1f,get(V2)*.1f,get(V3)*.1f};
 int ranges[3]={getInt(R1),getInt(R2),getInt(R3)},waves[3]={getInt(W1),getInt(W2),getInt(W3)};
 float tuning[3]={0,get(T2),get(T3)},master=get(Tune)*.01f,noiseGain=get(Noise)*.1f;
 bool track3=getBool(Track3),om=getBool(OscMod),fm=getBool(FilterMod),legato=getBool(Legato),rose=getInt(NoiseType)==1;
 float gateTarget[5];for(int j=0;j<5;j++)gateTarget[j]=getBool(On1+j)?1.f:0.f;
 const float gateStep=1.f/(fs*.005f);
 const bool precisionVco=getInt(VcoEngine)==1;
 const bool useLadder=getInt(FilterEngine)==1;
 const float ladderRamp=1.f/(fs*.020f);
 const bool compensateLadder=getInt(LadderCompensation)==1;
 const bool saturateLadder=getInt(LadderSaturation)==1;
 const bool vintageMixer=getInt(MixerEngine)==1;
 const bool calibratedMixer=getInt(MixerCalibration)==1;
 const bool analogFeedback=getInt(FeedbackEngine)==1;
 const bool usePrecisionNoise=getInt(NoiseEngine)==1;
 if(usePrecisionNoise||noiseBlend!=0.f)precisionNoise.configure(fs);
 const double feedbackDcAlpha=-std::expm1(-2.*3.14159265358979323846*15./fs);
 const double feedbackLowAlpha=-std::expm1(-2.*3.14159265358979323846*6000./fs);
 const double feedbackGainAlpha=-std::expm1(-1./(fs*.005));
 const float mixerAlpha=1.f-std::exp(-1.f/(fs*.005f));
 const std::array<double,4> mixerTargets{MixerGain::taper(v[0]),MixerGain::taper(v[1]),MixerGain::taper(v[2]),MixerGain::taper(noiseGain)};
 const float ladderAlpha=1.f-std::exp(-1.f/(fs*.005f));
 const float vcoRamp=1.f/(fs*.010f);
 const int behaviour=std::clamp(getInt(VcoBehaviour),0,2);
 const bool vintage=getInt(VcoCharacter)==1;
 const float depthCents=get(Drift),thermalStep=40.f/(fs*.030f);
 const auto ageTarget=AgeProfile::target(get(AnalogAge),getInt(CircuitProfile));
 const double labHeat=get(HeatDepth),labWander=get(WanderDepth),labAge=std::clamp(double(get(AnalogAge))*.01,0.,1.);
 std::array<double,3> toleranceTarget{};
 for(int j=0;j<3;j++)toleranceTarget[j]=std::exp2(double(get(Tolerance1+j))/1200.);
 const double toleranceStep=(std::exp2(20./1200.)-std::exp2(-20./1200.))/(fs*.030);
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
 std::array<std::array<double,3>,4> envDelta{};
 for(int j=0;j<4;j++)envDelta[j]=ModEnvelope::increments(sr,ec[j].a,ec[j].d,ec[j].r);
 const float routeAlpha=float(-std::expm1(-1./(sr*.01)));
 const float amountStep=1.f/float(sr*.01);
 struct MatrixConfig{int slot,src,dest;float depth;};
 MatrixConfig active[16];int activeCount=0;
 for(int j=0;j<16;j++){
  float depth=getBool(matrixParam(j,MatrixOn))?get(matrixParam(j,MatrixDepth))*.01f:0.f;
  if(depth!=0||matrix[j].tail())active[activeCount++]={j,std::clamp(getInt(matrixParam(j,MatrixSource)),0,matrixSources-1),std::clamp(getInt(matrixParam(j,MatrixDest)),0,matrixDests-1),depth};
 }
 const bool arpOn=getBool(ArpOn),arpHold=getBool(ArpHold),arpHost=getBool(ArpHost),arpRepeatable=getBool(ArpRandomRepeatable),arpPrecise=getBool(ArpPreciseClock),arpLinked=getBool(ArpLinkedGlide),arpSyncPattern=getBool(ArpSyncPattern),arpChordHold=getBool(ArpChordHold);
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
 const bool preciseNotes=getInt(NoteEngine)==1;
  if(preciseNotes){
   const int priority=getInt(Priority);
   if(lastPrecisePriority!=priority){
    int old=key;select(legato,true);
    if(key>=0&&old!=key&&!legato)for(auto& env:extraEnv)env.on();
    if(key>=0)matrixVelocity=velocities[key/128][key%128]/127.f;
    lastPrecisePriority=priority;
   }
  }else lastPrecisePriority=-1;
  auto dispatch=[&](const mpc::MidiEvent& e){
   if(preciseNotes){
    const int old=key;
    if(e.isNoteOn()){
     const int pressed=e.channel()*128+e.note();
     velocities[e.channel()][e.note()]=uint8_t(e.velocity());
     if(!held[e.channel()][e.note()])++heldCount;
     midi(e,legato,true);
     if(key==pressed){
      for(int j=0;j<4;j++){
       if(lc[j].retrig&&!lc[j].locked)lfoPhase[j]=0.;
       if(old<0||!legato||ec[j].retrig)extraEnv[j].on();
      }
     }
    }else if(e.isNoteOff()){
     if(!held[e.channel()][e.note()])return;
     if(heldCount>0)--heldCount;
     midi(e,legato,true);
     if(key<0)for(auto& env:extraEnv)env.off();
     else if(key!=old&&!legato)for(auto& env:extraEnv)env.on();
    }else if(e.isAllNotesOff()){
     heldCount=0;for(auto& env:extraEnv)env.off();midi(e,legato,true);
    }else midi(e,legato,true);
    if(key>=0)matrixVelocity=velocities[key/128][key%128]/127.f;
    if(e.isPitchBend())matrixBend=e.pitchBend()/8192.f;
    if(e.isAftertouch())matrixPressure=e.data[1]/127.f;
    return;
   }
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
  if(arpHold!=arp.wasHold||arpChordHold!=arp.previousChordHold){arp.rebuild(arpHold);arp.wasHold=arpHold;arp.previousChordHold=arpChordHold;}
  const bool configChange=arpSyncPattern!=arp.previousSyncPattern||arpLinked!=arp.previousLinkedGlide||arpPrecise!=arp.previousPreciseClock||(!arpSyncPattern&&(category!=arp.previousCategory||variation!=arp.previousVariation))||arpMode!=arp.previousMode||arpLength!=arp.previousLength||arpOct!=arp.previousOct||divisionIndex!=arp.previousDiv||swing!=arp.previousSwing||root!=arp.previousRoot;
  const bool seek=arpLocked&&(!arp.wasLocked||std::abs(ctx.transport.ppqPos-arp.previousEnd)>std::max(arpInc*2,1e-6));
  if(!arpLocked&&arp.wasLocked){arp.beats=arp.previousEnd;arp.beatError=0;}
  arp.previousLinkedGlide=arpLinked;arp.previousSyncPattern=arpSyncPattern;
  if(arpPrecise!=arp.previousPreciseClock){arp.beatError=0;arp.previousPreciseClock=arpPrecise;}
  if(configChange||seek||arpLocked!=arp.wasLocked||arpStopped!=arp.wasStopped){
   releaseArp();arp.lastStep=-9223372036854775807LL;arp.glide=false;arp.previousSounded=false;
  }
  const bool applyNow=!arpSyncPattern||configChange||seek||arpLocked!=arp.wasLocked||arpStopped!=arp.wasStopped||arpStopped||arp.count==0||arp.activeCategory<0;
  if(applyNow||(!arp.pendingPattern&&arp.activeCategory==category&&arp.activeVariation==variation)){
   std::copy_n(pattern,32,arp.activePattern.begin());arp.activeCategory=category;arp.activeVariation=variation;arp.pendingPattern=false;
  }else{
   arp.pendingPattern=arp.activeCategory!=category||arp.activeVariation!=variation;
   if(!arp.pendingPattern)std::copy_n(pattern,32,arp.activePattern.begin());
  }
  arp.previousCategory=category;arp.previousVariation=variation;arp.previousMode=arpMode;arp.previousLength=arpLength;arp.previousOct=arpOct;arp.previousDiv=divisionIndex;arp.previousSwing=swing;arp.previousRoot=root;arp.wasStopped=arpStopped;
  arp.wasLocked=arpLocked;
  if(arpLocked)arp.previousEnd=ctx.transport.ppqPos+ctx.numFrames*arpInc;
 }
 const bool fxBypass=getBool(FxBypass);
 const int fxOrder=getInt(FxOrder);
 FxConfig fx[8];
 auto pct=[&](int p){return get(p)*.01f;};
 fx[0].on=getBool(ChOn);fx[0].rate=get(ChRate);fx[0].depth=pct(ChDepth);fx[0].delay=get(ChDelay);fx[0].width=pct(ChWidth);fx[0].mix=pct(ChMix);
 fx[1].on=getBool(EcOn);fx[1].rate=.47f;fx[1].width=.2f;fx[1].delay=get(EcTime);fx[1].feedback=pct(EcFeedback);fx[1].sat=pct(EcSat);fx[1].wow=pct(EcWow);fx[1].flutter=pct(EcFlutter);fx[1].mix=pct(EcMix);
 const int echoSync=getInt(EcSync);if(echoSync>0)fx[1].delay=float(std::clamp(60000./std::clamp(bpm,20.,400.)*divisionBeats(echoSync-1),20.,2000.));
 fx[2].on=getBool(PhOn);fx[2].stages=2+2*std::clamp(getInt(PhStages),0,3);fx[2].rate=get(PhRate);fx[2].depth=pct(PhDepth);fx[2].feedback=pct(PhFeedback);fx[2].width=.5f;fx[2].mix=pct(PhMix);
 fx[3].on=getBool(FlOn);fx[3].rate=get(FlRate);fx[3].depth=pct(FlDepth);fx[3].feedback=pct(FlFeedback);fx[3].delay=get(FlDelay);fx[3].width=.5f;fx[3].mix=pct(FlMix);
 auto dbGain=[](float db){return std::pow(10.f,db*.05f);};
 auto msCoeff=[&](float ms){return float(-std::expm1(-1000./(sr*ms)));};
 auto hzCoeff=[&](float hz){return float(-std::expm1(-2*pi*std::min(double(hz),sr*.45)/sr));};
 fx[4].on=getBool(SatOn);fx[4].mix=pct(SatMix);fx[4].drive=dbGain(get(SatDrive));fx[4].output=dbGain(get(SatOutput));fx[4].tone=hzCoeff(500.f*std::exp2(5.f*pct(SatTone)));
 fx[5].on=getBool(EqOn);fx[5].mix=pct(EqMix);fx[5].lowGain=dbGain(get(EqLow));fx[5].midGain=dbGain(get(EqMid));fx[5].highGain=dbGain(get(EqHigh));fx[5].lowCoeff=hzCoeff(get(EqLowFreq));fx[5].highCoeff=hzCoeff(get(EqHighFreq));
 fx[6].on=getBool(CoOn);fx[6].mix=pct(CoMix);fx[6].threshold=dbGain(get(CoThreshold));fx[6].ratio=get(CoRatio);fx[6].attackCoeff=msCoeff(get(CoAttack));fx[6].releaseCoeff=msCoeff(get(CoRelease));fx[6].makeup=dbGain(get(CoMakeup));
 fx[7].on=getBool(LiOn);fx[7].mix=pct(LiMix);fx[7].ceiling=dbGain(get(LiCeiling));fx[7].drive=dbGain(get(LiInput));fx[7].releaseCoeff=msCoeff(get(LiRelease));
 bool fxActive=false;for(auto& x:fx)fxActive|=x.on&&x.mix>0;
 fxActive=(!fxBypass&&fxActive)||effects.running();
 float blockPeak=0;double sumSquares=0;
 int event=0;
 for(int i=0;i<ctx.numFrames;i++){
 while(event<ctx.numMidiEvents&&ctx.midi[event].sampleOffset<=i){
  const auto& e=ctx.midi[event++];
  if(arpOn&&(e.isNoteOn()||e.isNoteOff()||e.isAllNotesOff())){
   if(e.isAllNotesOff()){releaseArp();dispatch(e);}
   arp.input(e,arpHold,arpChordHold);
  }else dispatch(e);
 }
 if(arpOn){
  if(arp.count==0||arpStopped){releaseArp();arp.step=-1;arp.previousSounded=false;arp.lastStep=-9223372036854775807LL;}
  else{
   double pos=arpLocked?ctx.transport.ppqPos+i*arpInc:arp.beats;
   auto loc=arpPrecise?arpPositionPrecise(pos,arpDiv,swing,arpInc):arpPosition(pos,arpDiv,swing);
   if(loc.index!=arp.lastStep){
    bool had=arp.previousSounded;float from=pitch;arp.previousSounded=false;
    const bool consecutive=arp.lastStep==loc.index-1;
    const int nextStep=int((loc.index%arpLength+arpLength)%arpLength);
    if(arpSyncPattern&&arp.pendingPattern&&nextStep==0){
     std::copy_n(pattern,32,arp.activePattern.begin());arp.activeCategory=category;arp.activeVariation=variation;arp.pendingPattern=false;
    }
    const auto& st=arp.activePattern[nextStep];
    // Ties are incoming GLISSÉ steps; keep one internal MIDI voice held.
    const bool tie=arpLinked&&consecutive&&arp.generated>=0&&st.on&&st.glide&&key==arp.generated&&heldCount==1&&held[0][arp.generated];
    if(!tie)releaseArp();
    arp.lastStep=loc.index;arp.step=nextStep;
    arp.glide=st.glide&&had;
    const auto& following=arpSyncPattern&&arp.pendingPattern&&arp.step==arpLength-1?pattern[0]:arp.activePattern[(arp.step+1)%arpLength];
    const double duration=arpLinked&&following.on&&following.glide?1.:gate*st.hold;
    if(st.on&&loc.fraction<duration){
     int n=arp.choose(loc.index,arpMode,arpOct,arpRepeatable);
     if(n>=0){
      const int velocity=st.velocity;
      const int next=std::clamp(n+st.transpose+(root?root-1-int(arp.notes[0]):0),0,127);
      if(tie){
       // Atomic voice retarget: no note off/on, no main or modulation retrigger.
       held[0][arp.generated]=false;held[0][next]=true;
       velocities[0][next]=uint8_t(velocity);ages[0][next]=++this->clock;
       key=note=next;target=float(next);matrixVelocity=velocity/127.f;
      }else dispatch(mpc::MidiEvent::noteOn(0,next,velocity));
      arp.generated=next;arp.previousSounded=true;
      if(arp.glide)pitch=from;
      arp.gainTarget=float(velocity)/100.f*(st.accent?1.25f:1.f);
      if(!tie)arp.gain=arp.gainTarget;
     }else releaseArp();
    }else releaseArp();
   }
   if(arp.step>=0){
    const auto& following=arpSyncPattern&&arp.pendingPattern&&arp.step==arpLength-1?pattern[0]:arp.activePattern[(arp.step+1)%arpLength];
    const double duration=arpLinked&&following.on&&following.glide?1.:gate*arp.activePattern[arp.step].hold;
    if(loc.fraction>=duration)releaseArp();
   }
   if(arpLinked&&arp.gain!=arp.gainTarget){
    const float step=1.6f/float(sr*.005);
    arp.gain=approach(arp.gain,arp.gainTarget,step);
   }
   if(!arpLocked)arp.advance(arpInc,arpPrecise);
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
  const float value=extraEnv[j].stepPrepared(cfg.s,envDelta[j]);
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
 ageProfile.step(ageTarget,fs);
 labThermal.step(fs,labHeat,labWander,labAge);
 for(int j=0;j<5;j++){float delta=gateTarget[j]-sourceGate[j];sourceGate[j]+=std::clamp(delta,-gateStep,gateStep);}
 pitch+=(target-pitch)*(arpOn&&arp.glide?stepGlide:glide);
 if(analogContours&&contourBlend==0.f){analogAmp.sync(ae);analogFilter.sync(fe);vintageAmp.sync(ae);vintageFilter.sync(fe);vintageContourBlend=0.f;}
 float env=ae.step(a,d,as,ar),fenv=fe.step(fa,fd,ss,fr);
 if(analogContours||contourBlend!=0.f){
  float amp=analogAmp.step(ampTimes,as),filterEnv=analogFilter.step(filterTimes,ss);
   const float va=vintageAmp.step(vintageAmpTimes,as),vf=vintageFilter.step(vintageFilterTimes,ss);
   vintageContourBlend=approach(vintageContourBlend,vintageContours?1.f:0.f,ladderRamp);
   if(vintageContourBlend!=0.f){
    amp=vintageContourBlend==1.f?va:amp+(va-amp)*vintageContourBlend;
    filterEnv=vintageContourBlend==1.f?vf:filterEnv+(vf-filterEnv)*vintageContourBlend;
   }
  contourBlend=approach(contourBlend,analogContours?1.f:0.f,ladderRamp);
  if(contourBlend!=0.f){
   env=contourBlend==1.f?amp:env+(amp-env)*contourBlend;
   fenv=contourBlend==1.f?filterEnv:fenv+(filterEnv-fenv)*contourBlend;
  }
 }
 rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
 float white=float(double(rng)/4294967295.0*2.0-1.0);
 pink+=.035f*(white-pink);float noise=rose?std::clamp(pink*3.f,-1.f,1.f):white;
 if(usePrecisionNoise||noiseBlend!=0.f){
  const float precise=precisionNoise.step(white,rose);
  noiseBlend=approach(noiseBlend,usePrecisionNoise?1.f:0.f,ladderRamp);
  if(noiseBlend!=0.f)noise=noiseBlend==1.f?precise:noise+(precise-noise)*noiseBlend;
 }
 driftPhase+=.37f/fs;if(driftPhase>=1)driftPhase-=1;
 float m=wheel*((1-mix)*lastOsc+mix*noise);
 float x=0;
 double analogSum=0;
 const bool mixerActive=vintageMixer||mixerBlend!=0.f;
 if(mixerActive&&(calibratedMixer||mixerGain.blend!=0.f))mixerGain.step(mixerTargets,calibratedMixer,mixerAlpha,ladderRamp);
 else if(!mixerActive&&mixerGain.initialized)mixerGain={};
 const bool thermalActive=behaviour==2&&depthCents>0;
 const auto thermal=thermalVco.step(fs,thermalActive);
 vintageMix=approach(vintageMix,vintage?1.f:0.f,vcoRamp);
 for(int j=0;j<3;j++){
 float nt=(j==2&&!track3)?60.f:pitch+bend;
 if(om&&j!=2)nt+=m*3;
 if(pitchMod!=0)nt+=pitchMod;
 float wobble=drift*std::sin(2*pi*(driftPhase*(j+1)+.27f*j));
 float freq=ranges[j]==0? .7f*std::exp2((nt-60+tuning[j])/12.f):440.f*std::exp2((nt-69+master+tuning[j]+12*(ranges[j]-3)+wobble)/12.f);
 float oldD=freq/fs;
 double preciseD=double(oldD);
 // Avoid thermal correction work for the steady neutral path.
 if(behaviour!=0||thermalCorrection[j]!=0.f)
  preciseD=thermalIncrement(oldD,thermalCorrection[j],behaviour,ranges[j]==0?0.f:wobble*100.f,thermal[j],depthCents,thermalStep);
 if(vintageMix!=0.f&&(precisionVco||osc[j].mix!=0.f)){
  // LO responds to master tune in Vintage; untracked OSC3 is isolated
  // from keyboard pitch, bend and matrix pitch (but keeps its own tune).
  const float shift=(ranges[j]==0?master:0.f)-(j==2&&!track3?pitchMod:0.f);
  if(shift!=0.f)preciseD*=std::exp2(double(vintageMix*shift)/12.);
 }
 // Static component offset is independent of drift, pitch bend and VCO mode.
 if(toleranceGain[j]!=toleranceTarget[j])toleranceGain[j]+=std::clamp(toleranceTarget[j]-toleranceGain[j],-toleranceStep,toleranceStep);
 if(toleranceGain[j]!=1.){oldD=float(double(oldD)*toleranceGain[j]);preciseD*=toleranceGain[j];}
 if(ageProfile.gain[j]!=1.){oldD=float(double(oldD)*ageProfile.gain[j]);preciseD*=ageProfile.gain[j];}
 if(labThermal.ratio[j]!=1.){oldD=float(double(oldD)*labThermal.ratio[j]);preciseD*=labThermal.ratio[j];}
 float z=osc[j].next(oldD,waves[j],precisionVco,vcoRamp,preciseD,vintageMix);if(j==2)lastOsc=z;x+=z*v[j]*sourceGate[j];
 if(mixerActive)analogSum+=AnalogMixer::channel(double(z)*mixerGain.gain(v[j],j)*sourceGate[j],j);
 }
 // Keep the old float and double arithmetic when the new return is off.
 float returnFloat=gl*last;
 double returnDouble=double(gl)*last;
 if(analogFeedback||feedbackBlend!=0.f){
  if(analogFeedback&&feedbackBlend==0.f)feedbackCircuit={};
  const double coloredReturn=feedbackCircuit.step(last,gl,feedbackDcAlpha,feedbackLowAlpha,feedbackGainAlpha);
  feedbackBlend=approach(feedbackBlend,analogFeedback?1.f:0.f,ladderRamp);
  if(feedbackBlend!=0.f){
   returnFloat=feedbackBlend==1.f?float(coloredReturn):returnFloat+(float(coloredReturn)-returnFloat)*feedbackBlend;
   returnDouble=feedbackBlend==1.f?coloredReturn:returnDouble+(coloredReturn-returnDouble)*feedbackBlend;
  }
 }
 x=clip(effectiveDrive*(x+noiseGain*noise*sourceGate[3]+returnFloat*sourceGate[4])*.45f);
 if(mixerActive){
  analogSum+=AnalogMixer::channel(mixerGain.gain(noiseGain,3)*noise*sourceGate[3],3);
  analogSum+=AnalogMixer::channel(returnDouble*sourceGate[4],4);
  const float colored=AnalogMixer::bus(analogSum*mixerGain.headroom(),effectiveDrive);
  mixerBlend=approach(mixerBlend,vintageMixer?1.f:0.f,ladderRamp);
  if(mixerBlend!=0.f)x=mixerBlend==1.f?colored:x+(colored-x)*mixerBlend;
 }
 const float cutoffFactor=std::exp2(cont*fenv+tracking*(pitch-60)/12.f+(fm?m*3.f:0)+cutoffMod);
 float hz=std::clamp(cutoff*cutoffFactor,20.f,fs*.18f);
 float g=1-std::exp(-2*pi*hz/fs);
 float stage=clip(x-effectiveRes*filter[3]);
 for(auto& st:filter){st+=g*(clip(stage)-clip(st));stage=st;}
 if(useLadder||ladderMix!=0.f){
  if(useLadder&&ladderMix==0.f){ladder={};nonlinearLadder={};saturationMix=0;ladderControls={};}
  ladderControls.step(cutoff,res,compensateLadder,ladderAlpha,ladderRamp);
  const float ladderHz=std::clamp(ageProfile.gain[3]==1.?ladderControls.cutoff*cutoffFactor:float(double(ladderControls.cutoff*cutoffFactor)*ageProfile.gain[3]),20.f,fs*.18f);
  const float k=std::clamp(ladderControls.res+std::clamp(modulation[3],-2.f,2.f)*1.9f,0.f,3.8f);
  double linear=ladder.step(x,ladderHz,k,fs);
  if(saturateLadder||saturationMix!=0.f){
   if(saturateLadder&&saturationMix==0.f)nonlinearLadder={};
   const double colored=nonlinearLadder.step(x,ladder.G,k);
   saturationMix=approach(saturationMix,saturateLadder?1.f:0.f,ladderRamp);
   if(saturationMix!=0.f)linear=saturationMix==1.f?colored:linear+(colored-linear)*saturationMix;
  }
  const float filtered=float(linear*LadderControls::compensation(k,ladderControls.comp));
  ladderMix=approach(ladderMix,useLadder?1.f:0.f,ladderRamp);
  if(ladderMix!=0.f)stage=ladderMix==1.f?filtered:stage+(filtered-stage)*ladderMix;
 }
 // Keep the exact legacy expression when the optional VCA is disabled.
  if(analogVca||vcaBlend!=0.f){
   if(analogVca&&vcaBlend==0.f)vcaDriveSmoothed=vca;
   vcaDriveSmoothed=approach(vcaDriveSmoothed,vca,vcaDriveStep);
   vcaBlend=approach(vcaBlend,analogVca?1.f:0.f,ladderRamp);
   const float colored=AnalogVca::step(stage,env,ageProfile.gain[4]==1.?vcaDriveSmoothed:float(vcaDriveSmoothed*ageProfile.gain[4]));
   if(vcaBlend==1.f)last=colored*volume;
   else {
    const float legacy=clip(stage*env*vca);
    last=(vcaBlend==0.f?legacy:legacy+(colored-legacy)*vcaBlend)*volume;
   }
  }else last=clip(stage*env*vca)*volume;
 if(ampMod!=1.f)last*=ampMod;
 // Seven-tap halfband-like FIR; fixed short decimator, not final oversampling certification.
 for(int k=6;k>0;--k)hist[k]=hist[k-1];hist[0]=last;
 output=(-.0456359f*(hist[0]+hist[6])+.2956359f*(hist[2]+hist[4])+.5f*hist[3]);
 }
 if(arpOn)output*=arp.gain;
 output=std::clamp(output,-1.f,1.f);
 if(outputGain!=trimTarget)outputGain=approach(outputGain,trimTarget,trimStep);
 if(fxActive){
  auto y=effects.process({output,output},fx,fxOrder,fxBypass);
  y.l=std::clamp(y.l,-1.f,1.f);y.r=std::clamp(y.r,-1.f,1.f);
  if(ctx.numOutputs==1)y.l=y.r=(y.l+y.r)*.5f;
  if(outputGain!=1.f){y.l=std::clamp(y.l*outputGain,-1.f,1.f);y.r=std::clamp(y.r*outputGain,-1.f,1.f);}
  for(int ch=0;ch<ctx.numOutputs;ch++)ctx.outputs[ch][i]=ch%2?y.r:y.l;
  if(ctx.numOutputs>0){blockPeak=std::max(blockPeak,std::max(std::abs(y.l),std::abs(y.r)));sumSquares+=(double(y.l)*y.l+double(y.r)*y.r)*.5;}
 }else{
  if(outputGain!=1.f)output=std::clamp(output*outputGain,-1.f,1.f);
  for(int ch=0;ch<ctx.numOutputs;ch++)ctx.outputs[ch][i]=output;
  if(ctx.numOutputs>0){blockPeak=std::max(blockPeak,std::abs(output));sumSquares+=double(output)*output;}
 }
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
#ifdef MINI_LEGEND_TEST
 // Read actual integrated phase for offline calibration; not present in the plugin binary.
 double testVcoPhase(int j)const{return osc[j].precision.phase;}
 double testToleranceGain(int j)const{return toleranceGain[j];}
 double testAgeGain(int j)const{return ageProfile.gain[j];}
 double testLabThermalRatio(int j)const{return labThermal.ratio[j];}
 double testLabThermalSeconds()const{return labThermal.seconds;}
 double testLadderHz()const{return ladder.lastHz;}
 double testLadderK()const{return ladder.lastK;}
 uint64_t testLadderRecoveries()const{return ladder.recoveries;}
 uint64_t testNonlinearRecoveries()const{return nonlinearLadder.recoveries;}
 uint64_t testFeedbackRecoveries()const{return feedbackCircuit.recoveries;}
 float testContourValue(int j)const{return j==0?analogAmp.value:analogFilter.value;}
 int testContourStage(int j)const{return j==0?analogAmp.stage:analogFilter.stage;}
 float testVintageValue(int j)const{return j==0?vintageAmp.value:vintageFilter.value;}
 int testVintageStage(int j)const{return j==0?vintageAmp.stage:vintageFilter.stage;}
 double testVintageProgress(int j)const{return j==0?vintageAmp.progress:vintageFilter.progress;}
 float testVcaBlend()const{return vcaBlend;}
 float testVcaDrive()const{return vcaDriveSmoothed;}
 float testOutputGain()const{return outputGain;}
 int testSelectedKey()const{return key;}
 int testHeldCount()const{return heldCount;}
 double testArpBeats()const{return arp.beats;}
 double testArpHostEnd()const{return arp.previousEnd;}
 int64_t testArpStepIndex()const{return arp.lastStep;}
 float testArpGain()const{return arp.gain;}
 int testArpGenerated()const{return arp.generated;}
 int testArpActiveCategory()const{return arp.activeCategory;}
 int testArpActiveVariation()const{return arp.activeVariation;}
 bool testArpPending()const{return arp.pendingPattern;}
 int testArpChordCount()const{return arp.count;}
 int testArpPhysicalCount()const{return arp.physical;}
 float testArpVelocity()const{return matrixVelocity;}
 float testPitch()const{return pitch;}
 float testTarget()const{return target;}
 uint64_t testTriggerCount()const{return testMainOns;}
 uint64_t testReleaseCount()const{return testMainOffs;}
 double testExtraProgress(int j)const{return extraEnv[j].progress;}
 int testExtraStage(int j)const{return extraEnv[j].stage;}
 double testMatrixGain(int j,int dest)const{return matrix[j].gains[dest];}
 float testDirectWeight(int j,int dest,bool envelope)const{return envelope?envRoute[j].weights[dest]:lfoRoute[j].weights[dest];}
#endif
 void saveExtraState(std::vector<uint8_t>& out)override{
  out.insert(out.end(),{'M','L','A','B',1});
  for(int s=0;s<2;s++){
   out.push_back(abValid[s].load(std::memory_order_acquire)?1:0);
   for(auto& x:abSlots[s]){float v=x.load(std::memory_order_relaxed);uint32_t bits;std::memcpy(&bits,&v,4);for(int k=0;k<4;k++)out.push_back(uint8_t(bits>>(8*k)));}
  }
 }
 void loadExtraState(const uint8_t* data,size_t n)override{
  for(auto& v:abValid)v.store(false,std::memory_order_release);
  // Rebase after publication of the decoded snapshots (also on malformed input).
  struct RebaseOnExit {std::atomic<bool>& flag;~RebaseOnExit(){flag.store(true,std::memory_order_release);}} rebase{abRebase};
  if(!data||n!=5+2*(1+4*ml::PresetCategory)||std::memcmp(data,"MLAB",4)!=0||data[4]!=1)return;
  size_t pos=5;
  for(int s=0;s<2;s++){
   // Only the two canonical validity bytes are accepted; corrupted flags cannot enable a snapshot.
   bool valid=data[pos++]==1;
   for(auto& x:abSlots[s]){uint32_t bits=0;for(int k=0;k<4;k++)bits|=uint32_t(data[pos++])<<(8*k);float v;std::memcpy(&v,&bits,4);if(!std::isfinite(v)||v<0||v>1){v=0;valid=false;}x.store(v,std::memory_order_relaxed);}
   abValid[s].store(valid,std::memory_order_release);
  }
 }
private:
 std::vector<std::vector<float>> factorySounds;
 std::array<int,201> presetFamilies{};
 std::array<std::array<std::atomic<float>,ml::PresetCategory>,2> abSlots;
 std::atomic<bool> abValid[2]{},abRebase{true};
 int activeAB=0;
 int cachedPresetCategory=-1,cachedPresetPage=-1,cachedPresetCount=0;
 std::array<int,13> cachedFavorites{};
 std::array<int,201> cachedPresetRows{};
 static bool soundParam(int i){
  using namespace ml;
  return i!=PeakMeter&&i!=RmsMeter&&!(i>=LfoReadBase&&i<AdsrBase)&&!(i>=AdsrReadBase&&i<MatrixBase)&&!(i>=MatrixReadBase&&i<ArpBase)&&!(i>=ArpReadBase&&i<ArpCategory)&&!(i>=ArpMarkerBase&&i<ArpHoldBase)&&i!=ArpSelected&&i!=ArpCopy;
 }
 void loadFactory(int i){
  if(i<0||i>=int(factorySounds.size()))return;
  for(int k=0;k<ml::PresetCategory;k++)if(soundParam(k))set(k,factorySounds[i][k]);
 }
 bool favorite(int i)const{return i>=0&&i<201&&(uint32_t(getInt(ml::FavoriteBase+i/16))&(1u<<(i%16)));}
 void presetBrowser(){
  using namespace ml;
  int ab=std::clamp(getInt(PresetAB),0,1);
  if(abRebase.exchange(false,std::memory_order_acq_rel)){activeAB=ab;cachedPresetCategory=-1;}
  if(ab!=activeAB){
   abValid[activeAB].store(false,std::memory_order_release);
   for(int k=0;k<PresetCategory;k++)if(soundParam(k))abSlots[activeAB][k].store(getNormalised(k),std::memory_order_relaxed);
   abValid[activeAB].store(true,std::memory_order_release);
   if(abValid[ab].load(std::memory_order_acquire))for(int k=0;k<PresetCategory;k++){if(soundParam(k))setNormalised(k,abSlots[ab][k].load(std::memory_order_relaxed));}
   activeAB=ab;
  }
  int category=std::clamp(getInt(PresetCategory),0,12);
  bool changed=category!=cachedPresetCategory;
  // The final word has only nine valid preset IDs (192..200). Canonicalize restored spare bits.
  for(int j=0;j<13;j++){int bits=getInt(FavoriteBase+j);const int mask=j==12?0x1ff:0xffff;int canonical=bits&mask;if(canonical!=bits)set(FavoriteBase+j,float(canonical));changed|=canonical!=cachedFavorites[j];cachedFavorites[j]=canonical;}
  auto filter=[&](){
   cachedPresetCount=0;
   for(int j=0;j<int(factorySounds.size());j++)if(category==0||(category==12?(uint32_t(cachedFavorites[j/16])&(1u<<(j%16)))!=0:presetFamilies[j]==category))cachedPresetRows[cachedPresetCount++]=j;
   cachedPresetCategory=category;
  };
  if(changed)filter();
  int pages=std::max(1,(cachedPresetCount+7)/8),page=std::clamp(getInt(PresetPage),1,pages);
  int selected=(page-1)*8+std::clamp(getInt(PresetRow),0,7);
  if(getBool(PresetLoad)){if(selected<cachedPresetCount)loadFactory(cachedPresetRows[selected]);set(PresetLoad,0);}
  if(getBool(PresetInit)){loadFactory(0);set(PresetInit,0);}
  if(getBool(PresetFavorite)){
   if(selected<cachedPresetCount){
    int i=cachedPresetRows[selected],k=i/16;
    cachedFavorites[k]=int(uint32_t(cachedFavorites[k])^(1u<<(i%16)));
    set(FavoriteBase+k,float(cachedFavorites[k]));filter();changed=true;
   }
   set(PresetFavorite,0);pages=std::max(1,(cachedPresetCount+7)/8);page=std::clamp(page,1,pages);
  }
  auto write=[&](int i,int v){if(getInt(i)!=v)set(i,float(v));};
  write(PresetPage,page);write(PresetMatches,cachedPresetCount);write(PresetPages,pages);
  if(changed||page!=cachedPresetPage){
   for(int j=0;j<8;j++){int k=(page-1)*8+j;write(PresetNames+j,k<cachedPresetCount?cachedPresetRows[k]:201);write(PresetStars+j,k<cachedPresetCount&&favorite(cachedPresetRows[k])?1:0);}
   cachedPresetPage=page;
  }
 }
 ml::Effects effects;
 ml::ArpState arp{};
 std::array<ml::MatrixRoute,16> matrix{};
 std::array<std::array<uint8_t,128>,16> velocities{};float matrixVelocity=0,matrixBend=0,matrixPressure=0;
 std::array<ml::ModEnvelope,4> extraEnv{};std::array<ml::Route,4> lfoRoute{},envRoute{};std::array<float,4> envAmount{};int heldCount=0;
 std::array<ml::WaveMorph,4> waveMorph{};
 std::array<double,4> lfoPhase{};std::array<float,4> lfoOut{},lfoAmount{};
 float meterPeak=-60;double meterPower=0;
 std::array<float,5> sourceGate{1,1,1,1,1};
 double sr=48000;std::array<ml::VcoPair,3> osc{};ml::ThermalVco thermalVco{};ml::LabThermal labThermal{};std::array<float,3> thermalCorrection{};std::array<double,3> toleranceGain{1.,1.,1.};ml::AgeProfile ageProfile{};float vintageMix=0,mixerBlend=0;ml::MixerGain mixerGain{};ml::FeedbackCircuit feedbackCircuit{};float feedbackBlend=0;ml::PrecisionNoise precisionNoise{};float noiseBlend=0;std::array<float,4> filter{};ml::Ladder ladder{};ml::NonlinearLadder nonlinearLadder{};float saturationMix=0;ml::LadderControls ladderControls{};float ladderMix=0;std::array<float,7> hist{};
 std::array<std::array<bool,128>,16> held{};std::array<std::array<uint64_t,128>,16> ages{};uint64_t clock=0;uint32_t rng=1234567;int lastPrecisePriority=-1;
 int note=-1,key=-1;float pitch=60,target=60,bend=0,wheel=0,pink=0,last=0,lastOsc=0,driftPhase=0;ml::Env ae{},fe{};ml::AnalogContour analogAmp{},analogFilter{},vintageAmp{},vintageFilter{};float contourBlend=0,vintageContourBlend=0,vcaBlend=0,vcaDriveSmoothed=1,outputGain=1;
 ml::ContourCache ampCache{},filterCache{},vintageAmpCache{},vintageFilterCache{};
 #ifdef MINI_LEGEND_TEST
 uint64_t testMainOns=0,testMainOffs=0;
#endif
 void mainOn(){
  ae.on();fe.on();analogAmp.on();analogFilter.on();vintageAmp.on();vintageFilter.on();
#ifdef MINI_LEGEND_TEST
  ++testMainOns;
#endif
 }
 void mainOff(){
  ae.off();fe.off();analogAmp.off();analogFilter.off();vintageAmp.off();vintageFilter.off();
#ifdef MINI_LEGEND_TEST
  ++testMainOffs;
#endif
 }
 void select(bool legato,bool precise=false,int pressed=-1){
 using namespace ml;
 int chosen=-1,nn=-1;uint64_t newest=0;int mode=getInt(Priority);
 for(int ch=0;ch<16;ch++)for(int n=0;n<128;n++)if(held[ch][n]){
 if(chosen<0||(mode==0&&n<nn)||(mode==1&&n>nn)||(mode==2&&ages[ch][n]>newest)||(precise&&n==nn&&ages[ch][n]>newest)){chosen=ch*128+n;nn=n;newest=ages[ch][n];}}
 if(chosen<0){if(key>=0)mainOff();key=-1;note=-1;return;}
 if(chosen!=key){bool fresh=key<0;if(fresh)pitch=float(nn);target=float(nn);if(fresh||!legato)mainOn();key=chosen;note=nn;}
  else if(precise&&!legato&&pressed==chosen)mainOn();
 }
 void midi(const mpc::MidiEvent& e,bool legato,bool precise=false){
 using namespace ml;
 if(e.isNoteOn()){held[e.channel()][e.note()]=true;ages[e.channel()][e.note()]=++clock;select(legato,precise,e.channel()*128+e.note());}
 else if(e.isNoteOff()){held[e.channel()][e.note()]=false;select(legato,precise);}
 else if(e.isAllNotesOff()){held={};key=-1;note=-1;mainOff();}
 else if(e.isPitchBend())bend=e.pitchBend()*get(BendRange)/8192.f;
 else if(e.isController()&&e.controller()==1)wheel=e.controllerValue()/127.f;
 }
};
#if !defined(MINI_LEGEND_TEST) && !defined(MINI_LEGEND_EMBEDDED)
MPC_PLUGIN_ENTRY(MiniLegend)
#endif
