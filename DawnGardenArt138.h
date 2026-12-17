#pragma once
// Silent Drift v138, "Unlit Nursery": local Dawn coordinates. Include after Art.h.
// Display only. Interactive coordinates and history belong to the game caller.
namespace DawnGardenArt138 {
using Layout=DawnGarden138;
inline constexpr V valveStep{Layout::valveX,0.f,Layout::valveZ},bedStep{Layout::bedX,0.f,Layout::bedZ};
inline constexpr V along{Layout::alongX,0.f,Layout::alongZ},bank{Layout::bankX,0.f,Layout::bankZ};
inline constexpr V valve{valveStep.x+bank.x*.90f,0.f,valveStep.z+bank.z*.90f};
inline constexpr V bed{Layout::trayX,0.f,Layout::trayZ};
inline constexpr V serviceFoot{bed.x+along.x*Layout::endAlong+bank.x*Layout::gripSide,0.f,
                               bed.z+along.z*Layout::endAlong+bank.z*Layout::gripSide};
inline V on(V p,float rise){p.y=wardGround(p.x,p.z)+rise;return p;}
inline V point(V at,float u,float v,float y){return at+along*u+bank*v+V{0,y,0};}
inline constexpr int stoneR=83,stoneG=83,stoneB=104;

inline void box(Mesh& m,V at,float u0,float u1,float v0,float v1,float y0,float y1,V top,V wall){
    const V a=point(at,u0,v0,y1),b=point(at,u0,v1,y1),
            c=point(at,u1,v1,y1),d=point(at,u1,v0,y1),down{0,y0-y1,0};
    m.quad(a,b,c,d,top);
    m.quad(b,a,a+down,b+down,wall*.88f);
    m.quad(c,b,b+down,c+down,wall);
    m.quad(d,c,c+down,d+down,wall*.81f);
    m.quad(a,d,d+down,a+down,wall*.97f);
}
inline void rod(Mesh& m,V a,V b,float rad,V pigment,int sides=8){
    if(length(b-a)<.002f)return;
    const V axis=unit(b-a);
    const V seed=std::abs(axis.y)>.86f?V{1,0,0}:V{0,1,0};
    const V u=unit(cross(axis,seed)),v=cross(axis,u);
    for(int j=0;j<sides;++j){
        const float p=2.f*PI*j/sides,q=2.f*PI*(j+1)/sides;
        const V e=(u*std::cos(p)+v*std::sin(p))*rad,f=(u*std::cos(q)+v*std::sin(q))*rad;
        const V tint=pigment*(j%3==0?.88f:j%3==1?1.f:.94f);
        m.quad(a+e,a+f,b+f,b+e,tint);
        m.tri(a,a+f,a+e,pigment*.72f);
        m.tri(b,b+e,b+f,pigment);
    }
}
inline V valveBody(){return on(valve,0);}
inline V bedBody(){return on(bed,0);}
inline V collar(){return point(valveBody(),0,0,.88f);}
inline V handleBase(){return on(serviceFoot,.43f);}
inline V bedSoil(V b,float u,float v,float y){return point(b,u,v,y);}
// Move only the existing decorative copper span, keeping both water fittings.
inline V feedAxis(float t){
    const V start=valve+along*.22f,end=bed-along*1.03f;
    const float bend=std::sin(PI*t);
    return mix(start,end,t)+V{.24f,0.f,-3.12f}*(bend*bend);
}
inline V feedTop(float t,float across,float rise){
    const V axis=unit(feedAxis(sat(t+.015f))-feedAxis(sat(t-.015f)));
    return on(feedAxis(t)+V{axis.z,0.f,-axis.x}*across,rise);
}
inline void feedStrip(Mesh& m,float begins,float ends,float lo,float hi,float y,V color,float material=0.f){
    for(int i=0;i<28;++i){
        const float a=std::max(begins,i/28.f),b=std::min(ends,(i+1)/28.f);
        if(b-a<.0001f)continue;
        m.quad(feedTop(a,lo,y),feedTop(b,lo,y),feedTop(b,hi,y),feedTop(a,hi,y),color,material);
    }
}
inline void pipe(Mesh& m){
    const V copper=rgb(127,100,77),sleeve=rgb(167,135,97),seal=rgb(84,107,105);
    // The narrow top of this sealed feed is glazed. Dark glaze in an empty
    // line, a visible meniscus in a filled line. The feed is not an open
    // gravity ditch: its old outlet may sit above its buried middle section.
    feedStrip(m,0.f,1.f,-.116f,-.075f,.067f,copper);
    feedStrip(m,0.f,1.f,.075f,.116f,.067f,copper);
    feedStrip(m,0.f,1.f,-.075f,.075f,.056f,seal,6.f);
    for(float t:{.16f,.40f,.65f,.86f})
        rod(m,feedTop(t,-.127f,.071f),feedTop(t,.127f,.071f),.019f,sleeve,6);
    rod(m,point(valveBody(),.17f,0,.21f),feedTop(0.f,0.f,.063f),.049f,sleeve);
    const V tap=point(bedBody(),-1.12f,0,.45f);
    rod(m,feedTop(1.f,0.f,.063f),tap,.049f,copper);
    rod(m,tap,point(bedBody(),-.79f,0,.45f),.051f,sleeve);
}
inline void showFeed(Mesh& m,float fill){
    if(fill<=.001f)return;
    feedStrip(m,0.f,fill,-.069f,.069f,.061f,rgb(115,167,161),6.f);
    // A fine edge reflection instead of an emissive quest trail.
    const float lead=std::max(0.f,fill-.105f);
    if(fill<.995f)feedStrip(m,lead,fill,-.069f,.069f,.066f,rgb(169,195,181),6.f);
    else feedStrip(m,0.f,1.f,-.062f,-.037f,.066f,rgb(157,180,165),6.f);
}
inline void leaf(Mesh& m,V node,float side,float reach,float rise,V tint){
    const V tilt=along*side+bank*(side<0?.42f:-.31f);
    const V tip=node+tilt*reach+V{0,rise,0};
    const V fan=unit(cross(V{0,1,0},tilt))*std::max(.025f,reach*.3f);
    const V crest=mix(node,tip,.52f)+V{0,rise*.19f+.017f,0};
    const V l=mix(node,tip,.43f)-fan,r=mix(node,tip,.57f)+fan;
    for(int back=0;back<2;++back){
        if(!back){m.tri(node,l,crest,tint*.75f);m.tri(l,tip,crest,tint*.82f);
                  m.tri(crest,tip,r,tint);m.tri(node,crest,r,tint*1.05f);}
        else{m.tri(node,crest,l,tint*.64f);m.tri(l,crest,tip,tint*.69f);
             m.tri(crest,r,tip,tint*.81f);m.tri(node,r,crest,tint*.76f);}
    }
}
// A damp catch on the original substrate, keyed to an existing shoot and the
// original film front. These are matte surface tints, not added leaves/lights.
inline void rootReflections150(Mesh& m,V b,float u,float v,unsigned grain,float wet){
    if(wet<.025f)return;
    const bool farRim151=v>0.f;
    const auto amount=sat(wet);
    const V stone=rgb(111,107,125),darkEarth=rgb(77,94,86);
    const V catchTint=farRim151?rgb(162,190,160):rgb(200,173,126);
    const float half=.057f+rand01(grain+19u)*.013f;
    // The actual soil consists of 9 small graded panels. Interpolate each
    // underlying panel separately so the damp ovals do not hover or bridge seams.
    for(int column=0;column<9;++column){
        const float left=-.98f+column*.216f,right=left+.214f;
        const float a=std::max(left+.001f,u-half),c=std::min(right-.001f,u+half);
        if(c-a<.002f)continue;
        const float dl=(column%3-1)*.013f,dr=((column+1)%3-1)*.013f;
        const auto cover=[&](float x,float side){
            const float taper=.028f+.032f*(1.f-sat(std::abs(x-u)/half));
            const float rise=.2094f+mix(dl,dr,sat((x-left)/(right-left)));
            return bedSoil(b,x,v+side*taper,rise);
        };
        const float split=std::clamp(u,a,c);
        const V damp=mix(darkEarth,catchTint,.72f*amount);
        if(split-a>.001f)m.quad(cover(a,-1.f),cover(a,1.f),cover(split,1.f),cover(split,-1.f),damp);
        if(c-split>.001f)m.quad(cover(split,-1.f),cover(split,1.f),cover(c,1.f),cover(c,-1.f),damp);
    }
    // Wrap a short sheen over the visible face of the matching existing rim.
    // The lip hides parts of the wet soil from a shallow aisle view; the glaze
    // and original stem at the same u keep each of the 7 positions distinct.
    const float top=farRim151?.350f:.282f;
    const float outer=farRim151?.330f:-.430f;
    const float inner=farRim151?.372f:-.360f;
    const float low=top-(farRim151?.037f:.032f);
    const float a=u-half,c=u+half;
    const V glaze=mix(stone,catchTint,.86f*amount),facet=mix(stone*.88f,catchTint,.76f*amount);
    const auto onTop=[&](float x,float side){return bedSoil(b,x,side,top+.0013f);};
    m.quad(onTop(a,outer),onTop(a+.018f,inner),onTop(c-.021f,inner),onTop(c,outer),glaze);
    const auto onFace=[&](float x,float y){return bedSoil(b,x,outer-.0009f,y);};
    m.quad(onFace(a,top-.0005f),onFace(c,top-.0005f),onFace(c-.022f,low),onFace(a+.018f,low),facet);
}

} // namespace DawnGardenArt138

