#pragma once
#include "EastHandoffTouch.h"

// Same 1.25m triangles as makeArchive. No editable height or camera hooks.
namespace EastHandoffTouch {
inline float stoneAt(float px,float pz){
    constexpr float left=-60.f,front=-38.f,pitch=1.25f;
    const float x0=left+pitch*std::floor((px-left)/pitch);
    const float z0=front+pitch*std::floor((pz-front)/pitch);
    const float u=(px-x0)/pitch,v=(pz-z0)/pitch;
    return archiveTerrain(x0,z0)*(1.f-std::max(u,v))+
           archiveTerrain(x0+pitch,z0+pitch)*std::min(u,v)+
           (u<v?archiveTerrain(x0,z0+pitch)*(v-u):archiveTerrain(x0+pitch,z0)*(u-v));
}
inline void quadVolume(Mesh& m,V a,V b,V c,V d,float depth,V top,V side){
    const V delta{0.f,depth,0.f};
    m.quad(a,b,c,d,top);
    m.quad(b,a,a-delta,b-delta,side);
    m.quad(c,b,b-delta,c-delta,side*.86f);
    m.quad(d,c,c-delta,d-delta,side*.91f);
    m.quad(a,d,d-delta,a-delta,side*.77f);
    m.quad(d-delta,c-delta,b-delta,a-delta,side*.77f);
}
inline void pressBox(Mesh& m,float l,float r,float f,float b,float down,float up,V top,V side){
    quadVolume(m,{x+l,up,z+f},{x+l,up,z+b},{x+r,up,z+b},{x+r,up,z+f},up-down,top,side);
}
inline float serviceShelfY(){return stoneAt(x,z)+.95f;}
inline float deckOfPaper(float shelf,float localZ){return shelf+.071f+.42f*(localZ+.11f);}
inline void slopedVolume(Mesh& m,float shelf,float l,float r,float f,float b,float over,float depth,V top,V side){
    const float fy=deckOfPaper(shelf,f)+over,by=deckOfPaper(shelf,b)+over;
    quadVolume(m,{x+l,fy,z+f},{x+l,by,z+b},{x+r,by,z+b},{x+r,fy,z+f},depth,top,side);
}
inline void appendFixture(Mesh& m){
    const float h=serviceShelfY();
    const V iron=rgb(45,55,68),slate=rgb(68,73,83),oxide=rgb(118,90,66),brass=rgb(157,129,91);
    const V ivory=rgb(158,149,128),stone=rgb(112,112,116);
    for(float leg:{-.65f,.81f}){
        for(float u:{-.126f,.294f}){
            constexpr float half=.102f;
            const float l=x+leg-half,r=x+leg+half,f=z+u-half,b=z+u+half;
            const float floor=std::min({stoneAt(l,f),stoneAt(l,b),stoneAt(r,f),stoneAt(r,b)});
            const float top=std::max({stoneAt(l,f),stoneAt(l,b),stoneAt(r,f),stoneAt(r,b)});
            pressBox(m,leg-half,leg+half,u-half,u+half,floor-.112f,top+.054f,stone,iron);
            pressBox(m,leg-.053f,leg+.053f,u-.058f,u+.058f,top+.035f,h-.060f,slate,iron);
        }
        pressBox(m,leg-.09f,leg+.09f,-.235f,.426f,h-.106f,h-.049f,iron,slate);
    }
    pressBox(m,-.81f,.975f,-.278f,.431f,h-.080f,h+.003f,brass,iron);
    pressBox(m,-.75f,.944f,-.233f,.399f,h,h+.035f,slate,iron);
    // Open guides actually key the two moving stems; each stem's small
    // opposing cheeks leave >3mm hand-pad travel clearance.
    for(float s:{-.61f,-.45f}){
        pressBox(m,s-.033f,s-.018f,-.258f,-.174f,h+.022f,h+.077f,brass,iron);
        pressBox(m,s+.018f,s+.033f,-.258f,-.174f,h+.022f,h+.077f,brass,iron);
    }
    pressBox(m,-.67f,-.39f,-.209f,-.164f,h+.022f,h+.072f,iron,slate);
    // The forward rim is below the angled tray's underside, never crossing its face.
    pressBox(m,.004f,.945f,-.243f,-.162f,h+.027f,h+.040f,oxide,iron);
    for(float cheek:{-.021f,.955f})
        slopedVolume(m,h,cheek-.018f,cheek+.018f,-.153f,.410f,.033f,.071f,ivory,slate);
    // True fixed face at z+.103. Fitted to the slope, the paper and the two
    // clips slide below its underside with 9mm minimum local clearance.
    slopedVolume(m,h,-.035f,.965f,.103f,.423f,.064f,.050f,slate,iron);
    slopedVolume(m,h,-.036f,.966f,.103f,.115f,.066f,.002f,brass,slate);
}
inline void appendMotion(Mesh& m,float press){
    press=clamp01(press);
    const float h=serviceShelfY();
    const V iron=rgb(61,65,68),walnut=rgb(104,82,63),heavyBrass=rgb(164,129,82);
    const V brassRim=rgb(125,106,78),paper=rgb(217,199,159),bevel=rgb(126,99,75),cut=rgb(74,59,52);
    const float d=.255f*slide(press);
    const float palm=h+.178f-.071f*press;
    pressBox(m,-.674f,-.386f,-.282f,-.176f,palm-.022f,palm,heavyBrass,walnut);
    pressBox(m,-.645f,-.415f,-.274f,-.189f,palm,palm+.004f,walnut,iron);
    for(float s:{-.61f,-.45f})
        pressBox(m,s-.012f,s+.012f,-.240f,-.216f,h+.052f,palm-.011f,heavyBrass,iron);

    // Small tangible yoke transfers the palm stroke into the sloped runner.
    pressBox(m,-.462f,-.438f,-.226f,-.143f,h+.002f,h+.060f,walnut,iron);
    pressBox(m,-.508f,.057f,-.161f,-.128f,h-.007f,h+.016f,walnut,iron);
    const float foot=.128f-d;
    slopedVolume(m,h,.018f,.048f,foot,foot+.026f,-.021f,.029f,walnut,iron);
    // Telescoping drive rod from the crossbar's end to the moving tray ear.
    const V heel{x+.039f,h+.011f,z-.142f},tip{x+.036f,deckOfPaper(h,foot+.019f)-.029f,z+foot+.019f};
    const auto rod=[&](V a,V b,float half,V tint){
        const V axis=b-a,side{half,0.f,0.f};
        const V crown=unit(V{0.f,axis.z,-axis.y})*half;
        m.quad(a-side+crown,b-side+crown,b+side+crown,a+side+crown,tint);
        m.quad(a+side+crown,b+side+crown,b+side-crown,a+side-crown,iron);
        m.quad(a+side-crown,b+side-crown,b-side-crown,a-side-crown,iron);
        m.quad(a-side-crown,b-side-crown,b-side+crown,a-side+crown,walnut);
    };
    rod(heel,mix(heel,tip,.57f),.015f,walnut);
    rod(mix(heel,tip,.51f),tip,.010f,heavyBrass);
    slopedVolume(m,h,.003f,.926f,foot,.390f-d,-.010f,.013f,walnut,iron);
    for(float edge:{.009f,.922f})
        slopedVolume(m,h,edge-.008f,edge+.008f,.133f-d,.386f-d,.005f,.016f,brassRim,iron);
    const float front=.133f-d,back=.386f-d;
    slopedVolume(m,h,.018f,.914f,front,back,-.0095f,.003f,paper,walnut);
    const auto row=[&](float l,float r,float f,float b,float p,float q,V pigment){
        m.quad({x+l,deckOfPaper(h,f)+p,z+f},{x+l,deckOfPaper(h,b)+p,z+b},
               {x+r,deckOfPaper(h,b)+q,z+b},{x+r,deckOfPaper(h,f)+q,z+f},pigment);
    };
    const auto mark=[&](float middle,float lo,float hi,float f,float b){
        constexpr float outer=.039f,inner=.017f;
        row(lo,hi,front,f,0.f,0.f,paper);
        row(lo,hi,b,back,0.f,0.f,paper);
        row(lo,middle-outer,f,b,0.f,0.f,paper);
        row(middle-outer,middle-inner,f,b,0.f,-.008f,bevel);
        row(middle-inner,middle+inner,f,b,-.008f,-.008f,cut);
        row(middle+inner,middle+outer,f,b,-.008f,0.f,bevel);
        row(middle+outer,hi,f,b,0.f,0.f,paper);
        const auto v=[&](float dx,float zz,float down){return V{x+middle+dx,deckOfPaper(h,zz)+down,z+zz};};
        for(float zz:{f,b}){
            m.tri(v(-outer,zz,0.f),v(-inner,zz,-.008f),v(inner,zz,-.008f),bevel);
            m.tri(v(-outer,zz,0.f),v(inner,zz,-.008f),v(outer,zz,0.f),bevel);
        }
    };
    // Real scars in the paper: the left shows at the first detent;
    // a deeper-positioned right mark clears the hood at the second.
    mark(.156f,.018f,.461f,.148f-d,.238f-d);
    mark(.797f,.461f,.914f,.253f-d,.355f-d);
    // Paper size cues, not glowing directions. Six even subdivisions sit
    // along the same paper margin, beneath the two actual scars.
    for(int i=0;i<7;++i){
        const float u=.156f+.641f*(float(i)/6.f),width=i==0||i==6?.007f:.004f;
        row(u-width,u+width,.135f-d,.142f-d,.0006f,.0006f,bevel);
    }
}
}
