#pragma once
#include <cmath>
// A brine sample kept inside the old recorder, not a sea surface on a dry hill.
namespace BreakwaterLens {
constexpr V toward{.6689f,0.f,.7433f},side{.7433f,0.f,-.6689f};
inline float ground(float px,float pz){return shoreSurfaceGrid().height(px,pz);}
inline V datum(){return {x,ground(x,z),z};}
inline V rect(V at,float u,float v,float h){return at+side*u+toward*v+V{0,h,0};}
inline V plane(V at,float u,float v,float film=0.f){return rect(at,u,v,.83f-v*.53f+film);}
inline void slab(Mesh& m,V a,V b,V c,V d,float depth,V top,V edge){
    const V down{0,-depth,0};m.quad(a,b,c,d,top);
    m.quad(b,a,a+down,b+down,edge);m.quad(c,b,b+down,c+down,edge*.90f);
    m.quad(d,c,c+down,d+down,edge);m.quad(a,d,d+down,a+down,edge*.95f);
}
inline void beam(Mesh& m,V at,float a,float b,float c,float d,float h,float depth,V top,V edge){
    slab(m,rect(at,a,c,h),rect(at,a,d,h),rect(at,b,d,h),rect(at,b,c,h),depth,top,edge);
}
inline void plantedFrontFoot(Mesh& m,V at,float mountU,float toeU){
    // Local load sleeves are part of the same frame and shoe, not a shadow.
    const bool downhill=toeU>0.f;
    constexpr float toeV=.52f;
    constexpr float across[]{-1.f,-1.f,1.f,1.f},along[]{-1.f,1.f,1.f,-1.f};
    std::array<V,4> shoulder{},lower{},sole{},buried{};
    for(unsigned i=0;i<4;++i){
        const float a=across[i],b=along[i];
        shoulder[i]=rect(at,mountU+.116f*a,.237f+.087f*b,.49f);
        V p=rect(at,toeU+.103f*a,toeV+.095f*b,0.f);
        p.y=ground(p.x,p.z)+.023f;
        lower[i]=p;
        // Extend only the existing downhill pad's inboard rim. The foot
        // center stays at the original terrain contact receiver.
        const float inner=downhill&&a<0.f?.054f:0.f;
        p=rect(at,toeU+.167f*a-inner,toeV+.142f*b,0.f);
        p.y=ground(p.x,p.z);
        sole[i]=p+V{0,.051f,0};
        buried[i]=p-V{0,.066f,0};
    }
    const V shoulders=rgb(137,133,111),flank=rgb(91,103,94),iron=rgb(61,72,68);
    const V edgeStone=rgb(121,128,106);
    m.quad(sole[0],sole[1],sole[2],sole[3],shoulders);
    for(unsigned i=0;i<4;++i){
        const unsigned n=(i+1)%4;
        m.quad(shoulder[n],shoulder[i],lower[i],lower[n],i==1?shoulders:flank);
        const V a=mix(sole[n],buried[n],.27f),b=mix(sole[i],buried[i],.27f);
        m.quad(sole[n],sole[i],b,a,edgeStone);
        m.quad(a,b,buried[i],buried[n],iron);
    }

    // Both frontal steel webs key into the old shelf: v=.383 starts
    // behind the true .41 face; their top cap cannot hang detached.
    const float capLo=mountU-(downhill?.155f:.120f),capHi=mountU+.122f;
    const V brushed=rgb(162,153,123),web=rgb(115,124,112),dark=rgb(67,77,71);
    beam(m,at,capLo,capHi,.383f,.473f,.551f,.074f,brushed,dark);
    const V a=rect(at,capLo,.467f,.501f),b=rect(at,capHi,.467f,.501f);
    const auto pad=[&](float eta,float lead){
        V p=rect(at,toeU+eta,toeV+lead,0.f);
        p.y=ground(p.x,p.z)+.035f;
        return p;
    };
    // The downhill web opens inboard by a few centimetres so its real
    // edge can pass the coat silhouette without relocating the character.
    const V c=pad(downhill?.014f:.074f,.105f),d=pad(downhill?-.158f:-.081f,.105f);
    const V back=toward*(-.041f);
    const V bendA=mix(a,d,.48f)+toward*.012f,bendB=mix(b,c,.48f)+toward*.012f;
    m.quad(b,a,bendA,bendB,brushed);
    m.quad(bendB,bendA,d,c,web);
    m.quad(a,a+back,d+back,d,dark);
    m.quad(b+back,b,c,c+back,dark);
    m.quad(a+back,b+back,c+back,d+back,iron);
    m.quad(d+back,c+back,c,d,iron);
    const V ridge=toward*.003f;
    const V rimA=mix(a,b,.155f),rimB=mix(a,b,.244f);
    const V bendRimA=mix(bendA,bendB,.155f),bendRimB=mix(bendA,bendB,.244f);
    const V heelA=mix(d,c,.155f),heelB=mix(d,c,.244f);
    m.quad(rimB+ridge,rimA+ridge,bendRimA+ridge,bendRimB+ridge,brushed);
    m.quad(bendRimB+ridge,bendRimA+ridge,heelA+ridge,heelB+ridge,edgeStone);
}
inline void fixture(Mesh& m){
    const V at=datum(),stone=rgb(112,118,113),salt=rgb(145,153,136),sideStone=rgb(71,82,79);
    const V bronze=rgb(153,112,62),gun=rgb(54,67,66);
    for(float u:{-.49f,.49f}){
        constexpr float v=-.29f; // Existing rear pair remains in its old sockets.
        float low=at.y+100.f;
        for(float uOffset:{-.14f,.14f})for(float vOffset:{-.14f,.14f}){
            const V corner=rect(at,u+uOffset,v+vOffset,0.f);
            low=std::min(low,ground(corner.x,corner.z));
        }
        beam(m,at,u-.14f,u+.14f,v-.14f,v+.14f,.53f,at.y+.53f-low+.17f,stone,sideStone);
    }
    plantedFrontFoot(m,at,-.245f,-.21f);
    plantedFrontFoot(m,at,.49f,.55f);
    beam(m,at,-.72f,.72f,-.43f,.41f,.53f,.13f,salt,sideStone);
    beam(m,at,-.58f,.58f,-.40f,-.23f,.64f,.16f,stone,sideStone);
    const auto edge=[&](float a,float b,float c,float d,float lift,V color){
        slab(m,plane(at,a,c,lift),plane(at,a,d,lift),plane(at,b,d,lift),plane(at,b,c,lift),
             .12f,color,gun);
    };
    slab(m,plane(at,-.66f,-.43f,-.026f),plane(at,-.66f,.43f,-.026f),
           plane(at,.66f,.43f,-.026f),plane(at,.66f,-.43f,-.026f),.45f,gun,sideStone);
    edge(-.66f,-.48f,-.43f,.43f,.014f,stone);
    edge(.48f,.66f,-.43f,.43f,.014f,stone);
    edge(-.48f,.48f,-.43f,-.37f,.014f,bronze);
    edge(-.48f,.48f,.37f,.43f,.014f,bronze);
    for(float u:{-.56f,.56f})for(float v:{-.28f,.29f})
        edge(u-.021f,u+.021f,v-.021f,v+.021f,.020f,bronze);
    // Fixed annular socket: the moving rim has a physical race below it.
    for(unsigned i=0;i<28;++i){
        const float a=float(i)*2.f*PI/28.f,b=float(i+1)*2.f*PI/28.f;
        const auto q=[&](float angle,float ru,float rv){return plane(at,ru*std::cos(angle),rv*std::sin(angle),.019f);};
        slab(m,q(b,.472f,.376f),q(a,.472f,.376f),q(a,.426f,.337f),q(b,.426f,.337f),.027f,gun,stone);
    }

}
inline void stateMesh(Mesh& m,float reveal){
    const V at=datum();
    const float t=smooth(reveal);
    const V brine=mix(rgb(183,191,169),rgb(143,167,151),t);
    const V cut=mix(rgb(174,184,164),rgb(38,58,53),t);
    const V undercut=mix(rgb(174,185,167),rgb(76,96,82),t);
    const V rubbed=mix(rgb(186,194,173),rgb(185,178,141),t);
    const V bronze=rgb(169,132,82),inner=rgb(87,94,80),finger=rgb(191,159,108);
    const auto strip=[&](float l,float r,float lo,float hi,float bottom,float top,V tint){
        m.quad(plane(at,l,lo,bottom),plane(at,l,hi,top),plane(at,r,hi,top),plane(at,r,lo,bottom),tint);
    };
    // Four genuine depressions in the original wet glaze. Do not leave a
    // continuous face above them, and do not paint the lines above the tray.
    constexpr float width=.479f,cutDepth=.0058f;
    float last=-.365f;
    for(unsigned i=0;i<4;++i){
        constexpr float vGrid[]{-.220f,-.069f,.082f,.223f};
        constexpr float lGrid[]{-.158f,-.290f,-.298f,-.186f};
        constexpr float rGrid[]{.167f,.281f,.254f,.203f};
        const float v=vGrid[i],l=lGrid[i],r=rGrid[i];
        const float fore=v-.022f,back=v+.026f,low=v-.010f,high=v+.014f;
        strip(-width,width,last,fore,0.f,0.f,brine);
        strip(-width,l,fore,back,0.f,0.f,brine);
        strip(r,width,fore,back,0.f,0.f,brine);
        strip(l,r,fore,low,0.f,-cutDepth,undercut);
        strip(l,r,low,high,-cutDepth,-cutDepth,cut);
        strip(l,r,high,back,-cutDepth,0.f,rubbed);
        for(float u:{l,r}){
            const V a=plane(at,u,fore),b=plane(at,u,back);
            const V c=plane(at,u,high,-cutDepth),d=plane(at,u,low,-cutDepth);
            m.quad(b,a,d,c,undercut);
        }
        // Prior short endpoint stains stay attached to the material.
        strip(l-.009f,l+.019f,v-.045f,fore,.0006f,.0006f,undercut);
        strip(r-.009f,r+.015f,v-.029f,fore,.0006f,.0006f,undercut);
        last=back;
    }
    strip(-width,width,last,.369f,0.f,0.f,brine);
    // The collar and finger tab share the same seated axle and rotate together.
    for(unsigned i=0;i<28;++i){
        const float a=float(i)*2.f*PI/28.f+.88f*t,b=float(i+1)*2.f*PI/28.f+.88f*t;
        const auto q=[&](float angle,float u,float v,float h){return plane(at,u*std::cos(angle),v*std::sin(angle),h);};
        m.quad(q(b,.449f,.362f,.029f),q(a,.449f,.362f,.029f),q(a,.410f,.316f,.029f),q(b,.410f,.316f,.029f),
               i%7==0?finger:bronze);
        m.quad(q(a,.449f,.362f,.019f),q(a,.449f,.362f,.029f),q(b,.449f,.362f,.029f),q(b,.449f,.362f,.019f),inner);
    }
    const float a=-.32f+.88f*t;
    const auto seat=[&](float angle,float ru,float rv,float h){return plane(at,ru*std::cos(angle),rv*std::sin(angle),h);};
    // Closed underside of the thumb lever overlaps the copper ring by 4 mm.
    // Both stand and top turn with the same relative angles as the ring.
    slab(m,seat(a+.094f,.448f,.360f,.064f),seat(a-.094f,.448f,.360f,.064f),
           seat(a-.094f,.414f,.321f,.064f),seat(a+.094f,.414f,.321f,.064f),.039f,finger,inner);
    m.quad(seat(a+.065f,.441f,.352f,.065f),seat(a-.065f,.441f,.352f,.065f),
           seat(a-.065f,.423f,.334f,.065f),seat(a+.065f,.423f,.334f,.065f),inner);
}
}
