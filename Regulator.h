#pragma once

inline constexpr int DawnScan=1,DawnRing=2,DawnTripleScan=3,DawnReturnScan=4;
inline constexpr float DawnShellHealth=.66f,DawnOverloadHealth=.33f,DawnEchoDelay=.78f;
inline constexpr float DawnScanReach=14.f,DawnScanHalfWidth=1.57f,DawnRingInner=2.35f,DawnRingOuter=9.f;
inline constexpr float DawnOverloadDuration=7.45f,DawnShutdownDuration=5.96f;

struct DawnScanLayout {
    std::array<float,3> headings{};
    int count=1;
};
inline constexpr DawnScanLayout dawnScanLayout(int pattern){
    if(pattern==DawnTripleScan)return {{0,-.58f,.58f},3};
    if(pattern==DawnReturnScan)return {{-.29f,.29f,0},2};
    return {};
}
inline bool dawnScanHits(V delta,float bearing,int pattern){
    const float range=std::hypot(delta.x,delta.z);
    if(pattern==DawnRing)return range>DawnRingInner&&range<DawnRingOuter;
    const auto lanes=dawnScanLayout(pattern);
    const float angle=std::atan2(delta.x,delta.z)-bearing;
    for(int lane=0;lane<lanes.count;lane++){
        const float relative=angle-lanes.headings[lane];
        const float forward=std::cos(relative)*range;
        if(forward>0&&forward<DawnScanReach&&std::abs(std::sin(relative)*range)<DawnScanHalfWidth)return true;
    }
    return false;
}

struct RegulatorRun {
    float echoTimer=0,echoBearing=0;
    V echoOrigin{},shutdownAt{};
};
