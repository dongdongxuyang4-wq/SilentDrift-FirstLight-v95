#pragma once
// 《静默漂移》v143 沉没邮局。Existing floor, new low sorting fixture.
namespace PostalShelf143 {
    inline constexpr float x=32.66f,z=34.08f;
    inline float ground(float xx,float zz){return shoreSurfaceGrid().height(xx,zz);}
    inline V point(float u,float y,float v,float bed){return {x+u,bed+y,z+v};}
    inline Mesh makeFixture(){
        Mesh m;m.vertices.reserve(450);
        const float y=ground(x,z);
        const V iron=rgb(38,60,73),oldJade=rgb(67,117,115),brass=rgb(185,132,82),
                paper=rgb(229,214,171),stone=rgb(99,117,127);
        const auto q=[&](float u,float u1,float v,float v1,float low,float hi,V cap,V wall){
            shipDeckSlab(m,point(u,hi,v,y),point(u,hi,v1,y),point(u1,hi,v1,y),point(u1,hi,v,y),hi-low,cap,wall);
        };
        for(float s:{-1.f,1.f})for(float t:{-1.f,1.f}){
            const float u=s*.20f,v=t*.60f;
            float foot=ground(x+u,z+v)-y;
            foot=std::min({foot,ground(x+u-.092f,z+v-.10f)-y,ground(x+u+.092f,z+v+.10f)-y});
            q(u-.118f,u+.118f,v-.148f,v+.148f,foot-.22f,foot+.15f,stone,iron);
            q(u-.060f,u+.060f,v-.086f,v+.086f,foot+.09f,.80f,brass,iron);
        }
        q(-.27f,.104f,-.84f,.84f,.71f,.84f,oldJade,iron);
        q(-.266f,.132f,-.86f,.86f,.84f,.88f,brass,iron);
        q(-.23f,-.041f,-.766f,.766f,.88f,1.52f,oldJade,iron);
        for(float end:{-.75f,.75f})q(-.048f,.077f,end-.037f,end+.037f,.88f,1.54f,brass,iron);
        q(-.266f,.118f,-.80f,.80f,1.51f,1.58f,brass,iron);
        q(-.043f,.06f,-.538f,-.51f,.89f,1.48f,brass,iron);
        q(-.043f,.06f,.51f,.538f,.89f,1.48f,brass,iron);
        for(float u:{-.47f,.47f}){
            const float zz=u<0?-1.075f:1.08f;
            const float terminal=ground(x+.105f,z+zz)-y;
            q(-.025f,.223f,zz-.13f,zz+.13f,terminal-.16f,terminal+.12f,stone,iron);
            q(.026f,.093f,zz-.03f,zz+.03f,terminal+.08f,1.01f,brass,iron);
            q(.008f,.139f,zz-.09f,zz+.09f,1.00f,1.06f,paper,oldJade);
            q(.055f,.222f,zz-.045f,zz+.045f,1.06f,1.09f,brass,iron);
        }
        // Real paper corners on either side; the centre stays an empty slot.
        for(float v:{-.443f,.443f}){
            const auto p=[&](float zz,float h){return point(-.031f,h,v+zz,y);};
            m.quad(p(-.108f,.934f),p(-.108f,1.18f),p(.099f,1.16f),p(.115f,.934f),paper,18.f);
        }
        return m;
    }
    inline void appendMotion(Mesh& m,float tongue,float reveal,bool armed){
        const float y=ground(x,z);
        const V frame=rgb(117,151,144),dark=rgb(24,39,49),bronze=rgb(188,127,66),ivory=rgb(247,220,166);
        const float open=smooth(sat(tongue));
        const float down=smooth(sat(reveal));
        const auto side=[&](float extent,float lift,float front,std::array<V,4>& box){
            const float cosine=std::cos(1.39f*open),sine=std::sin(1.39f*open);
            const float here=.052f+sine*.102f;
            box[0]=point(front,.94f+lift,-extent,y);
            box[1]=point(front,.94f+lift,extent,y);
            box[2]=point(here+front,.94f+lift+.57f*cosine,extent,y);
            box[3]=point(here+front,.94f+lift+.57f*cosine,-extent,y);
        };
        std::array<V,4> f{};
        side(.468f,0.f,.038f,f);
        m.quad(f[0],f[3],f[2],f[1],frame,18.f);
        m.quad(f[1],f[2],f[3],f[0],dark,18.f);
        for(float zSide:{-1.f,1.f}){
            const float seam=zSide*.42f;
            const V a=point(.04f,.958f,seam-.018f,y),b=point(.04f,.958f,seam+.018f,y);
            const V d=point(.090f+.102f*std::sin(1.39f*open),.948f+.57f*std::cos(1.39f*open),seam-.018f,y);
            const V c=d+V{0,0,.036f};
            m.quad(a,d,c,b,bronze,18.f);
        }
        // The light comes up inside the inset, not on a world-space billboard.
        const float warm=down;
        const float left=-.354f,right=.354f;
        const auto p=[&](float off,float zz,float yy){return point(off,yy,zz,y);};
        if(warm>.01f){
            m.quad(p(-.019f,left,.93f),p(-.019f,left,1.46f),p(-.019f,right,1.46f),p(-.019f,right,.93f),
                mix(dark,rgb(77,68,54),warm),18.f);
            for(float sign:{-1.f,1.f}){
                const float z0=sign*.280f,z1=sign*.299f;
                m.quad(p(-.016f,std::min(z0,z1),.96f),p(-.016f,std::min(z0,z1),1.415f),
                       p(-.016f,std::max(z0,z1),1.415f),p(-.016f,std::max(z0,z1),.96f),mix(frame,ivory,warm),2.f);
            }
            m.quad(p(-.014f,-.288f,1.392f),p(-.014f,-.288f,1.419f),p(-.014f,.288f,1.419f),p(-.014f,.288f,1.392f),
                   mix(frame,ivory,warm),2.f);
        }
        const float latchY=1.10f-.17f*down;
        const auto lever=[&](float v,float zSide,V color){
            const V base=point(.108f,1.047f,v,y),top=point(.212f,latchY,v,y);
            m.quad(base+V{0,0,-.024f},top+V{0,0,-.041f},top+V{0,0,.041f},base+V{0,0,.024f},color,18.f);
            const float y0=top.y-.018f,y1=top.y+.018f;
            m.quad({top.x,y0,top.z-zSide},{top.x,y1,top.z-zSide},{top.x,y1,top.z+zSide},{top.x,y0,top.z+zSide},color,armed?2.f:18.f);
        };
        lever(-1.075f,.073f,mix(bronze,ivory,down));
    }
}
