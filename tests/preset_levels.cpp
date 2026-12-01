#define MINI_LEGEND_TEST
#include "../plugins/MiniLegend/src/MiniLegend.cpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
using namespace ml;
struct Measurement {double rms=0,peak=0;};
Measurement measure(MiniLegend& s,int preset,int rate){
 double power=0,peak=0;uint64_t frames=0;
 s.prepare(rate,128);
 for(int note:{36,48,60}){
  s.setProgram(preset);s.reset();
  float l[128],r[128];float* out[]={l,r};
  mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=128;c.sampleRate=rate;
  auto on=mpc::MidiEvent::noteOn(0,note,100);c.midi=&on;c.numMidiEvents=1;
  for(int b=0;b<rate*3/4/128;b++){
   s.process(c);c.numMidiEvents=0;
   for(int i=0;i<128;i++){
    if(!std::isfinite(l[i])||!std::isfinite(r[i])||std::abs(l[i])>1||std::abs(r[i])>1)throw std::runtime_error("invalid sample");
    peak=std::max(peak,double(std::max(std::abs(l[i]),std::abs(r[i]))));
    power+=(double(l[i])*l[i]+double(r[i])*r[i])*.5;frames++;
   }
  }
 }
 return {std::sqrt(power/std::max(uint64_t(1),frames)),peak};
}
double db(double x){return 20*std::log10(std::max(1e-12,x));}
int main(int argc,char** argv){
 if(argc!=3)return 1;
 MiniLegend s;if(s.numPrograms()!=201)return 2;
 std::ofstream csv(argv[2]);if(!csv)return 3;
 csv<<"program,name,rate_hz,rms_dbfs,peak_dbfs,correction_db\n"<<std::fixed<<std::setprecision(4);
#ifdef ML_CALIBRATION_PASS
 std::ofstream header(argv[1]);if(!header)return 4;
 header<<"#pragma once\n// Generated from native three-note render; historic presets unchanged.\nstatic constexpr float mlPresetLevelCorrection[201]={\n"<<std::fixed<<std::setprecision(2);
 for(int p=0;p<201;p++){
  auto m=measure(s,p,48000);if(m.rms<=1e-8)return 5;
  // Bounded gain adjustment, target -24 dBFS RMS and prefer -3 dBFS peak headroom.
  double gain=p<4?0:std::clamp(std::min(-24-db(m.rms),-3-db(m.peak)),-6.,6.);
  gain=std::round(gain*10)/10;
  header<<gain<<"f"<<(p==200?"\n":",\n");
  csv<<p<<",\""<<s.programName(p)<<"\",48000,"<<db(m.rms)<<","<<db(m.peak)<<","<<gain<<"\n";
 }
 header<<"};\n";
#else
#ifndef ML_CALIBRATED_PRESETS
 std::cerr<<"missing generated calibration header\n";return 6;
#else
 for(int rate:{44100,48000,96000})for(int p=0;p<201;p++){
  auto m=measure(s,p,rate);if(m.rms<=1e-8){std::cerr<<"silent "<<p<<" at "<<rate<<"\n";return 7;}
  if(std::abs(mlPresetLevelCorrection[p])>6||(p<4&&mlPresetLevelCorrection[p]!=0))return 8;
  csv<<p<<",\""<<s.programName(p)<<"\","<<rate<<","<<db(m.rms)<<","<<db(m.peak)<<","<<mlPresetLevelCorrection[p]<<"\n";
 }
#endif
#endif
 if(!csv)return 9;
 std::cout<<"PASS preset levels: "<<s.numPrograms()<<" programs, three notes per program\n";
}
