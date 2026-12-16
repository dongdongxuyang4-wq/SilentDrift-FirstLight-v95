#pragma once

inline constexpr int BridgeGuardId=7;
inline constexpr float BridgePhaseHealth=.52f,BridgeSweepRange=5.7f,BridgeSweepArc=.96f;
inline constexpr float BridgeLungeRange=8.8f,BridgeLungeWidth=1.0f;
inline constexpr float BridgeEchoTime=.76f,BridgeEchoArc=.64f,BridgeEchoRange=6.4f;
inline constexpr uint32_t BridgeLamps=3;

enum BridgePattern{BridgeSweep=1,BridgeLunge=2};

inline V bridgeLamp(int index){return {index?6.55f:-6.55f,0,34.4f};}

inline bool bridgeThreat(V target,V origin,float bearing,int pattern,bool echo=false){
    const V delta=target-origin;
    const float ahead=delta.x*std::sin(bearing)+delta.z*std::cos(bearing);
    const float across=delta.x*std::cos(bearing)-delta.z*std::sin(bearing);
    if(std::abs(delta.y)>=2.6f)return false;
    if(pattern==BridgeLunge)return ahead>-.30f&&ahead<BridgeLungeRange&&std::abs(across)<BridgeLungeWidth;
    const float gap=std::hypot(delta.x,delta.z);
    return gap<(echo?BridgeEchoRange:BridgeSweepRange)&&
        (gap<.25f||std::abs(std::atan2(across,ahead))<(echo?BridgeEchoArc:BridgeSweepArc));
}

struct BridgeRun {
    bool phase=false;
    uint32_t lamps=0;
    float exposed=0;
    float echoTimer=0;
    V echoOrigin{};
    float echoBearing=0;
    bool shielded() const{return phase&&lamps!=BridgeLamps&&exposed<=0;}
};
