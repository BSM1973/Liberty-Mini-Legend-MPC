#import "MiniLegendAudioUnit.h"
#include "../Engine/MiniLegendBridge.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

namespace {
struct State {
    MLInstrument* engine=ml_create();
    std::array<MLMidi,1024> midi{};
    std::vector<float> left,right;
    double rate=0;
    AUAudioFrameCount maxFrames=0;
    bool recoverMidi=false;
    AUHostMusicalContextBlock musical=nil;
    AUHostTransportStateBlock transport=nil;
    ~State(){ml_destroy(engine);}
};
NSError* errorFor(OSStatus status) {
    return [NSError errorWithDomain:NSOSStatusErrorDomain code:status userInfo:nil];
}
bool supported(AVAudioFormat* f) {
    return f.channelCount==2 && !f.isInterleaved &&
        f.commonFormat==AVAudioPCMFormatFloat32 &&
        std::isfinite(f.sampleRate) && f.sampleRate>=8000 && f.sampleRate<=192000;
}
int eventOffset(const AURenderEvent* e,const AudioTimeStamp* ts,AUAudioFrameCount frames) {
    if(e->head.eventSampleTime==AUEventSampleTimeImmediate)return 0;
    if(!ts || !(ts->mFlags&kAudioTimeStampSampleTimeValid))return -1;
    const double offset=double(e->head.eventSampleTime)-ts->mSampleTime;
    if(!std::isfinite(offset)||offset>=frames)return -1;
    return int(std::max(0.,offset));
}
}

