#pragma once

inline constexpr float BeaconEchoCue=1.10f,BeaconCommitCue=4.32f,BeaconReplyCue=9.76f;
inline constexpr float BeaconReturnCue=13.88f,BeaconCinemaDuration=15.12f;

inline V shoreBeaconTint(int ending){
    return ending==1?V{1.f,.76f,.39f}:V{.44f,.86f,1.f};
}
inline float shoreBeaconLampLevel(int ending,int index,float age){
    if(!ending)return 0.f;
    if(age<0)return 1.f;
    const float delay=ending==1?index*.82f:.24f+index*.11f;
    return smooth((age-BeaconCommitCue-delay)/.51f);
}

inline V shoreBeaconLantern(V tower,int index){
    constexpr std::array<V,3> offsets={V{-3.70f,0,-.45f},V{3.35f,0,.80f},V{.20f,0,4.70f}};
    V lantern=tower+offsets[index];
    lantern.y=floorAt(2,lantern.x,lantern.z);
    return lantern;
}
