#pragma once
// 《静默漂移》v143 沉没邮局。Existing floor, new low sorting fixture.
namespace PostalShelf143 {
    inline constexpr float x=32.66f,z=34.08f;
    inline float ground(float xx,float zz){return shoreSurfaceGrid().height(xx,zz);}
    inline V point(float u,float y,float v,float bed){return {x+u,bed+y,z+v};}
    inline constexpr float northGrip=1.075f,southGrip=-1.10f;
    inline void linkage(Mesh& m,V a,V b,float size,V tone){
        const V axis=unit(b-a);
        if(length(axis)<.5f)return;
        const V crosswise=unit(cross(axis,std::abs(axis.y)>.93f?V{1,0,0}:V{0,1,0}))*size;
        const V thick=unit(cross(axis,crosswise))*size;
        const V corner[]{crosswise+thick,crosswise-thick,thick*(-1.f)-crosswise,thick-crosswise};
        for(int i=0;i<4;++i){
            const V l=corner[i],r=corner[(i+1)%4];
            m.quad(a+l,b+l,b+r,a+r,tone*(i%2?.76f:1.f),18.f);
        }
        m.quad(a+corner[0],a+corner[1],a+corner[2],a+corner[3],tone*.81f,18.f);
        m.quad(b+corner[3],b+corner[2],b+corner[1],b+corner[0],tone,18.f);
    }
    // Incised, worn soles on the actual sloped bank, not a new step.
    // Clip each original terrain face in plan; never flatten the support.
    inline void bankWear146(Mesh& m,float xLo,float xHi,float zLo,float zHi,V pigment){
        const auto& bank=shoreSurfaceGrid();
        const auto clip=[&](std::array<V,12>& face,size_t count,bool alongX,float limit,bool positive){
            std::array<V,12> next{};
            size_t written=0;
            const auto axis=[&](V a){return alongX?a.x:a.z;};
            const auto inside=[&](V a){return positive?axis(a)>=limit:axis(a)<=limit;};
            for(size_t j=0;j<count;++j){
                const V a=face[(j+count-1)%count],b=face[j];
                const bool insideA=inside(a),insideB=inside(b);
                if(insideA!=insideB)next[written++]=mix(a,b,(limit-axis(a))/(axis(b)-axis(a)));
                if(insideB)next[written++]=b;
            }
            face=next;
            return written;
        };
        const auto face=[&](V a,V b,V c){
            std::array<V,12> clipped{a,b,c};
            auto size=clip(clipped,3,true,xLo,true);
            size=clip(clipped,size,true,xHi,false);
            size=clip(clipped,size,false,zLo,true);
            size=clip(clipped,size,false,zHi,false);
            if(size<3)return;
            for(size_t i=0;i<size;++i){
                if(clipped[i].y<WATER+.105f)return;
                clipped[i].y+=.010f; // depth separation, not a geometric deck
            }
            for(size_t i=2;i<size;++i){
                if(length(cross(clipped[i-1]-clipped[0],clipped[i]-clipped[0]))<.00002f)continue;
                m.tri(clipped[0],clipped[i-1],clipped[i],pigment);
            }
        };
        for(size_t row=1;row<bank.north.size();++row){
            if(bank.north[row]<=zLo||bank.north[row-1]>=zHi)continue;
            for(size_t col=1;col<bank.east.size();++col){
                if(bank.east[col]<=xLo||bank.east[col-1]>=xHi)continue;
                const float w=bank.east[col-1],e=bank.east[col],s=bank.north[row-1],n=bank.north[row];
                const V sw{w,bank.height(w,s),s},nw{w,bank.height(w,n),n};
                const V se{e,bank.height(e,s),s},ne{e,bank.height(e,n),n};
                face(sw,nw,ne);face(sw,ne,se);
            }
        }
    }
    inline Mesh makeFixture(){
        Mesh m;m.vertices.reserve(1180);
        // Very small, broken edge scuffs at the two real footing locations.
        // Leave the continuous foreground hillside, plant roots and collision.
        for(float stopZ:{32.76f,35.40f}){
            bankWear146(m,32.870f,33.315f,stopZ-.125f,stopZ+.106f,rgb(156,150,115));
            bankWear146(m,32.955f,33.18f,stopZ-.204f,stopZ-.151f,rgb(128,132,98));
            bankWear146(m,33.192f,33.284f,stopZ+.134f,stopZ+.173f,rgb(171,161,124));
        }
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
        // Keep the old posts and sorting board. These two pinned rods carry
        // the actual controls out to dry players' reach, rather than a second copy.
        for(float end:{southGrip,northGrip}){
            const float inner=end<0?-.74f:.74f;
            linkage(m,point(-.035f,.79f,inner,y),point(1.0f,1.045f,end,y),.067f,iron);
            linkage(m,point(.09f,.91f,inner,y),point(1.0f,1.075f,end,y),.033f,brass);
            q(.94f,1.05f,end-.059f,end+.059f,1.005f,1.119f,brass,iron);
        }
        // A shallow, south-facing cubby on one braced extension. The
        // retaining arm and knee stay connected to the original frame.
        linkage(m,point(.025f,.83f,-.69f,y),point(1.53f,.84f,-.68f,y),.096f,oldJade);
        linkage(m,point(.17f,.43f,-.63f,y),point(1.56f,.77f,-.67f,y),.071f,iron);
        linkage(m,point(.19f,.48f,-.605f,y),point(.19f,.77f,-.555f,y),.041f,brass);
        q(.98f,1.67f,-.94f,-.58f,.69f,.780f,brass,iron);
        q(.98f,1.67f,-.94f,-.58f,1.216f,1.29f,brass,iron);
        q(.98f,1.039f,-.94f,-.58f,.77f,1.23f,oldJade,iron);
        q(1.611f,1.67f,-.94f,-.58f,.77f,1.23f,oldJade,iron);
        q(1.039f,1.611f,-.665f,-.58f,.76f,1.235f,rgb(42,48,54),iron);
        // Old paper belongs to the rack, not to the vacant cubby.
        for(float v:{-.443f,.443f}){
            const auto p=[&](float zz,float h){return point(-.031f,h,v+zz,y);};
            m.quad(p(-.108f,.934f),p(-.108f,1.18f),p(.099f,1.16f),p(.115f,.934f),paper,18.f);
        }
        return m;
    }
    inline void appendMotion(Mesh& m,float tongue,float reveal,bool armed){
        const float y=ground(x,z);
        const V brass=rgb(199,144,83),wood=rgb(81,107,105),ivory=rgb(243,215,153);
        const float open=smooth(sat(tongue)),down=smooth(sat(reveal));
        const auto world=[&](float u,float h,float v){return point(u,h,v,y);};
        const auto handle=[&](V pivot,V tip,float span,V ink){
            linkage(m,pivot,tip,.033f,rgb(43,61,66));
            linkage(m,tip-V{0,0,span},tip+V{0,0,span},.039f,ink);
        };
        const float turn=1.28f*open;
        const V pivot=world(.994f,1.078f,northGrip);
        const V finger=world(1.05f,1.078f+.26f*std::cos(turn),northGrip+.13f*std::sin(turn));
        // Real pivot plate beside the north grip. Its sides stay attached
        // through the twist; a contrasting diagonal identifies its motion
        // without a billboard or an extra gameplay interaction.
        const V lift{0,.284f*std::cos(turn),.176f*std::sin(turn)};
        const V across{.122f,0,0};
        const V deep=unit(cross(across,lift))*.015f;
        const V plateLeft=pivot-across+deep,plateRight=pivot+across+deep;
        const V upperRight=plateRight+lift,upperLeft=plateLeft+lift;
        const V opposite=deep*(-2.f);
        const V verdigris=rgb(61,111,111), edgeMetal=rgb(203,156,92);
        m.quad(plateLeft,plateRight,upperRight,upperLeft,verdigris,18.f);
        m.quad(upperLeft+opposite,upperRight+opposite,plateRight+opposite,plateLeft+opposite,verdigris*.82f,18.f);
        linkage(m,plateLeft,upperLeft,.013f,edgeMetal);linkage(m,plateRight,upperRight,.013f,edgeMetal);
        linkage(m,upperLeft,upperRight,.014f,edgeMetal);
        linkage(m,plateLeft+lift*.28f,plateRight+lift*.72f,.011f,edgeMetal);
        handle(pivot,finger,.062f,mix(brass,ivory,open));
        handle(world(.994f,1.078f,southGrip),
               world(1.05f+.014f*down,1.306f-.204f*down,southGrip),
               .077f,armed?mix(brass,ivory,.30f+.44f*down):brass);
        // The physical slot door retreats into the fascia as the pressure
        // arm lowers. No image, letter or name fills the opening.
        const float coverTop=mix(1.209f,.782f,down);
        if(coverTop>.789f){
            const V a=world(1.04f,.783f,-.947f),b=world(1.61f,.783f,-.947f),
                    c=world(1.61f,coverTop,-.947f),d=world(1.04f,coverTop,-.947f);
            m.quad(a,b,c,d,wood,18.f);m.quad(d,c,b,a,wood,18.f);
        }
        if(down>.01f){
            const V glow=mix(rgb(112,91,67),ivory,down*.80f);
            const auto rim=[&](float a,float b,float lo,float hi,float depth){
                const V u=world(a,lo,depth),v=world(b,lo,depth),w=world(b,hi,depth),q=world(a,hi,depth);
                m.quad(u,v,w,q,glow,2.f);m.quad(q,w,v,u,glow,2.f);
            };
            rim(1.060f,1.087f,.79f,1.185f,-.735f);
            rim(1.565f,1.592f,.79f,1.185f,-.735f);
            rim(1.085f,1.572f,.79f,.816f,-.736f);
            rim(1.085f,1.572f,1.159f,1.185f,-.736f);
        }
    }
}
