{
    // Continue in the live ward. Only Desktop input and the shared frame driver advance play.
    constexpr float dDt=1.f/30.f;
    const int dChoice=routeEast?2:1;
    const auto dPrior=g.s;
    const auto& dSites=dawnStops();
    const UINT dF=bindings.key(Control::Forward),dB=bindings.key(Control::Back);
    const UINT dL=bindings.key(Control::Left),dR=bindings.key(Control::Right);
    const UINT dJump=bindings.key(Control::Jump),dUse=bindings.key(Control::Interact);
    const UINT dAttack=bindings.key(Control::Attack),dParry=bindings.key(Control::Parry);
    const UINT dPulse=bindings.key(Control::Pulse),dShield=bindings.key(Control::Shield),dTrace=bindings.key(Control::Trace);
    const auto dCheck=[&](){
        bRequire(screen==Screen::Play&&!g.preview&&!g.saveFailed&&g.s.chapter==3&&g.s.hp>0.f,
                 "Dawn interrupted before archive handoff");
        bRequire(g.s.shipWindowSeen&&g.s.shipWalkedAshore&&g.s.crew==1&&g.s.order&&g.s.reactor&&
                 g.s.side==dPrior.side&&g.s.echo==(routeEast?11:7)&&g.s.archive==(routeEast?12:14)&&
                 g.s.ending==dChoice&&!g.s.finalArc&&!g.s.finalChoice&&!g.s.archiveFilmPending,
                 "Dawn lost earlier decisions or crossed into archive");
    };
    const auto dTick=[&](){bTick(dDt);dCheck();};
    const auto dTap=[&](UINT dCode){bTap(dCode,dDt);dCheck();};
    const auto dStop=[&](){
        for(const UINT dCode:{dF,dB,dL,dR,dJump,dAttack,dParry,dPulse,dShield,dTrace})key(dCode,false);
    };
    const auto dSteer=[&](V dGoal,float dRadius,float dTurn){
        const V dDelta=dGoal-g.s.at;
        const float dAngle=wrap(std::atan2(dDelta.x,dDelta.z)-g.yaw)+dTurn;
        const float dX=std::sin(dAngle),dZ=std::cos(dAngle);
        const bool dMove=horizontal(g.s.at,dGoal)>dRadius;
        key(dF,dMove&&dZ>.38268f);key(dB,dMove&&dZ<-.38268f);
        key(dL,dMove&&dX<-.38268f);key(dR,dMove&&dX>.38268f);
    };
    const auto dWalk=[&](float dX,float dZ){
        const V dGoal{dX,0,dZ};
        int dStale=0,dClimb=0;
        float dBest=horizontal(g.s.at,dGoal);
        for(int dN=0;dN<520;++dN){
            bRequire(g.talk.title.empty()&&cinema==Cutscene::None,"Dawn walk interrupted");
            if(horizontal(g.s.at,dGoal)<.24f){dStop();return;}
            if(dStale==4&&g.grounded)dClimb=14;
            float dTurn=0.f;
            if(dStale>=15){
                const int dCycle=(dStale-15)%80;
                if(dCycle<12)dTurn=PI*.5f;
                else if(dCycle>=32&&dCycle<59)dTurn=-PI*.5f;
            }
            dSteer(dGoal,0.f,dTurn);
            key(dJump,dClimb>0);if(dClimb>0)--dClimb;
            dTick();
            const float dGap=horizontal(g.s.at,dGoal);
            if(dGap<dBest-.015f){dBest=dGap;dStale=0;}else ++dStale;
        }
        bRequire(false,"Dawn waypoint unreachable");
    };
    const auto dSettle=[&](){
        dStop();dTick();
        for(int dN=0;dN<72&&!g.grounded;++dN)dTick();
        bRequire(g.grounded&&g.talk.title.empty()&&cinema==Cutscene::None,"Dawn position unstable");
    };
    const auto dInteract=[&](const std::string& dName,int dSite,const wchar_t* dLabel,bool dSecond,bool dWrite){
        dSettle();
        bRequire(g.target==&dSites[dSite],"Dawn unexpected interaction target");
        const auto dRev=g.saveRevision;
        dTap(dUse);
        bRequire(!g.talk.title.empty()&&(dSecond?g.talk.second:g.talk.first)==dLabel&&
                 g.saveRevision==dRev,"Dawn dialogue or checkpoint mismatch");
        bMark(dName+"-prompt");
        for(int dPage=0;dPage<16&&talkPage+1<talkPages;++dPage)dTap(VK_NEXT);
        bRequire(talkPage+1==talkPages&&g.saveRevision==dRev,"Dawn dialogue changed while paging");
        dTap(dSecond?UINT('2'):UINT(VK_RETURN));
        bRequire(g.saveRevision==dRev+(dWrite?1u:0u),"Dawn unexpected interaction save count");
        bMark(dName+"-accepted");
    };
    const auto dFilm=[&](const std::string& dName,Cutscene dMovie,int dPending,float dDuration){
        dStop();
        const auto dRev=g.saveRevision;
        bRequire(cinema==dMovie&&cineTime<.05f&&g.s.dawnFilmPending==dPending&&
                 g.checkpoint.dawnFilmPending==dPending,"Dawn movie or pending marker missing");
        bMark(dName+"-begin");
        int dFrames=0;
        while(cinema==dMovie&&dFrames<520){
            dTick();++dFrames;
            if(cinema==dMovie)bRequire(g.saveRevision==dRev&&g.s.dawnFilmPending==dPending,
                                       "Dawn film saved early");
        }
        bRequire(cinema==Cutscene::None&&float(dFrames)*dDt>=dDuration-.001f&&g.saveRevision==dRev+1u&&
                 !g.s.dawnFilmPending&&!g.checkpoint.dawnFilmPending,"Dawn film interrupted or not committed");
        bMark(dName+"-finished");
    };
    const auto dDefend=[&](){
        bool dThreat=g.regulator.echoTimer>0.f&&g.regulator.echoTimer<.18f;
        for(const auto& dFoe:g.enemies)if(dFoe.hp>0.f&&dFoe.charge>0.f&&dFoe.charge<.18f&&
            horizontal(g.s.at,dFoe.at)<(dFoe.id==RegulatorId?14.f:3.25f))dThreat=true;
        key(dParry,dThreat&&g.guardDelay<=0.f);
        key(dShield,g.s.shield<50.f&&g.shieldDelay<=0.f);
        dTick();
        key(dPulse,false);key(dShield,false);key(dParry,false);
    };
    const auto dFight=[&](int dFirst,int dLast,uint32_t dUntil){
        dStop();
        for(int dN=0;dN<1200&&!(g.s.dawn&dUntil)&&cinema==Cutscene::None;++dN){
            const Enemy* dNearest=nullptr;
            float dRange=10000.f;
            for(const auto& dFoe:g.enemies){
                if(dFoe.hp<=0.f||dFoe.id<dFirst||dFoe.id>dLast)continue;
                const float dGap=horizontal(g.s.at,dFoe.at);
                if(dGap<dRange){dNearest=&dFoe;dRange=dGap;}
            }
            if(!dNearest)break;
            dSteer(dNearest->at,1.56f,0.f);
            key(dAttack,dRange<3.30f);
            key(dPulse,dRange<10.f&&g.pulseDelay<=0.f&&!g.regulatorShielded());
            dDefend();
        }
        dStop();
        if(dUntil)bRequire((g.s.dawn&dUntil)!=0,"Dawn regulator phase not reached");
        else for(int dId=dFirst;dId<=dLast;++dId)bRequire(bit(g.s.dead,dId),"Dawn encounter unfinished");
    };
    const auto dWest=[&](){
        dFight(12,13,0);bMark("dawn-west-cleared");
        for(int dTry=0;dTry<3&&!(g.s.dawn&DawnWest);++dTry){
            dWalk(-27,18);
            dInteract("dawn-charge",2,L"给西渠预充",false,false);
            bRequire(g.westCharge>0.f,"Dawn west pump not charged");
            dWalk(DawnBreakerX,DawnBreakerZ);dSettle();
            for(int dN=0;dN<55&&g.pulseDelay>0.f;++dN)dTick();
            if(g.westCharge<=0.f){bMark("dawn-charge-expired");continue;}
            dTap(dPulse);
        }
        bRequire((g.s.dawn&DawnWest)&&g.westCharge<=0.f,"Dawn west lock missing");
        bMark("dawn-west-locked");
    };
    const auto dEast=[&](){
        dFight(14,15,0);bMark("dawn-east-cleared");
        const auto dRev=g.saveRevision;
        for(int dTry=0;dTry<3&&!(g.s.dawn&DawnEastAligned);++dTry){
            const int dStart=(int(routeEast)+dTry)%2;
            const V dFrom=dawnPlate(dStart),dTo=dawnPlate(1-dStart);
            dWalk(dFrom.x,dFrom.z);dSettle();
            for(int dN=0;dN<440&&(g.trace.state!=TraceState::Idle||g.trace.cooldown>0.f);++dN)dTick();
            bRequire(g.onDawnPlate(g.s.at,dStart),"Dawn first plate unoccupied");
            dTap(dTrace);
            bRequire(g.trace.state==TraceState::Recording,"Dawn echo did not record");
            bMark(dStart?"dawn-record-1":"dawn-record-0");
            for(int dN=0;dN<95&&g.trace.state==TraceState::Recording;++dN)dTick();
            bRequire(g.trace.state==TraceState::Playing&&g.onDawnPlate(g.trace.at,dStart),"Dawn replay missing");
            bMark("dawn-replay");dWalk(dTo.x,dTo.z);
            for(int dN=0;dN<90&&!(g.s.dawn&DawnEastAligned)&&g.trace.state==TraceState::Playing;++dN)dTick();
        }
        bRequire((g.s.dawn&DawnEastAligned)&&!(g.s.dawn&DawnEast)&&g.saveRevision==dRev+1u&&
                 g.checkpoint.dawn==g.s.dawn,"Dawn plate alignment did not save independently");
        bMark("dawn-east-aligned");dWalk(26,17);
        dInteract("dawn-valve",3,L"打开东渠供电阀",false,true);
        bRequire((g.s.dawn&DawnEast)!=0,"Dawn east valve closed");
    };
    const auto dPrism=[&](int dIndex){
        const uint32_t dFlag=dIndex?DawnPrismRight:DawnPrismLeft;
        const V dLens=dawnPrism(dIndex);
        for(int dN=0;dN<320&&!(g.s.dawn&dFlag);++dN){
            bRequire(cinema==Cutscene::None&&g.regulatorShielded(),"Dawn shield dropped early");
            dSteer(dLens,.95f,0.f);
            key(dPulse,horizontal(g.s.at,dLens)<4.2f&&std::abs(g.s.at.y-dLens.y)<3.5f&&g.pulseDelay<=0.f);
            dDefend();
        }
        dStop();
        bRequire((g.s.dawn&dFlag)!=0,"Dawn prism inactive");
        bMark(dIndex?"dawn-prism-right":"dawn-prism-left");
    };

    dCheck();
    if(rbDawn){
        bRequire(g.s.dawn==DawnWardOpen&&!g.s.dawnChoice&&!g.s.dawnFilmPending&&g.talk.title.empty()&&
                 cinema==Cutscene::None&&g.s.dead==252u&&g.checkpoint.dawn==DawnWardOpen,
                 "Expected live ward chart handoff");
        bMark(routeEast?"dawn-ward-east-first":"dawn-ward-west-first");
        if(routeEast){
            dWalk(-5,-8);dWalk(-4,2);dWalk(5,12);dEast();
        }else{
            dWalk(-23,-8);dWalk(-26,6);dWest();
        }
        bRequire((g.s.dawn&DawnBothPumps)==(routeEast?DawnEast:DawnWest)&&!g.s.dawnFilmPending&&
                 cinema==Cutscene::None,"Dawn first pump order mismatch");
        bMark(routeEast?"dawn-east-only":"dawn-west-only");
        if(routeEast)dWest();else dEast();
        dFilm("dawn-power",Cutscene::DawnPower,routeEast?DawnFilmWest:DawnFilmEast,DawnPowerDuration);
        dWalk(2,29);dWalk(2,38);
        dFight(16,18,0);bMark("dawn-rail-cleared");dWalk(-10,40);
        dInteract("dawn-link",4,L"接入折光塔",false,true);
        bRequire((g.s.dawn&DawnLinked)!=0,"Dawn rail disconnected");
        dFight(19,19,0);bMark("dawn-path-cleared");dWalk(2,70);dWalk(0,80);
        dInteract("dawn-tower",5,L"进入检制区",false,true);
        dFilm("dawn-fight",Cutscene::DawnBoss,DawnFilmFight,8.2f);
        dFight(RegulatorId,RegulatorId,DawnPhase);
        bRequire(g.regulatorShielded(),"Dawn shield missing");bMark("dawn-shell");
        dPrism(int(routeEast));
        bRequire(g.regulatorShielded(),"Dawn shield opened on one prism");
        dPrism(1-int(routeEast));
        bRequire(!g.regulatorShielded(),"Dawn shield still closed");
        dFight(RegulatorId,RegulatorId,DawnOverload);
        dFilm("dawn-overload",Cutscene::RegulatorOverload,DawnFilmOverload,DawnOverloadDuration);
        dFight(RegulatorId,RegulatorId,0);
        dFilm("dawn-shutdown",Cutscene::RegulatorShutdown,DawnFilmStop,DawnShutdownDuration);
        bRequire(!g.s.dawnChoice,"Dawn allocation made before player choice");
        dWalk(0,81);
        dInteract("dawn-allocate",5,routeEast?L"四十六站分配":L"医院优先",routeEast,true);
        bRequire(g.s.dawnChoice==dChoice&&g.s.dawnFilmPending==DawnFilmResult&&cinema==Cutscene::DawnEnding,
                 "Dawn decision did not queue a result");
    }else{
        bRequire(rbAllocation&&g.s.dawnChoice==dChoice&&g.s.dawnFilmPending==DawnFilmResult,
                 "Dawn decision missing after restart");
        dFilm("dawn-allocation",Cutscene::DawnEnding,DawnFilmResult,DawnAllocationDuration);
        bRequire(g.s.dawnChoice==dChoice&&g.checkpoint.dawnChoice==dChoice&&
                 g.talk.title==(routeEast?L"四十六站都亮了":L"医院的灯先亮了")&&g.talk.first==L"走下折光塔",
                 "Dawn allocation feedback does not match this route");
        bMark(routeEast?"dawn-feedback-all-stations":"dawn-feedback-hospital");
        const auto dFinalRev=g.saveRevision;
        dTap(VK_RETURN);dTick();
        bRequire(g.talk.title.empty()&&cinema==Cutscene::None&&!g.archivePassagePending&&
                 g.s.dawn==1023u&&g.s.dead==2093308u&&g.s.dawnChoice==dChoice&&!g.s.dawnFilmPending&&
                 g.saveRevision==dFinalRev,"Dawn tower did not return control cleanly");
        bMark("dawn-tower-free");
    }
}
