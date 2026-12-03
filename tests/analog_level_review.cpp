// Reuse the production configuration and host harness of the final qualification.
#define main contour_final_main
#include "contour_final.cpp"
#undef main
#include <filesystem>
void ablation(MiniLegend& p,int mode){
 config(p,mode==0?0:7);
 switch(mode){
  case 2:p.set(VcoEngine,0);p.set(VcoBehaviour,0);p.set(VcoCharacter,0);break;
  case 3:p.set(FilterEngine,0);p.set(LadderSaturation,0);p.set(LadderCompensation,0);break;
  case 4:p.set(MixerEngine,0);p.set(MixerCalibration,0);break;
  case 5:p.set(FeedbackEngine,0);break;
  case 6:p.set(NoiseEngine,0);break;
  case 7:p.set(ContourEngine,0);p.set(ContourCurve,0);break;
  case 8:p.set(VcaEngine,0);break;
  case 9:p.set(NoteEngine,0);break;
 }
}
void le(std::ofstream& f,uint32_t v,int n){for(int i=0;i<n;i++)f.put(char((v>>(8*i))&255));}
void wav24(const std::string& path,const std::vector<float>& data,double gain){
 std::ofstream f(path,std::ios::binary);check(bool(f),"level WAV open");
 f.write("RIFF",4);le(f,uint32_t(36+data.size()*3),4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,2,2);
 le(f,48000,4);le(f,288000,4);le(f,6,2);le(f,24,2);f.write("data",4);le(f,uint32_t(data.size()*3),4);
 for(float x:data){double v=x*gain;check(std::isfinite(v)&&std::abs(v)<=1,"level WAV range");le(f,uint32_t(int32_t(std::llround(v*8388607))),3);}
 check(bool(f),"level WAV write");
}
int main(){
 std::filesystem::create_directories("analog-level-listening");
 std::ofstream report("analog-level-ablation.csv"),listen("analog-level-listening.csv");
 check(bool(report)&&bool(listen),"level reports");
 report<<std::setprecision(12)<<"host_rate,program,mode,rms_dbfs,peak_dbfs,delta_from_full_db,ns_per_host_sample\n";
 listen<<std::setprecision(12)<<"program,historical_rms_dbfs,analog_rms_dbfs,historical_gain_db,analog_gain_db,matched_delta_db,matched_peak_dbfs\n";
 for(int rate:{44100,48000,96000})for(int program:{0,152,157,183,187,194}){
  MiniLegend p;Host h(rate,128);
  std::array<double,10> rms{},peak{},cpu{};
  std::array<std::vector<float>,2> recordings;
  auto a=mpc::MidiEvent::noteOn(0,48,100),b=mpc::MidiEvent::noteOn(0,55,90),offB=mpc::MidiEvent::noteOff(0,55),offA=mpc::MidiEvent::noteOff(0,48);
  for(int mode=0;mode<10;mode++){
   p.setProgram(program);ablation(p,mode);p.prepare(rate,128);Stats s;
   for(int pos=0;pos<2*rate;){
    int boundary=pos<rate/2?rate/2:pos<rate?rate:pos<rate+rate/2?rate+rate/2:2*rate;
    h.c.numFrames=std::min(128,boundary-pos);
    auto begin=std::chrono::steady_clock::now();
    h.run(p,pos==0?&a:pos==rate/2?&b:pos==rate?&offB:pos==rate+rate/2?&offA:nullptr);
    s.elapsed+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-begin).count();s.add(h);
    if(rate==48000&&mode<2)for(int n=0;n<h.c.numFrames;n++){recordings[mode].push_back(h.l[n]);recordings[mode].push_back(h.r[n]);}
    pos+=h.c.numFrames;
   }
   check(s.power>1e-8&&s.elapsed>0&&s.samples==2*rate,"ablation render");
   rms[mode]=10*std::log10(s.power/s.samples);peak[mode]=20*std::log10(s.peak);cpu[mode]=s.elapsed/s.samples;
  }
  for(int m=0;m<10;m++)report<<rate<<','<<program<<','<<m<<','<<rms[m]<<','<<peak[m]<<','<<rms[m]-rms[1]<<','<<cpu[m]<<'\n';
  if(rate==48000){
   // Attenuate only; choose common RMS low enough for both peaks.
   const double target=std::min({rms[0],rms[1],rms[0]-peak[0]-3.,rms[1]-peak[1]-3.});
   const double g0=target-rms[0],g1=target-rms[1];
   const double finalPeak=std::max(peak[0]+g0,peak[1]+g1),delta=(rms[1]+g1)-(rms[0]+g0);
   check(g0<=1e-9&&g1<=1e-9&&finalPeak<=-3+1e-8&&std::abs(delta)<1e-6,"matched levels");
   const std::string prefix="analog-level-listening/p"+std::to_string(program)+"-";
   wav24(prefix+"historique-brut.wav",recordings[0],1);wav24(prefix+"analogique-brut.wav",recordings[1],1);
   wav24(prefix+"historique-egalise.wav",recordings[0],std::pow(10.,g0/20));wav24(prefix+"analogique-egalise.wav",recordings[1],std::pow(10.,g1/20));
   listen<<program<<','<<rms[0]<<','<<rms[1]<<','<<g0<<','<<g1<<','<<delta<<','<<finalPeak<<'\n';
  }
  std::cout<<"PASS analog level review rate="<<rate<<" program="<<program<<" 10 configurations\n";
 }
 check(bool(report)&&bool(listen),"level report write");
}
