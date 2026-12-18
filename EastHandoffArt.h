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
inline float deckOfPaper(float shelf,float localZ){return shelf+.108f+.82f*(localZ+.19f);}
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
    // The steeper receipt cradle is held by two full-height steel cheeks.
    // Their bottoms key into the same frame, and their inner faces clear
    // the travelling tray and fasteners throughout the existing slot.
    for(float cheek:{-.021f,.955f}){
        constexpr float from=-.188f,to=.427f,half=.017f;
        const V a{x,h,z};
        const auto top=[&](float u,float zz){return V{a.x+u,deckOfPaper(h,zz)+.026f,a.z+zz};};
        const auto seat=[&](float u,float zz){return V{a.x+u,h+.022f,a.z+zz};};
        const float l=cheek-half,r=cheek+half;
        m.quad(top(l,from),top(l,to),top(r,to),top(r,from),ivory);
        m.quad(top(l,to),top(l,from),seat(l,from),seat(l,to),slate);
        m.quad(top(r,from),top(r,to),seat(r,to),seat(r,from),slate);
        m.quad(top(l,from),top(r,from),seat(r,from),seat(l,from),iron);
    }
    // The same physical black cover: genuine shadow over stowed paper,
    // not a HUD mask; keep both ends joined to the reprofiled cheeks.
    slopedVolume(m,h,-.038f,.973f,.103f,.452f,.064f,.050f,slate,iron);
    slopedVolume(m,h,-.039f,.974f,.103f,.115f,.066f,.002f,brass,slate);
}
inline void appendMotion(Mesh& m,float press,unsigned sealedImpressions){
    press=clamp01(press);
    const float h=serviceShelfY();
    const V iron=rgb(61,65,68),walnut=rgb(104,82,63),heavyBrass=rgb(164,129,82);
    const V brassRim=rgb(125,106,78),paper=rgb(225,210,177),bevel=rgb(132,104,81);
    const V squareInk=rgb(70,54,52),diagonalInk=rgb(74,52,49);
    const float d=.330f*slide(press);
    const float palm=h+.188f-.086f*press;
    pressBox(m,-.674f,-.386f,-.297f,-.176f,palm-.022f,palm,heavyBrass,walnut);
    pressBox(m,-.645f,-.415f,-.287f,-.189f,palm,palm+.005f,walnut,iron);
    for(float s:{-.61f,-.45f})
        pressBox(m,s-.012f,s+.012f,-.240f,-.216f,h+.052f,palm-.011f,heavyBrass,iron);

    // Small tangible yoke transfers the palm stroke into the sloped runner.
    pressBox(m,-.462f,-.438f,-.226f,-.143f,h+.002f,h+.060f,walnut,iron);
    pressBox(m,-.508f,.057f,-.161f,-.128f,h-.007f,h+.016f,walnut,iron);
    const float foot=.109f-d;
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
    slopedVolume(m,h,.003f,.926f,foot,.441f-d,-.010f,.013f,walnut,iron);
    for(float edge:{.009f,.922f})
        slopedVolume(m,h,edge-.008f,edge+.008f,.119f-d,.435f-d,.005f,.016f,brassRim,iron);
    const float front=.117f-d,back=.435f-d;
    slopedVolume(m,h,.018f,.914f,front,back,-.011f,.003f,paper,walnut);
    const auto sheetPoint=[&](float u,float zz,float depth){
        return V{x+u,deckOfPaper(h,zz)+depth,z+zz};
    };
    const auto panel=[&](float l,float r,float f,float b,float depth,V pigment){
        m.quad(sheetPoint(l,f,depth),sheetPoint(l,b,depth),sheetPoint(r,b,depth),sheetPoint(r,f,depth),pigment);
    };
    // These are two original stylised impression shapes, not text, glowing
    // indicators or quest icons. Paper above each recess is truly absent.
    const auto emboss=[&](float lo,float hi,float a,float b,float f,float backOfMark,
                          unsigned required,bool square,V pigment){
        panel(lo,hi,front,f,0.f,paper);
        panel(lo,hi,backOfMark,back,0.f,paper);
        panel(lo,a,f,backOfMark,0.f,paper);
        panel(b,hi,f,backOfMark,0.f,paper);
        if(sealedImpressions<required){panel(a,b,f,backOfMark,0.f,paper);return;}
        constexpr int n=5;
        const auto cuts=[&](int i,int j){
            if(i<0||j<0||i>=n||j>=n)return false;
            return square?(i==0||i==n-1||j==0||j==n-1):(std::abs(i-2)+std::abs(j-2)<=2);
        };
        const auto u=[&](int i){return mix(a,b,float(i)/float(n));};
        const auto v=[&](int j){return mix(f,backOfMark,float(j)/float(n));};
        const auto bevelWall=[&](float l,float zz,float r,float end){
            m.quad(sheetPoint(l,zz,0.f),sheetPoint(r,end,0.f),
                   sheetPoint(r,end,-.009f),sheetPoint(l,zz,-.009f),bevel);
        };
        for(int j=0;j<n;++j)for(int i=0;i<n;++i){
            const bool groove=cuts(i,j);
            panel(u(i),u(i+1),v(j),v(j+1),groove?-.009f:0.f,groove?pigment:paper);
            if(!groove)continue;
            if(!cuts(i-1,j))bevelWall(u(i),v(j),u(i),v(j+1));
            if(!cuts(i+1,j))bevelWall(u(i+1),v(j+1),u(i+1),v(j));
            if(!cuts(i,j-1))bevelWall(u(i+1),v(j),u(i),v(j));
            if(!cuts(i,j+1))bevelWall(u(i),v(j+1),u(i+1),v(j+1));
        }
    };
    // At the first detent the square flange clears the real front face.
    // The diagonal head writes its own larger impression at the second.
    emboss(.018f,.460f,.063f,.348f,.126f-d,.248f-d,1u,true,squareInk);
    emboss(.460f,.914f,.574f,.886f,.273f-d,.422f-d,2u,false,diagonalInk);
    for(int i=0;i<7;++i){
        const float u=.206f+.523f*(float(i)/6.f),width=i==0||i==6?.006f:.003f;
        panel(u-width,u+width,.119f-d,.124f-d,.0006f,bevel);
    }
}
}
