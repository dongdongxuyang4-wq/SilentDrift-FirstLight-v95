#pragma once
#include <algorithm>

namespace PassageHood {
constexpr float postX=5.25f,postZ=-5.11f,standX=6.10f,standZ=-6.05f;
constexpr float reach=1.58f,leave=1.92f;
constexpr wchar_t action[]=L"拨开检修口挡片";
constexpr wchar_t title[]=L"右舷检修道";
struct Visit {
    float angle=0.f,until=0.f;
    bool open=false;
    void press(float now){open=!open;if(open)until=now+3.3f;}
    void advance(float dt,float now){
        if(open&&now>=until)open=false;
        angle=std::clamp(angle+(open?1.f:-1.f)*std::clamp(dt,0.f,.10f)/(open?.55f:.39f),0.f,1.f);
    }
};
}
