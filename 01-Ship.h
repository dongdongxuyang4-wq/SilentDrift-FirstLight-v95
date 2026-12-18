{
        // Fresh title. No load, replay, encounter reset or tutorial shortcut.
        constexpr float watchDt=1.f/30.f;
        const UINT watchForward=bindings.key(Control::Forward);
        const auto watchData=std::make_unique<Save>();
        const auto watchTick=[&](){bTick(watchDt);};
        const auto watchTap=[&](UINT watchKey){bTap(watchKey,watchDt);};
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
        watchTick();
        bRequire(screen==Screen::Title&&!g.hasSave&&!buttons.empty()&&!std::filesystem::exists(bProfile),"Expected fresh title");
        bMark("fresh-title");bShot("title");
        watchTap(VK_RETURN);
        bRequire(screen==Screen::Play&&cinema==Cutscene::Opening&&!g.preview&&g.savePath==bProfile&&
                     g.read(*watchData)&&watchData->chapter==1&&!(watchData->crew&1),"Normal new game did not create a clean chapter one checkpoint");
        bMark("opening");
        for(int watchIntro=0;watchIntro<1500&&cinema==Cutscene::Opening;++watchIntro){
            watchTick();
            if(watchIntro==35)bMark("opening-in-motion");
        }
        bRequire(cinema==Cutscene::None&&flVoicePage==1&&!g.talk.title.empty(),"Opening did not return to the wristband dialog");
        bMark("opening-ended");

        for(int watchPage=1;watchPage<=6;++watchPage){
            bRequire(flVoicePage==watchPage&&!g.talk.title.empty(),"Missing guided wristband page");
            bMark("voice-page");
            watchTap(VK_RETURN);watchTick();
        }
        bRequire(flActive&&!g.preview&&g.talk.title.empty()&&flVoicePage==0&&wakeStage()==0,"Wake lesson did not start");
        bMark("guided");

        const auto watchAim=[&](bool allowWalk){
            const V toWatchLin=g.locate(flightStops()[0])-g.s.at;
            const float watchAngle=wrap(std::atan2(toWatchLin.x,toWatchLin.z)-g.yaw);
            key(VK_LEFT,watchAngle<-.035f);key(VK_RIGHT,watchAngle>.035f);
            key(watchForward,allowWalk&&std::abs(watchAngle)<.08f);
            watchTick();
        };
        const auto releaseWatchKeys=[&](){key(VK_LEFT,false);key(VK_RIGHT,false);key(watchForward,false);};
        for(int watchTurn=0;watchTurn<90&&!flLook;++watchTurn)watchAim(false);
        releaseWatchKeys();
        bRequire(flActive&&flLook&&wakeStage()==1,"Keyboard turn did not satisfy the look cue");
        bMark("look");
        for(int watchStride=0;watchStride<100&&!flMove;++watchStride)watchAim(true);
        releaseWatchKeys();
        bRequire(flActive&&flMove&&wakeStage()==2,"Walking failed to arm the pulse lesson");
        bMark("walk");
        watchTap(bindings.key(Control::Pulse));
        bRequire(flEcho&&!flReply&&g.talk.title.empty(),"Pulse did not start the private channel");
        bMark("pulse");
        for(int watchWait=0;watchWait<90&&!flReply;++watchWait)watchTick();
        bRequire(flReply&&!g.talk.title.empty()&&g.time-flLinkAt>=.82f,"Missing reply after pulse");
        bMark("reply");

        watchTap(VK_RETURN);watchTick();
        for(int watchApproach=0;watchApproach<240&&flActive&&!wakeNearLin()&&g.talk.title.empty();++watchApproach)
            watchAim(true);
        releaseWatchKeys();
        bRequire(flActive&&wakeNearLin()&&g.talk.title.empty()&&!(g.s.crew&1),"Could not walk into interaction range");
        bMark("arrival");

        watchTap(bindings.key(Control::Interact));
        bRequire(!g.talk.title.empty()&&!(g.s.crew&1),"Conversation did not wait for recruitment confirmation");
        bMark("invitation");

        watchTap(VK_RETURN);watchTick();
        bRequire((g.s.crew&1)&&!flActive&&!g.talk.title.empty()&&g.talk.alternate&&
                     g.read(*watchData)&&watchData->chapter==1&&watchData->crew==g.s.crew&&
                     horizontal(watchData->at,g.s.at)<.01f,"Recruitment did not persist or did not offer practice");
        bMark("recruited");
        bRequire(g.talk.first==L"跟她练习","Practice option not offered");
        shipPages(watchDt);watchTap(VK_RETURN);
        for(int beatN=0;beatN<180&&flDrill&&(!flTutorGold()||g.guardDelay>0.f);++beatN)watchTick();
        bRequire(flDrill&&flTutorGold(),"Practice gold cue missing");
        watchTap(bindings.key(Control::Parry));
        bRequire((flDone&1u)&&flTutorResult==3,"Practice parry not acknowledged");
        bMark("practice-gold");
        for(int turnN=0;turnN<90&&std::abs(g.yaw)>.027f;++turnN){
            key(VK_LEFT,g.yaw>0.f);key(VK_RIGHT,g.yaw<0.f);watchTick();
        }
        releaseWatchKeys();
        // Practise toward the empty stern, outside spell range of the aft pair.
        const UINT watchLeft=bindings.key(Control::Left),watchBack=bindings.key(Control::Back);
        key(watchLeft,true);
        for(int sideN=0;sideN<42&&g.s.at.x>.58f;++sideN)watchTick();
        key(watchLeft,false);key(watchBack,true);
        for(int stepN=0;stepN<6;++stepN)watchTick();
        watchTap(bindings.key(Control::Dodge));
        for(int dodgeN=0;dodgeN<45&&(g.dash>0.f||g.s.at.z> -21.6f);++dodgeN)watchTick();
        key(watchBack,false);
        bRequire(g.s.at.z<=-21.6f&&std::abs(g.s.at.x)<1.35f,"Could not reach the clear practice lane");
        watchTap(bindings.key(Control::Attack));watchTap(bindings.key(Control::Spell));
        bRequire(flDrill&&flDone==15u&&wakeZone(),"Training actions incomplete");
        watchTap('M');
        bRequire(screen==Screen::Map&&flChart,"Training map did not open");
        bMark("practice-chart");bShot("practice-chart");watchTap('M');
        for(int leadN=0;leadN<60&&g.talk.title.empty();++leadN)watchTick();
        bRequire(screen==Screen::Play&&g.talk.first==L"一起出发"&&flLead&&flWatchLive,"Practice handoff missing");
        shipPages(watchDt);watchTap(VK_RETURN);watchTick();
        bRequire(g.firstWatch&&!wakeRunning()&&g.talk.title.empty(),"First watch did not start naturally");
        bMark("first-watch");
        if(passageOnly153){verifyPassageHoodRoute153(runRoot,true);return;}
        constexpr float v71Dt=watchDt;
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
        key(v71Left,true);
        for(int v71N=0;v71N<42&&g.s.at.x>.64f&&v71Playing();++v71N)v71Tick();
        const UINT v71Sprint=bindings.key(Control::Sprint);
        key(v71Left,false);key(v71Go,true);key(v71Sprint,true);
        for(int v71N=0;v71N<90&&g.s.at.z< -8.7f&&v71Playing();++v71N)v71Tick();
        key(v71Sprint,false);key(v71Go,false);
        bRequire(v71Playing()&&g.firstWatch&&g.s.at.z>=-9.f&&g.s.at.z< -7.f,"First-watch threshold blocked");
        bMark("lower-deck");
        key(v71Go,true);
        for(int v71N=0;v71N<64&&g.s.at.z< -2.75f&&v71Playing();++v71N)v71Tick();
        key(v71Go,false);
        bRequire(v71Playing()&&g.s.at.z>=-2.75f,"Engine room threshold not reached");

        bMark("ship-sentries");
        bool v71Golden=false,v71Parried=false,v71Counter=false;
        const auto v71CombatRevision=g.saveRevision;
        auto v71LastRevision=g.saveRevision;
        for(int v71N=0;v71N<850&&(g.s.dead&28u)!=28u&&v71Playing();++v71N){
            const Enemy* v71Threat=nullptr;
            float v71Rank=1000.f;
            for(const auto& v71Unit:g.enemies){
                if(v71Unit.hp<=0||v71Unit.id<2||v71Unit.id>4||g.watchSentryWaiting(v71Unit))continue;
                const float v71Score=v71Unit.charge>0.f?v71Unit.charge-4.f:horizontal(v71Unit.at,g.s.at);
                if(v71Score<v71Rank){v71Rank=v71Score;v71Threat=&v71Unit;}
            }
            bRequire(v71Threat!=nullptr,"No live engine sentry found");
            const int v71Id=v71Threat->id;
            const V v71Delta=v71Threat->at-g.s.at;
            const float v71Gap=horizontal(v71Threat->at,g.s.at);
            const float v71Angle=wrap(std::atan2(v71Delta.x,v71Delta.z)-g.yaw);
            const bool v71First=v71Id==2;
            const bool v71Ready=v71Threat->charge>0.f&&v71Threat->charge<=(v71First?Game::watchGold:.205f)&&
                                v71Threat->stun<=0.f&&v71Gap<3.2f&&g.guardDelay<=0.f;
            const bool v71Free=(!v71First||v71Parried)&&v71Threat->charge<=0.f;
            const bool v71Close=v71Gap<3.03f;
            if(v71First&&v71Ready&&!v71Golden){
                v71Golden=true;bMark("gold");
            }
            key(VK_LEFT,v71Angle<-.035f);key(VK_RIGHT,v71Angle>.035f);
            key(v71Go,v71Free&&std::abs(v71Angle)<.12f&&v71Gap>2.03f);
            key(v71Blade,v71Free&&v71Close&&std::abs(v71Angle)<.75f);
            key(v71Block,v71Ready);
            key(v71Pulse,v71Free&&!v71First&&!v71Close&&g.pulseDelay<=0.f);
            key(v71Shield,g.s.shield<40.f&&g.shieldDelay<=0.f);
            const auto v71PreviousDead=g.s.dead;
            v71LastRevision=g.saveRevision;
            const float v71PriorParry=g.defense.parryAt;
            const auto v71PriorContacts=g.bladeContacts;
            const float v71PriorHp=v71Threat->hp;
            v71Tick();
            key(v71Block,false);key(v71Pulse,false);key(v71Shield,false);
            if(g.defense.parryAt>v71PriorParry){
                if(v71First&&v71Golden&&!v71Parried){
                    v71Parried=true;bMark("first-parry");
                }else bMark("parry");
            }
            if(v71First&&v71Parried&&!v71Counter&&g.bladeContacts>v71PriorContacts){
                float v71AfterHp=0.f;
                for(const auto& v71Unit:g.enemies)if(v71Unit.id==2)v71AfterHp=v71Unit.hp;
                if(v71AfterHp<v71PriorHp){v71Counter=true;bMark("counter");}
            }
            if((v71PreviousDead&28u)!=(g.s.dead&28u))bMark("sentry-down");
        }
        v71Release();
        bRequire(v71Playing()&&(g.s.dead&28u)==28u,"Sentry fight did not finish in live play");
        bRequire(v71Golden&&v71Parried&&v71Counter,"First parry and counter were not observed");
        bMark("cleared");
        for(int v71Settle=0;v71Settle<45&&g.saveRevision==v71LastRevision&&v71Playing()&&!g.saveFailed;++v71Settle)
            v71Tick();
        const Save v71RoomSave=shipDisk("engine-clear");
        if(v71CombatRevision==v71LastRevision&&g.saveRevision==v71LastRevision+1u&&
           (v71RoomSave.dead&28u)==28u&&v71RoomSave.hp>0.f&&!v71RoomSave.reactor&&!v71RoomSave.order&&
           !g.walk(0.f,16.8f))bMark("room-checkpoint");
        else bRequire(false,"Three-sentry checkpoint missing");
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

        // Use the ordinary key/frame path after the three sentries, before the
        // reactor. Going upstairs earlier dismisses the first-watch tutorial.
        // No load, authored state edit, preview, objective skip or forced save.
        const auto rtWalk100=[&](float destX100,float destZ100,bool world100=false){
            const UINT left100=bindings.key(Control::Left),right100=bindings.key(Control::Right);
            const UINT forward100=bindings.key(Control::Forward),back100=bindings.key(Control::Back);
            const UINT jump100=bindings.key(Control::Jump);
            const V goal100{destX100,0.f,destZ100};
            const auto location100=[&](){return world100?g.worldPlayerAt():g.s.at;};
            int stale100=0,hop100=0;float best100=horizontal(location100(),goal100);
            const auto moving100=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&
                g.talk.title.empty()&&!g.aboardRecall()&&g.s.hp>0.f&&!g.preview;};
            for(int j100=0;j100<420;++j100){
                bRequire(moving100(),"Round trip: unexpected menu, recall, defeat or cut");
                const V diff100=goal100-(world100?g.worldPlayerAt():g.s.at);
                if(horizontal(diff100,V{})<.20f){
                    for(UINT k100:{left100,right100,forward100,back100,jump100})key(k100,false);
                    return;
                }
                float angle100=wrap(std::atan2(diff100.x,diff100.z)-g.yaw);
                // No collision/path override. If an ordinary climb stalls,
                // use the same controls available to the player and log it.
                if(stale100==5&&g.grounded&&!world100){hop100=14;bMark("walk-climb");}
                if(stale100>=16&&!world100){
                    const int cycle100=(stale100-16)%80;
                    if(cycle100==0||cycle100==32)bMark("walk-sidestep");
                    if(cycle100<12)angle100+=PI*.5f;
                    else if(cycle100>=32&&cycle100<59)angle100-=PI*.5f;
                }
                const float dx100=std::sin(angle100),dz100=std::cos(angle100);
                key(left100,dx100<-.38268f);key(right100,dx100>.38268f);
                key(forward100,dz100>.38268f);key(back100,dz100<-.38268f);
                key(jump100,hop100>0);if(hop100>0)--hop100;
                const auto from100=g.s.chapter;
                bTick(watchDt);
                if(g.s.chapter!=from100){
                    bRequire(world100&&from100==2&&g.s.chapter==1&&!g.aboardRecall(),"Unexpected crossing");
                    bMark("gangway-in");
                }
                const float gap100=horizontal(location100(),goal100);
                if(gap100<best100-.015f){best100=gap100;stale100=0;}else ++stale100;
            }
            bRequire(false,"Round trip: unreachable waypoint");
        };
        const auto rtMark100=[&](const char* name100,ShipDeck level100,int chapter100){
            for(int step100=0;step100<8;++step100)bTick(watchDt);
            for(int land100=0;land100<70&&!g.grounded;++land100)bTick(watchDt);
            bRequire(screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.grounded&&
                     g.s.shipDeck==level100&&g.s.chapter==chapter100&&!g.aboardRecall()&&v80Fov>0.f,
                     "Round trip: wrong deck, camera or surface");
            bMark(name100);bShot(name100);
        };
        const auto rtClimb100=[&](bool inbound100){
            rtWalk100(0.f,-8.45f);rtWalk100(0.f,-13.f);
            rtMark100(inbound100?"home-under":"out-under",ShipDeck::Lower,1);
            rtWalk100(0.f,-27.4f);rtWalk100(-6.9f,-27.4f);
            rtWalk100(-6.9f,-22.f);
            rtMark100(inbound100?"home-ramp":"out-ramp",ShipDeck::Ramp,1);
            rtWalk100(-6.9f,-15.2f);rtWalk100(0.f,-13.f);
            rtMark100(inbound100?"home-lookout":"out-lookout",ShipDeck::Lookout,1);
        };
        if(roundTrip100){
            bStage="route-outward";
            v71Walk({.48f,0,-3.7f});
            rtClimb100(false);
            rtWalk100(-6.9f,-15.2f);rtWalk100(-6.9f,-22.f);
            rtMark100("down-ramp",ShipDeck::Ramp,1);
            rtWalk100(-6.9f,-27.4f);rtWalk100(0.f,-27.4f);
            rtWalk100(0.f,-13.f);rtWalk100(0.f,-8.45f);rtWalk100(.48f,-3.7f);
            rtMark100("out-lower",ShipDeck::Lower,1);
            bRequire((g.s.dead&28u)==28u&&!g.s.reactor&&!g.s.order&&!g.s.shipWalkedAshore,"Outward exploration changed progress");
            bStage="ship";
        }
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
        constexpr std::array<float,4> bridgeWindows146{.95f,2.65f,4.10f,5.90f};
        unsigned bridgeImage146=0;
        std::ofstream bridgeProof146;
        if(roundTrip100){
            bridgeProof146.open(bProof/L"bridge-confrontation.csv");
            bridgeProof146.exceptions(std::ios::failbit|std::ios::badbit);
            bridgeProof146<<"frame,pid,scene,seconds,pending,revision,png\n";
        }
        for(int filmN=0;filmN<600&&cinema==Cutscene::Confrontation;++filmN){
            v72Tick();
            if(roundTrip100&&bridgeImage146<bridgeWindows146.size()&&
               cinema==Cutscene::Confrontation&&cineTime>=bridgeWindows146[bridgeImage146]){
                const auto png=std::to_string(bFrame)+"-bridge-confrontation-"+std::to_string(++bridgeImage146)+".png";
                r.snapshot((bProof/png).c_str());
                bridgeProof146<<bFrame<<','<<GetCurrentProcessId()<<",confrontation,"<<cineTime<<','
                    <<g.s.bridgeIntroPending<<','<<g.saveRevision<<','<<png<<'\n';
            }
        }
        bRequire(cinema==Cutscene::None&&v72Game()&&!g.s.bridgeIntroPending&&g.saveRevision==bridgeSigned+1u,
                 "Live confrontation failed to hand back control");
        if(roundTrip100){
            bRequire(bridgeImage146==bridgeWindows146.size(),"Confrontation proof was not observed on the ordinary route");
            const auto png=std::to_string(bFrame)+"-bridge-confrontation-control.png";
            r.snapshot((bProof/png).c_str());
            bridgeProof146<<bFrame<<','<<GetCurrentProcessId()<<",control,0,"<<g.s.bridgeIntroPending<<','
                         <<g.saveRevision<<','<<png<<'\n';
            bridgeProof146.close();
        }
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
        if(roundTrip100){
            bStage="route-salt";
            const auto beachProgress100=g.saveRevision;
            const auto dead100=g.s.dead;const auto crew100=g.s.crew;
            rtWalk100(0.f,-52.25f);
            rtMark100("landing",ShipDeck::Lower,2);
            constexpr float trail100[]={-50.8f,-47.2f,-43.f,-39.f,-34.2f,-29.2f};
            for(float z100:trail100)rtWalk100(shoreLandingTrailCenter(z100),z100);
            rtWalk100(RadioPathFork.x,RadioPathFork.z);
            rtMark100("salt-turn",ShipDeck::Lower,2);
            bRequire(g.target==&shoreRadioStops()[0],"Round trip: ordinary radio approach failed");
            bStage="route-inward";
            for(size_t j100=std::size(trail100);j100>0;--j100)
                rtWalk100(shoreLandingTrailCenter(trail100[j100-1]),trail100[j100-1]);
            rtWalk100(0.f,-52.25f);rtWalk100(0.f,-55.f);
            rtWalk100(0.f,-64.f,true);
            rtMark100("home-gangway",ShipDeck::Lower,2);
            rtWalk100(0.f,-70.4f,true);
            rtMark100("home-aboard",ShipDeck::Lower,1);
            bRequire(g.saveRevision>beachProgress100&&g.s.shipWindowSeen&&g.s.shipWalkedAshore&&g.s.order&&
                     g.s.reactor&&g.s.crew==crew100&&g.s.dead==dead100&&gangwayPermitted(g.s),
                     "Round trip: return lost saved progress");
            const auto returnSave100=shipDisk("home");
            bRequire(returnSave100.chapter==1&&returnSave100.shipWalkedAshore&&returnSave100.shipWindowSeen&&
                     returnSave100.dead==dead100&&returnSave100.reactor&&returnSave100.order,
                     "Round trip: crossing save mismatch");
            rtWalk100(0.f,33.f);rtWalk100(.48f,21.8f);
            rtWalk100(.48f,13.65f);rtWalk100(.48f,9.35f);rtWalk100(0.f,-3.7f);
            bStage="route-home";
            const auto beforeLookout100=g.saveRevision;
            rtClimb100(true);
            const auto upperSave100=shipDisk("lookout");
            bRequire(g.saveRevision>beforeLookout100&&upperSave100.chapter==1&&
                     upperSave100.shipDeck==ShipDeck::Lookout&&upperSave100.lookoutSavedThisVisit&&
                     upperSave100.shipWalkedAshore&&upperSave100.crew==crew100&&upperSave100.dead==g.s.dead&&
                     (upperSave100.dead&dead100)==dead100&&((upperSave100.dead^dead100)&~3u)==0u,
                     "Round trip: real lookout autosave missing");
            bMark("roundtrip-complete");bShot("roundtrip-complete");
        }

}