inline Mesh makeDawnGardenFixed138(){
    using namespace DawnGardenArt138;
    Mesh m;
    const V rock=rgb(stoneR,stoneG,stoneB),stone=rgb(111,107,125),body=rgb(60,65,81),
            brass=rgb(166,122,74),ceramic=rgb(212,190,159),grout=rgb(49,52,69);
    const V valveFloor=valveBody(),b=bedBody();
    // Bury plinth corners; the foot of each part stays below the actual rendered grade.
    box(m,valveFloor,-.33f,.31f,-.24f,.24f,-.16f,.13f,stone,rock);
    box(m,valveFloor,-.21f,.20f,-.16f,.16f,.10f,.55f,rock,body);
    box(m,valveFloor,-.24f,.19f,-.17f,.15f,.51f,.60f,stone,rock);
    rod(m,point(valveFloor,0,0,.53f),collar(),.100f,brass);
    rod(m,point(valveFloor,0,0,.72f),point(valveFloor,0,0,.80f),.131f,body);
    // Pale, non-emissive ceramic collar stays legible under permanent dusk.
    rod(m,point(valveFloor,0,0,.81f),point(valveFloor,0,0,.856f),.115f,ceramic);
    box(m,b,-1.16f,1.09f,-.43f,.46f,-.21f,.12f,rock,grout);
    box(m,b,-1.16f,1.09f,-.43f,-.33f,.1f,.282f,stone,rock);
    box(m,b,-1.03f,.94f,-.344f,-.329f,.223f,.279f,ceramic,stone);
    box(m,b,-1.16f,1.09f,.33f,.46f,.1f,.35f,stone,rock);
    box(m,b,-1.16f,-1.f,-.33f,.33f,.1f,.35f,stone,rock);
    box(m,b,.96f,1.09f,-.33f,.33f,.1f,.35f,stone,rock);
    // Light grazing edges are an inlay, not a whole rim glowing in the dark.
    for(float x:{-.80f,-.28f,.43f,.78f}){
        box(m,b,x,x+.095f,-.430f,-.421f,.205f,.275f,brass,brass*.8f);
        box(m,b,x+.04f,x+.20f,.375f,.407f,.347f,.356f,stone*1.09f,rock);
    }
    box(m,b,-.99f,.94f,-.098f,.099f,.16f,.19f,grout,rock);
    box(m,on(serviceFoot,0),-.17f,.19f,-.14f,.14f,-.12f,.165f,stone,rock);
    rod(m,on(serviceFoot,.115f),handleBase(),.094f,body);
    // The one end grip still operates the original divider through a
    // low continuous linkage pinned to the outside of the old tray.
    const V endPin=point(b,.96f,-.468f,.208f),inletPin=point(b,-.968f,-.468f,.208f);
    rod(m,handleBase()-V{0,.071f,0},endPin,.032f,brass);
    rod(m,endPin,inletPin,.023f,brass,6);
    rod(m,inletPin,point(b,-.968f,-.410f,.228f),.024f,brass,6);
    for(float u:{-.76f,-.08f,.65f})
        rod(m,point(b,u,-.478f,.208f),point(b,u,-.406f,.208f),.015f,brass*.80f,6);
    rod(m,handleBase()-along*.10f,handleBase()+along*.10f,.076f,brass);
    pipe(m);
    return m;
}
inline void appendDawnGardenState138(Mesh& m,bool valveOpen,bool watered,float flow01){
    using namespace DawnGardenArt138;
    const V b=bedBody(),bronze=rgb(179,134,82),grip=rgb(226,197,146),iron=rgb(65,63,77);
    // World phase stays where it was. Its first 34% stops at the closed
    // divider; only the subsequent lever-driven span belongs inside the tray.
    constexpr float inletShare=.34f;
    const float supply=watered?1.f:sat(flow01/inletShare);
    const float film=watered?1.f:sat((flow01-inletShare)/(1.f-inletShare));
    if(valveOpen)showFeed(m,supply);
    // Unpowered: grip points across the pipe. Primed: grip aligns along it.
    const V main=valveOpen?along:bank;
    rod(m,collar()-main*.23f,collar()+main*.23f,.045f,bronze);
    rod(m,collar()+main*.14f,collar()+main*.27f,.062f,grip);
    // Press lever lies back after the physical action; no strobing light or phantom plant.
    const bool pressed=watered||flow01>.36f;
    const V p=handleBase(),tip=p-bank*(pressed?.275f:.112f)+V{0,pressed?.052f:.255f,0};
    rod(m,p,tip,.037f,iron);
    rod(m,tip-along*.105f,tip+along*.105f,.047f,grip);
    for(int i=0;i<9;++i){
        const float u=-.98f+i*.216f,right=u+.214f;
        V dry=mix(rgb(98,77,75),rgb(130,103,91),rand01(138901u+31u*i));
        const float wet=watered?1.f:smooth((film-((i+1)/11.f))/.17f);
        const V soil=mix(dry,rgb(77,94,86),wet*.92f);
        const float dl=(i%3-1)*.013f,dr=((i+1)%3-1)*.013f;
        const auto f=[&](float u0,float z){return bedSoil(b,u0,z,.208f+(u0==u?dl:dr));};
        m.quad(f(u,-.317f),f(u,-.083f),f(right,-.083f),f(right,-.315f),soil);
        m.quad(f(u,.082f),f(u,.322f),f(right,.322f),f(right,.082f),soil*.94f);
        if(wet<.27f){
            const V a=bedSoil(b,u+.013f,-.15f+dr,.224f+dl),
                    c=bedSoil(b,u+.116f,-.235f+dl,.224f+dr);
            m.tri(a,c,c+along*.065f+bank*.048f,rgb(79,64,66));
        }
    }
    if(film>0.f){
        const float tail=mix(-.79f,.855f,film);
        const auto waterPoint=[&](float u,float v,float y){return bedSoil(b,u,v,y);};
        m.quad(waterPoint(-.79f,-.072f,.226f),waterPoint(-.79f,.070f,.226f),waterPoint(tail,.067f,.226f),waterPoint(tail,-.073f,.226f),
               watered?rgb(105,139,135):rgb(125,175,168),6.f);
        m.quad(waterPoint(-.79f,-.071f,.229f),waterPoint(-.79f,-.040f,.229f),waterPoint(tail,-.041f,.229f),waterPoint(tail,-.073f,.229f),
               rgb(176,201,181),6.f);
        if(!watered)rod(m,waterPoint(-.79f,.008f,.448f),waterPoint(-.687f,.005f,.231f),.024f,rgb(165,202,185),6);
    }
    // The same seven seedlings are already present under the dry divider.
    // Water only relaxes their posture and changes reflected color.
    for(int i=0;i<7;++i){
        const uint32_t grain=1387u+73u*i;
        const float u=-.77f+i*.246f+(rand01(grain)-.5f)*.043f;
        const float v=i%2==0?.214f:-.226f;
        const float h=.146f+rand01(grain+3u)*.081f;
        const float relax=watered?1.f:.94f;
        const V root=bedSoil(b,u,v,.218f);
        const V stem=root+V{0,h*relax,0}+along*((i%2==0?.015f:-.030f)*(watered?1.f:1.30f));
        const float rootFilm150=watered?1.f:film<=0.f?0.f:
            smooth((mix(-.79f,.855f,film)-u)/.128f);
        rod(m,root,stem,.011f,mix(watered?rgb(95,145,108):rgb(107,126,97),
            i%2?rgb(186,181,124):rgb(155,195,153),rootFilm150*.69f),6);
        rootReflections150(m,b,u,v,grain,rootFilm150);
        const V pigment=mix(rgb(122,149,103),rgb(147,158,121),rand01(grain+5u));
        const V light=mix(watered?mix(pigment,rgb(166,194,145),.32f):pigment,
            i%2?rgb(190,182,126):rgb(150,190,141),.28f*rootFilm150);
        leaf(m,mix(root,stem,.68f),(i%2==0?-1.f:1.f),.108f,.039f*relax,light);
        leaf(m,stem,(i%2==0?1.f:-1.f),.085f,.063f*relax,light*.96f);
    }
}

