#pragma once
#include "MiniLegendBridge.h"
#include <cmath>

namespace mlhost {
// Host state and musical context are independent optional callbacks.
// Do not turn missing playback information into an explicit Stop.
inline MLTransport sanitize(MLTransport t) noexcept {
    t.tempoValid=t.tempoValid&&std::isfinite(t.bpm)&&t.bpm>=1.&&t.bpm<=1000.;
    t.ppqValid=t.ppqValid&&std::isfinite(t.ppq)&&std::abs(t.ppq)<1e10;
    t.transportValid=t.transportValid!=0;
    t.playing=t.transportValid&&t.playing;
    if(!t.tempoValid)t.bpm=120.;
    if(!t.ppqValid)t.ppq=0.;
    return t;
}
inline MLTransport segment(MLTransport t,int offset,double rate) noexcept {
    t=sanitize(t);
    if(t.playing&&t.tempoValid&&t.ppqValid&&offset>=0&&std::isfinite(rate)&&rate>0)
        t.ppq+=double(offset)*t.bpm/(60.*rate);
    return sanitize(t);
}
}
