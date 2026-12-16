// Desktop member include. Only the isolated A05 route subscribes to map draw calls.
struct MapReadA05 {
    D2D1_POINT_2F north{-1,-1},link{-1,-1},ship{-1,-1},shore{-1,-1},pin{-1,-1},dot{-1,-1};
    D2D1_POINT_2F routeA{-1,-1},routeB{-1,-1},reliefNW{-1,-1},reliefSE{-1,-1};
    const wchar_t* layer=nullptr;
    float cx=0,cy=0,px=0,radius=0,northRadius=0;
    float left=0,top=0,width=0,height=0,x0=0,x1=0,z0=0,z1=0,dotRadius=0;
    int pxClick=-1,pyClick=-1;
};
MapReadA05* mapReadA05=nullptr;

int verifyMapA05(const std::filesystem::path& aRoot,const std::filesystem::path& aCopy,bool aMap){
    if(win||interactive||pollController||!g.savePath.empty()||g.saveRevision||g.hasSave||
       screen!=Screen::Title||aCopy!=aRoot/L"isolated.save"||!std::filesystem::create_directory(aRoot/L"proof"))
        return 2;
    const auto aProof=aRoot/L"proof";
    std::ofstream aLog(aProof/L"frames.csv"),aTests(aProof/L"checks.csv"),aDraw(aProof/L"markers.csv");
    for(auto* aStream:{&aLog,&aTests,&aDraw}){
        aStream->exceptions(std::ios::failbit|std::ios::badbit);
        aStream->precision(10);
    }
    aLog<<"frame,site,phase,dt,screen,region,move_key,turn_key,tap,mouse_x,mouse_y,time,chapter,deck,gangway,"
          "wx,wy,wz,eye_x,eye_y,eye_z,yaw,pitch,facing,grounded,floor,revision,crew,side,echo,ending,final_choice,"
          "waypoint_kind,waypoint_index,player_step,eye_step\n";
    aTests<<"frame,site,check,pass\n";
    aDraw<<"frame,site,kind,layer,cx,cy,px,radius,north_x,north_y,link_x,link_y,ship_x,ship_y,shore_x,shore_y,"
           "pin_x,pin_y,dot_x,dot_y,left,top,width,height,x0,x1,z0,z1,dot_radius,north_radius,"
           "route_ax,route_ay,route_bx,route_by,relief_w,relief_n,relief_e,relief_s\n";
    unsigned aFrame=0,aFailures=0,aCrossings=0;
    std::string aSite="title";
    const auto aCheck=[&](bool aOk,const char* aWhat){
        aTests<<aFrame<<','<<aSite<<','<<aWhat<<','<<int(aOk)<<'\n';aTests.flush();
        if(!aOk)++aFailures;
    };
    const auto aNeed=[&](bool aOk,const char* aWhat){
        if(!aOk){aCheck(false,aWhat);aLog.flush();aDraw.flush();throw std::runtime_error(aWhat);}
    };
    g.savePath=aCopy;refreshContinueCard();
    const auto aSeed=std::make_unique<Save>();
    aNeed(g.hasSave&&g.read(*aSeed)&&aSeed->chapter==1&&aSeed->shipDeck==ShipDeck::Ramp&&
          aSeed->crew==255&&aSeed->shipWalkedAshore&&aSeed->shipWindowSeen&&!aSeed->recallAboard&&
          aSeed->reactor&&aSeed->order&&(aSeed->dead&255u)==255u&&
          ((aSeed->ending==1&&aSeed->finalChoice==2)||(aSeed->ending==2&&aSeed->finalChoice==1)),
          "unexpected-ramp-save");
    const bool aEast=aSeed->ending==2;
    const UINT aN=bindings.key(aEast?Control::Left:Control::Forward);
    const UINT aS=bindings.key(aEast?Control::Right:Control::Back);
    const UINT aW=bindings.key(aEast?Control::Back:Control::Left);
    const UINT aE=bindings.key(aEast?Control::Forward:Control::Right);
    constexpr float aDt=1.f/30.f;
    MapReadA05 aSeen;
    const auto aEye=[&](){return g.s.chapter==1?flightToWorld(eye):eye;};
    const auto aTick=[&](const char* aPhase,UINT aTap=0,float aDelta=1.f/30.f,int aX=-1,int aY=-1){
        aNeed(aFrame<2000,"frame-budget");
        const V aPrev=g.worldPlayerAt(),aPrevEye=aEye();
        const int aChapter=g.s.chapter;
        if(aTap)key(aTap,true);
        if(aX>=0){position(aX,aY);click();}
        aSeen={};mapReadA05=&aSeen;
        try{frame(aDelta);}catch(...){mapReadA05=nullptr;throw;}
        mapReadA05=nullptr;
        if(aTap)key(aTap,false);
        ++aFrame;
        UINT aMotion=0;
        for(UINT aKey:{aN,aS,aE,aW})if(held[aKey])aMotion=aKey;
        const V aNow=g.worldPlayerAt(),aView=aEye();
        aLog<<aFrame<<','<<aSite<<','<<aPhase<<','<<aDelta<<','<<int(screen)<<','<<regionChart<<','<<aMotion
            <<','<<held[VK_RIGHT]<<','<<aTap<<','<<aX<<','<<aY<<','<<g.time<<','<<g.s.chapter<<','<<int(g.s.shipDeck)
            <<','<<g.gangwayAt(g.s.at.x,g.s.at.z)<<','<<aNow.x<<','<<aNow.y<<','<<aNow.z<<','<<aView.x<<','<<aView.y
            <<','<<aView.z<<','<<g.yaw<<','<<g.pitch<<','<<g.facing<<','<<g.grounded<<','<<g.playerFloor()
            <<','<<g.saveRevision<<','<<g.s.crew<<','<<g.s.side<<','<<g.s.echo<<','<<g.s.ending<<','<<g.s.finalChoice
            <<','<<(waypoint?int(waypoint->kind):-1)<<','<<(waypoint?waypoint->index:-1)
            <<','<<length(aNow-aPrev)<<','<<length(aView-aPrevEye)<<'\n';
        if(aFrame<=1)return;
        aNeed(!g.preview&&!g.saveFailed&&g.savePath==aCopy&&g.s.hp>0.f&&cinema==Cutscene::None&&
              g.talk.title.empty()&&g.s.crew==aSeed->crew&&g.s.side==aSeed->side&&g.s.ending==aSeed->ending&&
              g.s.finalChoice==aSeed->finalChoice&&g.s.echo==aSeed->echo&&!g.aboardRecall(),"campaign-interruption");
        if(aFrame>2){
            aNeed(std::isfinite(length(aView))&&length(aNow-aPrev)<.55f,"world-jump");
            if(aChapter!=g.s.chapter){
                ++aCrossings;
                aCheck(!waypoint&&std::abs(aNow.z-GangwayHatchZ)<.32f&&length(aView-aPrevEye)<.85f,"hatch-continuity");
                Save aDisk{};
                aCheck(g.read(aDisk)&&aDisk.chapter==g.s.chapter&&aDisk.crew==g.s.crew&&aDisk.shipWalkedAshore&&
                       aDisk.finalChoice==g.s.finalChoice&&horizontal(aDisk.at,g.s.at)<.01f,"hatch-save");
            }
        }
    };
    aTick("title");aNeed(!buttons.empty(),"continue-missing");aTick("continue",VK_RETURN);
    aNeed(screen==Screen::Play&&g.s.shipDeck==ShipDeck::Ramp&&horizontal(g.s.at,aSeed->at)<.01f&&
          std::abs(g.yaw)<.001f,"continue-moved-player");
    if(aEast){
        key(VK_RIGHT,true);
        for(int i=0;i<30;++i)aTick("turn",0,PI/96.f);
        key(VK_RIGHT,false);
        aNeed(std::abs(g.yaw-PI*.5f)<.001f,"quarter-turn");
    }
    const auto aObserve=[&](bool aRegion){
        aNeed(screen==Screen::Map&&regionChart==aRegion&&!worldOverviewPreview,"wrong-chart");
        const auto& d=aSeen;
        const std::wstring_view aCaption=d.layer?d.layer:L"";
        const int aLayer=aCaption==L"下层甲板"?0:aCaption==L"连层坡道"?1:aCaption==L"上层瞭望台"?2:
                         aCaption==L"舰岸舷梯"?3:aCaption==L"无人存档"?4:-1;
        aDraw<<aFrame<<','<<aSite<<','<<(aRegion?"region":"near")<<','<<aLayer<<','<<d.cx<<','<<d.cy<<','<<d.px<<','<<d.radius;
        for(auto p:{d.north,d.link,d.ship,d.shore,d.pin,d.dot})aDraw<<','<<p.x<<','<<p.y;
        aDraw<<','<<d.left<<','<<d.top<<','<<d.width<<','<<d.height<<','<<d.x0<<','<<d.x1<<','<<d.z0<<','<<d.z1
             <<','<<d.dotRadius<<','<<d.northRadius;
        for(auto p:{d.routeA,d.routeB,d.reliefNW,d.reliefSE})aDraw<<','<<p.x<<','<<p.y;
        aDraw<<'\n';aDraw.flush();
        if(aRegion){
            const bool aChart=d.x1>d.x0&&d.z1>d.z0&&d.width>0&&d.height>0;
            aCheck(aChart&&d.dotRadius>0&&d.dot.x>=d.left+d.dotRadius&&d.dot.x<=d.left+d.width-d.dotRadius&&
                   d.dot.y>=d.top+d.dotRadius&&d.dot.y<=d.top+d.height-d.dotRadius,"region-dot-inside");
            aCheck(aChart&&std::abs(d.dot.x-d.left-(g.s.at.x-d.x0)*d.width/(d.x1-d.x0))<.1f&&
                   std::abs(d.dot.y-d.top-(d.z1-g.s.at.z)*d.height/(d.z1-d.z0))<.1f,"region-dot-registered");
            const auto aRegistered=[&](D2D1_POINT_2F point,float px,float pz){
                return aChart&&std::abs(point.x-d.left-(px-d.x0)*d.width/(d.x1-d.x0))<.1f&&
                       std::abs(point.y-d.top-(d.z1-pz)*d.height/(d.z1-d.z0))<.1f;
            };
            const bool aShip=g.s.chapter==1;
            const float aAxis=aShip?(ShipRamp.west+ShipRamp.east)*.5f:0.f;
            aCheck(aRegistered(d.routeA,aAxis,aShip?ShipRamp.aft:GangwayHatchZ)&&
                   aRegistered(d.routeB,aAxis,aShip?ShipRamp.fore:GangwayShoreZ),"region-route-registered");
            if(!aShip)aCheck(aRegistered(d.reliefNW,-106.f,135.f)&&aRegistered(d.reliefSE,106.f,-56.f),
                             "salt-relief-registered");
            return;
        }
        const bool aAboard=g.s.chapter==1;
        const bool aGang=!aAboard&&g.s.at.z<GangwayShoreZ&&g.s.at.z>=GangwayHatchZ;
        aCheck(aLayer==(aAboard?int(g.s.shipDeck):aGang?3:4)&&d.radius==(aAboard||aGang?18.f:48.f)&&d.px>0.f,"near-layer");
        const auto aMatches=[&](D2D1_POINT_2F aPoint,float aDx,float aDz,float aInset=2.f){
            const float aAngle=std::atan2(aDx,aDz)-g.facing;
            const float aRight=std::sin(aAngle),aDown=-std::cos(aAngle);
            const float aRange=std::min(std::hypot(aDx,aDz),(d.radius-aInset)/std::max(std::abs(aRight),std::abs(aDown)));
            return std::hypot(aPoint.x-d.cx-aRight*aRange*d.px,aPoint.y-d.cy-aDown*aRange*d.px)<.15f;
        };
        const float aNorthInset=std::max(2.f,d.radius*15.f/217.f);
        aCheck(aMatches(d.north,0,200,aNorthInset),"north-bearing");
        aCheck(d.northRadius>0.f&&std::max(std::abs(d.north.x-d.cx),std::abs(d.north.y-d.cy))+
               d.northRadius<d.radius*d.px,"north-inside");
        if(aGang||(aAboard&&g.s.shipDeck!=ShipDeck::Lower)){
            const float aAxis=aGang?0.f:(ShipRamp.west+ShipRamp.east)*.5f;
            aCheck(aMatches(d.routeA,aAxis-g.s.at.x,(aGang?GangwayHatchZ:ShipRamp.aft)-g.s.at.z,0.f)&&
                   aMatches(d.routeB,aAxis-g.s.at.x,(aGang?GangwayShoreZ:ShipRamp.fore)-g.s.at.z,0.f),
                   "near-route-registered");
        }
        if(aGang){
            aCheck(aMatches(d.ship,-g.s.at.x,GangwayHatchZ-g.s.at.z)&&
                   aMatches(d.shore,-g.s.at.x,GangwayShoreZ-g.s.at.z)&&d.link.x<0,"gangway-endpoints");
        }else if(aAboard){
            const float aZ=g.s.shipDeck==ShipDeck::Lower?ShipRamp.aft-.7f:
                g.s.shipDeck==ShipDeck::Ramp&&std::cos(g.facing)<0.f?ShipRamp.aft:ShipRamp.fore;
            aCheck(aMatches(d.link,(ShipRamp.west+ShipRamp.east)*.5f-g.s.at.x,aZ-g.s.at.z)&&
                   d.ship.x<0&&d.shore.x<0,"deck-connection");
        }else aCheck(d.ship.x<0&&d.shore.x<0&&d.link.x<0,"shore-no-stale-links");
        if(waypoint)aCheck(aMatches(d.pin,waypoint->x-g.s.at.x,waypoint->z-g.s.at.z),"manual-pin");
    };
    const auto aSelect=[&](const char* aName,const Stop& aTarget){
        aSite=aName;
        const float aStartTime=g.time;
        aTick("select-open",aMap?UINT('M'):UINT(VK_ESCAPE));
        if(aMap)aObserve(false);else aNeed(screen==Screen::Pause,"pause-selection");
        aTick("select-list",aMap?VK_TAB:VK_ESCAPE);
        if(aMap){
            aObserve(true);
            aNeed(aSeen.pxClick>=0&&aSeen.pyClick>=0,"landmark-button-missing");
            aTick("select-click",0,aDt,aSeen.pxClick,aSeen.pyClick);
            aNeed(waypoint==&aTarget&&currentWaypoint()==&aTarget,"landmark-selection");
        }else aTick("select-control");
        aNeed(screen==Screen::Play&&g.time>aStartTime,"selection-control");
    };
    const auto aStopAt=[&](bool aAlong,float aGoal,bool aKeepHeld=false){
        const auto aPos=[&](){return aAlong?g.worldPlayerAt().z:g.s.at.x;};
        const float aSign=aGoal>aPos()?1.f:-1.f;
        const UINT aKey=aAlong?(aSign>0?aN:aS):(aSign>0?aE:aW);
        key(aKey,true);
        for(int i=0;i<550&&std::abs(aGoal-aPos())>.006f;++i){
            const float aGap=std::abs(aGoal-aPos());
            aTick("walk",0,std::min(aDt,aGap/(g.s.chapter==1?5.8f:8.2f)));
            aNeed(aGap>std::abs(aGoal-aPos())&&screen==Screen::Play,"blocked-leg");
        }
        if(!aKeepHeld)key(aKey,false);
        aNeed(std::abs(aGoal-aPos())<=.006f,"missed-leg");
    };
    unsigned aCases=0;
    const auto aTest=[&](const char* aName,float aZ,int aZone,bool aOut,int aAfter){
        aSite=aName;
        aStopAt(true,aZ,true);
        const auto aZoneNow=[&](){return g.s.chapter==1?int(g.s.shipDeck):g.gangwayAt(g.s.at.x,g.s.at.z)?3:4;};
        const auto aBefore=g.worldPlayerAt();
        const float aStart=g.time,aYaw=g.yaw,aFacing=g.facing;
        const auto aRev=g.saveRevision;
        const Stop* aPin=waypoint;
        aCheck(aZoneNow()==aZone&&g.grounded&&std::abs(g.s.at.y-g.playerFloor())<.01f,"entry-support");
        const auto aFrozen=[&](){
            aCheck(g.time==aStart&&length(g.worldPlayerAt()-aBefore)<.0001f&&g.saveRevision==aRev&&
                   g.yaw==aYaw&&g.facing==aFacing&&aZoneNow()==aZone&&waypoint==aPin,"menu-freeze");
        };
        const UINT aMove=aOut?aN:aS;
        aNeed(held[aMove],"approach-key-released");
        aTick("open",aMap?UINT('M'):UINT(VK_ESCAPE));aFrozen();
        if(aMap)aObserve(false);else aNeed(screen==Screen::Pause,"pause-control");
        aTick("region",aMap?VK_TAB:0);aFrozen();
        if(aMap)aObserve(true);
        aTick("near",aMap?VK_TAB:0);aFrozen();
        if(aMap)aObserve(false);
        aTick("close",aMap&&aCases%2==0?UINT('M'):UINT(VK_ESCAPE));aFrozen();
        aNeed(screen==Screen::Play,"menu-stuck");
        aTick("resume");key(aMove,false);
        const V aStep=g.worldPlayerAt()-aBefore;
        aCheck(g.time>aStart&&aStep.z*(aOut?1.f:-1.f)>.07f&&std::abs(aStep.x)<.003f&&
               std::abs(g.yaw-aYaw)<.001f&&aZoneNow()==aAfter,"first-input");
        aCheck(g.grounded&&std::abs(g.s.at.y-g.playerFloor())<.01f,"resume-support");
        aLog.flush();++aCases;
    };
    const auto aShipZ=[](float aLocalZ){return flightToWorld({0,0,aLocalZ}).z;};
    aSite="ramp-align";aStopAt(false,-6.9f);
    aTest("ramp-up",aShipZ(-21.5f),1,true,1);
    aTest("ramp-top",aShipZ(ShipRamp.fore-.09f),1,true,2);
    aTest("lookout",aShipZ(-15.35f),2,true,2);
    aTest("lookout-return",aShipZ(ShipRamp.fore+.09f),2,false,1);
    aTest("ramp-down",aShipZ(-21.5f),1,false,1);
    aTest("ramp-foot",aShipZ(ShipRamp.aft+.09f),1,false,0);
    aTest("lower",aShipZ(-27.35f),0,false,0);
    aSite="corridor";aStopAt(false,0.f);aStopAt(true,aShipZ(34.f));
    aSelect("mark-console",flightStops()[11]);
    aTest("ship-out",GangwayHatchZ-.09f,0,true,3);
    aTest("hatch-out",GangwayHatchZ+.56f,3,true,3);
    aTest("mid-out",(GangwayHatchZ+GangwayShoreZ)*.5f,3,true,3);
    aTest("land-out",GangwayShoreZ-.09f,3,true,4);
    aTest("shore-out",GangwayShoreZ+.62f,4,true,4);
    aSite="shore-turn";aStopAt(true,GangwayShoreZ+1.8f);
    aSelect("mark-archive",shoreStops()[0]);
    aTest("shore-back",GangwayShoreZ+.09f,4,false,3);
    aTest("land-back",GangwayShoreZ-.62f,3,false,3);
    aTest("mid-back",(GangwayHatchZ+GangwayShoreZ)*.5f,3,false,3);
    aTest("hatch-back",GangwayHatchZ+.09f,3,false,0);
    aTest("ship-back",GangwayHatchZ-.62f,0,false,0);
    aSite="finish";aStopAt(true,aShipZ(36.f));aTick("idle");
    aNeed(aCases==17&&aCrossings==2&&screen==Screen::Play&&g.s.chapter==1&&!waypoint,"route-incomplete");
    aLog.flush();aDraw.flush();
    std::ofstream aDone(aProof/L"done.txt");
    aDone<<aCases<<' '<<aCrossings<<' '<<aFrame<<' '<<aFailures<<'\n';aDone.close();
    return aDone&&aFailures==0?0:1;
}
