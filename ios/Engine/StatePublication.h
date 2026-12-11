#pragma once
#include "ParameterMailbox.h"
#include "PresetRequests.h"
#include <vector>
#include <cstring>
namespace mlpreset {
// Single render producer. Reuse one preallocated capture for both exposed
// parameter readback and coherent project snapshots. Do not republish a
// snapshot when every persistent value and its base are identical.
// The consumer retains its last complete capture; invalidate after discard.
class StatePublication {
    std::vector<float> scratch;
    int previousBase=-1;
    bool pendingChange=true;
public:
    explicit StatePublication(unsigned count):scratch(count,0.f){}
    void invalidate() noexcept { previousBase=-1;pendingChange=true; }
    template<class Read>
    bool publish(int base,const std::vector<unsigned>& persistent,
                 const std::vector<unsigned>& exposed,Read&& read,
                 mlauto::ParameterMailbox& mailbox,Requests& queue,
                 bool publishMailbox=true) noexcept {
        if(base!=previousBase)pendingChange=true;
        for(unsigned i:persistent){
            const float v=read(i);
            if(std::memcmp(&v,&scratch[i],sizeof(v))!=0)pendingChange=true;
            scratch[i]=v;
        }
        if(publishMailbox)for(unsigned i:exposed)mailbox.publish(i,scratch[i]);
        if(!pendingChange)return false;
        if(!queue.submit(base,scratch.data()))return false; // retry next block
        previousBase=base;pendingChange=false;return true;
    }
};
}
