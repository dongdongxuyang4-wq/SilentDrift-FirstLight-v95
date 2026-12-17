#pragma once
#include <algorithm>
namespace WallPoem147 {
constexpr int member=5;
constexpr float wallX=11.019f, faceX=10.918f, z=-1.184f;
constexpr float hingeX=faceX-.030f, hingeY=1.057f;
constexpr float openAngle=1.22f;
constexpr float reach=1.62f, graspLimitX=10.27f, releaseGap=1.85f, maxWatch=5.5f;
constexpr wchar_t prompt[]=L"滑开舱壁检视盖";
constexpr wchar_t title[]=L"舱壁上的诗";
struct Visit {
    float progress=0.f, began=-100.f;
    bool lifting=false;
    void lift(float now) { if(!lifting && progress<.05f){lifting=true;began=now;} }
    void release() { lifting=false; }
    void step(float dt) {
        const float delta=std::clamp(dt,0.f,.10f);
        progress=std::clamp(progress+(lifting ? delta/.62f : -delta/.48f),0.f,1.f);
    }
    bool responding() const {return lifting && progress>=.77f;}
    float angle() const {return openAngle*progress*progress*(3.f-2.f*progress);}
};
}
