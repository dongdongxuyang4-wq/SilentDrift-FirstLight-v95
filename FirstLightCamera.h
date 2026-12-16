#pragma once
#include <algorithm>
#include <cmath>

// Lower deck only. Steering stays in player space. The orbit is applied to
// the physical boom before hull/cabinet clearance and the normal eye filter.
namespace first_light_camera {
    inline float ease(float x) {
        const float t=std::clamp(x,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }

    inline float approach(float metres,float alignment,bool linked) {
        // Start opening a line of sight as Lin enters the centre of view.
        // Give a linked player room to turn and keep both people in frame
        // while the response is on screen and forward movement resumes.
        const float awareness=ease((13.4f-metres)/4.f);
        const float centre=ease((alignment-.90f)/.085f);
        const float listen=linked?ease((alignment-.78f)/.16f):0.f;
        const float lead=awareness*std::max(centre*.47f,listen*.63f);
        const float close=ease((9.f-metres)/4.9f)*ease((alignment-.69f)/.27f);
        return lead+(1.f-lead)*close;
    }
    inline float step(float previous,float target,float seconds,bool snap) {
        if(snap)return target;
        const float weight=1.f-std::exp(-std::max(0.f,seconds)*(target>previous?7.6f:6.6f));
        return previous+(target-previous)*weight;
    }
}
