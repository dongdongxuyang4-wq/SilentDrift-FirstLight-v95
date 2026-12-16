#pragma once

inline constexpr uint32_t RiftOpen=1,RiftGround=2,RiftRidge=4,RiftFight=8,RiftCleared=16;
inline constexpr uint32_t RiftSamples=RiftGround|RiftRidge;
inline constexpr int RiftKeeperId=36;
inline constexpr float RiftSampleTime=1.32f;
inline constexpr float RiftFieldRadius=5.7f;
inline constexpr float RiftSweepReach=5.3f,RiftRingInner=2.05f,RiftRingOuter=8.25f;

inline const auto& riftStops(){
    static constexpr std::array<Stop,4> stops={{
        {Kind::RiftStation,0,77.7f,34,L"背风测站",L"旧表上多了一场晴天",
         L"沈见潮：「表格上的明天又被抄成了今天。先去低处和山脊各量一次风。两台仪器谁先读都行。」",{.66f,.95f,.85f}},
        {Kind::RiftGround,0,85.2f,41.6f,L"低谷集风筒",L"给风留一秒",
         L"靠近后按 F 启动集风筒，留在仪器旁等读数稳定。遇到风核时，等它移开再采样。",{.52f,.89f,.95f}},
        {Kind::RiftRidge,0,97.5f,56.1f,L"山脊风针",L"离地的那一声",
         L"老风针在石脊上转了太久。今天第一次有人站到它旁边，把声音和日期一起写下。",{1,.78f,.46f}},
        {Kind::RiftArena,0,92.6f,45.9f,L"风谷定标台",L"被风罩住的守风机",
         L"测站要重新校准守风机。它在移动风核里有护壳。站到风核之外，把它引到清风里再出剑。",{.89f,.73f,1}}
    }};
    return stops;
}

inline V riftField(float time){
    const float x=94.2f+2.15f*std::sin(time*.62f),z=45.0f+1.9f*std::cos(time*.79f);
    return {x,surface(x,z),z};
}

struct RiftRun{
    bool sampling=false,duel=false,rematch=false;
    float sample=0,elapsed=0;
};
