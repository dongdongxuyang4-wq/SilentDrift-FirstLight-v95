#pragma once

inline constexpr uint32_t WitnessOpen=1,WitnessWest=2,WitnessEast=4,WitnessBoth=WitnessWest|WitnessEast;
inline constexpr float WitnessShelterRadius=2.25f;

inline const auto& witnessStops(){
    static constexpr std::array<Stop,3> stops={{
        {Kind::WitnessHall,0,-3.7f,46.4f,L"返声厅",L"未发出的证词",L"",{.61f,.90f,.94f}},
        {Kind::WitnessSource,0,-30.8f,30.4f,L"西廊试听机",L"落雨之前",L"",{.64f,.83f,1}},
        {Kind::WitnessSource,1,36.8f,18.7f,L"东廊试听机",L"第一声敲门",L"",{.99f,.77f,.46f}}
    }};
    return stops;
}
inline uint32_t witnessDelivery(int branch){return branch?WitnessEast:WitnessWest;}
inline V witnessGround(float x,float z){return {x,floorAt(4,x,z),z};}
inline V witnessTrack(int branch,float fraction,float offset){
    const Stop& home=witnessStops()[0];
    const Stop& source=witnessStops()[branch+1];
    const V axis=unit({home.x-source.x,0,home.z-source.z});
    return witnessGround(mix(source.x,home.x,fraction)+axis.z*offset,mix(source.z,home.z,fraction)-axis.x*offset);
}
inline V witnessShelter(int branch,int index){
    return witnessTrack(branch,index?.69f:.34f,branch?-5.9f:5.9f);
}
struct WitnessField {V at;float radius;};
inline WitnessField witnessField(int branch,int index,float time){
    const float phase=time*(.84f+index*.13f)+index*1.45f+branch*.92f;
    return {witnessTrack(branch,.24f+index*.247f+.036f*std::sin(phase*.71f),
        std::sin(phase)*(branch?3.85f:3.45f)),4.18f+index*.36f+branch*.40f};
}
inline float witnessExposure(V at,int branch,float time){
    float exposure=0;
    for(int i=0;i<3;i++){
        const auto field=witnessField(branch,i,time);
        exposure=std::max(exposure,smooth((1.f-horizontal(at,field.at)/field.radius)*2.15f));
    }
    return exposure;
}
inline bool inWitnessShelter(V at,int branch){
    for(int i=0;i<2;i++){
        const V post=witnessShelter(branch,i);
        if(horizontal(at,post)<WitnessShelterRadius&&std::abs(at.y-post.y)<1.25f)return true;
    }
    return false;
}
struct WitnessRun{
    int branch=-1;
    float charge=1.f,exposure=0.f;
    bool sheltered=false;
    bool active() const{return branch>=0;}
};
