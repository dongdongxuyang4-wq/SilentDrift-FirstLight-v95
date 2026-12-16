// Desktop member include. The only profile used is a private copy of the signed V72 save.
int verifyBluffWalk93(const std::filesystem::path& bwRoot,const std::filesystem::path& bwCopy,bool bwEast){
    const auto bwDir=bwRoot/L"proof";
    if(win||pollController||screen!=Screen::Title||!g.savePath.empty()||g.hasSave||g.saveRevision||
       r.width!=1280u||r.height!=720u||bwCopy!=bwRoot/L"isolated.save"||
       !std::filesystem::is_regular_file(bwCopy)||std::filesystem::hard_link_count(bwCopy)!=1||
       (GetFileAttributesW(bwCopy.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||
       !std::filesystem::create_directory(bwDir))return 2;
    std::ofstream bwLog(bwDir/L"frames.csv"),bwGeo(bwDir/L"seams.csv"),bwSock(bwDir/L"buoy.csv"),
                  bwChecks(bwDir/L"checks.csv"),bwHills(bwDir/L"rocks.csv");
    for(auto* bwFile:{&bwLog,&bwGeo,&bwSock,&bwChecks,&bwHills}){
        bwFile->exceptions(std::ios::badbit|std::ios::failbit);
        *bwFile<<std::setprecision(10);
    }
    unsigned bwN=0,bwBad=0;
    bwChecks<<"frame,name,pass\n";
    const auto bwCheck=[&](bool bwOK,const char* bwWhy){
        bwChecks<<bwN<<','<<bwWhy<<','<<bwOK<<'\n';bwChecks.flush();
        if(!bwOK)++bwBad;
    };
    const auto bwNeed=[&](bool bwOK,const char* bwWhy){
        if(bwOK)return;
        bwCheck(false,bwWhy);
        bwLog.flush();bwGeo.flush();bwSock.flush();bwHills.flush();
        throw std::runtime_error(bwWhy);
    };
    const size_t bwId=bwEast?1u:4u;
    const auto& bwRock=ShoreLandingBluffs.at(bwId);
    const auto& bwGrid=shoreSurfaceGrid();
    // Survey snapshots only. These four numbers per rock never affect physics or cameras.
    const std::array<float,4> bwOld=bwEast?std::array<float,4>{8.3f,-37.3f,4.f,4.65f}:
                                           std::array<float,4>{-15.f,-37.f,4.65f,4.05f};
    const auto bwRadius=[](float x93,float z93,float cx93,float cz93,float w93,float d93){
        return std::hypot((x93-cx93)/(w93-.20f),(z93-cz93)/(d93-.20f));
    };
    const auto bwLive=[&](V p93){
        return bwRadius(p93.x,p93.z,bwRock.x,bwRock.z,bwRock.halfWidth,bwRock.halfDepth);
    };
    bwHills<<"id,x,z,width,depth,rise,lean,seed\n";
    for(size_t bwI=0;bwI<ShoreLandingBluffs.size();++bwI){
        const auto& bwB=ShoreLandingBluffs[bwI];
        bwHills<<bwI<<','<<bwB.x<<','<<bwB.z<<','<<bwB.halfWidth<<','<<bwB.halfDepth
               <<','<<bwB.rise<<','<<bwB.lean<<','<<bwB.seed<<'\n';
    }
    bwHills.flush();
    g.savePath=bwCopy;refreshContinueCard();
    const auto bwSeed=std::make_unique<Save>();
    bwNeed(g.hasSave&&g.read(*bwSeed)&&bwSeed->chapter==2&&bwSeed->crew==1&&bwSeed->shipWalkedAshore&&
           bwSeed->reactor&&bwSeed->order&&bwSeed->side==BridgeSignalRead&&bwSeed->dead==252u&&
           std::abs(bwSeed->at.x-.0478721f)<.001f&&std::abs(bwSeed->at.z+52.817f)<.001f,"V72-signed-ashore");
    // Read the same generated triangles that makeShore appends. This separate
    // CPU mesh never replaces the renderer or changes the active scene.
    Mesh bwLand;
    shoreLandingArt(bwLand);
    constexpr size_t bwSides=17,bwCuts=4,bwStride=bwCuts*bwCuts*6u;
    constexpr size_t bwSpan=bwSides*(6u*bwStride+3u);
    const size_t bwFirst=bwId*bwSpan;
    size_t bwCount=0;
    for(const auto& bwV:bwLand.vertices){
        if(bwV.material!=87.f)break;
        ++bwCount;
    }
    bwNeed(bwCount==ShoreLandingBluffs.size()*bwSpan,"rock-topology");
    const auto bwPoint=[&](size_t bwOffset){return bwLand.vertices.at(bwFirst+bwOffset).pos;};
    // Each line is split at all crossings with the actual soil grid, then
    // with the a-e diagonal in each traversed cell. Both surfaces are linear
    // between successive cuts, so the extremes occur at the endpoints.
    const auto bwSplit=[&](V a93,V b93){
        std::vector<float> cuts93{0.f,1.f};
        const auto split93=[&](const auto& axis93,float from93,float to93){
            if(from93==to93)return;
            for(float q93:axis93){
                const float k93=(q93-from93)/(to93-from93);
                if(k93>0.f&&k93<1.f)cuts93.push_back(k93);
            }
        };
        split93(bwGrid.east,a93.x,b93.x);
        split93(bwGrid.north,a93.z,b93.z);
        std::sort(cuts93.begin(),cuts93.end());
        const auto cell93=[](const auto& axis93,float q93){
            return size_t(std::upper_bound(axis93.begin(),axis93.end(),q93)-axis93.begin()-1);
        };
        const size_t n93=cuts93.size();
        for(size_t j93=1;j93<n93;++j93){
            const float l93=cuts93[j93-1],h93=cuts93[j93];
            const V mid93=mix(a93,b93,(l93+h93)*.5f);
            const auto& east93=bwGrid.east;
            const auto& north93=bwGrid.north;
            const size_t ix93=cell93(east93,mid93.x),iz93=cell93(north93,mid93.z);
            const auto skew93=[&](float t93){
                const V p93=mix(a93,b93,t93);
                return (p93.x-east93.at(ix93))/(east93.at(ix93+1)-east93.at(ix93))-
                       (p93.z-north93.at(iz93))/(north93.at(iz93+1)-north93.at(iz93));
            };
            const float q93=skew93(l93),r93=skew93(h93);
            if(q93*r93<0.f)cuts93.push_back(mix(l93,h93,q93/(q93-r93)));
        }
        std::sort(cuts93.begin(),cuts93.end());
        return cuts93;
    };
    bwGeo<<"rock,edge,t,x,y,z,grid,terrain,burial,joint\n";
    bool bwBuried=true;
    constexpr size_t bwEdges=bwSides*bwCuts;
    const auto bwBottom=[&](size_t i93){return (i93/bwCuts)*bwStride+(i93%bwCuts)*6u;};
    for(size_t bwI=0;bwI<bwEdges;++bwI){
        const V a93=bwPoint(bwBottom(bwI)),b93=bwPoint(bwBottom(bwI)+5);
        const float join93=length(b93-bwPoint(bwBottom((bwI+1)%bwEdges)));
        for(float t93:bwSplit(a93,b93)){
            const V p93=mix(a93,b93,t93);
            const float grid93=bwGrid.height(p93.x,p93.z);
            bwGeo<<bwId<<','<<bwI<<','<<t93<<','<<p93.x<<','<<p93.y<<','<<p93.z<<','<<grid93<<','
                 <<terrain(p93.x,p93.z)<<','<<grid93-p93.y<<','<<join93<<'\n';
            bwBuried=bwBuried&&p93.y<=grid93&&join93<=.0001f;
        }
    }
    bwCheck(bwBuried,"rock-base-seam");
    bwSock<<"type,part,t,x,y,z,grid,top,walk_radius\n";
    if(!bwEast){
        const Mesh bwBuoy=makeRecallBuoy();
        // Two 16-quad sleeves precede the two pairs of six-quad beams.
        const auto bwMount=[&](size_t i93){return bwBuoy.vertices.at(i93).pos;};
        bool bwHeel=true,bwBrace=true;
        for(size_t bwI=0;bwI<16;++bwI){
            const V a93=bwMount(6*bwI),b93=bwMount(6*bwI+1);
            for(float t93:bwSplit(a93,b93)){
                const V p93=mix(a93,b93,t93);
                const float grid93=bwGrid.height(p93.x,p93.z);
                bwSock<<"heel,"<<bwI<<','<<t93<<','<<p93.x<<','<<p93.y<<','<<p93.z<<','<<grid93
                      <<",,"<<bwLive(p93)<<'\n';
                bwHeel=bwHeel&&grid93>=p93.y&&bwLive(p93)<=1.f;
            }
        }
        const auto bwTop=[&](V p93){
            float top93=-10000.f;
            for(size_t i93=0;i93<bwSpan;i93+=3){
                const V a93=bwPoint(i93),u93=bwPoint(i93+1)-a93,v93=bwPoint(i93+2)-a93,d93=p93-a93;
                const float det93=u93.x*v93.z-u93.z*v93.x;
                if(std::abs(det93)<1.e-8f)continue;
                const float m93=(d93.x*v93.z-d93.z*v93.x)/det93,n93=(u93.x*d93.z-u93.z*d93.x)/det93;
                if(m93>=0.f&&n93>=0.f&&m93+n93<=1.f)
                    top93=std::max(top93,a93.y+u93.y*m93+v93.y*n93);
            }
            return top93;
        };
        const auto& bwStop=recallStops()[0];
        const float bwX=bwStop.x-.38f,bwZ=bwStop.z-.04f;
        for(size_t bwI=0;bwI<2;++bwI){
            const size_t base93=2u*16u*6u+bwI*2u*6u*6u+4u*6u;
            const V mid93=(bwMount(base93)+bwMount(base93+2))*.5f;
            const V nominal93{bwX-2.18f,bwGrid.height(bwX,bwZ)+.31f,bwZ+(bwI!=0u?.47f:-.47f)};
            bwNeed(length(mid93-nominal93)<.001f,"brace-topology");
            for(size_t j93=0;j93<5;++j93){
                const V p93=j93==4u?mid93:bwMount(base93+(j93==3u?size_t{5}:j93));
                const float top93=bwTop(p93);
                bwSock<<"brace,"<<bwI<<','<<j93<<','<<p93.x<<','<<p93.y<<','<<p93.z<<','
                      <<bwGrid.height(p93.x,p93.z)<<','<<top93<<','<<bwLive(p93)<<'\n';
                bwBrace=bwBrace&&top93>p93.y&&bwLive(p93)<=1.f;
            }
        }
        bwCheck(bwHeel,"buoy-heel");
        bwCheck(bwBrace,"brace-coverage");
    }
    bwSock.flush();bwGeo.flush();
    const std::array<UINT,5> bwKeys={bindings.key(Control::Forward),bindings.key(Control::Back),
        bindings.key(Control::Left),bindings.key(Control::Right),VK_RETURN};
    bwLog<<"frame,leg,key,mask,play,chapter,revision,crew,dead,side,hp,cinema,dialog,preview,failed,time,x,y,z,"
             "yaw,grounded,climb,floor,terrain,grid,old_radius,new_radius,rock,dxz,step_y,grid_gap,foot_gap,support\n";
    const auto bwStep=[&](const char* bwLeg,int bwAction){
        const V bwBefore=g.s.at;
        bwNeed(bwN<1600u,"frame-budget");
        for(size_t bwK=0;bwK<bwKeys.size();++bwK)key(bwKeys[bwK],int(bwK)==bwAction);
        frame(1.f/60.f);++bwN;
        unsigned bwMask=0;
        for(size_t bwK=0;bwK<bwKeys.size();++bwK)if(held[bwKeys[bwK]])bwMask|=1u<<unsigned(bwK);
        const auto& bwP=g.s.at;
        const auto* bwWhich=shoreLandingBluffAt(bwP.x,bwP.z,-.20f);
        const float bwFloor=g.playerFloor(),bwMeshY=bwGrid.height(bwP.x,bwP.z);
        const float bwThen=bwRadius(bwP.x,bwP.z,bwOld[0],bwOld[1],bwOld[2],bwOld[3]);
        const float bwMove=horizontal(bwBefore,bwP);
        const char* bwSupport=tidePorch().inside(bwP.x,bwP.z)?"porch":
            g.gangwayAt(bwP.x,bwP.z)?"gangway":bwFloor>floorAt(2,bwP.x,bwP.z)?"outcrop":"terrain";
        bwLog<<bwN<<','<<bwLeg<<','<<(bwAction<0?0u:bwKeys[size_t(bwAction)])<<','<<bwMask<<','
             <<(screen==Screen::Play)<<','<<g.s.chapter<<','<<g.saveRevision<<','<<g.s.crew<<','<<g.s.dead<<','
             <<g.s.side<<','<<g.s.hp<<','<<int(cinema)<<','<<!g.talk.title.empty()<<','<<g.preview<<','<<g.saveFailed
             <<','<<g.time<<','<<bwP.x<<','<<bwP.y<<','<<bwP.z<<','<<g.yaw<<','<<g.grounded<<','<<g.climbing
             <<','<<bwFloor<<','<<terrain(bwP.x,bwP.z)<<','<<bwMeshY<<','<<bwThen<<','<<bwLive(bwP)<<','
             <<(bwWhich?int(bwWhich-ShoreLandingBluffs.data()):-1)<<','<<bwMove<<','<<bwP.y-bwBefore.y
             <<','<<bwP.y-bwMeshY<<','<<bwP.y-bwFloor<<','<<bwSupport<<'\n';
        bwNeed(bwMask==(bwAction<0?0u:1u<<bwAction),"unexpected-input");
        if(bwN==1u){bwNeed(screen==Screen::Title&&g.hasSave,"title");return;}
        bwNeed(screen==Screen::Play&&!g.preview&&!g.saveFailed&&g.savePath==bwCopy&&cinema==Cutscene::None&&
               g.talk.title.empty()&&g.s.chapter==2&&g.s.crew==bwSeed->crew&&g.s.dead==bwSeed->dead&&
               g.s.side==bwSeed->side&&g.s.hp==bwSeed->hp&&std::abs(g.yaw)<.001f,"campaign-or-heading");
        if(bwN==2u)bwNeed(horizontal(bwP,bwSeed->at)<.01f,"continuation");
        else bwNeed(bwMove<.145f&&std::abs(bwP.y-bwBefore.y)<.34f,"unexplained-step");
        bwNeed(!bwWhich&&g.grounded&&!g.climbing&&std::abs(bwP.y-bwFloor)<.01f,"foot-support");
    };
    bwStep("title",-1);bwStep("continue",4);
    for(int bwI=0;bwI<24;++bwI)bwStep("settle",-1);
    const V bwStart=g.s.at;
    const auto bwGo=[&](const char* bwLeg,bool bwX,float bwGoal){
        const auto bwAt=[&](){return bwX?g.s.at.x:g.s.at.z;};
        const bool bwPlus=bwAt()<bwGoal;
        const int bwAction=bwX?(bwPlus?3:2):(bwPlus?0:1);
        for(int bwI=0;bwI<260&&std::abs(bwAt()-bwGoal)>.075f;++bwI){
            const float bwPrev=bwAt();
            bwStep(bwLeg,bwAction);
            bwNeed((bwAt()-bwPrev)*(bwPlus?1.f:-1.f)>.06f,"blocked-before-target");
        }
        bwNeed(std::abs(bwAt()-bwGoal)<=.075f,"missed-target");
        bwStep("release",-1);
    };
    // Real approach through open ground. The western traverse follows the clear
    // cross-shore lane used by the earlier V92 bluff recording near z=-31.34.
    const float bwLane=bwEast?bwRock.z:-31.34f;
    bwGo("open",false,bwLane);
    if(!bwEast)bwGo("traverse",true,bwRock.x);
    const int bwIn=bwEast?3:1;
    const V bwDirIn=bwEast?V{1,0,0}:V{0,0,-1};
    unsigned bwBlocked=0;
    for(int bwI=0;bwI<90&&bwBlocked<3u;++bwI){
        const V bwFrom=g.s.at;
        const V bwTry=bwFrom+bwDirIn*(8.2f/60.f);
        const bool bwAtWall=shoreLandingBluffAt(bwTry.x,bwTry.z,-.20f)==&bwRock&&!g.walk(bwTry.x,bwTry.z);
        bwStep("approach",bwIn);
        if(horizontal(g.s.at,bwFrom)<.001f){
            bwNeed(bwAtWall,"stalled-outside-rock");++bwBlocked;
        }else bwNeed(!bwAtWall&&bwBlocked==0,"crossed-contact");
    }
    bwNeed(bwBlocked==3u,"no-contact");
    bwStep("contact-release",-1);
    if(bwEast)bwGo("leave",true,bwStart.x);
    else{
        bwGo("leave",false,bwLane);
        bwGo("back-over-road",true,bwStart.x);
        bwGo("buoy-line",false,recallStops()[0].z);
        bwGo("buoy-approach",true,recallStops()[0].x+1.36f);
        bwGo("buoy-retreat",true,bwStart.x);
    }
    bwGo("old-road",false,bwStart.z);
    bwStep("returned",-1);
    bwCheck(horizontal(bwStart,g.s.at)<.12f,"old-road");
    bwLog.flush();
    std::ofstream bwEnd(bwDir/L"done.txt");
    bwEnd<<bwN<<' '<<bwId<<' '<<bwBad<<'\n';bwEnd.close();
    return bwEnd&&bwBad==0?0:1;
}
