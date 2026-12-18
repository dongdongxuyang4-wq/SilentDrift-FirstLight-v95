#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "ShipDecks.h"
#include "ThirdKnockStory141.h"
#include "BreakwaterLens.h"
#include "PassageHood.h"
#include "EastHandoffTouch.h"
#include "WallPoem147.h"
// Stability collector only. No clock, allocation or persisted state in normal play.
struct CheckpointObserver95 {
    virtual void boundary(unsigned stage,uint32_t revision) noexcept=0;
    virtual ~CheckpointObserver95()=default;
};
inline thread_local CheckpointObserver95* checkpointObserver95=nullptr;
constexpr float PI=3.14159265f;
struct V {
    float x=0,y=0,z=0;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(float n) const {return {x*n,y*n,z*n};}
    V& operator+=(V b) {*this=*this+b;return *this;}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(V a){return std::sqrt(dot(a,a));}
inline V unit(V a){return a*(1.f/std::max(.0001f,length(a)));}
inline float horizontal(V a,V b){return std::hypot(a.x-b.x,a.z-b.z);}
inline float mix(float a,float b,float n){return a+(b-a)*n;}
inline V mix(V a,V b,float n){return a+(b-a)*n;}
inline float sat(float a){return std::clamp(a,0.f,1.f);}
inline float smooth(float a){a=sat(a);return a*a*(3-2*a);}
inline float wrap(float a){return std::remainder(a,2*PI);}
inline uint32_t hash32(uint32_t a){a^=a>>16;a*=0x7feb352dU;a^=a>>15;a*=0x846ca68bU;return a^(a>>16);}
inline float rand01(uint32_t a){return float(hash32(a)&0xffffffU)/float(0x1000000);}
inline float noise(float x,float z){
    return std::sin(x*.077f+z*.032f)*.54f+std::cos(z*.124f-x*.039f)*.29f+
           std::cos((x+z)*.226f)*.115f+std::sin(x*.48f-z*.37f)*.055f;
}
inline float hill(float x,float z,float cx,float cz,float sx,float sz,float height){
    return height*std::exp(-std::pow((x-cx)/sx,2.f)-std::pow((z-cz)/sz,2.f));
}
inline float saltTerraces(float x,float z){
    const float edge=smooth((std::abs(x)-73.f)/16.f);
    const float north=smooth((z-113.f)/15.f);
    const float western=hill(x,z,-88,58,17,36,8.6f)+hill(x,z,-100,102,12,16,10.5f);
    const float eastern=hill(x,z,96,41,13,41,8.4f)+hill(x,z,88,113,10,18,14.8f);
    const float cut=hill(x,z,94,81,10,8,-6.7f)+hill(x,z,-91,75,12,9,-5.2f);
    const float bands=std::sin((x+z*.43f)*.54f)*1.5f+std::sin((z-x*.5f)*.29f)*.77f;
    return edge*(western+eastern+cut+bands)+north*hill(x,z,-18,141,42,19,13.f);
}
inline float saltRidgeRelief(float x,float z){
    const float width=smooth((x-9.f)/8.f)-smooth((x-27.f)/9.f);
    if(width<=0.f||z<.8f||z>47.5f)return 0.f;
    const float shear=(x-20.f)*.071f+.94f*std::sin(x*.47f)+.33f*std::sin(x*1.31f);
    const float length=smooth((z-4.f+shear)/6.25f)*(1.f-smooth((z-32.f+shear*.39f)/13.f));
    const float shelf=width*length;
    const float flank=smooth(shelf/.27f)*(1.f-smooth((shelf-.67f)/.32f));
    const float bedding=std::sin(shelf*19.5f+x*.29f-z*.14f)*.41f;
    const float wideJoint=1.f-smooth((std::abs(std::sin((x+.27f*z)*.71f))-.07f)/.28f);
    const float rib=std::cos(x*.79f+z*.26f)*.22f-wideJoint*.52f;
    return 13.f*shelf+flank*(bedding+rib);
}
inline constexpr float SaltReceiverX=-7.f,SaltReceiverZ=-24.f;
// Horizontal centre lines. Endpoints are on the working side of each radio,
// clear of its cabinet. Either branch can be walked back to the same fork.
inline constexpr V RadioPathFork{SaltReceiverX+.65f,0.f,SaltReceiverZ-1.65f};
inline constexpr std::array<V,5> RadioWestPath{{
    RadioPathFork,{-9.55f,0,-24.45f},{-14.f,0,-22.3f},{-18.f,0,-20.65f},{-21.6f,0,-18.95f}
}};
inline constexpr std::array<V,7> RadioEastPath{{
    RadioPathFork,{-4.5f,0,-23.6f},{-2.f,0,-20.7f},{2.5f,0,-18.5f},
    {7.f,0,-16.35f},{11.2f,0,-14.8f},{14.4f,0,-11.6f}
}};
// Turn north on the west side of the tide station, outside its porch rails.
inline constexpr std::array<V,6> RadioDockPath{{
    RadioWestPath.back(),{-20.55f,0,-16.25f},{-21.5f,0,-11.35f},
    {-24.7f,0,-6.f},{-28.8f,0,-2.4f},{-32.1f,0,2.75f}
}};
inline float shoreRadioPathDistance(float x,float z){
    float nearestSquared=1.e30f;
    const auto visit=[&](const auto& path){
        for(size_t i=1;i<path.size();++i){
            const V start=path[i-1],edge=path[i]-start;
            const float dx=x-start.x,dz=z-start.z;
            const float t=sat((dx*edge.x+dz*edge.z)/(edge.x*edge.x+edge.z*edge.z));
            const float u=dx-edge.x*t,v=dz-edge.z*t;
            nearestSquared=std::min(nearestSquared,u*u+v*v);
        }
    };
    visit(RadioWestPath);visit(RadioEastPath);visit(RadioDockPath);
    return std::sqrt(nearestSquared);
}
inline float shoreRadioPathMask(float x,float z){
    if(x< -34.f||x>16.2f||z< -27.4f||z>4.5f)return 0.f;
    return 1.f-smooth((shoreRadioPathDistance(x,z)-.78f)/.90f);
}
inline float baseShoreTerrain(float x,float z){
    float river=39.f+13.f*std::sin(z*.028f);
    float y=2.6f+3.4f*noise(x,z);
    y+=hill(x,z,-7,-42,47,29,20)+hill(x,z,-47,47,24,25,17);
    y+=hill(x,z,63,67,26,27,15)+hill(x,z,-58,98,24,28,23);
    y+=hill(x,z,2,119,20,16,7)+hill(x,z,-82,14,19,74,26);
    y+=hill(x,z,97,74,28,89,31)+hill(x,z,-67,160,38,29,42);
    y+=hill(x,z,57,170,36,40,42)+hill(x,z,3,176,23,22,16);
    y-=hill(x,z,river,76,18,67,7.1f);
    y+=saltRidgeRelief(x,z);
    y+=saltTerraces(x,z);
    if(x>78.f&&z>28.f&&z<61.f){
        const float shelf=smooth((x-78.f)/12.f)*smooth((z-28.f)/11.f)*smooth((61.f-z)/10.f);
        const float bench=24.f+.085f*(x-92.f)+.07f*(z-46.f)+noise(x*1.7f,z*1.8f)*.75f;
        y=mix(y,bench,shelf*.96f);
        y+=shelf*hill(x,z,99,56,3.9f,4.8f,2.4f);
    }
    if(x>=-105)return y;
    const float water=smooth((-105-x)/16.f);
    const float islands=hill(x,z,-125,9,13,14,11)+hill(x,z,-137,20,9,15,11)+
        hill(x,z,-143,29,9.8f,13,10)+hill(x,z,-119,-9,6.4f,7.5f,6.8f);
    const float inlet=hill(x,z,-143,7,7,9,-4.2f)+hill(x,z,-133,36,7,6,-3.1f);
    return mix(y,-4.5f+noise(x*.91f,z*1.24f)*.68f+islands+inlet,water);
}
inline float saltReceiverTerrace(float x,float z){
    const float dx=(x-SaltReceiverX)/4.2f,dz=(z-SaltReceiverZ+.58f)/3.9f;
    const float radius=dx*dx+dz*dz;
    return 1.f-smooth((radius-.36f)/.68f);
}
inline float saltReceiverGround(float x,float z,float hillLevel){
    constexpr float centreZ=SaltReceiverZ-.58f;
    constexpr float apronZ=centreZ-3.9f*.6f; // southern tangent of the flat platform
    constexpr float startZ=SaltReceiverZ-12.f;
    constexpr float laneHalf=2.8f,shoulder=3.7f;
    if(z<startZ||z>centreZ+4.f||x<SaltReceiverX-laneHalf-shoulder||x>2.f)return hillLevel;
    static const float level=baseShoreTerrain(SaltReceiverX,SaltReceiverZ);
    const float terrace=saltReceiverTerrace(x,z);
    if(z>=centreZ)return mix(hillLevel,level,terrace);

    // Follow the fork painted by shoreTrail. Carry a broad bed around the
    // bend, then merge both shoulders into the existing oval platform.
    const float trunk=4.f+10.f*std::sin(z*.044f);
    const float centre=mix(trunk,SaltReceiverX+.26f,smooth((z-SaltReceiverZ+6.4f)/4.9f));
    const float lane=1.f-smooth((std::abs(x-centre)-laneHalf)/shoulder);
    const float coverage=mix(lane,terrace,smooth((z-apronZ)/(centreZ-apronZ)));
    if(coverage<=0.f)return hillLevel;
    if(z>=apronZ)return mix(hillLevel,level,coverage);

    // Join the natural hillside across the first three metres. Each strip
    // inherits its own crossfall from the hill and becomes level at the toe.
    constexpr float join=3.f,anchorZ=startZ+join*.5f,toe=1.6f;
    const float run=apronZ-z;
    const float rise=run<toe?run*run/(2.f*toe):run-toe*.5f;
    const float grade=(baseShoreTerrain(x,anchorZ)-level)/(apronZ-anchorZ-toe*.5f);
    return mix(hillLevel,level+rise*grade,coverage*smooth((z-startZ)/join));
}
// A gently graded bed, tangent to the original hill beyond its dressed edges.
// Shared by visual ground, collisions, footing samples, plants and sound.
inline bool clockPaving(float x,float z,float border=0.f){
    const float u=std::abs(x+22.f),v=z-25.f;
    if(v< -2.08f-border||v>4.68f+border)return false;
    const float span=v< -1.56f?3.2f:v< -1.04f?3.84f:v>4.16f?2.56f:v>3.64f?3.2f:4.48f;
    return u<span+border;
}
// Resolve the walking surface against the rendered outcrops. Keep this
// separate from terrain evaluation, which is itself used to bake their feet.
inline float shoreOutcropFloor(float x,float z,float soilLevel);
struct ReplyShelter {
    // Local width follows +Z, depth follows -X. The writing side faces the clock.
    static constexpr float x=-36.f,z=33.f;
    static float level(){static const float y=baseShoreTerrain(x,z);return y;}
    static bool paved(float px,float pz,float extra=0.f){
        return std::abs(pz-z)<3.18f+extra&&px>x-2.26f-extra&&px<x+2.42f+extra;
    }
    static bool solid(float px,float pz,float margin){
        const float u=pz-z,v=x-px;
        const bool desk=std::abs(u)<1.48f+margin&&std::abs(v-.77f)<.56f+margin;
        const bool posts=std::abs(std::abs(u)-2.25f)<.245f+margin&&std::abs(v-.89f)<.25f+margin;
        const bool stool=std::abs(u-1.98f)<.42f+margin&&std::abs(v+.45f)<.39f+margin;
        return desk||posts||stool;
    }
    static bool blocksLens(V q){
        const float h=q.y-level();
        return (h<2.25f&&solid(q.x,q.z,.15f))||
            (h<5.28f&&h>3.19f&&std::abs(q.z-z)<3.31f&&std::abs(x-q.x-.6f)<1.92f)||
            // The hanging cloth and its crossbar project beyond each post.
            (h>1.32f&&h<4.14f&&std::abs(std::abs(q.z-z)-2.25f)<.91f&&std::abs(x-q.x-.89f)<.82f)||
            (h<4.06f&&std::abs(std::abs(q.z-z)-2.25f)<.37f&&std::abs(x-q.x-.89f)<.42f);
    }
};
inline float courtAndShore(float x,float z){
    const float original=baseShoreTerrain(x,z);
    const float u=x+22.f,v=z-26.3f;
    if(std::abs(u)<9.f&&std::abs(v)<8.f){
        static const float centerLevel=baseShoreTerrain(-22.f,26.3f);
        static const float across=std::clamp((baseShoreTerrain(-17.f,26.3f)-baseShoreTerrain(-27.f,26.3f))*.1f,-.138f,.138f);
        static const float along=std::clamp((baseShoreTerrain(-22.f,30.3f)-baseShoreTerrain(-22.f,22.3f))*.125f,-.115f,.115f);
        const float ux=std::clamp((9.f-std::abs(u))/3.4f,0.f,1.f);
        const float vz=std::clamp((8.f-std::abs(v))/3.4f,0.f,1.f);
        const float weight=ux*ux*(3.f-2.f*ux)*vz*vz*(3.f-2.f*vz);
        return mix(original,centerLevel+u*across+v*along,weight);
    }
    const float approach=saltReceiverGround(x,z,original);
    // Ease only the terrace lip where the two paths leave the listening post.
    // Retain the flat paving, the southern approach and the natural contours
    // beyond the fork, including the separate tide station foundation.
    if(z<=RadioPathFork.z||z>=SaltReceiverZ+6.f||std::abs(x-SaltReceiverX)>=7.f)return approach;
    const float dx=(x-SaltReceiverX)/4.2f,dz=(z-SaltReceiverZ+.58f)/3.9f;
    const float radius=std::sqrt(dx*dx+dz*dz);
    if(radius<=.6f||radius>=1.64f)return approach;
    const float margin=1.f-smooth((shoreRadioPathDistance(x,z)-1.26f)/1.65f);
    if(margin<=0.f)return approach;
    static const float platform=baseShoreTerrain(SaltReceiverX,SaltReceiverZ);
    const float shoulder=mix(platform,original,smooth((radius-.6f)/1.04f));
    return mix(approach,shoulder,margin*smooth((z-RadioPathFork.z)/1.07f));
}
inline float shoreBeforeWalk(float x,float z){
    const float original=courtAndShore(x,z);
    if(std::abs(x-ReplyShelter::x)<6.8f&&std::abs(z-ReplyShelter::z)<7.5f){
        const float ax=smooth((6.8f-std::abs(x-ReplyShelter::x))/3.1f);
        const float az=smooth((7.5f-std::abs(z-ReplyShelter::z))/3.15f);
        return mix(original,ReplyShelter::level(),ax*az);
    }
    return original;
}
// The clock court, soil landing and writing pad share a continuous grade.
// Ease just the ends so the centre run stays mild even at running speed.
struct LetterWalk {
    static constexpr float bottom=-22.65f,top=-33.58f,firstStone=-26.40f;
    static constexpr float centre=33.f,half=1.62f;
    static bool stone(float x,float z,float rim=0.f){
        return x<=firstStone+rim&&x>=top-rim&&std::abs(z-centre)<=half+rim;
    }
    static float grade(float t){
        constexpr float shoulder=.165f;
        const float q=std::min(t,1.f-t);
        const float y=(q<shoulder?q*q/(2.f*shoulder):q-.5f*shoulder)/(1.f-shoulder);
        return t>.5f?1.f-y:y;
    }
    static float bed(float x){
        static const float lower=shoreBeforeWalk(-22.f,30.15f);
        return mix(lower,ReplyShelter::level(),grade(sat((bottom-x)/(bottom-top))));
    }
};
inline float terrain(float x,float z){
    const float raw=shoreBeforeWalk(x,z);
    if(x< -35.25f||x> -18.2f||z<=29.74f||z>=39.2f)return raw;
    const float east=smooth((-18.2f-x)/3.05f);
    const float west=smooth((x+35.25f)/1.2f);
    const float edge=smooth((z-29.74f)/1.51f)*smooth((39.2f-z)/4.4f);
    return mix(raw,LetterWalk::bed(x),east*west*edge);
}
constexpr float WATER=1.15f;
enum class FootSurface{Metal,Soil,Stone,Water};
inline float surface(float x,float z){return std::max(terrain(x,z),WATER-.23f);}

struct ShoreLandingBluff {
    float x, z, halfWidth, halfDepth, rise, lean;
    unsigned seed;
    // Early camera approach only. Mesh, walking, tangent and hard contact
    // always use the actual halfDepth.
    float approachHalfDepth = 0.f;
};

inline constexpr std::array<ShoreLandingBluff, 5> ShoreLandingBluffs{{
    { 7.5f, -41.8f, 3.65f, 3.40f, 3.3f,  .88f, 1829u},
    // Recess the western face of the east ridge inside its former footprint.
    // Keep the crest height, lean-to-width ratio and seeded strata.
    { 9.3f, -37.3f, 2.90f, 4.05f, 6.5f, .8555f, 3181u},
    {11.8f, -33.5f, 4.20f, 3.75f, 4.1f, 1.37f, 4127u},
    {-9.1f, -45.4f, 4.45f, 2.70f, 2.2f, -.71f, 5903u},
    // Recess the north and west faces while retaining the eastern socket
    // for the recall buoy and the lead distance for a lateral crossing.
    {-14.25f, -37.0f, 3.88f, 2.60f, 4.1f, -.826065f, 7207u, 4.05f},
}};

inline const ShoreLandingBluff* shoreLandingBluffAt(float x, float z, float padding) {
    for (const auto& bluff : ShoreLandingBluffs) {
        const float dx = (x - bluff.x) / (bluff.halfWidth + padding);
        const float dz = (z - bluff.z) / (bluff.halfDepth + padding);
        if (dx * dx + dz * dz <= 1.f) return &bluff;
    }
    return nullptr;
}

inline float shoreLandingTrailCenter(float z) {
    const float inlandTrail = 4.f + 10.f * std::sin(z * .044f);
    return inlandTrail * smooth((z + 49.6f) / 13.6f);
}

inline bool hull(float x,float z){
    float a=std::abs(x);
    return (z>=-29&&z<=-10&&a<=8.5f)||(z>=-10&&z<=-5&&a<=2.8f)||
           (z>=-5&&z<=14&&a<=11)||(z>=14&&z<=20&&a<=3)||(z>=20&&z<=40&&a<=9.6f)||
           ShipServicePassage.contains(x,z);
}
inline float dawnTerrain(float x,float z){
    const float channel=1.2f+std::sin(x*.084f)*4.1f;
    const float inlet=35.f+std::sin(x*.079f)*7.1f;
    const float banks=2.5f+noise(x*.78f,z*1.19f)*.83f;
    const float tidal=hill(x,z,0,channel,120,6.3f,-3.45f)+hill(x,z,0,inlet,110,7.5f,-3.85f);
    const float heights=hill(x,z,-40,-18,19,22,5.5f)+hill(x,z,43,20,18,24,8.3f)+hill(x,z,-33,56,18,19,5.1f);
    const float crossing=hill(x,z,-4,channel,4.0f,8.5f,4.7f)+hill(x,z,2,inlet,4.8f,9.1f,5.7f)+
                         hill(x,z,29,inlet,7.3f,11.f,4.6f);
    return banks+tidal+heights+crossing+hill(x,z,0,78,31,24,5.4f);
}
inline float archiveWidth(float z){
    const float wings=smooth((z+10.f)/14.f)*(1-smooth((z-37.f)/13.f));
    const float arena=smooth((z-53.f)/11.f)*(1-smooth((z-82.f)/13.f));
    return 10.7f+31.f*wings+7.8f*arena;
}
inline float archiveTerrain(float x,float z){
    const float central=8.2f-.045f*std::abs(x)+.018f*z;
    const float floor=central+noise(x*1.23f,z*1.76f)*.49f;
    const float islands=hill(x,z,-29,16,22,31,2.2f)+hill(x,z,31,28,22,23,2.0f);
    const float rim=1-smooth((std::abs(x)-archiveWidth(z))/.95f);
    const float terrace=smooth((z-49.f)/10.f)*2.2f;
    return mix(-1.25f,floor+islands+terrace,rim);
}
inline float groundAt(int chapter,float x,float z){
    return chapter==4?archiveTerrain(x,z):chapter==3?dawnTerrain(x,z):terrain(x,z);
}
inline float floorAt(int chapter,float x,float z){return chapter==1?0:std::max(groundAt(chapter,x,z),WATER-.23f);}
// Sample the planted boot independently of the capsule centre.
inline bool shoreStoneUnderfoot(float x,float z){
    if(x< -52.f||x> -13.f||z<18.f||z>46.f)return false;
    const float dirt=floorAt(2,x,z);
    return shoreOutcropFloor(x,z,dirt)>dirt+.012f;
}
enum class Kind{Crew,Reactor,Order,Mainframe,Echo,Beacon,Ruin,Archive,Workshop,Vault,Course,Reply,Arena,
    DawnFerry,DawnWard,DawnPump,DawnLink,DawnTower,DawnRecord,ReturnBoat,ReturnLetters,
    ArchiveLift,ArchiveLobby,ArchiveMast,ArchiveCore,ArchiveWitness,ArchiveEpilogue,
    TideHub,TideEscort,TideReceiver,TideRelay,TideFlight,TideDock,WellConsole,WellSource,WellGate,RelayTerminal,RelayOutput,
    RescueDesk,RescueLanding,DispatchDesk,DispatchArena,HarborSignal,HarborLamp,HarborWatch,HarborDock,
    RiftStation,RiftGround,RiftRidge,RiftArena,WitnessHall,WitnessSource,RecallGate,RecallPanel,RecallBridge,ShoreRadio,DawnBreaker,ShipOrder,ArchiveEchoPad129,DawnGarden138,PostalSort143,WallPoem147,BreakwaterLens,PassageHood,EastHandoffTouch};
struct Stop{Kind kind;int index;float x,z;const wchar_t *name,*title,*lines;V color;};
#include "Tide.h"
#include "Well.h"
#include "Relay.h"
#include "Rescue.h"
#include "Dispatch.h"
#include "Harbor.h"
#include "Defense.h"
#include "Rift.h"
#include "Climax.h"
#include "Witness.h"
#include "Recall.h"
#include "Bridge.h"
#include "ShoreRadio.h"
#include "SaltDuet145.h"
#include "GardenStory138.h"
#include "ShipOrder.h"
#include "ShoreBeacon.h"
#include "ShipGangway.h"
#include "DawnTransit.h"
#include "DawnPower.h"
#include "Regulator.h"
#include "DawnAllocation.h"
#include "ArchiveThreshold.h"
#include "ArchiveMasts.h"
// The original conduit/pad meshes own this space. If old geometry occupies
// the draft location, both the fixture and its optional action stay absent.
inline bool eastHandoffSiteClear(){
    static const bool clear=[] {
        const V plinth{EastHandoffTouch::x,0.f,EastHandoffTouch::z};
        const V stand{EastHandoffTouch::standX,0.f,EastHandoffTouch::standZ};
        const auto d=[](V at,V a,V b){
            a.y=b.y=at.y=0.f;
            const V line=b-a;
            const float u=std::clamp(dot(at-a,line)/std::max(.0001f,dot(line,line)),0.f,1.f);
            return horizontal(at,a+line*u);
        };
        const auto& paths=archiveConduits();
        if(paths[1].empty())return false;
        const V clock=archiveClockPad(),receiver=paths[1].front();
        if(horizontal(plinth,clock)<EastHandoffTouch::fixtureRadius+1.65f||horizontal(stand,clock)<2.f||
           horizontal(plinth,receiver)<EastHandoffTouch::fixtureRadius+1.43f||horizontal(stand,receiver)<1.75f)return false;
        for(const auto& path:paths)for(size_t k=1;k<path.size();++k){
            if(d(plinth,path[k-1],path[k])<EastHandoffTouch::fixtureRadius+.295f||d(stand,path[k-1],path[k])<.54f)return false;
        }
        return d(plinth,clock,receiver)>=EastHandoffTouch::fixtureRadius+.35f&&d(stand,clock,receiver)>=.60f;
    }();
    return clear;
}
inline const auto& flightStops(){
    static const std::array<Stop,12> list={{
        {Kind::Crew,0,4.2f,-15,L"林照夜",L"掌心的钟纹",L"手还疼吗？刚才你一攥拳，守卫就慢了一步。到灯下我教你再试一次。\n我得去动力舱重启主机，好让大家上舰桥。跟我走，我开隔舱门。\n想先去探路也行，右舷检修道也通动力舱。",{1,.63f,.34f}},
        {Kind::Crew,1,-5.5f,1,L"许知弦",L"替你记路",L"你的求救编号，我找到两份。第一份没有签名，第二份写着我的名字。先别合并，我逐条核过。\n你走在前面，每过一扇门，我添一个时间。",{.47f,.63f,1}},
        {Kind::Crew,2,6.5f,6,L"沈见潮",L"关掉广播前",L"等等。听左边。刚才有两下敲击。\n重启会抹掉这一路广播。等第三下，收完再走。",{.32f,.83f,1}},
        {Kind::Crew,3,-5,24,L"程回音",L"叛军的口令是「继续」",L"这句我翻了三遍。命令里那个『继续』，是给机器听的。人可以说『等一下』。\n到舰桥给我留个话筒。我想听听还有谁醒着。",{.72f,.5f,.99f}},
        {Kind::Crew,4,-5.5f,-23,L"陆砚青",L"备用天线",L"八件设备。表上这么写。我按了八次求救，墙上连个灯都没亮。\n手伸过来。天线插这里，脉冲打出去会远一点。",{1,.76f,.45f}},
        {Kind::Crew,5,6,-1.5f,L"苏写月",L"舱壁上的诗",L"它要我把『我们』改成『本设备』。改完多了一个字，那一行就读岔了。我没动。\n你护盾亮起时也有两拍。第三拍被打断，我来补。",{1,.5f,.62f}},
        {Kind::Crew,6,-7,10,L"唐栖火",L"给后来的人",L"别拔救生灯的电池，后头还有人。你的推进器给我看一眼。\n散热扣松了。好了，跑两步试试。",{.97f,.52f,.35f}},
        {Kind::Crew,7,6,33,L"宁澈",L"旁路",L"看表。九十八、九十九、一百、一。够了，这一路断不开。\n我接了条旁路。护盾跳闸的时候，数到二再动。",{.57f,.92f,.65f}},
        {Kind::Archive,0,5,-25,L"舰队名册",L"十九艘船",L"出航第 0 日。续航局把乘员、气候模型和民间语言模型送上十九艘船。\n每艘舰都有一座演练撤离的存档城。舰载代理人负责记住谁还没跟上。",{.6f,.92f,.78f}},
        {Kind::Reactor,0,2.96f,11.84f,L"动力主机",L"重启反应堆",L"主机亮了。面板上闪过一行旧字：「继续之前，请确认身边的人还在。」",{.47f,1,.64f}},
        {Kind::Order,0,5.8f,26,L"舰桥黑匣子",L"封锁令的签名",L"外部计时第 47 日。第 6021 次重试的签名来自主控代理纪绯羽。她曾亲手驱逐断帧社的船员。\n记录的最后是她的语音：「有一次我撤下了存档。那一轮没救回来的人，后来连名单上都找不到。」",{1,.68f,.35f}},
        {Kind::Mainframe,0,0,37,L"舰桥主控",L"舷窗另一侧",L"纪绯羽的投影沉了下去。「今天一旦成为过去，有些人永远回不来。你也许会想起他们是谁。」\n控制台熄灭。只有舷窗上还留着一道光。",{.55f,1,.84f}}
    }};
    return list;
}
inline const auto& shoreStops(){
    static const std::array<Stop,11> list={{
        {Kind::Echo,0,-47,44,L"空白档案馆",L"无人检索的名字",L"许知弦空出了档案柜的最上层，只留下访问日期。\n残响里，她说：「系统每次都说你是头一回来。可我认得你的脚步。」",{.53f,.69f,1}},
        {Kind::Echo,1,33,34,L"沉没邮局",L"寄给不再登陆的人",L"林照夜留下的几封信，邮戳都褪了，地址还在更新。\n残响里，她说：「从前我替他们回信。后来，我学会留一个空位。」",{1,.72f,.37f}},
        {Kind::Echo,2,37,96,L"盐玻璃井",L"井底有一段呼吸",L"井里接着旧救生舱的录音。潮水退了，你的呼吸还在。\n沈见潮的留声：「你没醒的时候，我就听着这一声，再等下一声。」",{.42f,.94f,1}},
        {Kind::Echo,3,-48,108,L"逆潮天线",L"无需回答的消息",L"残响里，程回音说：「有谁听见都好。听到了，可以安静一会儿。」\n回传电缆拔掉了。扬声器里只剩下潮声。",{.78f,.52f,1}},
        {Kind::Beacon,0,-4,16,L"潮汐信标",L"该由谁决定天亮？",L"你可以把拨盘交给盐海的值夜人，让各岸自己点灯。\n也可以把今天的残响传回舰桥，让舰上的人醒来时记得这一刻。\n两种信号的回执都会经过南岸电台。",{.66f,1,.75f}},
        {Kind::Ruin,0,68,62,L"倒悬观测站",L"刃芯",L"倾倒的仪器横过整座台地。你拆下了最后一段刃芯。\n三连斩末击得到强化。",{1,.68f,.36f}},
        {Kind::Ruin,1,-44,80,L"断潮堤",L"偏振镜片",L"潮水淹没了堤下的刻线。记录仪还在等人回复。\n你取出偏振镜片，格挡窗口得以延长。",{.43f,1,.79f}},
        {Kind::Archive,1,-28,5,L"第七码头",L"守秒人的旧钟",L"守秒人的钟能借走附近器械的一拍，填进另一座时钟。你的掌纹与铭盘上的刻痕吻合。\n潮汐重置会归零。刻在掌心里的时间还能接着走。",{.6f,.87f,.76f}},
        {Kind::Archive,2,61,107,L"晨昏带频率",L"第十一舰的请求",L"晨昏带已过了两千多年。上一次外部回复是在外部的三天前。\n退潮者想关掉同步。守秒人先给医院和储水站铺设中继。",{.75f,.72f,1}},
        {Kind::Archive,3,2,119,L"南岸电台",L"第十九舰的回信",L"「昨晚有人听到盐海的信标。我们把自己的钟留好了。现在能听见八艘船。」\n「下一次潮水以前，如果还有人醒着，请让他们自己决定是否回答。」",{1,.82f,.54f}},
        {Kind::DawnFerry,0,64,112,L"第十一舰渡口",L"申请靠岸",
         L"维护船已经停在岸桩旁。过折光渠时，舱里的钟会切到第十一舰的时间。\n值班员重复了三次蓝窗医院的灯号。",
         {.56f,.76f,1}}
    }};
    return list;
}
struct ShoreSurfaceGrid {
    std::vector<float> east,north;
    std::vector<float> heights;

    ShoreSurfaceGrid(){
        constexpr float step=2.12f;
        const auto samples=[](float start,int count,float detailBegin,float detailEnd,
                              float landingBegin,float landingEnd){
            std::vector<float> result;
            result.reserve(size_t(count)+25);
            for(int i=0;i<count;i++){
                const float position=start+i*step;
                result.push_back(position);
                if((position>=detailBegin&&position<detailEnd)||(position>=landingBegin&&position<landingEnd))
                    result.push_back(position+step*.5f);
            }
            result.push_back(start+count*step);
            return result;
        };
        east=samples(-153-16*step,162,6.f,38.f,-12.f,6.f);
        north=samples(-82,145,-.1f,47.f,-51.f,-22.f);
        // Subdivide the two terrain axes locally. Keep neighbouring landmarks'
        // sample positions unchanged and retain the same triangulation order.
        const auto refineWalk=[](std::vector<float>& axis,float low,float high,float spacing=.34f){
            std::vector<float> refined;
            refined.reserve(axis.size()+60);
            for(size_t i=1;i<axis.size();++i){
                const float a=axis[i-1],b=axis[i];
                refined.push_back(a);
                if(a>=high||b<=low)continue;
                const int count=std::max(1,int(std::ceil((b-a)/spacing)));
                for(int part=1;part<count;++part)refined.push_back(mix(a,b,float(part)/count));
            }
            refined.push_back(axis.back());
            axis.swap(refined);
        };
        refineWalk(east,-35.7f,-20.5f);
        refineWalk(north,29.74f,36.3f);
        // Receiver approach. Each new axis sample spans the whole shore,
        // so halve the existing cells on the shoulders and only halve again
        // under the walking line and the transition onto the level platform.
        // land() and height() keep the same vertices and a-e diagonals.
        refineWalk(east,-11.6f,-2.f,.54f);
        refineWalk(north,-36.2f,-20.4f,.54f);
        refineWalk(east,-7.5f,-4.9f);
        refineWalk(north,-30.4f,-26.4f);
        heights.reserve(east.size()*north.size());
        for(float z:north)for(float x:east)heights.push_back(terrain(x,z));
    }
    float height(float x,float z) const{
        const auto interval=[](const std::vector<float>& axis,float value){
            const auto high=std::upper_bound(axis.begin(),axis.end(),value);
            if(high==axis.begin())return size_t(0);
            return std::min(size_t(high-axis.begin()-1),axis.size()-2);
        };
        const size_t col=interval(east,x),row=interval(north,z);
        const float u=sat((x-east[col])/(east[col+1]-east[col]));
        const float v=sat((z-north[row])/(north[row+1]-north[row]));
        const size_t a=row*east.size()+col,e=a+east.size()+1;
        // Same a-e diagonal as the two visible ground triangles in land().
        if(v>=u)return heights[a]*(1.f-v)+heights[e-1]*(v-u)+heights[e]*u;
        return heights[a]*(1.f-u)+heights[a+1]*(u-v)+heights[e]*v;
    }
};
inline const ShoreSurfaceGrid& shoreSurfaceGrid(){
    static const ShoreSurfaceGrid grid;
    return grid;
}

// The two first memories keep the same painted cell as an inset on a
// double-sided sign. The gallery runs east-west, the post runs north-south.
struct ShoreEchoFrame {
    V centre,across,along;
    V point(float u,float y,float v) const{return centre+across*u+along*v+V{0,y,0};}
};
inline ShoreEchoFrame shoreEchoFrame(const Stop& stop){
    const V at{stop.x,floorAt(2,stop.x,stop.z),stop.z};
    return stop.index==0?ShoreEchoFrame{at,{0,0,-1},{1,0,0}}:
                         ShoreEchoFrame{at,{1,0,0},{0,0,1}};
}

// Geometry shared by the depth mesh and the player's shore collision step.
// Ground contact must use the same triangle diagonal as the rendered bank.
struct ShoreEchoPost {
    static constexpr float footRadius=.245f,shaftRadius=.12f;
    static constexpr float walker=.22f,standing=3.40f,skin=.0004f;
    static constexpr float reachLimit=footRadius+walker+skin;
    float u,v,ground,toe,top;
    // All heights, including the foot sample, are relative to the stop.
    float clearance(float y) const{
        const auto reach=[&](float bottom,float cap,float r){
            const float gap=std::max({0.f,y+walker-(cap-r),bottom+r-(y+standing-walker)});
            const float sum=walker+r;
            return std::sqrt(std::max(0.f,sum*sum-gap*gap));
        };
        return std::max(reach(toe,ground+.41f,footRadius),reach(ground+.40f,top,shaftRadius));
    }
};
struct ShoreEchoPavilion {
    static constexpr float span=2.72f,depth=2.66f,lip=3.08f;
    static constexpr float wellU=3.55f,wellV=1.50f,mastU=-3.35f,mastV=1.97f;
    ShoreEchoFrame frame;
    bool archive;
    float westLift=0.f;
    std::vector<ShoreEchoPost> posts;
    float roof(float u) const{
        const float t=std::abs(u)/lip;
        if(archive)return 5.83f+1.26f*std::sin(t*2.62f)+.32f*t;
        return 6.84f-1.17f*t+std::max(-u,0.f)*westLift;
    }
    explicit ShoreEchoPavilion(const Stop& stop):frame(shoreEchoFrame(stop)),archive(stop.index==0){
        const auto& grid=shoreSurfaceGrid();
        const auto bank=[&](float u,float v){
            const V p=frame.point(u,0,v);
            return grid.height(p.x,p.z)-frame.centre.y;
        };
        const auto addPost=[&](float u,float v,float top){
            const float y=bank(u,v);
            float toe=y-.22f;
            for(float dx:{-.25f,.25f})for(float dz:{-.25f,.25f})
                toe=std::min(toe,bank(u+dx,v+dz)-.09f);
            posts.push_back({u,v,y,toe,top});
        };
        if(stop.index==2||stop.index==3){
            // The low glass rim stays walkable. Only the two fixed supports
            // beside each memory participate in sweeps and save recovery.
            const bool glassWell=stop.index==2;
            const float u=glassWell?wellU:mastU,v=glassWell?wellV:mastV;
            float highest=std::max(bank(u,-v),bank(u,v));
            for(int i=-7;i<=7;++i)highest=std::max(highest,bank(u,v*float(i)/8.f));
            const float top=highest+(glassWell?4.60f:6.25f);
            posts.reserve(2);
            addPost(u,-v,top);
            addPost(u,v,top);
            return;
        }
        if(!archive)for(int i=1;i<=12;++i){
            const float u=-lip*float(i)/12.f;
            for(int j=-6;j<=6;++j)
                westLift=std::max(westLift,(bank(u,.49f*float(j))+3.78f-5.67f)/(-u));
        }
        posts.reserve(4);
        for(float side:{-1.f,1.f})for(float face:{-1.f,1.f})
            addPost(side*span,face*depth,roof(side*span));
    }
};
inline const auto& shoreEchoLayouts(){
    static const std::array<ShoreEchoPavilion,4> sites{
        ShoreEchoPavilion(shoreStops()[0]),ShoreEchoPavilion(shoreStops()[1]),
        ShoreEchoPavilion(shoreStops()[2]),ShoreEchoPavilion(shoreStops()[3])};
    return sites;
}

inline bool nearShoreEchoPosts(V from,V delta={}){
    constexpr float radius=ShoreEchoPost::reachLimit;
    constexpr float span=ShoreEchoPavilion::span,depth=ShoreEchoPavilion::depth;
    constexpr float wellU=ShoreEchoPavilion::wellU,wellV=ShoreEchoPavilion::wellV;
    constexpr float mastU=ShoreEchoPavilion::mastU,mastV=ShoreEchoPavilion::mastV;
    // Even the widest foot must leave 18 cm beyond the full interaction disc.
    static_assert(span*span+depth*depth>(3.33f+radius)*(3.33f+radius));
    static_assert(wellU*wellU+wellV*wellV>(3.33f+radius)*(3.33f+radius));
    static_assert(mastU*mastU+mastV*mastV>(3.33f+radius)*(3.33f+radius));
    const auto closeTo=[&](const Stop& stop){
        return std::abs(from.x-stop.x)<=span+radius+std::abs(delta.x)&&
               std::abs(from.z-stop.z)<=span+radius+std::abs(delta.z);
    };
    const auto nearPair=[&](const Stop& stop,float u,float v){
        return std::abs(from.x-(stop.x+u))<=radius+std::abs(delta.x)&&
               std::abs(from.z-stop.z)<=v+radius+std::abs(delta.z);
    };
    return closeTo(shoreStops()[0])||closeTo(shoreStops()[1])||
           nearPair(shoreStops()[2],wellU,wellV)||nearPair(shoreStops()[3],mastU,mastV);
}

// Horizontal sweep at the current foot height. Gravity, flight and climbing
// still own Y. A capsule end passing above the cap loses contact continuously.
inline V slideShoreEchoPosts(V from,V goal){
    const V requested{goal.x-from.x,0,goal.z-from.z};
    if(dot(requested,requested)<1.e-12f||!nearShoreEchoPosts(from,requested))return goal;
    V cursor=from,remaining=requested;
    for(int pass=0;pass<3;++pass){
        const float travel2=dot(remaining,remaining);
        if(travel2<1.e-12f)break;
        float hit=1.f;
        V normal{};
        for(const auto& site:shoreEchoLayouts())for(const auto& post:site.posts){
            const V foot=site.frame.point(post.u,0,post.v);
            const V offset{cursor.x-foot.x,0,cursor.z-foot.z};
            const float inward=dot(offset,remaining);
            // As for clearsReactor, an old save already inside a support
            // can always move out or tangent. At the axis any heading exits.
            if(inward>=0.f)continue;
            const float separation=post.clearance(from.y-foot.y);
            if(separation<=0.f)continue;
            const float c=dot(offset,offset)-separation*separation;
            const float disc=inward*inward-travel2*c;
            if(disc<=0.f)continue;
            // Stable first root, including dashes with both endpoints outside.
            const float t=c<=0.f?0.f:c/(-inward+std::sqrt(disc));
            if(t>=hit)continue;
            const V contact=offset+remaining*t;
            const float distance=length(contact);
            if(distance<.00001f)continue;
            normal=contact*(1.f/distance);
            hit=t;
        }
        if(hit>=1.f)return pass==0?goal:cursor+remaining;
        cursor+=remaining*hit;
        remaining=remaining*(1.f-hit);
        const float blocked=std::max(0.f,-dot(remaining,normal));
        remaining+=normal*blocked;
        cursor+=normal*std::min(ShoreEchoPost::skin,blocked);
    }
    return cursor;
}
inline const auto& sideStops(){
    static const std::array<Stop,5> list={{
        {Kind::Workshop,0,-7.4f,7.4f,L"校时员的工位",L"给下一次醒来的我",
         L"锁柜里有一份维修单，签名与你的腕带一致。\n「第三次给自己录指令。两扇门得同时打开。我去另一边，留这段动作守门。请把名字先留在门外。」",{.59f,.57f,1.f}},
        {Kind::Course,0,8,-29,L"追光航线",L"把光送到岸边",
         L"林照夜：「以前要沿着灯标送信，赶在潮声盖住铃响之前。我们计旅行用的时间，留作下一个人的路线。」",{.40f,.91f,.85f}},
        {Kind::Vault,0,-22,25,L"借秒校时站",L"门要等两个人",
         L"许知弦在图纸上写道：「两块踏板，你和回声各守一块。」\n站上任一踏板，启动回声分身，原地录满 2.4 秒。\n等回声开始重放，再跑到另一块踏板，站稳直到同步。\n门开后，回到中央的控制台取候船名单。",{.66f,.59f,1.f}},
        {Kind::Reply,0,-36,33,L"无名者的回信台",L"请填一个收信人",
         L"码头下压着你的旧信。你把每轮醒来的记忆分给校时员保存，最后一次连名字也留在了他们手里。\n林照夜：「我一直替你捏着那张纸。今天由你来填收信人。」",{1.f,.76f,.45f}},
        {Kind::Arena,0,17,66,L"守钟试炼",L"记得要关灯",
         L"训练终端里存着一套三波演练。小队最后一人离场时才关掉信标。\n许知弦：「落款是你。你写了当时训练的每个人，自己的名字只剩一个编号。」",{1.f,.55f,.63f}}
    }};
    return list;
}
inline const auto& dawnStops(){
    static const std::array<Stop,11> list={{
        {Kind::DawnFerry,1,0,-29,L"曙线渡口",L"从维护通道返航",L"小船还能穿过两艘舰的维护通道。林照夜替你留好了缆绳。",{.67f,.74f,1}},
        {Kind::DawnWard,0,-18,-17,L"蓝窗医院",L"给断电名单留一盏灯",L"值班员照着手电念病床号。护士白芦笙接过你的腕带，翻到背面的配电图。\n「西渠要把泵压送到分接柱，东渠得让双闸同时闭合。你可以先去任意一侧。我留在医院守备用电。」",{.42f,.85f,1}},
        {Kind::DawnPump,0,-27,18,L"西渠泵站",L"水位线上的日期",L"控制杆旁刻着每天的水位。周四没有刻痕，数起来却有七个周四。\n林照夜：「我们查到的重启记录只有一份。这里的值班员记得另外六次。」",{.36f,.86f,.83f}},
        {Kind::DawnPump,1,26,17,L"东渠双闸",L"把一秒留在对岸",L"两块踏板都亮起来，阀门才会松开。\n在一块踏板上用 V 记录回声。重放开始时跑去另一块。",{.81f,.62f,1}},
        {Kind::DawnLink,0,-10,40,L"旧天轨接力点",L"接上悬空的一段",L"白芦笙：「电沿水管走。接力点北边有守卫，电缆容不下它们继续巡逻。」\n你拉直电缆。灯光沿着高架线向塔脚结成一串。",{.53f,.93f,1}},
        {Kind::DawnTower,0,0,81,L"折光塔",L"谁来接通下一班电",L"折光检制器一直在等待一份签名。屏幕最后一次刷新时，留下了四十六个值班站的灯号。",{1,.60f,.42f}},
        {Kind::DawnRecord,0,-41,46,L"换班亭",L"第四十六个班次",L"换班亭的登记纸上，每次签字都比上一次浅一点。最后一页有两副笔迹，分别写着「我还在」和「我知道」。",{.62f,.73f,1}},
        {Kind::DawnRecord,1,38,44,L"旧引水渠",L"水管里还有钟声",L"旧水管的夹层刻着十九个编号。第二个编号旁挂着一枚和你腕带一样的铆钉。\n你从这里带走一小段断轨，白芦笙说还能拿来修护盾。",{.72f,.70f,1}},
        {Kind::DawnRecord,2,-22,71,L"无灯花圃",L"等第一天过去",L"花圃明明一直处在黄昏，隔板下却冒出一排刚发的芽。培植单背面写着：「浇水以后，就留给明天。」",{.88f,.64f,.94f}},
        {Kind::ArchiveLift,0,ArchiveLiftLower.x,ArchiveLiftLower.z,L"零号升降井",L"折光塔的回信",L"档案环的收件窗亮了。上行的是本班配电回执。候船厅还有一封旧信，寄存人是你。",{.93f,.74f,.52f}},
        {Kind::DawnBreaker,0,DawnBreakerX,DawnBreakerZ,L"西渠分接柱",L"西渠分接柱",L"在西渠泵站预充后，沿管线到这里。电荷耗尽前按 F 锁定。",{.38f,.91f,.80f}}
    }};
    return list;
}
// Two existing-walkable positions at the old DawnRecord[2] flowerbed, not a new region.
struct DawnGarden138{
    enum class Phase{Idle,ToValve,ToBed,Watering,Watered};
    Phase phase=Phase::Idle;
    float since=0.f;
    static constexpr float boardX=-22.f,boardZ=71.f,valveX=-25.f,valveZ=70.4f;
    // One tray, one end lever, and one existing E stop. Keep its stance
    // separate from the tray centre so ordinary approach opens a side view.
    static constexpr float alongX=.880f,alongZ=.475f,bankX=-.475f,bankZ=.880f;
    static constexpr float trayX=-20.f+bankX*.90f+alongX*1.85f,trayZ=73.1f+bankZ*.90f+alongZ*1.85f;
    static constexpr float endAlong=1.68f,workSide=-1.04f,gripSide=-.46f;
    static constexpr float bedX=trayX+alongX*endAlong+bankX*workSide,bedZ=trayZ+alongZ*endAlong+bankZ*workSide;
    static constexpr float reach=1.50f,range=14.f,waterTime=1.25f;
};
inline const auto& dawnGardenStops138(){
    static const std::array<Stop,2> list={{
        {Kind::DawnGarden138,0,DawnGarden138::valveX,DawnGarden138::valveZ,L"花圃水栓",L"扳开水栓",L"",{.62f,.84f,.81f}},
        {Kind::DawnGarden138,1,DawnGarden138::bedX,DawnGarden138::bedZ,L"苗槽另一头的铜柄",L"压柄引水",L"",{.70f,.91f,.72f}}
    }};
    return list;
}
inline const auto& archiveStops(){
    static const std::array<Stop,8> list={{
        {Kind::ArchiveLift,1,ArchiveLiftUpper.x,ArchiveLiftUpper.z,L"零号升降井",L"下行梯还在",L"白芦笙把下行按钮留在你这层。把手是暖的。",{.56f,.80f,.98f}},
        {Kind::ArchiveLobby,0,-5,-11,L"空白候船厅",L"遗失物招领",L"旧信封里是你当年亲笔签下的同意书。\n「我同意交出重置钥匙，也同意忘记它放在哪里。」\n交存人一栏是你的字。林照夜只签了见证栏。",{.91f,.76f,.49f}},
        {Kind::ArchiveMast,0,-31,15,L"西侧抄录塔",L"被划掉的乘客",L"旧轮次判定有七名乘客可以被替换。你认出其中一个名字。她在余响号上递过一杯已经凉了的水。",{.56f,.87f,.95f}},
        {Kind::ArchiveMast,1,31,28,L"东侧潮尺",L"晚到的一分钟",L"旧交接单上，一张病床晚到六十秒。重置系统把这一行标成了坏数据。\n对讲机里，白芦笙问：「坏在哪里？病人还活着。」",{.91f,.64f,.74f}},
        {Kind::ArchiveCore,0,0,67,L"零号控制环",L"没有重来的那一次",L"纪绯羽把最后一份事故报告给你看。她曾在一次轮回里救过一船人。他们在下一轮又死了。\n「交出钥匙以后，你还签得下第二张同意书吗？」",{1,.65f,.43f}},
        {Kind::ArchiveWitness,0,-37,34,L"气象抄报室",L"一分钟之外",L"设备连续报告了六十五次同一天的天气。最后一次，抄报员写道：「西窗开始落雨。这个结果只记录一次。」",{.66f,.76f,1}},
        {Kind::ArchiveWitness,1,34,5,L"停递窗",L"没能寄出的第一页",L"存档第零页只余一个句子：「如果我还是试图替所有人决定，请把我的钥匙拿走。」",{.80f,.71f,1}},
        {Kind::ArchiveEpilogue,0,0,83,L"不复写的海",L"第一声船笛",L"海面上第一次出现了明天的潮汐。",{1,.81f,.52f}}
    }};
    return list;
}
inline constexpr uint32_t DawnWardOpen=1, DawnWest=2, DawnEast=4, DawnLinked=8, DawnFight=16,
    DawnPhase=32, DawnPrismLeft=64, DawnPrismRight=128, DawnEastAligned=256,DawnOverload=512;
inline constexpr uint32_t DawnBothPumps=DawnWest|DawnEast,DawnPrisms=DawnPrismLeft|DawnPrismRight;
inline constexpr int RegulatorId=20;
inline constexpr int CaptainId=25;
// Near-field clues share the puzzle's two exact physical replay surfaces.
inline const auto& archiveEchoInspectStops129(){
    const auto& posts=archiveEchoPosts();
    static const std::array<Stop,2> clues={{
        {Kind::ArchiveEchoPad129,0,posts[0].x,posts[0].z,L"第一枚蓝纹",L"蓝纹 · 第一步",
            L"灯下看见的第一道脚印，就压在这枚蓝纹上。\n从这里录起，走到第二枚。等回声踩上这块地，塔里才听见第一步。",ArchiveMastColors[0]},
        {Kind::ArchiveEchoPad129,1,posts[1].x,posts[1].z,L"第二枚蓝纹",L"蓝纹 · 第二步",
            L"第二道脚印压着一道划痕。抄录塔先听第一步，再听这一步。\n站在这里本身不算取证；等回声走过两处，再去塔基取名单。",ArchiveMastColors[0]}
    }};
    return clues;
}
inline constexpr uint32_t ArchiveConsent=1,ArchiveWest=2,ArchiveEast=4,ArchiveDuel=8,
    ArchiveSeal=16,ArchiveBroken=32,ArchiveLast=64,ArchiveEpilogueSeen=128,ArchiveMasts=ArchiveWest|ArchiveEast;
inline constexpr uint32_t ArchiveLettersTaken=256,ArchiveWardReply=512,ArchiveWatchReply=1024,ArchiveLettersSealed=2048;
inline constexpr uint32_t ArchiveBothReplies=ArchiveWardReply|ArchiveWatchReply;
inline constexpr uint32_t ArchiveLettersMask=ArchiveLettersTaken|ArchiveBothReplies|ArchiveLettersSealed;
inline const auto& returnBoatStops(){
    static const std::array<Stop,2> destinations={{
        {Kind::ReturnBoat,0,4.f,-26.f,L"曙线接驳口",L"去不复写的海",
         L"蓝窗医院把要寄出的原件装进防水袋。接驳船还能捎你回档案环。",{.53f,.88f,.94f}},
        {Kind::ReturnBoat,1,-4.4f,84.1f,L"海边接驳口",L"回曙线渡口",
          L"港灯照着空出的座位。下一趟接驳船往晨昏带去。",{.93f,.77f,.50f}}
    }};
    return destinations;
}
// The folded bow is let into a cast, walkable apron. Use the actual
// machined face and the eight inclines in appendDawnTread95. A boot
// bridges the narrow relief around the stock without falling into it.
struct DawnTread95 {
    static constexpr float halfU=.81f,halfV=.49f,chamfer=.12f,run=.57f,grade=.37f;
    static V origin(){
        static const V p=[](){
            const auto& dock=returnBoatStops()[0];
            const float x=dock.x+2.085f,z=dock.z+.43f;
            return V{x,floorAt(3,x,z)+.167f,z};
        }();
        return p;
    }
    static float offset(float x,float z){
        const V centre=origin();
        const float dx=x-centre.x,dz=z-centre.z;
        const float a=std::abs(.8f*dx+.6f*dz)-halfU;
        const float b=std::abs(-.6f*dx+.8f*dz)-halfV;
        return std::max(0.f,std::max(std::max(a,b),(a+b+chamfer)/1.5f));
    }
    static float crown(float x,float z){
        const V centre=origin();
        return centre.y+.024f*(x-centre.x)-.031f*(z-centre.z);
    }
    static float support(float x,float z,float ground){
        const float d=offset(x,z);
        return d>=run?ground:std::max(ground,crown(x,z)-grade*d);
    }
    // Carry the registered boot onto (and back off) the casting even
    // when the character origin is on the other side of its edge.
    static float influence(V at){
        return smooth((run+.13f-offset(at.x,at.z))/.13f);
    }
};
inline const auto& archiveLetterStops(){
    const auto& dawn=dawnStops();
    static const std::array<Stop,3> stops={{
        {Kind::ReturnLetters,0,4.75f,84.1f,L"档案环投信台",L"两塔的回信",
          L"投信台上放着两个防水袋。乘客的原声送去换班亭，病床的交接记录带给白芦笙。请他们自己决定要在原件旁留下什么。",{.87f,.66f,.42f}},
        {Kind::ReturnLetters,1,dawn[1].x+4.3f,dawn[1].z+1.4f,L"蓝窗交接簿",L"那张迟到的病床",
         L"白芦笙翻到那张被划去的交接单。",{.50f,.83f,.96f}},
        {Kind::ReturnLetters,2,dawn[6].x+3.9f,dawn[6].z-1.1f,L"换班亭留声台",L"让她再报一次名字",
         L"值班员把留声的铜管转向窗内。",{.76f,.70f,.98f}},
    }};
    return stops;
}
inline constexpr const wchar_t* chapterNames[]={L"余响号",L"无人存档",L"晨昏带",L"未写之日"};
inline constexpr const wchar_t* chapterParts[4][4]={
    {L"失名舱",L"隔舱同盟",L"谁签了封锁令",L"舰桥最后一战"},
    {L"退潮之后",L"无人来信",L"废钟交还",L"各自的天亮"},
    {L"蓝窗来信",L"把秒针放在对岸",L"灯沿着水管走",L"给下一班留灯"},
    {L"遗失物招领",L"不会重复的人",L"没有重来的那一次",L"不复写的海"}
};
inline V dawnPlate(int i){const float x=i?29.f:23.f,z=16.f;return {x,floorAt(3,x,z),z};}
inline V dawnPrism(int i){const float x=i?9.5f:-9.5f,z=72.5f;return {x,floorAt(3,x,z),z};}
inline constexpr uint32_t WorkshopRead=1, VaultOpened=2, VaultRead=4, BridgeSignalRead=8;
inline constexpr float EchoLength=2.4f, VaultHold=.74f, CourseLimit=22.f;
inline V vaultPlate(int index){const float x=index?-19.3f:-24.7f,z=25;return {x,surface(x,z),z};}
inline V courseRing(int i){
    static constexpr float points[5][2]={{9,-18},{9,-7},{3,3},{-7,10},{-13,15}};
    float x=points[i][0],z=points[i][1];return {x,surface(x,z),z};
}
inline int courseRank(int ms){return ms<=8900?3:ms<=13200?2:1;}
struct TraceFrame{float time;V at;float facing;bool moving;};
struct TraceStrike{float time;V at;float facing;int phase;};
enum class TraceState{Idle,Recording,Playing};
struct TimeTrace{
    static constexpr float BaseCooldown=8.f,VaultCooldown=5.5f;
    TraceState state=TraceState::Idle;
    std::vector<TraceFrame> frames;
    std::vector<TraceStrike> swings;
    float elapsed=0,cooldown=0,pose=0;
    // Reading the list during recovery only affects subsequent replays.
    float cooldownTotal=BaseCooldown;
    size_t frame=0,swing=0;
    V at{};
    float facing=0;
    bool moving=false;
};
struct RouteTrial{bool active=false;float elapsed=0;int next=0;};
struct ArenaTrial{
    bool active=false;float elapsed=0,interval=0;int wave=0;
    bool echoChallenge=false;
    int echoHits=0,echoLures=0;
};
struct Enemy{
    V at,home;int id;
    float hp,maxHp,charge=0,recovery=0,stun=0,flash=0,yaw=0;
    bool boss=false,clockRing=false,simulated=false;
    int pattern=0,sequence=0;
    float warning=0,attackBearing=0;
    bool echoWindup=false,echoSpent=false;
};
inline constexpr int ArenaEnemyFirst=12,ArenaEnemyLast=15;
inline bool isArenaEnemy(const Enemy& enemy){
    return enemy.simulated&&enemy.id>=ArenaEnemyFirst&&enemy.id<=ArenaEnemyLast;
}
struct Effect{V at,vel,color;float life,maxLife,size;};
struct Slash{V at;float yaw,life;int phase;bool missed=false;};
enum class CombatKind{Miss,Hit,Blocked,Parry,Absorb,Wound};
enum class CombatSource{Blade,Echo,Pulse,Spell,Parry,Support,Enemy};
struct CombatContact{
    uint64_t serial=0;
    CombatKind kind=CombatKind::Miss;
    CombatSource source=CombatSource::Blade;
    int enemyId=-1;
    V at{},origin{},direction{};
    float time=0,duration=0,damage=0,shield=0;
    float remaining(float now) const{return std::max(0.f,duration-(now-time));}
    // A projected point alone does not count as a painted mark.
    mutable uint64_t drawPass=0,drawSerial=0;
    mutable float drawX=0,drawY=0,drawDX=0,drawDY=0;
};
struct Input{
    float right=0,forward=0;
    bool sprint=false,holdJump=false,jump=false,attack=false,parry=false,pulse=false,shield=false,interact=false,dodge=false,spell=false,trace=false;
};
inline constexpr char LegacySaveTag[]="SilentDriftDesktop1";
inline constexpr char SaveTag[]="SilentDriftSave";
inline constexpr unsigned SaveVersion=1;

inline bool readSaveHeader(std::istream& file){
    std::string tag;
    if(!(file>>tag))return false;
    if(tag==LegacySaveTag)return true; // Version zero shares the version-one payload layout.
    unsigned version=0;
    if(tag!=SaveTag||!(file>>version))return false;
    switch(version){
    case SaveVersion:return true;
    default:return false;
    }
}

inline bool preserveLegacySave(const std::filesystem::path& path){
    std::string tag;
    {
        std::ifstream existing(path);
        if(!(existing>>tag)||tag!=LegacySaveTag)return true;
    }
    auto backup=path;
    backup+=L".legacy";
    std::error_code error;
    std::filesystem::copy_file(path,backup,std::filesystem::copy_options::skip_existing,error);
    return !error;
}

// Stable on-disk identifiers. Power records the last feed, not a UI cutscene number.
enum DawnFilmId:int{DawnFilmNone=0,DawnFilmWest=1,DawnFilmEast=2,DawnFilmFight=3,
                    DawnFilmOverload=4,DawnFilmStop=5,DawnFilmResult=6};
enum ArchiveFilmId:int{ArchiveFilmNone=0,ArchiveFilmArrival=1,ArchiveFilmSignature=2,
    ArchiveFilmWest=3,ArchiveFilmEast=4,ArchiveFilmDuel=5,ArchiveFilmOverload=6,
    ArchiveFilmFinish=7,ArchiveFilmEnding=8,ArchiveFilmHorn=9};
struct Save{
    int chapter=1;
    V at{0,0,-24};
    ShipDeck shipDeck=ShipDeck::Lower;
    bool shipWindowSeen=false,shipWalkedAshore=false;
    int crew=0,echo=0,archive=0,relic=0,ending=0,order=0,reactor=0,puzzle=0;
    uint32_t dead=0;
    float hp=100,shield=100,stamina=100;
    uint32_t side=0;
    int reply=0,bestTrial=0,bestArena=0;
    uint32_t dawn=0,dawnArchive=0;
    int dawnChoice=0;
    uint32_t finalArc=0,finalRecords=0;
    int finalChoice=0;
    uint32_t tideFlags=0;
    int tideTones=0,tideChoice=0;
    bool wellSeen=false,wellPower=false;
    int wellMethod=0,wellChoice=0;
    std::array<V,2> wellPlaced{wellHome(0),wellHome(1)};
    uint32_t relaySeen=0,relayPower=0,relayDone=0;
    int rescueRoute=0,rescueStage=0,rescueCondition=100;
    bool rescuePaused=false;
    int dispatchStage=DispatchAvailable,dispatchChoice=0;
    uint32_t harborMarks=0;
    int harborBerth=0;
    bool harborAccepted=false,harborWatch=false,harborArrived=false;
    uint32_t riftFlags=0;
    int riftChoice=0,bestRift=0;
    uint32_t witnessFlags=0;
    int witnessChoice=0;
    bool recallOpened=false;
    // Permanent access and the current ship visit have different lifetimes.
    bool recallAboard=false;
    bool lookoutSavedThisVisit=false;
    std::array<int,3> recallGrid=RecallInitial;
    int recallChoice=0;
    double playSeconds=0;
    bool partialPlayTime=false;
    unsigned stowedRelics=0; // FieldKit1 is absent on pre-loadout checkpoints.
    // A missing marker means "do not interrupt", including unclassified legacy saves.
    bool bridgeIntroPending=false;
    bool beaconIntroPending=false;
    bool rescueAmbushCleared=false;
    int dawnFilmPending=DawnFilmNone;
    V dawnShutdownPoint{};
    int archiveFilmPending=ArchiveFilmNone;
    ArchiveFinish archiveFilmFinish{};
};
enum class Fold128{None,View,West,East,Both};
struct Talk{
    std::wstring title,body,first,second;
    std::function<void()> accept,alternate;
    Fold128 fold128=Fold128::None;
    int archiveLeaves132=0; // ephemeral reading surface; never stored in Save
};
inline bool bit(uint32_t value,int n){return (value&(1u<<n))!=0;}
inline bool validArchiveFilm(const Save& data){
    if(data.chapter!=4||!data.dawnChoice||!data.archiveFilmPending)return false;
    const bool stopped=bit(data.dead,CaptainId);
    constexpr uint32_t proof=ArchiveConsent|ArchiveMasts;
    constexpr uint32_t duel=proof|ArchiveDuel;
    constexpr uint32_t last=duel|ArchiveSeal|ArchiveBroken|ArchiveLast;
    const uint32_t arc=data.finalArc&(last|ArchiveEpilogueSeen);
    if(data.archiveFilmPending==ArchiveFilmEnding||data.archiveFilmPending==ArchiveFilmHorn)
        return stopped&&(data.finalChoice==1||data.finalChoice==2)&&
               arc==(data.archiveFilmPending==ArchiveFilmHorn?(last|ArchiveEpilogueSeen):last);
    if(data.finalChoice)return false;
    if(data.archiveFilmPending==ArchiveFilmFinish){
        const auto& beat=data.archiveFilmFinish;
        const auto inRing=[](V p){
            return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&
                   p.z>=-30.f&&p.z<=94.f&&std::abs(p.x)<=archiveWidth(p.z)+.5f&&std::abs(p.y)<1000.f;
        };
        return stopped&&arc==last&&int(beat.source)>=0&&int(beat.source)<=int(FinishSource::Echo)&&
               beat.combo>=1&&beat.combo<=3&&inRing(beat.hero)&&inRing(beat.captain)&&inRing(beat.origin)&&
               horizontal(beat.hero,data.at)<.05f;
    }
    if(stopped)return false;
    switch(data.archiveFilmPending){
        case ArchiveFilmArrival:return arc==0;
        case ArchiveFilmSignature:return arc==ArchiveConsent;
        case ArchiveFilmWest:case ArchiveFilmEast:return arc==proof;
        case ArchiveFilmDuel:return arc==duel;
        case ArchiveFilmOverload:return arc==last;
        default:return false;
    }
}
inline void readArchiveFilm(std::istream& file,Save& data){
    int film=ArchiveFilmNone;
    if(!(file>>film))return;
    if(film==ArchiveFilmFinish){
        // Never infer a blade strike from the defeat bit or a truncated record.
        int source=-1;
        ArchiveFinish beat{};
        if(!(file>>source>>beat.combo)||source<0||source>int(FinishSource::Echo))return;
        beat.source=static_cast<FinishSource>(source);
        for(V* p:{&beat.hero,&beat.captain,&beat.origin})if(!(file>>p->x>>p->y>>p->z))return;
        data.archiveFilmFinish=beat;
    }
    data.archiveFilmPending=film;
    if(!validArchiveFilm(data)){data.archiveFilmPending=ArchiveFilmNone;data.archiveFilmFinish={};}
}
inline bool validDawnFilm(const Save& data){
    if(data.chapter!=3||(data.dawn&DawnBothPumps)!=DawnBothPumps)return false;
    const bool stopped=bit(data.dead,RegulatorId);
    if(data.dawnFilmPending==DawnFilmWest||data.dawnFilmPending==DawnFilmEast)
        return !(data.dawn&(DawnLinked|DawnFight))&&!stopped&&!data.dawnChoice;
    if((data.dawn&(DawnLinked|DawnFight))!=(DawnLinked|DawnFight))return false;
    if(data.dawnFilmPending==DawnFilmResult)return stopped&&(data.dawnChoice==1||data.dawnChoice==2);
    if(data.dawnChoice)return false;
    if(data.dawnFilmPending==DawnFilmFight)return !stopped&&!(data.dawn&DawnPhase);
    if(data.dawnFilmPending==DawnFilmOverload)return !stopped&&(data.dawn&DawnOverload);
    return data.dawnFilmPending==DawnFilmStop&&stopped;
}
inline int countBits(uint32_t value){int n=0;while(value){value&=value-1;n++;}return n;}
// The threshold is behind the active strip joining the two pressure plates.
struct ClockGate {
    static constexpr float x=-22.f,z=27.58f,axis=2.50f;
    static constexpr float inner=2.075f,outer=2.925f,depth=.505f;
    static float spring(){
        static const float y=std::max({surface(x-axis,z),surface(x+axis,z),surface(x,z)})+3.04f;
        return y;
    }
    static bool pier(float px,float pz,float clearance){
        return std::abs(pz-z)<.62f+clearance&&std::abs(std::abs(px-x)-axis)<.538f+clearance;
    }
    static bool blocksLens(V point){
        if(std::abs(point.z-z)>.91f)return false;
        const float dy=point.y-spring();
        if(dy<=0.f)return pier(point.x,point.z,.19f);
        const float distance=std::hypot(point.x-x,dy);
        return (distance>inner-.19f&&distance<outer+.29f)||
               std::hypot(point.x-x,dy-2.73f)<.96f;
    }
};
struct CourseArch {
    static constexpr float x=8.f,z=-29.f,inside=1.76f,outside=2.46f;
    static constexpr float spring=2.74f,depth=.47f;
    static float datum(){
        static const float level=std::max(terrain(x,z-inside),terrain(x,z+inside));
        return level;
    }
    static bool pier(float px,float pz,float margin){
        const float along=std::abs(pz-z);
        return std::abs(px-x)<depth+margin&&along>inside-margin&&along<outside+margin;
    }
    static bool blocksLens(V point){
        if(std::abs(point.x-x)>depth+.17f)return false;
        const float dy=point.y-datum()-spring;
        if(dy<0)return pier(point.x,point.z,.19f);
        const float radius=std::hypot(point.z-z,dy);
        return radius>inside-.18f&&radius<outside+.30f;
    }
};
inline bool gangwayPermitted(const Save& save){return save.order&&bit(save.dead,BridgeGuardId);}
inline bool shorePosition(const Save& save,bool westOpen){
    return harborNavigable(save.at.x,save.at.z,westOpen)||
        (gangwayPermitted(save)&&gangwayContains(save.at.x,save.at.z,ShipWalkerRadius));
}
struct CrewStrideMotion{
    float heading=0.f,phase=0.f,weight=0.f;
    bool headingKnown=false;
    // Presentation only. The two short passing poses never advance the
    // navigation position, walk cycle or the player's saved state.
    int pivotCell=-1;
    float pivotSpan=0.f;
    V pivotOffset{};
    float pivotLoad=0.f;
    // Transient angular response, advanced by simulation time only. A repeated
    // render of a frozen frame must not move either attachment.
    struct Swing{
        float angle=0.f,velocity=0.f;
        void advance(float target,float frequency,float damping,float h){
            velocity+=h*(frequency*frequency*(target-angle)-2.f*damping*frequency*velocity);
            angle+=h*velocity;
        }
    };
    Swing pony{},tip{},mantle{};
    // Bounded signed sway and rearward travel, in fractions of standing
    // height. Integrate once per simulation tick, not per camera exposure.
    Swing lockSide{},lockBack{},skirtSide{},skirtBack{};
    float lastClothPhase=0.f,lastClothWeight=0.f;
    float sampledHeading=0.f;
    bool sampleReady=false;
    void followThrough(float elapsed){
        if(!headingKnown||!sampleReady||elapsed>.19f){
            sampledHeading=heading;
            sampleReady=headingKnown;
            pony={};tip={};mantle={};
            lockSide={};lockBack={};skirtSide={};skirtBack={};
            lastClothPhase=phase;lastClothWeight=weight;
            return;
        }
        if(elapsed<=.000001f)return;
        const float rate=std::remainder(heading-sampledHeading,2.f*PI)/elapsed;
        sampledHeading=heading;
        const float turn=std::clamp(rate/8.2f,-1.f,1.f);
        const int count=std::max(1,static_cast<int>(std::ceil(elapsed*144.f)));
        const float phaseSpan=std::remainder(phase-lastClothPhase,2.f*PI);
        const float brake=std::clamp((lastClothWeight-weight)/(elapsed*7.f),-1.f,1.f);
        const float previousWeight=lastClothWeight,previousPhase=lastClothPhase;
        lastClothPhase=phase;lastClothWeight=weight;
        const float h=elapsed/static_cast<float>(count);
        for(int sample=0;sample<count;++sample){
            // Preserve the drawn step. A small residual travels from the
            // shoulders to the tips and through the skirt with a slower lag.
            const float u=(static_cast<float>(sample)+.5f)/static_cast<float>(count);
            const float stride=std::clamp(previousWeight+(weight-previousWeight)*u,0.f,1.f);
            const float stridePhase=previousPhase+phaseSpan*u;
            const float stepSway=std::sin(stridePhase);
            const float stepPulse=std::cos(2.f*stridePhase);
            lockSide.advance(stride*(.0039f*stepSway+.0016f*turn),16.f,.73f,h);
            lockBack.advance(stride*(.0032f-.0008f*stepPulse)-.0042f*brake,14.f,.70f,h);
            skirtSide.advance(stride*(-.0078f*stepSway+.0027f*turn),12.5f,.71f,h);
            skirtBack.advance(stride*(.0073f+.0019f*stepPulse)-.0095f*brake,10.5f,.76f,h);
            pony.advance(.31f*turn,18.f,.53f,h);
            // The light end follows the bound length, with a separate return.
            tip.advance(pony.angle,24.f,.66f,h);
            mantle.advance(.205f*turn,13.f,.72f,h);
        }
    }
};

class Game{
public:
    bool relicEquipped(int kitIndex) const{
        return kitIndex>=0&&kitIndex<2&&bit(s.relic,kitIndex)&&!(s.stowedRelics&(1u<<kitIndex));
    }
    bool switchRelic(int kitIndex){
        if(kitIndex<0||kitIndex>1||!bit(s.relic,kitIndex))return false;
        const unsigned kitMask=1u<<kitIndex;
        const unsigned kitNext=(s.stowedRelics^kitMask)&unsigned(s.relic)&3u;
        // Changing gear during exploration must not move the respawn point or heal the player.
        Save kitCandidate=checkpoint;
        kitCandidate.stowedRelics=kitNext&unsigned(kitCandidate.relic);
        if(!preview){
            if(!bit(checkpoint.relic,kitIndex)||!writeCheckpoint(kitCandidate))return false;
        }
        s.stowedRelics=kitNext;
        checkpoint.stowedRelics=kitCandidate.stowedRelics;
        return true;
    }
    float finisherPower() const{return relicEquipped(0)?91.f:65.f;}
    float guardWindow() const{return relicEquipped(1)?.51f:.32f;}
    Save s,checkpoint;
    std::vector<Enemy> enemies;
    std::array<std::optional<std::vector<Enemy>>,4> residentEnemies;
    std::vector<Effect> effects;
    std::vector<Slash> slashes;
    std::array<CombatContact,24> combatContacts{};
    uint64_t combatSerial=0;
    mutable uint64_t combatDrawPass=0;
    std::array<V,4> followers{};
    std::array<ShipDeck,4> followerDeck{};
    std::array<CrewStrideMotion,4> followerStride{};
    Talk talk;
    TimeTrace trace;
    RouteTrial trial;
    ArenaTrial arena;
    TideRun tide;
    WellMotion well;
    RegionalRelay relay;
    RescueTransit rescue;
    DispatchState dispatch;
    HarborRun harbor;
    RiftRun rift;
    BladeMotion blade;
    DefenseMotion defense;
    DefenseDrill drill;
    float attackBuffer=0,riposte=0;
    unsigned bladeContacts=0;
    float plateSync=0,hitTime=0,precision=0;
    float dawnSync=0,westCharge=0;
    int hits=0;
    const Stop* target=nullptr;
    std::wstring status;
    float statusTimer=0,time=0,yaw=0,pitch=.20f,facing=0,vy=0,stride=0,pose=0,guard=0,swingDelay=0,comboTime=0,
        guardDelay=0,pulseDelay=0,dash=0,dashDelay=0,lastHurt=-15,supportTimer=0,shieldDelay=0,spellDelay=0,spellPose=0;
    int combo=0;
    ArchiveFinish archiveFinish{};
    ArchiveMastRun archiveMast;
    WitnessRun witness;
    BridgeRun bridge;
    RegulatorRun regulator;
    ShoreRadioRun shoreRadio;
    SaltDuet145::Run saltDuet145; // No save fields, unlocks, radio flags, or rewards.
    void stopSaltDuet145()noexcept{saltDuet145.active=false;}
    void toggleSaltDuet145(){
        if(saltDuet145.active){stopSaltDuet145();return;}
        if(preview||s.chapter!=2||s.hp<=0||!grounded||swimming||climbing||gliding||
           time-lastHurt<1.20f||std::hypot(s.at.x-SaltDuet145::poleX,s.at.z-SaltDuet145::poleZ)>2.65f)return;
        ++saltDuet145.number;
        saltDuet145.started=time;
        saltDuet145.active=true;
        // No generic toast: it can overwrite the real shore objective.
    }
    void updateSaltDuet145(const Input& in){
        if(!saltDuet145.active)return;
        if(preview||s.chapter!=2||s.hp<=0||swimming||climbing||gliding||
            in.attack||in.parry||in.pulse||in.spell||in.shield||in.trace||in.dodge||
            lastHurt>saltDuet145.started||time-saltDuet145.started>=SaltDuet145::duration||
            std::hypot(s.at.x-SaltDuet145::poleX,s.at.z-SaltDuet145::poleZ)>SaltDuet145::range){
            stopSaltDuet145();return;
        }
        // Hostile wind-up near the pole must take priority even before a hit.
        for(const auto& foe:enemies)if(foe.hp>0&&foe.charge>0.f&&horizontal(foe.at,s.at)<5.5f){
            stopSaltDuet145();return;
        }
    }

    struct PostalSort143 {
        enum class Phase { Off, Turn, Press, Seen };
        Phase phase=Phase::Off;
        float since=-100.f, began=-100.f;
    } postalSort143;
    static constexpr V postalFoot143(unsigned side143){
        return side143==0?V{33.108f,0.f,35.40f}:V{33.108f,0.f,32.76f};
    }
    const std::array<Stop,2>& postalControls143() const {
        static const std::array<Stop,2> controls143{{
            {Kind::PostalSort143,0,postalFoot143(0).x,postalFoot143(0).z,L"分拣架北侧",L"拨转铜挡片",L"",{.81f,.63f,.42f}},
            {Kind::PostalSort143,1,postalFoot143(1).x,postalFoot143(1).z,L"分拣架南侧",L"压下留位杆",L"",{.81f,.63f,.42f}}
        }};
        return controls143;
    }
    bool postalEligible143()const{
        return !preview&&s.chapter==2&&s.hp>0.f&&visited(shoreStops()[1]);
    }
    void beginPostalSort143(){
        if(!postalEligible143()||swimming||gliding||!grounded||
            horizontal(s.at,locate(shoreStops()[1]))>3.25f||time-lastHurt<.70f)return;
        postalSort143={PostalSort143::Phase::Turn,time,time};
        message(L"空格还在。先在北侧拨挡片，再沿干地到南侧。");
    }
    void closePostalSort143(){postalSort143={};}
    const Stop* postalTarget143()const{
        using Stage143=PostalSort143::Phase;
        if(!postalEligible143()||postalSort143.phase==Stage143::Off||postalSort143.phase==Stage143::Seen||
            !grounded||gliding||climbing||swimming)return nullptr;
        for(const auto& hand143:postalControls143()){
            const V at143=locate(hand143);
            if(horizontal(s.at,at143)<=.68f&&std::abs(s.at.y-at143.y)<.30f)return &hand143;
        }
        return nullptr;
    }
    void operatePostalSort143(const Stop& hand143){
        using Stage143=PostalSort143::Phase;
        if(postalTarget143()!=&hand143)return;
        if(hand143.index==0&&postalSort143.phase==Stage143::Turn){
            postalSort143.phase=Stage143::Press;postalSort143.since=time;
            message(L"挡片转开了。去架子的南侧，朝空位压下杆。");return;
        }
        if(hand143.index==1&&postalSort143.phase==Stage143::Press&&time-postalSort143.since>=.42f){
            postalSort143.phase=Stage143::Seen;postalSort143.since=time;
            message(L"这里没写名字。空位留给还没回来的人。");return;
        }
        if(hand143.index==1)
            message(postalSort143.phase==Stage143::Turn?L"压杆被挡片卡住。先去北侧拨开。":L"挡片还在转，等它稳住。");
        else message(L"挡片已在位。去南侧压杆。");
    }
    void updatePostalSort143(const Input& in){
        if(postalSort143.phase==PostalSort143::Phase::Off)return;
        if(!postalEligible143()||horizontal(s.at,locate(shoreStops()[1]))>5.7f||lastHurt>postalSort143.began||
           in.attack||in.parry||in.pulse||in.spell||in.trace)
            closePostalSort143();
    }

    // A wall-mounted inspection cover. Only local Game state, no Save fields/callbacks.
    WallPoem147::Visit wallPoem147;
    static const Stop& wallPoemStop147(){
        static const Stop stop{Kind::WallPoem147,0,WallPoem147::faceX,WallPoem147::z,
            WallPoem147::prompt,WallPoem147::title,L"",{.76f,.66f,.42f}};
        return stop;
    }
    bool wallPoemAllowed147() const {
        return !preview&&s.chapter==1&&s.shipDeck==ShipDeck::Lower&&!aboardRecall()&&
            !firstWatch&&s.hp>0.f&&grounded&&!swimming&&!gliding&&std::abs(s.at.y)<.53f;
    }
    float wallPoemGap147() const {
        return horizontal(s.at,{WallPoem147::faceX,0.f,WallPoem147::z});
    }
    bool wallPoemReach147() const {
        return wallPoemAllowed147()&&s.at.x<=WallPoem147::graspLimitX&&wallPoemGap147()<=WallPoem147::reach&&
            std::abs(s.at.z-WallPoem147::z)<.71f;
    }
    const Stop* wallPoemTarget147() const {
        if(wallPoem147.progress>.03f||wallPoem147.lifting||!wallPoemReach147()||time-lastHurt<.55f)return nullptr;
        return &wallPoemStop147();
    }
    void startWallPoem147(){
        if(wallPoemTarget147()&&talk.title.empty())wallPoem147.lift(time);
    }
    void stopWallPoem147(){wallPoem147={};}
    void stepWallPoem147(float dt,const Input& in){
        auto& visit=wallPoem147;
        if(!visit.lifting&&visit.progress<=0.f)return;
        // Retreating closes the lid. At the radial skin of the prop, close
        // immediately so the cover never swings through the player.
        if(!wallPoemAllowed147()||s.at.x>WallPoem147::graspLimitX){stopWallPoem147();return;}
        if(!talk.title.empty()||lastHurt>visit.began||in.attack||in.parry||in.pulse||in.spell||
           in.trace||in.dodge||in.jump||in.interact||wallPoemGap147()>WallPoem147::releaseGap||
           time-visit.began>WallPoem147::maxWatch)visit.release();
        visit.step(dt);
    }


    BreakwaterLens::Visit breakwaterLens;
    bool breakwaterLensSafe() const {
        if(preview||s.chapter!=2||s.hp<=0.f||!bit(s.relic,1)||!bit(s.dead,10)||!bit(s.dead,11)||
           trial.active||arena.active||tideActive()||rescue.active||!talk.title.empty()||
           time-lastHurt<3.6f||swimming||climbing||gliding)return false;
        if(std::hypot(s.at.x-BreakwaterLens::x,s.at.z-BreakwaterLens::z)>BreakwaterLens::contact)return false;
        return std::none_of(enemies.begin(),enemies.end(),[&](const Enemy& e){
            const float safety=e.charge>0.f?18.f:e.boss?18.f:9.f;
            return e.hp>0.f&&std::abs(s.at.y-e.at.y)<5.f&&horizontal(s.at,e.at)<safety;
        });
    }
    const Stop* breakwaterLensTarget() const {
        if(!grounded||guard>0.f||dash>0.f||!breakwaterLensSafe())return nullptr;
        static const Stop stop{Kind::BreakwaterLens,0,BreakwaterLens::stepX,BreakwaterLens::stepZ,
            BreakwaterLens::action,BreakwaterLens::title,L"",{.52f,.77f,.68f}};
        const V centre{BreakwaterLens::x,s.at.y,BreakwaterLens::z};
        const V toward=s.at-centre;
        const bool nearSide=toward.x*.6689f+toward.z*.7433f>.74f;
        return nearSide&&length(toward)<=BreakwaterLens::contact&&horizontal(s.at,locate(stop))<=BreakwaterLens::reach&&
            std::abs(s.at.y-locate(stop).y)<.92f?&stop:nullptr;
    }
    void stopBreakwaterLens(){breakwaterLens={};}
    void updateBreakwaterLens(float dt,const Input& in){
        if(!breakwaterLens.turned&&breakwaterLens.reveal<=0.f)return;
        if(s.chapter!=2||!talk.title.empty()||!grounded){stopBreakwaterLens();return;}
        if(!breakwaterLensSafe()||guard>0.f||dash>0.f||
           in.attack||in.parry||in.pulse||in.spell||in.trace||in.dodge||in.jump||in.shield)
            breakwaterLens.turned=false;
        breakwaterLens.step(dt,time);
    }

    PassageHood::Visit passageHood;
    float passageHoodGap() const{
        return std::hypot(s.at.x-PassageHood::postX,s.at.z-PassageHood::postZ);
    }
    bool passageHoodSafe() const{
        if(preview||s.chapter!=1||s.shipDeck!=ShipDeck::Lower||s.hp<=0.f||aboardRecall()||
           !grounded||swimming||climbing||gliding||!talk.title.empty()||
           guard>0.f||dash>0.f||time-lastHurt<3.6f||passageHoodGap()>PassageHood::leave)return false;
        // The authored fight camera begins past -5.6 and sleeping sentries
        // release past -5.05. The old lesson runs south of -9. Do not occupy
        // the incoming fight even when the session's tips stay switched on.
        if(firstWatch&&s.at.z> -5.65f)return false;
        return std::none_of(enemies.begin(),enemies.end(),[&](const Enemy& e){
            if(e.hp<=0.f||std::abs(e.at.y-s.at.y)>3.5f)return false;
            const float gap=horizontal(s.at,e.at);
            if(e.charge>0.f&&gap<14.f)return true;
            if(watchSentryWaiting(e)||shipGuardBehindDoor(e))return false;
            return gap<8.f&&clearPath(e.at,s.at);
        });
    }
    const Stop* passageHoodTarget() const{
        if(!passageHoodSafe()||passageHoodGap()>PassageHood::reach||
           std::abs(s.at.y)>.55f||s.at.x<ShipServicePassage.west+.22f||
           s.at.x>ShipServicePassage.east-.22f||s.at.z>PassageHood::postZ-.12f||
           s.at.z<PassageHood::postZ-1.70f)return nullptr;
        static const Stop local{Kind::PassageHood,0,PassageHood::standX,PassageHood::standZ,
            PassageHood::action,PassageHood::title,L"",{.67f,.72f,.65f}};
        return &local;
    }
    void resetPassageHood(){passageHood={};}
    void stepPassageHood(float dt,const Input& in){
        if(!passageHood.open&&passageHood.angle<=0.f)return;
        if(s.chapter!=1||s.shipDeck!=ShipDeck::Lower||!talk.title.empty()){
            resetPassageHood();return;
        }
        if(!passageHoodSafe()||s.at.z>PassageHood::postZ+.32f||in.dodge||in.jump||
           in.attack||in.parry||in.pulse||in.shield||in.spell||in.trace)passageHood.open=false;
        passageHood.advance(dt,time);
    }
    EastHandoffTouch::Run eastHandoff;
    bool eastHandoffSafe()const{
        using namespace EastHandoffTouch;
        if(preview||s.chapter!=4||s.hp<=0.f||!(s.finalArc&ArchiveEast)||
           !bit(s.dead,23)||!bit(s.dead,24)||((s.finalArc&ArchiveDuel)&&!bit(s.dead,CaptainId))||
           !talk.title.empty()||witness.active()||rescue.active||!grounded||
           swimming||climbing||gliding||guard>0.f||dash>0.f||pose>0.f||spellPose>0.f||
           trace.state!=TraceState::Idle||time-lastHurt<2.0f||
           std::hypot(s.at.x-EastHandoffTouch::x,s.at.z-EastHandoffTouch::z)>EastHandoffTouch::leave||!eastHandoffSiteClear())return false;
        return std::none_of(enemies.begin(),enemies.end(),[&](const Enemy& e){
            if(e.hp<=0.f||std::abs(e.at.y-s.at.y)>5.f)return false;
            const float gap=horizontal(s.at,e.at);
            return gap<((e.charge>0.f||e.warning>0.f||e.boss)?18.f:10.f);
        });
    }
    const Stop* eastHandoffTarget()const{
        using namespace EastHandoffTouch;
        if(eastHandoff.active||eastHandoff.press>.02f||!eastHandoffSafe()||
           !approach(s.at.x,s.at.z,std::sin(facing),std::cos(facing)))return nullptr;
        static const Stop stop{Kind::EastHandoffTouch,0,EastHandoffTouch::pressX,EastHandoffTouch::pressZ,EastHandoffTouch::action,EastHandoffTouch::title,L"",{.77f,.70f,.58f}};
        return &stop;
    }
    static bool eastHandoffHandsBusy(const Input& in){
        return in.attack||in.parry||in.dodge||in.jump||in.holdJump||in.shield||in.trace||
            in.pulse||in.spell||in.sprint||std::hypot(in.forward,in.right)>.12f;
    }
    void stepEastHandoff(float dt,const Input& in){
        if(!eastHandoff.active&&eastHandoff.press<=0.f){eastHandoff.cue=0;return;}
        const bool stillAt=EastHandoffTouch::approach(s.at.x,s.at.z,std::sin(facing),std::cos(facing));
        eastHandoff.step(dt,!target&&stillAt&&!eastHandoffHandsBusy(in)&&eastHandoffSafe());
    }
    // A post-consent normal Archive route renders no live Lin follower.
    // Do not derive presence from s.crew or reuse a staged cutscene acting mark.
    void beginEastHandoff(){if(eastHandoffTarget())eastHandoff.begin(false);}

    // One optional pre-restart listen at the actual stationary radio operator.
    // The beat is local presentation, never a Save field or the recruit action.
    struct ThirdKnock141 {
        bool live=false;
        unsigned heard=0;
        float started=-100.f,lastAt=-100.f;
    } thirdKnock141;
    static constexpr V thirdKnockGrille141{10.933f,.775f,6.388f};
    bool offersThirdKnock141(const Stop& stop)const{
        return stop.kind==Kind::Crew&&stop.index==2&&!preview&&s.chapter==1&&
            s.shipDeck==ShipDeck::Lower&&!s.reactor&&!s.finalChoice&&!aboardRecall()&&!bit(s.crew,2);
    }
    void startThirdKnock141(){
        if(!offersThirdKnock141(flightStops()[2])||s.hp<=0.f||
           horizontal(s.at,locate(flightStops()[2]))>3.25f||time-lastHurt<.70f)return;
        thirdKnock141={true,0,time,-100.f};
    }
    void cancelThirdKnock141(){if(thirdKnock141.live)thirdKnock141={};}
    void stepThirdKnock141(const Input& in){
        using namespace ThirdKnockStory141;
        auto& listen141=thirdKnock141;
        if(!listen141.live)return;
        if(!offersThirdKnock141(flightStops()[2])||s.hp<=0.f||!talk.title.empty()||lastHurt>listen141.started||
           horizontal(s.at,locate(flightStops()[2]))>3.25f||
           in.attack||in.parry||in.pulse||in.spell||in.dodge||in.interact){
            cancelThirdKnock141();return;
        }
        if(time-listen141.started>=kFinishSec){cancelThirdKnock141();return;}
        constexpr std::array<float,3> times{kNearSec,kRepeatSec,kAnswerSec};
        if(listen141.heard<times.size()&&time-listen141.started>=times[listen141.heard]){
            ++listen141.heard;listen141.lastAt=time;
        }
    }

    // A voluntary revisit; never serialized and never advances an objective.
    struct GlassBreathVisit {
        enum Beat { Off, First, Second, Answer } beat = Off;
        float started = 0, hold = 0, firstAt = -100, answerAt = -100;
    } glassBreath;
    V glassBreathStation(int side) const {
        const auto& glass = shoreEchoLayouts()[2].frame;
        // Two ends of the existing 1.14--1.22 m band, away from the recorder legs.
        return glass.point(0, 0, side == 0 ? -1.12f : 1.12f);
    }
    void startGlassBreath() {
        const auto& stop = shoreStops()[2];
        if (preview || s.chapter != 2 || !visited(stop) || s.hp <= 0 ||
            horizontal(s.at, locate(stop)) > 3.3f) return;
        if (time-lastHurt < 3.f) { message(L"先离开交战，再回来听。"); return; }
        glassBreath = {};
        glassBreath.beat = GlassBreathVisit::First;
        glassBreath.started = time;
        message(L"盐玻璃井 · 先停在单刻纹上，走远可退出。");
    }
    void moveGlassBreath(float dt, const Input& in) {
        using Visit = GlassBreathVisit;
        auto& v = glassBreath;
        if (v.beat == Visit::Off) return;
        const auto& stop = shoreStops()[2];
        if (preview || s.chapter != 2 || s.hp <= 0 || lastHurt > v.started ||
            in.attack || in.parry || in.pulse || in.spell || in.shield || in.trace ||
            in.dodge || horizontal(s.at, locate(stop)) > 3.65f || !visited(stop)) {
            v = {}; return; // do not consume the player's input or replace combat feedback
        }
        if (v.beat == Visit::Answer) {
            if (time-v.answerAt >= 2.4f) v = {};
            return;
        }
        const int mark = v.beat == Visit::First ? 0 : 1;
        const V at = glassBreathStation(mark);
        // Stand briefly, not a frame-perfect step. Lenient for keyboard and sticks.
        const auto& glass=shoreEchoLayouts()[2].frame;
        const bool onMark=horizontal(s.at,at)<=.59f;
        // The shore calls this shallow wading even while planted on its
        // ordinary floor cap. Only this authored glass station can opt in.
        const bool plantedOnWetGlass=swimming&&onMark&&horizontal(s.at,glass.centre)<=1.72f&&
            s.at.y>=WATER-.25f&&s.at.y<WATER+.02f&&std::abs(s.at.y-playerFloor())<.075f;
        const bool planted=grounded&&(!swimming||plantedOnWetGlass)&&
            !gliding&&!climbing&&!moving&&dash<=0.f&&onMark;
        v.hold = planted ? std::min(.30f,v.hold + dt) : 0.f;
        if (v.hold < .27f) return;
        v.hold = 0;
        if (mark == 0) {
            v.beat = Visit::Second; v.firstAt = time;
            message(L"一道细纹收向井心。走到另一边的双刻纹，再停一次。");
        } else {
            v.beat = Visit::Answer; v.answerAt = time;
            message(L"第二道波纹从井底舒开。你可以转身离开。");
        }
    }
    struct WaterStep{V at{};float time=-100.f;};
    static constexpr size_t WaterStepCapacity=6;
    std::array<WaterStep,WaterStepCapacity> waterSteps{};
    unsigned waterStepCount=0;
    struct FootContact{
        unsigned count=0,variant=0;
        float time=0;
        FootSurface surface=FootSurface::Soil;
    }footContact;
    V lastSoleAt{}; // Transient contact for surface selection and capture only.
    // Temporary garment state in the simulation, never part of Save.
    struct CoatMotion{
        CrewStrideMotion::Swing flare{},swing{},trail{};
        float heading=0.f;
        bool known=false;
        void advance(float dt,float distance,float bearing,float cycle,bool supported){
            if(!supported||dt>.18f||distance>1.8f){
                flare={};swing={};trail={};known=false;
                return;
            }
            if(dt<=.000001f)return;
            const float drive=sat(distance/(dt*6.4f));
            const float yawRate=known?std::clamp(std::remainder(bearing-heading,2.f*PI)/(dt*6.4f),-1.f,1.f):0.f;
            heading=bearing;known=true;
            const int steps=std::max(1,static_cast<int>(std::ceil(dt*144.f)));
            const float h=dt/static_cast<float>(steps);
            const float stepWave=std::sin(cycle);
            // Air opens the two tails, the stride rocks them, and the heavier
            // lining lags behind. No force is derived from camera yaw.
            for(int j=0;j<steps;++j){
                flare.advance(drive*(.119f+.019f*std::cos(2.f*cycle)),16.f,.64f,h);
                swing.advance(drive*(.119f*stepWave-.117f*yawRate),19.f,.58f,h);
                trail.advance(drive*(.26f+.052f*stepWave),12.f,.69f,h);
            }
            if(drive<.001f&&std::abs(flare.angle)+std::abs(swing.angle)+std::abs(trail.angle)<.00035f&&
                std::abs(flare.velocity)+std::abs(swing.velocity)+std::abs(trail.velocity)<.007f){
                flare={};swing={};trail={};
            }
        }
    } heroCoat;
    bool grounded=true,gliding=false,climbing=false,moving=false,swimming=false,preview=false,hasSave=false;
    uint32_t saveRevision=0;
    // Session-only warning. Dialogue, objective messages and respawns must
    // not hide a failed checkpoint or mistake an older file for the latest one.
    bool saveFailed=false;
    // Only retry an in-memory, already-authorised checkpoint. Never promote a
    // .tmp or save a new position/health/gear set merely because of a retry.
    bool retryable105=false;
    // Diagnostic only. It belongs to this session, never to the Save format.
    DWORD writeIssue120=ERROR_SUCCESS;
    bool canRetryCheckpoint105() const{
        return !preview&&saveFailed&&retryable105&&!savePath.empty();
    }
    bool retryCheckpoint105(){
        return canRetryCheckpoint105()&&writeCheckpoint(checkpoint);
    }
    const wchar_t* saveFailureNotice() const{
        if(canRetryCheckpoint105()){
            if(writeIssue120==ERROR_DISK_FULL||writeIssue120==ERROR_HANDLE_DISK_FULL)
                return L"保存失败 · 空间不足，释放空间后在暂停菜单重试";
            if(writeIssue120==ERROR_SHARING_VIOLATION||writeIssue120==ERROR_LOCK_VIOLATION)
                return L"保存失败 · 文件被占用，解除占用后在暂停菜单重试";
            if(writeIssue120==ERROR_ACCESS_DENIED||writeIssue120==ERROR_WRITE_PROTECT)
                return L"保存失败 · 位置不可写，恢复写入后在暂停菜单重试";
            return L"保存失败 · 进度仍在内存中，可在暂停菜单重试";
        }
        return saveFailed&&!preview?L"保存失败 · 磁盘存档未更新，原装备保留":L"";
    }
    uint32_t objectiveRevision=0;
    std::wstring completedObjective;
    bool archiveFarewellRequested=false;
    bool returnBoatRequested=false;
    bool shipRevealRequested=false;
    bool bridgeReplayRequested=false; // Explicit reread only. Never persisted.
    bool dawnPassagePending=false;
    bool archivePassagePending=false;
    DawnGarden138 dawnGarden138; // Locally replayable. Intentionally absent from Save.
    float dawnGardenCueUntil138=0.f;
    std::wstring dawnGardenCue138;
    std::filesystem::path savePath;
    bool dawnGardenAllowed138() const{
        return !preview&&s.chapter==3&&(s.dawn&DawnLinked)&&!rescue.active&&s.hp>0.f;
    }
    float dawnGardenFlow138()const{
        using Phase=DawnGarden138::Phase;
        if(dawnGarden138.phase==Phase::ToBed)return .34f*smooth((time-dawnGarden138.since)/.62f);
        if(dawnGarden138.phase==Phase::Watering)return mix(.34f,1.f,smooth((time-dawnGarden138.since)/DawnGarden138::waterTime));
        return dawnGarden138.phase==Phase::Watered?1.f:0.f;
    }
    const Stop* dawnGardenTarget138()const{
        using Phase=DawnGarden138::Phase;
        if(!dawnGardenAllowed138()||!grounded||swimming||gliding)return nullptr;
        const unsigned which=dawnGarden138.phase==Phase::ToValve?0u:dawnGarden138.phase==Phase::ToBed?1u:2u;
        if(which==2u)return nullptr;
        const auto& point=dawnGardenStops138()[which];
        const V at=locate(point);
        return horizontal(s.at,at)<=DawnGarden138::reach&&std::abs(at.y-s.at.y)<=.56f?&point:nullptr;
    }
    void dawnGardenSay138(GardenStory138::Beat beat){
        // Garden feedback has its own short lifetime. Never write to the
        // shared combat notice, including while the physical water is running.
        if(!talk.title.empty())return;
        const bool alongside=bit(s.crew,0)&&horizontal(s.at,followers[0])<3.8f&&
            std::abs(s.at.y-followers[0].y)<1.0f&&clearPath(s.at,followers[0]);
        const auto cue=GardenStory138::line(beat,alongside);
        const wchar_t* line=beat==GardenStory138::Beat::TrayWatered&&!alongside?
            GardenStory138::soloWithoutShootMotion():cue.subtitle;
        if(*line){dawnGardenCue138=line;dawnGardenCueUntil138=time+cue.holdSeconds;}
    }
    void startDawnGarden138(){
        using Phase=DawnGarden138::Phase;
        if(!dawnGardenAllowed138()||std::hypot(s.at.x-DawnGarden138::boardX,s.at.z-DawnGarden138::boardZ)>3.15f)return;
        if(dawnGarden138.phase==Phase::Watered){
            dawnGardenSay138(GardenStory138::Beat::RevisitedWet);return;
        }
        if(dawnGarden138.phase==Phase::ToBed){
            dawnGardenSay138(GardenStory138::Beat::ValveOpened);return;
        }
        if(dawnGarden138.phase==Phase::Watering)return;
        dawnGarden138={Phase::ToValve,time};
        dawnGardenSay138(GardenStory138::Beat::NoteClosed);
    }
    void updateDawnGarden138(){
        using Phase=DawnGarden138::Phase;
        if(dawnGarden138.phase==Phase::Idle||dawnGarden138.phase==Phase::Watered)return;
        if(!dawnGardenAllowed138()){
            dawnGarden138={};return;
        }
        if(std::hypot(s.at.x-DawnGarden138::boardX,s.at.z-DawnGarden138::boardZ)>DawnGarden138::range){
            dawnGarden138={};
            dawnGardenCue138.clear();dawnGardenCueUntil138=0.f;
            return;
        }
        if(dawnGarden138.phase==Phase::Watering&&time-dawnGarden138.since>=DawnGarden138::waterTime){
            dawnGarden138={Phase::Watered,time};
            dawnGardenSay138(GardenStory138::Beat::TrayWatered);
        }
    }
    template<class F> void forStops(F run) const{
        if((s.chapter==3||s.chapter==4)&&returnBoatAvailable())run(returnBoatStops()[s.chapter-3]);
        if(s.chapter==4&&returnBoatAvailable())run(archiveLetterStops()[0]);
        if(s.chapter==3&&returnBoatAvailable()&&(s.finalArc&ArchiveLettersTaken)){
            run(archiveLetterStops()[1]);run(archiveLetterStops()[2]);
        }
        if(s.chapter==1){
            if(aboardRecall()){
                for(size_t i=1;i<recallStops().size();i++)run(recallStops()[i]);
                run(flightStops()[8]);
            }else{
                for(const auto& p:flightStops())run(p);
                for(const auto& p:shipOrderStops())run(p);
            }
            run(sideStops()[0]);
        }else if(s.chapter==2){
            for(const auto& p:shoreStops())run(p);
            for(const auto& p:shoreRadioStops())run(p);
            if(recallAvailable())run(recallStops()[0]);
            for(size_t i=1;i<sideStops().size();i++)run(sideStops()[i]);
            for(const auto& p:tideStops())run(p);
            for(const auto& p:wellStops())run(p);
            for(const auto& p:harborStops())run(p);
            for(const auto& p:riftStops())run(p);
        }else if(s.chapter==3){
            for(const auto& p:dawnStops())run(p);
            run(relayStops()[0]);run(relayStops()[2]);
            for(const auto& p:rescueStops())run(p);
        }else{
            for(const auto& p:archiveStops())run(p);
            run(relayStops()[1]);run(relayStops()[3]);run(relayStops()[4]);
            for(const auto& p:dispatchStops())run(p);
            for(const auto& p:witnessStops())run(p);
        }
    }
    // Session-only pacing. Not part of Save or the resident enemies.
    bool firstWatch=false;
    static constexpr float watchGold=.28f,watchRate=.42f;
    bool watchAssist(const Enemy& sentry) const{
        return firstWatch&&s.chapter==1&&sentry.id==2&&!sentry.simulated&&sentry.hp>0.f;
    }
    float timedGuardWindow() const{
        for(const auto& sentry:enemies){
            if(watchAssist(sentry)&&sentry.charge>0.f&&sentry.charge<=watchGold&&
               horizontal(sentry.at,s.at)<3.23f){
                // A press on the very first gold frame must last through the slowed contact.
                return std::max(guardWindow(),sentry.charge/watchRate+.065f);
            }
        }
        return guardWindow();
    }
    static V reactorApproach(){
        const auto& station=flightStops()[9];
        return {station.x,0.f,station.z-2.32f};
    }
    static float reactorPenetration(float px,float pz){
        const auto& station=flightStops()[9];
        return std::min(1.56f-std::abs(px-station.x),1.12f-std::abs(pz-station.z));
    }
    static bool clearsReactor(V from,float px,float pz){
        const float depth=reactorPenetration(px,pz);
        if(depth<=0.f)return true;
        // An older save can be inside the cabinet. Allow outward or tangent steps.
        const float oldDepth=reactorPenetration(from.x,from.z);
        if(oldDepth<=0.f||depth>oldDepth+.0001f)return false;
        const auto& station=flightStops()[9];
        return depth<oldDepth||std::abs(px-station.x)+std::abs(pz-station.z)>=
            std::abs(from.x-station.x)+std::abs(from.z-station.z);
    }
    bool watchSentryWaiting(const Enemy& sentry) const{
        if(s.chapter!=1||sentry.simulated||aboardRecall())return false;
        if(sentry.id<=1&&s.at.z> -10.15f&&sentry.charge<=0.f)return true;
        if(sentry.id<2||sentry.id>4||sentry.charge>0.f)return false;
        if(s.at.z< -5.05f)return true;
        return firstWatch&&sentry.id!=2&&!(s.dead&4u)&&s.at.z<2.f&&sentry.hp>=sentry.maxHp;
    }
    void populateEnemies(){
        enemies.clear();
        auto spawn=[&](int id,float x,float z,float hp,bool boss=false){
            if(bit(s.dead,id))return;
            V p{x,floorAt(s.chapter,x,z),z};
            Enemy e{p,p,id,hp,hp};e.boss=boss;enemies.push_back(e);
        };
        if(s.chapter==1){
            if(!aboardRecall()){
                spawn(0,-4.65f,-12.1f,69);spawn(1,7.15f,-12.35f,72);spawn(2,-3.25f,1.65f,79);spawn(3,8.75f,3.25f,83);
                spawn(4,-2.2f,8.45f,91);spawn(5,-4,29,84);spawn(6,5,29,86);spawn(BridgeGuardId,0,33,250,true);
            }
        }else if(s.chapter==2){spawn(8,67,60,111);spawn(9,70,65,115);spawn(10,-41,78,99);spawn(11,-47,82,108);}
        else if(s.chapter==3){
            spawn(12,-30,14,88);spawn(13,-23,22,92);spawn(14,21,22,91);spawn(15,30,22,104);
            spawn(16,-15,39,101);spawn(17,-8,46,108);spawn(18,-5,48,106);
            spawn(19,8,64,115);
            if(s.dawn&DawnFight){
                spawn(RegulatorId,0,90,426,true);
                if(!enemies.empty()&&enemies.back().id==RegulatorId&&(s.dawn&DawnPhase))
                    enemies.back().hp=enemies.back().maxHp*(s.dawn&DawnOverload?DawnOverloadHealth:DawnShellHealth);
            }
        }else{
            spawn(21,-33,12,101);spawn(22,-28,19,114);
            spawn(23,27,25,109);spawn(24,31,32,123);
            if(s.finalArc&ArchiveDuel){
                spawn(CaptainId,0,73,520,true);
                if(!enemies.empty()&&enemies.back().id==CaptainId){
                    Enemy& captain=enemies.back();
                    if(s.finalArc&ArchiveLast)captain.hp=captain.maxHp*.31f;
                    else if(s.finalArc&ArchiveSeal)captain.hp=captain.maxHp*.65f;
                }
            }
        }
    }
    void parkResidents(){
        residentEnemies[s.chapter-1]=std::move(enemies);
    }
    bool restoreResidents(){
        auto& parked=residentEnemies[s.chapter-1];
        if(parked){
            enemies=std::move(*parked);
            parked.reset();
            std::erase_if(enemies,[this](const Enemy& enemy){
                return enemy.hp<=0.f||(enemy.id>=0&&enemy.id<32&&bit(s.dead,enemy.id));
            });
            return true;
        }
        populateEnemies();
        return false;
    }
    // A checkpoint stores the player, not a transient pose for each follower.
    V lookoutCrewPlace(int slot) const{
        V place{ShipRamp.east+1.25f+2.15f*float(slot%2),ShipLookoutHeight,
                ShipLookout.aft+3.72f-1.86f*float(slot/2)};
        if(horizontal(s.at,place)<1.15f)place.x+=4.30f;
        return place;
    }
    // Seed the formation on the same support as the returning player.
    void seatFlightCrew(){
        if(s.chapter!=1||aboardRecall()||!(s.crew&15u))return;
        if(s.shipWalkedAshore&&gangwayPermitted(s)&&s.shipDeck==ShipDeck::Lookout){
            for(int slot=0;slot<4;++slot)if(bit(s.crew,slot)){
                followers[slot]=lookoutCrewPlace(slot);
                followerDeck[slot]=ShipDeck::Lookout;
            }
            return;
        }
        const V origin{s.at.x,0,s.at.z};
        const auto freeDeck=[&](V candidate){
            return walk(candidate.x,candidate.z)&&!lowerShipRampBlocked(candidate.x,candidate.z)&&
                reactorPenetration(candidate.x,candidate.z)<=0.f;
        };
        const bool onLower=s.shipDeck==ShipDeck::Lower;
        const V anchor=onLower?origin:V{ShipRamp.east+1.85f,0.f,ShipRamp.aft-.62f};
        for(int slot=0;slot<4;++slot){
            if(!bit(s.crew,slot))continue;
            const float side=slot%2?1.f:-1.f;
            const float row=float(slot/2);
            const V preferred=anchor+V{side*(2.85f+.35f*row),0.f,-1.15f-1.20f*row};
            float bestCost=1.e8f;
            V best=anchor;
            const auto consider=[&](V candidate){
                if(!freeDeck(candidate))return;
                const float gap=horizontal(candidate,anchor);
                if(gap<1.18f)return;
                const int pieces=std::max(1,int(std::ceil(gap*5.f)));
                for(int part=1;part<pieces;++part){
                    const V point=mix(anchor,candidate,float(part)/float(pieces));
                    if(!freeDeck(point)&&!(reactorPenetration(anchor.x,anchor.z)>0.f&&
                        clearsReactor(anchor,point.x,point.z)))return;
                }
                float cost=horizontal(candidate,preferred);
                cost+=std::max(0.f,1.72f-std::abs(candidate.x-anchor.x))*3.85f;
                for(int prior=0;prior<slot;++prior)if(bit(s.crew,prior)){
                    const float space=horizontal(candidate,followers[prior]);
                    if(space<1.05f)return;
                    cost+=std::max(0.f,1.64f-space)*1.8f;
                    cost+=std::max(0.f,1.30f-std::abs(candidate.x-followers[prior].x))*2.6f;
                }
                for(const auto& landmark:flightStops()){
                    if(landmark.kind==Kind::Crew&&bit(s.crew,landmark.index))continue;
                    const float clearance=horizontal(candidate,locate(landmark));
                    cost+=std::max(0.f,1.63f-clearance)*8.f;
                }
                for(const auto& foe:enemies)if(foe.hp>0.f)
                    cost+=std::max(0.f,1.74f-horizontal(candidate,foe.at))*6.f;
                if(cost<bestCost){bestCost=cost;best=candidate;}
            };
            consider(preferred);
            if(bestCost>.001f){
                for(float radius:{1.4f,1.9f,2.4f,2.9f,3.4f,3.9f,4.45f,5.05f}){
                    for(int segment=0;segment<32;++segment){
                        const float theta=2.f*PI*float(segment)/32.f;
                        consider(anchor+V{std::sin(theta)*radius,0.f,std::cos(theta)*radius});
                    }
                }
            }
            followers[slot]=best;
            followerStride[slot].heading=0.f;
            followerStride[slot].headingKnown=true;
        }
    }
    bool shipGuardBehindDoor(const Enemy& sentry) const{
        if(s.chapter!=1||aboardRecall()||s.shipDeck!=ShipDeck::Lower)return false;
        const auto cut=[&](float z){
            return (s.at.z<z&&sentry.at.z>z)||(s.at.z>z&&sentry.at.z<z);
        };
        return (!s.reactor&&cut(16.95f))||
            (!bit(s.crew,0)&&cut(-8.1f)&&!ShipServicePassage.contains(s.at.x,s.at.z));
    }
    void rebuild(bool regionalTravel=false){
        eastHandoff={};
        resetPassageHood();
        stopBreakwaterLens();
        stopWallPoem147();
        cancelThirdKnock141();
        closePostalSort143();
        firstWatch=false;
        engineClearPending=false;
        archiveFarewellRequested=false;
        returnBoatRequested=false;
        shipRevealRequested=false;
        bridgeReplayRequested=false;
        dawnPassagePending=false;
        archivePassagePending=false;
        dawnGarden138={};dawnGardenCue138.clear();dawnGardenCueUntil138=0.f;
        stopSaltDuet145();
        if(!regionalTravel)for(auto& parked:residentEnemies)parked.reset();
        const bool restoredResidents=restoreResidents();
        if(s.chapter!=1)s.shipDeck=ShipDeck::Lower;
        if(s.chapter==1&&s.shipDeck==ShipDeck::Lower&&lowerShipRampBlocked(s.at.x,s.at.z))
            s.at.x=ShipRamp.east+ShipWalkerRadius+.02f;
        s.at.y=playerFloor();
        if(s.chapter==2)clearShoreEchoOverlap(s.at,true);
        followers.fill(s.chapter==1?V{s.at.x,0,s.at.z}:s.at);
        followerDeck.fill(ShipDeck::Lower);
        followerStride.fill({});
        heroCoat={};
        if(gangwayPermitted(s)&&(s.chapter==2||
               (s.chapter==1&&s.shipDeck==ShipDeck::Lower&&s.at.z>=25.f))){
            for(int member=0;member<static_cast<int>(followers.size());++member)
                followers[member]=flightCrewHoldingPoint(member,member%2?1.f:-1.f);
        }else seatFlightCrew();
        yaw=facing=s.chapter==3?-.69f:0.f;pitch=.20f;vy=0;grounded=true;gliding=climbing=swimming=moving=false;
        effects.clear();slashes.clear();target=nullptr;talk={};statusTimer=0;
        combatContacts.fill({});
        glassBreath = {};
        waterSteps.fill(WaterStep{});waterStepCount=0;footContact={};
        trace={};trial={};arena={};tide={};well={};well.cores=s.wellPlaced;
        relay={};blade={};attackBuffer=riposte=0;bladeContacts=0;
        defense={};drill={};archiveFinish={};archiveMast={};witness={};bridge={};shoreRadio={};regulator={};
        if(s.dawnFilmPending==DawnFilmStop)regulator.shutdownAt=s.dawnShutdownPoint;
        if(s.archiveFilmPending==ArchiveFilmFinish&&validArchiveFilm(s))archiveFinish=s.archiveFilmFinish;
        if(s.side&BridgeSignalRead)bridge.lamps=BridgeLamps;
        if(!regionalTravel&&campaignBridgeDeck()&&((s.side&BridgeSignalRead)||bit(s.dead,BridgeGuardId))){
            // Both lamps can only be recorded after the fracture. Restore the
            // phase before the first live frame, without replaying its trigger.
            for(auto& foe:enemies){
                if(foe.simulated||foe.hp<=0.f||foe.id<5||foe.id>BridgeGuardId)continue;
                if(foe.id==BridgeGuardId&&(s.side&BridgeSignalRead)&&!bit(s.dead,BridgeGuardId)){
                    bridge.phase=true;
                    foe.hp=foe.maxHp*BridgePhaseHealth;
                }
                // Older checkpoints can be beside a spawn. Allow time to move
                // before a new windup, without changing health or granting a hit.
                if(s.at.z>17.8f&&horizontal(foe.at,s.at)<8.5f)
                    foe.recovery=std::max(foe.recovery,1.5f);
            }
        }
        restoreRescue();
        dispatch={};
        if(!restoredResidents&&s.chapter==4&&s.dispatchStage==DispatchFight)spawnDispatchGuard();
        harbor.moored=s.harborArrived?1.f:0.f;
        if(!restoredResidents&&s.chapter==2&&s.harborWatch&&!(s.harborMarks&HarborWatchClear))spawnHarborGuard();
        rift={};
        if(!restoredResidents&&s.chapter==2&&(s.riftFlags&RiftFight)&&!(s.riftFlags&RiftCleared))spawnRiftKeeper(false);
        plateSync=dawnSync=westCharge=hitTime=precision=0;hits=0;
        pose=guard=dash=dashDelay=swingDelay=comboTime=guardDelay=pulseDelay=shieldDelay=supportTimer=spellDelay=spellPose=0;combo=0;lastHurt=-15;
    }
    void start(bool explore=false){
        preview=explore;s={};if(explore){s.chapter=2;s.at={0,0,-35};}
        rebuild();remember();
        if(explore)popup(L"盐海 · 开放探索",L"四段残响散在盐海。可以先下山，也可以攀上岩脊，乘风滑过水面。",L"踏上旅途");
        else popup(L"广播已经停止",L"你在余响号低温舱醒来，记忆只剩一片空白。舱门外，叛军在报数。\n「要是还能听见我，往亮灯的地方走。」",L"睁开眼睛");
    }
    void beginDawnPreview(){
        preview=true;s={};s.chapter=3;s.ending=1;s.archive=1<<2;s.crew=1;s.at={-1.8f,0,-25};
        rebuild();remember();dawnIntroduction();
    }
    void dawnIntroduction(){
        if(s.dawn&DawnWardOpen){
            popup(L"再次抵达晨昏带",L"船靠着原来的岸桩。白芦笙从蓝窗里看见了你，弯腰捡起还在门边的配电记录。",L"踏上岸");
        }else{
            popup(L"第三章 · 晨昏带",L"白芦笙在蓝窗旁等维护船。第十一舰的值班簿已经换过两千年的日期。\n医院的灯还亮着。顺着引航柱走，去问她需要什么。",L"走向蓝窗");
        }
    }
    void beginArchivePreview(int allocation=1){
        preview=true;s={};s.chapter=4;s.crew=1;s.ending=1;s.dawnChoice=allocation;s.at={0,0,-21};
        rebuild();remember();archiveIntroduction();
    }
    void archiveIntroduction(){
        if(s.finalArc&ArchiveConsent){
            popup(L"再次抵达档案环",bit(s.crew,0)?
                L"林照夜撑住梯门。「旧信拆过了。想再看一眼同意书，就去招领柜。」":
                L"梯门打开了。旧信已经拆过，招领柜里还能查到那张同意书。",L"留在档案环");
            return;
        }
        popup(L"终章 · 未写之日",bit(s.crew,0)?
            L"林照夜把配电回执送进收件窗，指了指旁边的招领柜。\n「那封旧信是你寄存的。给我看看腕带……压痕对上了。你自己拆吧。」":
            L"配电回执滑进收件窗。旁边的招领柜里还有一封旧信。\n封口的压痕和你的登船腕带正好吻合。",L"走向候船厅");
    }
    // Reading is transient. Only an explicit primary choice in Main may mark a tower.
    bool canMarkFold128(Fold128 page) const{
        if(s.chapter!=4||!(s.finalArc&ArchiveConsent)||(!preview&&saveFailed))return false;
        return (page==Fold128::West&&!(s.finalArc&ArchiveWest))||
               (page==Fold128::East&&!(s.finalArc&ArchiveEast));
    }
    void readFacingLeaves132(int focus){
        if(s.chapter!=4||(s.finalRecords&3u)!=3u||(!preview&&saveFailed))return;
        if(focus==0){
            popup(L"两扇窗之间",L"一张纸上记着雨，另一张纸上留着一截没写完的句子。两页的折痕在装订线下相接。",
                L"细看抄报纸",[this]{readFacingLeaves132(1);},L"细看未寄的信",[this]{readFacingLeaves132(2);});
        }else if(focus==1){
            popup(L"气象抄报纸",L"笔尖沿雨线向下走。纸卷最后一格没有抄进副本，只有一滴慢慢化开的水。",
                L"把原页各自放回",{},L"翻到信笺",[this]{readFacingLeaves132(2);});
        }else{
            popup(L"没有寄出的信",L"「请把我的钥匙拿走。」末笔勾起，刮破了纸。封口没有拆过，那行字却一直向着窗。",
                L"把原页各自放回",{},L"翻回抄报纸",[this]{readFacingLeaves132(1);});
        }
        talk.archiveLeaves132=focus+1;
    }
    void archiveFold128(Fold128 page=Fold128::View){
        if(s.chapter!=4||!(s.finalArc&ArchiveConsent))return;
        if(!preview&&saveFailed){
            popup(L"纸背 · 旧信",canRetryCheckpoint105()?
                  L"存档没有写入。先合上信纸，在暂停菜单重试保存。":
                  L"存档没有写入，暂时无法核对两塔的收件记录。",L"合上信纸");
            return;
        }
        const auto filed=s.finalArc&ArchiveMasts;
        if(filed==ArchiveMasts){
            popup(L"纸背 · 两道印痕",
                  L"西塔的名单上，被划掉的名字又能读了。东塔那张交接单上，迟到的一分钟也留了下来。\n"
                  L"纸折回去，两道印痕正好挨在一起。",L"合上信纸",{},L"回到招领柜",[this]{archiveLobby();});
            talk.fold128=Fold128::Both;
            return;
        }
        if(page==Fold128::View){
            const wchar_t* lines=filed==ArchiveWest?
                L"西塔的印落在名单边上。另一道折痕还透着光，尽头是东塔的校时盘。":
                filed==ArchiveEast?
                L"东塔的印圈住了一分钟。西边有两枚蓝色脚印，第二枚压在一道划痕上。":
                L"把信纸举到灯下。左边透出两枚蓝色脚印，右边露出半圈金色刻度。\n先看哪边？";
            popup(L"纸背 · 两道折痕",lines,L"看西塔",[this]{archiveFold128(Fold128::West);},
                  L"看东塔",[this]{archiveFold128(Fold128::East);});
            talk.fold128=page;
            return;
        }
        if(page!=Fold128::West&&page!=Fold128::East)return;
        const bool east=page==Fold128::East;
        const auto title=east?L"东侧潮尺 · 一分钟":L"西侧抄录塔 · 那一行";
        if(!canMarkFold128(page)){
            popup(title,east?
                  L"东塔的交接单已送到控制环。那张病床只是晚到了一分钟。\n另一页还缺西塔的名单。":
                  L"西塔的乘客原声已送到控制环。你想起她递来的那杯凉水。\n另一页还缺东塔的交接单。",
                  L"合上信纸",{},L"回到纸背",[this]{archiveFold128();});
        }else{
            const int branch=east?1:0;
            std::wstring guide;
            if(!archiveMastActive(branch))guide=L"先击退塔边的守卫。\n";
            if(east){
                guide+=L"站上校时盘，等指针进入金色刻度再用引钟术。趁指针停住，立刻回东塔取交接单。";
            }else if(archiveMastReady(0)){
                guide+=L"回声已踩过两枚蓝纹。去西塔取出名单，把原声送到控制环。";
            }else{
                guide+=L"在第一枚蓝纹上开始录制，录完前走到第二枚。等回声依次踩过两处，再回西塔取名单。";
            }
            popup(title,std::move(guide),east?L"标记东塔":L"标记西塔",{},L"合上信纸");
        }
        talk.fold128=page;
    }
    void archiveLobby(){
        const Stop& lobby=archiveStops()[1];
        const bool signedCopy=(s.finalArc&ArchiveConsent)!=0;
        std::wstring body=signedCopy?lobby.lines:bit(s.crew,0)?
            L"刚送来的配电回执已经入柜。旧信封上，收信人也是你。\n林照夜：「那天你说，等你还想知道，就亲手拆开。」":
            L"刚送来的配电回执已经入柜。你翻过那封旧信。\n寄存人和收信人两栏，最后一笔都往回折。是你的字。";
        if(s.dispatchChoice==1)body+=L"\n长椅后面贴着一张匿名航图。有人在下方添了备用灯的位置。";
        if(s.dispatchChoice==2)body+=L"\n三只文件袋都已领走。柜台上的日历多了一个红圈，旁边写着「下一次见面」。";
        if(signedCopy)body+=L"\n查阅配电回执时，可以借柜灯透光看纸背。";
        popup(lobby.title,std::move(body),signedCopy?L"合上同意书":L"亲手拆开信封",[this]{
            if(s.finalArc&ArchiveConsent)return;
            s.finalArc|=ArchiveConsent;rememberArchiveFilm(ArchiveFilmSignature);
        },L"查阅配电回执",[this]{
            const auto& docket=archiveDocket(s.dawnChoice);
            std::wstring record=docket.record;
            if(s.rescueStage==4)record+=s.rescueRoute==1?
                L"\n你记得北岸那张转运单。走西堤的三位病人，名字旁各有一个勾。":
                L"\n你记得北岸那张转运单。走内轨的三位病人，名字旁各有一个勾。";
            if(s.finalArc&ArchiveConsent)
                popup(docket.title,std::move(record),L"回到招领柜",[this]{archiveLobby();},
                      L"透光看纸背",[this]{archiveFold128();});
            else popup(docket.title,std::move(record),L"回到招领柜",[this]{archiveLobby();},L"离开候船厅");
        });
    }
    void beginTidePreview(){
        start(true);choose();
        s.at=locate(tideStops()[0])+V{0,0,-2.15f};s.at.y=surface(s.at.x,s.at.z);
        remember();
    }
    bool read(Save& v) const{
        if(savePath.empty())return false;
        std::ifstream file(savePath);
        if(!readSaveHeader(file))return false;
        v.playSeconds=0;v.partialPlayTime=true;
        v.shipDeck=ShipDeck::Lower;
        v.shipWindowSeen=v.shipWalkedAshore=false;
        v.stowedRelics=0;
        v.bridgeIntroPending=v.beaconIntroPending=false;
        v.rescueAmbushCleared=false;v.dawnFilmPending=DawnFilmNone;v.dawnShutdownPoint={};
        v.archiveFilmPending=ArchiveFilmNone;v.archiveFilmFinish={};
        bool hasShipPassage=false;
        if(!(file>>v.chapter>>v.at.x>>v.at.z>>v.crew>>v.echo>>v.archive>>v.relic>>v.ending>>v.order>>v.reactor>>v.puzzle>>v.dead>>v.hp>>v.shield))return false;
        if(v.chapter<1||v.chapter>4||!std::isfinite(v.at.x)||!std::isfinite(v.at.z)||!std::isfinite(v.hp)||!std::isfinite(v.shield))return false;
        if(v.chapter==1&&!hull(v.at.x,v.at.z))return false;
        if(v.chapter==2&&!shorePosition(v,true))return false;
        if(v.chapter==3&&(v.at.x< -55||v.at.x>55||v.at.z< -40||v.at.z>103))return false;
        if(v.chapter==4&&(std::abs(v.at.x)>archiveWidth(v.at.z)-.18f||v.at.z< -30||v.at.z>94))return false;
        v.side=0;v.reply=v.bestTrial=v.bestArena=0;
        v.dawn=v.dawnArchive=0;v.dawnChoice=0;
        v.finalArc=v.finalRecords=0;v.finalChoice=0;
        v.tideFlags=0;v.tideTones=v.tideChoice=0;
        v.wellSeen=v.wellPower=false;v.wellMethod=v.wellChoice=0;
        v.wellPlaced={wellHome(0),wellHome(1)};
        v.relaySeen=v.relayPower=v.relayDone=0;
        v.rescueRoute=v.rescueStage=0;v.rescueCondition=100;v.rescuePaused=false;
        v.dispatchStage=DispatchAvailable;v.dispatchChoice=0;
        v.harborMarks=0;v.harborBerth=0;v.harborAccepted=v.harborWatch=v.harborArrived=false;
        v.riftFlags=0;v.riftChoice=v.bestRift=0;
        v.witnessFlags=0;v.witnessChoice=0;
        v.recallOpened=false;v.recallGrid=RecallInitial;v.recallChoice=0;
        v.recallAboard=false;v.lookoutSavedThisVisit=false;
        std::string extension;
        if(file>>extension&&extension=="EchoRoutes1"){
            if(!(file>>v.side>>v.reply>>v.bestTrial))return false;
            if(file>>v.bestArena>>extension&&extension=="Eleventh1"){
                if(!(file>>v.dawn>>v.dawnArchive>>v.dawnChoice))return false;
                v.dawn&=(DawnOverload<<1)-1;
                if((v.dawn&(DawnFight|DawnPhase|DawnPrisms))!=(DawnFight|DawnPhase|DawnPrisms))v.dawn&=~DawnOverload;
                v.dawnArchive&=7;v.dawnChoice=std::clamp(v.dawnChoice,0,2);
                if(file>>extension&&extension=="LastDay1"){
                    if(!(file>>v.finalArc>>v.finalRecords>>v.finalChoice))return false;
                    v.finalArc&=(ArchiveLettersSealed<<1)-1;v.finalRecords&=3;v.finalChoice=std::clamp(v.finalChoice,0,2);
                    if(!v.finalChoice)v.finalArc&=~ArchiveEpilogueSeen;
                    if((v.finalArc&(ArchiveEpilogueSeen|ArchiveLettersTaken))!=(ArchiveEpilogueSeen|ArchiveLettersTaken))
                        v.finalArc&=~ArchiveLettersMask;
                    else if((v.finalArc&ArchiveBothReplies)!=ArchiveBothReplies)v.finalArc&=~ArchiveLettersSealed;
                    if(file>>extension&&extension=="TideRoutes1"){
                        if(!(file>>v.tideFlags>>v.tideTones>>v.tideChoice))return false;
                        v.tideFlags&=TideOpened|TideDelivered|TideReceiver|TideAirborne;
                        v.tideTones=std::clamp(v.tideTones,0,3);
                        v.tideChoice=std::clamp(v.tideChoice,0,2);
                        if(file>>extension&&extension=="EchoWell1"){
                            if(!(file>>v.wellSeen>>v.wellPower>>v.wellMethod>>v.wellChoice))return false;
                            v.wellMethod=std::clamp(v.wellMethod,0,2);v.wellChoice=std::clamp(v.wellChoice,0,2);
                            for(auto& core:v.wellPlaced){
                                if(!(file>>core.x>>core.z)||!wellArea(core))return false;
                                core.y=surface(core.x,core.z);
                            }
                            if(file>>extension&&extension=="RegionalRelay1"){
                                if(!(file>>v.relaySeen>>v.relayPower>>v.relayDone))return false;
                                v.relaySeen&=3;v.relayPower&=3;v.relayDone&=7;
                                if(file>>extension&&extension=="BlueWindowRescue1"){
                                    if(!(file>>v.rescueRoute>>v.rescueStage>>v.rescueCondition>>v.rescuePaused))return false;
                                    if(v.rescueRoute<0||v.rescueRoute>2||v.rescueStage<0||v.rescueStage>4||
                                        ((v.rescueStage==0)!=(v.rescueRoute==0)))return false;
                                    v.rescueCondition=std::clamp(v.rescueCondition,0,100);
                                    if(file>>extension&&extension=="LateDispatch1"){
                                        if(!(file>>v.dispatchStage>>v.dispatchChoice))return false;
                                        if(v.dispatchStage<DispatchAvailable||v.dispatchStage>DispatchComplete||
                                            v.dispatchChoice<0||v.dispatchChoice>2||
                                            ((v.dispatchStage==DispatchComplete)!=(v.dispatchChoice!=0))||
                                            (v.dispatchStage>DispatchAvailable&&v.rescueStage!=4))return false;
                                        if(file>>extension&&extension=="FarHarbor1"){
                                            if(!(file>>v.harborAccepted>>v.harborWatch>>v.harborMarks>>v.harborBerth>>v.harborArrived))return false;
                                            if(v.harborBerth<0||v.harborBerth>2||(v.harborMarks&~HarborAll)||
                                                (v.harborAccepted&&!v.dispatchChoice)||
                                                ((v.harborWatch||v.harborMarks||v.harborBerth)&&!v.harborAccepted)||
                                                (v.harborBerth&&v.harborMarks!=HarborAll)||
                                                (v.harborArrived&&!v.harborBerth)||
                                                ((v.harborMarks&HarborWatchClear)&&!v.harborWatch))return false;
                                            if(file>>extension&&extension=="GlassRift1"){
                                                if(!(file>>v.riftFlags>>v.riftChoice>>v.bestRift))return false;
                                                if((v.riftFlags&~uint32_t(RiftOpen|RiftSamples|RiftFight|RiftCleared))||
                                                    (v.riftFlags&&!(v.riftFlags&RiftOpen))||
                                                    ((v.riftFlags&RiftFight)&&(v.riftFlags&RiftSamples)!=RiftSamples)||
                                                    ((v.riftFlags&RiftCleared)&&!(v.riftFlags&RiftFight))||
                                                    v.riftChoice<0||v.riftChoice>2||(v.riftChoice&&!(v.riftFlags&RiftCleared))||
                                                    v.bestRift<0||v.bestRift>600000||(v.bestRift&&!v.riftChoice))return false;
                                                if(file>>extension&&extension=="WitnessHall1"){
                                                    if(!(file>>v.witnessFlags>>v.witnessChoice))return false;
                                                    if((v.witnessFlags&~uint32_t(WitnessOpen|WitnessBoth))||
                                                        (v.witnessFlags&&!(v.witnessFlags&WitnessOpen))||
                                                        ((v.witnessFlags&WitnessWest)&&!bit(v.finalRecords,0))||
                                                        ((v.witnessFlags&WitnessEast)&&!bit(v.finalRecords,1))||
                                                        v.witnessChoice<0||v.witnessChoice>2||
                                                        (v.witnessChoice&&(v.witnessFlags&WitnessBoth)!=WitnessBoth))return false;
                                                    if(file>>extension&&extension=="ReturnVoyage1"){
                                                        if(!(file>>v.recallOpened>>v.recallGrid[0]>>v.recallGrid[1]>>v.recallGrid[2]>>v.recallChoice))return false;
                                                        if(std::any_of(v.recallGrid.begin(),v.recallGrid.end(),[](int cell){return cell<0||cell>RecallCapacity;})||
                                                            v.recallGrid[0]+v.recallGrid[1]+v.recallGrid[2]!=6||v.recallChoice<0||v.recallChoice>2||
                                                            (v.recallOpened&&(!v.ending||!bit(v.archive,3)))||
                                                            (!v.recallOpened&&(v.recallChoice||v.recallGrid!=RecallInitial))||
                                                            (v.recallChoice&&v.recallGrid!=RecallTarget))return false;
                                                        // Old in-ship saves had only one interpretation. An explicit tail overrides it.
                                                        v.recallAboard=v.chapter==1&&v.recallOpened;
                                                        if(file>>extension&&extension=="PlayTime1"){
                                                            if(!(file>>v.playSeconds>>v.partialPlayTime)||
                                                                !std::isfinite(v.playSeconds)||v.playSeconds<0||v.playSeconds>1.e9)return false;
                                                            if(file>>extension&&extension=="ShipDeck1"){
                                                                int deck=0;
                                                                if(!(file>>deck)||deck<0||deck>int(ShipDeck::Lookout))return false;
                                                                v.shipDeck=static_cast<ShipDeck>(deck);
                                                                v.lookoutSavedThisVisit=v.shipDeck==ShipDeck::Lookout;
                                                                if(v.chapter!=1&&v.shipDeck!=ShipDeck::Lower)return false;
                                                                if(!validShipDeckPosition(v.shipDeck,v.at.x,v.at.z))return false;
                                                                if(file>>extension&&extension=="ShipPassage1"){
                                                                    if(!(file>>v.shipWindowSeen>>v.shipWalkedAshore))return false;
                                                                    hasShipPassage=true;
                                                                    // The optional kit block may or may not precede the pending marker.
                                                                    bool hasTail=bool(file>>extension);
                                                                    if(hasTail&&extension=="FieldKit1"){
                                                                        unsigned kitBits=0;
                                                                        if(!(file>>kitBits)||kitBits>3u||(kitBits&~unsigned(v.relic)))return false;
                                                                        v.stowedRelics=kitBits;
                                                                        hasTail=bool(file>>extension);
                                                                    }
                                                                    if(hasTail&&extension=="RescueClear1"){
                                                                        std::string cleared;
                                                                        if(!(file>>cleared)||cleared!="1")return false;
                                                                        v.rescueAmbushCleared=v.rescueStage==3&&
                                                                            (v.rescueRoute==1||v.rescueRoute==2);
                                                                        hasTail=bool(file>>extension);
                                                                    }
                                                                    if(hasTail&&extension=="LookoutVisit1"){
                                                                        std::string savedVisit;
                                                                        if(v.chapter!=1||!(file>>savedVisit)||savedVisit!="1")return false;
                                                                        v.lookoutSavedThisVisit=true;
                                                                        hasTail=bool(file>>extension);
                                                                    }
                                                                    if(hasTail&&extension=="RecallDeck1"){
                                                                        std::string active;
                                                                        if(v.chapter!=1||!v.recallOpened||!(file>>active)||
                                                                           (active!="0"&&active!="1"))return false;
                                                                        v.recallAboard=active=="1";
                                                                        hasTail=bool(file>>extension);
                                                                    }
                                                                    if(hasTail&&extension=="BridgeIntro1"){
                                                                        std::string pendingValue;
                                                                        if(!(file>>pendingValue)||pendingValue!="1")return false;
                                                                        v.bridgeIntroPending=v.chapter==1&&v.order==1&&v.reactor&&!v.recallOpened&&
                                                                            !bit(v.dead,BridgeGuardId);
                                                                    }else if(hasTail&&extension=="BeaconIntro1"){
                                                                        std::string pendingValue;
                                                                        if(!(file>>pendingValue)||pendingValue!="1")return false;
                                                                        v.beaconIntroPending=v.chapter==2&&(v.ending==1||v.ending==2)&&
                                                                            countBits(unsigned(v.echo)&15u)>=3;
                                                                    }else if(hasTail&&extension=="DawnFilm1"){
                                                                        if(!(file>>v.dawnFilmPending)||v.dawnFilmPending<DawnFilmWest||
                                                                           v.dawnFilmPending>DawnFilmResult)return false;
                                                                        if(v.dawnFilmPending==DawnFilmStop){
                                                                            float x=0,z=0;
                                                                            if(!(file>>x>>z)||!std::isfinite(x)||!std::isfinite(z)||
                                                                               std::abs(x)>55.f||z< -40.f||z>103.f)return false;
                                                                            v.dawnShutdownPoint={x,floorAt(3,x,z),z};
                                                                        }
                                                                        if(!validDawnFilm(v))v.dawnFilmPending=DawnFilmNone;
                                                                    }else if(hasTail&&extension=="ArchiveFilm1"){
                                                                        readArchiveFilm(file,v);
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            v.side=normalizeShoreRadio(v.side&(WorkshopRead|VaultOpened|VaultRead|BridgeSignalRead|ShoreRadioMask|ShipOrderMask));
            v.side=normalizeShipOrder(v.side);
            v.reply=std::clamp(v.reply,0,2);
            v.bestTrial=std::clamp(v.bestTrial,0,int(CourseLimit*1000));
            v.bestArena=std::clamp(v.bestArena,0,600000);
        }
        if(v.chapter==2&&!shorePosition(v,v.dispatchChoice!=0))return false;
        if(v.recallAboard)v.lookoutSavedThisVisit=false;
        if(!hasShipPassage){
            v.shipWindowSeen=v.recallOpened||v.chapter>=2;
            v.shipWalkedAshore=v.recallOpened||v.chapter>=3||(v.chapter==2&&v.at.z>=GangwayShoreZ);
        }
        v.hp=std::clamp(v.hp,1.f,100.f);v.shield=std::clamp(v.shield,0.f,100.f);return true;
    }
    bool resume(){
        Save data;if(!read(data))return false;
        preview=false;s=data;checkpoint=s;saveFailed=retryable105=false;rebuild();return true;
    }
    static constexpr float AftReach101=2.6f;
    bool separatedAftPatrol101(const Enemy& foe) const{
        return s.chapter==1&&s.shipDeck==ShipDeck::Lookout&&s.at.y==ShipLookoutHeight&&grounded&&
               (foe.id==0||foe.id==1)&&!foe.simulated&&!foe.boss&&foe.charge<=0.f&&
               std::isfinite(foe.at.y)&&std::abs(foe.at.y)<=.01f&&s.at.y-foe.at.y>=AftReach101;
    }
    void remember(){rememberAt(s.at);}
private:
    void rememberAt(V position){
        checkpoint=s;
        checkpoint.at=position;
        engineClearPending=false;
        if(!preview)writeCheckpoint(checkpoint);
    }
    bool campaignBridgeDeck() const{
        return !preview&&s.chapter==1&&!aboardRecall()&&s.shipDeck==ShipDeck::Lower;
    }
    void rememberBridgeMilestone(){
        if(!campaignBridgeDeck()){remember();return;}
        if(!std::isfinite(s.hp)||s.hp<=0.f||!std::isfinite(s.shield))return;
        // A reload recreates surviving guards at their posts, not their current
        // positions. While any remain, use the clear centre lane beyond the
        // bulkhead and before the proxy's approach line (z=21.5).
        const bool deckClear=bit(s.dead,5)&&bit(s.dead,6)&&bit(s.dead,BridgeGuardId);
        const bool safeHere=deckClear&&grounded&&dash<=0.f&&s.at.y==playerFloor()&&
            s.at.z>17.8f&&s.at.z<FlightForeHatchZ-ShipWalkerRadius&&
            hull(s.at.x,s.at.z)&&walk(s.at.x,s.at.z);
        rememberAt(safeHere?s.at:V{0.f,0.f,20.5f});
    }
    // Only a live kill queues this checkpoint. Loading a cleared save or
    // restoring after defeat must never generate another write.
    bool engineClearPending=false;
    bool engineGuardStage() const{
        return !preview&&s.chapter==1&&!aboardRecall()&&!s.reactor&&!s.order&&
            s.shipDeck==ShipDeck::Lower&&!drill.active&&!arena.active&&!trial.active;
    }
    void checkpointClearedEngineRoom(){
        if(!engineClearPending||!engineGuardStage()||(s.dead&28u)!=28u)return;
        if(!talk.title.empty()||!std::isfinite(s.hp)||s.hp<=0.f||!std::isfinite(s.shield)||
           !grounded||dash>0.f||vy!=0.f||gliding||climbing||swimming)return;
        const V at=s.at;
        if(!std::isfinite(at.x)||!std::isfinite(at.z)||at.z< -5.05f||at.z>=16.1f||
           at.y!=playerFloor()||!hull(at.x,at.z)||!walk(at.x,at.z)||
           lowerShipRampBlocked(at.x,at.z)||reactorPenetration(at.x,at.z)>0.f)return;
        // The aft pair may still be winding up. Even a waiting sentry must
        // finish its last attack before the current position is safe to save.
        if(bridge.echoTimer>0.f)return;
        for(const auto& enemy:enemies)
            if(enemy.hp>0.f&&(enemy.charge>0.f||
               (!watchSentryWaiting(enemy)&&!shipGuardBehindDoor(enemy))))return;
        remember();
    }
    void checkpointReturnLookout(const Input& in){
        if(!returnLookout125()||s.lookoutSavedThisVisit||!talk.title.empty()||
           s.bridgeIntroPending||bridgeReplayRequested||shipRevealRequested||drill.active||arena.active||trial.active)return;
        if(!grounded||vy!=0.f||gliding||climbing||swimming||dash>0.f||s.at.y!=ShipLookoutHeight||
           !ShipLookout.contains(s.at.x,s.at.z,ShipWalkerRadius)||!hull(s.at.x,s.at.z)||!walk(s.at.x,s.at.z))return;
        if(!std::isfinite(s.hp)||s.hp<=0.f||!std::isfinite(s.shield)||time-lastHurt<5.f||
           in.attack||in.parry||in.pulse||in.spell||in.interact||guard>0.f||pose>0.f||spellPose>0.f||
           trace.state!=TraceState::Idle||bridge.echoTimer>0.f)return;
        for(const auto& foe:enemies)
            if(foe.hp>0.f&&(foe.charge>0.f||
               (horizontal(foe.at,s.at)<15.f&&!separatedAftPatrol101(foe))))return;
        s.lookoutSavedThisVisit=true;
        remember();
    }
    bool writeCheckpoint(const Save& kitData){
        if(preview)return false;
        saveFailed=!storeCheckpoint(kitData);
        retryable105=saveFailed&&(&kitData==&checkpoint||retryable105);
        return !saveFailed;
    }
    bool storeCheckpoint(const Save& kitData){
        if(checkpointObserver95)checkpointObserver95->boundary(0,saveRevision);
        writeIssue120=ERROR_SUCCESS;
        if(savePath.empty()||!preserveLegacySave(savePath))return false;
        std::error_code error;
        if(!savePath.parent_path().empty()){
            std::filesystem::create_directories(savePath.parent_path(),error);
            if(error){writeIssue120=static_cast<DWORD>(error.value());return false;}
        }
        auto temp=savePath;temp+=L".tmp";
        if(checkpointObserver95)checkpointObserver95->boundary(1,saveRevision);
        std::ofstream file(temp);
        if(checkpointObserver95)checkpointObserver95->boundary(2,saveRevision);
        file<<SaveTag<<" "<<SaveVersion<<" "<<kitData.chapter<<" "<<kitData.at.x<<" "<<kitData.at.z<<" "<<kitData.crew<<" "<<kitData.echo<<" "<<kitData.archive<<" "
            <<kitData.relic<<" "<<kitData.ending<<" "<<kitData.order<<" "<<kitData.reactor<<" "<<kitData.puzzle<<" "<<kitData.dead<<" "<<kitData.hp<<" "<<kitData.shield
            <<" EchoRoutes1 "<<kitData.side<<" "<<kitData.reply<<" "<<kitData.bestTrial<<" "<<kitData.bestArena
            <<" Eleventh1 "<<kitData.dawn<<" "<<kitData.dawnArchive<<" "<<kitData.dawnChoice
            <<" LastDay1 "<<kitData.finalArc<<" "<<kitData.finalRecords<<" "<<kitData.finalChoice
            <<" TideRoutes1 "<<kitData.tideFlags<<" "<<kitData.tideTones<<" "<<kitData.tideChoice
            <<" EchoWell1 "<<kitData.wellSeen<<" "<<kitData.wellPower<<" "<<kitData.wellMethod<<" "<<kitData.wellChoice;
        for(const V core:kitData.wellPlaced)file<<" "<<core.x<<" "<<core.z;
        file<<" RegionalRelay1 "<<kitData.relaySeen<<" "<<kitData.relayPower<<" "<<kitData.relayDone;
        file<<" BlueWindowRescue1 "<<kitData.rescueRoute<<" "<<kitData.rescueStage<<" "<<kitData.rescueCondition<<" "<<kitData.rescuePaused;
        file<<" LateDispatch1 "<<kitData.dispatchStage<<" "<<kitData.dispatchChoice;
        file<<" FarHarbor1 "<<kitData.harborAccepted<<" "<<kitData.harborWatch<<" "<<kitData.harborMarks<<" "<<kitData.harborBerth<<" "<<kitData.harborArrived;
        file<<" GlassRift1 "<<kitData.riftFlags<<" "<<kitData.riftChoice<<" "<<kitData.bestRift;
        file<<" WitnessHall1 "<<kitData.witnessFlags<<" "<<kitData.witnessChoice;
        file<<" ReturnVoyage1 "<<kitData.recallOpened<<" "<<kitData.recallGrid[0]<<" "<<kitData.recallGrid[1]<<" "<<kitData.recallGrid[2]<<" "<<kitData.recallChoice;
        file<<" PlayTime1 "<<kitData.playSeconds<<" "<<kitData.partialPlayTime
            <<" ShipDeck1 "<<int(kitData.chapter==1?kitData.shipDeck:ShipDeck::Lower)
            <<" ShipPassage1 "<<kitData.shipWindowSeen<<" "<<kitData.shipWalkedAshore;
        const unsigned kitStored=kitData.stowedRelics&unsigned(kitData.relic)&3u;
        if(kitStored)file<<" FieldKit1 "<<kitStored;
        if(kitData.rescueAmbushCleared&&kitData.rescueStage==3&&(kitData.rescueRoute==1||kitData.rescueRoute==2))
            file<<" RescueClear1 1";
        if(kitData.chapter==1&&kitData.lookoutSavedThisVisit&&!kitData.recallAboard)file<<" LookoutVisit1 1";
        // Write both values. Omission on a post-buoy walk-in would look like a legacy buoy save.
        if(kitData.chapter==1&&kitData.recallOpened)file<<" RecallDeck1 "<<int(kitData.recallAboard);
        if(kitData.bridgeIntroPending)file<<" BridgeIntro1 1";
        else if(kitData.beaconIntroPending)file<<" BeaconIntro1 1";
        else if(validDawnFilm(kitData)){
            file<<" DawnFilm1 "<<kitData.dawnFilmPending;
            if(kitData.dawnFilmPending==DawnFilmStop)file<<" "<<kitData.dawnShutdownPoint.x<<" "<<kitData.dawnShutdownPoint.z;
        }else if(validArchiveFilm(kitData)){
            file<<" ArchiveFilm1 "<<kitData.archiveFilmPending;
            if(kitData.archiveFilmPending==ArchiveFilmFinish){
                const auto& beat=kitData.archiveFilmFinish;
                file<<" "<<int(beat.source)<<" "<<beat.combo;
                file.precision(9);
                for(const V p:{beat.hero,beat.captain,beat.origin})file<<" "<<p.x<<" "<<p.y<<" "<<p.z;
            }
        }
        if(checkpointObserver95)checkpointObserver95->boundary(3,saveRevision);
        file.close();
        if(checkpointObserver95)checkpointObserver95->boundary(4,saveRevision);
        if(!file){
            // Do not infer an OS code from a failed stream. Probe free space
            // only on the error path, never on a normal autosave or render.
            ULARGE_INTEGER available120{};
            const auto folder120=savePath.parent_path();
            if(!folder120.empty()&&GetDiskFreeSpaceExW(folder120.c_str(),&available120,nullptr,nullptr)
               &&available120.QuadPart<4096ull)writeIssue120=ERROR_DISK_FULL;
            return false;
        }
        if(!MoveFileExW(temp.c_str(),savePath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            writeIssue120=GetLastError();return false;
        }
        if(checkpointObserver95)checkpointObserver95->boundary(5,saveRevision);
        hasSave=true;++saveRevision;return true;
    }
public:
    void completeObjective(const wchar_t* name){completedObjective=name;++objectiveRevision;}
    void finishBridgeIntro(){
        // The first viewing freezes simulation. Commit once on finish or explicit skip,
        // so an in-memory death restore also inherits the cleared marker.
        if(preview||!s.bridgeIntroPending)return;
        s.bridgeIntroPending=false;
        remember();
    }
    void finishBeaconIntro(){
        if(preview||!s.beaconIntroPending)return;
        s.beaconIntroPending=false;
        remember();
    }
    void rememberDawnFilm(DawnFilmId film){
        s.dawnFilmPending=preview?DawnFilmNone:film;
        if(!validDawnFilm(s))s.dawnFilmPending=DawnFilmNone;
        s.dawnShutdownPoint=s.dawnFilmPending==DawnFilmStop?regulator.shutdownAt:V{};
        remember();
    }
    void finishDawnFilm(){
        if(preview||!s.dawnFilmPending||s.dawnFilmPending!=checkpoint.dawnFilmPending)return;
        // Keep the saved event's exact position and health if gameplay moved within its final tick.
        s.dawnFilmPending=checkpoint.dawnFilmPending=DawnFilmNone;
        s.dawnShutdownPoint=checkpoint.dawnShutdownPoint=V{};
        writeCheckpoint(checkpoint);
    }
    void rememberArchiveFilm(ArchiveFilmId film){
        s.archiveFilmPending=preview?ArchiveFilmNone:film;
        s.archiveFilmFinish=s.archiveFilmPending==ArchiveFilmFinish?archiveFinish:ArchiveFinish{};
        if(!validArchiveFilm(s)){s.archiveFilmPending=ArchiveFilmNone;s.archiveFilmFinish={};}
        remember();
    }
    void finishArchiveFilm(){
        if(preview||!s.archiveFilmPending||checkpoint.archiveFilmPending!=s.archiveFilmPending)return;
        s.archiveFilmPending=checkpoint.archiveFilmPending=ArchiveFilmNone;
        s.archiveFilmFinish=checkpoint.archiveFilmFinish=ArchiveFinish{};
        writeCheckpoint(checkpoint);
    }
    void finishShipWindow(){
        if(s.shipWindowSeen)return;
        s.shipWindowSeen=true;remember();
    }
    void message(const wchar_t* text){status=text;statusTimer=3.4f;}
    void popup(std::wstring title,std::wstring body,std::wstring first,std::function<void()> accept={},std::wstring second={},std::function<void()> alt={}){
        eastHandoff.active=false;eastHandoff.cue=0;eastHandoff.companion=0;
        talk={std::move(title),std::move(body),std::move(first),std::move(second),std::move(accept),std::move(alt)};
    }
    void choose(bool second=false){auto action=second?talk.alternate:talk.accept;talk={};if(action)action();}
    bool nearSurvey116()const{
        if(preview||s.chapter!=1||aboardRecall()||s.shipDeck!=ShipDeck::Lookout||!grounded||
           s.hp<=0.f||target||!talk.title.empty()||s.bridgeIntroPending||bridgeReplayRequested||
           shipRevealRequested||drill.active||arena.active||trial.active||dash>0.f||guard>0.f||
           pose>0.f||spellPose>0.f||trace.state!=TraceState::Idle||time-lastHurt<3.f||
           std::abs(s.at.y-ShipLookoutHeight)>.045f)return false;
        const float dx116=s.at.x-Survey116::x,dz116=s.at.z-Survey116::z;
        if(dx116*dx116+dz116*dz116>2.12f*2.12f)return false;
        for(const auto& enemy116:enemies)if(enemy116.hp>0.f&&enemy116.charge>0.f&&
            horizontal(enemy116.at,s.at)<13.f)return false;
        return true;
    }
    bool besideWindow119()const{
        return bit(s.crew,0)&&s.chapter==1&&!aboardRecall()&&s.shipDeck==ShipDeck::Lookout&&
            followerDeck[0]==ShipDeck::Lookout&&followers[0].z>=ShipRamp.fore+.36f&&
            std::abs(followers[0].y-ShipLookoutHeight)<.05f&&horizontal(s.at,followers[0])<5.3f;
    }
    const wchar_t* platePrompt119()const{
        if(!bit(s.crew,0))return L"查看旧水线铜尺";
        return besideWindow119()?L"旧水线 · 林照夜在身旁":L"旧水线 · 林照夜未到窗边";
    }
    void readPlate119(bool invite119){
        const bool pair119=invite119&&besideWindow119();
        const wchar_t* line119=s.shipWalkedAshore?
            (pair119?L"林照夜摸了摸那道磨得最亮的边角。「这回算我们最后一个。给岸上的人留盏灯吧。」":
            L"靴底的盐落进刻痕里。你这才发现，船尾那个小人是朝着岸上画的。"):
            (pair119?L"林照夜把手贴到玻璃上。「那我站这儿。你走到岸上，回头就能看见我。」":
            L"你把掌心贴上玻璃。片刻之后，船尾多了一扇会发亮的小窗。");
        popup(pair119?Survey116::together119:Survey116::reply,
            std::wstring(L"「最后一个人上船，再收梯。」\n")+line119,L"把铜尺放回去");
    }
    void measureSurvey116(){
        popup(Survey116::measure,L"三个针脚一齐走。新铜线泛着光，旧刻痕里还留着一线盐。要把针脚压在哪一边？",
            L"对准上面的亮线",[this]{
                popup(Survey116::miss,L"铜尺撞在铆钉帽上，弹了回来。钉帽下方，各有一个被磨圆的小孔。",
                    L"松开，再试一次",[this]{measureSurvey116();},L"先收起铜尺");
            },L"对准下面的盐痕",[this]{
                const wchar_t* engraving119=L"三个针脚先后落稳。半条刻痕和窗上的倒影拼成了一条小船。船尾刻着一行小字。";
                if(besideWindow119()){
                    popup(Survey116::seat,engraving119,L"和林照夜一起读",[this]{readPlate119(true);},
                          L"自己默读",[this]{readPlate119(false);});
                }else popup(Survey116::seat,engraving119,L"凑近读船尾",[this]{readPlate119(false);},
                           bit(s.crew,0)?L"收起铜尺，等她上来":L"收好铜尺");
            });
    }
    void openSurvey116(){
        popup(Survey116::inspect,L"瞭望窗下，两道水线一高一低。铜尺卡在中间，三枚铆钉的下沿都积了一点白盐。",
            L"试着校准铜尺",[this]{measureSurvey116();},L"离开窗边");
    }
    // The ordinary shore return and the buoy's auxiliary visit are different.
    // Use the current walkable upper-deck footprint and the existing visit bit;
    // this remains valid for a title snapshot without a live movement tick.
    bool returnLookout125() const{
        return !preview&&s.chapter==1&&s.shipDeck==ShipDeck::Lookout&&s.shipWalkedAshore&&
            s.reactor&&gangwayPermitted(s)&&!aboardRecall()&&validShipDeckPosition(s.shipDeck,s.at.x,s.at.z);
    }
    bool returnLookoutSaved125() const{
        return returnLookout125()&&s.lookoutSavedThisVisit&&!saveFailed;
    }
    int part() const{
        if(aboardRecall())return 3;
        if(s.chapter==4)return bit(s.dead,CaptainId)?3:(s.finalArc&ArchiveMasts)==ArchiveMasts?2:s.finalArc&ArchiveConsent?1:0;
        if(s.chapter==1)return s.order?3:s.reactor?2:bit(s.crew,0)?1:0;
        if(s.chapter==3)return !(s.dawn&DawnWardOpen)?0:(s.dawn&DawnBothPumps)!=DawnBothPumps?1:!(s.dawn&DawnLinked)?2:3;
        return s.ending?3:countBits(s.echo)>=3?2:s.echo?1:0;
    }
    const wchar_t* partName() const{
        if(returnLookout125())return L"返舰 · 上层瞭望台";
        return chapterParts[s.chapter-1][part()];
    }
    std::wstring goal() const{
        if(returnLookout125()){
            if(returnLookoutSaved125())return L"已回舰 · 自由探索，可回访旧水线";
            if(saveFailed)return canRetryCheckpoint105()?L"瞭望台存档未写入 · 可在暂停菜单重试":
                L"已到瞭望台 · 存档尚未确认";
            return L"已到瞭望台 · 在安全处等待记录";
        }
        if(const Stop* delivery=archiveLettersRoute()){
            if(s.chapter==4){
                const auto pair122=s.finalArc&ArchiveBothReplies;
                return pair122==ArchiveBothReplies?L"回信 2 / 2 · 沿海廊到投信台合卷":
                    pair122==ArchiveWardReply?L"回信 1 / 2 · 回接驳口，去换班亭":
                    pair122==ArchiveWatchReply?L"回信 1 / 2 · 回接驳口，去蓝窗":
                    L"回信 0 / 2 · 海边接驳口可登船";
            }
            return L"两塔的回信 · 前往"+std::wstring(delivery->name);
        }
        if(archiveSeaExit122())return L"合卷后可沿海廊回接驳口，也可继续探索";
        if(const Stop* evidence=shipOrderRoute())return L"钟响以前 · 前往"+std::wstring(evidence->name);
        if(s.chapter==1){
            if(aboardRecall())return s.recallChoice?L"返岸舷门 · 回到盐海":recallAligned()?L"到舰桥找回开航原声":
                L"调节舱内分流器，恢复出航录音";
            if(!s.reactor&&!bit(s.crew,0)&&s.at.z<ShipServicePassage.fore)
                return L"找林照夜，或沿右舷检修道去机舱";
            if(!s.reactor)return L"击败机舱守卫，重启反应堆";
            if(!s.order)return L"读取舰桥右侧的黑匣子";
            if(!bit(s.dead,7))return L"击败纪绯羽的舰桥代理";
            return L"穿过舰首栈桥，前往盐海";
        }
        if(s.chapter==4){
            if(s.finalChoice)return L"主线完成 · 尾声与自由探索";
            if(!(s.finalArc&ArchiveConsent))return L"前往空白候船厅领取旧信封";
            if(!(s.finalArc&ArchiveMasts))return L"提交两塔证词，解封控制环";
            if(!(s.finalArc&ArchiveWest))return L"缺西塔证词 · 控制环仍封锁";
            if(!(s.finalArc&ArchiveEast))return L"缺东塔证词 · 控制环仍封锁";
            if(bit(s.dead,CaptainId))return L"回到控制环，决定钥匙去处";
            if(captainShielded())return L"金色提示时按 K · 完美格挡";
            return s.finalArc&ArchiveDuel?L"击败纪绯羽":L"沿光缆前往控制环";
        }
        if(s.chapter==3){
            if(rescue.active){
                if(s.rescueStage==2)return L"接通转运舱前方的检修闸";
                if(s.rescueStage==3)return s.rescueAmbushCleared?L"护送转运舱到北岸":L"保护转运舱 · 击退伏击";
                return L"跟随转运舱前往检修闸";
            }
            if(s.dawnChoice)return s.finalChoice?L"已完成主线 · 可返回各地":L"乘零号升降梯前往终章";
            if(!(s.dawn&DawnWardOpen))return L"在蓝窗医院找到值班员";
            if(westCharge>0)return L"赶到分接柱 · 按 F 锁定";
            if((s.dawn&DawnEastAligned)&&!(s.dawn&DawnEast))return L"东闸已合 · 回双闸按 E 开阀";
            if(!(s.dawn&DawnBothPumps))return L"两渠都要供电 · 先走哪边都行";
            if(!(s.dawn&DawnWest))return L"东渠已通 · 到西渠泵站预充";
            if(!(s.dawn&DawnEast))return L"西渠已通 · 去东渠同步双闸";
            if(!(s.dawn&DawnLinked))return L"清理旧天轨，接通电缆";
            if(!(s.dawn&DawnFight))return L"前往折光塔";
            if(!bit(s.dead,RegulatorId)){
                if(regulatorShielded()){
                    if(s.dawn&DawnPrismLeft)return L"还剩右棱镜 · 靠近按 F";
                    if(s.dawn&DawnPrismRight)return L"还剩左棱镜 · 靠近按 F";
                    return L"用 F 点亮两座棱镜";
                }
                if(s.dawn&DawnOverload)return L"避开扫描和延迟回扫";
                return L"击败折光检制器";
            }
            return L"回折光塔基按 E 分配供电";
        }
        if(s.ending)return !bit(s.archive,3)?L"接听南岸电台":bit(s.archive,2)?L"前往第十一舰渡口":L"接收晨昏带频率";
        if(countBits(s.echo)>=3)return L"返回潮汐信标";
        return L"自由探索 · 残响 "+std::to_wstring(countBits(s.echo))+L" / 3";
    }
    bool visible(const Stop& p) const{
        if(p.kind==Kind::ShipOrder)return shipOrderVisible(p);
        if(p.kind==Kind::DawnBreaker)return s.chapter==3&&(s.dawn&DawnWardOpen)!=0;
        if(p.kind==Kind::ShoreRadio)return s.chapter==2&&(p.index==0||
            (p.index==3?(s.side&ShoreRadioTones)==ShoreRadioTones:(s.side&ShoreRadioStarted)!=0));
        if(p.kind==Kind::RecallGate)return p.index?aboardRecall():s.chapter==2&&recallAvailable();
        if(p.kind==Kind::RecallPanel||p.kind==Kind::RecallBridge)return aboardRecall();
        if(p.kind==Kind::RiftGround||p.kind==Kind::RiftRidge)return (s.riftFlags&RiftOpen)!=0;
        if(p.kind==Kind::RiftArena)return (s.riftFlags&RiftSamples)==RiftSamples;
        if(p.kind==Kind::WitnessSource)return (s.witnessFlags&WitnessOpen)!=0;
        if(p.kind==Kind::HarborSignal)return s.dispatchChoice!=0;
        if(p.kind==Kind::HarborLamp||p.kind==Kind::HarborWatch)return s.harborAccepted;
        if(p.kind==Kind::HarborDock)return s.harborBerth==p.index;
        if(p.kind==Kind::DispatchDesk)return p.index?s.dispatchStage>=DispatchReply:s.rescueStage==4;
        if(p.kind==Kind::DispatchArena)return s.dispatchStage>=DispatchChallenge;
        if(p.kind==Kind::RescueLanding)return s.rescueStage==4;
        if(p.kind==Kind::RelayOutput)return bit(s.relaySeen,p.index?1:0);
        if(p.kind==Kind::WellSource||p.kind==Kind::WellGate)return s.wellSeen;
        if(p.kind>=Kind::TideEscort&&p.kind<=Kind::TideDock){
            if(p.kind==Kind::TideDock)return (s.tideFlags&TideDelivered)!=0;
            if(p.kind==Kind::TideRelay)return (s.tideFlags&TideReceiver)!=0;
            return (s.tideFlags&TideOpened)!=0;
        }
        if(p.kind==Kind::ArchiveLift&&p.index==0)return s.dawnChoice!=0;
        if(p.kind==Kind::ArchiveEpilogue)return s.finalChoice!=0;
        if(p.kind==Kind::ReturnBoat)return returnBoatAvailable()&&s.chapter==3+p.index;
        if(p.kind==Kind::ReturnLetters)return returnBoatAvailable()&&
            (p.index==0?s.chapter==4:s.chapter==3&&(s.finalArc&ArchiveLettersTaken));
        if(p.kind==Kind::Crew)return !bit(s.crew,p.index);
        if(p.kind==Kind::Reply)return (s.side&VaultRead)!=0;
        if(p.kind==Kind::DawnFerry&&p.index==0)return s.ending&&bit(s.archive,2);
        return !(s.chapter==2&&p.kind==Kind::Archive&&p.index==3&&!s.ending);
    }
    bool visited(const Stop& p) const{
        if(p.kind==Kind::ShipOrder)return (s.side&shipOrderFlags(p.index))!=0;
        if(p.kind==Kind::ShoreRadio)return (s.side&(p.index==0?ShoreRadioStarted:
            p.index==3?ShoreRadioResult:shoreRadioTone(p.index-1)))!=0;
        if(p.kind==Kind::RecallGate)return s.recallOpened;
        if(p.kind==Kind::RecallPanel)return recallAligned();
        if(p.kind==Kind::RecallBridge)return s.recallChoice!=0;
        if(p.kind==Kind::RiftStation)return s.riftChoice!=0;
        if(p.kind==Kind::RiftGround)return (s.riftFlags&RiftGround)!=0;
        if(p.kind==Kind::RiftRidge)return (s.riftFlags&RiftRidge)!=0;
        if(p.kind==Kind::RiftArena)return (s.riftFlags&RiftCleared)!=0;
        if(p.kind==Kind::WitnessHall)return s.witnessChoice!=0;
        if(p.kind==Kind::WitnessSource)return (s.witnessFlags&witnessDelivery(p.index))!=0;
        if(p.kind==Kind::HarborSignal)return s.harborAccepted;
        if(p.kind==Kind::HarborLamp)return (s.harborMarks&HarborLampLit)!=0;
        if(p.kind==Kind::HarborWatch)return (s.harborMarks&HarborWatchClear)!=0;
        if(p.kind==Kind::HarborDock)return s.harborArrived&&s.harborBerth==p.index;
        if(p.kind==Kind::DispatchDesk)return p.index?s.dispatchStage==DispatchComplete:s.dispatchStage>DispatchAvailable;
        if(p.kind==Kind::DispatchArena)return s.dispatchStage>=DispatchReply;
        if(p.kind==Kind::RescueDesk||p.kind==Kind::RescueLanding)return s.rescueStage==4;
        if(p.kind==Kind::RelayTerminal)return bit(s.relaySeen,p.index);
        if(p.kind==Kind::RelayOutput)return bit(s.relayDone,p.index);
        if(p.kind==Kind::WellConsole)return s.wellSeen;
        if(p.kind==Kind::WellSource)return s.wellPower;
        if(p.kind==Kind::WellGate)return s.wellChoice!=0;
        if(p.kind==Kind::TideHub)return (s.tideFlags&TideOpened)!=0;
        if(p.kind==Kind::TideEscort||p.kind==Kind::TideDock)return (s.tideFlags&TideDelivered)!=0;
        if(p.kind==Kind::TideReceiver)return s.tideTones==3;
        if(p.kind==Kind::TideFlight)return (s.tideFlags&TideAirborne)!=0;
        if(p.kind==Kind::TideRelay)return tideRelayDone(p.index);
        if(p.kind==Kind::ArchiveLobby)return s.finalArc&ArchiveConsent;
        if(p.kind==Kind::ArchiveMast)return s.finalArc&(p.index?ArchiveEast:ArchiveWest);
        if(p.kind==Kind::ArchiveCore||p.kind==Kind::ArchiveEpilogue)return s.finalChoice!=0;
        if(p.kind==Kind::ReturnLetters)return (s.finalArc&
            (p.index==0?ArchiveLettersSealed:p.index==1?ArchiveWardReply:ArchiveWatchReply))!=0;
        if(p.kind==Kind::ArchiveWitness)return bit(s.finalRecords,p.index);
        if(p.kind==Kind::Echo)return bit(s.echo,p.index);
        if(p.kind==Kind::Beacon)return s.ending!=0;
        if(p.kind==Kind::Ruin)return bit(s.relic,p.index);
        if(p.kind==Kind::Archive)return bit(s.archive,p.index);
        if(p.kind==Kind::Reactor)return s.reactor!=0;
        if(p.kind==Kind::Order)return s.order!=0;
        if(p.kind==Kind::Workshop)return (s.side&WorkshopRead)!=0;
        if(p.kind==Kind::Vault)return (s.side&VaultRead)!=0;
        if(p.kind==Kind::Reply)return s.reply!=0;
        if(p.kind==Kind::Course)return s.bestTrial>0;
        if(p.kind==Kind::Arena)return s.bestArena>0;
        if(p.kind==Kind::DawnWard)return (s.dawn&DawnWardOpen)!=0;
        if(p.kind==Kind::DawnPump)return (s.dawn&(p.index?DawnEast:DawnWest))!=0;
        if(p.kind==Kind::DawnBreaker)return (s.dawn&DawnWest)!=0;
        if(p.kind==Kind::DawnLink)return (s.dawn&DawnLinked)!=0;
        if(p.kind==Kind::DawnTower)return s.dawnChoice!=0;
        if(p.kind==Kind::DawnRecord)return bit(s.dawnArchive,p.index);
        return false;
    }
    bool canTrace() const{return s.chapter>=2||aboardRecall()||bit(s.crew,0);}
    template<size_t Count>
    CircuitGraph<Count> routeCircuit(const std::array<V,Count>& points,const std::array<bool,Count>& enabled,
                                     const std::array<bool,Count>& sink,float reach) const{
        CircuitGraph<Count> grid;grid.points=points;
        if(!enabled[0])return grid;
        grid.live[0]=true;
        for(size_t pass=1;pass<Count;pass++){
            bool grew=false;
            for(size_t a=0;a<Count;a++){
                if(!grid.live[a]||sink[a])continue;
                for(size_t b=1;b<Count;b++){
                    if(!enabled[b]||grid.live[b])continue;
                    const V from=points[a],to=points[b];
                    if(horizontal(from,to)>reach||std::abs(from.y-to.y)>3.4f||
                        !clearPath(from+V{0,.5f,0},to+V{0,.5f,0}))continue;
                    grid.from[b]=int(a);grid.live[b]=true;grew=true;
                }
            }
            if(!grew)break;
        }
        return grid;
    }
    WellGrid wellGrid(bool echoAllowed=true) const{
        const std::array<V,5> points{locate(wellStops()[1]),well.cores[0],well.cores[1],locate(wellStops()[2]),trace.at};
        const std::array<bool,5> enabled{s.wellPower,
            well.carried!=0&&length(well.speed[0])<.75f,well.carried!=1&&length(well.speed[1])<.75f,true,
            echoAllowed&&trace.state==TraceState::Playing&&wellArea(trace.at)};
        const auto solved=routeCircuit(points,enabled,std::array<bool,5>{false,false,false,true,false},WellReach);
        return {solved.points,solved.live,solved.from};
    }
    CircuitGraph<5> regionalGrid() const{
        const bool dawn=s.chapter==3;
        const int chapter=s.chapter;
        const std::array<V,5> points{relaySource(chapter),relayFixed(chapter),dawn?relayTrack(relay.phase):trace.at,
            locate(relayStops()[dawn?2:3]),locate(relayStops()[4])};
        const bool echo=trace.state==TraceState::Playing&&trace.at.x>=21.f&&trace.at.x<=28.f&&trace.at.z>=15.f&&trace.at.z<=27.f;
        const std::array<bool,5> enabled{bit(s.relayPower,dawn?0:1),true,dawn||echo,true,!dawn};
        return routeCircuit(points,enabled,std::array<bool,5>{false,false,false,true,true},RelayReach);
    }
    bool nearRegionalRelay(float range=22.f) const{
        return s.chapter>=3&&horizontal(s.at,locate(relayStops()[s.chapter-3]))<range;
    }
    bool rescueReady() const{return (s.dawn&DawnWardOpen)&&(s.relayDone&DawnRelayDone);}
    bool rescueGateNearby() const{
        return rescue.active&&s.rescueStage==2&&horizontal(s.at,rescueTerminal(s.rescueRoute))<RescueGateRange106&&
            std::abs(s.at.y-rescueTerminal(s.rescueRoute).y)<3.4f;
    }
    bool rescueEchoReady() const{
        const V tile=rescueEchoPlate();
        return trace.state==TraceState::Playing&&horizontal(trace.at,tile)<1.63f&&std::abs(trace.at.y-tile.y)<1.7f;
    }
    bool rescueClockReady() const{return rescue.clock>=RescueGoldIn106&&rescue.clock<RescueGoldOut106;}
    static bool isRescueRaider(const Enemy& e){return e.simulated&&e.id>=RescueRaiderFirst&&e.id<=RescueRaiderLast;}
    bool dispatchReady() const{
        const uint32_t record=s.rescueRoute==1?ArchiveRelayNorth:ArchiveRelaySouth;
        return s.rescueStage==4&&(s.relayDone&record)!=0;
    }
    bool dispatchShielded() const{return s.dispatchStage==DispatchFight&&dispatch.vent<=0;}
    bool dispatchEchoReady() const{
        return trace.state==TraceState::Playing&&onDispatchPad(trace.at,dispatchPad(1,0));
    }
    bool archiveMastActive(int branch) const{
        const int first=21+branch*2;
        return s.chapter==4&&(s.finalArc&ArchiveConsent)&&!(s.finalArc&(branch?ArchiveEast:ArchiveWest))&&
            bit(s.dead,first)&&bit(s.dead,first+1);
    }
    bool archiveMastReady(int branch) const{
        return branch?archiveMast.remaining(time)>0:archiveMast.echoSamples==2;
    }
    const Stop* archiveEchoInspect129() const{
        if(!grounded||!archiveMastActive(0)||archiveMastReady(0)||trace.state!=TraceState::Idle||
           dash>0.f||guard>0.f||pose>0.f||spellPose>0.f)return nullptr;
        const auto& posts=archiveEchoPosts();
        for(size_t i=0;i<posts.size();++i)
            if(onArchivePad(s.at,posts[i]))return &archiveEchoInspectStops129()[i];
        return nullptr;
    }
    int nearbyArchiveMast() const{
        for(int branch=0;branch<2;branch++)
            if(archiveMastActive(branch)&&horizontal(s.at,locate(archiveStops()[2+branch]))<14.f)return branch;
        return -1;
    }
    static bool isDispatchGuard(const Enemy& e){return e.id==DispatchKeeperId||e.id==DispatchSentryId;}
    static bool isHarborGuard(const Enemy& e){return e.id>=HarborGuardFirst&&e.id<=HarborGuardLast;}
    bool nearHarbor() const{
        return s.chapter==2&&s.dispatchChoice&&s.at.x< -85&&s.at.z> -40&&s.at.z<59;
    }
    bool inRift() const{
        return s.chapter==2&&s.at.x>70&&s.at.z>22&&s.at.z<67;
    }
    bool riftStormActive() const{
        return s.chapter==2&&(s.riftFlags&RiftOpen)&&(!s.riftChoice||rift.duel);
    }
    bool riftKeeperShielded(const Enemy& e) const{
        return rift.duel&&horizontal(e.at,riftField(time))<RiftFieldRadius;
    }
    float riftWind(V at) const{
        if(!riftStormActive()||at.x<83||at.z<34||at.z>54)return 0;
        return 1-smooth((horizontal(at,riftField(time))-3.6f)/(RiftFieldRadius-3.6f));
    }
    float harborLift() const{
        if(s.chapter!=2||!s.harborAccepted||s.at.x>-119||s.at.x<-137)return 0;
        const V center=harborVent();
        if(s.at.y>center.y+11.8f||s.at.y<center.y-2.2f)return 0;
        return 1-smooth((horizontal(s.at,center)-3.35f)/2.5f);
    }
    int closestCore(float range) const{
        if(s.chapter!=2||!s.wellSeen||s.wellChoice)return -1;
        int result=-1;
        for(int i=0;i<2;i++){
            const V at=well.cores[i];const float gap=horizontal(at,s.at);
            if(gap<range&&std::abs(at.y-s.at.y)<2.2f){range=gap;result=i;}
        }
        return result;
    }
    bool tideActive() const{return tide.escort||tide.flight;}
    bool tideRelayDone(int index) const{
        return std::find(tideOrder,tideOrder+s.tideTones,index)!=tideOrder+s.tideTones;
    }
    int tideCompleted() const{
        return int(bool(s.tideFlags&TideDelivered))+int(s.tideTones==3)+int(bool(s.tideFlags&TideAirborne));
    }
    const Stop* tideRoute() const{
        const auto& stops=tideStops();
        if(!(s.tideFlags&TideOpened)||tideCompleted()==3)return &stops[0];
        if(tide.flight)return &stops[6];
        if(tide.escort)return &stops[1];
        const Stop* closest=nullptr;
        float distance=1000;
        for(int index:{1,2,6}){
            if(visited(stops[index]))continue;
            const Stop& next=index==2&&(s.tideFlags&TideReceiver)?stops[3+tideOrder[s.tideTones]]:stops[index];
            const float gap=horizontal(s.at,locate(next));
            if(gap<distance){closest=&next;distance=gap;}
        }
        return closest;
    }
    bool tideTravelReady(const Stop& p) const{
        return p.kind==Kind::TideHub?visited(p):p.kind==Kind::TideDock||p.kind==Kind::TideReceiver||p.kind==Kind::TideFlight?visited(p):false;
    }
    bool tideTravel(const Stop& p){
        if(s.chapter!=2||!tideTravelReady(p)||tideActive()||trial.active||arena.active||dash>0||!grounded||
            time-lastHurt<5.f||std::any_of(enemies.begin(),enemies.end(),[&](const Enemy& e){
                return e.hp>0&&horizontal(e.at,s.at)<8&&std::abs(e.at.y-s.at.y)<4;
            })){
            message(L"脱离战斗并结束当前挑战后再渡航");return false;
        }
        s.at=locate(p);rebuild();remember();
        message(L"沿潮线渡航 · 安全抵达");
        return true;
    }
    bool regulatorShielded() const{return (s.dawn&DawnPhase)&&(s.dawn&DawnPrisms)!=DawnPrisms;}
    bool captainShielded() const{return (s.finalArc&(ArchiveSeal|ArchiveBroken))==ArchiveSeal;}
    bool onPlate(V at,int i) const{V p=vaultPlate(i);return horizontal(at,p)<1.35f&&std::abs(at.y-p.y)<1.1f;}
    bool onDawnPlate(V at,int i) const{V p=dawnPlate(i);return horizontal(at,p)<1.4f&&std::abs(at.y-p.y)<1.3f;}
    static V flightCrewHoldingPoint(int member,float side){
        const float z=32.45f-static_cast<float>(member)*1.61f;
        const float x=5.85f+(member%2?.43f:0.f);
        return {side*x,0.f,z};
    }
    bool flightGangwayLinked() const{
        return s.chapter<=2&&gangwayPermitted(s)&&std::abs(worldPlayerAt().z-GangwayHatchZ)<38.f;
    }
    template<class Visitor> void forFlightFollowers(Visitor visit) const{
        const bool aboard=s.chapter==1&&!aboardRecall();
        const bool visibleFromShore=s.chapter==2&&flightGangwayLinked();
        if(!aboard&&!visibleFromShore)return;
        for(int i=0;i<static_cast<int>(followers.size());++i)if(bit(s.crew,i))
            visit(i,visibleFromShore?flightToWorld(followers[i]):followers[i]);
    }

    V locate(const Stop& p) const{return {p.x,floorAt(s.chapter,p.x,p.z),p.z};}
    const Stop* shoreRadioRoute() const{
        if(s.chapter!=2||(s.side&ShoreRadioResult))return nullptr;
        const auto& stops=shoreRadioStops();
        if(!(s.side&ShoreRadioStarted))return &stops[0];
        if((s.side&ShoreRadioTones)==ShoreRadioTones)return &stops[3];
        if(s.side&ShoreRadioWest)return &stops[2];
        if(s.side&ShoreRadioEast)return &stops[1];
        return horizontal(s.at,locate(stops[1]))<horizontal(s.at,locate(stops[2]))?&stops[1]:&stops[2];
    }
    int nearbyShoreRadioPost() const{
        if(s.chapter!=2||!(s.side&ShoreRadioStarted))return -1;
        for(int index=0;index<2;index++){
            if(s.side&shoreRadioTone(index))continue;
            const V at=locate(shoreRadioStops()[index+1]);
            if(horizontal(at,s.at)<ShoreRadioRange&&std::abs(at.y-s.at.y)<2.65f&&clearPath(at,s.at))return index;
        }
        return -1;
    }
    const Stop* route() const{
        // Retire automatic objectives here; interaction points and manual pins
        // remain available, and leaving the upper deck resumes the usual flow.
        if(returnLookout125())return nullptr;
        if(const Stop* delivery=archiveLettersRoute())return delivery;
        if(const Stop* evidence=shipOrderRoute())return evidence;
        if(const Stop* exit122=archiveSeaExit122())return exit122;
        if(s.chapter==4){
            const auto& n=archiveStops();
            if(s.finalChoice)return (s.finalArc&ArchiveEpilogueSeen)?nullptr:&n[7];
            if(!(s.finalArc&ArchiveConsent))return &n[1];
            if(!(s.finalArc&ArchiveMasts))
                return horizontal(s.at,locate(n[2]))<=horizontal(s.at,locate(n[3]))?&n[2]:&n[3];
            if(!(s.finalArc&ArchiveWest))return &n[2];
            if(!(s.finalArc&ArchiveEast))return &n[3];
            return &n[4];
        }
        if(s.chapter==1){
            if(aboardRecall())return recallRoute();
            const auto& n=flightStops();
            if(!s.reactor&&!bit(s.crew,0)&&s.at.z<ShipServicePassage.fore)return &n[0];
            return !s.reactor?&n[9]:!s.order?&n[10]:&n[11];
        }
        if(s.chapter==3){
            const auto& n=dawnStops();
            if(s.dawnChoice)return &n[9];
            if(!(s.dawn&DawnWardOpen))return &n[1];
            if(westCharge>0&&!(s.dawn&DawnWest))return &n[10];
            if((s.dawn&DawnEastAligned)&&!(s.dawn&DawnEast))return &n[3];
            if(!(s.dawn&DawnBothPumps))
                return horizontal(s.at,locate(n[3]))<horizontal(s.at,locate(n[2]))?&n[3]:&n[2];
            if(!(s.dawn&DawnWest))return &n[2];
            if(!(s.dawn&DawnEast))return &n[3];
            if(!(s.dawn&DawnLinked))return &n[4];
            return &n[5];
        }
        auto& n=shoreStops();
        if(s.ending)return !bit(s.archive,3)?&n[9]:bit(s.archive,2)?&n[10]:&n[8];
        if(countBits(s.echo)>=3)return &n[4];
        const Stop* next=nullptr;float limit=9999;
        for(int i=0;i<4;i++){float d=horizontal(s.at,locate(n[i]));if(!visited(n[i])&&d<limit){limit=d;next=&n[i];}}
        return next;
    }
    bool walk(float x,float z) const{
        if (s.chapter == 2) {
            if(tidePorch().railBetween(s.at.x,s.at.z,x,z))return false;
            if(ClockGate::pier(x,z,.23f)&&!ClockGate::pier(s.at.x,s.at.z,.23f))return false;
            if(ReplyShelter::solid(x,z,.22f)&&!ReplyShelter::solid(s.at.x,s.at.z,.22f))return false;
            if(CourseArch::pier(x,z,.23f)&&!CourseArch::pier(s.at.x,s.at.z,.23f))return false;
            const auto* bluff = shoreLandingBluffAt(x, z, -.20f);
            if (bluff && bluff != shoreLandingBluffAt(s.at.x, s.at.z, -.20f)) return false;
        }
        if(s.chapter==2&&TidePostWalls.contains(x,z,-.23f)&&
           !TidePostWalls.contains(s.at.x,s.at.z,-.23f))return false;
        if(s.chapter==4)return std::abs(x)<=archiveWidth(z)-.18f&&z>=-30&&z<=94&&
            (z<ArchiveGateZ||(s.finalArc&ArchiveMasts)==ArchiveMasts);
        if(s.chapter==2){
            if(gangwayPermitted(s)&&z<GangwayShoreZ&&std::abs(x)<GangwayHalfWidth+ShipWalkerRadius)
                return gangwayContains(x,z,ShipWalkerRadius);
            return harborNavigable(x,z,s.dispatchChoice!=0);
        }
        if(s.chapter==3)return x>=-55&&x<=55&&z>=-40&&z<=103&&(z<70||s.dawn&DawnLinked);
        if(z>=FlightForeHatchZ-ShipWalkerRadius&&z<=FlightForeHatchZ&&
            std::abs(x)<=GangwayHalfWidth-ShipWalkerRadius&&gangwayPermitted(s))return true;
        if(!hull(x-.25f,z-.25f)||!hull(x+.25f,z+.25f))return false;
        if(aboardRecall())return true;
        if(!bit(s.crew,0)&&z>-8.9f&&z< -7.3f&&!ShipServicePassage.contains(x,z,ShipWalkerRadius))return false;
        return s.reactor||z<16.1f||z>17.8f;
    }
    static V regionOrigin(int chapter){
        if(chapter==1)return FlightWorldOrigin;
        if(chapter==3)return DawnWorldOrigin;
        if(chapter==4)return ArchiveWorldOrigin;
        return {};
    }
    V worldPlayerAt() const{return s.at+regionOrigin(s.chapter);}
    bool gangwayAt(float x,float z) const{
        return s.chapter==2&&gangwayPermitted(s)&&gangwayContains(x,z,ShipWalkerRadius);
    }
    float movementFloor(float x,float z) const{
        if(s.chapter==2&&tidePorch().inside(x,z))return tidePorch().support(x,z);
        if(gangwayAt(x,z))return gangwayHeight(x,z);
        const float terrainLevel=floorAt(s.chapter,x,z);
        if(s.chapter==3)return DawnTread95::support(x,z,terrainLevel);
        return s.chapter==2?shoreOutcropFloor(x,z,terrainLevel):terrainLevel;
    }
    float playerFloor() const{
        return s.chapter==1?shipDeckHeight(s.shipDeck,s.at.z):movementFloor(s.at.x,s.at.z);
    }
    // Visual support only. Sample the two triangles used by shipDeckSlab,
    // including the flared landing. Movement and saves retain the smooth floor.
    std::optional<float> contactGangwaySlab(V at) const{
        if(s.chapter>2||!gangwayPermitted(s)||aboardRecall())return std::nullopt;
        const V p=s.chapter==1?flightToWorld(at):at;
        constexpr float apron=3.4f;
        if(p.z<GangwayHatchZ||p.z>GangwayShoreZ+apron||std::abs(p.x)>2.45f)return std::nullopt;
        const bool land=p.z>GangwayShoreZ;
        const int count=land?8:24;
        const float slabStart=land?GangwayShoreZ:GangwayHatchZ;
        const float slabStep=(land?apron:GangwayShoreZ-GangwayHatchZ)/float(count);
        const int i=std::clamp(int((p.z-slabStart)/slabStep),0,count-1);
        const float a=slabStart+slabStep*i,b=a+slabStep,t=sat((p.z-a)/slabStep);
        const auto edge=[&](int k){return land?mix(GangwayHalfWidth,2.45f,smooth(float(k)/8.f)):GangwayHalfWidth;};
        const float wa=edge(i),wb=edge(i+1),span=mix(wa,wb,t);
        if(std::abs(p.x)>span)return std::nullopt;
        const float lift=land?.039f+.019f*rand01(1956u+i):0.f;
        // The ship and terrain are stationary. Reuse the authored slab edge
        // samples when fitting multiple soles in the same frame.
        static const std::array<std::array<float,2>,9> shoreEdges=[](){
            std::array<std::array<float,2>,9> table{};
            for(int j=0;j<=8;++j){
                const float w=mix(GangwayHalfWidth,2.45f,smooth(float(j)/8.f));
                const float z=GangwayShoreZ+3.4f*float(j)/8.f;
                table[j]={surface(-w,z),surface(w,z)};
            }
            return table;
        }();
        const auto level=[&](int j,int side,float z){
            return land?shoreEdges[j][side]+lift:mix(FlightWorldOrigin.y,shoreEdges[0][side],
                smooth((z-GangwayHatchZ)/(GangwayShoreZ-GangwayHatchZ)));
        };
        const float diag=mix(-wa,wb,t);
        const float left=level(i,0,a),right=level(i+1,1,b);
        const float top=mix(left,right,t)+
            (p.x<diag?(diag-p.x)*(level(i+1,0,b)-right)/(2.f*wb):
                      (p.x-diag)*(level(i,1,a)-left)/(2.f*wa));
        // A shore-side boot may extend underneath a much higher side rail.
        // The original reference height distinguishes it from a deck contact.
        if(!land&&s.chapter==2&&!gangwayAt(s.at.x,s.at.z)&&std::abs(p.y-top)>.65f)return std::nullopt;
        return top-(s.chapter==1?FlightWorldOrigin.y:0.f);
    }
    // Chapter-local coordinates. Explicit actor identity prevents a shoe on the
    // lower deck from inheriting the lookout directly above it. Without an id,
    // use the supplied support height to resolve the overlapping footprints.
    float contactDeckHeight(V at,int actor=-2) const{
        if(const auto y=contactGangwaySlab(at))return *y;
        const bool crew=actor>=0&&actor<int(followerDeck.size());
        const bool ship=s.chapter==1||(s.chapter==2&&gangwayPermitted(s)&&at.z<GangwayHatchZ&&
            (crew||at.y>FlightWorldOrigin.y-.75f));
        if(!ship)return movementFloor(at.x,at.z);
        const V p=s.chapter==1?at:worldToFlight(at);
        const float offset=s.chapter==1?0.f:FlightWorldOrigin.y;
        const auto deck=crew?followerDeck[actor]:actor==-1?s.shipDeck:
            ShipLookout.contains(p.x,p.z)&&p.y>ShipLookoutHeight*.5f?ShipDeck::Lookout:
            ShipRamp.contains(p.x,p.z)?ShipDeck::Ramp:ShipDeck::Lower;
        if(deck==ShipDeck::Lookout&&(!shipRampLane(p.x)||p.z>=ShipRamp.fore))return offset+ShipLookoutHeight;
        if(deck==ShipDeck::Lower)return offset;
        constexpr int sections=16; // WatchDeckInlays::sections
        constexpr float rampStep=(ShipRamp.fore-ShipRamp.aft)/sections;
        const int i=std::clamp(int((p.z-ShipRamp.aft)/rampStep),0,sections-1);
        const float z=ShipRamp.aft+i*rampStep;
        return offset+mix(shipDeckHeight(ShipDeck::Ramp,z),shipDeckHeight(ShipDeck::Ramp,z+rampStep),sat((p.z-z)/rampStep));
    }
    // A save can predate the posts. A descending capsule can also meet the
    // rounded cap with zero horizontal input. Never push the player up the
    // shaft or create an artificial floor at roof height.
    void clearShoreEchoOverlap(V previous,bool planted){
        if(!nearShoreEchoPosts(s.at))return;
        for(const auto& site:shoreEchoLayouts())for(const auto& post:site.posts){
            const V centre=site.frame.point(post.u,0,post.v);
            const float clearance=post.clearance(s.at.y-centre.y);
            const float distance=horizontal(s.at,centre);
            if(distance+.00002f>=clearance)continue;
            V away=s.at-centre;
            if(distance<.0001f)away=previous-centre;
            if(std::abs(away.x)+std::abs(away.z)<.0001f)away=site.frame.centre-centre;
            const float angle=std::atan2(away.z,away.x);
            // Prefer the nearest exit. On the postal bank also consider
            // contour-following exits instead of lifting a save up the cliff.
            float best=1.e30f;
            V exitPoint=s.at;
            for(int i=0;i<16;++i){
                const float a=angle+float(i)*(2.f*PI/16.f);
                const V radial{std::cos(a),0,std::sin(a)};
                float r=clearance+ShoreEchoPost::skin;
                for(int attempt=0;attempt<2;++attempt){
                    V option=centre+radial*r;
                    if(!walk(option.x,option.z))break;
                    const float floorY=movementFloor(option.x,option.z);
                    option.y=planted?floorY:std::max(s.at.y,floorY);
                    if(post.clearance(option.y-centre.y)>r){
                        r=ShoreEchoPost::reachLimit;
                        continue;
                    }
                    const V move=option-s.at;
                    const float cost=dot(move,move)+move.y*move.y;
                    if(cost<best){best=cost;exitPoint=option;}
                    break;
                }
            }
            s.at=exitPoint;
            return;
        }
    }
    // A whole frame can cross several boot-lengths on a continuous downhill.
    // Test the actual displacement after wall sliding, without moving the actor
    // again. A missing foothold anywhere leaves the entire fall to gravity.
    bool followsShoreSlope(V from,float endFloor,float stepHeight) const{
        constexpr float halfBoot=.125f;
        const float distance=horizontal(from,s.at);
        if(distance<=halfBoot||gangwayAt(from.x,from.z))return false;
        const int count=int(std::ceil(distance/halfBoot));
        const float limit=stepHeight*(distance/count)/halfBoot;
        float previous=from.y;
        for(int i=1;i<=count;++i){
            const V sample=mix(from,s.at,float(i)/count);
            const float level=i==count?endFloor:movementFloor(sample.x,sample.z);
            if(std::abs(previous-level)>=limit)return false;
            previous=level;
        }
        return true;
    }
    bool commitShoreRadio124(uint32_t event124){
        if(s.chapter!=2)return false;
        Save next124=s;
        next124.side=normalizeShoreRadio(s.side|event124);
        if((next124.side&event124)!=event124||next124.side==s.side)return false;
        // Keep the last durable receipt and guide if a recording cannot be
        // saved. No desk unlock, result scene, or completion sound on failure.
        if(!preview&&!storeCheckpoint(next124))return false;
        if(!preview)saveFailed=retryable105=false;
        s.side=next124.side;
        checkpoint=s;
        engineClearPending=false;
        return true;
    }
    void startShoreRadio124(){
        if(s.chapter!=2||(s.side&ShoreRadioStarted))return;
        if(commitShoreRadio124(ShoreRadioStarted))return;
        popup(shoreRadioStops()[0].title,L"短波还能听见，但接收记录没写入存档。两座塔都没有录入。你可以重试，也可以先离开。",
            L"重试接收",[this]{startShoreRadio124();},L"稍后再来");
    }
    void interactShoreRadio(const Stop& p){
        if(!visible(p))return;
        if(p.index==0){
            const auto polePage145=[&](std::wstring title,std::wstring body,std::wstring first,
                                      std::function<void()> normal={}){
                // The normal primary action, title, and body remain verbatim.
                // Only a deliberate secondary selection can start a new mix.
                popup(std::move(title),std::move(body),std::move(first),std::move(normal),
                    saltDuet145.active?L"合上本地双声":L"试听 · 一岸两声",[this]{toggleSaltDuet145();});
            };
            if(!(s.side&ShoreRadioStarted)){
                polePage145(p.title,p.lines,L"查找两座天线",[this]{startShoreRadio124();});
            }else if(s.side&ShoreRadioResult){
                polePage145(p.title,s.side&ShoreRadioPublic?
                    L"西坡的回铃响过，公共频道里传来东岸的声音。\n「有人能借我一根伞骨吗？」":
                    L"盐脊的报时声里，夜班人问：「第七码头，你还醒着吗？」\n「我在。你慢慢说。」",L"继续探索");
            }else if((s.side&ShoreRadioTones)==ShoreRadioTones){
                polePage145(p.title,L"回铃和报时声对上了。两段呼号已经收齐。\n去第七码头值班台，回应那声「渡口还开着」。",L"跟着回铃走");
            }else if(s.side&ShoreRadioWest){
                polePage145(p.title,L"盐海短波：还差盐脊转发塔的报时声。\n往东北看，塔顶立着三支瓷管。",L"继续查找");
            }else if(s.side&ShoreRadioEast){
                polePage145(p.title,L"盐海短波：还差西坡转发塔那声回铃。\n往西北看，塔顶挂着两只铜铃。",L"继续查找");
            }else{
                polePage145(p.title,p.lines,L"继续查找");
            }
            return;
        }
        if(p.index<3){
            popup(p.title,visited(p)?L"这一段呼号已经留在接收器里。":p.lines,L"回到天线前");
            return;
        }
        if(s.side&ShoreRadioResult){
            popup(p.title,s.side&ShoreRadioPublic?L"沈见潮：以前我喊完「渡口还开着」，只能听见回铃。\n这回，东岸有人问我借伞骨。":
                L"沈见潮：以前我值班，就听盐脊报时。\n这回有人问我还醒着吗。你听见我答他了吧？",L"继续探索",{},
                L"问问后来的人",[this]{shoreRadioFollowup();});
            return;
        }
        popup(p.title,L"沈见潮：你听见的是我。风太大了，我只来得及喊「渡口还开着」。\n"
            L"现在岸上也能发话。你愿意把频率公开，还是给独自值班的人留条直线？",
            L"公开盐海频率",[this]{finishShoreRadio(ShoreRadioPublic);},
            L"留给夜间值班",[this]{finishShoreRadio(ShoreRadioWatch);});
    }
    void finishShoreRadio(uint32_t result){
        if(s.chapter!=2||!(s.side&ShoreRadioStarted)||(s.side&ShoreRadioResult)||
            (s.side&ShoreRadioTones)!=ShoreRadioTones||
            (result!=ShoreRadioPublic&&result!=ShoreRadioWatch))return;
        if(commitShoreRadio124(result))return;
        popup(shoreRadioStops()[3].title,L"两段已录下的呼号还在。频道选择没写进存档，值班台不会替你作决定。",
            L"重试保存选择",[this,result]{finishShoreRadio(result);},L"稍后再来");
    }
    void shoreRadioFollowup(){
        if(!(s.side&ShoreRadioResult))return;
        const bool publicChannel=(s.side&ShoreRadioPublic)!=0;
        popup(L"第七码头 · 接通以后",publicChannel?
            L"沈见潮：东岸那人又打来了。邻居的伞修好了，他想在频道里报个地址。\n"
            L"主角：你答应了？\n沈见潮：我问他，邻居愿意让大家知道住哪儿吗？他说，回去问问。":
            L"沈见潮：昨晚没等到对岸报平安，值班员把灯一直留到天亮。\n"
            L"主角：后来呢？\n沈见潮：有人捎来一张字条。对岸的听筒进水了，人得守着船，过不来。",
            L"问下一班怎么办",[this]{
                popup(L"第七码头 · 换班单",s.side&ShoreRadioPublic?
                    L"沈见潮：频道里已经有人帮忙记名字。他想替大家编一个固定的播报顺序。\n"
                    L"主角：临时来求助的人怎么办？\n沈见潮：给他们留一段空白。我今晚试着把自己的天气预报缩短一点。":
                    L"沈见潮：他们约好，听不到报平安就到对岸看一眼。\n"
                    L"主角：如果正赶上风浪？\n沈见潮：那就在码头等，别一个人出海。另一位值班员开始学修听筒了。",
                    L"合上换班单",{},L"问我能留下什么",[this]{shoreRadioLeaveMessage();});
            },L"问我能留下什么",[this]{shoreRadioLeaveMessage();});
    }
    void shoreRadioLeaveMessage(){
        popup(L"第七码头 · 留声前",L"沈见潮把话筒转向你。录音键还没按下。\n"
            L"沈见潮：你想给下一班说什么？",L"留一句「我会回来」",[this]{
                popup(L"第七码头 · 一段约定",L"你说完以后，沈见潮问了预计归期。\n"
                    L"主角：现在还说不准。\n沈见潮：那我把这一句也录进去。等候的人得知道。",L"放下话筒",{},
                    L"翻看随身航志",[this]{shoreRadioVoyage();});
            },L"先问他们需要什么",[this]{
                popup(L"第七码头 · 回程的路",s.side&ShoreRadioPublic?
                    L"沈见潮：一根伞骨，两节电池。还有个人想把求助的话重新录一遍。\n"
                    L"主角：上一段留着吗？\n沈见潮：等他来了，让他亲手选。":
                    L"沈见潮：干燥的布和一个备用听筒。要是能捎个人来换班，就更好了。\n"
                    L"主角：我先记住。等回程经过码头，再问一遍。",L"记住回程的路",{},
                    L"翻看随身航志",[this]{shoreRadioVoyage();});
            });
    }
    void shoreRadioVoyage(){
        std::wstring body=L"你把随身航志放在话筒旁。沈见潮等你翻到上一次记下的位置。\n";
        if(s.side&ShipOrderSigned)
            body+=L"沈见潮：船上的撤离原声也在这里播过。有人听见姚苇的名字，过来问他后来去了哪里。\n";
        else if(s.side&ShipOrderSealed)
            body+=L"沈见潮：船上的闭舱时间已经抄进值班簿。原声要找当事人领，我把这句也写上了。\n";
        else
            body+=L"沈见潮：船上的事，等你愿意说的时候再说。频道会给你留时间。\n";
        body+=L"\n航志当前记着："+goal();
        popup(L"第七码头 · 下一段路",std::move(body),L"收好航志，继续探索");
    }
    void wardRounds(){
        const wchar_t* report=s.dawnChoice==1?
            L"三楼的设备恢复了，病人还在适应重新亮起的灯。白芦笙把遮光帘拉了一半。\n"
            L"白芦笙：其他站的接电单还在门上。来取药的人会顺手看一眼，问自己那条街排到哪里了。":
            s.dawnChoice==2?
            L"两间病房合到了一层。白芦笙把床号写在纸上，逐张贴回床头。\n"
            L"白芦笙：每个站都分到了电，医院的走廊得省着开灯。夜班的人带了自己的手电。":
            (s.dawn&DawnBothPumps)==DawnBothPumps?
            L"白芦笙用铅笔核对输液泵旁的时间。水渠已经运转，走廊尽头仍靠一盏备用灯。\n"
            L"白芦笙：余量还得接到折光塔。眼前的设备由我们看着，你沿天轨过去就好。":
            L"白芦笙把下一班的交接单压在空杯下面。水渠的指示灯隔一会儿才亮一下。\n"
            L"白芦笙：有人一醒就问外面几点。我先把窗帘拉开，让他自己看看天。";
        popup(L"蓝窗医院 · 本班记录",report,L"把位置留给值班员",{},
            s.rescueStage==4?L"问转运后的人":L"问下一班要记什么",[this]{
                if(s.rescueStage==4){rescueFollowup();return;}
                popup(L"蓝窗医院 · 交接",L"白芦笙：哪一盏灯闪过，哪一个人还没睡着，都写上。下一班来的时候会少问几遍。\n"
                    L"主角：忘记的地方呢？\n白芦笙：空着。我会去问当时在场的人。",L"回到走廊");
            });
    }
    void wardVisitHandoff123(){
        // Read the player's real deliveries; visiting the ward is never a receipt.
        if(s.chapter!=3||s.rescueStage!=4||saveFailed||rescue.active||witness.active())return;
        const auto* next123=archiveLettersRoute();
        if(!next123)return;
        const auto replies123=s.finalArc&ArchiveBothReplies;
        if(next123->kind==Kind::ReturnBoat)message(L"回信已齐 · 从曙线接驳口回档案环");
        else if(replies123==ArchiveWardReply)message(L"还差换班亭 · 把乘客原声送过去");
        else if(replies123==ArchiveWatchReply)message(L"还差蓝窗 · 把交接单带给白芦笙");
        else message(L"两份原件还在 · 蓝窗和换班亭任选一处");
    }
    // The desk at the hospital can still answer by radio. Only the
    // player standing at the north landing can move the actual screen.
    void rescueFollowup(bool atWindow110=false){
        if(s.chapter!=3||s.rescueStage!=4)return;
        popup(L"北岸 · 到达以后",s.rescueRoute==1?
            L"接诊员：他们从西堤到的。一个人问能不能坐到窗边，说路上看见了海，进屋反而想再看一眼。\n"
            L"主角：另外两个人呢？\n接诊员：在休息。探视先等他们醒来。":
            L"接诊员：他们从内轨到的。有个人一直在问检修闸的声响。我们把房门轻轻关上，他才睡着。\n"
            L"主角：我能进去看看吗？\n接诊员：等他们醒来，我替你问一声。",
            L"让他们先休息",[this]{wardVisitHandoff123();},L"问交接单上的名字",[this,atWindow110]{
                popup(L"北岸 · 签收处",L"接诊员把三份交接单摊在桌上。边角还留着转运时压出的折痕。\n"
                    L"接诊员：到达的时间记在这里。原来的名册怎么写，得拿两份放在一起看。\n"
                    L"主角：原件留好。我去问白芦笙。",L"收好自己的副本",[this]{wardVisitHandoff123();},
                    atWindow110?(s.rescueRoute==1?L"去看西边那扇窗":L"听一听走廊的门"):L"",
                    [this,atWindow110]{if(atWindow110)wardReturn110();});
            });
    }
    static constexpr const wchar_t* window110=L"北岸 · 窗边的位置";
    static constexpr const wchar_t* vista110=L"北岸 · 把海借给我";
    static constexpr const wchar_t* latch110=L"北岸 · 门舌";
    static constexpr const wchar_t* quiet110=L"北岸 · 第四声";
    void wardReturn110(){
        if(s.chapter!=3||s.rescueStage!=4)return;
        const bool west110=s.rescueRoute==1;
        const auto post110=s.dispatchChoice==1?L"匿名航图贴在窗下，西堤的线只画到了门口。":
            s.dispatchChoice==2?L"日历上有人用红笔圈了下次见面的日子。":
            L"交接单折过的地方还沾着一点盐。";
        if(west110){
            popup(window110,std::wstring(post110)+
                L"\n帘子被铜环卡住，只露出一条天光。窗里有人压低声音：「能不能把海借给我一小会儿？我还没看完。」",
                L"把帘环拨过接缝",[this]{
                    popup(vista110,L"铜环滑了过去。远处的渡船拐了个弯，灯在水面上拉出一根细线。\n"
                        L"「就停在这儿。等它走到窗框那边，我就睡。」",L"轻轻退回走廊",[this]{wardVisitHandoff123();});
                },L"让他先休息",[this]{wardVisitHandoff123();});
        }else{
            popup(latch110,std::wstring(post110)+
                L"\n门舌碰到铁框，轻轻响了三声。接诊员一直扶着门：「他一听见这个，就以为又要过闸了。」",
                L"垫好软布，托住门舌",[this]{
                    popup(quiet110,L"你慢慢松开手。门缝里的光收成一线。你们等了几秒，第四声没来。\n"
                        L"接诊员把一直端在手里的茶放下了。「这回我也能坐一会儿了。」",L"把脚步放轻",[this]{wardVisitHandoff123();});
                },L"先不打扰",[this]{wardVisitHandoff123();});
        }
    }
    const wchar_t* reunionLines(int member) const{
        switch(member){
        case 0:return s.finalChoice==1?
            L"林照夜：「你认出见证栏里那笔字了吧？那年我看着你把钥匙交出去。这次，你把它熔了。」\n「往后要找我，叫一声就行。我跟你走。」":
            L"林照夜：「我在见证栏签过一次。以后各站要听大家开口，我也有话想说。」\n「带我一起去吧。」";
        case 1:return (s.side&ShipOrderLogs)==ShipOrderLogs?
            L"许知弦：「姚苇说再等四十秒，指令写的是四十七秒。两份记录得分开留。」\n「这趟我替你记路。每过一扇门，我添一个时间。」":
            L"许知弦：「我找到了两份求救编号。一份没签名，另一份写着我的名字。」\n「你回来得正好。带我沿路核一遍，每过一扇门，我添一个时间。」";
        case 2:return s.ending==2?
            L"沈见潮：「盐海的广播报了日期。你听，左边还有两下敲击。」\n「带上我吧。我想听听有没有第三下。」":
            L"沈见潮：「岸上各自守着钟，报时声全错开了。正好，能听清中间是谁在敲门。」\n「下一趟我跟你去听。」";
        case 3:return s.finalChoice==1?
            L"程回音：「那道『继续』的命令，我总算能给它添一句了。」\n「继续往前走。有人喊『等一下』，咱们就停下来听。」":
            L"程回音：「轮到各站答话了。『等一下』也是答复，谁都不许把它译成『继续』。」\n「话筒给我留一个，下一趟我也去。」";
        case 4:return L"陆砚青：「当初那张表上写着『八件设备』。你倒好，隔着一片海，回来找人了。」\n「手伸过来。我把备用天线接上，脉冲能再远一点。」";
        case 5:return L"苏写月：「我没让它把墙上那句『我们』改掉。现在你回来了，正好两个人念。」\n「护盾歇气的那几拍，我来帮你接上。」";
        case 6:return s.dawnChoice==2?
            L"唐栖火：「四十六站都得省电。救生灯的电池留着，你那推进器拧紧散热扣就行。」\n「跑两步，我跟着看看。」":
            L"唐栖火：「还有人在等第二批电。救生灯留给后来的人。」\n「你那推进器倒不用换电池。散热扣我来紧，跟你走一段试试。」";
        case 7:
            if(s.recallChoice==1)return L"宁澈：「返航舱的灯给访客留着。这回换我跟你上岸，看看他们走的是哪条路。」\n「护盾的旁路我来接。」";
            if(s.recallChoice==2)return L"宁澈：「留声站能收下整支舰队的声音。我想跟你出去，听听送来录音的人怎么说话。」\n「护盾的旁路交给我。」";
            if(s.recallOpened)return recallAligned()?
                L"宁澈：「三路都对上了。等你从浮标回来，咱们去舰桥听第一次出航的声音。」\n「先让我跟你走一段。」":
                L"宁澈：「分流器还停在你上次留下的格数。下回从浮标回来，咱们接着调。」\n「这次我跟你走，护盾的旁路我来接。」";
            return L"宁澈：「舰桥这只表总算走过了一百。你听，下一拍还在走。」\n「让我跟你走吧。护盾的旁路我来接，出航录音得从盐海的回舰浮标去取。」";
        default:return L"";
        }
    }
    void interact(const Stop& p){
        const Stop* entry=&p;
        switch(p.kind){
        case Kind::ShipOrder:
            if(shipOrderVisible(p))inspectShipOrder(p);
            break;
        case Kind::Crew:{
            const wchar_t* lines=p.lines;
            if(s.finalChoice)lines=reunionLines(entry->index);
            else if(entry->index==0&&s.reactor)lines=L"刚才是你合的闸？我隔着门都听见了。你从右舷检修道绕过去的？\n手摊开。这道钟纹能截住一拍。往后咱俩一起走，隔舱门我来开。";
            auto recruit141=[this,entry]{s.crew|=1<<entry->index;s.hp=std::min(100.f,s.hp+24);s.shield=100;
                if(entry->index<4)followers[entry->index]=locate(*entry);
                if(entry->index==0){message(L"引钟术 · R   回声分身 · V");burst(s.at+V{0,1.2f,0},{1,.76f,.44f},32);}
                remember();};
            if(offersThirdKnock141(p))
                popup(p.title,lines,L"加入队伍",std::move(recruit141),ThirdKnockStory141::kListenLabel,
                      [this]{startThirdKnock141();});
            else popup(p.title,lines,L"加入队伍",std::move(recruit141));
            break;
        }
        case Kind::Reactor:
            if(s.reactor){message(L"动力主机运行稳定");return;}
            if((s.dead&28)!=28){message(L"击败动力舱剩下的守卫，再回来重启主机");return;}
            popup(p.title,std::wstring(p.lines)+(bit(s.crew,0)?
                L"\n主角：隔着门，怎么知道那头还有谁？\n林照夜：合闸，咱们过去看看。":
                L"\n主角：门那头的人呢？我得合闸过去看看。")+
                L"\n从机柜左侧绕过去，穿过隔舱门。黑匣子在舰桥右侧。",L"开启舰桥隔舱门",[this]{
                s.reactor=1;s.hp=s.shield=100;completeObjective(L"重启动力主机");remember();
            });break;
        case Kind::Order:
            if(s.order){
                popup(p.title,s.finalChoice?std::wstring(p.lines)+(s.finalChoice==1?
                    L"\n钥匙已经熔毁。黑匣子留着当时的签名，回放只会重现那次对峙。":
                    L"\n钥匙已交给众站。黑匣子留着当时的签名，回放只会重现那次对峙。"):std::wstring(p.lines),
                    L"合上记录",{},L"回放舰桥对峙",[this]{
                    if(s.chapter==1&&s.order&&!s.bridgeIntroPending&&!aboardRecall())bridgeReplayRequested=true;
                });
                break;
            }
            popup(p.title,std::wstring(p.lines)+
                L"\n主角：把签名记进航志。要找回那些名字，得先知道该找谁问。",
                L"写入航志",[this]{
                if(s.order)return;
                s.order=1;
                s.bridgeIntroPending=!preview&&s.chapter==1&&s.reactor&&!aboardRecall()&&!bit(s.dead,BridgeGuardId);
                completeObjective(L"读取封锁令签名");remember();
            });break;
        case Kind::Mainframe:
            if(!s.order||!bit(s.dead,BridgeGuardId)){message(!s.order?
                L"去舰桥右侧的黑匣子，把封锁令签名写入航志":
                L"击败纪绯羽的舰桥代理，再回来操作主控");return;}
            popup(p.title,s.finalChoice?bridgeReunionLines():
                std::wstring(p.lines)+((s.side&BridgeSignalRead)?
                (bit(s.crew,0)?L"\n林照夜把导光器里读出的签条递给你。「给下一轮的我。请把门留开。」":
                    L"\n导光器的签条上写着：「给下一轮的我。请把门留开。」"):L"")+
                ((s.side&ShipOrderSigned)?L"\n舱门闭合前的那四十七秒跟着撤离广播传了出去。广播结束前，有人喊了姚苇的名字。":
                 (s.side&ShipOrderSealed)?(bit(s.crew,1)?L"\n舰桥把闭舱时间写上了撤离回执。许知弦收起原声，等姚苇来领。":
                    L"\n舰桥把闭舱时间写上了撤离回执。原声封好，等姚苇来领。"):L"")+
                ((s.side&ShipOrderSigned)?L"\n纪绯羽：「我把姚苇从设备栏移出来了。下一次叫号，用他的名字。」":
                 (s.side&ShipOrderSealed)?L"\n纪绯羽：「原声在你手里。我的署名附在时间回执上，原声别替他发。」":
                 (s.side&ShipOrderLogs)==ShipOrderLogs?L"\n纪绯羽：「两份记录留下。刚才我让系统再报一遍门外的人数。」":L"")+
                L"\n舰桥的出口已经打开。穿过舰首栈桥，就能走到盐海。",
                s.shipWindowSeen?L"合上航志":L"看向舷窗",[this]{if(!s.shipWindowSeen)shipRevealRequested=true;},
                L"走向舱门");break;
        case Kind::ShoreRadio:interactShoreRadio(p);break;
        case Kind::Echo:{
            std::wstring body=p.lines;
            const bool recorded=visited(p);
            if(s.chapter==2&&p.index==1&&recorded){
                if(postalSort143.phase==PostalSort143::Phase::Off)
                    popup(p.title,std::move(body),L"离开",{},L"留下整理空位",[this]{beginPostalSort143();});
                else popup(p.title,std::move(body),L"继续整理",{},L"合上分拣架",[this]{closePostalSort143();});
                break;
            }
            if (s.chapter==2 && p.index==2 && recorded) {
                if (glassBreath.beat != GlassBreathVisit::Off) {
                    glassBreath = {};
                    message(L"你离开刻纹，井面静下来。");
                    break;
                }
                popup(p.title,std::move(body),L"离开",{},L"在玻璃上听一回",
                      [this]{startGlassBreath();});
                break;
            }
            if(!recorded&&p.index==0){
                if(bit(s.echo,1))body+=(s.side&VaultRead)?
                    L"\n你翻开候船名单。邮局留的那个空位，会等来谁的脚步？":
                    L"\n你想起邮局留的空位，停下来听了听。还会有人来吗？";
                else body+=(s.side&VaultRead)?
                    L"\n你低头看着候船名单。光听脚步，她还能认出几个人？":
                    L"\n你往后退了两步，又走到柜前。这回，你也听清了。";
            }else if(!recorded&&p.index==1){
                if(bit(s.echo,0))body+=(s.side&VaultRead)?
                    L"\n你从名单上念了个名字，停了一会儿，听有没有脚步声。":
                    L"\n你想起档案馆里那句话。也许回信还没到，脚步就先到了。";
                else body+=(s.side&VaultRead)?
                    L"\n你翻开候船名单。要是他们都回信，一个空位可不够。":
                    L"\n你也想写上几句。笔该落在哪儿，你还没想好。";
            }
            if(!recorded&&countBits(s.echo)==2){
                body+=L"\n收下这段，就能回应潮汐信标。还有一条空轨，留给";
                body+=missingEchoSource(unsigned(s.echo)|(1u<<p.index));
                body+=L"。";
            }else if(!recorded&&countBits(s.echo)==3){
                body+=s.ending?L"\n最后一段找到了。带回南岸电台，就能补上空轨。":
                    L"\n四段终于能放在一起了。去潮汐信标，听听它们怎么回答。";
            }
            popup(p.title,std::move(body),recorded?L"离开":L"收录残响",[this,entry]{
                if(visited(*entry))return;
                s.echo|=1<<entry->index;completeObjective(entry->name);remember();
            });break;
        }
        case Kind::Archive:{
            std::wstring body=p.lines;
            if(s.chapter==2&&p.index==3&&s.ending){
                body+=L"\n";
                body+=beaconReceipt();
            }
            if(s.chapter==2&&p.index==3&&s.ending&&countBits(s.echo)>=3){
                if(countBits(s.echo)==4)body+=s.ending==1?
                    L"\n电台员：「四段原声都能回放。岸上的钟各走各的，我给每段都留了原来的时间。」":
                    L"\n电台员：「四段原声都能回放。舰桥回的日期，跟这四段一起收好了。」";
                else{
                    body+=L"\n电台员：「我留了一个空轨。等你带回";
                    body+=missingEchoSource(unsigned(s.echo));
                    body+=L"，就接在这儿。」";
                }
            }
            if(s.chapter==2&&p.index==3&&s.harborArrived)body+=s.harborBerth==1?
                L"\n东侧外滩的卸货号刚刚响过。第十九舰把一箱麦种送到了回潮驿站。":
                L"\n西侧背风泊位已下锚，等待回信的人在舷梯旁排队。";
            if(s.chapter==2&&p.index==3&&s.riftChoice==1)body+=L"\n玻璃风谷的降风时刻已加入沿岸公开频道。";
            if(s.chapter==2&&p.index==3&&!s.recallOpened)body+=
                L"\n宁澈：「盐海南边的浮标接到备用电路。要找人，走舰首栈桥。」";
            if(s.chapter==2&&p.index==3&&s.recallOpened&&!s.recallChoice)body+=recallAligned()?
                L"\n宁澈：「电路对齐了。从浮标上船，来舰桥听听。」":
                L"\n宁澈：「上次的分流还在。回浮标接着调，找人就走栈桥。」";
            if(s.chapter==2&&p.index==3&&s.recallChoice)body+=s.recallChoice==1?
                L"\n余响号重开了走廊灯。南岸开始登记想回船上看看的人。":
                L"\n余响号的留声器代播第一份航行原声。广播结束前留了十秒安静。";
            if(s.chapter==2&&p.index==3&&(s.side&ShoreRadioResult))body+=s.side&ShoreRadioPublic?
                L"\n第七码头开放了频率。来自无人存档的第一条求助，是有人想借一根伞骨。":
                L"\n第七码头给独自值班的人留了一个频道。每天落潮时，有人来听对面报平安。";
            popup(p.title,std::move(body),visited(p)?L"离开":L"写入航志",[this,entry]{s.archive|=1<<entry->index;remember();});break;
        }
        case Kind::Ruin:{
            static constexpr wchar_t guardNotice[]=L"先击败守护遗迹的两台故障守卫";
            if(!bit(s.dead,8+p.index*2)||!bit(s.dead,9+p.index*2)){message(guardNotice);return;}
            if(p.index==0&&(s.puzzle&3)!=3){message(L"用 F 脉冲点亮观测站两侧的导光石");return;}
            popup(p.title,p.lines,visited(p)?L"离开":L"取走装备",[this,entry]{
                const bool firstAward=!bit(s.relic,entry->index);
                if(firstAward)s.stowedRelics&=~(1u<<entry->index);
                s.relic|=1<<entry->index;s.hp=s.shield=100;remember();
                // Only retire the exact stale denial after this real award.
                // A different live warning (or any other relic) is not ours.
                if(firstAward&&!preview&&!saveFailed&&s.chapter==2&&entry->index==1&&bit(s.relic,1)&&
                   bit(s.dead,10)&&bit(s.dead,11)&&statusTimer>0.f&&status==guardNotice){
                    status.clear();statusTimer=0.f;
                }
            });break;
        }
        case Kind::Beacon:
            if(s.ending){
                popup(p.title,s.ending==1?L"三盏近灯走着各自的刻度。值夜人接过拨盘，今晚各岸会自己报时。":
                    L"塔顶还在转发这一天。舰桥那头有人把日期写在了舱门背面。",L"回到盐海");
                return;
            }
            if(countBits(s.echo)<3){message(L"信标需要三段残响");return;}
            popup(p.title,std::wstring(p.lines)+L"\n"+beaconEvidence()+
                (countBits(s.echo)==3?L"\n选择后不能更改。剩下的残响可以补录。":L"\n选择后不能更改。"),
                L"把时钟留在这里",[this]{end(1);},L"上传这一刻",[this]{end(2);});break;
        case Kind::Workshop:
            popup(p.title,p.lines,L"收录维修单",[this]{s.side|=WorkshopRead;remember();});break;
        case Kind::Vault:
            if(!(s.side&VaultOpened)){popup(p.title,p.lines,L"去看踏板");return;}
            if(s.side&VaultRead){
                popup(L"借来的那一秒",s.reply?
                      L"柜子已经空了。你把候船名单折好，夹在航志里。那封信已经交给了林照夜。":
                      L"柜子已经空了。你翻到候船名单的背面。沿着标记往西北走，就能找到无名者的回信台。",
                      L"收好名单");return;
            }
            popup(L"借来的那一秒",
                  L"记录里，许知弦问：「你想记住哪一轮？」\n你把每一轮的候船名单都塞进柜里。「下次我来，全还给我。要是我忘了自己叫什么，就先念念等船人的名字。」\n"
                  L"名单上记着回信台的位置。带走名单后，回声分身重放完毕，冷却时间由 8 秒缩短至 5.5 秒。",
                  L"带走名单",[this]{s.side|=VaultRead;remember();message(L"回声分身已调校 · 重放后冷却 5.5 秒");});break;
        case Kind::Course:
            if(arena.active||tideActive()||drill.active){message(L"先结束当前挑战");return;}
            if(trial.active){message(L"按 T 放弃本轮航线");return;}
            popup(p.title,std::wstring(p.lines)+L"\n依次穿过五道光环。Shift 奔跑，或借高地滑翔。"+
                  (preview?L"  试玩纪录仅在本次探索有效。":L""),
                  L"开始计时",[this]{beginCourse();},L"稍后再来");break;
        case Kind::Reply:
            if(s.reply){
                popup(L"回信已封存",s.reply==1?L"寄给下一次醒来的我。\n「如果你还是想不起名字，先去码头。旧钟还在走，有人也在等你。」":
                    L"寄给还记得我的人。\n「把那张纸上的名字都念一遍。我的可以放到最后。」",L"收好信封");break;
            }
            popup(p.title,p.lines,L"留给下次的自己",[this]{writeReply(1);},L"留给等船的人",[this]{writeReply(2);});break;
        case Kind::Arena:
            if(trial.active||tideActive()){message(L"先结束当前挑战");return;}
            if(arena.active){message(L"完成本轮试炼，或离开试炼圈");return;}
            if(drill.active){message(L"防御演练进行中 · T 可退出");return;}
            popup(p.title,std::wstring(p.lines)+L"\n连续击退三波守卫，最后一波有会释放钟环的重置残像。",
                  s.bestArena?L"选择试炼模式":L"开始试炼",[this]{
                      if(!s.bestArena){beginArena();return;}
                      popup(L"守钟试炼 · 模式",L"许知弦把上一轮的记录放在终端旁。可以继续争取清场时间，也可以练习与回声交换位置。",
                          L"普通计时试炼",[this]{beginArena();},L"回声协战",[this]{offerEchoTrial();});
                  },L"练习格挡与闪避",[this]{beginDefenseDrill();});break;
        case Kind::DawnFerry:
            if(rescue.active){message(L"按 T 暂停撤离后再离开");return;}
            if(trial.active||arena.active||tideActive()||drill.active){message(L"先结束当前挑战");return;}
            if(s.chapter==2&&(!s.ending||!bit(s.archive,2))){message(L"先接收晨昏带频率");return;}
            popup(p.title,p.lines,s.chapter==2?L"登上维护船":L"返回盐海",[this]{
                remember();
                dawnPassagePending=true;
            },L"继续留在这里");break;
        case Kind::DawnWard:
            if(s.dawn&DawnWardOpen){
                s.shield=100;s.hp=100;
                remember();
                popup(L"守住最后一盏灯",s.dawnChoice==1?
                    L"白芦笙：「三楼的设备已经恢复。其他站仍靠备用电。我把下一批的接电顺序贴在门上了。」":
                    s.dawnChoice==2?L"白芦笙：「各站都有电了。我们把两间病房并到一层，空出来的设备先停用。」":
                    (s.dawn&DawnBothPumps)==DawnBothPumps?L"白芦笙：「备用电已经切下来了。把余量从旧天轨接到折光塔。」":
                    L"白芦笙：「护盾充好了。记着，两条水渠都醒过来，灯才能自己往北走。」",L"返回水渠",{},
                    L"问问病房的近况",[this]{wardRounds();});
                break;
            }
            popup(p.title,p.lines,L"接过配电图",[this]{s.dawn|=DawnWardOpen;remember();});break;
        case Kind::DawnPump:{
            if(!(s.dawn&DawnWardOpen)){message(L"去蓝窗医院领取配电图");return;}
            const uint32_t pump=p.index?DawnEast:DawnWest;
            if(s.dawn&pump){message(L"这座泵站正在供电");return;}
            if(p.index&&!(s.dawn&DawnEastAligned)){popup(p.title,p.lines,L"查看踏板");return;}
            if(!p.index&&(!bit(s.dead,12)||!bit(s.dead,13))){message(L"清除西渠泵站的两名守卫");return;}
            if(p.index){
                popup(L"东闸合上了",L"第二块踏板慢了半拍。隔着水，你看见回声低头确认自己的脚没有挪开。\n林照夜：「这次有人替你等到了。」",
                    L"打开东渠供电阀",[this]{s.dawn|=DawnEast;s.shield=100;rememberDawnFilm(DawnFilmEast);});
            }else{
                popup(p.title,std::wstring(p.lines)+L"\n预充后沿发光管线跑到分接柱，电荷耗尽前在那里按 F。",
                    L"给西渠预充",[this]{westCharge=DawnWestChargeTime;message(L"西渠已预充 · 到分接柱按 F");});
            }
            break;
        }
        case Kind::DawnBreaker:
            if(s.dawn&DawnWest)message(L"西渠正在向医院供电");
            else if(westCharge>0)message(L"现在按 F 锁定西渠");
            else popup(p.title,p.lines,L"返回泵站");
            break;
        case Kind::DawnLink:
            if((s.dawn&DawnBothPumps)!=DawnBothPumps){message(L"两条水渠都需要供电");return;}
            if(!(bit(s.dead,16)&&bit(s.dead,17)&&bit(s.dead,18))){message(L"清除旧天轨附近的三名守卫");return;}
            if(s.dawn&DawnLinked){message(L"旧天轨已通电");return;}
            popup(p.title,p.lines,L"接入折光塔",[this]{
                s.dawn|=DawnLinked;s.shield=100;completeObjective(L"接通旧天轨");remember();
            });break;
        case Kind::DawnTower:
            if(!(s.dawn&DawnLinked)){message(L"先在旧天轨接通电缆");return;}
            if(!(s.dawn&DawnFight)){
                popup(p.title,p.lines,L"进入检制区",[this]{
                    s.dawn|=DawnFight;s.hp=s.shield=100;
                    const V p{0,floorAt(3,0,90),90};
                    Enemy unit{p,p,RegulatorId,426,426};unit.boss=true;enemies.push_back(unit);
                    rememberDawnFilm(DawnFilmFight);message(L"折光检制器上线");
                });return;
            }
            if(!bit(s.dead,RegulatorId)){message(L"先击败折光检制器");return;}
            if(s.dawnChoice){
                popup(L"本班配电回执",s.dawnChoice==1?L"八个医院与储水关键站满载。其余三十八站仍用备用灯，沿线设备停运。":
                    L"四十六站都收到了节电配给。医院把两间病房并到一层。",L"离开塔基");
                return;
            }
            popup(L"把电送到哪一站",L"医院优先：医院与储水的八个站满载。其余三十八站靠备用灯照明，设备停运。\n四十六站分配：每站得到节电配给，蓝窗医院要合并病房。",
                  L"医院优先",[this]{finishDawn(1);},L"四十六站分配",[this]{finishDawn(2);});break;
        case Kind::DawnRecord:{
            std::wstring body=p.lines;
            if(p.index==0&&s.dawnChoice)body+=s.dawnChoice==1?
                L"\n本班回执：八站先供电。其余三十八站按备用电能维持的时长排班。":
                L"\n本班回执：四十六站各报一次表读数。守夜人用缩写给下一班留位置。";
            const bool garden=p.index==2&&dawnGardenAllowed138();
            if(garden)body+=L"\n先沿细铜管找到水栓，再绕苗槽外沿走到另一头，压下铜柄。可以随时离开，不影响原来的任务。";
            popup(p.title,std::move(body),visited(p)?L"收好记录":L"写进航志",[this,entry]{
                if(!bit(s.dawnArchive,entry->index)&&entry->index==1)s.shield=100;
                s.dawnArchive|=1u<<entry->index;remember();
            },garden?(dawnGarden138.phase==DawnGarden138::Phase::Watered?L"看看苗槽":L"给花圃引水"):L"",garden?std::function<void()>{[this]{startDawnGarden138();}}:std::function<void()>{});
            break;
        }
        case Kind::BreakwaterLens: if(breakwaterLensTarget())breakwaterLens.press(time); break;
        case Kind::PassageHood: if(passageHoodTarget())passageHood.press(time); break;
        case Kind::EastHandoffTouch: beginEastHandoff(); break;
        case Kind::WallPoem147: startWallPoem147(); break;
        case Kind::PostalSort143:
            operatePostalSort143(p);
            break;
        case Kind::DawnGarden138:
            if(&p==dawnGardenTarget138()){
                using Phase=DawnGarden138::Phase;
                dawnGarden138={p.index==0?Phase::ToBed:Phase::Watering,time};
                if(p.index==0)dawnGardenSay138(GardenStory138::Beat::ValveOpened);
            }
            break;
        case Kind::ArchiveLift:
            if(rescue.active){message(L"按 T 暂停撤离后再离开");return;}
            if(!visible(p)){message(L"折光塔复电后，升降梯才会启动");return;}
            if(s.chapter==4&&(s.finalArc&ArchiveDuel)&&!bit(s.dead,CaptainId)){
                message(L"控制环正在封锁升降井");return;
            }
            popup(p.title,std::wstring(p.lines)+(s.chapter!=3?L"":s.dawnChoice==1?
                L"\n医院送来一张交接单。三楼已经能看清床头的姓名。":
                L"\n升降梯收到四十六个配电站的应答时间。最新一条来自蓝窗医院。"),
                  s.chapter==3?L"登上零号升降梯":L"返回第十一舰",
                  [this]{remember();archivePassagePending=true;},L"留下探索");break;
        case Kind::ArchiveLobby:
            archiveLobby();break;
        case Kind::ArchiveEchoPad129:
            if(archiveEchoInspect129()==entry)popup(p.title,p.lines,L"接着探索");
            break;
        case Kind::ArchiveMast:{
            if(!(s.finalArc&ArchiveConsent)){message(L"先去候船厅领取旧信封");return;}
            if(visited(p)){message(L"证词已写入控制环");return;}
            if(!archiveMastActive(p.index)){message(L"先击退塔边的守卫");return;}
            if(!archiveMastReady(p.index)){
                popup(p.title,p.index?
                    L"白芦笙：「在校时盘上等指针进金色刻度，再用引钟术。指针只停一小会儿，立刻回塔基取记录。」":
                    bit(s.crew,0)?L"林照夜：「这次得把脚步录进去。从第一枚蓝纹开始录，录完前走到第二枚。等回声踩过两处，再回塔基取名单。」":
                    L"从第一枚蓝纹开始录制回声，录完前走到第二枚。等回声依次踩过两处，再回塔基取名单。",
                    p.index?L"去校时盘":L"去第一枚蓝纹");
                return;
            }
            popup(p.title,std::wstring(p.lines)+(p.index?
                  (s.dawnChoice==2?L"\n你把旧单放在应答单旁。四十六个站都签收了。最后一栏，是蓝窗医院。":
                      L"\n你把旧单放在蓝窗医院交接单旁。这一次，白芦笙的签名清清楚楚。"):
                  (s.reply?(bit(s.crew,0)?L"\n林照夜把你封好的信也放进扫描台。":L"\n你把封好的信也放进扫描台。"):
                      bit(s.crew,0)?L"\n林照夜沿着划痕，找回了那名乘客的名字。":L"\n你循着她的脚步声，找回了名单上被划掉的那一行。")),
                  L"把证词写入控制环",[this,entry]{
                if(!archiveMastActive(entry->index)||!archiveMastReady(entry->index))return;
                s.finalArc|=entry->index?ArchiveEast:ArchiveWest;s.hp=s.shield=100;
                completeObjective(entry->index?L"送交东塔证词":L"送交西塔证词");
                burst(locate(*entry)+V{0,.8f,0},entry->color,33);
                rememberArchiveFilm(entry->index?ArchiveFilmEast:ArchiveFilmWest);
                if(!saveFailed&&(s.finalArc&ArchiveMasts)!=ArchiveMasts)message(L"证词已送出 · 另一座塔仍在等待");
            });break;
        }
        case Kind::ArchiveCore:
            if((s.finalArc&ArchiveMasts)!=ArchiveMasts){message(L"控制环还没收到两座塔的证词");return;}
            if(!(s.finalArc&ArchiveDuel)){
                popup(p.title,std::wstring(L"西塔的原声和东塔的交接记录在台面上亮起来。纪绯羽站在环内，手里还握着重置钥匙。")+
                    L"\n"+shipOrderArchiveReply(s.side),
                    L"带原件对质",[this]{
                    s.finalArc|=ArchiveDuel;s.hp=s.shield=100;
                    V at{0,floorAt(4,0,73),73};
                    Enemy captain{at,at,CaptainId,520,520};captain.boss=true;
                    enemies.push_back(captain);rememberArchiveFilm(ArchiveFilmDuel);
                });return;
            }
            if(!bit(s.dead,CaptainId)){message(L"纪绯羽还握着重置钥匙");return;}
            if(s.finalChoice){message(s.finalChoice==1?L"重置钥匙已熔毁":L"重置钥匙已交给众站共管");return;}
            popup(L"重置钥匙的最后签名",
                  L"纪绯羽松开手。「那年你签了字，连钥匙放在哪儿都愿意忘掉。这一次呢？」\n送进熔炉，重置权限永久消失。拆分给各站共管，紧急时仍能重置，但每次都要听完受影响者的答复。\n签下后无法更改。",
                  L"结束重置",[this]{finishArchive(1);},L"交给众站共管",[this]{finishArchive(2);});break;
        case Kind::ArchiveWitness:
            if(visited(p)&&(preview||!saveFailed)){
                const bool pair131=(s.finalRecords&3u)==3u;
                const wchar_t* where131=p.index?
                    L"\n分信格还空着。西边气象抄报室的卷纸上，最后一格没有复写。":
                    L"\n玻璃上的雨痕已经淡了。东边停递窗还压着一页没有寄出的信。";
                if(!pair131)popup(p.title,std::wstring(p.lines)+where131,L"合上航志");
                else popup(p.title,std::wstring(p.lines)+L"\n另一页的折痕，正好能和这里接起来。",
                    L"合上航志",{},L"把两页并读",[this]{
                        if((s.finalRecords&3u)!=3u||(!preview&&saveFailed))return;
                        readFacingLeaves132(0);
                    });
            }else popup(p.title,p.lines,L"写入航志",[this,entry]{s.finalRecords|=1u<<entry->index;remember();});
            break;
        case Kind::WitnessHall:
            witnessHall();break;
        case Kind::WitnessSource:
            witnessSource(p.index);break;
        case Kind::RecallGate:
            openRecallGate(p.index!=0);break;
        case Kind::RecallPanel:
            inspectRecallPanel(p.index);break;
        case Kind::RecallBridge:
            inspectRecallBridge();break;
        case Kind::ArchiveEpilogue:
            if(s.finalChoice)offerArchiveFarewell();
            break;
        case Kind::ReturnBoat:
            if(!returnBoatAvailable()||s.chapter!=3+p.index)return;
            if(rescue.active||witness.active()){
                message(L"先结束当前护送，再乘接驳船");
                return;
            }
            if(s.chapter==3&&archiveLettersRoute()){
                const auto pair120=s.finalArc&ArchiveBothReplies;
                const wchar_t* note120=pair120==ArchiveWardReply?
                    L"船已经靠岸。蓝窗的回信封好了，乘客原声还没送到换班亭。现在回去只能先放着。":
                    pair120==ArchiveWatchReply?L"船已经靠岸。换班亭的名字写回去了，蓝窗还没收到交接记录。现在回去只能先放着。":
                    pair120==ArchiveBothReplies?L"班簿和交接簿的回信都在袋里。接驳船回到档案环，就能把它们和原件合卷。":
                    L"两个防水袋还没拆封。可以先去蓝窗，也可以先去换班亭。";
                popup(p.title,note120,L"登船",[this,from123=3+p.index]{crossReturnBoat(from123);},L"留在这里");
                break;
            }
            popup(p.title,p.lines,L"登船",[this,from123=3+p.index]{crossReturnBoat(from123);},L"留在这里");break;
        case Kind::ReturnLetters:
            if(visible(p))openArchiveLetters(p);
            break;
        case Kind::TideHub:
            if(!(s.tideFlags&TideOpened)){
                popup(p.title,p.lines,L"接下三条邮路",[this]{s.tideFlags|=TideOpened;remember();});return;
            }
            if(s.tideChoice){
                popup(L"驿站还开着",s.tideChoice==1?
                    L"今早的海图已经发了出去。第十九舰问，能不能也加一处歇脚的地方。":
                    L"岸上有三盏灯按新节奏在亮。路过的人可以进来问路，长椅上还留着一份海图。",
                    L"去看看灯");return;
            }
            if(tideCompleted()==3){
                popup(L"海图用谁的名字寄出",
                    L"三条邮路都走通了。林照夜把海图翻到背面。你可以建议把路线广播给舰队，也可以先留在岸边，等沿线的住民自己选何时公示。",
                    L"广播航路",[this]{finishTide(1);},L"留灯等答复",[this]{finishTide(2);});return;
            }
            popup(L"还有人在路上",L"已经走完 "+std::to_wstring(tideCompleted())+L" / 3 条邮路。走到下一站以前，信一直归你保管。",L"查看地图");break;
        case Kind::TideEscort:
            if(!visible(p))return;
            if(visited(p)){message(L"鹭灯已经在白石泊点");return;}
            if(tide.escort){
                popup(L"鹭灯还在飞",L"可以返回白石邮亭重整路线。",L"继续护送",{},L"中止护送",[this]{cancelTide();});return;
            }
            if(trial.active||arena.active||tideActive()){message(L"先结束当前挑战");return;}
            popup(p.title,p.lines,L"放飞鹭灯",[this]{beginCourier();});break;
        case Kind::TideReceiver:
            if(!visible(p))return;
            popup(p.title,p.lines,s.tideTones==3?L"收好频图":L"带走频图",
                [this]{s.tideFlags|=TideReceiver;remember();});break;
        case Kind::TideRelay:
            if(visible(p))popup(p.title,p.lines,visited(p)?L"已校准":L"靠近后按 F");
            break;
        case Kind::TideFlight:
            if(!visible(p))return;
            if(tide.flight){message(L"飞向下一道风标 · T 中止");return;}
            if(trial.active||arena.active||tide.escort){message(L"先结束当前挑战");return;}
            popup(p.title,p.lines,visited(p)?L"再飞一次":L"准备起飞",[this]{beginTideFlight();});break;
        case Kind::TideDock:
            if(visible(p))popup(p.title,p.lines,L"听它拍翅");
            break;
        case Kind::WellConsole:
            if(!s.wellSeen){
                popup(p.title,p.lines,L"打开检修面板",[this]{s.wellSeen=true;remember();});
            }else if(s.wellChoice){
                popup(L"水门已经交班",s.wellChoice==1?L"新的水路下游有了软岸。回声上的刻线朝入海口延伸。":
                    L"记录中每一年的水位都已经可读。最矮的刻线旁有人补写了住民的名字。",L"离开潮井");
            }else{
                popup(p.title,p.lines,L"继续接线",{},L"召回铜芯",[this]{
                    s.wellPlaced={wellHome(0),wellHome(1)};well={};well.cores=s.wellPlaced;remember();
                    message(L"铜芯已返回检修区");
                });
            }
            break;
        case Kind::WellSource:
            popup(p.title,p.lines,s.wellPower?L"电源已启动":L"准备脉冲");break;
        case Kind::WellGate:
            if(!s.wellMethod){popup(p.title,p.lines,L"查看线路");break;}
            if(s.wellChoice){message(L"潮井的记录已收进航志");break;}
            popup(L"水门要留在哪一侧",
                L"旧水门只有一条常开通道。流向浅滩能降低滑翔耐力消耗，留给水文档案能延长脉冲的敌人锁定距离。",
                L"开启浅滩水路",[this]{finishWell(1);},L"供给水文档案",[this]{finishWell(2);});break;
        case Kind::RelayTerminal:
            popup(p.title,p.lines,visited(p)?L"继续检修":L"打开线路",
                [this,entry]{s.relaySeen|=1u<<entry->index;remember();});
            break;
        case Kind::RelayOutput:
            if(visited(p))popup(p.title,p.lines,p.index==0?L"使用诊室":L"收好记录",
                [this,entry]{if(entry->index==0){s.hp=s.shield=100;remember();}});
            else popup(L"线路还没稳定",p.index==0?L"中继一经过导电区就会滑走。等两盏灯都亮，再按 R 把它留在那里。":
                L"需要一段回声停在对应颜色的地砖上。线路到达终端后，等状态灯亮稳。",L"重新检查线路");
            break;
        case Kind::RescueDesk:
            if(s.rescueStage==4){popup(rescueStops()[1].title,rescueStops()[1].lines,L"回到医院",{},
                L"问北岸的近况",[this]{rescueFollowup();});break;}
            if(!rescueReady()){
                popup(L"备用线还没有恢复",L"先在蓝窗医院拿到配电图，再到暗潮检修台复电。转运舱需要这两处都能工作。",L"查看地图");break;
            }
            if(rescue.active){message(L"转运已开始 · 按 T 暂停");break;}
            if(s.rescueStage){
                popup(L"接着走上一段",rescueResumeLine(s.rescueRoute,s.rescueStage,s.rescueAmbushCleared),
                      L"返回转运舱",[this]{resumeRescue();});
                break;
            }
            popup(p.title,p.lines,L"沿西堤走",[this]{startRescue(1);},L"走内轨捷径",[this]{startRescue(2);});
            break;
        case Kind::RescueLanding:
            if(s.rescueStage==4){
                popup(p.title,p.lines,L"使用接诊站",[this]{s.hp=s.shield=100;remember();},
                    L"问北岸的近况",[this]{rescueFollowup(true);});
            }
            break;
        case Kind::DispatchDesk:
            if(p.index){dispatchReply();break;}
            if(!dispatchReady()){
                popup(p.title,s.rescueRoute==1?
                    L"三份交接单的日期不在名册里。林照夜请你先到分路检修台，把紫色线路上的「离岸航迹」找回来。":
                    L"三份交接单的日期不在名册里。林照夜请你先到分路检修台，把琥珀色线路上的「候船留声」找回来。",L"去修复记录");
            }else if(s.dispatchStage==DispatchAvailable){
                popup(p.title,s.rescueRoute==1?
                    L"白芦笙：「西堤的航迹在这里，三份签名也在。可名册说，走这条堤的人从来没有到达。」":
                    L"白芦笙：「内轨的闸门晚了半拍。名册当作他们没来。幸好候船的人还记得怎么念自己的名字。」",
                    L"核对交接单",[this]{s.dispatchStage=DispatchDecode;dispatch={};remember();});
            }else if(s.dispatchStage==DispatchComplete)dispatchReply();
            else message(L"交接单已经受理 · 跟随任务标记");
            break;
        case Kind::DispatchArena:
            if(s.dispatchStage==DispatchChallenge){
                popup(p.title,p.lines,L"启动校验台",[this]{
                    s.dispatchStage=DispatchFight;s.hp=s.shield=100;
                    spellDelay=guardDelay=0;dispatch.vent=0;
                    spawnDispatchGuard();remember();
                });
            }else if(s.dispatchStage==DispatchFight)message(L"引钟术或精准格挡可打开外壳");
            else message(L"校验通过 · 去迟到件投递窗");
            break;
        case Kind::HarborSignal:
            if(!s.dispatchChoice)break;
            if(!s.harborAccepted){
                const std::wstring contact=s.dispatchChoice==1?
                    L"第十九舰：「收到了匿名航迹。它把我们带到长风角，最后一段还缺引航。」":
                    L"第十九舰：「我们带着几封收件人亲启的回信。请帮我们找一处能安全落脚的泊位。」";
                popup(p.title,contact+L"\n"+p.lines,L"接通引航频道",[this]{s.harborAccepted=true;remember();});
            }else if(s.harborBerth){
                const Stop* dock=&harborStops()[s.harborBerth==1?3:4];
                popup(p.title,s.harborArrived?L"第十九舰已经下锚。求援频率现在也能送家书。":
                    L"引航指令已经发出。抵达选定的泊位，就能看见船转过来。",L"查看选定泊位",
                    [this,dock]{message(dock->name);});
            }else if(s.harborMarks==HarborAll){
                popup(L"把第十九舰引向哪里",
                    L"东侧外滩离应答站近，卸下的物资可马上沿岸送走。西侧背风处水面更静，还能避开迎面海风。"
                    L"\n船长：「灯朝哪边，我们就去哪边。」",
                    L"点亮外滩泊位",[this]{chooseHarborBerth(1);},L"引向背风泊位",[this]{chooseHarborBerth(2);});
            }else popup(p.title,p.lines,L"回到海峡");
            break;
        case Kind::HarborLamp:
            if(s.harborAccepted)popup(p.title,(s.harborMarks&HarborLampLit)?L"灯镜已经转正。雨里能看见它划过海面的光。":p.lines,L"回到灯座");
            break;
        case Kind::HarborWatch:
            if(!s.harborAccepted)break;
            if(s.harborMarks&HarborWatchClear)popup(p.title,L"沈见潮：「候潮台已能报告水深。刚才响的是风，不是警报。」",L"收下读数");
            else if(s.harborWatch)message(L"清除候潮台旁的两具巡逻机");
            else popup(p.title,p.lines,L"打开候潮屏障",[this]{
                s.harborWatch=true;s.hp=s.shield=100;spawnHarborGuard();remember();
            });
            break;
        case Kind::HarborDock:
            if(s.harborBerth!=p.index)break;
            if(!s.harborArrived){
                if(harbor.moored<1.f){message(L"船正在绕进泊位 · 在灯下等几秒");break;}
                popup(p.title,p.lines,L"接过缆绳",[this]{
                    s.harborArrived=true;remember();
                    popup(L"第十九舰已靠岸",L"舷梯终于接上了海峡的台阶。以后可以从这处泊位搭乘沿岸接驳。",L"踏上码头");
                });
            }else popup(p.title,p.lines,L"乘船去回潮驿站",[this]{travelShore(tideStops()[0]);},
                L"去第十一舰渡口",[this]{travelShore(shoreStops()[10]);});
            break;
        case Kind::RiftStation:
            if(!(s.riftFlags&RiftOpen)){
                popup(p.title,p.lines,L"接下两处测风",[this]{s.riftFlags|=RiftOpen;remember();});
            }else if((s.riftFlags&RiftCleared)&&!s.riftChoice){
                popup(L"把第一份预报送到哪里",
                    L"沈见潮：「两处读数今天第一次吻合。我能把降风时刻发给全岸，也能先送去风谷屋里，问问做夜班的人。」",
                    L"发到沿岸频道",[this]{finishRift(1);},L"先交给夜班",[this]{finishRift(2);});
            }else if(s.riftChoice){
                popup(L"测站已交班",s.riftChoice==1?L"船队开始按公开时刻经过风谷。夜班把更正写在下一行。":
                    L"夜班照着风表换好了路标。明天的读数由他们再发一次。",L"继续探索");
            }else popup(p.title,(s.riftFlags&RiftSamples)==RiftSamples?L"两台仪器的风压已接入定标台。去找守风机。":p.lines,L"继续测风");
            break;
        case Kind::RiftGround:
            popup(p.title,(s.riftFlags&RiftGround)?L"集风筒底座留着这一小时的压差线。":p.lines,L"回到集风筒");
            break;
        case Kind::RiftRidge:
            if(s.riftFlags&RiftRidge)popup(p.title,p.lines,L"收好读数");
            else popup(p.title,p.lines,L"记下风针读数",[this]{
                s.riftFlags|=RiftRidge;remember();message(L"已记录山脊风向");
            });
            break;
        case Kind::RiftArena:
            if(rift.duel){message(L"把守风机引出风核");break;}
            if(!(s.riftFlags&RiftCleared)){
                popup(p.title,p.lines,L"开始定标",[this]{
                    s.riftFlags|=RiftFight;s.hp=s.shield=s.stamina=100;
                    spawnRiftKeeper(false);remember();
                });
            }else if(s.riftChoice){
                const std::wstring best=s.bestRift?L"\n最快定标 "+std::to_wstring(s.bestRift/1000)+L" 秒。":L"";
                popup(L"风谷复测",L"旧控制表能重现刚才的风核和守风机。计时从启动时开始。"+best,L"开始计时复测",
                    [this]{s.hp=s.shield=s.stamina=100;spawnRiftKeeper(true);},L"返回风谷");
            }else message(L"先回背风测站交接预报");
            break;
        }
    }
    void cancelRiftRematch(){
        if(!rift.rematch)return;
        std::erase_if(enemies,[](const Enemy& unit){return unit.id==RiftKeeperId;});
        rift={};message(L"本次复测已结束 · 可回定标台重试");
    }
    void pauseRescue(){
        if(!rescue.active)return;
        rescue.active=false;rescue.ambush=false;s.rescuePaused=true;
        std::erase_if(enemies,isRescueRaider);
        remember();message(L"撤离已暂停 · 回蓝窗撤离台继续");
    }
    void finishWell(int choice){
        s.wellChoice=choice;remember();
        popup(choice==1?L"潮水往低处走":L"每个日期都有刻线",
              choice==1?L"浅滩复流。你在滑翔翼上解下一枚多余的配重。此后滑翔时耐力消耗降低。":
                         L"档案醒了，导线系回你的腕带。此后脉冲能锁定更远的敌人。",
              L"回到岸上");
    }
    void cancelTide(){
        if(!tideActive())return;
        std::erase_if(enemies,[](const Enemy& e){return e.id>=TideRaidersFirst&&e.id<=TideRaidersLast;});
        tide={};
        message(L"本轮邮路已中止 · 回起点可重试");
    }
    void beginCourier(){
        s.hp=s.shield=100;
        remember();
        tide={};tide.escort=true;tide.leg=1;tide.courier=courierWaypoint(0);
        message(L"跟着鹭灯 · 保持在十米内");
    }
    void beginTideFlight(){
        s.at=locate(tideStops()[6]);s.stamina=100;
        yaw=facing=PI*.5f;vy=0;grounded=true;
        gliding=climbing=swimming=false;dash=0;
        remember();
        tide={};tide.flight=true;
        message(L"朝前跳跃 · 下落前再按空格");
    }
    void finishTide(int choice){
        s.tideChoice=choice;remember();
        popup(choice==1?L"海图上写了大家的名字":L"岸边的灯都留着",
              choice==1?L"第十九舰收到航图。林照夜给地图留了最后一格，等下一位靠岸的人画上自己的路。":
                         L"林照夜把地图夹在驿站窗边。第一位住民看了很久，把自己每天走的那一段添了进去。",
              L"回到盐海");
    }
    void crossDawn(){
        if(!dawnPassagePending)return;
        dawnPassagePending=false;
        const bool entering=s.chapter==2;
        parkResidents();
        s.chapter=entering?3:2;
        const V berth=dawnFerryPosition(s.chapter,entering?1.f:0.f);
        s.at=berth+(entering?V{-.85f,0,.88f}:V{-.65f,0,-.92f});
        rebuild(true);remember();
        if(entering)dawnIntroduction();
        else if(s.dispatchChoice)popup(L"盐海短波 · 长风角",
            L"第十九舰在西边的迟潮海峡请求引航。维护船还能沿岸送你到长风角应答站。",
            L"去长风角",[this]{travelShore(harborStops()[0]);},L"留在渡口");
        else popup(L"回到盐海",L"旧航志上已经有了这趟渡船的时间。林照夜重新把船缆绕到岸桩上。",L"踏上盐海");
    }
    void finishDawn(int allocation){
        if(s.chapter!=3||s.dawnChoice||!bit(s.dead,RegulatorId)||(allocation!=1&&allocation!=2))return;
        s.dawnChoice=allocation;completeObjective(L"完成折光塔配电");rememberDawnFilm(DawnFilmResult);
        showDawnResult();
    }
    void showDawnResult(){
        const int allocation=s.dawnChoice;
        if(allocation!=1&&allocation!=2)return;
        popup(allocation==1?L"医院的灯先亮了":L"四十六站都亮了",
              allocation==1?L"白芦笙一路跑到三楼，挨个打开走廊上的窗。稍后，其他站的班长回了消息，问第二批电几点到。\n你把任务写在明天的值班纸上。":
              L"每座站都有了一点电。白芦笙把两间病房并到朝东的一层，人们带着被子和病床搬进来。\n她在换班名单末尾加了一行：请下一班核对余量。",
              L"走下折光塔");
    }
    void crossArchive(){
        if(!archivePassagePending)return;
        archivePassagePending=false;
        const bool entering=s.chapter==3;
        parkResidents();
        s.chapter=entering?4:3;
        s.at=entering?ArchiveLiftUpper+V{0,0,1.6f}:ArchiveLiftLower+V{0,0,-.85f};
        rebuild(true);
        if(entering&&!(s.finalArc&ArchiveConsent))rememberArchiveFilm(ArchiveFilmArrival);
        else remember();
        if(entering)archiveIntroduction();
        else popup(L"折光塔 · 下行台",L"白芦笙把工具箱往旁边挪了挪。井边空着一个位置。",L"继续探索");
    }
    void finishArchive(int choice){
        if(s.finalChoice||(choice!=1&&choice!=2))return;
        completeObjective(L"完成档案环交接");
        s.finalChoice=choice;rememberArchiveFilm(ArchiveFilmEnding);
        showArchiveResult();
    }
    void showArchiveResult(){
        const int choice=s.finalChoice;
        if(choice!=1&&choice!=2)return;
        popup(choice==1?L"明天无法重来":L"第一次公开交接",
              choice==1?L"熔炉冷下来，钥匙没了。纪绯羽把事故报告原件装进寄往蓝窗医院的信封。\n「我划掉过谁的名字，他们都能看见了。」":
                         L"四十六站都签收了各自那一份。纪绯羽接过值班表，在最末一行写下自己的名字。\n「轮到我值班，也一样。有人没答复，就等。」",
              L"去海边听第一声船笛");
    }
    bool returnBoatAvailable() const{
        return s.finalChoice&&(s.finalArc&ArchiveEpilogueSeen);
    }
    const Stop* archiveLettersRoute() const{
        if(!returnBoatAvailable()||(s.finalArc&(ArchiveLettersTaken|ArchiveLettersSealed))!=ArchiveLettersTaken)return nullptr;
        const auto& posts=archiveLetterStops();
        const uint32_t replies=s.finalArc&ArchiveBothReplies;
        if(s.chapter==4)return replies==ArchiveBothReplies?&posts[0]:&returnBoatStops()[1];
        if(s.chapter!=3)return nullptr;
        if(replies==ArchiveBothReplies)return &returnBoatStops()[0];
        if(!replies)return horizontal(s.at,locate(posts[1]))<=horizontal(s.at,locate(posts[2]))?&posts[1]:&posts[2];
        return replies==ArchiveWardReply?&posts[2]:&posts[1];
    }
    const Stop* archiveSeaExit122() const{
        // A short, local courtesy guide, never a new objective or saved route.
        if(preview||s.chapter!=4||!returnBoatAvailable()||!(s.finalArc&ArchiveLettersSealed)||
           saveFailed||rescue.active||witness.active())return nullptr;
        const auto& boat122=returnBoatStops()[1];
        const auto& desk122=archiveLetterStops()[0];
        if(std::abs(s.at.z-desk122.z)>4.3f||s.at.x<std::min(boat122.x,desk122.x)-2.f||
           s.at.x>std::max(boat122.x,desk122.x)+2.6f||horizontal(s.at,locate(boat122))<3.25f)return nullptr;
        return &boat122;
    }
    const wchar_t* archiveSeaArrival122() const{
        if(s.finalArc&ArchiveLettersSealed)return L"回信和原件都入了同一柜。沿海廊走还能去投信台重读，也可以留在岸上走走。";
        switch(s.finalArc&ArchiveBothReplies){
        case ArchiveBothReplies:return L"你把两只防水袋拎下船。沿海廊到投信台，把两封回信和原件放进同一档。";
        case ArchiveWardReply:return L"蓝窗那封已经拿到。乘客原声还没送到换班亭，投信台暂不能合卷。下次船还从这里开。";
        case ArchiveWatchReply:return L"换班亭那封已经拿到。交接单还没交给白芦笙，投信台暂不能合卷。下次船还从这里开。";
        default:return L"两份原件还在防水袋里，回信一封也没收。准备好了，再乘船去晨昏带。";
        }
    }
    void openArchiveLetters(const Stop& post){
        if(post.index==0){
            if(s.finalArc&ArchiveLettersSealed){
                std::wstring filed122=s.finalChoice==1?
                    L"两张回信与原件一起入柜。晚到的一分钟和恢复的名字都能查到。":
                    L"两张回信列入下次听证。没人到场的栏还空着，由本人回来再签。";
                filed122+=saveFailed?L"\n存档还没写好，可以在暂停菜单重试。":
                    L"\n把册子放回柜里。想离岸时，沿海廊回海边接驳口。";
                popup(post.title,filed122,L"合上档案");
            }else if(!(s.finalArc&ArchiveLettersTaken)){
                popup(post.title,post.lines,L"带上两份证词",[this]{s.finalArc|=ArchiveLettersTaken;remember();},L"稍后再来");
            }else if((s.finalArc&ArchiveBothReplies)==ArchiveBothReplies){
                popup(post.title,L"摊开两封回信：交接簿里保留了原来的时刻，班簿上补回了那个名字。它们和原件都在投信台上。",
                    L"合卷存档",[this]{
                        if(s.chapter!=4||!returnBoatAvailable()||(s.finalArc&(ArchiveLettersTaken|ArchiveBothReplies|ArchiveLettersSealed))!=(ArchiveLettersTaken|ArchiveBothReplies))return;
                        s.finalArc|=ArchiveLettersSealed;completeObjective(L"两塔的回信");remember();
                    },L"稍后再合");
            }else{
                popup(post.title,(s.finalArc&ArchiveWardReply)?L"蓝窗的回信到了。换班亭还等着那段乘客原声。":
                    (s.finalArc&ArchiveWatchReply)?L"换班亭的回信到了。还有一份交接记录要送到蓝窗。":
                    L"先到晨昏带。两处都收齐了，再搭接驳船把回信带回来。",L"离开投信台");
            }
            return;
        }
        const bool ward=post.index==1;
        const uint32_t receipt=ward?ArchiveWardReply:ArchiveWatchReply;
        if(s.finalArc&receipt){
            popup(post.title,ward?L"蓝窗已经封好回信。原来慢掉的那一分钟还留在纸上。":
                L"值班员把新写的名字挂在留声台边。下次换班时大家都能看到。",L"继续走");
            return;
        }
        const wchar_t* response=ward?
            (s.dawnChoice==2?L"白芦笙在合并后的病房找来一本旧簿。她把「晚到一分钟」原样抄进去，旁边写上病人接诊的时间。":
                L"白芦笙借着三楼恢复的灯，找到那一班的原稿。她在划线处补写「已接诊」，时间一笔也没改。"):
            (s.dawnChoice==2?L"换班亭用节电的功率把原声放了一遍。有人听出自己的名字，取了笔，亲手写回班簿。":
                L"换班亭还靠备用灯。值班员关掉一盏省电，放完那段原声，把听到的名字写回班簿。");
        std::wstring handoff120=response;
        if(s.finalArc&(ward?ArchiveWatchReply:ArchiveWardReply))
            handoff120+=ward?L"\n白芦笙看见班簿上的签名，把交接单折好，和那张回信并排放进袋里。":
                L"\n值班员看了一眼接诊的时间，把新签的那一页折好，轻轻塞进另一只袋子。";
        popup(post.title,handoff120,L"收下地方回信",[this,receipt]{
            s.finalArc|=receipt;remember();
            if(!saveFailed)message((s.finalArc&ArchiveBothReplies)==ArchiveBothReplies?
                L"回信已齐 · 到曙线接驳口乘船":receipt==ArchiveWardReply?
                L"蓝窗已接诊 · 把原声送到换班亭":L"名字已归还 · 把交接单送到蓝窗");
        });
    }
    void crossReturnBoat(int expectedOrigin123=0){
        const int origin123=s.chapter;
        if((origin123!=3&&origin123!=4)||!returnBoatAvailable()||(expectedOrigin123&&origin123!=expectedOrigin123)){
            message(L"这班接驳已经变动 · 请到本岸接驳口重新登船");return;
        }
        if(rescue.active||witness.active()){
            message(rescue.active?L"先暂停或完成当前转运，再乘接驳船":L"先结束手上的证词护送，再乘接驳船");return;
        }
        const auto& start123=returnBoatStops()[origin123-3];
        const V pier123=locate(start123);
        if((!preview||expectedOrigin123)&&(horizontal(s.at,pier123)>=3.15f||std::abs(s.at.y-pier123.y)>=3.1f)){
            message(L"请靠近本岸接驳口再登船");return;
        }
        Save arrival123=s;
        arrival123.chapter=origin123==3?4:3;
        const auto& landing=returnBoatStops()[arrival123.chapter-3];
        const float landZ123=landing.z+2.05f;
        arrival123.at={landing.x,floorAt(arrival123.chapter,landing.x,landZ123),landZ123};
        // Do not reset the playable shore, update the in-memory checkpoint,
        // or launch the crossing until the ordinary archive write succeeds.
        arrival123.shipDeck=ShipDeck::Lower;
        if(!preview&&!storeCheckpoint(arrival123)){
            popup(start123.name,L"靠岸位置没有写进存档。船未开，你和已收的回信还在原来的渡口。",
                L"再试登船",[this,origin123]{crossReturnBoat(origin123);},L"留在这里");
            return;
        }
        if(!preview)saveFailed=retryable105=false;
        s=arrival123;
        rebuild();
        checkpoint=s;
        returnBoatRequested=true;
        if(s.chapter==4&&(s.finalArc&ArchiveLettersTaken)){
            popup(landing.name,archiveSeaArrival122(),L"踏上岸");
            return;
        }
        if(s.chapter==3&&archiveLettersRoute()){
            const auto pair120=s.finalArc&ArchiveBothReplies;
            const wchar_t* note120=pair120==ArchiveBothReplies?
                L"两封回信还在袋中。想合卷时，从这里乘船回档案环。":
                pair120==ArchiveWardReply?
                L"蓝窗的回信封好了。只剩一件事：把那段原声送到换班亭。":
                pair120==ArchiveWatchReply?
                L"班簿上有了名字。交接单还在你手里，去蓝窗找白芦笙。":
                L"远处传来报班声，医院也亮着灯。原声去换班亭，交接单去蓝窗，先去哪里都行。";
            popup(landing.name,note120,L"踏上岸");
            return;
        }
        popup(landing.name,s.chapter==3?
            L"渡口还亮着。白芦笙托值班员把今晚的钥匙留在门上。":
            L"缆绳搭上岸桩。档案环的灯再亮一阵，就轮到下一班。",L"踏上岸");
    }
    bool shipOrderVisible(const Stop& stop) const{
        if(s.chapter!=1||aboardRecall())return false;
        if(stop.index==0)return bit(s.crew,0);
        if(!(s.side&ShipOrderStarted))return false;
        if(stop.index==1)return true;
        if(stop.index==2)return s.reactor!=0;
        return s.reactor&&(s.side&ShipOrderLogs)==ShipOrderLogs;
    }
    const Stop* shipOrderRoute() const{
        if(s.chapter!=1||aboardRecall()||!(s.side&ShipOrderStarted)||(s.side&ShipOrderResult))return nullptr;
        const auto& stops=shipOrderStops();
        if(!(s.side&ShipOrderWardLog))return &stops[1];
        if(!s.reactor)return nullptr;
        return &stops[(s.side&ShipOrderControlLog)?3:2];
    }
    bool shipOrderEchoOnPad() const{
        return trace.state==TraceState::Playing&&horizontal(trace.at,ShipOrderEchoPad)<1.25f&&
            std::abs(trace.at.y-ShipOrderEchoPad.y)<1.25f;
    }
    std::wstring bridgeReunionLines() const{
        std::wstring body=s.finalChoice==1?
            L"舰桥的投影早已熄灭。重置钥匙熔毁了，旧航志还在。":
            L"舰桥的投影早已熄灭。重置钥匙由众站共管，旧航志还在。";
        if(s.side&BridgeSignalRead)body+=bit(s.crew,0)?
            L"\n林照夜：「你留过一句『请把门留开』。看，咱们就是从这儿回来的。」":
            L"\n你记得导光器里的那行字。「请把门留开。」";
        if((s.crew&255)==255)body+=L"\n你挨个点了名。八个人，八声「到」。";
        if(s.side&ShipOrderSigned)body+=L"\n撤离广播后面，能听见姚苇报出自己的名字。";
        else if(s.side&ShipOrderSealed)body+=L"\n闭舱时间已经公开。要不要放出原声，留给姚苇决定。";
        else if((s.side&ShipOrderLogs)==ShipOrderLogs)body+=L"\n两份底稿齐了。去撤离留声台，决定怎么交接。";
        else if(bit(s.crew,0)&&!(s.side&ShipOrderStarted))body+=L"\n林照夜：「下层后舱有只停走的计时器。陪我去听听？」";
        body+=L"\n从舰首栈桥可以步行回盐海。";
        return body;
    }
    void inspectShipOrder(const Stop& stop){
        if(stop.index==0){
            popup(stop.title,(s.side&ShipOrderSigned)?L"林照夜：「原来的铃坏了。现在放到这一段，先听见的是姚苇报名字。」":
                (s.side&ShipOrderSealed)?L"林照夜：「闭舱时间写清楚了。要放那段录音，先问过姚苇。」":
                (s.side&ShipOrderLogs)==ShipOrderLogs?L"林照夜：「原声和接令时间都在了。去舰桥的撤离留声台吧。」":
                (s.side&ShipOrderWardLog)?(s.reactor?L"林照夜：「姚苇说再等四十秒。去隔舱接令盘核对一下指令。」":
                    L"林照夜：「姚苇说再等四十秒。先重启主机，过了隔舱门再看接令盘。」"):
                (s.side&ShipOrderControlLog)?L"林照夜：「我想听听门里的人说了什么。去医务舱录音匣，让回声留在黄线里。」":
                s.finalChoice?L"林照夜：「计时器比封舱指令慢了四十七秒。第二遍铃响后，门里还有人敲。」\n「去动力舱找录音匣。站在黄线里录回声，等它重放，再去碰读头。」":stop.lines,
                s.side&ShipOrderStarted?L"继续调查":L"调查这四十七秒",[this]{
                    if(s.side&ShipOrderStarted)return;
                    s.side|=ShipOrderStarted;remember();
                });
            return;
        }
        if(stop.index<3){
            const uint32_t flag=shipOrderFlags(stop.index);
            if(s.side&flag){popup(stop.title,stop.lines,L"合上记录");return;}
            if(stop.index==1&&!shipOrderEchoOnPad()){
                message(L"双人校验 · 让回声分身留在黄线内");
                return;
            }
            s.side|=flag;remember();
            burst(locate(stop)+V{0,.95f,0},stop.color,22);
            popup(stop.title,stop.lines,L"带走副本");
            return;
        }
        if(s.side&ShipOrderResult){
            popup(stop.title,(s.side&ShipOrderSigned)?
                L"撤离广播之后接着姚苇的原声。「我叫姚苇。」\n在那一栏，你终于听到一个人自己报了名字。":
                L"公开的副本只记舱门状态和闭舱时间。姚苇的原声单独封存，等他自己决定是否公开。",L"合上记录");
            return;
        }
        popup(stop.title,s.finalChoice?(bit(s.crew,1)?
            L"许知弦：「两份记录都在。把姚苇的声音接在旧广播后面，谁来都能听见。」\n「也可以只公开闭舱时间。让他自己决定哪天开口。」":
            L"两份记录都在。把原声接在旧广播后面，所有人都能听见姚苇的求救。\n也可以只公开闭舱时间，等姚苇自己决定谁能听。"):
            bit(s.crew,1)?stop.lines:L"两份副本证明门里还有人。把原声随撤离广播发出去，所有人都能听见姚苇的声音。也可以只公开闭舱时间，把原声留给他自己决定。",
            L"随撤离广播公开原声",[this]{finishShipOrder(ShipOrderSigned);},
              L"公开时间线，封存原声",[this]{finishShipOrder(ShipOrderSealed);});
    }
    void finishShipOrder(uint32_t choice){
        if((choice!=ShipOrderSigned&&choice!=ShipOrderSealed)||
            !shipOrderVisible(shipOrderStops()[3])||(s.side&ShipOrderResult))return;
        s.side|=choice;completeObjective(L"钟响以前");remember();
        burst(locate(shipOrderStops()[3])+V{0,.95f,0},{.94f,.72f,.45f},33);
    }
    void offerArchiveFarewell(){
        const bool heard=(s.finalArc&ArchiveEpilogueSeen)!=0;
        popup(L"不复写的海",bit(s.crew,0)?L"林照夜在岸边让出一个位置。海面上有船正等港灯。":
            L"岸边还空着一个位置。海面上有船正等港灯。",
            heard?L"重听第一声船笛":L"听第一声船笛",[this]{
                if(!(s.finalArc&ArchiveEpilogueSeen)){s.finalArc|=ArchiveEpilogueSeen;rememberArchiveFilm(ArchiveFilmHorn);}
                archiveFarewellRequested=true;
            },L"翻看各地回信",[this]{archiveEpilogue();});
    }
    void archiveEpilogue(){
        std::wstring after=s.finalChoice==1?L"熔炉冷了。时钟继续走，刻度上再也没有返回刻度零的按钮。":
                                            L"第一次听证会有人缺席。纪绯羽照着新规把议程推迟，自己留下收拾空椅。";
        after+=s.ending==2?L"\n来自盐海的广播报出了名字和日期。":L"\n盐海岸边还有人在等一盏灯。他们现在知道去哪里找值夜的人。";
        after+=s.dawnChoice==2?L"\n四十六站又报了一次读数。白芦笙在一层病房核对下一班的用电量。":
            L"\n三楼的窗开着。白芦笙把停电日历翻到第二天，门上还贴着各站的来信。";
        if(s.side&BridgeSignalRead)after+=L"\n你把舰桥导光器读出的那张签条钉到了新门旁。最后一行是：给下一轮的我，请把门留开。";
        if(s.side&ShipOrderResult)after+=s.side&ShipOrderSigned?
            L"\n档案馆每天播放一次余响号的原声。第一排的位置留给片段里报过名字的人。":
            L"\n余响号的闭舱时间写在展板上。来取原声的人把手按在听筒上，报了自己的名字。";
        if(s.side&ShoreRadioResult)after+=s.side&ShoreRadioPublic?
            L"\n第七码头把频道牌搬到舷梯外。第一个用它求助的人，后来成了修伞匠。":
            L"\n第七码头的接班人先报天气。频道那头的人答了一声，窗上还留着雾。";
        if(s.reply)after+=s.reply==1?L"\n你认出了那封写给自己的信，然后把它收进外衣内袋。":
                                   L"\n等船的人读完了信，轮流在背面写下自己的名字。";
        if(s.tideChoice)after+=s.tideChoice==1?L"\n第十九舰沿回潮驿站公布的路线靠岸，带来一袋新灯芯。":
                                               L"\n回潮驿站的灯还亮着。白石居民把第一张署名海图送上了船。";
        if(s.wellChoice)after+=s.wellChoice==1?L"\n潮井下游架起了第一座浅滩望台。":L"\n盐海的水位记录和这一轮的日期一起送到岸上。";
        if(s.relayDone&(ArchiveRelayNorth|ArchiveRelaySouth))after+=L"\n档案环送来了恢复的住民记录。交接表上多了一栏，由本人签名。";
        if(s.rescueStage==4)after+=s.rescueRoute==1?L"\n蓝窗的三位病人已从西堤抵达北岸。":L"\n蓝窗的三位病人已乘内轨抵达北岸。";
        if(s.dispatchChoice)after+=s.dispatchChoice==1?
            L"\n匿名撤离路线贴在候船厅。交接单上的名字，由各人自己保管。":
            L"\n三封交接单原件已经送回。值班人把登记栏留给了他们。";
        if(s.harborArrived)after+=s.harborBerth==1?
            L"\n第十九舰泊在东侧外滩，第一箱补给已沿岸送达。":L"\n第十九舰泊在西侧背风处，来领信的人走下了舷梯。";
        if(s.riftChoice)after+=s.riftChoice==1?L"\n玻璃风谷的风表已经公开，下一班的船开始按新时刻走。":
            L"\n玻璃风谷把风表交给了夜班，报告末尾第一次留出了更正栏。";
        if(s.witnessChoice)after+=s.witnessChoice==1?
            L"\n许知弦在听证记录里保留了落雨声和第一下敲门声。这一次，缺字的地方仍然缺着。":
            L"\n许知弦把原录音带锁进返声厅。两把椅子一直空着，当事人回来就可以坐下。";
        if(s.recallChoice)after+=s.recallChoice==1?
            L"\n宁澈每晚把余响号的返航灯留到最后。有人已经带孩子走过第一次启航的路。":
            L"\n余响号只维持记录器的电源。宁澈每次收到新录音，都把说话人的日期原样留下。";
        popup(L"尾声 · 第一声船笛",std::move(after),L"收起回信");
    }
    bool recallAvailable() const{return s.ending&&bit(s.archive,3);}
    bool aboardRecall() const{return s.chapter==1&&s.recallOpened&&s.recallAboard;}
    bool firstEngineGuardHudScope151() const{return engineGuardStage();}
    bool recallAligned() const{return s.recallGrid==RecallTarget;}
    bool recallEchoReady() const{
        return trace.state==TraceState::Playing&&horizontal(trace.at,RecallEchoPad)<1.55f&&std::abs(trace.at.y)<1.5f;
    }
    const Stop* recallRoute() const{
        const auto& sites=recallStops();
        if(s.recallChoice)return &sites[1];
        if(recallAligned())return &sites[5];
        const int voice=s.recallGrid[2];
        if(voice>RecallTarget[2]||(voice<RecallTarget[2]&&s.recallGrid[1]>0))return &sites[3];
        return &sites[2];
    }
    void cancelWitness(){
        if(!witness.active())return;
        witness={};
        message(L"本次携送已结束 · 可回原试听机再取一份");
    }
    const Stop* witnessRoute() const{
        if(s.chapter!=4||s.witnessChoice||!(s.witnessFlags&WitnessOpen))return nullptr;
        if(witness.active()||(s.witnessFlags&WitnessBoth)==WitnessBoth)return &witnessStops()[0];
        const Stop* closest=nullptr;
        float nearest=9999.f;
        for(int branch=0;branch<2;branch++){
            if(s.witnessFlags&witnessDelivery(branch))continue;
            const Stop& stop=bit(s.finalRecords,branch)?witnessStops()[branch+1]:archiveStops()[5+branch];
            const float distance=horizontal(s.at,locate(stop));
            if(distance<nearest){closest=&stop;nearest=distance;}
        }
        return closest;
    }
    void beginCourse(){
        if(s.chapter!=2||arena.active||tideActive()||horizontal(s.at,locate(sideStops()[1]))>=3.5f)return;
        trial={true,0,0};s.stamina=100;
        message(L"追光航线 · 穿过第一道光环");
    }
    void cancelCourse(){if(trial.active){trial={};message(L"本轮航线结束，可从起点重试");}}
    void returnToCourse(){
        s.at=locate(sideStops()[1]);vy=0;grounded=true;gliding=climbing=swimming=moving=false;dash=0;
        target=&sideStops()[1];trial={};interact(*target);
    }
    void writeReply(int recipient){
        s.reply=recipient;remember();
        popup(L"林照夜收下了信",recipient==1?
              L"林照夜：「他如果问是谁写的，我就让他先读最后一句。」\n你在末尾补了一句：今天的我，已经认得你了。":
              L"林照夜：「到了码头，我会一个个叫他们来领信。」\n你松开手，掌心的秒针仍在往前走。",
              L"把信交给她");
    }
    void offerEchoTrial(){
        popup(L"守钟试炼 · 回声协战",L"三波守卫中，用回放斩击命中三次，并让一名守卫追击回声。\n"
            L"按 V 后移动并用 J 斩击。回放开始时，向另一侧拉开位置。完成配合目标后清场。",
            L"开始协战",[this]{beginArena(true);},L"先去探索");
    }
    void beginArena(bool echoChallenge=false){
        if(s.chapter!=2||trial.active||arena.active||drill.active||tideActive())return;
        const float startRadius=echoChallenge?15.5f:3.5f;
        if(horizontal(s.at,locate(sideStops()[4]))>=startRadius){
            message(L"回到守钟试炼圈，再开始挑战");return;
        }
        arena={true,0.f,0.f,1};s.shield=100;s.stamina=100;
        arena.echoChallenge=echoChallenge;
        if(echoChallenge)trace={};
        spawnArenaWave();
        if(echoChallenge)message(L"回声协战 · 分身命中三次，引开一次守卫");
    }
    void beginDefenseDrill(){
        if(s.chapter!=2||arena.active||trial.active||tideActive())return;
        const V station=defenseFloor();
        const V dummy{station.x,surface(station.x,station.z+2.45f),station.z+2.45f};
        std::erase_if(enemies,[](const Enemy& enemy){return enemy.id==DefenseDummyId;});
        Enemy targetUnit{dummy,dummy,DefenseDummyId,150,150};
        targetUnit.simulated=true;targetUnit.recovery=1.45f;
        enemies.push_back(targetUnit);
        drill={true,false,0};s.at=station;s.stamina=100;
        yaw=facing=0;grounded=true;gliding=climbing=swimming=false;vy=0;
        guard=guardDelay=dash=dashDelay=precision=riposte=0;
        blade={};defense={};attackBuffer=0;
        message(L"守钟演练 · 金色提示出现时按 K");
    }
    void closeDefenseDrill(){
        if(!drill.active)return;
        std::erase_if(enemies,[](const Enemy& unit){return unit.id==DefenseDummyId;});
        drill={};
    }
    static const wchar_t* missingEchoSource(unsigned mask){
        if(!bit(mask,0))return L"空白档案馆的脚步声";
        if(!bit(mask,1))return L"沉没邮局的信";
        if(!bit(mask,2))return L"盐玻璃井的呼吸声";
        return L"逆潮天线的潮声";
    }
    const wchar_t* beaconEvidence() const{
        if(!bit(s.echo,0))return bit(s.crew,2)?
            L"沈见潮：「档案柜那页还空着。听见呼吸了，名字慢慢找。」":
            L"主角：「档案柜那页还空着。我先把这段呼吸留下。」";
        if(!bit(s.echo,1))return bit(s.crew,1)?
            L"许知弦：「还没有投递回执。我在名单上写『待回』。」":
            L"主角：「没有投递回执，先别替他们签收。」";
        if(!bit(s.echo,2))return bit(s.crew,0)?
            L"林照夜：「救生舱的录音还没取回来。那一格先空着。」":
            L"主角：「救生舱的录音还没取回来。我想听听，没醒时我怎么呼吸。」";
        if(!bit(s.echo,3))return bit(s.crew,2)?
            L"沈见潮：「天线要是还有电，等想说话的人自己按键。」":
            L"主角：「天线要是还有电，就给想回答的人留着。」";
        return bit(s.crew,3)?L"程回音：「脚步、信、呼吸、潮声。齐了。这回咱们先报声平安。」":
            L"主角：「脚步、信、呼吸、潮声。四段都在。该我回一声了。」";
    }
    const wchar_t* beaconFilmLine() const{
        if(!bit(s.echo,0))return bit(s.crew,2)?L"沈见潮：档案柜那一格，我替你留着。":L"主角：档案柜那一格，等我回来填。";
        if(!bit(s.echo,1))return bit(s.crew,1)?L"许知弦：投递回执缺一份。先按原样录。":L"主角：投递回执，等收信的人自己写。";
        if(!bit(s.echo,2))return bit(s.crew,0)?L"林照夜：救生舱那段还没取回来。等灯稳了，我陪你去。":L"主角：等灯稳了，我再去找救生舱那段录音。";
        if(!bit(s.echo,3))return bit(s.crew,3)?L"程回音：天线那路留着。谁想回答，谁来按键。":L"主角：天线那路先留着。有人想说话，就接进来。";
        return bit(s.crew,3)?L"程回音：四段都进来了。报声平安吧，把回线留开。":L"主角：四段都进来了。听得见吗？我还在。";
    }
    const wchar_t* beaconReceipt() const{
        if(s.ending==1)return L"盐海各岸的灯分开亮了。第十一舰等最后一盏亮起，才发来维护船的频率。";
        if(s.ending==2)return L"余响号用你上传的日期呼叫了第十一舰。维护船把那一天写进了应答。";
        return L"";
    }
    void showBeaconResult(){
        if(s.ending==1)popup(L"一盏灯晚亮了三分钟",L"值夜人收好拨盘。各岸的灯，往后都由岸上的人自己点。\n往北去南岸电台，听听最后一盏灯亮起时，谁回了话。",L"继续盐海旅程");
        else if(s.ending==2)popup(L"舰桥收到了今天",L"余响号回传了今天的日期。有人把它写在了舱门背面。\n往北去南岸电台，听听两艘舰的应答。",L"继续盐海旅程");
    }
    void end(int choice){
        if(s.ending||countBits(s.echo)<3||(choice!=1&&choice!=2))return;
        s.ending=choice;
        s.beaconIntroPending=!preview&&s.chapter==2;
        completeObjective(L"回应潮汐信标");remember();
        showBeaconResult();
    }
    bool clearPath(V a,V b) const{
        if(s.chapter==1&&a.y!=b.y){
            const float crossing=(ShipLookoutHeight-ShipLookoutSlab-a.y)/(b.y-a.y);
            if(crossing>0.f&&crossing<1.f){
                const V p=mix(a,b,crossing);
                if(ShipLookout.contains(p.x,p.z))return false;
            }
        }
        for(int i=1;i<7;i++){V p=mix(a,b,i/7.f);if(!walk(p.x,p.z)||(s.chapter>=2&&floorAt(s.chapter,p.x,p.z)>p.y+1.45f))return false;}
        return true;
    }
    Enemy* nearest(float range,bool front=false){
        Enemy* hit=nullptr;V dir{std::sin(facing),0,std::cos(facing)};
        for(auto& e:enemies){
            V delta=e.at-s.at;float d=std::hypot(delta.x,delta.z);
            if(e.hp<=0||d>=range||std::abs(delta.y)>3||!clearPath(e.at,s.at)||(front&&dot(unit({delta.x,0,delta.z}),dir)<-.32f))continue;
            hit=&e;range=d;
        }
        return hit;
    }
    void burst(V at,V color,int count){
        for(int i=0;i<count;i++){
            auto seed=uint32_t(time*10000)+uint32_t(i*613+effects.size()*97);
            float angle=rand01(seed)*2*PI,speed=.8f+rand01(seed+2)*4,life=.24f+rand01(seed+3)*.37f;
            effects.push_back({at,{std::sin(angle)*speed,.55f+rand01(seed+4)*3.7f,std::cos(angle)*speed},color,life,life,.035f+rand01(seed+5)*.09f});
        }
    }
    void recordContact(CombatKind kind,CombatSource source,int enemyId,V from,V to,float height,
                       float inset,float damage=0.f,float shieldUsed=0.f){
        auto& mark=combatContacts[combatSerial%combatContacts.size()];
        mark={};
        mark.serial=++combatSerial;mark.kind=kind;mark.source=source;mark.enemyId=enemyId;
        mark.time=time;mark.damage=damage;mark.shield=shieldUsed;
        mark.duration=kind==CombatKind::Miss?.16f:source==CombatSource::Support?.17f:
            kind==CombatKind::Hit?.21f:kind==CombatKind::Parry?.24f:.28f;
        const V delta{to.x-from.x,0,to.z-from.z};
        mark.direction=length(delta)>.0001f?unit(delta):
            V{std::sin(facing),0,std::cos(facing)}*(source==CombatSource::Enemy?-1.f:1.f);
        mark.origin=from;
        mark.at=to+V{0,height,0}-mark.direction*inset;
    }
    void hit(Enemy& e,float dmg,float stun,FinishSource source=FinishSource::Blade,V origin={},int echoPhase=0,
             bool fromCrew=false){
        if(e.hp<=0||e.id==DefenseDummyId)return;
        const float priorHP=e.hp;
        // Read the result after shields, phase limits and lethal overkill. The
        // existing hit counter also counts blocked attempts and cannot drive art.
        const bool landed=resolveHit(e,dmg,stun,source,origin,echoPhase);
        const float lost=std::max(0.f,priorHP-std::max(0.f,e.hp));
        const CombatSource cause=fromCrew?CombatSource::Support:source==FinishSource::Echo?CombatSource::Echo:
            source==FinishSource::Parry?CombatSource::Parry:source==FinishSource::Pulse?CombatSource::Pulse:
            source==FinishSource::Spell?CombatSource::Spell:CombatSource::Blade;
        const V contactOrigin=fromCrew||cause==CombatSource::Echo?origin:s.at;
        recordContact(landed?CombatKind::Hit:CombatKind::Blocked,cause,e.id,contactOrigin,e.at,
            fromCrew?.87f:e.boss?1.48f:1.16f,landed?.21f:.61f,lost);
    }
    bool resolveHit(Enemy& e,float dmg,float stun,FinishSource source,V origin,int echoPhase){
        if(e.id==BridgeGuardId){
            if(bridge.shielded())return false;
            const float boundary=e.maxHp*BridgePhaseHealth;
            if(!bridge.phase&&e.hp-dmg<=boundary){
                bridge.phase=true;e.hp=boundary;e.charge=0;e.stun=.73f;e.recovery=.42f;e.flash=.26f;
                burst(e.at+V{0,1.5f,0},{1,.62f,.31f},36);
                message(L"时钟护盾展开 · 两侧导光器可解除护盾");
                return true;
            }
        }
        if(e.id==RiftKeeperId&&riftKeeperShielded(e)){
            if(e.flash<=0){e.flash=.13f;burst(e.at+V{0,1.7f,0},{.59f,.91f,1},6);}
            return false;
        }
        if(e.id==DispatchKeeperId&&dispatchShielded()){
            if(e.flash<=0){
                e.flash=.16f;
                burst(e.at+V{0,1.35f,0},{.77f,.55f,1},6);
            }
            return false;
        }
        if(e.id==CaptainId){
            if(captainShielded())return false;
            const uint32_t next=!(s.finalArc&ArchiveSeal)?ArchiveSeal:!(s.finalArc&ArchiveLast)?ArchiveLast:0;
            const float limit=e.maxHp*(next==ArchiveSeal?.65f:.31f);
            if(next&&e.hp-dmg<=limit){
                e.hp=limit;e.charge=0;e.stun=.67f;e.flash=.24f;e.recovery=0;
                s.finalArc|=next;
                if(next==ArchiveLast)rememberArchiveFilm(ArchiveFilmOverload);
                else remember();
                burst(e.at+V{0,1.2f,0},next==ArchiveSeal?V{1,.80f,.40f}:V{.87f,.54f,1},40);
                message(next==ArchiveSeal?L"镜甲闭合 · 等金色刀光，再按 K":L"控制环超载 · 突刺与双扇扫击");
                return true;
            }
        }
        if(e.id==RegulatorId){
            if(regulatorShielded())return false;
            const float barrier=e.maxHp*DawnShellHealth;
            if(!(s.dawn&DawnPhase)&&e.hp-dmg<=barrier){
                e.hp=barrier;e.stun=.65f;e.charge=0;e.flash=.28f;
                s.dawn|=DawnPhase;remember();
                burst(e.at+V{0,1.25f,0},{.68f,.58f,1.f},28);
                message(L"检制器闭合 · 用 F 点亮两座棱镜");
                return true;
            }
            const float overload=e.maxHp*DawnOverloadHealth;
            if(!(s.dawn&DawnOverload)&&e.hp-dmg<=overload){
                e.hp=overload;e.charge=0;e.stun=.64f;e.recovery=0;e.flash=.30f;
                s.dawn|=DawnOverload;rememberDawnFilm(DawnFilmOverload);
                burst(e.at+V{0,1.6f,0},{.50f,.70f,1.f},38);
                message(L"检制器超载 · 橙线先扫，蓝色虚线稍后回扫");
                return true;
            }
        }
        const bool crossed=e.boss&&e.hp>e.maxHp*.5f&&e.hp-dmg<=e.maxHp*.5f&&e.hp>dmg;
        e.hp-=dmg;e.flash=.17f;e.stun=std::max(e.stun,stun);if(stun>.2f)e.charge=0;
        if(arena.active&&arena.echoChallenge&&isArenaEnemy(e)&&source==FinishSource::Echo)
            arena.echoHits=std::min(3,arena.echoHits+1);
        burst(e.at+V{0,1.1f,0},{1,.77f,.41f},e.hp<=0?25:8);
        // A later enemy hit can interrupt this frame before updateRescue runs.
        if(e.hp<=0&&rescue.active&&rescue.ambush&&isRescueRaider(e)&&
           std::none_of(enemies.begin(),enemies.end(),[](const Enemy& foe){return isRescueRaider(foe)&&foe.hp>0;}))
            clearRescueAmbush();
        if(e.hp<=0&&!e.simulated){
            const bool lastEngineGuard=e.id>=2&&e.id<=4&&!(s.dead&(1u<<e.id))&&engineGuardStage();
            s.dead|=1u<<e.id;
            if(lastEngineGuard&&(s.dead&28u)==28u)engineClearPending=true;
            if(e.id==BridgeGuardId){
                bridge.echoTimer=0;completeObjective(L"击败舰桥代理");rememberBridgeMilestone();message(L"舰桥代理离线 · 与舰桥主控交互");
            }
            if(e.id==RegulatorId){
                regulator.echoTimer=0;regulator.shutdownAt=e.at;
                rememberDawnFilm(DawnFilmStop);message(L"检制器离线 · 回塔基分配电力");
            }
            if(e.id==CaptainId){
                const bool echo=source==FinishSource::Echo;
                archiveFinish={source,s.at,e.at,echo?origin:s.at,std::clamp(echo?echoPhase:combo,1,3)};
                rememberArchiveFilm(ArchiveFilmFinish);message(L"纪绯羽放下了剑 · 回控制环签名");
            }
        }
        if(crossed&&e.id!=RegulatorId&&e.id!=CaptainId&&e.id!=BridgeGuardId){
            e.stun=std::max(e.stun,.85f);e.charge=0;
            burst(e.at+V{0,1,0},{.99f,.41f,.55f},28);
            message(e.id==DispatchKeeperId?L"校验器启动过载 · 留意钟环":
                e.simulated?L"重置残像启动过载 · 留意钟环":L"纪绯羽启动过载 · 留意钟环");
        }
        return true;
    }
    void confirmHit(){hits=hitTime>0?hits+1:1;hitTime=2.2f;}
    void strike(){
        if(swingDelay>0||blade.phase)return;
        combo=comboTime>0?combo%3+1:1;comboTime=.83f;
        blade={combo,0,false};swingDelay=blade.length();pose=blade.length();
        if(Enemy* e=nearest(combo==3?4.1f:3.1f,true))facing=std::atan2(e->at.x-s.at.x,e->at.z-s.at.z);
    }
    void bladeImpact(){
        ++bladeContacts;
        bool caught=false;
        slashes.push_back({s.at,facing,.30f,combo});
        if(trace.state==TraceState::Recording)trace.swings.push_back({trace.elapsed,s.at,facing,combo});
        for(auto& e:enemies){
            if(e.hp<=0||horizontal(e.at,s.at)>(combo==3?4.1f:3.1f)||std::abs(e.at.y-s.at.y)>2.7f||!clearPath(e.at,s.at))continue;
            if(std::abs(wrap(std::atan2(e.at.x-s.at.x,e.at.z-s.at.z)-facing))>(combo==3?2.f:1.27f))continue;
            caught=true;
            hit(e,combo==3?finisherPower():33.f,combo==3?.52f:.14f);
            confirmHit();
        }
        if(!caught){
            slashes.back().missed=true;
            const V tip=s.at+V{std::sin(facing),0,std::cos(facing)}*(combo==3?3.7f:2.75f);
            recordContact(CombatKind::Miss,CombatSource::Blade,-1,s.at,tip,1.02f,0.f);
        }
    }
    V prism(int i) const{float x=i?73.5f:63.f,z=i?65.f:57.f;return {x,surface(x,z),z};}
    bool pulseShoreRadio(){
        const int post=nearbyShoreRadioPost();
        if(post<0)return false;
        if(!shoreRadio.ready(post,time)){
            const float beat=shoreRadio.phase(post,time);
            const bool early=beat<ShoreRadioOpen;
            const float untilGold=(ShoreRadioOpen-beat+(early?0.f:1.f))*ShoreRadioCycle;
            // Debounce a miss without blocking a fresh press on the opening beat.
            // Never queue the failed pulse: recording still requires ready() above.
            pulseDelay=std::min(.15f,untilGold*.5f);
            message(early?L"脉冲发早了 · 金灯亮时可重试":L"脉冲发晚了 · 下次金灯亮时可重试");
            statusTimer=std::clamp(untilGold,.65f,1.8f);
            return true;
        }
        if(!commitShoreRadio124(shoreRadioTone(post))){
            message(post==0?L"听到了西坡回铃，但录音没写入存档 · 金灯亮时可重新收录":
                L"听到了盐脊报时，但录音没写入存档 · 金灯亮时可重新收录");
            return true;
        }
        const V at=locate(shoreRadioStops()[post+1])+V{0,1.4f,0};
        burst(at,{.53f,.94f,.96f},25);
        for(int i=1;i<=9;i++)effects.push_back({mix(s.at+V{0,1.17f,0},at,i/9.f),
            {0,.65f,0},{.48f,.92f,1},.31f,.31f,.085f});
        message((s.side&ShoreRadioTones)==ShoreRadioTones?L"两段呼号已收齐 · 去第七码头值班台":
            post==0?L"西坡回铃已收录 · 去盐脊转发塔":L"盐脊报时已收录 · 去西坡转发塔");
        return true;
    }
    void sendPulse(){
        if(pulseDelay>0)return;
        pulseDelay=.6f;Enemy* e=nearest((bit(s.crew,4)?17.f:13.f)+(s.wellChoice==2?3.5f:0.f));int node=-1;V endPoint;
        float range=e?horizontal(e->at,s.at):13.f;
        if(aboardRecall()){
            for(int i=0;i<3;i++){
                const V port=locate(recallStops()[i+2]);
                if(horizontal(s.at,port)>3.15f||std::abs(s.at.y-port.y)>1.8f)continue;
                transferRecall(i,false);return;
            }
        }
        if(s.chapter==1&&bridge.phase&&!bit(s.dead,BridgeGuardId)&&pulseBridge())return;
        if(s.chapter==2&&pulseShoreRadio())return;
        if(s.chapter==2&&pulseHarbor())return;
        if(s.chapter==2&&pulseRift())return;
        if(s.chapter==2&&pulseWell())return;
        if(s.chapter==2&&pulseTideRelay())return;
        if(s.chapter==3&&pulseDawnBreaker())return;
        if(s.rescueRoute==1&&rescueGateNearby()){
            if(rescueEchoReady())openRescueGate();
            else message(L"先用 V 在牵引踏板留下回声");
            return;
        }
        if(s.chapter>=3&&pulseRegionalRelay())return;
        if(s.chapter==2)for(int i=0;i<2;i++){
            V p=prism(i);float gap=horizontal(p,s.at);
            if(!bit(s.puzzle,i)&&gap<range&&std::abs(p.y-s.at.y)<5.5f&&clearPath(s.at,p)){node=i;range=gap;endPoint=p+V{0,1.8f,0};}
        }
        if(s.chapter==3&&regulatorShielded()){
            range=12.6f;
            for(int i=0;i<2;i++){
                const uint32_t flag=i?DawnPrismRight:DawnPrismLeft;
                V p=dawnPrism(i);float gap=horizontal(p,s.at);
                if(!(s.dawn&flag)&&gap<range&&std::abs(p.y-s.at.y)<4.6f&&clearPath(s.at,p)){
                    node=i;range=gap;endPoint=p+V{0,1.8f,0};
                }
            }
        }
        if(node>=0&&s.chapter==3){
            s.dawn|=node?DawnPrismRight:DawnPrismLeft;
            const bool open=(s.dawn&DawnPrisms)==DawnPrisms;
            if(open)for(auto& foe:enemies)if(foe.id==RegulatorId){foe.charge=0;foe.stun=1.52f;}
            remember();burst(endPoint,{.61f,.88f,1},17);
            message(open?L"棱镜联通 · 护壳打开":L"棱镜点亮 · 还剩一座");
        }
        else if(node>=0){s.puzzle|=1<<node;message(s.puzzle==3?L"两块导光石已联通":L"一块导光石已点亮");}
        else{endPoint=e?e->at+V{0,1.05f,0}:s.at+V{std::sin(facing)*8,1.1f,std::cos(facing)*8};if(e){hit(*e,27,.09f,FinishSource::Pulse);confirmHit();}}
        for(int i=1;i<=14;i++)effects.push_back({mix(s.at+V{0,1.17f,0},endPoint,i/14.f),{0,.4f,0},{.43f,1,.85f},.24f,.24f,.09f});
    }
    void takeHit(Enemy& e,float damage,const V* attackOrigin=nullptr){
        if(dash>0){
            if(dash>=.10f&&precision<=0){
                precision=.59f;s.stamina=std::min(100.f,s.stamina+14);swingDelay=0;
                defense.evadeAt=time;defense.contact=s.at+V{0,.9f,0};
                if(e.id==DefenseDummyId&&drill.lesson==1)drill.passed=true;
                slashes.push_back({s.at,facing,.43f,9});
                message(L"精准闪避 · 耐力回返");
            }
            return;
        }
        if(guard>0){
            const bool breakSeal=e.id==CaptainId&&captainShielded();
            if(breakSeal)s.finalArc|=ArchiveBroken;
            const bool bridgeCounter=e.id==BridgeGuardId&&bridge.shielded();
            if(bridgeCounter)bridge.exposed=1.52f;
            if(e.id==DispatchKeeperId)openDispatchShield();
            guard=0;guardDelay=.45f;swingDelay=0;
            if(e.id!=DefenseDummyId)s.shield=std::min(100.f,s.shield+23);
            blade={};pose=0;riposte=.28f;
            defense.parryAt=time;
            const V offset{e.at.x-s.at.x,0,e.at.z-s.at.z};
            const V incoming=length(offset)<.0001f
                ?V{std::sin(facing),0,std::cos(facing)}:unit(offset);
            defense.bearing=std::atan2(incoming.x,incoming.z);
            defense.contact=s.at+incoming*1.13f+V{0,1.71f,0};
            recordContact(CombatKind::Parry,CombatSource::Enemy,e.id,
                attackOrigin?*attackOrigin:e.at,s.at,1.71f,1.13f);
            if(e.id==DefenseDummyId&&drill.lesson==0)drill.passed=true;
            hit(e,45,breakSeal?1.75f:.92f,FinishSource::Parry);
            confirmHit();precision=.59f;slashes.push_back({s.at,facing,.43f,9});
            burst(s.at+V{0,1.2f,0},{.58f,1,.87f},breakSeal?48:25);
            if(breakSeal){remember();message(L"镜甲破碎 · 现在可以反击");}
            else if(bridgeCounter)message(L"精准格挡 · 时钟护盾暂时停转");
            else if(e.id==DefenseDummyId)message(drill.lesson==0?L"精准格挡 · 反击成功":L"格挡成功 · 试试精准闪避");
            else if(e.hp>0)message(e.stun>0?L"精准格挡 · 敌方硬直":L"精准格挡 · 已挡下攻击");
            return;
        }
        if(e.id==DefenseDummyId){
            message(drill.lesson==0?L"再等一道金光 · 按 K 格挡":L"再试一次 · 金色提示时按 X 或 Ctrl");
            return;
        }
        const float ratio=bit(s.crew,7)?.76f:1.f;
        const float shieldCost=damage*ratio,used=std::min(s.shield,shieldCost);
        const bool absorbed=used==shieldCost;
        const float beforeHP=s.hp;
        s.shield-=used;
        if(!absorbed)s.hp=std::max(0.f,s.hp-(damage-used/ratio));
        recordContact(absorbed?CombatKind::Absorb:CombatKind::Wound,CombatSource::Enemy,e.id,
            attackOrigin?*attackOrigin:e.at,s.at,1.16f,absorbed?.74f:.47f,beforeHP-s.hp,used);
        lastHurt=time;
        const V impact=s.at+V{0,1,0};
        const int shieldSparks=absorbed?7:(used>0?3:0);
        if(shieldSparks)burst(impact,{.5f,1,.78f},shieldSparks);
        if(!absorbed)burst(impact,{1,.29f,.18f},7-shieldSparks);
        if(s.hp<=0&&rescue.active){failRescue(L"主角受伤过重。");return;}
        if(s.hp<=0)popup(L"生命信号中断",L"随后传来休眠舱的解锁声。",L"返回检查点",[this]{
            const double elapsed=s.playSeconds;
            s=checkpoint;s.playSeconds=elapsed;s.hp=s.shield=s.stamina=100;rebuild();
        });
    }
    void cast(){
        if(spellDelay>0||!canTrace())return;
        if(archiveMastActive(1)&&onArchivePad(s.at,archiveClockPad(),1.55f)){
            if(!archiveMast.window(time)){message(L"指针还没进入金刻度 · 转到金色时按 R");return;}
            archiveMast.heldPhase=archiveMast.phase(time);archiveMast.heldUntil=time+ArchiveDialHold;
            spellDelay=1.f;spellPose=.85f;slashes.push_back({s.at,facing,.85f,6});
            burst(archiveClockPad()+V{0,1.f,0},ArchiveMastColors[1],31);
            message(L"指针已锁定 · 到塔下按 E 取出记录");return;
        }
        if(const int post=nearbyShoreRadioPost();post>=0){
            spellDelay=8;spellPose=.85f;shoreRadio.heldUntil[post]=time+ShoreRadioHold;
            burst(locate(shoreRadioStops()[post+1])+V{0,1.4f,0},{1,.76f,.43f},29);
            message(pulseDelay>0.f?L"金灯已锁定 · 脉冲恢复后可重试":L"金灯已锁定 · 发出脉冲收录呼号");
            statusTimer=ShoreRadioHold;
            return;
        }
        if(s.chapter==4&&s.dispatchStage==DispatchDecode&&s.rescueRoute==2&&onDispatchPad(s.at,dispatchPad(2,1))){
            if(!dispatch.clockReady()){message(L"等指示灯变金，再按 R");return;}
            spellDelay=8;spellPose=.85f;completeDispatchDecode();return;
        }
        if(s.rescueRoute==2&&rescueGateNearby()){
            if(!rescueClockReady()){message(L"闸锁还没对齐 · 灯变金时按 R");return;}
            spellDelay=8;spellPose=.85f;slashes.push_back({s.at,facing,.85f,6});
            openRescueGate();return;
        }
        spellDelay=8;spellPose=.85f;slashes.push_back({s.at,facing,.85f,6});
        if(s.chapter==3&&bit(s.relayPower,0)&&!(s.relayDone&DawnRelayDone)&&
            horizontal(s.at,relayTrack(relay.phase))<12.f){
            relay.brake=2.75f;
            burst(relayTrack(relay.phase)+V{0,.83f,0},{.73f,.69f,1.f},26);
            message(L"活动中继停在当前刻度");
        }
        const V glyph{1,.73f,.39f};
        burst(s.at+V{0,.55f,0},glyph,36);
        bool openedBridge=false;
        for(auto& e:enemies){
            if(e.hp<=0||horizontal(e.at,s.at)>9||std::abs(e.at.y-s.at.y)>3.2f||!clearPath(e.at,s.at))continue;
            if(e.id==DispatchKeeperId)openDispatchShield();
            if(e.id==BridgeGuardId&&bridge.shielded()){bridge.exposed=4.15f;openedBridge=true;}
            hit(e,36,e.boss?1.40f:2.45f,FinishSource::Spell);confirmHit();burst(e.at+V{0,.7f,0},glyph,18);
        }
        if(openedBridge)message(L"引钟术截停护盾 · 趁现在出剑");
        else if(relay.brake<=0)message(L"引钟术 · 截留一拍");
    }
    void step(float dt,const Input& in){
        if(!talk.title.empty())return;
        time+=dt;statusTimer-=dt;pose-=dt;guard-=dt;dash-=dt;comboTime-=dt;swingDelay-=dt;guardDelay-=dt;pulseDelay-=dt;dashDelay-=dt;shieldDelay-=dt;
        riposte=std::max(0.f,riposte-dt);attackBuffer=std::max(0.f,attackBuffer-dt);
        hitTime-=dt;precision-=dt;
        if(in.trace&&canTrace()&&trace.state==TraceState::Idle&&trace.cooldown<=0){
            trace={};trace.state=TraceState::Recording;trace.frames.push_back({0,s.at,facing,moving});
            if(archiveMastActive(0)&&!archiveMastReady(0))archiveMast.echoSamples=0;
            message(L"回声录制 · 2.4 秒内移动或斩击");
        }
        V direction{std::sin(yaw)*in.forward+std::cos(yaw)*in.right,0,std::cos(yaw)*in.forward-std::sin(yaw)*in.right};
        const float magnitude=length(direction);
        moving=magnitude>.05f;
        const float travel=moving?std::min(1.f,magnitude):0.f;
        direction=unit(direction);
        if(moving&&dash<=0&&pose<=.1f)facing=wrap(facing+wrap(std::atan2(direction.x,direction.z)-facing)*std::min(1.f,dt*16));
        if(in.dodge&&dashDelay<=0&&s.stamina>12&&!gliding&&well.carried<0){
            dash=DashDuration;defense.dashStarted=time;defense.dashOrigin=s.at;
            dashDelay=bit(s.crew,6)?.48f:.72f;s.stamina-=12;burst(s.at+V{0,.3f,0},{.49f,.83f,.74f},13);
        }
        // Float countdown can retain a few microseconds at the cooldown boundary.
        constexpr float guardRoundoff=2e-6f;
        if(in.parry&&guardDelay<=guardRoundoff){
            guard=timedGuardWindow();guardDelay=1;
            slashes.push_back({s.at,facing,.30f,5});
        }
        if(in.attack)attackBuffer=.13f;
        if(attackBuffer>0&&!gliding&&swingDelay<=0&&!blade.phase&&riposte<=.16f){
            strike();attackBuffer=0;
        }
        if(in.pulse)sendPulse();
        spellDelay-=dt;spellPose-=dt;
        if(in.spell)cast();
        const bool shareShield=rescue.active&&rescue.ambush&&rescue.integrity<97.f&&horizontal(s.at,rescue.at)<RescueLinkRange106;
        if(in.shield&&shieldDelay<=0&&(s.shield<99||shareShield)){
            s.shield=100;shieldDelay=8;burst(s.at+V{0,1,0},{.5f,1,.78f},18);
            if(shareShield){
                rescue.donor106=s.at;rescue.sharedAt106=time;
                rescue.gained106=std::min(100.f,rescue.integrity+21.f)-rescue.integrity;
                rescue.integrity=std::min(100.f,rescue.integrity+21.f);
                burst(rescue.at+V{0,1,0},{.55f,1,.87f},22);
                message(L"护盾已分给转运舱");
            }
        }
        swimming=s.chapter>=2&&!gangwayAt(s.at.x,s.at.z)&&groundAt(s.chapter,s.at.x,s.at.z)<WATER-.40f&&grounded;
        if(in.jump&&well.carried<0){
            if(grounded){vy=swimming?4.2f:8.3f;grounded=false;}
            else if(s.chapter>=2&&vy<1.6f&&s.stamina>6)gliding=!gliding;
        }
        bool onGround=grounded;
        float speed=(swimming?4.2f:s.chapter==1?5.8f:8.2f)*travel;
        if(well.carried>=0)speed*=.69f;
        else if(in.sprint&&s.stamina>2&&!swimming){speed*=1.44f;if(moving)s.stamina-=dt*9;}
        if(dash>0){direction={std::sin(facing),0,std::cos(facing)};speed=18;}
        const float draft=gliding?harborLift():0.f;
        if(gliding){
            if(!moving&&draft<=0)direction={std::sin(facing),0,std::cos(facing)};
            speed=11.2f;
            s.stamina=std::min(100.f,s.stamina+dt*(draft*29.f-(s.wellChoice==1?9.6f:12.f)));
            if(s.stamina<=0)gliding=false;
        }
        const float sideWind=riftWind(s.at);
        if(sideWind>0&&dash<=0)speed*=1.f-sideWind*(gliding?.32f:.20f);
        const V beforeMovement=worldPlayerAt();
        V next=s.at+direction*(speed*dt);
        // Resolve the actual XZ path before evaluating its grade and support.
        if(s.chapter==2)next=slideShoreEchoPosts(s.at,next);
        float floor=playerFloor(),nextFloor=movementFloor(next.x,next.z);
        if(gangwayAt(s.at.x,s.at.z)&&next.z<GangwayHatchZ)nextFloor=FlightWorldOrigin.y;
        float slope=(nextFloor-floor)/std::max(.03f,horizontal(next,s.at));
        const bool stairTravel=s.chapter==2&&onGround&&vy<=0&&
            (tidePorch().inside(s.at.x,s.at.z)||tidePorch().inside(next.x,next.z));
        // A shallow outcrop is a step, even if its outer wall is almost vertical.
        // Only forgive the stone riser. Preserve the grade of the soil below,
        // the climb key on steep banks, and the normal airborne rules.
        const bool bankStride=s.chapter==2&&onGround&&vy<=0.f&&!stairTravel&&!swimming&&moving&&
            !gangwayAt(s.at.x,s.at.z)&&s.at.x> -53.f&&s.at.x< -12.f&&s.at.z>17.f&&s.at.z<47.f&&
            (shoreStoneUnderfoot(s.at.x,s.at.z)||shoreStoneUnderfoot(next.x,next.z)||
             shoreStoneUnderfoot((s.at.x+next.x)*.5f,(s.at.z+next.z)*.5f));
        const bool stepOnRock=bankStride&&nextFloor-floor<=.60f&&
            floorAt(2,next.x,next.z)-floorAt(2,s.at.x,s.at.z)<1.04f*std::max(.03f,horizontal(next,s.at));
        climbing=!stepOnRock&&!stairTravel&&s.chapter>=2&&in.holdJump&&moving&&slope>.56f&&s.stamina>2&&s.at.y<nextFloor+1.3f;
        if(climbing){
            const V climbGoal=s.at+direction*(speed*dt*.38f);
            advance(s.chapter==2?slideShoreEchoPosts(s.at,climbGoal):climbGoal);
            s.at.y=playerFloor();vy=0;grounded=false;s.stamina-=dt*24;gliding=false;
        }else{
            if(stairTravel){
                // Resolve each tread in sequence, even on sprint frames spanning two risers.
                const V previousFeet=s.at;
                const int slices=std::max(1,int(std::ceil(horizontal(previousFeet,next)/(TidePorch::tread*.70f))));
                for(int part=1;part<=slices;++part){
                    const V stepGoal=mix(previousFeet,next,float(part)/slices);
                    const float stepFloor=movementFloor(stepGoal.x,stepGoal.z);
                    if(stepFloor-s.at.y>.338f)break;
                    const V stepOrigin=s.at;
                    advance(stepGoal);
                    const float landed=playerFloor();
                    if(std::abs(landed-stepOrigin.y)>.338f){
                        s.at=stepOrigin;
                        break;
                    }
                    s.at.y=landed;
                }
            }else if(stepOnRock){
                const V bankStart=s.at;
                const int substeps=std::max(1,int(std::ceil(horizontal(next,bankStart)/.074f)));
                for(int index=1;index<=substeps;++index){
                    const V probe=mix(bankStart,next,float(index)/float(substeps));
                    const V previous=s.at;
                    advance(probe);
                    const float levelHere=playerFloor();
                    if(levelHere-previous.y>.48f||levelHere-bankStart.y>.60f){
                        s.at=previous;
                        break;
                    }
                    // A real drop still releases the feet to normal gravity.
                    if(previous.y-levelHere>.48f)break;
                    s.at.y=levelHere;
                }
            }else if(slope<1.04f||(!grounded&&s.at.y>nextFloor-.13f)||s.chapter==1)advance(next);
            const float ground=playerFloor();
            constexpr float stepHeight=.34f;
            const bool followSlope=s.chapter==2&&onGround&&vy<=0&&moving&&dash<=0&&
                !swimming&&!gliding&&!stairTravel&&!bankStride&&s.at.y-ground>=stepHeight&&
                followsShoreSlope(beforeMovement,ground,stepHeight);
            if(onGround&&vy<=0&&(s.chapter==1||s.at.y-ground<stepHeight||followSlope)){grounded=true;s.at.y=ground;vy=0;}
            else{
                vy-=dt*(gliding?2.4f:21.f);
                if(gliding)vy=draft>0?std::clamp(vy+draft*dt*14.5f,-2.f,6.6f):std::max(-2.f,vy);
                s.at.y+=vy*dt;
                if(s.chapter==1&&s.shipDeck==ShipDeck::Lower&&ShipLookout.contains(s.at.x,s.at.z)){
                    const float ceiling=ShipLookoutHeight-ShipLookoutSlab-2.55f;
                    if(s.at.y>ceiling){s.at.y=ceiling;vy=std::min(0.f,vy);}
                }
                if(s.at.y<=ground&&vy<=0){s.at.y=ground;grounded=true;gliding=false;vy=0;}else grounded=false;
            }
        }
        if(s.chapter==2&&s.at.y!=beforeMovement.y)
            clearShoreEchoOverlap(beforeMovement,grounded||climbing);
        if(s.chapter==2&&!s.shipWalkedAshore&&beforeMovement.z<GangwayShoreZ&&s.at.z>=GangwayShoreZ&&
            gangwayContains(beforeMovement.x,beforeMovement.z,ShipWalkerRadius)){
            s.shipWalkedAshore=true;
            completeObjective(L"踏上盐海");
            message((s.side&ShipOrderSigned)?L"盐海短波：我们听清了。姚苇也上岸了吗？":
                (s.side&ShipOrderSealed)?L"盐海短波：收到闭舱时间。来听潮桩找我。":
                L"盐海短波：沿着灯走。坡下有听潮桩。");
            remember();
        }
        if(grounded&&(!in.sprint||!moving))s.stamina=std::min(100.f,s.stamina+dt*26);
        s.stamina=std::max(0.f,s.stamina);
        const float beforeStride=stride;
        if(bankStride&&!climbing){
            const float intended=std::max(.00001f,speed*dt);
            stride+=dt*(speed*.77f+2.9f)*sat(horizontal(beforeMovement,worldPlayerAt())/intended);
        }else if(moving||climbing)stride+=dt*(speed*.77f+2.9f);
        heroCoat.advance(dt,horizontal(beforeMovement,worldPlayerAt()),facing,stride,
                         grounded&&!gliding&&!climbing&&!swimming);
        if(grounded&&moving&&dash<=0&&horizontal(beforeMovement,worldPlayerAt())>.004f){
            const int oldFoot=int(beforeStride/PI),foot=int(stride/PI);
            const bool gangway=gangwayAt(s.at.x,s.at.z);
            const bool wet=s.chapter==2&&s.at.y<WATER-.025f&&!gangway;
            const bool waterEntry=wet&&beforeMovement.y>=WATER-.025f;
            if(foot!=oldFoot||waterEntry){
                const float fraction=waterEntry?1.f:sat((foot*PI-beforeStride)/std::max(.001f,stride-beforeStride));
                const float contactTime=time-dt*(1.f-fraction);
                const bool metal=s.chapter==1||gangway;
                // Sample the planted boot at the stride crossing, not the end of the next video frame.
                lastSoleAt=mix(beforeMovement,worldPlayerAt(),fraction);
                if(s.chapter==2&&!gangway){
                    const V lateral{std::cos(facing),0,-std::sin(facing)};
                    lastSoleAt+=lateral*(foot%2?.169f:-.169f)+direction*.26f;
                }
                const bool stone=s.chapter>=3||inRift()||
                    (s.chapter==2&&!wet&&!gangway&&(clockPaving(lastSoleAt.x,lastSoleAt.z)||
                        LetterWalk::stone(lastSoleAt.x,lastSoleAt.z)||
                        ReplyShelter::paved(lastSoleAt.x,lastSoleAt.z)||
                        shoreStoneUnderfoot(lastSoleAt.x,lastSoleAt.z)));
                const FootSurface material=wet?FootSurface::Water:metal?FootSurface::Metal:stone?FootSurface::Stone:FootSurface::Soil;
                if(wet){
                    const V body=mix(beforeMovement,s.at,fraction);
                    const V side{std::cos(facing),0,-std::sin(facing)};
                    V plant=body+side*(foot%2?.169f:-.169f)+direction*.26f;
                    if(terrain(plant.x,plant.z)>=WATER)plant=body;
                    plant.y=WATER;
                    waterSteps[waterStepCount++%WaterStepCapacity]={plant,contactTime};
                }
                footContact={footContact.count+1,wet?waterStepCount:static_cast<unsigned>(foot),contactTime,material};
            }
        }
        if(time-lastHurt>(bit(s.crew,5)?2.f:3.15f))s.shield=std::min(100.f,s.shield+dt*(bit(s.crew,5)?21.f:14.f));
        updateBlade(dt);
        updateTrace(dt);
        updateEnemies(dt);if(!talk.title.empty())return;updateFollowers(dt,worldPlayerAt()-beforeMovement);
        updateDefenseDrill();if(!talk.title.empty())return;
        updateShore(dt);if(!talk.title.empty())return;
        updateArena(dt);if(!talk.title.empty())return;
        updateTide(dt);if(!talk.title.empty())return;
        updateWell(dt);
        moveGlassBreath(dt,in);
        updateSaltDuet145(in);
        updateBreakwaterLens(dt,in);
        stepWallPoem147(dt,in);
        stepPassageHood(dt,in);
        stepThirdKnock141(in);
        updatePostalSort143(in);
        updateRegionalRelay(dt);
        updateDawn(dt);
        updateRescue(dt);if(!talk.title.empty())return;
        updateDispatch(dt);if(!talk.title.empty())return;
        updateHarbor(dt);if(!talk.title.empty())return;
        updateRift(dt);if(!talk.title.empty())return;
        updateWitness(dt,in.sprint&&moving);
        // Resolve every damage source, including follower attacks, before a
        // possible reactor interaction can open a dialogue and suspend play.
        checkpointClearedEngineRoom();
        checkpointReturnLookout(in);
        for(auto& f:effects){f.life-=dt;f.at+=f.vel*dt;f.vel.y-=dt*6;}
        std::erase_if(effects,[](const Effect& f){return f.life<=0;});
        for(auto& cut:slashes)cut.life-=dt;
        std::erase_if(slashes,[](const Slash& c){return c.life<=0;});
        updateDawnGarden138();
        target=nullptr;float limit=3.15f;
        forStops([&](const Stop& p){V at=locate(p);float gap=horizontal(s.at,at);
            if(p.kind==Kind::DispatchArena&&s.dispatchStage==DispatchFight)return;
            const bool onPost=p.kind==Kind::TideHub&&s.chapter==2&&tidePorch().inside(s.at.x,s.at.z)&&
                std::abs(s.at.y-tidePorch().top)<.4f;
            if(visible(p)&&gap<limit&&(onPost||std::abs(at.y-s.at.y)<3.1f)){target=&p;limit=gap;}
        });
        // Optional reading never shadows a regular interaction or consumes a combat input.
        if(!target)target=archiveEchoInspect129();
        // The active handle may win over its own reading board, never a different quest.
        if(!target||target==&dawnStops()[8])
            if(const Stop* garden=dawnGardenTarget138())target=garden;
        if(!target||target==&shoreStops()[1])
            if(const Stop* postal143=postalTarget143())target=postal143;
        if(!target)target=wallPoemTarget147();
        if(!target)target=breakwaterLensTarget();
        if(!target)target=passageHoodTarget();
        // Run only after every real and optional original target resolves.
        stepEastHandoff(dt,in);
        if(!target&&!nearSurvey116()&&!eastHandoffHandsBusy(in))target=eastHandoffTarget();
        if(in.interact&&!handleWellCore()){
            if(target){
                if(target->kind==Kind::PassageHood){
                    if(!(in.dodge||in.jump||in.shield||in.attack||in.parry||in.pulse||in.spell||in.trace))
                        interact(*target);
                }else if(target->kind==Kind::BreakwaterLens){
                    if(!(in.dodge||in.jump||in.shield||in.attack||in.parry||in.pulse||in.spell||in.trace))
                        interact(*target);
                }else if((target->kind!=Kind::ArchiveEchoPad129&&target->kind!=Kind::DawnGarden138&&target->kind!=Kind::PostalSort143&&target->kind!=Kind::WallPoem147)||
                   !(in.attack||in.parry||in.pulse||in.spell||in.trace))interact(*target);
            }
            else if(!in.attack&&!in.parry&&!in.pulse&&!in.spell&&nearSurvey116())openSurvey116();
        }
    }
private:
    std::wstring recallBoardingLines() const{
        if(s.recallChoice==1)return L"宁澈：「返航舱已经开放。浮标还通着备用电路。要找其他人，走舰首栈桥。」";
        if(s.recallChoice==2)return L"宁澈：「留声站还开着。浮标通往备用电路，要见其他人就走舰首栈桥。」";
        if(s.recallOpened){
            if(recallAligned())return L"宁澈：「三路电都对齐了。再上船，直接来舰桥的出航录音器。」\n要找其他人，走舰首栈桥。";
            return std::wstring(L"宁澈：「上次的分流还在。导航 ")+std::to_wstring(s.recallGrid[0])+
                L" 格，照明 "+std::to_wstring(s.recallGrid[1])+L" 格，留声 "+std::to_wstring(s.recallGrid[2])+
                L" 格。上船接着调吧。」\n浮标通往备用电路。找其他人走舰首栈桥。";
        }
        return bit(s.crew,7)?
            L"宁澈：「听见了吗？这是余响号第一次启航前的提示音。咱们把备用电分一分，能找回那天的录音。」\n从浮标接入备用电路。要找其他人，走舰首栈桥。":
            L"浮标传来第一次启航前的提示音。\n宁澈的短波响起。「我在余响号舰桥。帮我调一下备用电路，找回那天的录音。」\n要找船上的人，走舰首栈桥。";
    }
    void openRecallGate(bool leaving){
        if(leaving){
            if(!aboardRecall())return;
            popup(L"返岸舷门",s.recallChoice?
                L"交接已记进航志。浮标会把你送回盐岸，想找队员时从舰首栈桥步行上船。":
                L"分流器会记住当前格数。回盐岸后，从浮标接着调，或从舰首栈桥步行上船找队员。",L"返回盐海",[this]{travelRecall(false);},L"留在船上");
        }else if(s.chapter==2&&recallAvailable()){
            if(tideActive()||trial.active||arena.active||drill.active||rift.duel){
                message(L"结束当前活动后再返舰");return;
            }
            popup(L"余响归航",recallBoardingLines(),
                L"登上余响号",[this]{travelRecall(true);},L"留在盐海");
        }
    }
    void travelRecall(bool boarding){
        const bool first=boarding&&!s.recallOpened;
        if(boarding)s.recallOpened=true;
        s.recallAboard=boarding;
        s.lookoutSavedThisVisit=false;
        const auto& stops=recallStops();
        s.chapter=boarding?1:2;
        s.at=boarding?V{0,0,-23.6f}:V{stops[0].x,surface(stops[0].x,stops[0].z+2.25f),stops[0].z+2.25f};
        rebuild();remember();
        if(first)popup(L"余响号 · 备用电路",
            L"宁澈：「备用电一共六格。给导航留一格、照明两格，剩下三格就够录音器用了。」\n靠近分流器，用脉冲转一格。与面板交互可选方向。",
            L"走向后舱");
        else message(!boarding?L"已抵达回舰浮标 · 走舰首栈桥可找队员":
            s.recallChoice?L"已返回余响号 · 交接已完成":
            recallAligned()?L"三路已对齐 · 去舰桥开启录音器":L"已返回余响号 · 继续上次的分流");
    }
    void transferRecall(int panel,bool reverse){
        if(s.recallChoice){message(L"录音器已交接 · 备用电路保持当前配电");return;}
        if(panel==2&&!recallEchoReady()){message(L"在青圈按 V 录下回声，重放时到旁路接线");return;}
        const auto& pair=RecallPairs[panel];
        const int from=pair[reverse?1:0],to=pair[reverse?0:1];
        auto& grid=s.recallGrid;
        if(!grid[from]||grid[to]>=RecallCapacity){
            message(!grid[from]?L"起始线路没有余量，试试反向转移":L"接收线路已满，每路最多四格");
            return;
        }
        grid[from]--;grid[to]++;remember();
        burst(locate(recallStops()[panel+2])+V{0,1.12f,0},RecallBusColors[to],15);
        message(recallAligned()?L"三路对齐 · 去舰桥开启录音器":L"已转移一格备用电力");
    }
    void inspectRecallPanel(int panel){
        const auto& panelStop=recallStops()[panel+2];
        if(s.recallChoice){message(L"这一路的配电已写入交接航志");return;}
        if(panel==2&&!recallEchoReady()){
            popup(panelStop.title,
                L"宁澈：「在青色踏板上录一段站着不动的回声。等它重放，你就跑来旁路，用脉冲接线。」",
                L"去青色踏板");return;
        }
        const auto& pair=RecallPairs[panel];
        const std::wstring forward=std::wstring(RecallBusNames[pair[0]])+L" → "+RecallBusNames[pair[1]];
        const std::wstring reverse=std::wstring(RecallBusNames[pair[1]])+L" → "+RecallBusNames[pair[0]];
        popup(panelStop.title,L"每次转移一格，保留总余量。目标是导航 1、照明 2、留声 3。",
            forward,[this,panel]{transferRecall(panel,false);},reverse,[this,panel]{transferRecall(panel,true);});
    }
    void inspectRecallBridge(){
        if(s.recallChoice){
            popup(L"舷窗第一次打开",s.recallChoice==1?L"宁澈：「返航舱已经开放。后舱换了暖色的灯，第一次上船的人也能认出门。」":
                L"宁澈：「留声站今天还有两条空轨。我想录一段船壳的声音，听听这艘船自己怎么说。」",L"继续探索");return;
        }
        if(!recallAligned()){
            popup(L"录音器没有足够的电",L"宁澈：「表针都能动。按目标把六格电重新分好，再回来试一次。」",L"返回分流器");return;
        }
        popup(L"舷窗第一次打开",
            bit(s.crew,7)?
                L"录音里有人数到三，舷窗外的星光照进来。\n宁澈：「你把声音接回来了。咱们把舱门打开，接大家回来看看，还是把这里留给舰队存放原声？」":
                L"录音里有人数到三，舷窗外的星光照进来。\n短波里，宁澈问：「这间舱以后用来接待访客，还是给舰队收存原声？」",
            L"开放返航舱",[this]{finishRecall(1);},L"设为留声站",[this]{finishRecall(2);});
    }
    void finishRecall(int choice){
        s.recallChoice=choice;remember();
        popup(L"余响号交接完成",choice==1?
            L"通往返岸舷门的灯一盏接一盏亮起来。\n宁澈：「第一班船来，我去接。没坐过余响号的人也能来。」":
            L"空舱的顶灯熄灭了，录音器还亮着。\n宁澈：「各船寄来的原声，我都按录下那天的日期收好。」",L"走回甲板");
    }
    void witnessHall(){
        const auto& hall=witnessStops()[0];
        if(witness.active()){
            const int branch=witness.branch;
            s.witnessFlags|=witnessDelivery(branch);
            witness={};remember();
            burst(locate(hall)+V{0,1.25f,0},hall.color,24);
            popup(branch?L"东廊原声已接收":L"西廊原声已接收",
                branch?L"许知弦：「听见第一下了吗？那时停递窗其实开着。记录却从三下之后才开始。」":
                       L"许知弦：「背景里是雨。下一轮里，那一天明明没下过雨。」",
                (s.witnessFlags&WitnessBoth)==WitnessBoth?L"稍后决定如何归档":L"去找另一段原声");
        }else if(!(s.witnessFlags&WitnessOpen)){
            popup(hall.title,L"许知弦：「两份报告是收拾残局的人写的。我还找到了当时的录音，只是自动抄录把它们踢出了听证。你愿意去两条旧廊取原声吗？」\n先在气象抄报室或停递窗读报告，再去对应的试听机。紫圈会磨损录音，青灯旁停下可以恢复缓冲。",
                L"去找两段原声",[this]{s.witnessFlags|=WitnessOpen;remember();});
        }else if(s.witnessChoice){
            popup(hall.title,s.witnessChoice==1?
                L"许知弦：「今天有人专门来听下雨。散场前，他问我能不能把时间也写进记录。」":
                L"许知弦：「我又添了一把椅子。除了出声的人，可能还会有当时在旁边听见的人。」",L"离开返声厅");
        }else if((s.witnessFlags&WitnessBoth)==WitnessBoth){
            popup(L"谁可以补上缺掉的字",
                L"录音里有人停顿，随后只剩一次开窗和三次敲门。许知弦可以把原声连同停顿存进听证，也可以把原件暂封，等里面的人自己来决定怎么用。",
                L"保留原声与停顿",[this]{finishWitness(1);},L"暂封原件，等待当事人",[this]{finishWitness(2);});
        }else popup(hall.title,L"许知弦：「原声缓冲只能接入一段录音。先送回来，再去取另一条。」",L"回到旧廊");
    }
    void witnessSource(int branch){
        const auto& source=witnessStops()[branch+1];
        if(!(s.witnessFlags&WitnessOpen))return;
        if(witness.active()){message(L"先交付当前录音，或按 T 结束本次携送");return;}
        if(s.witnessFlags&witnessDelivery(branch)){
            popup(source.title,L"这段原声已经送入返声厅。试听机还保存着这一个日期。",L"离开");return;
        }
        if(!bit(s.finalRecords,branch)){
            popup(source.title,branch?L"先到停递窗读报告，确认录音是在哪一轮留下的。":
                L"先到气象抄报室读报告，确认西窗是什么时候开始落雨的。",L"去读报告");return;
        }
        popup(source.title,branch?
            L"录音开头有一次很轻的敲门。东廊更长，紫色干扰会在直路上来回移动。沿青灯绕行，两盏之间可以直接穿过。":
            L"录音开头几乎什么也听不见。西廊窄，可以看着紫圈移动，一口气穿过去，也可以在青灯边停下。",
            L"携带原声前往返声厅",[this,branch]{witness={};witness.branch=branch;});
    }
    void finishWitness(int choice){
        s.witnessChoice=choice;remember();
        popup(L"未发出的证词",choice==1?L"许知弦把录音原样写进了听证。最后一栏只有时刻，没有她猜出来的词。":
            L"她把原件和一张空白听证纸放进柜子，把靠窗的两把椅子留了出来。",L"走出返声厅");
    }
    void updateWitness(float dt,bool sprint){
        if(!witness.active()||s.chapter!=4)return;
        witness.exposure=witnessExposure(s.at,witness.branch,time);
        witness.sheltered=grounded&&!moving&&dash<=0&&inWitnessShelter(s.at,witness.branch);
        if(witness.sheltered)witness.charge=std::min(1.f,witness.charge+dt*.70f);
        else witness.charge-=dt*(.026f+witness.exposure*(sprint||dash>0?.84f:.69f));
        if(witness.charge<=0){
            witness={};
            message(L"录音缓冲耗尽 · 回原试听机重新出发");
        }
    }
    void spawnRiftKeeper(bool rematch){
        const V home{94.5f,surface(94.5f,46.4f),46.4f};
        Enemy unit{home,home,RiftKeeperId,265,265};unit.boss=true;unit.simulated=true;
        unit.recovery=1.25f;enemies.push_back(unit);
        rift.duel=true;rift.rematch=rematch;rift.elapsed=0;
    }
    bool pulseRift(){
        if(!(s.riftFlags&RiftOpen)||(s.riftFlags&RiftGround))return false;
        const V tube=locate(riftStops()[1]);
        if(horizontal(s.at,tube)>4.25f||std::abs(s.at.y-tube.y)>2.35f||!clearPath(s.at,tube))return false;
        rift.sampling=true;rift.sample=0;
        burst(tube+V{0,1,0},{.59f,.89f,1},18);message(L"集风筒运转 · 留在仪器旁");
        return true;
    }
    void finishRift(int choice){
        s.riftChoice=choice;remember();
        popup(L"第一份新预报",choice==1?L"沿岸频道把风表念了两遍。第二遍多了夜班带来的更正。":
            L"沈见潮把纸夹进夜班簿。接班的人核对后，决定由他们自己读完这条预报。",L"走出测站");
    }
    void updateRift(float dt){
        if(s.chapter!=2)return;
        if(rift.sampling){
            const V tube=locate(riftStops()[1]);
            if(horizontal(s.at,tube)>4.4f||std::abs(s.at.y-tube.y)>2.7f){
                rift.sampling=false;rift.sample=0;message(L"测值中断 · 回集风筒按 F");
            }else if(riftWind(s.at)>.27f)rift.sample=0;
            else if((rift.sample+=dt)>=RiftSampleTime){
                rift.sampling=false;rift.sample=0;
                s.riftFlags|=RiftGround;remember();burst(tube+V{0,1,0},{.61f,1,.86f},22);
                message(L"已记录低谷风压");
            }
        }
        if(!rift.duel)return;
        if(rift.rematch){
            rift.elapsed+=dt;
            if(rift.elapsed>180.f||horizontal(s.at,locate(riftStops()[3]))>28.f){cancelRiftRematch();return;}
        }
        if(std::any_of(enemies.begin(),enemies.end(),[](const Enemy& e){return e.id==RiftKeeperId&&e.hp>0;}))return;
        std::erase_if(enemies,[](const Enemy& e){return e.id==RiftKeeperId;});
        if(rift.rematch){
            const int ms=std::max(1,int(rift.elapsed*1000));
            if(!s.bestRift||ms<s.bestRift){s.bestRift=ms;remember();}
            popup(L"复测完成",L"守风机回到待命。最快定标 "+std::to_wstring(s.bestRift/1000)+L" 秒。",L"返回风谷");
        }else{
            s.riftFlags|=RiftCleared;remember();
            popup(L"风核移出航道",L"沈见潮：「两份读数能用同一个日期了。回来吧，我们该发第一张新的风表了。」",L"返回背风测站");
        }
        rift.duel=rift.rematch=false;
    }
    void updateDefenseDrill(){
        if(!drill.active)return;
        if(horizontal(s.at,defenseFloor())>15.f){
            closeDefenseDrill();message(L"已离开演练区");return;
        }
        if(!drill.passed)return;
        if(drill.lesson==0){
            if(riposte>0)return;
            drill.lesson=1;drill.passed=false;
            s.at=defenseFloor();
            s.at.z-=1.45f;s.at.y=surface(s.at.x,s.at.z);
            facing=PI;grounded=true;gliding=climbing=swimming=false;vy=0;dash=0;s.stamina=100;
            for(auto& enemy:enemies)if(enemy.id==DefenseDummyId){enemy.charge=0;enemy.recovery=1.22f;enemy.clockRing=true;}
            message(L"精准格挡通过 · 下一次金光按 X");
        }else{
            if(time-defense.evadeAt<.23f)return;
            closeDefenseDrill();
            popup(L"两段防御均已掌握",L"许知弦：「你可以在刀落下前接住它，也可以从它旁边经过。自己决定何时拔剑。」",
                  L"离开演练",{},L"再练一次",[this]{beginDefenseDrill();});
        }
    }
    void updateDefenseDummy(Enemy& dummy,float dt){
        if(dummy.charge>0){
            dummy.charge-=dt;
            if(dummy.charge>0)return;
            // Carry the unused fraction of this frame across each timer boundary.
            dummy.recovery=1.42f+dummy.charge;
            dummy.charge=0;
            const float gap=horizontal(dummy.at,s.at);
            const bool reaches=drill.lesson==0?gap<3.23f:gap>1.84f&&gap<8.25f;
            if(reaches&&std::abs(dummy.at.y-s.at.y)<3.45f)takeHit(dummy,0);
        }else if(dummy.recovery<=0){
            dummy.warning=drill.lesson==0?.83f:1.24f;
            // updateEnemies has already advanced recovery by dt.
            dummy.charge=dummy.warning+std::max(-dt,dummy.recovery);
            dummy.recovery=0;
            dummy.clockRing=drill.lesson==1;
        }
    }
    void travelShore(const Stop& where){
        s.at=locate(where);s.hp=s.shield=s.stamina=100;
        grounded=true;gliding=climbing=swimming=false;vy=dash=0;
        target=nullptr;remember();
    }
    void spawnHarborGuard(){
        constexpr float positions[2][2]={{-142,25.3f},{-144,27.1f}};
        for(int i=0;i<2;i++){
            const float x=positions[i][0],z=positions[i][1];
            const V at{x,surface(x,z),z};
            Enemy guardUnit{at,at,HarborGuardFirst+i,88.f+i*12,88.f+i*12};
            guardUnit.simulated=true;guardUnit.stun=.32f+i*.25f;enemies.push_back(guardUnit);
        }
    }
    void chooseHarborBerth(int berth){
        s.harborBerth=berth;harbor.moored=0;remember();
        message(berth==1?L"航向已发出 · 去东侧外滩泊位":L"航向已发出 · 去西侧背风泊位");
    }
    bool pulseHarbor(){
        if(!s.harborAccepted||(s.harborMarks&HarborLampLit))return false;
        const V lamp=locate(harborStops()[1]);
        if(horizontal(s.at,lamp)>7.3f||std::abs(s.at.y-lamp.y)>3.6f||!clearPath(s.at,lamp))return false;
        s.harborMarks|=HarborLampLit;remember();
        burst(lamp+V{0,1,0},{1,.77f,.37f},28);message(L"旧引水灯已转向航道");
        return true;
    }
    void updateHarbor(float dt){
        if(s.chapter!=2||!s.harborAccepted)return;
        if(!(s.harborMarks&HarborWindRead)&&gliding&&s.at.x<-129&&s.at.x>-139){
            const V eye=harborWindEye();
            if(horizontal(s.at,eye)<3.1f&&s.at.y>=eye.y-2.45f&&s.at.y<=eye.y+4.1f){
                s.harborMarks|=HarborWindRead;remember();burst(eye,{.54f,1,.91f},24);
                message(L"已取得高空风向 · 风标会保持点亮");
            }
        }
        if(s.harborWatch&&!(s.harborMarks&HarborWatchClear)&&
            std::none_of(enemies.begin(),enemies.end(),[](const Enemy& e){return isHarborGuard(e)&&e.hp>0;})){
            s.harborMarks|=HarborWatchClear;
            std::erase_if(enemies,isHarborGuard);remember();
            popup(L"候潮台恢复了读数",
                L"沈见潮：「两处泊位都够深。等风向和引水灯也确认过，我会把最后的决定转给第十九舰。」",L"收下水深记录");
        }
        if(s.harborBerth&&!s.harborArrived&&harbor.moored<1.f&&
            horizontal(s.at,locate(harborStops()[s.harborBerth==1?3:4]))<18.f)
            harbor.moored=std::min(1.f,harbor.moored+dt/5.5f);
    }
    void completeDispatchDecode(){
        s.dispatchStage=DispatchChallenge;dispatch.hold=0;remember();
        burst(dispatchPad(s.rescueRoute,1)+V{0,.55f,0},{.66f,1,.89f},32);
        popup(L"晚到的人确实来过",bit(s.crew,0)?
            L"林照夜：「这个时刻能和医院的交班表对上。」\n白芦笙：「去校验台。等它把这三个人记进去，我们再走。」":
            L"白芦笙：「时间跟医院的交班表对上了。去校验台，等它把这三个人记进去，我们再走。」",L"前往旧时校验台");
    }
    void spawnDispatchGuard(){
        const auto& site=dispatchStops()[1];
        const V keeper{site.x,floorAt(4,site.x,site.z+4),site.z+4};
        Enemy chief{keeper,keeper,DispatchKeeperId,230,230};
        chief.simulated=true;chief.boss=true;chief.stun=.45f;enemies.push_back(chief);
        if(s.rescueRoute==2){
            const V point{site.x+5,floorAt(4,site.x+5,site.z+7),site.z+7};
            Enemy sentry{point,point,DispatchSentryId,95,95};
            sentry.simulated=true;sentry.stun=.75f;enemies.push_back(sentry);
        }
    }
    void openDispatchShield(){
        if(!dispatchShielded())return;
        dispatch.vent=s.rescueRoute==2?5.0f:4.2f;
        message(L"校验器外壳打开 · 趁现在进攻");
    }
    void updateDispatch(float dt){
        if(s.chapter!=4)return;
        if(s.dispatchStage==DispatchDecode){
            if(s.rescueRoute==1){
                const bool live=dispatchEchoReady()&&onDispatchPad(s.at,dispatchPad(1,1));
                dispatch.hold=live?dispatch.hold+dt:0.f;
                if(dispatch.hold>=DispatchHold)completeDispatchDecode();
            }else dispatch.clock=std::fmod(dispatch.clock+dt,DispatchClockPeriod);
        }else if(s.dispatchStage==DispatchFight){
            dispatch.vent=std::max(0.f,dispatch.vent-dt);
            if(std::none_of(enemies.begin(),enemies.end(),[](const Enemy& e){return isDispatchGuard(e)&&e.hp>0;})){
                s.dispatchStage=DispatchReply;dispatch={};remember();
                popup(L"三份迟到件获准投递",
                    L"校验台吐出了三份改签单。\n主角：「到达时间改回他们自己的。名字留给他们填。」",L"把交接单送到投递窗");
            }
        }
    }
    void dispatchReply(){
        if(s.dispatchStage==DispatchComplete){
            popup(L"投递完成",s.dispatchChoice==1?L"匿名撤离航迹已留在候船厅。三份具名凭证都已封回原袋。":
                L"三份交接单原件给了本人。值班员会等他们决定哪一页可以传阅。",L"收起回执");
        }else if(s.dispatchStage==DispatchReply){
            popup(L"让谁打开信封",
                L"三位病人都同意把具名凭证收回。你还可以按他们留下的授权发布去掉名字的撤离航迹，也可以把整份材料都交回，留待下一次会面。",
                L"公布匿名航迹",[this]{finishDispatch(1);},L"交回整份材料",[this]{finishDispatch(2);});
        }
    }
    void finishDispatch(int choice){
        s.dispatchStage=DispatchComplete;s.dispatchChoice=choice;remember();
        dispatchReply();
    }
    void spawnRescueRaids(){
        const V terminal=rescuePoint(s.rescueRoute,2);
        const float dx=s.rescueRoute==1?-1.f:1.f;
        for(int index=0;index<(s.rescueRoute==1?2:3);index++){
            const float x=terminal.x+(index%2?dx:-dx)*(index==2?5.3f:3.7f);
            const float z=terminal.z+2.5f+index*1.3f;
            const V home{x,floorAt(3,x,z),z};
            const float hp=index==2?113.f:78.f+7.f*index;
            Enemy unit{home,home,RescueRaiderFirst+index,hp,hp};
            unit.simulated=true;unit.stun=.26f+index*.13f;enemies.push_back(unit);
            burst(home+V{0,.6f,0},{1,.58f,.49f},14);
        }
        rescue.ambush=true;
    }
    void restoreRescue(){
        rescue={};
        if(s.chapter!=3||s.rescueStage==0||s.rescueStage==4)return;
        if(s.rescuePaused){message(L"撤离已暂停 · 回蓝窗撤离台继续");return;}
        rescue.active=true;
        rescue.integrity=float(s.rescueCondition);
        rescue.at=rescuePoint(s.rescueRoute,s.rescueStage==1?0:2);
        if(s.rescueStage>=2)rescue.leg=3;
        if(s.rescueStage==3&&!s.rescueAmbushCleared)spawnRescueRaids();
    }
    void startRescue(int route){
        s.rescueRoute=route;s.rescueStage=1;s.rescueCondition=100;s.rescueAmbushCleared=false;
        resumeRescue();
        message(L"跟随转运舱 · 走到检修闸");
    }
    V rescueEscortSpot() const{
        const V beside=rescue.at+V{.85f,0,-1.25f};
        return {beside.x,floorAt(3,beside.x,beside.z),beside.z};
    }
    void resumeRescue(){
        s.rescuePaused=false;
        std::erase_if(enemies,isRescueRaider);
        restoreRescue();
        s.at=rescueEscortSpot();
        s.hp=s.shield=s.stamina=100;
        grounded=true;vy=0;gliding=climbing=swimming=false;dash=0;
        trace={};pulseDelay=shieldDelay=spellDelay=0;
        remember();
    }
    void failRescue(const wchar_t* reason){
        s.hp=100;s.shield=100;
        pauseRescue();
        const auto details=std::wstring(reason)+L"\n"+rescueResumeLine(s.rescueRoute,s.rescueStage,s.rescueAmbushCleared);
        popup(L"转运舱退回了临时掩体",details,L"从检查点继续",[this]{resumeRescue();},L"先回医院",[this]{
            s.at=locate(rescueStops()[0]);grounded=true;vy=0;gliding=false;remember();
        });
    }
    void openRescueGate(){
        s.rescueStage=3;s.rescueAmbushCleared=false;s.rescueCondition=std::max(1,int(std::ceil(rescue.integrity)));
        spawnRescueRaids();rescue.gateAt109=time;remember();
        burst(rescueTerminal(s.rescueRoute)+V{0,.9f,0},{.60f,1,.85f},44);
        message(L"检修闸已开 · 清除袭击者，Q 可分享护盾");
    }
    void clearRescueAmbush(){
        if(!rescue.active||!rescue.ambush||s.rescueStage!=3)return;
        rescue.ambush=false;s.rescueAmbushCleared=true;
        rescue.clearAt109=time;
        s.rescueCondition=std::max(1,int(std::ceil(rescue.integrity)));
        // Resume beside the stationary cart even if the last attacker was chased away.
        rememberAt(rescueEscortSpot());
        message(L"袭击者退散 · 把转运舱送到北岸");
    }
    void updateRescue(float dt){
        if(!rescue.active)return;
        if(s.rescueStage==2){
            rescue.clock=std::fmod(rescue.clock+dt,RescueClockCycle);return;
        }
        if(rescue.ambush){
            int attackers=0,nearby=0;
            for(const Enemy& enemy:enemies){
                if(!isRescueRaider(enemy)||enemy.hp<=0)continue;
                ++attackers;
                if(enemy.stun<=0&&horizontal(enemy.at,rescue.at)<7.9f)++nearby;
            }
            if(!attackers){
                clearRescueAmbush();
            }else if(nearby){
                rescue.pressure+=dt;
                if(rescue.pressure>=.44f){
                    rescue.pressure=0;
                    rescue.integrity=std::max(0.f,rescue.integrity-.44f*(2.9f+nearby*(s.rescueRoute==1?2.0f:2.8f)));
                    burst(rescue.at+V{0,1,0},{1,.47f,.35f},5);
                    if(rescue.integrity<=0)failRescue(L"舱体护盾耗尽。");
                }
            }
            return;
        }
        if(horizontal(s.at,rescue.at)>11.5f||std::abs(s.at.y-rescue.at.y)>6.5f)return;
        const V goal=rescuePoint(s.rescueRoute,rescue.leg);
        const V delta=goal-rescue.at;
        const float lengthXZ=horizontal(goal,rescue.at),travel=(s.rescueRoute==1?4.35f:5.4f)*dt;
        if(lengthXZ>travel){
            rescue.yaw=std::atan2(delta.x,delta.z);
            rescue.at+=V{delta.x,0,delta.z}*(travel/lengthXZ);
            rescue.at.y=floorAt(3,rescue.at.x,rescue.at.z);
            return;
        }
        rescue.at=goal;
        if(rescue.leg==2){
            s.rescueStage=2;s.rescueCondition=std::max(1,int(std::ceil(rescue.integrity)));
            rescue.leg=3;remember();
            message(s.rescueRoute==1?L"西堤牵引台 · 用回声接住电源":L"内轨检修闸 · 等金灯，再按 R");
        }else if(rescue.leg==4){
            s.rescueStage=4;s.rescueAmbushCleared=false;s.rescueCondition=int(std::round(rescue.integrity));rescue.active=false;
            std::erase_if(enemies,isRescueRaider);
            remember();
            popup(L"北岸点了三盏灯",
                L"转运舱的门终于可以打开。接诊站会留在地图上，可恢复生命与护盾。",L"走上北岸");
        }else ++rescue.leg;
    }
    void updateBlade(float dt){
        if(!blade.phase)return;
        blade.age+=dt;
        if(!blade.impacted&&blade.age>=blade.contact()){
            blade.impacted=true;
            bladeImpact();
        }
        if(blade.age>=blade.length())blade={};
    }
    bool pulseRegionalRelay(){
        const int area=s.chapter-3;
        if(!bit(s.relaySeen,area)||bit(s.relayPower,area))return false;
        const V pos=relaySource(s.chapter);
        if(horizontal(s.at,pos)>3.7f||std::abs(s.at.y-pos.y)>2.7f)return false;
        s.relayPower|=1u<<area;remember();
        burst(pos+V{0,1,0},{.58f,.94f,1},30);
        message(L"电源启动 · 电流会沿可用节点前进");
        return true;
    }
    void updateRegionalRelay(float dt){
        if(s.chapter<3)return;
        const bool dawn=s.chapter==3;
        if(dawn){
            if(relay.brake>0)relay.brake=std::max(0.f,relay.brake-dt);
            else if(!(s.relayDone&DawnRelayDone))relay.phase=std::fmod(relay.phase+dt*(2*PI/4.1f),2*PI);
        }
        if(!bit(s.relayPower,dawn?0:1)||!nearRegionalRelay(32.f))return;
        const auto graph=regionalGrid();
        for(int branch=0;branch<(dawn?1:2);branch++){
            const uint32_t flag=dawn?DawnRelayDone:branch?ArchiveRelaySouth:ArchiveRelayNorth;
            if(s.relayDone&flag)continue;
            const bool live=graph.live[3+branch];
            relay.charge[branch]=live?relay.charge[branch]+dt:0;
            if(relay.charge[branch]<(dawn?DawnRelayHold:ArchiveRelayHold))continue;
            s.relayDone|=flag;remember();
            burst(graph.points[3+branch]+V{0,1.2f,0},dawn?V{.60f,1,.80f}:branch?V{1,.76f,.48f}:V{.82f,.69f,1},39);
            message(dawn?L"潮管连续导通 · 应急病房复电":branch?L"候船留声已恢复":L"离岸航迹已恢复");
        }
    }
    bool handleWellCore(){
        if(s.chapter!=2||!s.wellSeen||s.wellChoice)return false;
        if(well.carried>=0){
            const int carry=well.carried;
            V at=s.at;
            at.y=surface(at.x,at.z);
            const int other=1-carry;
            if(!wellArea(at)||horizontal(at,well.cores[other])<1.17f){
                message(L"找一块空地放下铜芯");return true;
            }
            well.cores[carry]=at;well.carried=-1;
            s.wellPlaced=well.cores;remember();
            message(L"铜芯已放下");return true;
        }
        if(!grounded||trial.active||arena.active||tideActive())return false;
        const int close=closestCore(2.15f);
        if(close<0||length(well.speed[close])>.75f)return false;
        well.carried=close;well.speed[close]={};
        message(L"移动铜芯 · E 放下");return true;
    }
    bool pulseWell(){
        if(!s.wellSeen||s.wellChoice||!wellArea(s.at)||trial.active||arena.active||tideActive())return false;
        const V source=locate(wellStops()[1]);
        if(horizontal(source,s.at)<3.8f&&std::abs(s.at.y-source.y)<3.f&&!s.wellPower){
            s.wellPower=true;remember();
            burst(source+V{0,1.4f,0},{.46f,1.f,.89f},31);
            message(L"潮汐电源启动 · 把电送到水门");
            return true;
        }
        const V aim{std::sin(facing),0,std::cos(facing)};
        int chosen=-1;float limit=6.2f;
        for(int i=0;i<2;i++){
            if(well.carried==i)continue;
            const V d=well.cores[i]-s.at;
            const float distance=std::hypot(d.x,d.z);
            if(distance>.4f&&distance<limit&&std::abs(d.y)<2.2f&&dot(aim,d)/distance>.74f){
                limit=distance;chosen=i;
            }
        }
        if(chosen<0)return false;
        well.speed[chosen]=aim*7.6f;well.settling=true;
        burst(well.cores[chosen]+V{0,.75f,0},{.79f,.87f,1},14);
        return true;
    }
    void updateWell(float dt){
        if(s.chapter!=2||!s.wellSeen||s.wellChoice)return;
        if(well.carried>=0&&!wellArea(s.at)){
            well.cores[well.carried]=s.wellPlaced[well.carried];well.carried=-1;
            message(L"铜芯留在了检修区");
        }
        bool busy=false;
        for(int i=0;i<2;i++){
            if(i==well.carried){
                well.cores[i]=s.at+V{std::sin(facing)*.92f,.55f,std::cos(facing)*.92f};
                continue;
            }
            const float speed=length(well.speed[i]);
            if(speed<.09f){well.speed[i]={};continue;}
            busy=true;
            V at=well.cores[i]+well.speed[i]*dt;
            const int other=1-i;
            if(wellArea(at)&&horizontal(at,well.cores[other])>=1.12f){
                at.y=surface(at.x,at.z);
                if(at.y-well.cores[i].y<speed*dt*.93f){
                    well.cores[i]=at;well.roll[i]+=speed*dt*88.f;
                }else well.speed[i]=well.speed[i]*.32f;
            }else well.speed[i]=well.speed[i]*-.26f;
            well.speed[i]=well.speed[i]*std::exp(-dt*2.0f);
        }
        if(!busy&&well.settling&&well.carried<0){
            s.wellPlaced=well.cores;well.settling=false;remember();
        }
        if(s.wellMethod||!s.wellPower)return;
        const WellGrid grid=wellGrid();
        well.charge=grid.connected()?well.charge+dt:0;
        if(well.charge<WellChargeTime)return;
        s.wellMethod=wellGrid(false).connected()?1:2;remember();
        burst(locate(wellStops()[2])+V{0,1.2f,0},{.55f,1,.84f},54);
        message(s.wellMethod==1?L"双芯导通 · 检查水门":L"回声接通了缺口 · 检查水门");
    }
    bool pulseTideRelay(){
        if(!(s.tideFlags&TideReceiver)||s.tideTones==3||tideActive()||arena.active||trial.active)return false;
        const Stop* nearest=nullptr;
        float range=7.8f;
        for(int i=3;i<6;i++){
            const auto& p=tideStops()[i];const V at=locate(p);
            const float gap=horizontal(s.at,at);
            if(gap<range&&std::abs(s.at.y-at.y)<4.2f&&clearPath(s.at,at)){
                nearest=&p;range=gap;
            }
        }
        if(!nearest)return false;
        const V marker=locate(*nearest)+V{0,1.25f,0};
        for(int i=0;i<13;i++)effects.push_back({mix(s.at+V{0,1.1f,0},marker,i/12.f),{0,.38f,0},
            nearest->color,.33f,.33f,.08f});
        if(nearest->index!=tideOrder[s.tideTones]){
            message(s.tideTones==0?L"杂音 · 先听琥珀":s.tideTones==1?L"杂音 · 第二声是青蓝":L"杂音 · 最后是淡紫");
            return true;
        }
        ++s.tideTones;burst(marker,nearest->color,23);remember();
        if(s.tideTones==3)
            popup(L"三次短波终于相遇",L"频道里，三个守堤人各报了一次自己的名字。\n沈见潮把接收站的泊点写进航图。",L"用原来的频率回一声");
        else message(s.tideTones==1?L"收到第一声 · 接着找青蓝频标":L"收到第二声 · 最后一枚是淡紫");
        return true;
    }
    void updateTide(float dt){
        if(s.chapter!=2)return;
        if(tide.escort)updateCourier(dt);
        if(tide.flight)updateTideFlight();
    }
    void updateCourier(float dt){
        const float gap=horizontal(s.at,tide.courier);
        if(gap>38){
            cancelTide();message(L"鹭灯折返 · 回白石邮亭可重试");return;
        }
        if(tide.ambush){
            const int pressing=int(std::count_if(enemies.begin(),enemies.end(),[&](const Enemy& e){
                return e.id>=TideRaidersFirst&&e.id<=TideRaidersLast&&e.hp>0&&horizontal(e.at,tide.courier)<7.5f;
            }));
            if(pressing)tide.integrity-=dt*(3.6f+pressing*2.2f);
            const bool remains=std::any_of(enemies.begin(),enemies.end(),[](const Enemy& e){
                return e.id>=TideRaidersFirst&&e.id<=TideRaidersLast&&e.hp>0;
            });
            if(!remains){
                tide.ambush=false;
                message(L"守卫已退 · 继续去白石泊点");
            }
            if(tide.integrity<=0){
                cancelTide();
                popup(L"鹭灯收起了翼",L"纸翼失去稳定。它沿来时的线返回白石邮亭。\n林照夜：「可以等它换一盏灯再走。」",L"继续探索");
            }
            return;
        }
        if(gap>10.5f||std::abs(s.at.y-tide.courier.y)>6.f)return;
        const V goal=courierWaypoint(tide.leg);
        const V delta=goal-tide.courier;
        const float left=horizontal(goal,tide.courier);
        if(left>courierSpeed*dt){
            tide.courier+=V{delta.x,0,delta.z}*(courierSpeed*dt/left);
            tide.courier.y=surface(tide.courier.x,tide.courier.z);
            return;
        }
        tide.courier=goal;
        if(tide.leg++==1){
            tide.ambush=true;
            for(int id=TideRaidersFirst;id<=TideRaidersLast;id++){
                const float x=id==TideRaidersFirst?-40.f:-36.f,z=id==TideRaidersFirst?19.f:24.f;
                const V at{x,surface(x,z),z};
                Enemy raider{at,at,id,82,82};raider.simulated=true;enemies.push_back(raider);
                burst(at+V{0,.6f,0},{1,.47f,.42f},14);
            }
            message(L"石坎有守卫 · 护住纸翼");
        }else if(tide.leg>=4){
            std::erase_if(enemies,[](const Enemy& e){return e.id>=TideRaidersFirst&&e.id<=TideRaidersLast;});
            tide={};s.tideFlags|=TideDelivered;remember();
            popup(tideStops()[7].title,tideStops()[7].lines,L"登记白石泊点");
        }
    }
    void updateTideFlight(){
        tide.lifted=tide.lifted||gliding;
        const V ring=tideWind(tide.gate);
        if(gliding&&horizontal(ring,s.at)<2.65f&&std::abs(ring.y-s.at.y)<3.25f){
            burst(ring,{.54f,1.f,.89f},20);
            vy=std::max(vy,.70f);s.stamina=std::min(100.f,s.stamina+15);
            if(++tide.gate==3){
                tide={};s.tideFlags|=TideAirborne;
                const V flightAt=s.at;
                s.at=locate(tideStops()[6]);remember();s.at=flightAt;
                popup(L"纸翼抵达了北岸",L"第三道风标之后，纸翼松开你手腕上的细绳。它把三条旧航路里的最后一段送回了岸边。",L"接着滑翔");
            }else message(L"风标已通过 · 朝下一道滑翔");
            return;
        }
        if((tide.lifted&&grounded)||horizontal(s.at,locate(tideStops()[6]))>48){
            tide={};
            popup(L"风在山脊另一边",L"从试翼台向正东跳，打开滑翔翼后对准发光的风标。",
                  L"返回试翼台",[this]{beginTideFlight();},L"继续探索");
        }
    }
    bool pulseDawnBreaker(){
        if(!(s.dawn&DawnWardOpen)||(s.dawn&DawnWest))return false;
        const V breaker=locate(dawnStops()[10]);
        if(horizontal(s.at,breaker)>DawnWestReceiverRange||std::abs(s.at.y-breaker.y)>2.6f||!clearPath(s.at,breaker))return false;
        if(westCharge<=0){
            message(L"分接柱缺电 · 先去泵站预充");
            return true;
        }
            westCharge=0;s.dawn|=DawnWest;s.shield=100;rememberDawnFilm(DawnFilmWest);
        burst(breaker+V{0,1.2f,0},dawnFeedTint(0),38);
        message(L"西渠已锁定 · 医院收到一路供电");
        return true;
    }
    void updateDawn(float dt){
        if(s.chapter!=3||!(s.dawn&DawnWardOpen))return;
        if(westCharge>0){
            westCharge=std::max(0.f,westCharge-dt);
            if(westCharge<=0)message(L"电荷耗尽 · 回西渠泵站预充");
        }
        if(s.dawn&DawnEastAligned)return;
        const bool linked=trace.state==TraceState::Playing&&
            ((onDawnPlate(s.at,0)&&onDawnPlate(trace.at,1))||(onDawnPlate(s.at,1)&&onDawnPlate(trace.at,0)));
        dawnSync=linked?dawnSync+dt:0.f;
        if(dawnSync>=DawnEastHold){
            s.dawn|=DawnEastAligned;remember();
            burst(locate(dawnStops()[3])+V{0,.6f,0},{.66f,.52f,1},24);
            message(L"东闸同步 · 调整供电阀");
        }
    }
    void clearArenaEnemies(){std::erase_if(enemies,isArenaEnemy);}
    void spawnArenaWave(){
        const V p=locate(sideStops()[4]);clearArenaEnemies();
        for(int i=0;i<arena.wave+1;i++){
            const float angle=PI*2*i/(arena.wave+1)+arena.wave*.64f;
            const float x=p.x+std::sin(angle)*6.5f,z=p.z+std::cos(angle)*6.5f;
            V position{x,surface(x,z),z};
            const bool champion=arena.wave==3&&i==0;
            const float hp=champion?220.f:waveHealth();
            Enemy enemy{position,position,ArenaEnemyFirst+i,hp,hp};
            enemy.boss=champion;enemy.simulated=true;enemies.push_back(enemy);
            burst(position+V{0,.8f,0},{.91f,.50f,.74f},12);
        }
        message(arena.wave==1?L"守钟试炼 · 第一波":arena.wave==2?L"守钟试炼 · 第二波":L"守钟试炼 · 重置残像");
    }
    float waveHealth() const{return 47.f+arena.wave*12.f;}
    void updateArena(float dt){
        if(!arena.active)return;
        arena.elapsed+=dt;
        if(horizontal(s.at,locate(sideStops()[4]))>15.5f||arena.elapsed>=600.f){
            arena={};clearArenaEnemies();message(L"试炼结束 · 返回终端可重试");return;
        }
        if(std::any_of(enemies.begin(),enemies.end(),[](const Enemy& e){return isArenaEnemy(e)&&e.hp>0;}))return;
        if(arena.wave<3){
            arena.interval+=dt;
            if(arena.interval>=1.35f){
                arena.wave++;arena.interval=0;
                s.shield=std::max(55.f,s.shield);s.stamina=100;
                spawnArenaWave();
            }
            return;
        }
        const int ms=std::max(1,int(arena.elapsed*1000.f));
        const bool echoChallenge=arena.echoChallenge;
        const bool echoClear=arena.echoHits>=3&&arena.echoLures>=1;
        const int echoHits=arena.echoHits,echoLures=arena.echoLures;
        const bool record=!echoChallenge&&(!s.bestArena||ms<s.bestArena);
        arena={};clearArenaEnemies();
        if(record){s.bestArena=ms;remember();}
        if(echoChallenge){
            popup(echoClear?L"回声协战 · 配合达成":L"回声协战 · 三波清除",
                L"回声命中 "+std::to_wstring(echoHits)+L" / 3，引开守卫 "+std::to_wstring(echoLures)+L" / 1。\n"+
                (echoClear?L"许知弦：这次两条脚步都留在记录里了。":
                    L"许知弦：按 V 录下脚步和斩击。重放时拉开位置，让守卫追向那段脚步。"),
                L"结束练习",{},L"再试一次",[this]{beginArena(true);});
            return;
        }
        popup(record?L"守钟试炼 · 新纪录":L"守钟试炼 · 完成",
              L"耗时 "+std::to_wstring(ms/1000)+L" 秒，三波守卫均已击退。\n许知弦：「信标已熄。名单上的人都走出去了。」",
              L"离开试炼",{},L"挑战回声协战",[this]{offerEchoTrial();});
    }
    void sampleArchiveEcho129(){
        if(!archiveMastActive(0)||archiveMastReady(0)||
           !onArchivePad(trace.at,archiveEchoPosts()[archiveMast.echoSamples]))return;
        const V post=archiveEchoPosts()[archiveMast.echoSamples++];
        burst(post+V{0,.34f,0},ArchiveMastColors[0],19);
        if(archiveMastReady(0))message(L"两段脚步已重放 · 回塔基按 E 取出名单");
    }
    void updateTrace(float dt){
        if(trace.state==TraceState::Idle){trace.cooldown=std::max(0.f,trace.cooldown-dt);return;}
        trace.elapsed+=dt;
        if(trace.state==TraceState::Recording){
            if(trace.elapsed-trace.frames.back().time>=.025f||trace.elapsed>=EchoLength)
                trace.frames.push_back({std::min(trace.elapsed,EchoLength),s.at,facing,moving});
            if(trace.elapsed>=EchoLength){
                trace.state=TraceState::Playing;trace.elapsed=0;
                trace.at=trace.frames.front().at;trace.facing=trace.frames.front().facing;
                trace.moving=trace.frames.front().moving;
                for(auto& enemy:enemies)enemy.echoSpent=false;
                message(L"回声正在重放");
                sampleArchiveEcho129();
            }
            return;
        }
        const auto& frames=trace.frames;
        while(trace.frame+1<frames.size()&&frames[trace.frame+1].time<=trace.elapsed)trace.frame++;
        const auto& a=frames[trace.frame];
        const auto& b=frames[std::min(trace.frame+1,frames.size()-1)];
        const float t=sat((trace.elapsed-a.time)/std::max(.0001f,b.time-a.time));
        trace.at=mix(a.at,b.at,t);trace.facing=wrap(a.facing+wrap(b.facing-a.facing)*t);trace.moving=a.moving;
        trace.pose-=dt;
        while(trace.swing<trace.swings.size()&&trace.swings[trace.swing].time<=trace.elapsed){
            const auto& swing=trace.swings[trace.swing++];
            trace.pose=.28f;
            slashes.push_back({swing.at,swing.facing,.30f,7});
            const float reach=swing.phase==3?4.1f:3.1f;
            for(auto& e:enemies){
                const V delta=e.at-swing.at;
                if(e.hp<=0||horizontal(e.at,swing.at)>reach||std::abs(delta.y)>2.5f||!clearPath(e.at,swing.at))continue;
                if(std::abs(wrap(std::atan2(delta.x,delta.z)-swing.facing))>1.4f)continue;
                hit(e,swing.phase==3?29.f:17.f,.19f,FinishSource::Echo,swing.at,swing.phase);confirmHit();
            }
        }
        // Sample the actual final position as well: resetting the trace first
        // erases a valid landing on the last frame.
        sampleArchiveEcho129();
        if(trace.elapsed>=EchoLength){
            trace={};
            trace.cooldownTotal=(s.side&VaultRead)?TimeTrace::VaultCooldown:TimeTrace::BaseCooldown;
            trace.cooldown=trace.cooldownTotal;
        }
    }
    void updateShore(float dt){
        if(s.chapter!=2)return;
        if(!(s.side&VaultOpened)){
            const bool echo=trace.state==TraceState::Playing;
            const bool linked=echo&&((onPlate(s.at,0)&&onPlate(trace.at,1))||(onPlate(s.at,1)&&onPlate(trace.at,0)));
            if(!linked&&plateSync>0.f)message(L"同步中断");
            plateSync=linked?plateSync+dt:0.f;
            if(plateSync>=VaultHold){
                s.side|=VaultOpened;remember();
                burst(locate(sideStops()[2])+V{0,1,0},{.73f,.61f,1},38);
                message(L"同步成功 · 校时站已开启");
            }
        }
        if(!trial.active)return;
        trial.elapsed+=dt;
        if(trial.elapsed>CourseLimit){
            trial.active=false;
            statusTimer=0.f;
            popup(L"潮水追上了灯标",L"这轮航线已经结束。下坡时可以借风滑翔，平地用 Shift 奔跑。",
                  L"返回起点",[this]{returnToCourse();},L"继续探索");
            return;
        }
        V ring=courseRing(trial.next);
        if(horizontal(s.at,ring)>2.65f||std::abs(s.at.y-ring.y)>7.3f)return;
        burst(ring+V{0,1.5f,0},{.43f,1,.91f},17);
        if(++trial.next<5){message(L"通过光环 · 继续向前");return;}
        trial.active=false;
        statusTimer=0.f;
        const int ms=std::max(1,int(std::lround(trial.elapsed*1000.f)));
        const bool record=s.bestTrial==0||ms<s.bestTrial;
        if(record){s.bestTrial=ms;remember();}
        const wchar_t* ranks[]={L"",L"铜",L"银",L"金"};
        const std::wstring duration=std::to_wstring(ms/1000)+L"."+
            (ms%1000<100?L"0":L"")+std::to_wstring((ms%1000)/10)+L" 秒";
        popup(record?L"追光航线 · 新纪录":L"追光航线 · 完成",
              duration+L"　"+ranks[courseRank(ms)]+L"级\n林照夜：「灯标走完一轮了。岸边的人收到了信。」",
              L"返回起点",[this]{returnToCourse();},L"继续探索");
    }
    void crossGangway(V arrival,int chapter){
        const V offset=chapter==2?FlightWorldOrigin:FlightWorldOrigin*(-1.f);
        // The empty auxiliary deck must not replace the ordinary ship in the resident cache.
        if(!aboardRecall())parkResidents();
        s.recallAboard=false;
        s.lookoutSavedThisVisit=false;
        s.chapter=chapter;s.at=arrival;s.shipDeck=ShipDeck::Lower;
        if(!restoreResidents()){
            if(chapter==2&&s.harborWatch&&!(s.harborMarks&HarborWatchClear))spawnHarborGuard();
            if(chapter==2&&(s.riftFlags&RiftFight)&&!(s.riftFlags&RiftCleared))spawnRiftKeeper(false);
        }
        if(trace.state!=TraceState::Idle){
            trace.at+=offset;
            for(auto& frame:trace.frames)frame.at+=offset;
            for(auto& swing:trace.swings)swing.at+=offset;
        }
        for(auto& effect:effects)effect.at+=offset;
        for(auto& slash:slashes)slash.at+=offset;
        for(auto& mark:combatContacts)if(mark.serial&&mark.remaining(time)>0.f){
            mark.at+=offset;mark.origin+=offset;
        }
        target=nullptr;remember();
    }
    void advance(V p){
        if(s.chapter==1){
            auto move=[&](float x,float z){
                if(!walk(x,z))return;
                if(s.shipDeck==ShipDeck::Lower&&!aboardRecall()&&!clearsReactor(s.at,x,z))return;
                if(const auto deck=nextShipDeck(s.shipDeck,s.at.x,s.at.z,x,z)){
                    s.shipDeck=*deck;
                    s.at.x=x;s.at.z=z;
                }
            };
            move(p.x,s.at.z);
            if(s.shipDeck==ShipDeck::Lower&&s.at.z>=FlightForeHatchZ-ShipWalkerRadius&&
                std::abs(s.at.x)<=GangwayHalfWidth-ShipWalkerRadius&&p.z>FlightForeHatchZ&&gangwayPermitted(s)){
                crossGangway(flightToWorld({s.at.x,s.at.y,p.z}),2);return;
            }
            move(s.at.x,p.z);
            return;
        }
        const bool onGangway=gangwayAt(s.at.x,s.at.z)&&s.at.z<GangwayShoreZ;
        if(walk(p.x,s.at.z)&&(!onGangway||gangwayAt(p.x,s.at.z)))s.at.x=p.x;
        if(onGangway&&p.z<GangwayHatchZ){
            crossGangway(worldToFlight({s.at.x,s.at.y,p.z}),1);return;
        }
        if(walk(s.at.x,p.z))s.at.z=p.z;
    }
    void updateFollowers(float dt,V playerStep86={}){
        for(auto& turning:followerStride){
            turning.pivotCell=-1;
            turning.pivotOffset={};
            turning.pivotLoad=0.f;
        }
        const float settle=1.f-std::exp(-dt*12.f);
        const auto settleAt=[&](int index){
            auto& motion=followerStride[index];
            if(index>=2&&motion.weight>.44f){
                const float planted=PI*std::round(motion.phase/PI);
                motion.phase=wrap(mix(motion.phase,planted,std::min(1.f,settle*1.55f)));
            }
            motion.weight=mix(motion.weight,0.f,settle);
        };
        const bool home119=s.shipWalkedAshore&&gangwayPermitted(s);
        const bool beforeLand119=!s.shipWalkedAshore&&bit(s.crew,0)&&
            (s.shipDeck!=ShipDeck::Lower||followerDeck[0]!=ShipDeck::Lower);
        if(s.chapter!=1||aboardRecall()||(!home119&&!beforeLand119&&s.shipDeck!=ShipDeck::Lower)){
            for(int i=0;i<static_cast<int>(followerStride.size());++i){
                settleAt(i);
                followerStride[i].followThrough(dt);
            }
            return;
        }
        const V forward{std::sin(facing),0,std::cos(facing)};
        const V right{forward.z,0,-forward.x};
        const bool holdDepartureLane=gangwayPermitted(s)&&s.at.z>=25.0f;
        const auto floorClear=[&](V point){
            return walk(point.x,point.z)&&!lowerShipRampBlocked(point.x,point.z)&&
                (aboardRecall()||reactorPenetration(point.x,point.z)<=0.f);
        };
        static constexpr ShipDeckFootprint throats[]{
            {-2.8f,2.8f,-10.f,-5.f},{-3.f,3.f,14.f,20.f}
        };
        const auto inThroat=[&](V p){
            return std::any_of(std::begin(throats),std::end(throats),[&](const auto& t){
                return p.z>=t.aft-.26f&&p.z<=t.fore+.26f&&std::abs(p.x)<t.east-.12f;
            });
        };
        const auto route=[&](V at,V destination,float lane){
            if(ShipServicePassage.contains(at.x,at.z,.05f)&&at.z>-10.19f&&at.z<-4.76f&&
               (std::abs(destination.x)<4.5f||!ShipServicePassage.contains(destination.x,destination.z))){
                const float exit=destination.z< -7.55f?-10.92f:-4.11f;
                return V{6.36f,0.f,exit};
            }
            const bool ascending=destination.z>=at.z;
            for(size_t i=0;i<std::size(throats);++i){
                const auto& throat=throats[ascending?i:std::size(throats)-1-i];
                if(ascending?at.z>=throat.fore+.31f||destination.z<throat.aft-.22f:
                    at.z<=throat.aft-.31f||destination.z>throat.fore+.22f)continue;
                const float entry=ascending?throat.aft-.64f:throat.fore+.64f;
                if(std::abs(at.x-lane)>.45f&&(ascending?at.z<throat.aft-.25f:at.z>throat.fore+.25f))
                    return V{lane,0.f,entry};
                const float limit=ascending?throat.fore+.76f:throat.aft-.76f;
                if(ascending?destination.z>limit:destination.z<limit)
                    return V{lane,0.f,limit};
                destination.x=lane;
                break;
            }
            return destination;
        };
        // Earlier members may already have taken their step when their neighbour moves.
        const auto peerStart88=followers;
        const auto peerDeck88=followerDeck;
        for(int i=0;i<4;i++)if(bit(s.crew,i)){
            const bool returningCrew=home119||(beforeLand119&&i==0);
            if(!returningCrew&&s.shipDeck!=ShipDeck::Lower){
                settleAt(i);
                continue;
            }
            V& at=followers[i];
            const float row=float(i/2),side=i%2?1.f:-1.f;
            // The second row takes the outer line so its silhouettes do not
            // stack directly behind the first row from the shoulder camera.
            static constexpr float laneX[]{-1.23f,1.59f,-1.77f,1.92f};
            const float lane=laneX[i];
            const V floor{s.at.x,0.f,s.at.z};
            const V trail=floor-forward*(1.15f+1.20f*row);
            const bool fixedLane=forward.z<-.71f&&std::any_of(std::begin(throats),std::end(throats),
                [&](const auto& t){return floor.z>=t.aft-5.f&&floor.z<=t.fore+5.f;});
            const V outwardRight=right*(fixedLane?-1.f:1.f);
            V wide=trail+outwardRight*(side*(2.85f+.35f*row));
            float squeeze=0.f;
            for(const auto& throat:throats){
                const float distance=std::max({0.f,throat.aft-wide.z,wide.z-throat.fore});
                squeeze=std::max(squeeze,1.f-smooth((distance-.26f)/2.60f));
            }
            wide.x=mix(wide.x,lane,squeeze);
            wide.z-=forward.z*row*.42f*squeeze;
            // At a forward exit the second rank is closer to the shoulder
            // camera. Keep the lead pair near their lane and open the rear
            // pair outwards, instead of projecting two people onto one column.
            // Use the lane route until the walker clears the jamb. The
            // collision, stride, service-cabinet and embarkation rules below
            // remain authoritative for every step.
            if(!firstWatch&&forward.z>.80f&&bit(s.crew,i^2)){
                const float laneAlignment=smooth((forward.z-.80f)/.18f);
                const float centreAlignment=1.f-smooth((std::abs(floor.x)-.90f)/1.55f);
                float opening=0.f;
                for(const auto& throat:throats){
                    const float leadBeyond=floor.z-throat.fore;
                    const float outOfDoor=smooth((leadBeyond-.12f)/2.15f);
                    const float openRoom=1.f-smooth((leadBeyond-4.55f)/4.25f);
                    opening=std::max(opening,outOfDoor*openRoom);
                }
                const float outsideLane=lane+side*(row>.5f?(side<0.f?.85f:1.08f):.055f);
                const float lateralDrift=std::clamp(floor.x,-.9f,.9f)*.19f;
                wide.x=mix(wide.x,outsideLane+lateralDrift,opening*laneAlignment*centreAlignment);
            }
            // A reversal at a doorway should not send two ranks running back
            // past each other to reach the new trail. If the player is using
            // the centre, turn on the planted foot, then merge into the same
            // lane once there is room behind the player.
            const auto faceWhilePlanted=[&](float bearing,float turnRate,bool transferWeight=false){
                auto& plantedMotion=followerStride[i];
                const float remaining=wrap(bearing-plantedMotion.heading);
                const float amount=std::clamp(remaining,-dt*turnRate,dt*turnRate);
                plantedMotion.heading=wrap(plantedMotion.heading+amount);
                plantedMotion.headingKnown=true;
                // A small glance back into formation stays a standing pose.
                // On a reversal, place one boot, transfer weight through a
                // neutral stance and plant the opposite boot. Use the turn
                // arc, independent of the display or simulation frame rate.
                if(transferWeight&&std::abs(remaining)>.001f){
                    const float span=std::max(plantedMotion.pivotSpan,std::abs(remaining));
                    const float leftToTurn=std::abs(remaining-amount);
                    plantedMotion.pivotSpan=leftToTurn>.001f?span:0.f;
                    if(span>1.23f&&leftToTurn>.001f){
                        const float progress=1.f-leftToTurn/span;
                        // The rear pair waits for the lead pair to take its weight.
                        // Keep each passing cel brief, separated by a quiet standing pose.
                        const bool rearRank=row>.5f;
                        const float firstStart=rearRank?.255f:.105f,firstEnd=rearRank?.45f:.355f;
                        const float secondStart=rearRank?.665f:.58f,secondEnd=rearRank?.88f:.805f;
                        const bool firstPlant=progress>=firstStart&&progress<firstEnd;
                        const bool secondPlant=progress>=secondStart&&progress<secondEnd;
                        if(firstPlant||secondPlant){
                            const float phase=firstPlant?(progress-firstStart)/(firstEnd-firstStart):
                                                        (progress-secondStart)/(secondEnd-secondStart);
                            // Load and release follow turn angle, not frame count.
                            plantedMotion.pivotLoad=smooth(4.f*phase*(1.f-phase));
                            const float turnSign=remaining>0.f?1.f:-1.f;
                            const float footSign=firstPlant?turnSign:-turnSign;
                            // Register each planted boot around the middle of its
                            // own arc. The rear rank transfers later than the lead.
                            const float contactPhase=firstPlant?(rearRank?.35f:.23f):(rearRank?.77f:.69f);
                            const float supportYaw=bearing-turnSign*span*(1.f-contactPhase);
                            plantedMotion.pivotCell=footSign>0.f?1:3;
                            plantedMotion.pivotOffset=V{std::cos(supportYaw),0,-std::sin(supportYaw)}*(.135f*footSign);
                        }
                    }
                }else plantedMotion.pivotSpan=0.f;
            };
            const bool nearOpenEnd=!firstWatch&&!holdDepartureLane&&
                std::abs(floor.x)<1.12f&&side*at.x>.80f&&std::abs(at.x)<4.4f&&
                std::any_of(std::begin(throats),std::end(throats),[&](const auto& door){
                    return floor.z>=door.fore-4.1f&&floor.z<=door.fore+5.25f&&
                        at.z>=door.fore+.27f&&at.z<=door.fore+5.20f;
                });
            if(nearOpenEnd&&forward.z<-.18f&&side*(at.x-floor.x)>.86f){
                const float followZ=floor.z+1.20f+1.48f*row;
                if(followZ>=at.z-.29f){
                    settleAt(i);
                    faceWhilePlanted(-side*(PI-.14f),row>.5f?6.6f:8.2f,true);
                    continue;
                }
                // Keep the two rows staggered as the outer one approaches
                // the jamb. route() and strideClear() still own every step.
                wide.x=lane;
                wide.z=followZ;
            }
            followerStride[i].pivotSpan=0.f;
            if(firstWatch&&i==0&&s.at.z> -5.05f&&s.at.z<1.5f&&!(s.dead&4u)&&std::abs(s.at.x)<2.55f){
                // Lin covers the open passage instead of crossing the first exchange.
                const V post{-1.48f,0,-5.91f};
                if(floorClear(post))wide=post;
            }
            const float outward=std::abs(at.x)>1.15f?(at.x<0.f?-1.f:1.f):side;
            const V bypass{outward*4.16f,0.f,std::min(at.z,36.28f)};
            const V waiting=flightCrewHoldingPoint(i,outward);
            const bool inCommandBay=holdDepartureLane&&at.z>=20.56f;
            const V formation=inCommandBay?(std::abs(at.x)<3.70f?bypass:waiting):wide;
            const V narrow=trail+outwardRight*(side*.86f);
            const V preferred=floorClear(formation)?formation:floorClear(narrow)?narrow:trail;
            // A trailing crew member still in the passage must reach the aft
            // bay even when the player turns back towards the upper railing.
            const V crewApproach=returningCrew&&s.shipDeck!=ShipDeck::Lower?
                V{ShipRamp.east+1.55f,0.f,ShipRamp.aft-.65f}:preferred;
            V goal=route(at,crewApproach,lane);
            // Stay in ship-local coordinates. A follower may still be on the
            // upper landing when the player has already reached the lower bay.
            auto& support=followerDeck[i];
            const bool viaRamp=returningCrew&&(support!=ShipDeck::Lower||
                (s.shipDeck!=ShipDeck::Lower&&at.z< -10.35f));
            // Keep the real formation distance while steering around the toe.
            // The temporary corner is neither the destination nor a resting place.
            const V fileSlot89=goal;
            const float eastClear89=ShipRamp.east+ShipWalkerRadius+.035f;
            const bool rejoin89=returningCrew&&!viaRamp&&s.shipDeck==ShipDeck::Lower&&
                s.at.z<=ShipRamp.aft+.40f&&s.at.x>eastClear89&&forward.x>.70f&&
                at.z<=ShipRamp.aft+2.50f&&fileSlot89.z>ShipRamp.aft&&fileSlot89.x>eastClear89&&
                fileSlot89.x>at.x&&horizontal(at,s.at)>=2.10f;
            const bool turnToe89=rejoin89&&at.z<=ShipRamp.aft&&at.x<eastClear89;
            if(viaRamp){
                // Leave room for a player stopping or walking back down.
                // Choose a side on the lower apron; retain it through the climb.
                const float axis119=(ShipRamp.west+ShipRamp.east)*.5f;
                const bool counterflow119=beforeLand119&&i==0;
                const float choice119=support==ShipDeck::Lower?(s.at.x<axis119?1.f:-1.f):(at.x>axis119?1.f:-1.f);
                const float trackX=axis119+(counterflow119?choice119*.72f:side*.51f);
                const float footZ=ShipRamp.aft-.65f-row*1.12f;
                const float landingZ=ShipRamp.fore+.85f;
                const bool onLookout=s.shipDeck==ShipDeck::Lookout;
                const float followZ=onLookout?landingZ:s.shipDeck==ShipDeck::Lower?footZ:
                    std::max(footZ,s.at.z-1.22f-row*1.38f);
                goal={trackX,0.f,followZ};
                if(support==ShipDeck::Lower&&(at.z>ShipRamp.aft||std::abs(at.x-trackX)>.10f)){
                    // Approach from the open east aisle, then turn at the foot.
                    const float aisleX=ShipRamp.east+.84f+float(i%2)*1.05f;
                    if(at.z>ShipRamp.fore+ShipWalkerRadius&&at.x<ShipRamp.east+.40f)
                        goal={aisleX,0.f,at.z};
                    else if(at.z>ShipRamp.aft-.22f)goal={aisleX,0.f,footZ};
                    else goal={trackX,0.f,footZ};
                }else if(support==ShipDeck::Lookout){
                    if(onLookout&&at.z>=ShipRamp.fore+.40f)goal=lookoutCrewPlace(i);
                    else if(!onLookout&&std::abs(at.x-trackX)>.10f)goal={trackX,0.f,landingZ};
                }
            }else if(turnToe89){
                // Leave the inside lane open to the lead file and stagger its
                // rear partner. The normal floor and swept peer checks still apply.
                goal={eastClear89+.24f,0.f,ShipRamp.aft-.12f-row*.50f};
            }else if(!rejoin89&&returningCrew&&at.z<=ShipRamp.aft&&at.x<ShipRamp.east+.4f&&goal.z>ShipRamp.aft){
                // Leave the ramp behind its foot before rejoining a northbound formation.
                goal={ShipRamp.east+.80f,0.f,ShipRamp.aft-.62f};
            }
            if(!aboardRecall()&&std::max(at.z,goal.z)>10.45f&&std::min(at.z,goal.z)<13.26f){
                // Keep the established door lanes. Bend the approach at the cabinet corners,
                // then let the existing spacing and step limit resolve the moving formation.
                const V desk=locate(flightStops()[9]);
                const float nearZ=desk.z-1.48f,farZ=desk.z+1.49f;
                const float leftX=desk.x-1.90f,rightX=desk.x+1.90f;
                if(reactorPenetration(goal.x,goal.z)>0.f){
                    goal.x=goal.x<=desk.x?leftX:rightX;
                }
                const auto directClear=[&](V end){
                    const float span=horizontal(at,end);
                    const int count=std::max(1,int(std::ceil(span*7.f)));
                    for(int part=1;part<=count;++part){
                        const V test=mix(at,end,float(part)/float(count));
                        if(reactorPenetration(test.x,test.z)>-.035f)return false;
                    }
                    return true;
                };
                if(!directClear(goal)){
                    const bool goesUp=goal.z>=at.z;
                    const float approachZ=goesUp?nearZ:farZ,exitZ=goesUp?farZ:nearZ;
                    const bool onStartSide=goesUp?at.z<=nearZ+.21f:at.z>=farZ-.21f;
                    const float detourX=at.x>desk.x+1.56f&&(!onStartSide||goal.x>desk.x)?rightX:leftX;
                    const V exitCorner{detourX,0,exitZ};
                    if(onStartSide&&!directClear(exitCorner))goal={detourX,0,approachZ};
                    else goal=exitCorner;
                }
            }
            const auto strideClear=[&](V point){
                if(!floorClear(point))return false;
                if(!inThroat(point)){
                    if(point.z>10.1f&&point.z<13.72f&&point.x>-.3f&&point.x<5.6f){
                        for(int peer=0;peer<4;++peer)if(peer!=i&&bit(s.crew,peer)){
                            const float space=horizontal(point,followers[peer]);
                            if(space<.73f&&space+.003f<horizontal(at,followers[peer]))return false;
                        }
                    }
                    return true;
                }
                const auto reducesRoom=[&](V occupied,float clearance){
                    const float distance=horizontal(point,occupied);
                    return distance<clearance&&distance+.003f<horizontal(at,occupied);
                };
                if(reducesRoom(s.at,.87f))return false;
                for(int j=0;j<4;++j)
                    if(j!=i&&bit(s.crew,j)&&reducesRoom(followers[j],.89f))return false;
                return true;
            };
            constexpr float heroGap86=.87f,peerGap86=.73f;
            // Only the player forecast is gated by player range. Once the player
            // has moved away, keep the two files separated on the lower apron.
            const bool lowerTurn86=returningCrew&&s.shipDeck==ShipDeck::Lower&&support==ShipDeck::Lower&&
                s.at.z<=ShipRamp.aft+.40f&&at.z<=ShipRamp.aft+2.50f&&
                std::abs(s.at.y-at.y)<.70f&&horizontal(at,s.at)<2.10f;
            // The aisle runs all the way to the centreline. Leaving the ramp's x
            // footprint is not permission to step back through the moving player.
            V pass86=floor;
            if(lowerTurn86){
                const V delta86{playerStep86.x,0.f,playerStep86.z};
                const float travel86=length(delta86);
                if(travel86>.0001f){
                    const V along86=unit(delta86);
                    const float lead86=std::min(.80f,travel86*.14f/std::max(.001f,dt));
                    pass86=pass86+along86*std::clamp(dot(at-floor,along86),0.f,lead86);
                }
            }
            const bool yield86=lowerTurn86&&horizontal(at,pass86)<heroGap86;
            // Even a planted member must yield when the player reverses at the foot.
            // Pick a step away from the player, still subject to the floor and peer tests.
            if(yield86){
                const V away86{at.x-pass86.x,0.f,at.z-pass86.z};
                const V heading86=dot(away86,away86)>.000001f?unit(away86):V{side,0.f,0.f};
                goal=at+heading86*(heroGap86+.04f-horizontal(at,pass86));
            }
            const float distance=horizontal(goal,at);
            auto& motion=followerStride[i];
            const V previous=at;
            const bool skirtingDesk=goal.z>10.2f&&goal.z<13.5f&&goal.x>.8f&&goal.x<5.1f;
            if(!yield86&&(distance<=((skirtingDesk||viaRamp||turnToe89)?.075f:.36f)||(!viaRamp&&!floorClear(goal)))){
                settleAt(i);
                if(i==0&&support==ShipDeck::Lookout&&s.shipDeck==ShipDeck::Lookout&&
                   s.at.z>ShipLookout.fore-2.35f&&horizontal(s.at,at)<5.3f){
                    const V gaze119{mix(s.at.x,Survey116::x,.48f),0.f,mix(s.at.z,Survey116::z,.48f)};
                    faceWhilePlanted(std::atan2(gaze119.x-at.x,gaze119.z-at.z),5.1f);
                }else if(nearOpenEnd&&forward.z>.88f&&motion.headingKnown&&
                   motion.weight<.44f&&distance<=.36f&&bit(s.crew,i^2)){
                    // A small inward angle preserves the shoulder line instead
                    // of freezing the last flank step as a sideways idle.
                    const float watchBearing=std::atan2(floor.x-at.x,3.8f+std::max(0.f,floor.z-at.z));
                    faceWhilePlanted(watchBearing,5.5f);
                }
                continue;
            }
            const bool transiting=inThroat(at)||inThroat(goal);
            // Recover a genuine lag at the existing catch-up pace. Ease out
            // before reaching the slot; never accelerate to force a blocked step.
            const float pace89=rejoin89&&!turnToe89?
                mix(5.6f,8.8f,smooth(sat((horizontal(fileSlot89,at)-.60f)/1.80f))):5.6f;
            const float speed=viaRamp?5.6f:inCommandBay?9.6f:distance>4.5f?8.8f:transiting?(distance>1.10f?7.7f:6.3f):pace89;
            const V step=unit(V{goal.x-at.x,0.f,goal.z-at.z})*std::min(speed*dt,distance);
            const V direct=at+step;
            unsigned peerSet88=0;
            if(returningCrew&&!viaRamp&&support==ShipDeck::Lower){
                // Neighbours can approach the apron from either side. Include the
                // full proposed step and each neighbour's motion at this tick.
                const float span88=horizontal(at,direct);
                for(int j88=0;j88<4;++j88){
                    if(i==j88||!bit(s.crew,j88)||followerDeck[j88]!=ShipDeck::Lower)continue;
                    const V first88=peerDeck88[j88]==ShipDeck::Lower?peerStart88[j88]:followers[j88];
                    if(std::min({at.z-span88,first88.z,followers[j88].z})>ShipRamp.aft+2.50f)continue;
                    if(horizontal(at,first88)<=peerGap86+span88+horizontal(first88,followers[j88])+.0001f)
                        peerSet88|=1u<<j88;
                }
            }
            if(viaRamp){
                const auto nextSupport=nextShipDeck(support,at.x,at.z,direct.x,direct.z);
                if(nextSupport&&walk(direct.x,direct.z)){
                    support=*nextSupport;
                    at={direct.x,shipDeckHeight(support,direct.z),direct.z};
                }
            }else if(lowerTurn86||peerSet88){
                // Minimise squared relative distance over one tick. Peers that
                // have not moved yet will check our actual step in their turn.
                const auto room86=[&](V candidate86,V occupied86,float gap86,V drift88){
                    const V path86=(candidate86-at)-drift88;
                    const float fraction86=sat(dot(occupied86-at,path86)/std::max(.000001f,dot(path86,path86)));
                    const float nearest86=horizontal(at+path86*fraction86,occupied86);
                    const float epsilon88=(gap86==heroGap86) ? .0001f : 0.f;
                    return nearest86+epsilon88>=std::min(gap86,horizontal(at,occupied86));
                };
                const auto peersClear88=[&](V candidate88){
                    for(int j88=0;j88<4;++j88){
                        if(!(peerSet88&(1u<<j88)))continue;
                        const V first88=peerDeck88[j88]==ShipDeck::Lower?peerStart88[j88]:followers[j88];
                        if(!room86(candidate88,first88,peerGap86,followers[j88]-first88))return false;
                    }
                    return true;
                };
                const auto legal86=[&](V candidate86){
                    if(!strideClear(candidate86)||!peersClear88(candidate86))return false;
                    // A lateral probe must not re-enter the toe after clearance.
                    if(rejoin89&&at.x>=eastClear89&&candidate86.x<eastClear89)return false;
                    if(!lowerTurn86)
                        return s.shipDeck!=ShipDeck::Lower||std::abs(s.at.y-at.y)>=.70f||
                            room86(candidate86,s.at,heroGap86,V{});
                    if(!room86(candidate86,s.at,heroGap86,V{}))return false;
                    return yield86||horizontal(candidate86,pass86)>=heroGap86;
                };
                if(legal86(direct)&&(!lowerTurn86||yield86||horizontal(direct,s.at)>=heroGap86))at=direct;
                else{
                    const auto cost86=[&](V point86){
                        const float playerCost88=lowerTurn86?2.f*std::max(0.f,heroGap86-horizontal(point86,s.at)):0.f;
                        return horizontal(point86,goal)+playerCost88;
                    };
                    V chosen86=at;
                    float costBest86=cost86(at);
                    // Symmetric alternate headings keep the existing speed,
                    // stance history and measured gait distance. Wait if blocked.
                    constexpr float cosine86=.923879533f,sine86=.382683432f;
                    // At a head-on meeting use the same local right-hand rule
                    // for both walkers. Mirrored lane indices would send them to
                    // the same physical side and can stall the return to formation.
                    const float rotation88=lowerTurn86?side:-1.f;
                    V tangent86=step;
                    for(int direction86=0;direction86<16;++direction86){
                        const V probe86=at+tangent86;
                        const float score86=cost86(probe86);
                        if(score86+.0001f<costBest86&&legal86(probe86)){
                            chosen86=probe86;costBest86=score86;
                        }
                        tangent86={cosine86*tangent86.x-rotation88*sine86*tangent86.z,0.f,
                                   rotation88*sine86*tangent86.x+cosine86*tangent86.z};
                    }
                    // A pure sidestep has no forward progress on the first tick.
                    // Permit it only on a genuine blocked approach, away from
                    // the player's own clearance zone and the settle position.
                    if(!lowerTurn86&&distance>2.f*peerGap86&&horizontal(chosen86,at)<.0006f&&
                       strideClear(direct)&&!peersClear88(direct)){
                        const V across88{step.z,0.f,-step.x};
                        if(legal86(at+across88))chosen86=at+across88;
                        else if(legal86(at-across88))chosen86=at-across88;
                    }
                    at=chosen86;
                }
            }else if(strideClear(direct))at=direct;
            else{
                const V sideStep{direct.x,0.f,at.z},forwardStep{at.x,0.f,direct.z};
                if(strideClear(forwardStep))at=forwardStep;
                else if(strideClear(sideStep))at=sideStep;
            }
            const V delta=at-previous;
            const float travelled=horizontal(at,previous);
            if(travelled<=.0006f){
                settleAt(i);
                continue;
            }
            {
                const float targetAngle=std::atan2(delta.x,delta.z);
                motion.heading=motion.headingKnown?
                    wrap(motion.heading+std::clamp(wrap(targetAngle-motion.heading),-dt*6.8f,dt*6.8f)):targetAngle;
                motion.headingKnown=true;
                motion.phase=wrap(motion.phase+travelled*(2.f*PI/2.46f));
            }
            motion.weight=mix(motion.weight,sat(travelled/std::max(dt*4.f,.001f)),settle);
        }
        // Sample the current displacement at the end of the same simulation tick.
        // A constant camera render never advances the joints a second time.
        for(auto& turning:followerStride)turning.followThrough(dt);

        if(s.shipDeck!=ShipDeck::Lower)return;
        supportTimer-=dt;
        if(supportTimer<=0&&(s.crew&15))if(Enemy* e=nearest(7.5f)){
            // Support is a group action. No individual member is selected by combat.
            V crewCenter{};
            for(int i=0;i<4;++i)if(bit(s.crew,i))crewCenter+=followers[i];
            const int strength=countBits(s.crew&15);
            hit(*e,5.f+strength*2.8f,.05f,FinishSource::Blade,crewCenter*(1.f/float(strength)),0,true);
            supportTimer=1.01f;
        }
    }
    bool pulseBridge(){
        for(int i=0;i<2;i++){
            const V port=bridgeLamp(i);
            if(horizontal(s.at,port)>3.65f||std::abs(s.at.y-port.y)>2.5f||!clearPath(s.at,port))continue;
            if(bit(bridge.lamps,i))continue;
            bridge.lamps|=1u<<i;
            burst(port+V{0,1.45f,0},{.59f,.97f,1},30);
            if(bridge.lamps==BridgeLamps){
                s.side|=BridgeSignalRead;rememberBridgeMilestone();
                message((s.side&ShipOrderResult)?L"护盾失去电源 · 旧签名已与闭舱时间核对":L"护盾失去电源 · 已收录一段旧签名");
            }else message(L"导光器已接通 · 还剩另一侧");
            return true;
        }
        return false;
    }
    void updateBridgeGuard(Enemy& enemy,float dt){
        bridge.exposed=std::max(0.f,bridge.exposed-dt);
        if(bridge.echoTimer>0){
            bridge.echoTimer-=dt;
            if(bridge.echoTimer<=0){
                slashes.push_back({bridge.echoOrigin,bridge.echoBearing,.51f,24});
                if(bridgeThreat(s.at,bridge.echoOrigin,bridge.echoBearing,BridgeSweep,true)&&clearPath(bridge.echoOrigin,s.at))
                    takeHit(enemy,22.f,&bridge.echoOrigin);
                if(enemy.hp<=0||!talk.title.empty())return;
            }
        }
        if(enemy.stun>0)return;
        const V delta=s.at-enemy.at;
        const float gap=horizontal(s.at,enemy.at);
        if(enemy.charge>0){
            enemy.charge-=dt;
            if(enemy.charge>0)return;
            const bool lunge=enemy.pattern==BridgeLunge;
            const V origin=enemy.at;
            const float aim=enemy.attackBearing;
            slashes.push_back({origin,aim,.44f,lunge?22:21});
            enemy.recovery=bridge.phase?1.20f:1.15f;
            if(lunge){
                const V direction{std::sin(aim),0,std::cos(aim)};
                const float distance=std::clamp(dot(delta,direction)-.85f,.5f,3.05f);
                for(int n=0;n<7;n++){
                    const V next=enemy.at+direction*(distance/7);
                    if(!walk(next.x,next.z+.15f)||next.z<22||next.z>38.5f)break;
                    enemy.at=next;
                }
            }
            if(bridge.phase){
                bridge.echoOrigin=origin;bridge.echoBearing=aim+(enemy.sequence%2?.52f:-.52f);
                bridge.echoTimer=BridgeEchoTime;
            }
            if(bridgeThreat(s.at,origin,aim,enemy.pattern)&&clearPath(origin,s.at))takeHit(enemy,lunge?28.f:22.f,&origin);
            return;
        }
        if(gap>14.f||s.at.z<21.5f||std::abs(delta.y)>4.f||!clearPath(enemy.at,s.at))return;
        enemy.yaw=std::atan2(delta.x,delta.z);
        if(gap>4.2f&&horizontal(enemy.at,enemy.home)<8.0f){
            const V next=enemy.at+unit({delta.x,0,delta.z})*(dt*(bridge.phase?3.8f:3.f));
            if(walk(next.x,next.z)&&next.z>=23.5f)enemy.at=next;
        }
        if(enemy.recovery>0||gap>8.5f||std::abs(delta.y)>2.6f)return;
        enemy.pattern=(enemy.sequence++%2||gap>5.25f)?BridgeLunge:BridgeSweep;
        enemy.attackBearing=enemy.yaw;
        enemy.warning=enemy.charge=enemy.pattern==BridgeLunge?.96f:.81f;
    }
    void updateEnemies(float dt){
        for(auto& e:enemies){
            if(e.hp<=0)continue;
            e.flash-=dt;e.stun-=dt;e.recovery-=dt;
            if(e.id==BridgeGuardId){updateBridgeGuard(e,dt);if(!talk.title.empty())return;continue;}
            if(e.id==RegulatorId){updateRegulator(e,dt);if(!talk.title.empty())return;continue;}
            if(e.stun>0||watchSentryWaiting(e))continue;
            if(e.id==DefenseDummyId){updateDefenseDummy(e,dt);continue;}
            if(e.id==RiftKeeperId){updateRiftKeeper(e,dt);if(!talk.title.empty())return;continue;}
            if(e.id==CaptainId){
                updateCaptain(e,dt);if(!talk.title.empty())return;
                continue;
            }
            float d=horizontal(e.at,s.at),reach=e.boss?4.05f:2.73f,dh=std::abs(e.at.y-s.at.y);
            if(e.charge>0){
                const bool teachBeat=watchAssist(e)&&e.charge<=watchGold;
                e.charge-=dt*(teachBeat?watchRate:1.f);
                if(e.charge<=0){
                    slashes.push_back({e.at,e.yaw,e.clockRing?.62f:.30f,e.clockRing?8:4});
                    e.recovery=e.clockRing?1.30f:e.boss?.77f:1.02f;
                    const V player=s.at-e.at;
                    const bool inLockedArc=!e.echoWindup||d<.24f||
                        std::abs(wrap(std::atan2(player.x,player.z)-e.yaw))<=1.12f;
                    if((e.clockRing?d>2.05f&&d<8.25f:d<reach+.5f)&&inLockedArc&&dh<AftReach101&&clearPath(e.at,s.at))
                        takeHit(e,e.clockRing?34.f:e.boss?31.f:17.f);
                    if(e.echoWindup&&trace.state==TraceState::Playing&&horizontal(e.at,trace.at)<reach+.75f)
                        burst(trace.at+V{0,.95f,0},{.69f,.77f,1.f},12);
                    e.echoWindup=false;
                    if(!talk.title.empty())return;
                }
                continue;
            }
            e.echoWindup=false;
            const float echoGap=horizontal(e.at,trace.at);
            const bool echoOpponent=arena.active&&arena.echoChallenge&&isArenaEnemy(e);
            const bool decoy=(!e.simulated||echoOpponent)&&!e.boss&&!e.echoSpent&&d<17.f&&
                trace.state==TraceState::Playing&&(trace.moving||trace.pose>0)&&echoGap<7.5f&&echoGap+.65f<d&&
                std::abs(e.at.y-trace.at.y)<2.2f&&clearPath(e.at,trace.at);
            const V attackTarget=decoy?trace.at:s.at;
            if(decoy){d=echoGap;dh=std::abs(e.at.y-attackTarget.y);}
            if(d>15||dh>7||(!decoy&&!clearPath(e.at,attackTarget)))continue;
            V dir=unit({attackTarget.x-e.at.x,0,attackTarget.z-e.at.z});e.yaw=std::atan2(dir.x,dir.z);
            if(e.boss&&e.hp<=e.maxHp*.5f&&d<8.4f&&dh<2.6f&&e.recovery<=0&&!e.clockRing){
                e.clockRing=true;e.charge=1.24f;message(L"钟环蓄力 · 贴身、撤离或格挡");continue;
            }
            if(d>reach*.77f&&horizontal(e.at,e.home)<11){
                V p=e.at+dir*((e.boss?3.68f:3.34f)*dt);
                if(s.chapter==1&&e.id>=0&&e.id<=4){
                    // Stay out of the console and maintain distinct lanes around the player.
                    V push{};
                    for(const auto& peer:enemies){
                        if(peer.id==e.id||peer.hp<=0||peer.id>4)continue;
                        const float gap=horizontal(p,peer.at);
                        if(gap<1.85f&&gap>.001f)push=push+unit(p-peer.at)*((1.85f-gap)*3.6f);
                    }
                    for(const auto& person:flightStops()){
                        if(person.kind!=Kind::Crew||bit(s.crew,person.index))continue;
                        const V standing=locate(person);
                        const float gap=horizontal(p,standing);
                        if(gap<1.65f&&gap>.001f)push=push+unit(p-standing)*((1.65f-gap)*4.4f);
                    }
                    p=p+push*dt;
                    if(!clearsReactor(e.at,p.x,p.z))p=e.at;
                }
                if(walk(p.x,p.z)&&(s.chapter!=1||!lowerShipRampBlocked(p.x,p.z))){
                    e.at=p;e.at.y=floorAt(s.chapter,p.x,p.z);
                }
            }
            if(d<reach&&dh<AftReach101&&e.recovery<=0){
                e.clockRing=false;e.charge=e.boss?.79f:(firstWatch&&s.chapter==1&&e.id==2?1.08f:.58f);
                e.echoWindup=decoy;
                if(decoy){
                    e.echoSpent=true;
                    if(echoOpponent)arena.echoLures=1;
                    message(L"守卫被回声引开 · 绕到它身侧");
                }
            }
        }
    }
    void updateRiftKeeper(Enemy& e,float dt){
        const V delta=s.at-e.at;
        const float gap=horizontal(s.at,e.at),height=std::abs(delta.y);
        const float bearing=std::atan2(delta.x,delta.z);
        if(e.charge>0){
            e.charge-=dt;
            if(e.charge>0)return;
            const bool ring=e.pattern==1;
            e.recovery=ring?1.26f:1.02f;
            slashes.push_back({e.at,e.attackBearing,ring?.62f:.30f,ring?8:4});
            const bool struck=ring?(gap>RiftRingInner&&gap<RiftRingOuter):
                gap<RiftSweepReach&&std::abs(wrap(bearing-e.attackBearing))<.95f;
            if(struck&&height<2.75f&&clearPath(e.at,s.at))takeHit(e,ring?29.f:25.f);
            return;
        }
        if(gap>18.f||height>6.8f||!clearPath(e.at,s.at))return;
        if(gap>3.25f&&horizontal(e.at,e.home)<14.5f){
            const V p=e.at+unit({delta.x,0,delta.z})*(4.4f*dt);
            if(walk(p.x,p.z))e.at={p.x,surface(p.x,p.z),p.z};
        }
        e.yaw=bearing;
        if(e.recovery<=0&&gap<6.2f&&height<2.8f){
            e.pattern=1-e.pattern;e.clockRing=e.pattern==1;e.attackBearing=bearing;
            e.charge=e.clockRing?1.15f:.76f;e.warning=e.charge;
        }
    }
    void updateRegulator(Enemy& e,float dt){
        if(regulator.echoTimer>0){
            regulator.echoTimer=std::max(0.f,regulator.echoTimer-dt);
            if(regulator.echoTimer==0){
                const V origin=regulator.echoOrigin;
                slashes.push_back({origin,regulator.echoBearing,.55f,9+DawnReturnScan});
                if(std::abs(s.at.y-origin.y)<3.f&&clearPath(origin,s.at)&&
                    dawnScanHits(s.at-origin,regulator.echoBearing,DawnReturnScan))takeHit(e,27.f,&origin);
                if(!talk.title.empty()||e.hp<=0)return;
            }
        }
        if(e.stun>0)return;
        const V delta=s.at-e.at;
        const float dist=horizontal(e.at,s.at),height=std::abs(delta.y);
        if(e.charge>0){
            e.charge-=dt;
            if(e.charge>0)return;
            e.recovery=e.pattern==DawnTripleScan?1.28f:1.40f;
            slashes.push_back({e.at,e.attackBearing,.55f,9+e.pattern});
            if(e.pattern==DawnTripleScan){
                regulator.echoTimer=DawnEchoDelay;regulator.echoOrigin=e.at;regulator.echoBearing=e.attackBearing;
            }
            if(dawnScanHits(delta,e.attackBearing,e.pattern)&&height<3.0f&&clearPath(e.at,s.at))
                takeHit(e,e.pattern==DawnTripleScan?39.f:30.f);
            return;
        }
        if(dist>22||height>7||!clearPath(e.at,s.at))return;
        if(dist>5.1f&&horizontal(e.at,e.home)<18){
            const V step=unit({delta.x,0,delta.z})*(dt*(s.dawn&DawnOverload?3.20f:2.6f));
            V p=e.at+step;
            if(walk(p.x,p.z))e.at={p.x,floorAt(3,p.x,p.z),p.z};
        }
        if(dist>12.5f||height>=3||e.recovery>0)return;
        ++e.sequence;
        e.pattern=e.sequence%3==0?DawnRing:s.dawn&DawnOverload?DawnTripleScan:DawnScan;
        e.attackBearing=std::atan2(delta.x,delta.z);e.yaw=e.attackBearing;
        e.warning=e.pattern==DawnRing?1.15f:1.28f;e.charge=e.warning;
        message(e.pattern==DawnRing?L"环形放电 · 内圈安全":
            e.pattern==DawnTripleScan?L"橙线先扫 · 蓝色虚线稍后回扫":L"折光扫描 · 向两侧闪避");
    }
    void updateCaptain(Enemy& e,float dt){
        const V delta=s.at-e.at;
        const float dist=horizontal(e.at,s.at),bearing=std::atan2(delta.x,delta.z);
        const float height=std::abs(delta.y);
        if(e.charge>0){
            e.charge-=dt;
            if(e.charge>0)return;
            e.recovery=e.pattern==4?1.21f:1.f;
            slashes.push_back({e.at,e.attackBearing,.49f,13+e.pattern});
            const float angle=std::abs(wrap(bearing-e.attackBearing));
            const bool struck=e.pattern==4?dist<5.7f:e.pattern==5?dist<10.5f&&angle<.37f:
                dist>2.5f&&dist<8.8f&&angle>.31f&&angle<2.74f;
            if(struck&&height<2.9f&&clearPath(e.at,s.at))takeHit(e,e.pattern==4?30.f:37.f);
            return;
        }
        if(dist>23||height>6||!clearPath(e.at,s.at))return;
        const bool sealed=captainShielded(),last=(s.finalArc&ArchiveLast)!=0;
        e.yaw=bearing;
        if(dist>(sealed?3.2f:5.0f)&&horizontal(e.at,e.home)<19){
            const V p=e.at+unit({delta.x,0,delta.z})*(dt*(last?5.2f:3.8f));
            if(walk(p.x,p.z))e.at={p.x,floorAt(4,p.x,p.z),p.z};
        }
        if(e.recovery>0||dist>(sealed?4.8f:last?9.2f:7.2f)||height>2.8f)return;
        e.pattern=sealed?4:last?(e.sequence%2?5:6):(e.sequence%2?4:5);
        e.sequence++;
        e.attackBearing=bearing;
        e.warning=sealed?1.14f:last?.78f:1.05f;e.charge=e.warning;
        message(e.pattern==4?L"拔刀蓄势 · 金色刀光时格挡":
                e.pattern==5?L"直线突刺 · 横向闪避":L"双扇扫击 · 看准正前方空隙");
    }
};

inline int defenseFrame(const Game& g){
    if(g.gliding||g.climbing)return -1;
    if(g.riposte>0){
        const float age=g.time-g.defense.parryAt;
        return age<.081f?1:age<.207f?2:0;
    }
    if(g.dash>0){
        const float age=g.time-g.defense.dashStarted;
        return age<.039f?3:age<.166f?4:5;
    }
    if(g.guard>0)return 0;
    return -1;
}
