#pragma once

// Flight stops and patrol paths remain authored in ship-local metres.
// The Salt Sea terrain already uses the continuous world's coordinates.
inline constexpr V FlightWorldOrigin{0.f,20.f,-108.f};
inline constexpr float FlightForeHatchZ=40.f;
inline constexpr float GangwayHatchZ=FlightWorldOrigin.z+FlightForeHatchZ;
inline constexpr float GangwayShoreZ=-53.f;
inline constexpr float GangwayHalfWidth=1.50f;

inline V flightToWorld(V local){return local+FlightWorldOrigin;}
inline V worldToFlight(V world){return world-FlightWorldOrigin;}

inline bool gangwayContains(float x,float z,float inset=0.f){
    return std::abs(x)<=GangwayHalfWidth-inset&&z>=GangwayHatchZ&&z<=GangwayShoreZ;
}

inline float gangwayHeight(float x,float z){
    const float progress=smooth((z-GangwayHatchZ)/(GangwayShoreZ-GangwayHatchZ));
    return mix(FlightWorldOrigin.y,surface(x,GangwayShoreZ),progress);
}

inline V gangwayPoint(float x,float z){
    return {x,gangwayHeight(x,z),z};
}
