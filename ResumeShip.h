{
        // Begin at the live three-sentry checkpoint. Use only controls from here.
        const auto shipDisk=[&](const char* shipEvent){
            bMark(std::string("disk-")+shipEvent);
            Save shipState{};
            bRequire(g.read(shipState)&&shipState.crew==g.s.crew&&!g.saveFailed,"Ship checkpoint read failed");
            return shipState;
        };
        const auto shipPages=[&](float pageDt){
            for(int pageN=0;pageN<16&&talkPage+1<talkPages;++pageN)bTap(VK_NEXT,pageDt);
            bRequire(!g.talk.title.empty()&&talkPage+1==talkPages,"Ship pages incomplete");
        };
        constexpr float v71Dt=1.f/30.f;
        const UINT v71Go=bindings.key(Control::Forward),v71Left=bindings.key(Control::Left);
        const UINT v71Use=bindings.key(Control::Interact),v71Blade=bindings.key(Control::Attack);
        const UINT v71Block=bindings.key(Control::Parry),v71Pulse=bindings.key(Control::Pulse);
        const UINT v71Shield=bindings.key(Control::Shield);
        const auto v71Tick=[&](){bTick(v71Dt);};
        const auto v71Tap=[&](UINT shipKey){bTap(shipKey,v71Dt);};
        const auto v71Release=[&](){
            for(const UINT v71Key:{v71Go,v71Left,UINT(VK_LEFT),UINT(VK_RIGHT),v71Blade,v71Block,v71Pulse,v71Shield})
                key(v71Key,false);
        };
        const auto v71Playing=[&](){
            return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&!g.preview&&
                   g.s.chapter==1&&g.s.shipDeck==ShipDeck::Lower&&g.s.hp>0;
        };
        bRequire(v71Playing()&&g.s.dead==28u&&!g.s.reactor&&!g.s.order&&!g.s.shipWalkedAshore,
                 "Expected the engine room before reactor activation");
        bMark("room-checkpoint");
        const auto v71Walk=[&](V v71Point){
            for(int v71N=0;v71N<230&&horizontal(v71Point,g.s.at)>.23f&&v71Playing();++v71N){
                const V v71Offset=v71Point-g.s.at;
                const float v71Bearing=wrap(std::atan2(v71Offset.x,v71Offset.z)-g.yaw);
                key(VK_LEFT,v71Bearing<-.035f);key(VK_RIGHT,v71Bearing>.035f);
                key(v71Go,std::abs(v71Bearing)<.075f);
                v71Tick();
            }
            v71Release();v71Tick();
            bRequire(v71Playing()&&horizontal(g.s.at,v71Point)<.35f,"Route blocked at a waypoint");
            bMark("waypoint");
        };
        const auto v71Confirm=[&](bool v71IsOrder){
            const auto& v71Stop=flightStops()[v71IsOrder?10:9];
            bRequire(g.target==&v71Stop,"Wrong interaction target at console");
            const auto v71Revision=g.saveRevision;
            const auto v71Before=shipDisk(v71IsOrder?"order-before":"reactor-before");
            bRequire(!v71Before.order&&bool(v71Before.reactor)==v71IsOrder&&
                       (v71IsOrder||!g.walk(0.f,16.8f)),"Unexpected checkpoint before interaction");
            v71Tap(v71Use);
            bRequire(g.talk.title==v71Stop.title&&g.saveRevision==v71Revision&&!g.s.order&&bool(g.s.reactor)==v71IsOrder,
                       "Prompt changed progress before confirmation");
            shipDisk(v71IsOrder?"order-prompt":"reactor-prompt");
            bMark(v71IsOrder?"order-prompt":"reactor-prompt");

            shipPages(v71Dt);
            v71Tap(VK_RETURN);
            const auto v71After=shipDisk(v71IsOrder?"order-after":"reactor-after");
            bRequire(g.saveRevision==v71Revision+1u&&v71After.reactor&&bool(v71After.order)==v71IsOrder&&
                       v71After.crew==g.s.crew&&v71After.dead==g.s.dead&&(v71After.dead&28u)==28u&&
                       horizontal(v71After.at,g.s.at)<.01f,"Confirmed progress did not persist");
            bMark(v71IsOrder?"signed":"powered");

        };

        bMark("ship-reactor");
        v71Walk({.48f,0,6.2f});
        v71Walk(g.reactorApproach());
        v71Confirm(false);
        bRequire(v71Playing()&&g.s.reactor&&g.walk(0.f,16.8f),"Powered gate still locked");

        bMark("ship-cabinet");
        v71Walk({.48f,0,9.52f});v71Walk({.48f,0,13.60f});

        bMark("ship-bulkhead");
        v71Walk({.48f,0,18.60f});bMark("crossed");

        bMark("ship-recorder");
        v71Walk({.40f,0,22.8f});
        v71Walk({5.19f,0,24.2f});
        v71Confirm(true);
        bRequire(g.s.order&&cinema==Cutscene::Confrontation&&!gangwayPermitted(g.s)&&!bit(g.s.dead,BridgeGuardId),
                   "Black box did not preserve the locked confrontation");
        bMark("confrontation");

        constexpr float v72Dt=.025f;
        const UINT v72Go=bindings.key(Control::Forward),v72Back=bindings.key(Control::Back);
        const UINT v72Pulse=bindings.key(Control::Pulse),v72Parry=bindings.key(Control::Parry);
        const UINT v72Shield=bindings.key(Control::Shield),v72Attack=bindings.key(Control::Attack);
        const UINT v72Use=bindings.key(Control::Interact);
        const auto v72Tick=[&](){bTick(v72Dt);};
        const auto v72Tap=[&](UINT shipKey){bTap(shipKey,v72Dt);};
        const auto v72Game=[&](){return screen==Screen::Play&&!g.preview&&g.talk.title.empty()&&g.s.hp>0.f;};
        const auto bridgeSigned=g.saveRevision;
        bRequire(g.s.bridgeIntroPending,"Missing confrontation checkpoint marker");
        for(int filmN=0;filmN<600&&cinema==Cutscene::Confrontation;++filmN)v72Tick();
        bRequire(cinema==Cutscene::None&&v72Game()&&!g.s.bridgeIntroPending&&g.saveRevision==bridgeSigned+1u,
                 "Live confrontation failed to hand back control");
        bMark("confrontation-finished");
        const auto v72Enemy=[&](int v72Id)->const Enemy*{
            for(const auto& v72Unit:g.enemies)if(v72Unit.id==v72Id&&v72Unit.hp>0.f)return &v72Unit;
            return nullptr;
        };
        const auto v72Release=[&](){
            for(const UINT v72Key:{v72Go,v72Back,UINT(VK_LEFT),UINT(VK_RIGHT),v72Attack,v72Parry,v72Pulse,v72Shield})
                key(v72Key,false);
        };
        const auto v72Turn=[&](V v72Vector,bool v72Reverse){
            const float v72Sign=v72Reverse?-1.f:1.f;
            const float v72Angle=wrap(std::atan2(v72Vector.x*v72Sign,v72Vector.z*v72Sign)-g.yaw);
            key(VK_LEFT,v72Angle<-.026f);key(VK_RIGHT,v72Angle>.026f);
            return std::abs(v72Angle);
        };
        // Keep the live recorder facing. Retreat toward the bulkhead while turning back to the bow.
        const UINT bridgeRight=bindings.key(Control::Right);
        bRequire(v72Enemy(5)&&v72Enemy(6)&&v72Enemy(BridgeGuardId)&&!g.bridge.phase&&!g.bridge.lamps,
                 "Expected intact bridge encounter");
        for(int retreatN=0;retreatN<42&&g.s.at.z>20.68f&&v72Game();++retreatN){
            key(VK_LEFT,g.yaw>.024f);key(VK_RIGHT,g.yaw<-.024f);
            key(v72Back,std::cos(g.yaw)>.38268f);
            key(bridgeRight,std::sin(g.yaw)>.38268f);key(v71Left,std::sin(g.yaw)<-.38268f);
            v72Tick();
        }
        key(bridgeRight,false);key(v71Left,false);v72Release();bMark("fall-back");
        bool v72Fractured=false;
        for(int v72Fight=0;v72Fight<2100&&v72Enemy(BridgeGuardId);++v72Fight){
            bRequire(v72Game()&&g.s.chapter==1,"Interrupted combat");
            if(cinema==Cutscene::BridgeFracture){

                v72Release();bMark("fracture-start");
                bRequire(g.bridge.phase&&g.bridge.shielded()&&
                         std::abs(v72Enemy(BridgeGuardId)->hp-130.f)<.02f,"Unexpected shield transition");
                for(int v72Film=0;v72Film<320&&cinema==Cutscene::BridgeFracture;++v72Film){
                    v72Tick();
                    if(v72Film==84)bShot("fracture");
                }
                bRequire(cinema==Cutscene::None&&v72Game(),"Fracture did not finish naturally");
                v72Fractured=true;
                bMark("fracture-end");
                continue;
            }
            bRequire(cinema==Cutscene::None,"Unexpected movie during play");
            const auto* v72Boss=v72Enemy(BridgeGuardId);
            const auto* v72Near=v72Enemy(6)?v72Enemy(6):v72Enemy(5);
            const bool v72Wire=!v72Near&&g.bridge.phase&&g.bridge.lamps!=BridgeLamps;

            const V v72Aim=v72Near?v72Near->at:v72Wire?bridgeLamp(bit(g.bridge.lamps,1)?0:1):v72Boss->at;
            const float v72Range=horizontal(v72Aim,g.s.at);
            const float v72Off=v72Turn(v72Aim-g.s.at,false);
            const bool v72Move=v72Off<.14f&&v72Range>(v72Wire?2.6f:1.94f);
            const bool v72HoldLine=v72Near&&g.s.at.z>20.9f&&v72Aim.z>g.s.at.z&&v72Fight<190;
            const bool v72Light=v72Wire&&v72Range<3.14f&&g.clearPath(g.s.at,v72Aim)&&g.pulseDelay<=0.f;
            bool v72Defend=false;
            if(!v72Wire&&g.guardDelay<=0.f){
                for(const auto& v72Unit:g.enemies)if(v72Unit.id>=5&&v72Unit.id<=7&&v72Unit.hp>0.f&&
                   v72Unit.charge>0.f&&v72Unit.charge<.18f&&(v72Unit.id==BridgeGuardId||horizontal(v72Unit.at,g.s.at)<3.23f))
                    v72Defend=true;
                if(g.bridge.echoTimer>0.f&&g.bridge.echoTimer<.18f&&
                   bridgeThreat(g.s.at,g.bridge.echoOrigin,g.bridge.echoBearing,BridgeSweep,true))v72Defend=true;
            }
            const auto v72BeforeDead=g.s.dead;
            const auto v72BeforeLamps=g.bridge.lamps;
            const auto v72BeforeRevision=g.saveRevision;
            const float v72BeforeParry=g.defense.parryAt;
            key(v72Go,v72Move&&!v72HoldLine);
            key(v72Attack,!v72Wire&&v72Range<3.35f&&v72Off<.70f);
            key(v72Pulse,v72Light||(!v72Wire&&v72Range<5.f&&g.pulseDelay<=0.f));
            key(v72Shield,g.s.shield<70.f&&g.shieldDelay<=0.f);
            key(v72Parry,v72Defend);
            v72Tick();
            key(v72Parry,false);key(v72Shield,false);key(v72Pulse,false);
            if(g.defense.parryAt>v72BeforeParry)bMark("parry");
            if((v72BeforeDead&96u)!=(g.s.dead&96u)){
                bMark("guard-down");
                if((g.s.dead&96u)==96u){bMark("guards-cleared");bShot("guards-cleared");}
            }
            if(g.bridge.lamps!=v72BeforeLamps){
                bRequire(v72Light,"Lamp changed without a deliberate pulse");
                if(g.bridge.lamps!=BridgeLamps){
                    bMark("first-lamp");bShot("first-lamp");
                }else{
                    const auto v72Lit=shipDisk("lamps-after");
                    bRequire((v72Lit.side&BridgeSignalRead)&&!bit(v72Lit.dead,BridgeGuardId)&&
                             g.saveRevision>v72BeforeRevision&&!g.bridge.shielded(),"Lamp transition did not persist");
                    bMark("both-lamps");bShot("both-lamps");
                }
            }
        }
        v72Release();
        bRequire(v72Game()&&!v72Enemy(BridgeGuardId)&&gangwayPermitted(g.s),"Agent did not fall in live play");
        const auto v72Defeat=shipDisk("guard-after");
        bRequire(bit(v72Defeat.dead,BridgeGuardId)&&(v72Defeat.side&BridgeSignalRead)&&
                 v72Fractured,"Defeat did not preserve the two lamps");
        bMark("agent-down");bShot("agent-down");

        bool v72MovingDoor=false;
        for(int v72N=0;v72N<45;++v72N){
            v72Tick();
            if(!v72MovingDoor&&r.foreHatchFraction()>.24f&&r.foreHatchFraction()<.8f){
                v72MovingDoor=true;bMark("door-moving");bShot("door-moving");
            }
        }
        bRequire(r.foreHatchFraction()>.995f,"Bow remained locked");
        bMark("door-open");
        const auto v72Walk=[&](V v72Dest,bool v72Reverse){
            for(int v72N=0;v72N<390&&horizontal(g.worldPlayerAt(),v72Dest)>.24f;++v72N){
                const float v72Delta=v72Turn(v72Dest-g.worldPlayerAt(),v72Reverse);
                key(v72Go,!v72Reverse&&v72Delta<.092f);key(v72Back,v72Reverse&&v72Delta<.092f);
                const int v72Chapter=g.s.chapter;
                const bool v72WasAshore=g.s.shipWalkedAshore;
                const auto v72LastRevision=g.saveRevision;
                v72Tick();
                bRequire(v72Game()&&cinema==Cutscene::None,"Interrupted departure");
                if(v72Chapter!=g.s.chapter){
                    const char* v72Cross=g.s.chapter==1?"return-aboard":v72WasAshore?"recross":"gangway-after";
                    const auto v72HatchSave=shipDisk(v72Cross);
                    bMark(v72Cross);bShot(v72Cross);
                    bRequire(g.saveRevision>v72LastRevision&&v72HatchSave.chapter==g.s.chapter&&v72HatchSave.shipWindowSeen&&
                             v72HatchSave.shipWalkedAshore==v72WasAshore,"Hatch crossing did not preserve state");
                }
                if(!v72WasAshore&&g.s.shipWalkedAshore){
                    const auto v72Shore=shipDisk("ashore-after");
                    bMark("ashore-after");bShot("ashore-after");
                    bRequire(g.saveRevision>v72LastRevision&&v72Shore.chapter==2&&v72Shore.shipWalkedAshore&&
                             v72Shore.shipWindowSeen&&bit(v72Shore.dead,BridgeGuardId)&&(v72Shore.side&BridgeSignalRead),
                             "First shore save missing progress");
                }
            }
            v72Release();v72Tick();
            bRequire(v72Game()&&horizontal(g.worldPlayerAt(),v72Dest)<.35f,"Walk did not reach the world waypoint");
        };

        v72Walk(flightToWorld({.42f,0.f,35.55f}),false);
        const auto& v72Window=flightStops().back();
        bRequire(g.target==&v72Window&&!g.s.shipWindowSeen,"Console not available");
        v72Tap(v72Use);
        bRequire(g.talk.title==v72Window.title&&!g.s.shipWindowSeen,"Missing window confirmation");
        bMark("window-prompt");bShot("window-prompt");
        const V v72AtConsole=g.s.at;
        const auto v72PriorWindow=g.saveRevision;
        shipPages(v72Dt);
        v72Tap(VK_RETURN);
        bRequire(cinema==Cutscene::Reveal,"Window movie did not start");

        bMark("reveal-start");
        bool v72Handoff=false;
        for(int v72N=0;v72N<700&&cinema==Cutscene::Reveal;++v72N){
            v72Tick();
            if(v72N==160)bShot("reveal");
            if(!v72Handoff&&cinema==Cutscene::Reveal&&cineTime>=RevealHandoffTime){
                v72Handoff=true;bMark("handoff");bShot("handoff");
            }
        }
        const auto v72Seen=shipDisk("reveal-after");
        bRequire(v72Handoff&&v72Game()&&cinema==Cutscene::None&&horizontal(g.s.at,v72AtConsole)<.01f&&
                 g.saveRevision>v72PriorWindow&&v72Seen.shipWindowSeen&&!v72Seen.shipWalkedAshore,"Window handoff or save failed");
        bMark("reveal-end");

        v72Walk(flightToWorld({0,0,39.83f}),false);
        v72Walk({0,0,GangwayShoreZ+.62f},false);
        bRequire(g.s.chapter==2&&g.s.shipWalkedAshore,"First arrival not recorded");
        bMark("ashore");

}
