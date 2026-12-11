#import "MiniLegendAudioUnit.h"
#include "../Engine/MiniLegendBridge.h"
#include "../Engine/HostTransport.h"
#include "../Engine/AutomationTimeline.h"
#include "../Engine/ParameterMailbox.h"
#include "../Engine/PresetTransition.h"
#include "../Engine/PresetRequests.h"
#include "../Engine/StatePublication.h"
#ifndef ML_PRESET_FADE_MS
#define ML_PRESET_FADE_MS 5
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <atomic>
#include <vector>

namespace {
// Suppress only synchronous cache publication callbacks on this control thread.
thread_local const void* publishingParameterCache = nullptr;
struct State {
    MLInstrument* engine=ml_create();
    std::array<MLMidi,1024> midi{}, segmentMidi{};
    mlauto::Timeline automation{unsigned(ml_parameter_count(engine))};
    mlauto::ParameterMailbox mailbox{unsigned(ml_parameter_count(engine))};
    std::vector<unsigned> exposed, persistent, internal;
    mlpreset::StatePublication publication{unsigned(ml_parameter_count(engine))};
    std::vector<float> captureCache=std::vector<float>(unsigned(ml_parameter_count(engine)),0.f);
    int capturedBase=0;
    mlpreset::Requests publications{unsigned(ml_parameter_count(engine))};
    void publishState(bool publishMailbox=true) noexcept {
        publication.publish(basePreset.load(std::memory_order_acquire),persistent,exposed,
            [&](unsigned i){return ml_get_normalized(engine,int(i));},mailbox,publications,publishMailbox);
    }
    std::mutex lifecycle;
    std::atomic<int> selected{-1};
    std::atomic<int> basePreset{0};
    mlpreset::Requests requests{unsigned(ml_parameter_count(engine))};
    mlpreset::Transition transition;
    void applyPreset(int index,const float* values=nullptr,bool live=false){
        if(!(live?ml_select_program_live(engine,index):ml_select_program(engine,index)))return;
        automation.clear();
        for(unsigned i:persistent)if(values&&values[i]>=0.f)ml_set_normalized(engine,int(i),values[i]);
        for(unsigned i:exposed){
            if(!live){float ignored;mailbox.consume(i,ignored);}
            mailbox.publish(i,ml_get_normalized(engine,int(i)));
        }
        basePreset.store(index,std::memory_order_release);
        selected.store(values?-1:index,std::memory_order_release);
    }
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
    NSArray<AUAudioUnitPreset*>* _factoryPresets;
    NSDictionary<NSString*,NSNumber*>* _internalAddresses;
    NSDictionary<NSString*,id>* _documentAB; // lifecycle mutex, control thread only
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
    NSMutableDictionary* internalAddresses=[NSMutableDictionary dictionary];
    for(int i=0;i<ml_parameter_count(state->engine);++i){
        if(ml_parameter_persistent(state->engine,i))state->persistent.push_back(unsigned(i));
        if(!ml_parameter_automatable(state->engine,i)){
            if(ml_parameter_persistent(state->engine,i)){
                state->internal.push_back(unsigned(i));
                internalAddresses[[NSString stringWithUTF8String:ml_parameter_id(state->engine,i)]]=@(i);
            }
            continue;
        }
        NSString* identifier=[NSString stringWithUTF8String:ml_parameter_id(state->engine,i)];
        NSString* name=[NSString stringWithUTF8String:ml_parameter_name(state->engine,i)];
        AUParameter* p=[AUParameterTree createParameterWithIdentifier:identifier
            name:name address:AUParameterAddress(i) min:0 max:1
            unit:kAudioUnitParameterUnit_Generic unitName:nil
            flags:(kAudioUnitParameterFlag_IsReadable|kAudioUnitParameterFlag_IsWritable|
                   (ml_parameter_continuous(state->engine,i)?kAudioUnitParameterFlag_CanRamp:0))
            valueStrings:nil dependentParameters:nil];
        p.value=ml_get_normalized(state->engine,i);
        state->mailbox.initialize(unsigned(i),p.value);
        state->exposed.push_back(unsigned(i));
        [params addObject:p];
    }
    NSMutableArray<AUAudioUnitPreset*>* presets=[NSMutableArray array];
    for(int i=0;i<ml_program_count(state->engine);++i){
        AUAudioUnitPreset* preset=[[AUAudioUnitPreset alloc] init];
        preset.number=i;
        preset.name=[NSString stringWithUTF8String:ml_program_name(state->engine,i)];
        [presets addObject:preset];
    }
    _factoryPresets=[presets copy];
    _internalAddresses=[internalAddresses copy];
    _tree=[AUParameterTree createTreeWithChildren:params];
    state->applyPreset(0);
    _tree.implementorValueObserver=^(AUParameter* p,AUValue v){
        if(publishingParameterCache != state.get() && state->mailbox.request(unsigned(p.address),v))state->selected.store(-1,std::memory_order_release);
    };
    _tree.implementorValueProvider=^AUValue(AUParameter* p){
        return state->mailbox.get(unsigned(p.address));
    };
    // SDK metadata is immutable after construction. Formatting is a
    // control/UI callback, never invoked from the render implementation.
    _tree.implementorStringFromValueCallback=^NSString*(AUParameter* p,const AUValue* supplied){
        const AUValue v=supplied?*supplied:state->mailbox.get(unsigned(p.address));
        char text[256];
        if(ml_parameter_display(state->engine,int(p.address),v,text,int(sizeof(text)))){
            NSString* result=[NSString stringWithUTF8String:text];
            if(result)return result;
        }
        return [NSString stringWithFormat:@"%.2f",double(v)];
    };
    return self;
}
- (AUAudioUnitBusArray*)inputBusses{return _inputs;}
- (AUAudioUnitBusArray*)outputBusses{return _outputs;}
- (AUParameterTree*)parameterTree{return _tree;}
- (NSArray<AUAudioUnitPreset*>*)factoryPresets{return _factoryPresets;}
- (AUAudioUnitPreset*)currentPreset {
    int index=_state->selected.load(std::memory_order_acquire);
    if(index<0||index>=int(_factoryPresets.count))return nil;
    return _factoryPresets[NSUInteger(index)];
}
- (void)refreshLocalParameterCache {
    if(self.componentDescription.componentSubType!=0x4c4d6c53u)return;
    const void* previous=publishingParameterCache;
    publishingParameterCache=_state.get();
    for(AUParameter* p in _tree.allParameters)p.value=_state->mailbox.get(unsigned(p.address));
    publishingParameterCache=previous;
}
- (void)setCurrentPreset:(AUAudioUnitPreset*)preset {
    if(!preset||preset.number<0||preset.number>=NSInteger(_factoryPresets.count))return;
    auto& s=*_state;
    std::lock_guard<std::mutex> guard(s.lifecycle);
    // Control thread publishes only an index when resources are allocated.
    if(s.maxFrames){s.requests.submit(int(preset.number));return;}
    s.requests.discard();s.applyPreset(int(preset.number));
    [self refreshLocalParameterCache];
}
// Version 2 saves a coherent completed render-block snapshot, including
// internal sound engine preferences. Version 1 remains accepted.
- (NSDictionary<NSString*,id>*)snapshotLocked {
    auto& s=*_state;
    if(s.maxFrames){
        s.publications.consume([&](int base,const float* values){
            if(values){std::copy_n(values,s.captureCache.size(),s.captureCache.begin());s.capturedBase=base;}
        });
    }else{
        s.capturedBase=s.basePreset.load(std::memory_order_acquire);
        for(unsigned i:s.persistent)s.captureCache[i]=ml_get_normalized(s.engine,int(i));
        // Before allocation, manual edits exist in the mailbox rather than DSP.
        for(unsigned i:s.exposed)s.captureCache[i]=s.mailbox.get(i);
    }
    // Synchronize the in-process AUParameter cache on the control-side
    // snapshot read, never from the realtime render callback.
    [self refreshLocalParameterCache];
    NSMutableDictionary* values=[NSMutableDictionary dictionaryWithCapacity:s.exposed.size()];
    NSMutableDictionary* internal=[NSMutableDictionary dictionaryWithCapacity:s.internal.size()];
    for(AUParameter* p in _tree.allParameters)values[p.identifier]=@(s.captureCache[unsigned(p.address)]);
    for(NSString* key in _internalAddresses)internal[key]=@(s.captureCache[_internalAddresses[key].unsignedIntValue]);
    return @{@"MLSnapshotVersion":@2,@"MLBase":@(s.capturedBase),@"MLValues":values,@"MLInternal":internal,
             @"type":@(self.componentDescription.componentType),@"subtype":@(0x4c4d6c67u),
             @"manufacturer":@(self.componentDescription.componentManufacturer),@"version":@1};
}
- (NSDictionary<NSString*,id>*)fullState {
    std::lock_guard<std::mutex> guard(_state->lifecycle);
    return [self snapshotLocked];
}
// Only sound state is returned by fullState; document state can additionally
// retain the inactive comparison memory. Never serialize host render resources.
- (NSDictionary<NSString*,id>*)fullStateForDocument {
    std::lock_guard<std::mutex> guard(_state->lifecycle);
    NSDictionary* current=[self snapshotLocked];
    NSMutableDictionary* result=[current mutableCopy];
    result[@"MLDocumentVersion"]=@1;
    if(_documentAB){
        NSMutableDictionary* ab=[_documentAB mutableCopy];
        ab[ab[@"active"]]=current;
        result[@"MLDocumentAB"]=[ab copy];
    }
    return [result copy];
}
- (BOOL)decodeSnapshot:(NSDictionary<NSString*,id>*)state
                 base:(int*)outBase values:(std::vector<float>*)outValues {
    if(![state isKindOfClass:NSDictionary.class])return NO;
    NSNumber* version=state[@"MLSnapshotVersion"];
    NSNumber* base=state[@"MLBase"];
    NSDictionary* values=state[@"MLValues"];
    if(![version isKindOfClass:NSNumber.class]||(version.doubleValue!=1&&version.doubleValue!=2)||
       ![base isKindOfClass:NSNumber.class]||!std::isfinite(base.doubleValue)||
       base.doubleValue<0||base.doubleValue>=double(_factoryPresets.count)||
       base.doubleValue!=std::floor(base.doubleValue)||
       ![values isKindOfClass:NSDictionary.class]||values.count!=_tree.allParameters.count)return NO;
    const auto desc=self.componentDescription;
    NSDictionary* identity=@{@"type":@(desc.componentType),@"subtype":@(0x4c4d6c67u),@"manufacturer":@(desc.componentManufacturer)};
    for(NSString* key in identity){
        id supplied=state[key];
        if(supplied&&(![supplied isKindOfClass:NSNumber.class]||![supplied isEqual:identity[key]]))return NO;
    }
    const bool v2=version.doubleValue==2;
    NSDictionary* internal=state[@"MLInternal"];
    if(v2&&(![internal isKindOfClass:NSDictionary.class]||internal.count!=_internalAddresses.count))return NO;
    auto& s=*_state;
    outValues->assign(unsigned(ml_parameter_count(s.engine)),-1.f);
    auto validValue=[](NSNumber* v){return [v isKindOfClass:NSNumber.class]&&std::isfinite(v.doubleValue)&&v.doubleValue>=0&&v.doubleValue<=1;};
    for(AUParameter* p in _tree.allParameters){
        NSNumber* v=values[p.identifier];if(!validValue(v))return NO;
        (*outValues)[unsigned(p.address)]=v.floatValue;
    }
    if(v2)for(NSString* key in _internalAddresses){
        NSNumber* v=internal[key];if(!validValue(v))return NO;
        (*outValues)[_internalAddresses[key].unsignedIntValue]=v.floatValue;
    }
    *outBase=base.intValue;
    return YES;
}
- (void)restoreSnapshot:(NSDictionary<NSString*,id>*)state document:(BOOL)document {
    auto& s=*_state;
    std::lock_guard<std::mutex> guard(s.lifecycle);
    int base=-1;
    std::vector<float> snapshot;
    if(![self decodeSnapshot:state base:&base values:&snapshot])return;
    NSDictionary* validatedAB=nil;
    if(document){
        id version=state[@"MLDocumentVersion"];
        if(version&&(![version isKindOfClass:NSNumber.class]||![version isEqual:@1]))return;
        id input=state[@"MLDocumentAB"];
        if(input){
            if(![input isKindOfClass:NSDictionary.class]||!version)return;
            NSDictionary* ab=input;
            NSString* active=ab[@"active"];
            if(![active isKindOfClass:NSString.class]||(![active isEqual:@"A"]&&![active isEqual:@"B"]))return;
            NSMutableDictionary* clean=[NSMutableDictionary dictionaryWithObject:[active copy] forKey:@"active"];
            for(NSString* key in @[@"A",@"B"]){
                NSDictionary* slot=ab[key];
                int slotBase=-1;
                std::vector<float> slotValues;
                if(![self decodeSnapshot:slot base:&slotBase values:&slotValues]||
                   ![slot[@"MLSnapshotVersion"] isEqual:@2])return;
                if([key isEqual:active]&&(slotBase!=base||slotValues!=snapshot))return;
                clean[key]=@{@"MLSnapshotVersion":@2,@"MLBase":@(slotBase),
                             @"MLValues":[slot[@"MLValues"] copy],@"MLInternal":[slot[@"MLInternal"] copy]};
            }
            validatedAB=[clean copy];
        }
    }
    if(s.maxFrames){
        if(!s.requests.submit(base,snapshot.data()))return;
    }else{
        s.requests.discard();s.applyPreset(base,snapshot.data());
        [self refreshLocalParameterCache];
    }
    if(document)_documentAB=validatedAB;
}
- (void)setFullState:(NSDictionary<NSString*,id>*)state {
    [self restoreSnapshot:state document:NO];
}
- (void)setFullStateForDocument:(NSDictionary<NSString*,id>*)state {
    [self restoreSnapshot:state document:YES];
}
- (BOOL)shouldChangeToFormat:(AVAudioFormat*)format forBus:(AUAudioUnitBus*)bus {
    return bus==_output && supported(format) && [super shouldChangeToFormat:format forBus:bus];
}
- (BOOL)allocateRenderResourcesAndReturnError:(NSError**)error {
    if(!supported(_output.format)){if(error)*error=errorFor(kAudioUnitErr_FormatNotSupported);return NO;}
    if(![super allocateRenderResourcesAndReturnError:error])return NO;
    auto& s=*_state;
    std::lock_guard<std::mutex> guard(s.lifecycle);
    const auto n=self.maximumFramesToRender;
    try {
        if(n==0||n>65536)throw std::bad_alloc();
        s.left.resize(n);s.right.resize(n);
        s.requests.consume([&](int base,const float* values){s.applyPreset(base,values);});
        if(!ml_prepare(s.engine,_output.format.sampleRate,int(n)))throw std::bad_alloc();
        s.maxFrames=n;s.rate=_output.format.sampleRate;s.recoverMidi=false;s.automation.clear();
        s.transition.prepare(s.rate,ML_PRESET_FADE_MS);
        s.publications.discard();
        s.publication.invalidate();
        s.mailbox.drain([&](unsigned i,float v){ml_set_normalized(s.engine,int(i),v);s.selected.store(-1,std::memory_order_release);});
        s.publishState();
        s.musical=self.musicalContextBlock;s.transport=self.transportStateBlock;
    } catch(...) {
        s.maxFrames=0;s.musical=nil;s.transport=nil;
        [super deallocateRenderResources];
        if(error)*error=errorFor(kAudioUnitErr_FailedInitialization);return NO;
    }
    return YES;
}
- (void)deallocateRenderResources {
    std::lock_guard<std::mutex> guard(_state->lifecycle);
    _state->maxFrames=0;_state->musical=nil;_state->transport=nil;_state->automation.clear();
    [super deallocateRenderResources];
}
- (void)reset {
    [super reset];
    ml_reset(_state->engine);
    _state->recoverMidi=false;
    _state->automation.clear();
    _state->transition.prepare(_state->rate,ML_PRESET_FADE_MS);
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
                tr.bpm=tempo;tr.ppq=beat;tr.tempoValid=1;
                tr.ppqValid=1;
            }
        }
        if(s.transport){
            AUHostTransportStateFlags transportFlags=0;
            if(s.transport(&transportFlags,nullptr,nullptr,nullptr)){
                tr.transportValid=1;
                tr.playing=(transportFlags&AUHostTransportStateMoving)!=0;
            }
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
            }else if(e->head.eventType==AURenderEventParameter||e->head.eventType==AURenderEventParameterRamp){
                const auto& p=e->parameter;
                if(p.parameterAddress>=AUParameterAddress(ml_parameter_count(s.engine))||
                   !ml_parameter_automatable(s.engine,int(p.parameterAddress))||
                   !std::isfinite(p.value)||p.value<0||p.value>1){
                    return reject();
                }
                if(e->head.eventType==AURenderEventParameterRamp&&
                   (!ml_parameter_continuous(s.engine,int(p.parameterAddress))||p.rampDurationSampleFrames==0))
                    return reject();
            }
        }
        // Recover from a previously rejected event list at the next valid render.
        if(s.recoverMidi){ml_reset(s.engine);s.automation.clear();s.recoverMidi=false;}
        // Fade to zero before changing parameters, keeping the same DSP
        // instance and held notes. A newer request wins before the switch.
        if(s.transition.silent()){
            s.requests.consume([&](int base,const float* values){s.applyPreset(base,values,true);});
        }
        // Manual edits are applied at the next valid host block boundary.
        // Scheduled events in that block retain precedence at their sample positions.
        s.mailbox.drain([&](unsigned i,float v){s.selected.store(-1,std::memory_order_release);s.automation.cancel(i);ml_set_normalized(s.engine,int(i),v);});
        auto render=[&](int from,int to,int count){
            if(to==from)return count==0;
            if(!s.automation.active()){
                const MLTransport segment=mlhost::segment(tr,from,s.rate);
                return ml_render(s.engine,l+from,r+from,to-from,s.midi.data(),count,&segment)!=0;
            }
            int offset=0,index=0;
            while(offset<to-from){
                const int size=int(s.automation.next(unsigned(to-from-offset)));
                int localCount=0;
                while(index<count&&s.midi[index].offset<offset+size){
                    auto m=s.midi[index++];m.offset-=offset;
                    s.segmentMidi[localCount++]=m;
                }
                const MLTransport segment=mlhost::segment(tr,from+offset,s.rate);
                if(!ml_render(s.engine,l+from+offset,r+from+offset,size,s.segmentMidi.data(),localCount,&segment))
                    return false;
                s.automation.advance(unsigned(size),[&](unsigned i,float v){ml_set_normalized(s.engine,int(i),v);});
                offset+=size;
            }
            return index==count;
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
                hasParam|=e->head.eventType==AURenderEventParameter||e->head.eventType==AURenderEventParameterRamp;
                e=e->head.next;
            }while(e&&eventOffset(e,ts,frames)==pos);
            if(hasParam&&pos>cursor){
                if(!render(cursor,pos,count))return reject();
                cursor=pos;count=0;
            }
            // Same-sample parameters precede MIDI by design.
            for(auto* p=group;p!=e;p=p->head.next){
                if(p->head.eventType==AURenderEventParameter){
                    const auto i=unsigned(p->parameter.parameterAddress);
                    s.selected.store(-1,std::memory_order_release);
                    s.automation.cancel(i);
                    ml_set_normalized(s.engine,int(i),p->parameter.value);
                }else if(p->head.eventType==AURenderEventParameterRamp){
                    const auto i=unsigned(p->parameter.parameterAddress);
                    s.selected.store(-1,std::memory_order_release);
                    if(!s.automation.start(i,ml_get_normalized(s.engine,int(i)),p->parameter.value,
                        p->parameter.rampDurationSampleFrames))return reject();
                }else if(p->head.eventType==AURenderEventMIDI){
                    const auto& m=p->MIDI;
                    s.midi[count++]={pos-cursor,m.data[0],m.data[1],uint8_t(m.length==3?m.data[2]:0),uint8_t(m.length)};
                }
            }
        }
        if(!render(cursor,int(frames),count))return reject();
        s.transition.process(l,r,int(frames),s.requests.waiting());
        s.publishState();
        if(flags)*flags&=~kAudioUnitRenderAction_OutputIsSilence;
        return noErr;
    };
}
@end
