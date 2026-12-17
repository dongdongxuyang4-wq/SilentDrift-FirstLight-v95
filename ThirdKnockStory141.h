#pragma once
// Silent Drift v141. Actor/environment presentation only. Local elapsed time
// starts at the explicit "留在这里听" choice. Cancel by ceasing to sample.
namespace ThirdKnockStory141 {
    constexpr float kNearSec = .38f;
    constexpr float kRepeatSec = .98f;
    constexpr float kAnswerSec = 1.95f;
    constexpr float kReplySec = 2.29f;
    constexpr float kFinishSec = 3.15f;
    constexpr const wchar_t* kListenLabel = L"留在这里听";
    constexpr const wchar_t* kLeaveLabel = L"先走";
    constexpr const wchar_t* kWillingReply = L"沈见潮：「收到了。你先过。」";
    enum class Beat { Quiet, Near, Repeat, Answer };

    struct Pose {
        float headTowardSourceM;
        float shoulderAwayM;
        float grilleOffsetM;
    };

    inline float clamp01(float a) {
        return a < 0.f ? 0.f : a > 1.f ? 1.f : a;
    }
    inline float ease(float a) {
        const float x = clamp01(a);
        return x*x*(3.f-2.f*x);
    }
    inline float ramp(float begin, float end, float t) {
        return ease((t-begin)/(end-begin));
    }
    // One local, rapidly damped deflection. No brightness pulse, screen flash,
    // HUD shaker, camera motion, large ring or whole prop translation.
    inline float grilleTap(float age, float strokeM) {
        return strokeM*(
            1.00f*(ramp(0.f,.032f,age)-ramp(.032f,.072f,age))
            -.45f*(ramp(.060f,.090f,age)-ramp(.090f,.126f,age))
            +.12f*(ramp(.115f,.143f,age)-ramp(.143f,.180f,age)));
    }
    inline Pose pose(float t) {
        if(t<0.f || t>=kFinishSec)return {};
        const float listen = .019f*(ramp(.42f,.76f,t)-ramp(1.00f,1.28f,t))
                           + .053f*(ramp(1.98f,2.18f,t)-ramp(2.23f,2.59f,t));
        const float makeRoom = .035f*(ramp(2.38f,2.70f,t)-ramp(2.84f,kFinishSec,t));
        const float grille = grilleTap(t-kNearSec,.006f)
                           + grilleTap(t-kRepeatSec,.005f)
                           + grilleTap(t-kAnswerSec,.008f);
        return {listen,makeRoom,grille};
    }
}
// Integration:
// - Chapter 1, the stationary Shen Jianchao at (6.5,6), not a follower or reunion.
// - Preserve original first-chapter speech; optional listen is neutral, never a
//   prerequisite to the original recruit path. Leave range/combat/dialogue/recruit
//   cancels; never queue/replay missed knocks after exit. Keep history and save untouched.
// - After the third actual sound event: turn high in the same sprite, then yield with
//   shoulders. Do not move collision, foot anchors, AI, prop meshes as a whole or camera.
//   If full-body cels cannot support a partial pivot, use the existing facing/neutral
//   angle as a fallback, or omit the lean; never overlay a second Shen.
// - Map positive head offset toward the nearby source in the world and positive
//   shoulder offset away. Keep ankle coordinates fixed. Animate a single visible
//   small grille edge/strip only; without a suitable strip, use a grounded seam tremor.
// - The optional nonmodal reply may appear once at kReplySec only while still within
//   the valid active state and after the confirmed third edge. Prefer no subtitle to
//   displacing an active HUD/prompt. Keep normal game input and the camera live.
// - Audio restarts only on each new voluntary start; no credit/setup for recruitment.
//   Do not identify the sender or imply changed outcomes in later chapters.