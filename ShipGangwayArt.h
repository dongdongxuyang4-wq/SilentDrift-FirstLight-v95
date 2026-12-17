#pragma once

inline void shipStructuralBeam(Mesh& mesh,V from,V to,float halfWidth,float halfDepth,V paint){
    const V axis=unit(to-from);
    const V right=unit(cross(axis,std::abs(axis.y)>.88f?V{0,0,1}:V{0,1,0}))*halfWidth;
    const V up=unit(cross(right,axis))*halfDepth;
    const V ring[]{right+up,right-up,up*(-1.f)-right,up-right};
    for(int face=0;face<4;++face){
        const int next=(face+1)%4;
        mesh.quad(from+ring[face],from+ring[next],to+ring[next],to+ring[face],paint,18.f);
    }
    mesh.quad(from+ring[3],from+ring[2],from+ring[1],from+ring[0],paint*.80f,18.f);
    mesh.quad(to+ring[0],to+ring[1],to+ring[2],to+ring[3],paint*.86f,18.f);
}

// The structural skin uses the existing flight deck as its upper datum.
// The walkable hull, pressure-door aperture and gangway floor stay authored
// in their established coordinates.
inline Mesh makeShipExterior(){
    Mesh mesh;
    const V enamel=rgb(92,128,144),upper=rgb(123,154,160),bed=rgb(57,82,103);
    const V dark=rgb(33,52,67),rim=rgb(147,168,169),bronze=rgb(169,128,79);
    const V signal=rgb(140,219,211),marker=rgb(241,177,105);
    constexpr float hatch=FlightForeHatchZ;
    const auto block=[&](float left,float right,float aft,float fore,float low,float high,V face,V shade){
        const auto count=mesh.vertices.size();
        shipDeckSlab(mesh,{left,high,aft},{left,high,fore},{right,high,fore},{right,high,aft},high-low,face,shade);
        for(size_t i=count;i<mesh.vertices.size();++i)mesh.vertices[i].material=18.f;
    };
    const auto paired=[&](float side,float inner,float outer,float aft,float fore,float low,float high,V face,V shade){
        block(side>0?inner:-outer,side>0?outer:-inner,aft,fore,low,high,face,shade);
    };
    const auto outward=[&](float side,V a,V b,V c,V e,V paint,float material=18.f){
        a.x*=side;b.x*=side;c.x*=side;e.x*=side;
        if(side>0)mesh.quad(a,b,c,e,paint,material);
        else mesh.quad(b,a,e,c,paint,material);
    };
    struct Section{float z,beam,drop;};
    static constexpr Section keel[]{
        {-32.8f,2.0f,2.4f},{-30.6f,6.8f,4.8f},{-27.0f,9.5f,7.3f},
        {-17.4f,10.3f,10.1f},{-3.0f,11.6f,11.7f},{9.0f,12.0f,12.8f},
        {21.6f,11.35f,12.4f},{30.7f,10.80f,11.4f},{37.3f,10.32f,9.70f},
        {39.94f,9.62f,8.35f},{41.29f,7.31f,7.32f},{42.68f,4.24f,6.10f},
        {43.55f,1.82f,4.95f},{43.78f,.19f,4.34f}
    };
    const auto chine=[&](const Section& s,size_t layer){
        static constexpr float width[]{1.f,.994f,.92f,.72f,.43f,.17f,0.f};
        static constexpr float descent[]{0.f,.092f,.24f,.49f,.77f,.98f,1.f};
        const float crown=s.z<=hatch?-.56f:
            std::min(-.56f,gangwayHeight(0.f,s.z+FlightWorldOrigin.z)-FlightWorldOrigin.y-.49f);
        return V{s.beam*width[layer],crown-s.drop*descent[layer],s.z};
    };
    const V fields[]{upper,enamel,bed,bed*.85f,dark,bed*.65f};
    for(size_t i=1;i<std::size(keel);++i){
        const auto& a=keel[i-1];const auto& b=keel[i];
        const auto deckA=chine(a,0),deckB=chine(b,0);
        mesh.quad({-deckA.x,deckA.y,a.z},{-deckB.x,deckB.y,b.z},deckB,deckA,bed,18.f);
        for(float side:{-1.f,1.f}){
            for(size_t layer=0;layer<std::size(fields);++layer){
                const V a0=chine(a,layer),b0=chine(b,layer);
                const V a1=chine(a,layer+1),b1=chine(b,layer+1);
                outward(side,a0,b0,b1,a1,fields[layer]*(i%2?.98f:1.025f));
            }
            const V a0=chine(a,1)+V{.028f,0,0},b0=chine(b,1)+V{.028f,0,0};
            const V a1=mix(a0,chine(a,2),.112f)+V{.028f,0,0};
            const V b1=mix(b0,chine(b,2),.112f)+V{.028f,0,0};
            if(i>=3&&i<=12)outward(side,a0,b0,b1,a1,i==9||i==10?bronze:rim);
        }
    }
    for(const auto& edge:{keel[0],keel[std::size(keel)-1]}){
        for(float side:{-1.f,1.f}){
            const V top=chine(edge,0),center{0,top.y,top.z};
            for(size_t i=0;i<std::size(fields);++i){
                const V a=chine(edge,i),b=chine(edge,i+1);
                mesh.tri({side*a.x,a.y,a.z},{side*b.x,b.y,b.z},center,bed,18.f);
            }
        }
    }

    // Sections of the bridge cowl are outside or above the existing windows,
    // including the bevel around the forward observation glazing.
    struct Cowl{float z,beam,crown;};
    static constexpr Cowl cowl[]{
        {19.80f,9.22f,6.54f},{23.35f,9.93f,7.28f},{29.80f,10.43f,7.94f},
        {35.43f,10.48f,7.82f},{38.35f,10.67f,7.53f},{40.10f,10.58f,7.04f}
    };
    const auto cowlPoint=[](const Cowl& a,int edge){
        if(edge==0)return V{a.beam,4.60f,a.z};
        if(edge==1)return V{a.beam*.979f,6.13f,a.z};
        if(edge==2)return V{a.beam*.831f,6.67f,a.z};
        if(edge==3)return V{a.beam*.60f,a.crown,a.z};
        return V{0,a.crown+.12f,a.z};
    };
    for(size_t i=1;i<std::size(cowl);++i)for(float side:{-1.f,1.f}){
        for(int edge=0;edge<4;++edge)
            outward(side,cowlPoint(cowl[i-1],edge+1),cowlPoint(cowl[i],edge+1),
                cowlPoint(cowl[i],edge),cowlPoint(cowl[i-1],edge),edge<2?enamel:upper);
    }
    for(float side:{-1.f,1.f}){
        const V nose[]{cowlPoint(cowl[5],4),cowlPoint(cowl[5],3),cowlPoint(cowl[5],2),
                       cowlPoint(cowl[5],1),cowlPoint(cowl[5],0)};
        const V brim[]{ {0,4.46f,40.86f},{6.33f,4.49f,40.70f},{9.02f,4.54f,40.58f},
                        {10.48f,4.65f,40.42f},{10.58f,4.60f,40.10f} };
        for(int i=0;i<4;++i){
            outward(side,nose[i],brim[i],brim[i+1],nose[i+1],i%2?enamel:upper);
            shipStructuralBeam(mesh,{side*brim[i].x,brim[i].y,brim[i].z},
                {side*brim[i+1].x,brim[i+1].y,brim[i+1].z},.078f,.098f,dark);
            const V band0=mix(brim[i],nose[i],.13f)+V{0,0,.025f};
            const V band1=mix(brim[i+1],nose[i+1],.13f)+V{0,0,.025f};
            outward(side,band0+V{0,.126f,0},band0,band1,band1+V{0,.126f,0},bronze);
        }
        // Windshield posts, window sills and seams sloping toward the bow.
        for(float x:{3.57f,6.96f,9.31f}){
            const V toe{side*x,1.09f,40.06f};
            const V head{side*(x+.16f),4.50f,40.22f};
            shipStructuralBeam(mesh,toe,head,x>9.f?.19f:.091f,.179f,rim);
        }
        paired(side,1.93f,9.84f,39.96f,40.15f,.91f,1.17f,enamel,dark);
        paired(side,1.98f,9.63f,40.06f,40.217f,.774f,.952f,rim,bed);
        for(float x:{4.12f,7.14f,8.55f}){
            paired(side,x-.35f,x+.35f,39.98f,40.20f,-.35f,.78f,bed,dark);
            for(float y:{-.16f,.02f,.20f,.38f}){
                const float face=40.223f;
                outward(side,{x-.27f,y+.073f,face},{x-.27f,y,face},{x+.27f,y,face},
                    {x+.27f,y+.073f,face},dark);
            }
        }

        // The latch surround, paired hinge drums and sill connect the real
        // deck opening to the descending gangway; all metal stays past x=1.5.
        paired(side,1.58f,1.96f,39.92f,40.30f,-.08f,4.10f,rim,bed);
        paired(side,1.68f,2.24f,40.11f,40.48f,-.44f,.43f,bronze,bed);
        shipStructuralBeam(mesh,{side*2.18f,-2.65f,39.74f},
            {side*1.62f,gangwayHeight(side*1.50f,GangwayHatchZ+2.03f)-FlightWorldOrigin.y-.43f,hatch+2.03f},
            .112f,.138f,rim);
        shipStructuralBeam(mesh,{side*2.22f,-2.31f,39.98f},
            {side*1.74f,gangwayHeight(side*1.50f,GangwayHatchZ+1.04f)-FlightWorldOrigin.y-.25f,hatch+1.04f},
            .101f,.145f,bronze);
        const float portalLamp=side*1.82f;
        mesh.quad({portalLamp-.043f,1.56f,40.318f},{portalLamp+.043f,1.56f,40.318f},
                  {portalLamp+.043f,2.45f,40.318f},{portalLamp-.043f,2.45f,40.318f},signal,21.f);
        // The bridge wings taper aft into the load-bearing waist. Their
        // outer rails carry the position lamps clear of the window posts.
        struct WingSection{float z,inner,outer,bottom,shoulder,top;};
        constexpr WingSection wing[]{
            {21.f,9.44f,10.83f,-1.83f,.33f,1.52f},
            {29.f,9.59f,12.80f,-2.83f,1.36f,3.15f},
            {35.8f,9.53f,13.45f,-2.50f,1.90f,3.65f},
            {39.40f,9.37f,12.24f,-1.66f,1.58f,3.08f},
            {40.55f,9.25f,10.46f,-.49f,1.15f,1.77f}
        };
        const auto wingPoint=[](const WingSection& s,int layer){
            switch(layer){
                case 0:return V{s.inner,s.bottom,s.z};
                case 1:return V{s.outer-.23f,s.shoulder-1.10f,s.z};
                case 2:return V{s.outer,s.shoulder,s.z};
                case 3:return V{s.outer-.29f,s.shoulder+.20f,s.z};
                default:return V{s.inner,s.top,s.z};
            }
        };
        const V wingPaint[]{bed,enamel,bronze,upper,dark};
        for(size_t i=1;i<std::size(wing);++i){
            for(int layer=0;layer<5;++layer){
                const int next=(layer+1)%5;
                outward(side,wingPoint(wing[i-1],layer),wingPoint(wing[i],layer),
                        wingPoint(wing[i],next),wingPoint(wing[i-1],next),wingPaint[layer]);
            }
        }
        for(const auto& cap:{wing[0],wing[4]})for(int j=1;j<4;++j){
            V a=wingPoint(cap,0),b=wingPoint(cap,j),c=wingPoint(cap,j+1);
            a.x*=side;b.x*=side;c.x*=side;
            if((cap.z<30.f)==(side>0))std::swap(b,c);
            mesh.tri(a,b,c,bed,18.f);
        }
        const auto spar=[&](V a,V b,float w,float h,V color){
            a.x*=side;b.x*=side;
            shipStructuralBeam(mesh,a,b,w,h,color);
        };
        spar({9.71f,1.10f,40.44f},{10.28f,5.77f,40.32f},.24f,.26f,bed);
        spar({10.26f,4.66f,40.32f},{12.31f,1.69f,39.20f},.12f,.17f,rim);
        spar({10.24f,5.70f,40.37f},{11.69f,5.70f,38.42f},.14f,.14f,bronze);
        spar({11.69f,5.70f,38.42f},{12.03f,1.46f,38.28f},.11f,.12f,bed);
        paired(side,11.35f,12.02f,38.07f,38.78f,5.58f,5.92f,enamel,dark);
        paired(side,11.44f,11.93f,38.16f,38.68f,6.41f,6.55f,rim,bed);
        const float lamp=side*11.69f;
        mesh.quad({lamp-.19f,5.92f,38.64f},{lamp+.19f,5.92f,38.64f},
                  {lamp+.19f,6.41f,38.64f},{lamp-.19f,6.41f,38.64f},side>0?signal:marker,2.f);
        // A swept A-frame supports the radio yard. Tie stays terminate in
        // the deck saddle and the spreader, outside the playable cabin.
        spar({3.60f,7.58f,34.40f},{.33f,11.14f,31.30f},.18f,.24f,bed);
        spar({5.95f,7.87f,30.16f},{.18f,13.67f,30.03f},.035f,.035f,bronze);
        spar({.29f,11.24f,31.35f},{4.15f,11.58f,30.52f},.13f,.12f,rim);
        spar({4.15f,11.58f,30.52f},{4.15f,12.34f,30.52f},.048f,.048f,bronze);
        spar({.18f,9.56f,32.45f},{3.55f,11.50f,30.63f},.06f,.06f,bed);
        for(int j=0;j<3;++j){
            const float x=6.98f+.47f*j;
            spar({x,5.17f,40.66f},{x-.38f,6.16f,40.43f},.064f,.049f,dark);
        }
        // Docked landing gear extends from the structural chine toward the
        // waterline. Neither support occupies the bow ramp's crossing volume.
        for(float z:{32.25f,24.60f}){
            const float x=side*(z>30.f?6.52f:7.65f);
            const V top{x,-5.8f,z},bearing{x+side*.96f,-13.8f,z-1.20f};
            const V foot=bearing+V{side*.46f,WATER-FlightWorldOrigin.y+.15f-bearing.y,-.46f};
            shipStructuralBeam(mesh,top,bearing,.46f,.37f,bed);
            shipStructuralBeam(mesh,bearing,foot,.27f,.28f,rim);
            shipStructuralBeam(mesh,top+V{side*1.1f,1.18f,-2.61f},bearing,.17f,.17f,bronze);
            block(foot.x-.94f,foot.x+.94f,foot.z-.85f,foot.z+.85f,foot.y-.39f,foot.y+.17f,enamel,dark);
        }
    }
    block(-3.75f,3.75f,30.36f,34.65f,7.59f,8.23f,enamel,bed);
    block(-2.30f,2.30f,30.75f,34.25f,8.23f,8.69f,rim,dark);
    shipStructuralBeam(mesh,{0,8.47f,33.42f},{0,11.36f,31.20f},.37f,.34f,enamel);
    shipStructuralBeam(mesh,{0,11.16f,31.35f},{0,13.77f,30.0f},.14f,.16f,bed);
    block(-.42f,.42f,29.69f,30.37f,13.56f,13.84f,bronze,dark);
    block(-.23f,.23f,29.83f,30.23f,13.84f,14.32f,marker,bronze);
    block(-.31f,.31f,29.78f,30.28f,14.32f,14.43f,rim,bed);
    block(-1.97f,1.97f,39.90f,40.26f,3.98f,4.40f,rim,bed);
    appendGangwayCrest105(mesh,FlightForeHatchZ+.266f,true);
    block(-1.64f,1.64f,39.89f,40.16f,-.22f,-.018f,bronze,dark);
    return mesh;
}

