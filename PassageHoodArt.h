#pragma once
#include <cmath>

// Local lower-deck geometry. Only the bracket moves to the existing starboard outer post.
namespace PassageHood {
constexpr float axleY=1.017f,axleZ=postZ+.020f;
// The new whole assembly fits x=[7.509,7.612] behind the original outer rail line.
constexpr float outboardX(float oldX){return postX+.010f+(oldX-5.25f)*.49f;}
inline void slab(Mesh& m,V a,V b,V c,V d,float depth,V top,V wall){
    const V down{0,-depth,0};
    m.quad(a,b,c,d,top);
    m.quad(a+down,b+down,c+down,d+down,wall);
    m.quad(b,a,a+down,b+down,wall);
    m.quad(c,b,b+down,c+down,wall);
    m.quad(d,c,c+down,d+down,wall);
    m.quad(a,d,d+down,a+down,wall);
}
inline void box(Mesh& m,float x1,float x2,float z1,float z2,float y0,float y1,V top,V wall){
    const float left=outboardX(x1),right=outboardX(x2);
    slab(m,{left,y1,z1},{left,y1,z2},{right,y1,z2},{right,y1,z1},y1-y0,top,wall);
}
inline void axle(Mesh& m,float start,float end,float y,float z,float radius,V color){
    start=outboardX(start);end=outboardX(end);
    for(unsigned k=0;k<12;++k){
        const float a=float(k)*2.f*PI/12.f,b=float(k+1)*2.f*PI/12.f;
        const V u{0.f,y+std::cos(a)*radius,z+std::sin(a)*radius};
        const V v{0.f,y+std::cos(b)*radius,z+std::sin(b)*radius};
        const auto p=[&](V q,float x){return V{x,q.y,q.z};};
        m.quad(p(u,end),p(v,end),p(v,start),p(u,start),color*(k%3==0?.82f:1.f));
        m.tri({start,y,z},p(v,start),p(u,start),color*.73f);
        m.tri({end,y,z},p(u,end),p(v,end),color);
    }
}
inline void fixture(Mesh& m){
    const V rail=rgb(67,92,97),steel=rgb(75,88,95),ring=rgb(164,128,79);
    // Post top is y=.77, shaft above. Cuff crosses .77; cheek rises from it.
    // Actual fixture/shade x bounds [7.509,7.612] stay behind the inner face and inside the outer deck edge.
    // The rear stem is mortised into the real post collar. All swept plate
    // surfaces have z >= axleZ-.005 and use the same scaled x axis as both support cheeks.
    box(m,5.189f,5.304f,postZ-.058f,axleZ-.012f,.719f,.822f,ring,rail);
    box(m,5.190f,5.304f,axleZ-.065f,axleZ-.034f,.805f,1.065f,steel,rail);
    box(m,5.149f,5.166f,axleZ-.060f,axleZ+.035f,.967f,1.079f,ring,rail);
    box(m,5.332f,5.353f,axleZ-.060f,axleZ+.035f,.967f,1.079f,ring,rail);
    // A rear bridge joins both cheeks to the mortise without crossing the sweep.
    box(m,5.150f,5.354f,axleZ-.061f,axleZ-.027f,.968f,1.025f,rail,steel);
    axle(m,5.146f,5.356f,axleY,axleZ,.022f,ring);
    // Same bracket's matte inner return. The existing emergency light reaches
    // the old paint; this is not a new lamp, moving light or navigation sign.
    box(m,5.191f,5.303f,axleZ-.057f,axleZ-.030f,.826f,.965f,
        rgb(126,148,141),rail);
}
inline void hood(Mesh& m,float value){
    const float t=smooth(value),angle=mix(.12f,.748f,t);
    const float cs=std::cos(angle),sn=std::sin(angle);
    const V casePaint=rgb(55,74,79),worn=rgb(160,125,80);
    const auto p=[&](float x,float l,float localY){
        return V{outboardX(x),axleY-l*cs+localY*sn,axleZ+l*sn+localY*cs};
    };
    const auto face=[&](float l,float r,float a,float b,float lift,V tint){
        m.quad(p(l,a,lift),p(l,b,lift),p(r,b,lift),p(r,a,lift),tint);
    };
    // Sheet and its tip return share the physical axle. Lower edge is attached,
    // with no detached painted handle, and width stays outside the walk capsule.
    face(5.172f,5.326f,0.f,.226f,.007f,casePaint);
    m.quad(p(5.325f,.006f,-.004f),p(5.325f,.224f,-.004f),
           p(5.173f,.224f,-.004f),p(5.173f,.006f,-.004f),
           mix(rgb(93,104,98),rgb(167,151,115),t*.86f));
    face(5.183f,5.317f,.202f,.223f,.010f,worn);
    for(float x:{5.172f,5.326f})
        m.quad(p(x,0.f,-.005f),p(x,.226f,-.005f),p(x,.226f,.008f),p(x,0.f,.008f),casePaint*.83f);
    m.quad(p(5.172f,.226f,-.005f),p(5.326f,.226f,-.005f),
           p(5.326f,.226f,.008f),p(5.172f,.226f,.008f),worn);
}
inline void shoulderMarks(Mesh& m,float value){
    const float t=smooth(value);
    // Paint on the original broader deck, after the narrow rail ends.
    // Each damaged strip lies flush to the existing y=0 floor. No arrow, HUD,
    // emissive trail, global lighting change, or paint extended into a wall.
    struct Scar {float x,z,run,side;};
    static constexpr Scar scuffs[]{
        {7.01f,-4.72f,.44f,.085f},{6.91f,-3.51f,.58f,.075f},{6.63f,-2.32f,.55f,.065f}
    };
    const V path=unit(V{-.22f,0.f,.975f}),across{path.z,0.f,-path.x};
    for(unsigned i=0;i<3;++i){
        const auto& s=scuffs[i];
        const float glim=smooth((t-float(i)*.18f)/.56f);
        const V tint=mix(rgb(85,88,92),rgb(164,151,105),glim*.78f);
        const auto q=[&](float along,float lateral){return V{s.x,.018f,s.z}+path*(along*s.run)+across*(lateral*s.side);};
        m.quad(q(-.50f,-.45f),q(.34f,-.50f),q(.46f,.45f),q(-.47f,.50f),tint);
        m.tri(q(.48f,-.37f),q(.61f,.32f),q(.45f,.45f),tint*.84f);
    }
}
}
