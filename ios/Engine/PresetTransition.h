#pragma once
#include <algorithm>
#include <cmath>
namespace mlpreset {
// Gain envelope reaches exact zero before switching. The switch is applied
// at the next host block boundary, avoiding extra DSP splits and resets.
class Transition {
    float gain_=1.f, step_=1.f;
public:
    void prepare(double rate, double milliseconds=5.) noexcept {
        gain_=1.f;
        step_=1.f/float(std::max(1.,std::round(rate*milliseconds*.001)));
    }
    bool silent() const noexcept {return gain_==0.f;}
    float gain() const noexcept {return gain_;}
    void process(float* l,float* r,int n,bool pending) noexcept {
        if(!pending&&gain_==1.f)return;
        for(int i=0;i<n;++i){
            gain_=pending?std::max(0.f,gain_-step_):std::min(1.f,gain_+step_);
            // Snap at the numerical endpoint (avoid an extra block due to rounding).
            if(pending&&gain_<step_*.001f)gain_=0.f;
            if(!pending&&1.f-gain_<step_*.001f)gain_=1.f;
            l[i]*=gain_;r[i]*=gain_;
        }
    }
};
}