inline Mesh makeShipGangway(){
    Mesh mesh;
    constexpr int panels=24;
    constexpr float edge=GangwayHalfWidth;
    constexpr float length=GangwayShoreZ-GangwayHatchZ;
    const V dark{.061f,.107f,.135f},wood{.236f,.177f,.133f};
    const V sage{.256f,.439f,.421f},amber{.82f,.477f,.192f};
    const auto at=[](float x,float z,float lift){return gangwayPoint(x,z)+V{0,lift,0};};
    const V girder{.091f,.190f,.220f},galvanized{.305f,.394f,.411f};
    const V tread{.116f,.191f,.205f},treadEdge{.256f,.342f,.356f};
    const V casing{.089f,.153f,.175f},amberGlass{.90f,.57f,.27f};
    const auto plate=[&](float left,float right,float a,float b,float top,float depth,V face,V side){
        shipDeckSlab(mesh,at(left,a,top),at(left,b,top),at(right,b,top),at(right,a,top),depth,face,side);
    };
    for(int i=0;i<panels;i++){
        const float a=GangwayHatchZ+length*float(i)/panels;
        const float b=GangwayHatchZ+length*float(i+1)/panels;
        const bool landing=i<4||i>=panels-4;
        const V base=landing?sage:wood;
        const V tone=base*mix(.86f,1.13f,rand01(520u+uint32_t(i)));
        shipDeckSlab(mesh,at(-edge,a,0),at(-edge,b,0),at(edge,b,0),at(edge,a,0),.17f,tone,dark);
        // Openings and rail seams read through their geometry in a low camera.
        plate(-edge+.16f,edge-.16f,a+.014f,a+.036f,.003f,.014f,dark,casing);
        plate(-edge+.19f,edge-.19f,a+.040f,a+.092f,.012f,.012f,treadEdge,tread);
        for(float side:{-1.f,1.f}){
            const float x=side*(edge-.06f);
            const float outer=side*(edge+.10f);
            const float girderMin=std::min(x,outer),girderMax=std::max(x,outer);
            plate(girderMin,girderMax,a,b,-.03f,.31f,girder,dark);
            plate(x-.055f,x+.055f,a,b,1.00f,.093f,galvanized,girder);
            shipDeckRail(mesh,at(x,a,.40f),at(x,b,.40f),girder);
            if(i%3==0){
                // Tall rectangular stanchion in a separate cast foot and cap.
                const float foot=std::min(a+.057f,b-.06f);
                plate(x-.073f,x+.073f,foot-.040f,foot+.041f,.96f,.94f,sage,girder);
                plate(x-.116f,x+.116f,foot-.076f,foot+.076f,.047f,.075f,galvanized,casing);
                plate(x-.088f,x+.088f,foot-.057f,foot+.057f,1.04f,.052f,galvanized,girder);
                const float next=std::min(foot+3*length/panels,GangwayShoreZ-.03f);
                shipDeckRail(mesh,at(outer,foot,-.57f),at(outer,next,-.16f),girder);
            }
            if(i%6==2){
                // Recessed lane lamp in the outer sill, kept outside the clear walk.
                const float lx=side*(edge-.155f);
                const float p=a+(b-a)*.43f;
                plate(lx-.048f,lx+.048f,p-.115f,p+.115f,.046f,.055f,casing,girder);
                mesh.quad(at(lx-.021f,p-.085f,.049f),at(lx-.021f,p+.085f,.049f),
                    at(lx+.021f,p+.085f,.049f),at(lx+.021f,p-.085f,.049f),amberGlass,2);
            }
            if(landing){
                const float inner=x-side*.26f;
                mesh.quad(at(inner-.04f,a+.09f,.022f),at(inner+.10f,b-.10f,.022f),
                    at(inner+.17f,b-.10f,.022f),at(inner+.03f,a+.09f,.022f),amber,2);
            }
        }
    }
    for(float side:{-1.f,1.f}){
        const float x=side*(edge+.107f);
        for(int bay=0;bay<8;++bay){
            const float a=GangwayHatchZ+length*float(bay)/8.f;
            const float b=GangwayHatchZ+length*float(bay+1)/8.f;
            shipStructuralBeam(mesh,at(x,a,-.28f),at(x,b,-.28f),.088f,.093f,galvanized);
            shipStructuralBeam(mesh,at(x,a,-.91f),at(x,b,-.91f),.072f,.081f,girder);
            const bool rise=bay%2==0;
            shipStructuralBeam(mesh,at(x,a,rise?-.91f:-.28f),at(x,b,rise?-.28f:-.91f),
                .065f,.061f,casing);
            if(bay%2==0)
                shipStructuralBeam(mesh,at(-edge-.11f,a,-.89f),at(edge+.11f,a,-.89f),.078f,.081f,girder);
        }
    }
    for(float z:{GangwayHatchZ+.60f,GangwayHatchZ+length*.49f,GangwayShoreZ-1.15f}){
        for(float side:{-1.f,1.f}){
            const float x=side*(edge-.26f);
            const V cap=at(x,z,-.10f);
            const float foot=terrain(x,z)-.18f;
            if(cap.y-foot>.30f){
                shipDeckSlab(mesh,cap+V{-.17f,0,-.20f},cap+V{-.17f,0,.20f},
                    cap+V{.17f,0,.20f},cap+V{.17f,0,-.20f},cap.y-foot,sage,dark);
            }
        }
    }
    const auto sand=[](float x,float z,float lift){return V{x,surface(x,z)+lift,z};};
    constexpr float landSpan=3.40f;
    for(int i=0;i<8;i++){
        const float a=GangwayShoreZ+landSpan*float(i)/8.f;
        const float b=GangwayShoreZ+landSpan*float(i+1)/8.f;
        const float wa=mix(edge,2.45f,smooth(float(i)/8.f)),wb=mix(edge,2.45f,smooth(float(i+1)/8.f));
        const float hi=.039f+.019f*rand01(1956u+i),lo=.018f;
        shipDeckSlab(mesh,sand(-wa,a,hi),sand(-wb,b,hi),sand(wb,b,hi),sand(wa,a,hi),.12f,
            mix(V{.26f,.42f,.39f},V{.39f,.46f,.35f},float(i)/8.f),dark);
        mesh.quad(sand(-wa+.17f,a,hi+lo),sand(-wb+.17f,b,hi+lo),
            sand(-wb+.25f,b,hi+lo),sand(-wa+.25f,a,hi+lo),amber,2);
        mesh.quad(sand(wa-.25f,a,hi+lo),sand(wb-.25f,b,hi+lo),
            sand(wb-.17f,b,hi+lo),sand(wa-.17f,a,hi+lo),amber,2);
    }
    for(float side:{-1.f,1.f}){
        const V lamp=sand(side*2.43f,GangwayShoreZ+landSpan-.42f,1.30f);
        shipDeckSlab(mesh,lamp+V{-.084f,0,-.084f},lamp+V{-.084f,0,.084f},lamp+V{.084f,0,.084f},
            lamp+V{.084f,0,-.084f},1.27f,sage,dark);
        for(float face:{-1.f,1.f}){
            const float z=face*.104f;
            mesh.quad(lamp+V{-.104f,.06f,z},lamp+V{.104f,.06f,z},lamp+V{.104f,.25f,z},
                lamp+V{-.104f,.25f,z},V{1.f,.67f,.32f},2);
        }
        const V lid=lamp+V{0,.32f,0};
        shipDeckSlab(mesh,lid+V{-.14f,0,-.14f},lid+V{-.14f,0,.14f},lid+V{.14f,0,.14f},
            lid+V{.14f,0,-.14f},.065f,sage,dark);
    }
    return mesh;
}
