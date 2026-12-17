#pragma once
#include <cmath>
// Include from Render.h after Mesh and world definitions.
namespace WallPoem147 {
inline void appendFixture(Mesh& m,V origin){
    const V dark=rgb(31,48,61), gasket=rgb(41,52,57), metal=rgb(113,134,139);
    const V brass=rgb(161,124,76), edge=rgb(195,161,106), plate=rgb(174,158,125), ink=rgb(61,49,42);
    const auto p=[&](float u,float y,float x){return origin+V{x,y,z-u};};
    const auto quad=[&](float l,float r,float low,float high,float x,V c){
        m.quad(p(r,low,x),p(l,low,x),p(l,high,x),p(r,high,x),c,18.f);
    };
    // Set the entire bracket below the continuous metal sill, not across glass.
    // Both rear cheeks penetrate the original metal at x=11.019; top is y=1.076.
    quad(-.461f,.461f,.785f,1.076f,faceX,dark);
    quad(-.442f,.442f,.797f,1.067f,faceX-.002f,metal);
    quad(-.379f,.379f,.814f,1.043f,faceX-.009f,gasket);
    quad(-.354f,.354f,.827f,1.029f,faceX-.013f,plate);
    for(float s:{-1.f,1.f}){
        const float u=s*.461f;
        m.quad(p(u,.785f,faceX),p(u,.785f,wallX+.017f),p(u,1.069f,wallX+.017f),p(u,1.069f,faceX),metal,18.f);
        for(float y:{.803f,1.051f})
            quad(u*.91f-.012f,u*.91f+.012f,y-.012f,y+.012f,faceX-.006f,brass);
    }
    // Top hinge cheeks, also fully below the glass.
    for(float wheel:{-.268f,.268f}){
        quad(wheel-.052f,wheel+.052f,hingeY-.014f,hingeY+.017f,hingeX-.008f,edge);
        m.quad(p(wheel+.040f,hingeY-.012f,hingeX-.008f),p(wheel-.040f,hingeY-.012f,hingeX-.008f),
               p(wheel-.040f,hingeY-.012f,faceX),p(wheel+.040f,hingeY-.012f,faceX),brass,18.f);
    }

    // Engraved "我们" drawn with stroke geometry (cannot turn into a floating overlay).
    const auto line=[&](float at,float a,float b,float x,float y){
        constexpr float height=.184f,width=.211f;
        const float u0=at+a*width,u1=at+x*width,v0=.834f+b*height,v1=.834f+y*height;
        const float du=u1-u0,dv=v1-v0,scale=.0050f/std::hypot(du,dv),nx=-dv*scale,ny=du*scale;
        const auto cut=[&](float u,float v){return p(u,v,faceX-.015f);};
        m.quad(cut(u0+nx,v0+ny),cut(u1+nx,v1+ny),cut(u1-nx,v1-ny),cut(u0-nx,v0-ny),ink,18.f);
    };
    const auto wo=[&](float a,float b,float c,float d){line(-.264f,a,b,c,d);};
    wo(.47f,.94f,.14f,.79f); wo(.07f,.64f,.94f,.66f);
    wo(.40f,.85f,.40f,.17f);wo(.40f,.17f,.36f,.09f);wo(.36f,.09f,.24f,.15f);
    wo(.09f,.36f,.49f,.48f);wo(.58f,.92f,.62f,.55f);wo(.62f,.55f,.72f,.29f);
    wo(.72f,.29f,.85f,.13f);wo(.85f,.13f,.93f,.12f);wo(.93f,.12f,.97f,.26f);
    wo(.87f,.55f,.72f,.34f);wo(.72f,.34f,.48f,.20f);wo(.74f,.86f,.88f,.75f);
    const auto men=[&](float a,float b,float c,float d){line(.049f,a,b,c,d);};
    men(.34f,.91f,.11f,.56f);men(.23f,.73f,.22f,.11f);
    men(.48f,.88f,.59f,.77f);men(.63f,.70f,.92f,.70f);
    men(.92f,.70f,.92f,.14f);men(.92f,.14f,.87f,.09f);men(.87f,.09f,.77f,.14f);
    men(.47f,.71f,.47f,.09f);
}
inline void appendLid(Mesh& m,V origin,float angle){
    const V dark=rgb(31,48,61),metal=rgb(113,134,139),brass=rgb(161,124,76),edge=rgb(195,161,106);
    const auto p=[&](float u,float y,float x){return origin+V{x,y,z-u};};
    // Lid is a real hinged and depth-tested baffle, not visibility keyed text.

    const float sa=std::sin(angle),ca=std::cos(angle);
    const auto q=[&](float u,float down,float depth){
        return p(u,hingeY-down*ca+depth*sa,hingeX-down*sa-depth*ca);};
    const auto lid=[&](float l,float r,float a,float b,float depth,V c){
        m.quad(q(r,b,depth),q(l,b,depth),q(l,a,depth),q(r,a,depth),c,18.f);
    };
    lid(-.387f,.387f,.015f,.264f,.0f,brass);
    // Back of raised cover, plus directional edge highlight and centred thumb rest.
    m.quad(q(-.387f,.264f,-.012f),q(.387f,.264f,-.012f),q(.387f,.015f,-.012f),q(-.387f,.015f,-.012f),dark,18.f);
    lid(-.369f,.369f,.029f,.238f,.001f,metal);
    lid(-.383f,.383f,.241f,.255f,.002f,edge);
    lid(-.104f,.104f,.229f,.250f,.016f,dark);

}
}
