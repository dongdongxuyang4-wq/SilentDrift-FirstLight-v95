#pragma once

inline constexpr uint32_t DawnRelayDone=1, ArchiveRelayNorth=2, ArchiveRelaySouth=4;
inline constexpr float DawnRelayHold=1.20f, ArchiveRelayHold=.68f, RelayReach=6.35f;
inline const auto& relayStops(){
    static constexpr std::array<Stop,5> locations={{
        {Kind::RelayTerminal,0,-25,-15,L"暗潮检修台",L"第十一舰 · 暗潮中继",
         L"先用 F 启动电源。当活动中继经过两盏导灯之间，按 R 把它留在导电位置，电压稳定后才会接通病房。",{.58f,.88f,.98f}},
        {Kind::RelayTerminal,1,12,15,L"分路检修台",L"档案环 · 双路留声",
         L"用 F 启动抄录线。在紫色或琥珀色的地砖按 V 录下静止回声。重放时，回声会把对应记录接到输出端。两段可以分别修复。",{.77f,.68f,1}},
        {Kind::RelayOutput,0,-8,-10,L"诊室应急电",L"潮管两端",
         L"最后一次断电时，夜班护士把手电挂在水管上。现在这一段管线能为两间应急病房供电。",{.49f,1,.80f}},
        {Kind::RelayOutput,1,30,25.6f,L"离岸航迹",L"他们航过的路",
         L"这是一份住民手画的航图。第一行日期之后，仍有三处等待填写的泊点。",{.73f,.60f,1}},
        {Kind::RelayOutput,2,30,16.4f,L"候船留声",L"她报出了名字",
         L"有位候船者没有读出腕带编号。她报出了同伴替她选的名字，停了一会儿，又自己念了一遍。",{1,.76f,.47f}}
    }};
    return locations;
}
inline V relayPoint(int chapter,float x,float z){return {x,floorAt(chapter,x,z),z};}
inline V relaySource(int chapter){return chapter==3?relayPoint(3,-26,-10):relayPoint(4,14.3f,21);}
inline V relayFixed(int chapter){return chapter==3?relayPoint(3,-20,-10):relayPoint(4,20,21);}
inline V relayTrack(float phase){return relayPoint(3,-14.2f,-10.f+9.1f*std::sin(phase));}
inline V relayEchoMark(int branch){return relayPoint(4,24.4f,branch?17.8f:24.2f);}

template<size_t Size> struct CircuitGraph {
    std::array<V,Size> points{};
    std::array<bool,Size> live{};
    std::array<int,Size> from{};
    CircuitGraph(){from.fill(-1);}
};
struct RegionalRelay {
    float phase=0,brake=0;
    std::array<float,2> charge{};
};
struct BladeMotion {
    int phase=0;
    float age=0;
    bool impacted=false;
    float length() const{return phase==3?.43f:.24f;}
    float contact() const{return phase==3?.132f:.085f;}
};
