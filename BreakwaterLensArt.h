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
inline void fixture(Mesh& m){
    const V at=datum(),stone=rgb(112,118,113),salt=rgb(145,153,136),sideStone=rgb(71,82,79);
    const V bronze=rgb(153,112,62),gun=rgb(54,67,66);
    for(float u:{-.49f,.49f})for(float v:{-.29f,.25f}){
        float low=at.y+100.f;
        for(float uOffset:{-.14f,.14f})for(float vOffset:{-.14f,.14f}){
            const V corner=rect(at,u+uOffset,v+vOffset,0.f);
            low=std::min(low,ground(corner.x,corner.z));
        }
        beam(m,at,u-.14f,u+.14f,v-.14f,v+.14f,.53f,at.y+.53f-low+.17f,stone,sideStone);
    }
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
    const V cut=mix(rgb(173,184,164),rgb(44,68,62),t);
    const V raised=mix(rgb(187,194,173),rgb(196,183,139),t);
    const V bronze=rgb(169,132,82),inner=rgb(87,94,80),finger=rgb(191,159,108);
    const auto strip=[&](float l,float r,float lo,float hi,float height,V tint){
        m.quad(plane(at,l,lo,height),plane(at,l,hi,height),plane(at,r,hi,height),plane(at,r,lo,height),tint);
    };
    // Each tide cut remains present. The tuned wet glaze reveals it by local contrast.
    strip(-.479f,.479f,-.365f,.369f,0.f,brine);
    for(unsigned i=0;i<4;++i){
        constexpr float vGrid[]{-.220f,-.069f,.082f,.223f};
        constexpr float lGrid[]{-.158f,-.290f,-.298f,-.186f};
        constexpr float rGrid[]{.167f,.281f,.254f,.203f};
        const float v=vGrid[i],l=lGrid[i],r=rGrid[i];
        strip(l,r,v-.011f,v+.012f,.0025f,cut);
        strip(l+.017f,r-.014f,v+.012f,v+.020f,.0027f,raised);
        strip(l-.009f,l+.019f,v-.047f,v+.008f,.0025f,cut);
        strip(r-.009f,r+.015f,v-.028f,v+.018f,.0025f,cut);
    }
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
