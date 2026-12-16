#pragma once

inline constexpr uint32_t HarborLampLit=1,HarborWindRead=2,HarborWatchClear=4;
inline constexpr uint32_t HarborAll=HarborLampLit|HarborWindRead|HarborWatchClear;
inline constexpr int HarborGuardFirst=33,HarborGuardLast=34;
inline constexpr float HarborWestLimit=-158.f,HarborSouth=-30.f,HarborNorth=49.f;
inline constexpr float HarborChartEast=-92.f;

inline bool harborNavigable(float x,float z,bool open){
    if(z<-56||z>135||x>105)return false;
    return x>=-105||(open&&x>=HarborWestLimit&&z>=HarborSouth&&z<=HarborNorth);
}
inline const auto& harborStops(){
    static constexpr std::array<Stop,5> stops={{
        {Kind::HarborSignal,0,-101,9,L"长风角应答站",L"海上有一盏灯在等",
          L"迟潮海峡的三处引航记录可以按任意顺序确认。点亮旧引水灯，乘风柱取得空中风向，再确保候潮台安全。",{.60f,.92f,.89f}},
        {Kind::HarborLamp,0,-123,0,L"旧引水灯",L"引水灯的第二个刻度",
         L"盐壳卡住了转镜。靠近灯座按 F 发一次脉冲，镜面会转向航道。",{.98f,.79f,.43f}},
        {Kind::HarborWatch,0,-144,24,L"候潮台",L"有人还在值班",
         L"沈见潮：「两具旧巡逻机还守着空泊位。等这个频道安静下来，我就能告诉第十九舰水有多深。」",{.81f,.70f,1}},
        {Kind::HarborDock,1,-118,-11,L"东侧外滩泊位",L"把船引向灯下",
         L"潮流推着缆绳向东。居住在长风角的人已经知道该去哪里接船。",{1,.77f,.43f}},
        {Kind::HarborDock,2,-149,22,L"西侧背风泊位",L"在背风处等一会儿",
         L"风在岛背安静了。来领信的人沿着木梯自己走到船边。",{.61f,.91f,1}}
    }};
    return stops;
}
inline V harborVent(){
    constexpr float x=-128,z=12;
    return {x,surface(x,z),z};
}
inline V harborWindEye(){
    constexpr float x=-134,z=18;
    return {x,std::max(surface(x,z)+4.0f,harborVent().y+7.0f),z};
}
inline V harborBoat(int berth,float settled){
    const Stop& dock=harborStops()[berth==1?3:4];
    const float t=smooth(settled);
    return {dock.x+mix(berth==1?4.f:-6.f,berth==1?1.7f:-1.6f,t),WATER+.12f,
        dock.z+mix(berth==1?-19.f:-13.f,berth==1?-3.2f:-2.7f,t)};
}
struct HarborRun{
    float moored=0;
};
