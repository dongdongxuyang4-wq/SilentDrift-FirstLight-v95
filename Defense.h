#pragma once

inline constexpr int DefenseDummyId=35;
inline constexpr float DashDuration=.23f;

inline V defenseFloor(){
    constexpr float x=11.3f,z=63.4f;
    return {x,surface(x,z),z};
}

struct DefenseMotion {
    float dashStarted=-100.f,parryAt=-100.f,evadeAt=-100.f,bearing=0;
    V dashOrigin{},contact{};
};

struct DefenseDrill {
    bool active=false,passed=false;
    int lesson=0;
};
