#pragma once

inline constexpr float DawnWestChargeTime=11.5f,DawnWestReceiverRange=4.15f,DawnEastHold=.70f;
inline constexpr float DawnPowerWardCue=4.28f,DawnPowerReturn=8.88f,DawnPowerDuration=10.08f;
inline constexpr float DawnBreakerX=-18.8f,DawnBreakerZ=15.3f;

inline V dawnFeedPoint(int branch,int index){
    constexpr float points[2][6][2]={
        {{-27.f,18.f},{DawnBreakerX,DawnBreakerZ},{-15.4f,13.5f},{-11.3f,1.f},{-15.3f,-8.5f},{-18.f,-17.f}},
        {{26.f,17.f},{19.4f,15.4f},{10.6f,8.5f},{1.2f,1.4f},{-8.6f,-8.8f},{-18.f,-17.f}}
    };
    const float x=points[branch][index][0],z=points[branch][index][1];
    return {x,floorAt(3,x,z)+.15f,z};
}

inline V dawnFeedTint(int branch){
    return branch==0?V{.38f,.91f,.80f}:V{.66f,.67f,1.f};
}

inline const auto& dawnFeedTrails(){
    static const auto trails=[]{
        std::array<std::array<V,21>,2> paths{};
        for(int branch=0;branch<2;branch++){
            for(int step=0;step<21;step++){
                const int link=std::min(4,step/4);
                V at=mix(dawnFeedPoint(branch,link),dawnFeedPoint(branch,link+1),(step-link*4)*.25f);
                at.y=floorAt(3,at.x,at.z)+.23f;
                paths[branch][step]=at;
            }
        }
        return paths;
    }();
    return trails;
}
