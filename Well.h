#pragma once

inline constexpr float WellReach=6.35f, WellChargeTime=.68f;
inline const auto& wellStops(){
    static constexpr std::array<Stop,3> stops={{
        {Kind::WellConsole,0,-23,58,L"回声潮井",L"潮水以下的线",
         L"盐层里还埋着一条电路。两枚铜芯碰不到彼此，就沿地面重新摆。\n按 E 搬起或放下铜芯。靠近左边的方桩按 F，给线路送电。\n正在重放的回声也能当一枚导体。",{.98f,.74f,.40f}},
        {Kind::WellSource,0,-24,64,L"潮汐电源",L"一段旧电路",
         L"脉冲可以启动电源。让铜芯和回声把电一路接到东边的水门。",{.44f,.95f,.89f}},
        {Kind::WellGate,0,-7,64,L"潮井水门",L"潮底留灯",
         L"水门后存着一份盐海水文记录。线路通电时，水门上的灯会依次点亮。",{.70f,.77f,1.f}}
    }};
    return stops;
}
inline V wellHome(int i){const float x=i?-12.f:-18.f,z=i?59.f:69.f;return {x,surface(x,z),z};}
inline bool wellArea(V p){return p.x>=-28.f&&p.x<=-3.f&&p.z>=55.f&&p.z<=73.f;}
struct WellMotion{
    std::array<V,2> cores{};
    std::array<V,2> speed{};
    std::array<float,2> roll{};
    int carried=-1;
    bool settling=false;
    float charge=0;
};
struct WellGrid{
    std::array<V,5> points{};
    std::array<bool,5> live{};
    std::array<int,5> from{-1,-1,-1,-1,-1};
    bool connected() const{return live[3];}
};
