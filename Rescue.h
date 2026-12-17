#pragma once

inline constexpr int RescueRaiderFirst=28,RescueRaiderLast=30;
inline constexpr float RescueClockCycle=2.65f;
inline constexpr float RescueGoldIn106=1.4f,RescueGoldOut106=2.08f;
inline constexpr float RescueGateRange106=4.5f,RescueLinkRange106=6.5f;
inline const auto& rescueStops(){
    static constexpr std::array<Stop,2> stops={{
        {Kind::RescueDesk,0,-18,-22.1f,L"蓝窗撤离台",L"到北岸的三位病人",
         L"白芦笙指着转运单上的三个空格。\n「北岸在等这三位。你护着舱走，我得亲眼看着他们进了病房，才能在这儿打勾。」\n走西堤要用回声给牵引台送电。内轨更短，得用引钟术停住闸锁。",{.53f,.94f,1}},
        {Kind::RescueLanding,0,-12,13,L"北岸接诊站",L"蓝窗还亮着",
         L"白芦笙补全了三个名字，在每个名字后面打了勾。\n「今天的转运单，一个空格也没留。」",{1,.80f,.52f}}
    }};
    return stops;
}
inline const wchar_t* rescueResumeLine(int route,int stage,bool cleared){
    if(stage==1)return L"白芦笙：「还没到闸口。转运舱在蓝窗撤离台旁等你。」";
    if(stage==2)return route==1?L"白芦笙：「舱在西堤闸口。先录下回声，再去牵引台送电。」":
        L"白芦笙：「舱在内轨闸口。等灯变金，再用引钟术。」";
    if(cleared)return route==1?L"白芦笙：「西堤闸口安全了。跟着转运舱去北岸吧。」":
        L"白芦笙：「内轨闸口安全了。跟着转运舱去北岸吧。」";
    return route==1?L"白芦笙：「西堤的闸还开着。先护住舱，赶走闸口的袭击者。」":
        L"白芦笙：「内轨的闸还开着。先护住舱，赶走闸口的袭击者。」";
}
inline V rescuePoint(int route,int index){
    static constexpr float points[2][5][2]={
        {{-17,-21.6f},{-23,-13.4f},{-23,-5.4f},{-24,3.7f},{-12,13}},
        {{-17,-21.6f},{-12,-15.0f},{-8,-8.1f},{-4,2.8f},{-12,13}}
    };
    const auto& point=points[route-1][index];
    return {point[0],floorAt(3,point[0],point[1]),point[1]};
}
inline V rescueEchoPlate(){
    constexpr float x=-25.2f,z=-6.7f;
    return {x,floorAt(3,x,z),z};
}
inline V rescueTerminal(int route){
    const V origin=rescuePoint(route,2);
    const float x=origin.x+(route==1?2.8f:1.1f),z=origin.z+1.f;
    return {x,floorAt(3,x,z),z};
}
struct RescueTransit {
    V at{};
    int leg=1;
    float integrity=100,clock=0,pressure=0,yaw=0;
    bool active=false,ambush=false;
    // One transient discharge on a real shared refill. Never serialized.
    V donor106{};
    float sharedAt106=-10.f,gained106=0.f;
    // These accents belong to live actions, never to loading a checkpoint.
    float gateAt109=-30.f,clearAt109=-30.f;
};
