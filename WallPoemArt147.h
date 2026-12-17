#pragma once
#include <algorithm>
#include <cmath>
// Two shallow fixed glazed facets in a single maintenance recess. No projection,
// camera-facing triangles, HUD lettering, emissive elements or new collision.
namespace WallPoem147 {
inline constexpr float slideCoverX148=10.772f,slideReturnX148=10.774f,slideShoeX148=10.779f;
inline constexpr float slideSpan148=.850f,slideHalf148=.419f,guidePitch148=.017f;
inline V poemPoint148(V origin,float u,float y,float x){return origin+V{x,y,z-u};}
inline void flatFace148(Mesh& m,V origin,float l,float r,float low,float high,float x,V c,float material){
    m.quad(poemPoint148(origin,r,low,x),poemPoint148(origin,l,low,x),
           poemPoint148(origin,l,high,x),poemPoint148(origin,r,high,x),c,material);
}
inline void appendFixture(Mesh& m,V origin){
    const V seam=rgb(34,48,60), steel=rgb(82,110,121), brass=rgb(156,118,73);
    const V glaze=rgb(231,188,126), lowerLip=rgb(157,108,62);
    const V groove=rgb(48,34,31), bevel=rgb(248,207,149);
    const auto p=[&](float u,float y,float x){return poemPoint148(origin,u,y,x);};
    const auto wallPlate=[&](float l,float r,float y0,float y1,float x,V c){
        flatFace148(m,origin,l,r,y0,y1,x,c,18.f);
    };
    // All anchorage below y=1.08. Each track foot and both box cheeks
    // extend into the continuous wall at x=11.019, not into the glazing.
    wallPlate(-.447f,.447f,.789f,1.071f,10.940f,seam);
    for(float side:{-1.f,1.f}){
        const float u=side*.447f;
        m.quad(p(u,.789f,10.940f),p(u,.789f,wallX+.017f),p(u,1.071f,wallX+.017f),p(u,1.071f,10.940f),steel,18.f);
    }
    constexpr float guideLo=-1.296f,guideHi=.462f;
    for(float y:{.797f,1.047f}){
        const auto track=[&](float u,float v,float x){return p(u,y+v-guidePitch148*u,x);};
        m.quad(track(guideHi,-.006f,slideCoverX148-.008f),track(guideLo,-.006f,slideCoverX148-.008f),
               track(guideLo,.006f,slideCoverX148-.008f),track(guideHi,.006f,slideCoverX148-.008f),steel,18.f);
        m.quad(track(guideLo,.006f,slideCoverX148-.008f),track(guideHi,.006f,slideCoverX148-.008f),
               track(guideHi,.006f,slideCoverX148+.022f),track(guideLo,.006f,slideCoverX148+.022f),steel,18.f);
        for(float u:{-1.255f,-.874f,-.451f,.417f}){
            m.quad(track(u-.014f,0,slideCoverX148),track(u+.014f,0,slideCoverX148),
                   track(u+.014f,0,wallX+.018f),track(u-.014f,0,wallX+.018f),steel,18.f);
            m.quad(track(u+.019f,-.006f,slideCoverX148-.009f),track(u-.019f,-.006f,slideCoverX148-.009f),
                   track(u-.019f,.006f,slideCoverX148-.009f),track(u+.019f,.006f,slideCoverX148-.009f),brass,18.f);
        }
    }
    // Both faces cant toward the incoming passage and slightly up. Divide one
    // reading block into two ceramic inserts to retain the shallow clearance.
    // Both inserts remain in front of the real central rib (front x=10.945).
    const auto face=[&](float center,float u,float y,float depth){
        const bool nearRib=center<0.f;
        const float faceX148=nearRib?10.865f:10.886f;
        const float yaw148=nearRib?.28f:.42f, tilt148=nearRib?.14f:.20f;
        const float x=faceX148+yaw148*(u-center)+tilt148*(y-.937f)-depth;
        return p(u,y,x);
    };
    for(float center:{-.201f,.201f}){
        const float left=center-.188f,right=center+.188f;
        m.quad(face(center,right,.821f,0.f),face(center,left,.821f,0.f),
               face(center,left,1.052f,0.f),face(center,right,1.052f,0.f),glaze,0.f);
        // Actual glazed wedge: far face attached, not a thin plane in empty space.
        for(float u:{left,right}){
            m.quad(face(center,u,.821f,0.f),p(u,.821f,wallX+.011f),
                   p(u,1.052f,wallX+.011f),face(center,u,1.052f,0.f),lowerLip,0.f);
        }
        m.quad(face(center,right,.833f,.001f),face(center,left,.833f,.001f),
               face(center,left,.821f,.001f),face(center,right,.821f,.001f),lowerLip,0.f);
    }
    const auto line=[&](float center,float a,float b,float x,float y){
        constexpr float height=.206f,width=.292f;
        const float u0=center+(a-.5f)*width,u1=center+(x-.5f)*width,v0=.833f+b*height,v1=.833f+y*height;
        const float du=u1-u0,dv=v1-v0,scale=.0082f/std::hypot(du,dv),nx=-dv*scale,ny=du*scale;
        const auto stroke=[&](float widthFactor,float depth,V color){
            const float dx=nx*widthFactor,dy=ny*widthFactor;
            m.quad(face(center,u0+dx,v0+dy,depth),face(center,u1+dx,v1+dy,depth),
                   face(center,u1-dx,v1-dy,depth),face(center,u0-dx,v0-dy,depth),color,0.f);
        };
        stroke(1.28f,.0012f,bevel);
        stroke(1.f,.0024f,groove);
    };
    const auto wo=[&](float a,float b,float c,float d){line(-.201f,a,b,c,d);};
    wo(.47f,.94f,.14f,.79f); wo(.07f,.64f,.94f,.66f);
    wo(.40f,.85f,.40f,.17f);wo(.40f,.17f,.36f,.09f);wo(.36f,.09f,.24f,.15f);
    wo(.09f,.36f,.49f,.48f);wo(.58f,.92f,.62f,.55f);wo(.62f,.55f,.72f,.29f);
    wo(.72f,.29f,.85f,.13f);wo(.85f,.13f,.93f,.12f);wo(.93f,.12f,.97f,.26f);
    wo(.87f,.55f,.72f,.34f);wo(.72f,.34f,.48f,.20f);wo(.74f,.86f,.88f,.75f);
    const auto men=[&](float a,float b,float c,float d){line(.201f,a,b,c,d);};
    men(.34f,.91f,.11f,.56f);men(.23f,.73f,.22f,.11f);
    men(.48f,.88f,.59f,.77f);men(.63f,.70f,.92f,.70f);
    men(.92f,.70f,.92f,.14f);men(.92f,.14f,.87f,.09f);men(.87f,.09f,.77f,.14f);
    men(.47f,.71f,.47f,.09f);
}
inline void appendLid(Mesh& m,V origin,float progress){
    const V dark=rgb(38,59,75),metal=rgb(99,131,143),brass=rgb(161,123,76),thumb=rgb(56,66,62);
    const float t=std::clamp(progress,0.f,1.f);
    const float ease=t*t*(3.f-2.f*t);
    const float shift=-slideSpan148*ease; // toward bow, away from the incoming camera
    // The whole capped slide travels on the same pitched line as its guide shoes.
    const auto p=[&](float u,float y,float x){return poemPoint148(origin,u+shift,y-guidePitch148*(u+shift),x);};
    const auto lid=[&](float l,float r,float low,float high,float x,V paint){
        m.quad(p(r,low,x),p(l,low,x),p(l,high,x),p(r,high,x),paint,18.f);
    };
    lid(-slideHalf148,slideHalf148,.802f,1.050f,slideCoverX148,dark);
    lid(-.408f,.408f,.810f,1.042f,slideCoverX148-.001f,brass);
    lid(-.392f,.392f,.826f,1.026f,slideCoverX148-.002f,metal);
    lid(-.097f,.097f,.828f,.847f,slideCoverX148-.008f,thumb);
    // Folded edges cover oblique sight lines only while shut. They move with
    // the slider, clear the entire reading opening and never touch the glass.
    for(float side:{-1.f,1.f}){
        const float u=side*slideHalf148;
        m.quad(p(u,.802f,slideCoverX148),p(u,.802f,slideReturnX148),
               p(u,1.050f,slideReturnX148),p(u,1.050f,slideCoverX148),dark,18.f);
        for(float y:{.797f,1.047f}){
            m.quad(p(u-.029f,y,slideCoverX148+.003f),p(u+.029f,y,slideCoverX148+.003f),
                   p(u+.029f,y,slideShoeX148),p(u-.029f,y,slideShoeX148),brass,18.f);
        }
    }
}
}
