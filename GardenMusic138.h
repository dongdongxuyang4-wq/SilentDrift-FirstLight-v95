#pragma once
#include <algorithm>
#include "Assets.h"

// A one-shot nursery cue on the existing 32 kHz music bus. No saved state.
class GardenMusic138 {
public:
    enum class Stage : uint8_t {Off, Walk, Watered};

private:
    static constexpr size_t rate=32000, blend=13440, home=26560;
    std::span<const uint8_t> opening{},loop{},ending{};
    size_t pOpening=0,pLoop=0,pEnding=0;
    float wet=0.f;
    Stage command=Stage::Off;
    bool primed=false,playing=false,resolving=false,quiet=false;

    static size_t frames(std::span<const uint8_t> bytes) noexcept { return bytes.size()/4; }
    static float curve(size_t n,size_t width) noexcept {
        const float t=std::min(1.f,float(n)/float(width));
        return t*t*(3.f-2.f*t);
    }
    static float pcm(std::span<const uint8_t> bytes,size_t n,size_t channel) noexcept {
        const size_t at=n*4+channel*2;
        const int x=int(bytes[at])|(int(bytes[at+1])<<8);
        return float(x>=32768?x-65536:x);
    }
    static bool wellFormed(std::span<const uint8_t> bytes) noexcept {
        return bytes.size()%4==0 && frames(bytes)>home && frames(bytes)<20*rate;
    }
    bool prime() noexcept {
        if(!primed){
            // Whole pack is optional safely: failed mapping leaves the original Dawn mix in place.
            opening=embeddedResource(2138);loop=embeddedResource(2139);ending=embeddedResource(2140);
            primed=true;
        }
        return wellFormed(opening)&&wellFormed(loop)&&wellFormed(ending);
    }
    void walkSample(float& l,float& r) noexcept {
        const size_t n=frames(opening);
        if(pOpening<n){
            const size_t over=pOpening>=(n-blend)?pOpening-(n-blend):0;
            const float take=curve(over,blend);
            l=pcm(opening,pOpening,0)*(1.f-take);
            r=pcm(opening,pOpening++,1)*(1.f-take);
            if(take==0.f)return;
            l+=pcm(loop,pLoop,0)*take;
            r+=pcm(loop,pLoop,1)*take;
        }else{
            l=pcm(loop,pLoop,0);r=pcm(loop,pLoop,1);
        }
        if(++pLoop==frames(loop)) pLoop=0;
    }

public:
    void set(Stage next,bool subdued) noexcept {
        quiet=subdued;
        if(next==command)return;
        if(next==Stage::Walk && prime()){
            pOpening=pLoop=pEnding=0;
            playing=true;resolving=false;
        }else if(next==Stage::Watered && command==Stage::Walk && playing){
            pEnding=0;resolving=true;
        }
        command=next;
    }
    bool active() const noexcept {return playing;}
    void mix(float& l,float& r) noexcept {
        const float target=command==Stage::Off?0.f:quiet?.36f:1.f;
        wet+=(target-wet)*.00051f;
        if(command==Stage::Off && wet<.0001f){
            playing=false;resolving=false;wet=0.f;return;
        }

        float a=0.f,b=0.f,body=wet;
        if(!resolving||pEnding<blend)walkSample(a,b);
        if(resolving){
            const size_t remaining=frames(ending)-pEnding;
            const float take=curve(pEnding,blend);
            a=a*(1.f-take)+pcm(ending,pEnding,0)*take;
            b=b*(1.f-take)+pcm(ending,pEnding,1)*take;
            body*=curve(remaining-1,home);
            if(++pEnding==frames(ending)){
                playing=false;resolving=false;wet=0.f;
            }
        }
        // Only the score bed steps back. Environment, water foley and voices stay independent.
        const float bed=1.f-.59f*body;
        l=bed*l+body*a;
        r=bed*r+body*b;
    }
};
