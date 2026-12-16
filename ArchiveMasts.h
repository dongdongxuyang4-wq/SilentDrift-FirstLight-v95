#pragma once

inline constexpr float ArchiveDialPeriod=3.60f,ArchiveDialOpen=.33f,ArchiveDialClose=.64f,
    ArchiveDialHold=3.6f;
inline constexpr float ArchiveGateZ=50.f;
inline constexpr float ArchiveConfluenceGate=4.46f,ArchiveConfluenceOpen=6.64f,
    ArchiveConfluenceReturn=8.87f,ArchiveConfluenceDuration=10.02f;
inline constexpr V ArchiveMastColors[]={{.47f,.83f,1.f},{1.f,.66f,.52f}};
inline V archiveMastPoint(float x,float z){return {x,floorAt(4,x,z),z};}
inline const auto& archiveEchoPosts(){
    static const std::array<V,2> posts={archiveMastPoint(-36.1f,10.3f),archiveMastPoint(-34.55f,14.65f)};
    return posts;
}
inline V archiveClockPad(){return archiveMastPoint(34.8f,22.5f);}
inline bool onArchivePad(V at,V pad,float radius=1.18f){
    return horizontal(at,pad)<radius&&std::abs(at.y-pad.y)<1.55f;
}
inline const auto& archiveConduits(){
    static const std::array<std::array<V,6>,2> conduits={{
        {archiveMastPoint(-31,15),archiveMastPoint(-24,22),archiveMastPoint(-16,34),
         archiveMastPoint(-4.25f,46),archiveMastPoint(-4.25f,59),archiveMastPoint(0,67)},
        {archiveMastPoint(31,28),archiveMastPoint(25,35),archiveMastPoint(15,40),
         archiveMastPoint(4.25f,46),archiveMastPoint(4.25f,59),archiveMastPoint(0,67)}
    }};
    return conduits;
}
inline V archiveConduitPoint(int branch,float progress){
    const auto& path=archiveConduits()[branch];
    const float step=sat(progress)*float(path.size()-1);
    const size_t index=std::min(static_cast<size_t>(step),path.size()-2);
    const V at=mix(path[index],path[index+1],step-float(index));
    return archiveMastPoint(at.x,at.z);
}
inline float archiveConfluenceFlow(float age){return smooth((age-.55f)/(ArchiveConfluenceOpen-.55f));}
struct ArchiveMastRun {
    int echoSamples=0;
    float heldUntil=0,heldPhase=0;
    float remaining(float time) const{return std::max(0.f,heldUntil-time);}
    float phase(float time) const{return remaining(time)>0?heldPhase:std::fmod(time,ArchiveDialPeriod)/ArchiveDialPeriod;}
    bool window(float time) const{
        const float point=phase(time);
        return point>=ArchiveDialOpen&&point<ArchiveDialClose;
    }
};
