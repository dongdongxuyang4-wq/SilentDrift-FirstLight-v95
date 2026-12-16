#pragma once

inline constexpr int DispatchKeeperId=31,DispatchSentryId=32;
inline constexpr float DispatchHold=.64f,DispatchClockPeriod=2.8f;
enum DispatchStage{DispatchAvailable,DispatchDecode,DispatchChallenge,DispatchFight,DispatchReply,DispatchComplete};

inline const auto& dispatchStops(){
    static constexpr std::array<Stop,3> stops={{
        {Kind::DispatchDesk,0,5,-7,L"错签受理窗",L"名单之外",L"",{.88f,.76f,1}},
        {Kind::DispatchArena,0,-8,22,L"旧时校验台",L"被划去的到达时间",
         L"校验器只认旧轮次的签章。引钟术可以暂时冻结它的外壳，精准格挡也能打开反击窗口。",{1,.70f,.43f}},
        {Kind::DispatchDesk,1,-7,38,L"迟到件投递窗",L"给还在等的人",L"",{.57f,.91f,.83f}}
    }};
    return stops;
}
inline V dispatchPad(int route,int index){
    constexpr float x[]={7.8f,13.0f};
    const float z=route==1?27.4f:9.7f;
    return {x[index],floorAt(4,x[index],z),z};
}
inline bool onDispatchPad(V at,V pad){
    return horizontal(at,pad)<1.30f&&std::abs(at.y-pad.y)<1.25f;
}
struct DispatchState {
    float hold=0,clock=0,vent=0;
    bool clockReady() const{return clock>=1.42f&&clock<2.12f;}
};