@implementation MiniLegendAudioUnit {
    std::shared_ptr<State> _state;
    AUAudioUnitBus* _output;
    AUAudioUnitBusArray* _inputs;
    AUAudioUnitBusArray* _outputs;
    AUParameterTree* _tree;
}
- (instancetype)initWithComponentDescription:(AudioComponentDescription)desc
                                     options:(AudioComponentInstantiationOptions)options
                                       error:(NSError**)error {
    self=[super initWithComponentDescription:desc options:options error:error];
    if(!self)return nil;
    _state=std::make_shared<State>();
    if(!_state->engine){if(error)*error=errorFor(kAudioUnitErr_FailedInitialization);return nil;}
    AVAudioFormat* format=[[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:2];
    _output=[[AUAudioUnitBus alloc] initWithFormat:format error:error];
    if(!_output)return nil;
    _output.maximumChannelCount=2;
    _inputs=[[AUAudioUnitBusArray alloc] initWithAudioUnit:self busType:AUAudioUnitBusTypeInput busses:@[]];
    _outputs=[[AUAudioUnitBusArray alloc] initWithAudioUnit:self busType:AUAudioUnitBusTypeOutput busses:@[_output]];
    self.maximumFramesToRender=1024;
    NSMutableArray<AUParameter*>* params=[NSMutableArray array];
    auto state=_state;
    for(int i=0;i<ml_parameter_count(state->engine);++i){
        if(!ml_parameter_automatable(state->engine,i))continue;
        NSString* identifier=[NSString stringWithUTF8String:ml_parameter_id(state->engine,i)];
        NSString* name=[NSString stringWithUTF8String:ml_parameter_name(state->engine,i)];
        AUParameter* p=[AUParameterTree createParameterWithIdentifier:identifier
            name:name address:AUParameterAddress(i) min:0 max:1
            unit:kAudioUnitParameterUnit_Generic unitName:nil
            flags:(kAudioUnitParameterFlag_IsReadable|kAudioUnitParameterFlag_IsWritable)
            valueStrings:nil dependentParameters:nil];
        p.value=ml_get_normalized(state->engine,i);
        [params addObject:p];
    }
    _tree=[AUParameterTree createTreeWithChildren:params];
    _tree.implementorValueObserver=^(AUParameter* p,AUValue v){
        ml_set_normalized(state->engine,int(p.address),v);
    };
    _tree.implementorValueProvider=^AUValue(AUParameter* p){
        return ml_get_normalized(state->engine,int(p.address));
    };
    return self;
}
- (AUAudioUnitBusArray*)inputBusses{return _inputs;}
- (AUAudioUnitBusArray*)outputBusses{return _outputs;}
- (AUParameterTree*)parameterTree{return _tree;}
- (BOOL)shouldChangeToFormat:(AVAudioFormat*)format forBus:(AUAudioUnitBus*)bus {
    return bus==_output && supported(format) && [super shouldChangeToFormat:format forBus:bus];
}
- (BOOL)allocateRenderResourcesAndReturnError:(NSError**)error {
    if(!supported(_output.format)){if(error)*error=errorFor(kAudioUnitErr_FormatNotSupported);return NO;}
    if(![super allocateRenderResourcesAndReturnError:error])return NO;
    auto& s=*_state;
    const auto n=self.maximumFramesToRender;
    try {
        if(n==0||n>65536)throw std::bad_alloc();
        s.left.resize(n);s.right.resize(n);
        if(!ml_prepare(s.engine,_output.format.sampleRate,int(n)))throw std::bad_alloc();
        s.maxFrames=n;s.rate=_output.format.sampleRate;s.recoverMidi=false;
        s.musical=self.musicalContextBlock;s.transport=self.transportStateBlock;
    } catch(...) {
        s.maxFrames=0;s.musical=nil;s.transport=nil;
        [super deallocateRenderResources];
        if(error)*error=errorFor(kAudioUnitErr_FailedInitialization);return NO;
    }
    return YES;
}
- (void)deallocateRenderResources {
    _state->maxFrames=0;_state->musical=nil;_state->transport=nil;
    [super deallocateRenderResources];
}
- (void)reset {
    [super reset];
    ml_reset(_state->engine);
    _state->recoverMidi=false;
}
- (AUInternalRenderBlock)internalRenderBlock {
    auto state=_state;
    return ^AUAudioUnitStatus(AudioUnitRenderActionFlags* flags,const AudioTimeStamp* ts,
           AUAudioFrameCount frames,NSInteger bus,AudioBufferList* out,
           const AURenderEvent* events,AURenderPullInputBlock pull) {
        (void)pull;
        auto& s=*state;
        if(!s.maxFrames)return kAudioUnitErr_Uninitialized;
        if(frames>s.maxFrames)return kAudioUnitErr_TooManyFramesToProcess;
        if(bus!=0||!out||out->mNumberBuffers!=2)return kAudioUnitErr_InvalidElement;
        if(!frames)return noErr;
        const UInt32 bytes=frames*sizeof(float);
        for(unsigned i=0;i<2;++i){
            auto& b=out->mBuffers[i];
            if(b.mNumberChannels!=1 || (b.mData && b.mDataByteSize<bytes))
                return kAudioUnitErr_FormatNotSupported;
        }
        float* l=out->mBuffers[0].mData?static_cast<float*>(out->mBuffers[0].mData):s.left.data();
        float* r=out->mBuffers[1].mData?static_cast<float*>(out->mBuffers[1].mData):s.right.data();
        if(l==r)return kAudioUnitErr_FormatNotSupported;
        out->mBuffers[0].mData=l;out->mBuffers[1].mData=r;
        out->mBuffers[0].mDataByteSize=out->mBuffers[1].mDataByteSize=bytes;
        auto silence=[&](){std::memset(l,0,bytes);std::memset(r,0,bytes);
            if(flags)*flags|=kAudioUnitRenderAction_OutputIsSilence;};
        MLTransport tr{};
        if(s.musical){
            double tempo=120,beat=0;
            if(s.musical(&tempo,nullptr,nullptr,&beat,nullptr,nullptr)){
                tr.bpm=tempo;tr.ppq=beat;tr.tempoValid=std::isfinite(tempo)&&tempo>0;
                tr.ppqValid=std::isfinite(beat);
            }
        }
        if(s.transport){
            AUHostTransportStateFlags transportFlags=0;
            if(s.transport(&transportFlags,nullptr,nullptr,nullptr))
                tr.playing=(transportFlags&AUHostTransportStateMoving)!=0;
        }
        // Validate order and bounds before touching synth state. MIDI 1.0 only.
        int last=0,eventCount=0,midiCount=0;
        auto reject=[&](){silence();s.recoverMidi=true;return kAudioUnitErr_InvalidParameter;};
        for(auto* e=events;e;e=e->head.next){
            const int pos=eventOffset(e,ts,frames);
            if(pos<last||++eventCount>4096)return reject();
            last=pos;
            if(e->head.eventType==AURenderEventMIDI){
                const auto& m=e->MIDI;
                if(++midiCount>int(s.midi.size()))return reject();
                const auto kind=m.data[0]&0xf0;
                if(kind<0x80||kind>0xe0||m.length!=((kind==0xc0||kind==0xd0)?2:3)||
                   m.data[1]>127||(m.length==3&&m.data[2]>127)){
                    return reject();
                }
            }else if(e->head.eventType==AURenderEventParameter){
                const auto& p=e->parameter;
                if(p.parameterAddress>=AUParameterAddress(ml_parameter_count(s.engine))||
                   !ml_parameter_automatable(s.engine,int(p.parameterAddress))||
                   !std::isfinite(p.value)||p.value<0||p.value>1){
                    return reject();
                }
            }else if(e->head.eventType==AURenderEventParameterRamp){
                // No ramp capability advertised. Do not silently flatten ramps.
                return reject();
            }
        }
        // Recover from a previously rejected event list at the next valid render.
        if(s.recoverMidi){ml_reset(s.engine);s.recoverMidi=false;}
        auto render=[&](int from,int to,int count){
            if(to==from)return count==0;
            MLTransport segment=tr;
            if(segment.ppqValid&&segment.tempoValid&&segment.playing)
                segment.ppq+=double(from)*segment.bpm/(60.*s.rate);
            return ml_render(s.engine,l+from,r+from,to-from,s.midi.data(),count,&segment)!=0;
        };
        // Preserve the original DSP block for MIDI-only traffic; the core
        // already schedules MIDI at sample offsets. Split only for parameter
        // changes, avoiding repeated block-rate DSP setup for every MIDI event.
        int cursor=0,count=0;
        for(auto* e=events;e;){
            const int pos=eventOffset(e,ts,frames);
            const AURenderEvent* group=e;
            bool hasParam=false;
            do {
                hasParam|=e->head.eventType==AURenderEventParameter;
                e=e->head.next;
            }while(e&&eventOffset(e,ts,frames)==pos);
            if(hasParam&&pos>cursor){
                if(!render(cursor,pos,count))return reject();
                cursor=pos;count=0;
            }
            // Same-sample parameters precede MIDI by design.
            for(auto* p=group;p!=e;p=p->head.next){
                if(p->head.eventType==AURenderEventParameter)
                    ml_set_normalized(s.engine,int(p->parameter.parameterAddress),p->parameter.value);
                else if(p->head.eventType==AURenderEventMIDI){
                    const auto& m=p->MIDI;
                    s.midi[count++]={pos-cursor,m.data[0],m.data[1],uint8_t(m.length==3?m.data[2]:0),uint8_t(m.length)};
                }
            }
        }
        if(!render(cursor,int(frames),count))return reject();
        if(flags)*flags&=~kAudioUnitRenderAction_OutputIsSilence;
        return noErr;
    };
}
@end
