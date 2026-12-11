#include "MiniLegendBridge.h"
#include "HostTransport.h"
#define MINI_LEGEND_EMBEDDED
#include "../../plugins/MiniLegend/src/MiniLegend.cpp"
#include <new>
#include <cstring>
struct MLInstrument {
    MiniLegend synth;
    std::array<mpc::MidiEvent,1024> midi{};
    double rate=0;
    int capacity=0;
};
static bool valid(const MLInstrument* s,int i){return s&&i>=0&&i<s->synth.numParams();}
extern "C" {
MLInstrument* ml_create(){try{return new MLInstrument;}catch(...){return nullptr;}}
void ml_destroy(MLInstrument* s){delete s;}
int ml_prepare(MLInstrument* s,double rate,int n){
    if(!s||!std::isfinite(rate)||rate<8000||rate>192000||n<1||n>65536)return 0;
    s->capacity=0;
    try{s->synth.prepare(rate,n);s->rate=rate;s->capacity=n;return 1;}catch(...){return 0;}
}
void ml_reset(MLInstrument* s){if(s&&s->capacity)s->synth.reset();}
int ml_parameter_count(const MLInstrument* s){return s?s->synth.numParams():0;}
const char* ml_parameter_id(const MLInstrument* s,int i){return valid(s,i)?s->synth.param(i).id.c_str():nullptr;}
const char* ml_parameter_name(const MLInstrument* s,int i){return valid(s,i)?s->synth.param(i).name.c_str():nullptr;}
float ml_parameter_min(const MLInstrument* s,int i){return valid(s,i)?s->synth.param(i).min:0;}
float ml_parameter_max(const MLInstrument* s,int i){return valid(s,i)?s->synth.param(i).max:0;}
float ml_parameter_default(const MLInstrument* s,int i){return valid(s,i)?s->synth.param(i).def:0;}
int ml_parameter_automatable(const MLInstrument* s,int i){return valid(s,i)&&s->synth.param(i).automatable;}
int ml_parameter_persistent(const MLInstrument* s,int i){
    return valid(s,i)&&(s->synth.param(i).automatable||i>=ml::VcoEngine);
}
int ml_parameter_continuous(const MLInstrument* s,int i){
    return valid(s,i)&&s->synth.param(i).automatable&&s->synth.param(i).kind==mpc::Param::Kind::Float;
}
int ml_parameter_display(const MLInstrument* s,int i,float normalized,char* output,int capacity){
    if(!output||capacity<1)return 0;
    output[0]='\0';
    if(!valid(s,i)||!std::isfinite(normalized)||normalized<0||normalized>1)return 0;
    try {
        const auto& p=s->synth.param(i);
        auto text=p.display(p.toPlain(normalized));
        if(!p.unit.empty()){text+=" ";text+=p.unit;}
        if(text.size()>=size_t(capacity))return 0;
        std::memcpy(output,text.c_str(),text.size()+1);
        return 1;
    } catch(...) {return 0;}
}
float ml_get_normalized(const MLInstrument* s,int i){return valid(s,i)?s->synth.getNormalised(i):0;}
int ml_set_normalized(MLInstrument* s,int i,float v){
    if(!valid(s,i)||!std::isfinite(v)||v<0||v>1)return 0;
    s->synth.setNormalised(i,v);return 1;
}
int ml_program_count(const MLInstrument* s){return s?s->synth.numPrograms():0;}
const char* ml_program_name(const MLInstrument* s,int i){
    return s&&i>=0&&i<s->synth.numPrograms()?s->synth.programName(i):nullptr;
}
int ml_select_program(MLInstrument* s,int i){
    if(!s||i<0||i>=s->synth.numPrograms())return 0;
    s->synth.setProgram(i);if(s->capacity)s->synth.reset();return 1;
}
int ml_select_program_live(MLInstrument* s,int i){
    if(!s||i<0||i>=s->synth.numPrograms())return 0;
    // Pinned SDK setProgram loops over existing program values and writes
    // atomic parameters. It does not allocate or call reset in this bridge.
    s->synth.setProgram(i);return 1;
}
int ml_render(MLInstrument* s,float* l,float* r,int n,const MLMidi* events,int count,const MLTransport* t){
    if(!s||!l||!r||l==r||n<1||n>s->capacity||count<0||count>int(s->midi.size())||(count&&!events))return 0;
    int last=-1;
    for(int i=0;i<count;++i){
        const auto& e=events[i];const unsigned type=e.status&0xf0;
        if(e.offset<last||e.offset<0||e.offset>=n||type<0x80||type>0xe0||
           e.size!=((type==0xc0||type==0xd0)?2:3)||e.data1>127||e.data2>127)return 0;
        last=e.offset;
        auto& m=s->midi[i];m.sampleOffset=e.offset;m.size=e.size;
        m.data[0]=e.status;m.data[1]=e.data1;m.data[2]=e.data2;
    }
    float* outputs[]={l,r};
    mpc::ProcessContext c;c.outputs=outputs;c.numOutputs=2;c.numFrames=n;
    c.sampleRate=s->rate;c.midi=s->midi.data();c.numMidiEvents=count;
    if(t){
        const auto host=mlhost::sanitize(*t);
        c.transport.tempoValid=host.tempoValid;
        c.transport.ppqValid=host.ppqValid;
        c.transport.valid=host.transportValid;
        c.transport.playing=host.playing;
        c.transport.bpm=host.bpm;
        c.transport.ppqPos=host.ppq;
    }
    mpc::ScopedDenormalsOff guard;
    s->synth.process(c);return 1;
}
}
