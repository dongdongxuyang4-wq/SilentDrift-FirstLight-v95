#pragma once

inline constexpr float ReturnBoatLeave=1.12f;
inline constexpr float ReturnBoatLanding=4.12f;
inline constexpr float ReturnBoatHandoff=7.45f;
inline constexpr float ReturnBoatDuration=8.68f;

inline constexpr float FerryClockCue=4.35f,FerryLandCue=9.05f,FerryReturnCue=14.55f,FerryDuration=15.80f;
inline constexpr V DawnWorldOrigin{64.f,0.f,281.f};

inline V dawnFerryPosition(int chapter,float progress){
    progress=smooth(progress);
    if(chapter==2){
        const float x=mix(66.6f,76.2f,progress),z=mix(114.8f,123.1f,progress);
        return {x,floorAt(2,x,z)+.27f+2.54f*progress,z};
    }
    const float x=mix(7.4f,3.55f,progress),z=mix(-38.1f,-29.8f,progress);
    return {x,floorAt(3,x,z)+.18f+2.22f*(1-progress),z};
}

inline V dawnFerryTint(int ending){
    return ending==2?V{.50f,.87f,1.f}:V{1.f,.76f,.41f};
}

inline V dawnFerryWorldPosition(float progress){
    const V shore=dawnFerryPosition(2,0.f);
    const V dawn=dawnFerryPosition(3,1.f)+DawnWorldOrigin;
    const V climb{shore.x+7.f,84.f,shore.z+25.f};
    const V descent{dawn.x+4.5f,76.f,dawn.z-24.f};
    const float t=smooth(progress);
    return mix(mix(mix(shore,climb,t),mix(climb,descent,t),t),
               mix(mix(climb,descent,t),mix(descent,dawn,t),t),t);
}
