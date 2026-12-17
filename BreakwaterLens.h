#pragma once
#include <algorithm>
namespace BreakwaterLens {
constexpr float x=-39.35f,z=78.30f,stepX=-38.10f,stepZ=79.70f,reach=1.95f,contact=2.40f;
constexpr wchar_t action[]=L"转动记录仪的镜框";
constexpr wchar_t title[]=L"断潮堤 · 拨去反光";
struct Visit {
    float reveal=0.f,until=0.f;
    bool turned=false;
    void press(float now){turned=!turned;if(turned)until=now+4.0f;}
    void step(float dt,float now){
        if(turned&&now>=until)turned=false;
        reveal=std::clamp(reveal+(turned?1.f:-1.f)*std::clamp(dt,0.f,.10f)/.52f,0.f,1.f);
    }
};
}
