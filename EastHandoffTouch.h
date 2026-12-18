#pragma once
#include <algorithm>
#include <cmath>

namespace EastHandoffTouch {
inline constexpr float x=27.70f,z=25.40f,standX=x-.81f,standZ=z-.80f;
inline constexpr float pressX=x-.53f,pressZ=z-.24f,fixtureRadius=1.08f;
inline constexpr float leave=1.64f,maxPalmReach=.86f;
inline constexpr float firstContact=.31f,latchContact=.60f,holdEnd=1.42f,finish=1.92f;
inline constexpr wchar_t action[]=L"压一下送诊交接印";
inline constexpr wchar_t title[]=L"东塔 · 送诊交接";
inline constexpr float clamp01(float value){return std::clamp(value,0.f,1.f);}
inline constexpr float eased(float value){value=clamp01(value);return value*value*(3.f-2.f*value);}
inline constexpr float stroke(float t){
    if(t<firstContact)return .63f*eased((t-.10f)/(firstContact-.10f));
    if(t<latchContact)return .63f+.37f*eased((t-firstContact)/(latchContact-firstContact));
    if(t<holdEnd)return 1.f;
    return 1.f-eased((t-holdEnd)/(finish-holdEnd));
}
inline constexpr float slide(float press){return eased((press-.15f)/.85f);}
struct Run {
    float age=0.f,press=0.f;
    bool active=false;
    unsigned cue=0,companion=0;
    bool begin(bool nearVisibleCompanion){
        if(active||press>.02f)return false;
        active=true;age=0.f;cue=0;companion=nearVisibleCompanion?1u:0u;
        return true;
    }
    void step(float dt,bool allowed){
        cue=0;
        if(!allowed){active=false;companion=0;}
        if(!active){press=std::max(0.f,press-dt*4.f);return;}
        const float was=age;
        age=std::min(age+dt,finish);
        if(was<firstContact&&age>=firstContact)cue|=1u;
        if(was<latchContact&&age>=latchContact)cue|=2u;
        active=age<finish;
        press=stroke(age);
    }
};
inline bool approach(float px,float pz,float facingX,float facingZ){
    const float dx=pressX-px,dz=pressZ-pz;
    const float handGap=std::hypot(dx,dz);
    // A legal default-facing shoulder-side reach, not a camera target.
    // Body stays left of the paper; palm is its own anchor.
    return px>=x-1.03f&&px<=x-.61f&&pz>=z-1.08f&&pz<=z-.66f&&
        handGap<=maxPalmReach&&(dx*facingX+dz*facingZ)>=.53f*handGap;
}
inline float protagonistReach(const Run& run){
    if(!run.active)return 0.f;
    return eased((run.age-.035f)/.19f)*(1.f-eased((run.age-.70f)/.33f));
}
inline float accompanyingGlance(const Run& run,bool stillNearAndVisible){
    if(!run.active||!run.companion||!stillNearAndVisible)return 0.f;
    return eased((run.age-firstContact)/.23f)*(1.f-eased((run.age-1.05f)/.38f));
}
}
