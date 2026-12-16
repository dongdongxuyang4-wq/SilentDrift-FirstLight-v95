#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include "World.h"
#include "Voyage.h"

void verifySimulation(const std::filesystem::path& output){
    std::ostringstream report;
    auto check=[&](bool cond,std::string_view name){if(!cond)throw std::runtime_error("Failed: "+std::string(name));report<<name<<"\n";};
    {
        Game coordinates;
        coordinates.s.at=ArchiveLiftLower;coordinates.s.chapter=3;
        const V lower=coordinates.worldPlayerAt();
        coordinates.s.at=ArchiveLiftUpper;coordinates.s.chapter=4;
        const V upper=coordinates.worldPlayerAt();
        check(horizontal(lower,upper)<.001f&&upper.y-lower.y>35.f,"The world overview aligns the upper station over the lower station");
        coordinates.s.at={0,0,FlightForeHatchZ};coordinates.s.chapter=1;
        check(length(coordinates.worldPlayerAt()-gangwayPoint(0,GangwayHatchZ))<.001f,
              "The ship player marker meets the shore gangway at the common hatch");
        coordinates.s.chapter=2;coordinates.s.at=dawnFerryPosition(2,0.f);
        check(length(coordinates.worldPlayerAt()-dawnFerryWorldPosition(0.f))<.001f,
              "The world overview aligns the Salt Sea berth with the ferry route");
    }
    {
        constexpr float lane = -7.f;
        check(nextShipDeck(ShipDeck::Lower,lane,-26.6f,lane,-26.4f)==ShipDeck::Ramp &&
              nextShipDeck(ShipDeck::Ramp,lane,-26.4f,lane,-26.6f)==ShipDeck::Lower,
              "The ship ramp can be entered and left on foot at the lower landing");
        check(nextShipDeck(ShipDeck::Ramp,lane,-16.6f,lane,-16.4f)==ShipDeck::Lookout &&
              nextShipDeck(ShipDeck::Lookout,lane,-16.4f,lane,-16.6f)==ShipDeck::Ramp &&
              shipDeckHeight(ShipDeck::Ramp,ShipRamp.fore)==shipDeckHeight(ShipDeck::Lookout,ShipRamp.fore),
              "The ramp meets the lookout in both directions at the same elevation");
        check(nextShipDeck(ShipDeck::Lower,0.f,-17.f,0.f,-14.f)==ShipDeck::Lower &&
              nextShipDeck(ShipDeck::Lookout,0.f,-14.5f,0.f,-14.f)==ShipDeck::Lookout &&
              shipDeckHeight(ShipDeck::Lookout,-14.f)>shipDeckHeight(ShipDeck::Lower,-14.f)+4.f,
              "The lower corridor and upper lookout occupy the same footprint at distinct elevations");
        check(!nextShipDeck(ShipDeck::Lookout,0.f,-16.15f,0.f,-16.35f) &&
              !nextShipDeck(ShipDeck::Ramp,-6.f,-20.f,-5.75f,-20.f) &&
              !nextShipDeck(ShipDeck::Lower,-5.4f,-20.f,-6.f,-20.f),
              "The lookout rail and ramp sides prevent unintended deck changes");
    }
    {
        Game lure;lure.start();lure.choose();
        std::erase_if(lure.enemies,[](const Enemy& enemy){return enemy.id!=0;});
        auto& guard=lure.enemies.front();
        lure.s.at=guard.at+V{0,0,-2.4f};
        lure.s.crew=1;lure.supportTimer=12.f;
        lure.trace.state=TraceState::Playing;lure.trace.at=guard.at+V{0,0,1.4f};
        lure.trace.frames={{0,lure.trace.at,0,true},{EchoLength,lure.trace.at+V{.5f,0,0},0,true}};
        lure.trace.moving=true;
        lure.step(.02f,{});
        check(guard.echoWindup&&guard.echoSpent&&std::cos(guard.yaw)>.95f,
              "Moving ship echo draws a nearby guard into a committed attack");
        for(int i=0;i<31;i++)lure.step(.02f,{});
        check(!guard.echoWindup&&guard.recovery>0&&lure.s.shield==100&&lure.s.hp==100,
              "The guard finishes the echo-facing attack without hitting a player behind it");
    }
    {
        Game ship;
        ship.start();ship.choose();
        ship.savePath=output.parent_path()/L"ship-lookout.save";
        ship.s.at={-7.f,0,-27.f};
        ship.enemies.clear();
        Input forward{};forward.forward=1.f;
        for(int i=0;i<132;i++)ship.step(.016f,forward);
        check(ship.s.shipDeck==ShipDeck::Lookout&&ship.s.at.y==ShipLookoutHeight&&ship.s.chapter==1,
              "Normal movement reaches the lookout without changing chapters");
        ship.remember();
        Game loaded;
        loaded.savePath=ship.savePath;
        check(loaded.resume()&&loaded.s.shipDeck==ShipDeck::Lookout&&loaded.s.at.y==ShipLookoutHeight,
              "Resuming a lookout save restores the upper deck");
        loaded.enemies.clear();
        forward.forward=-1.f;
        for(int i=0;i<133;i++)loaded.step(.016f,forward);
        check(loaded.s.shipDeck==ShipDeck::Lower&&loaded.s.at.y==0.f&&loaded.s.at.z<ShipRamp.aft,
              "Normal movement returns from the recorded upper deck to the lower landing");
        const auto legacyPath=output.parent_path()/L"ship-lookout-legacy.save";
        {
            std::ofstream legacy(legacyPath);
            legacy<<LegacySaveTag<<" 1 -7 -22 0 0 0 0 0 0 0 0 0 100 100\n";
        }
        loaded.savePath=legacyPath;
        check(loaded.resume()&&loaded.s.shipDeck==ShipDeck::Lower&&loaded.s.at.y==0.f&&
              loaded.s.at.z==-22.f&&!lowerShipRampBlocked(loaded.s.at.x,loaded.s.at.z)&&
              loaded.walk(loaded.s.at.x,loaded.s.at.z),
              "Old saves within the ramp footprint resume beside it on the lower deck");
    }
    {
        Game passage;passage.start();passage.choose();
        passage.s.at={0.f,0.f,38.6f};
        passage.s.order=1;passage.s.dead|=1u<<BridgeGuardId;
        std::erase_if(passage.enemies,[](const Enemy& e){return e.id!=5;});
        passage.enemies.front().hp=19.f;passage.enemies.front().stun=99.f;
        passage.s.hp=73.f;passage.s.shield=82.f;passage.lastHurt=passage.time;
        Input walk{};walk.forward=1.f;
        float biggestStep=0.f;
        for(int i=0;i<260&&passage.worldPlayerAt().z<GangwayShoreZ;i++){
            const V before=passage.worldPlayerAt();
            passage.step(.016f,walk);
            biggestStep=std::max(biggestStep,length(before-passage.worldPlayerAt()));
        }
        check(biggestStep<.22f,"Every gangway step has a continuous world-space position");
        check(passage.s.chapter==2&&passage.s.at.z>=GangwayShoreZ&&passage.s.hp==73.f&&passage.s.shield==82.f&&
              passage.s.shipWalkedAshore&&!passage.s.shipWindowSeen&&passage.objectiveRevision==1,
              "The player can walk from the ship to the salt shore without a health or shield reset");
        auto shoreGuard=std::find_if(passage.enemies.begin(),passage.enemies.end(),[](const Enemy& e){return e.id==8;});
        check(shoreGuard!=passage.enemies.end(),"Shore residents are present after walking ashore");
        shoreGuard->hp=21.f;
        walk.forward=-1.f;
        for(int i=0;i<180&&passage.s.chapter!=1;i++)passage.step(.016f,walk);
        check(passage.s.chapter==1&&passage.enemies.size()==1&&passage.enemies.front().hp==19.f,
              "Walking back aboard restores the resident guard at its previous health");
        walk.forward=1.f;
        for(int i=0;i<40&&passage.s.chapter!=2;i++)passage.step(.016f,walk);
        shoreGuard=std::find_if(passage.enemies.begin(),passage.enemies.end(),[](const Enemy& e){return e.id==8;});
        check(passage.s.chapter==2&&shoreGuard!=passage.enemies.end()&&shoreGuard->hp==21.f,
              "A second crossing preserves the shore residents as well");
        passage.savePath=output.parent_path()/L"ship-gangway.save";
        passage.s.at=gangwayPoint(.4f,-63.f);passage.remember();
        Game restored;restored.savePath=passage.savePath;
        check(restored.resume()&&restored.s.chapter==2&&
              length(restored.worldPlayerAt()-passage.worldPlayerAt())<.002f&&restored.grounded,
              "Resuming on the gangway restores its three-dimensional support surface");
        walk.forward=-1.f;
        for(int i=0;i<80&&restored.s.chapter!=1;i++)restored.step(.016f,walk);
        check(restored.s.chapter==1&&restored.s.at.z>38.f,
              "A player who resumes on the gangway can continue aboard");
    }
    {
        Game voyage;voyage.start(true);voyage.choose();
        voyage.preview=false;
        voyage.savePath=output.parent_path()/L"dawn-passage.save";
        voyage.s.ending=1;voyage.s.archive|=1<<2;
        voyage.s.at=voyage.locate(shoreStops()[10]);
        voyage.s.hp=73.f;voyage.s.shield=61.f;voyage.s.stamina=49.f;
        voyage.enemies.front().hp=29.f;
        voyage.interact(shoreStops()[10]);voyage.choose();
        check(voyage.s.chapter==2&&voyage.dawnPassagePending&&voyage.enemies.front().hp==29.f,
              "Boarding the ferry leaves the active region and its residents in place");
        Game savedVoyage;savedVoyage.savePath=voyage.savePath;
        check(savedVoyage.resume()&&savedVoyage.s.chapter==2&&!savedVoyage.dawnPassagePending&&
              horizontal(savedVoyage.s.at,voyage.s.at)<.001f,
              "Interrupting the passage resumes at the saved departure berth");
        voyage.crossDawn();
        check(voyage.s.chapter==3&&!voyage.enemies.empty()&&voyage.s.hp==73.f&&voyage.s.shield==61.f&&
              voyage.s.stamina==49.f&&horizontal(voyage.s.at,dawnFerryPosition(3,1.f))<1.4f,
              "The ferry reaches the Dawn berth and preserves player resources");
        check(savedVoyage.resume()&&savedVoyage.s.chapter==3&&!savedVoyage.dawnPassagePending,
              "Once the ferry docks the saved arrival replaces the departure");
        voyage.choose();
        voyage.enemies.front().hp=37.f;
        voyage.s.dawnChoice=1;
        voyage.s.at=voyage.locate(dawnStops()[9]);
        voyage.interact(dawnStops()[9]);voyage.choose();
        check(voyage.archivePassagePending&&voyage.s.chapter==3&&savedVoyage.resume()&&
              savedVoyage.s.chapter==3&&!savedVoyage.archivePassagePending&&horizontal(savedVoyage.s.at,voyage.s.at)<.001f,
              "Interrupting the lift restores the original landing");
        voyage.crossArchive();
        check(voyage.s.chapter==4&&!voyage.enemies.empty()&&voyage.s.hp==73.f&&voyage.s.shield==61.f&&
              voyage.s.stamina==49.f&&savedVoyage.resume()&&savedVoyage.s.chapter==4,
              "The Archive lift preserves player resources and commits its destination");
        const V lower=archiveLiftWorldPosition(0.f),upper=archiveLiftWorldPosition(1.f);
        const V halfway=archiveLiftWorldPosition(.5f);
        check(horizontal(lower,upper)<.001f&&upper.y-lower.y>32.f&&halfway.y>lower.y&&halfway.y<upper.y,
              "The lift has a single vertical path between both physical stops");
        voyage.choose();
        voyage.enemies.front().hp=43.f;
        voyage.interact(archiveStops()[0]);voyage.choose();voyage.crossArchive();
        check(voyage.s.chapter==3&&voyage.enemies.front().hp==37.f,
              "Returning through the lift preserves the Dawn residents");
        voyage.choose();
        voyage.interact(dawnStops()[0]);voyage.choose();voyage.crossDawn();
        check(voyage.s.chapter==2&&voyage.enemies.front().hp==29.f,
              "Returning on the ferry preserves the Salt Sea residents");
        voyage.choose();
        voyage.interact(shoreStops()[10]);voyage.choose();voyage.crossDawn();voyage.choose();
        voyage.interact(dawnStops()[9]);voyage.choose();voyage.crossArchive();
        check(voyage.s.chapter==4&&voyage.enemies.front().hp==43.f,
              "A second visit preserves the Archive residents too");
    }
    {
        Game service;service.start();service.choose();
        service.s.at={6.4f,0.f,-12.15f};
        service.enemies.clear();
        Input walk{};walk.forward=1.f;
        for(int i=0;i<95;i++)service.step(.016f,walk);
        check(service.s.at.z>-4.f&&!bit(service.s.crew,0)&&!service.walk(0.f,-8.1f)&&
              service.route()==&flightStops()[9],
              "The starboard passage reaches the reactor while the main gate is still locked");
        service.s.dead|=28u;
        service.s.at=service.locate(flightStops()[9]);
        service.interact(flightStops()[9]);service.choose();
        check(service.s.reactor&&!bit(service.s.crew,0)&&service.route()==&flightStops()[10],
              "The reactor can be restored before meeting Lin");
        service.s.at=service.locate(flightStops()[0]);
        service.interact(flightStops()[0]);
        check(service.talk.body.find(L"刚才是你合的闸")!=std::wstring::npos,
              "Lin acknowledges when the reactor was restored first");
        service.choose();
        check(service.canTrace()&&service.walk(0.f,-8.1f)&&service.s.reactor,
              "Recruiting Lin later still unlocks the echo and the original door");
    }
    Game test;test.savePath=output.parent_path()/L"test-checkpoint.save";
    check(std::wstring(shipOrderBridgeReply(0)).find(L"名单是谁签的")!=std::wstring::npos&&
          std::wstring(shipOrderBridgeReply(ShipOrderLogs)).find(L"时间戳")!=std::wstring::npos&&
          std::wstring(shipOrderBridgeReply(ShipOrderSigned)).find(L"等他把话说完")!=std::wstring::npos&&
          std::wstring(shipOrderBridgeReply(ShipOrderSealed)).find(L"让他先听")!=std::wstring::npos,
          "The live bridge exchange responds to collected evidence and the decision to share it");
    check(std::wstring(shipOrderArchiveReply(ShipOrderSigned)).find(L"广播我听完了")!=std::wstring::npos&&
          std::wstring(shipOrderArchiveReply(ShipOrderSealed)).find(L"拒绝的权利")!=std::wstring::npos&&
          std::wstring(shipOrderArchiveReply(ShipOrderLogs)).find(L"两份底稿")!=std::wstring::npos&&
          std::wstring(shipOrderArchiveReply(0)).find(L"绳子")!=std::wstring::npos,
          "The final confrontation follows the original ship testimony decision");
    {
        Game oldWitness;
        oldWitness.savePath=output.parent_path()/L"archive-old-testimony.save";
        {
            std::ofstream fixture(oldWitness.savePath);
            fixture<<LegacySaveTag<<" 4 0 -21 1 7 7 0 1 1 1 0 0 100 100 EchoRoutes1 "
                   <<(ShipOrderStarted|ShipOrderLogs|ShipOrderSealed)<<" 0 0 0";
        }
        check(oldWitness.resume()&&oldWitness.s.chapter==4&&
              std::wstring(shipOrderArchiveReply(oldWitness.s.side)).find(L"拒绝的权利")!=std::wstring::npos,
              "A legacy save reproduces the private testimony branch in the Archive");
    }
    {
        constexpr const wchar_t* missingLines[]={L"档案柜那页",L"没有投递回执",L"录音还没取回来",L"天线要是还有电"};
        constexpr const wchar_t* filmLines[]={L"档案柜",L"投递回执",L"救生舱",L"天线"};
        for(int missing=0;missing<4;missing++){
            Game evidence;evidence.start(true);evidence.choose();
            for(int i:{3,1,0,2})if(i!=missing){
                evidence.interact(shoreStops()[i]);evidence.choose();
            }
            evidence.interact(shoreStops()[4]);
            check(evidence.talk.body.find(missingLines[missing])!=std::wstring::npos&&!evidence.talk.second.empty(),
                  "Each valid set of three echoes unlocks both beacon choices and mentions the missing testimony");
            evidence.choose(missing%2!=0);
            check(evidence.s.ending==(missing%2?2:1)&&!evidence.visited(shoreStops()[missing]),
                  "Resolving the beacon leaves the fourth echo available");
            evidence.choose();
            check(std::wstring(evidence.beaconFilmLine()).find(filmLines[missing])!=std::wstring::npos,
                  "The resulting cutscene names the testimony that was left behind");
            evidence.interact(shoreStops()[9]);
            check(evidence.talk.body.find(L"我留了一个空轨")!=std::wstring::npos,
                  "The southern radio leaves room for missing testimony");
            evidence.choose();
            evidence.interact(shoreStops()[missing]);evidence.choose();
            check(countBits(evidence.s.echo)==4&&evidence.s.ending==(missing%2?2:1),
                  "Collecting the last echo after the beacon preserves the selected ending");
            evidence.interact(shoreStops()[9]);
            check(evidence.talk.body.find(L"四段原声都能回放")!=std::wstring::npos,
                  "The southern radio acknowledges the completed record on revisiting");
        }
    }
    test.start();test.choose();
    check(!test.walk(0,-8.5f),"First gate closed");
    for(int index=0;index<8;index++){
        const auto& p=flightStops()[index];test.s.at=test.locate(p);Input action{};action.interact=true;test.step(.016f,action);test.choose();
    }
    check(test.s.crew==255&&test.walk(0,-8.5f),"Eight crew and gate permission");
    test.s.at={0,0,-15};test.cast();
    check(test.spellDelay>0&&test.enemies.front().stun>1,"First-chapter time magic freezes enemy");
    test.guard=.31f;float hp=test.s.hp,old=test.enemies.front().hp;test.takeHit(test.enemies.front(),25);
    check(test.s.hp==hp&&test.enemies.front().hp<old,"Timed parry counterattack");
    test.s.at={0,0,2};
    for(auto& e:test.enemies)if(e.id>=2&&e.id<=4)test.hit(e,100,.2f);
    test.interact(flightStops()[9]);test.choose();
    check(test.objectiveRevision==1&&test.completedObjective==L"重启动力主机","Reactor completion emits a specific objective");
    check(test.s.reactor&&test.walk(0,17),"Reactor unlocks bridge");
    test.interact(flightStops()[10]);test.choose();
    const auto orderNotice=test.objectiveRevision;
    test.interact(flightStops()[10]);test.choose();
    check(test.objectiveRevision==orderNotice&&test.completedObjective==L"读取封锁令签名",
          "Reopening the bridge log does not emit a duplicate objective completion");
    {
        Game inquiry;inquiry.s=test.s;inquiry.rebuild();
        inquiry.savePath=output.parent_path()/L"ship-order.save";
        const auto& stops=shipOrderStops();
        check(inquiry.visible(stops[0])&&!inquiry.visible(stops[1])&&!inquiry.visible(stops[3]),
              "The optional closure inquiry starts after recruiting the first ally");
        inquiry.interact(stops[0]);inquiry.choose();
        inquiry.interact(stops[2]);inquiry.choose();
        inquiry.interact(stops[1]);
        check(!(inquiry.s.side&ShipOrderWardLog)&&inquiry.shipOrderRoute()==&stops[1],
              "The control receipt can come first while the ward recording requires a second input");
        inquiry.trace.state=TraceState::Playing;inquiry.trace.at=ShipOrderEchoPad;
        inquiry.interact(stops[1]);inquiry.choose();
        check(inquiry.shipOrderRoute()==&stops[3]&&inquiry.route()==&stops[3],
              "The echo unlocks the ward recording and the navigation switches to the relay");
        const Save evidence=inquiry.s;
        for(bool seal:{false,true}){
            inquiry.s=evidence;inquiry.rebuild();
            inquiry.interact(stops[3]);inquiry.choose(seal);
            Game restored;restored.savePath=inquiry.savePath;
            check(restored.resume()&&(restored.s.side&ShipOrderResult)==(seal?ShipOrderSealed:ShipOrderSigned)&&
                !restored.shipOrderRoute(),"The chosen release and both recordings persist on resume");
            restored.s.finalChoice=1;restored.archiveEpilogue();
            check(restored.talk.body.find(seal?L"闭舱时间写在展板上":L"播放一次余响号的原声")!=std::wstring::npos,
                  "The Archive epilogue reflects the closure inquiry choice");
        }
    }
    const auto bridgeGuard=std::find_if(test.enemies.begin(),test.enemies.end(),[](const Enemy& e){return e.id==BridgeGuardId;});
    check(bridgeGuard!=test.enemies.end(),"The first campaign still spawns its bridge custodian");
    test.hit(*bridgeGuard,500.f,.2f);
    check(test.bridge.shielded()&&bridgeGuard->hp==bridgeGuard->maxHp*BridgePhaseHealth,
        "Overshooting the first phase clamps damage at the clock shield");
    const float lockedHealth=bridgeGuard->hp;
    test.hit(*bridgeGuard,500.f,.2f);
    check(bridgeGuard->hp==lockedHealth,"A closed bridge shield absorbs further direct damage");
    test.s.at=bridgeLamp(0);test.sendPulse();
    check(test.bridge.lamps==1&&test.bridge.shielded(),"One bridge lamp leaves the shield active");
    test.s.at=bridgeLamp(1);test.pulseDelay=0;test.sendPulse();
    check(!test.bridge.shielded()&&(test.s.side&BridgeSignalRead),"Both pulse inputs disable the shield and keep the signature");
    test.hit(*bridgeGuard,500.f,.2f);
    const V window=test.locate(flightStops()[11]);
    test.s.at=window;test.remember();
    test.interact(flightStops()[11]);
    check(test.talk.body.find(L"请把门留开")!=std::wstring::npos,"The optional bridge signature appears in the exit dialogue");
    test.choose();
    check(test.shipRevealRequested&&!test.s.shipWindowSeen&&test.s.chapter==1&&length(test.s.at-window)<.001f,
        "The window requests an in-place cinematic without committing a viewing");
    Game windowSave;windowSave.savePath=test.savePath;
    check(windowSave.resume()&&!windowSave.s.shipWindowSeen&&!windowSave.s.shipWalkedAshore,
        "Leaving during the cinematic allows a later viewing from the last save");
    test.shipRevealRequested=false;test.finishShipWindow();
    check(windowSave.resume()&&windowSave.s.shipWindowSeen&&!windowSave.s.shipWalkedAshore&&windowSave.s.chapter==1,
        "Completing the cinematic persists the viewing while the player is still aboard");
    windowSave.interact(flightStops()[11]);windowSave.choose();
    check(!windowSave.shipRevealRequested,"Resuming after the viewing does not restart the cinematic");
    test.enemies.clear();test.yaw=0.f;
    Input leaveShip{};leaveShip.forward=1.f;
    for(int step=0;step<220&&!test.s.shipWalkedAshore;step++)test.step(.016f,leaveShip);
    check(test.s.chapter==2&&test.part()==0&&test.s.shipWindowSeen&&test.s.shipWalkedAshore,
        "Walking ashore after the window sequence connects both chapters");
    check(test.s.side&BridgeSignalRead,"Crossing to Salt Sea preserves the original bridge signature");
    {
        const auto& stops=shoreRadioStops();
        Game coast;
        coast.s=test.s;coast.rebuild();coast.savePath=output.parent_path()/L"shore-radio-test.save";
        check(coast.visible(stops[0])&&!coast.visible(stops[1])&&!coast.visible(stops[3])&&
            coast.route()==test.route(),"The new frequency is optional and keeps the original Salt Sea route");
        coast.interact(stops[0]);coast.choose();
        check(coast.visible(stops[2])&&coast.shoreRadioRoute()!=&stops[3],"Listening to the mast reveals both posts");
        coast.s.at=coast.locate(stops[2]);coast.time=ShoreRadioCycle*.15f+ShoreRadioCycle-1.57f;coast.sendPulse();
        check(!(coast.s.side&ShoreRadioTones)&&coast.pulseDelay<=.16f,"A pulse outside the receive window can be retried quickly");
        coast.cast();coast.pulseDelay=0;
        check(coast.shoreRadio.ready(1,coast.time)&&!(coast.s.side&ShoreRadioEast),
            "Time magic holds the window and still requires a pulse to record");
        coast.sendPulse();
        check((coast.s.side&ShoreRadioTones)==ShoreRadioEast&&coast.shoreRadioRoute()==&stops[1],
            "The eastern tone can be recorded before the western tone");
        Game resumed;resumed.savePath=coast.savePath;
        check(resumed.resume()&&(resumed.s.side&ShoreRadioTones)==ShoreRadioEast&&
            (resumed.s.side&BridgeSignalRead)&&!resumed.shoreRadio.held(1,resumed.time),
            "The recorded tone survives a save while the temporary spell resets");
        resumed.s.at=resumed.locate(stops[1]);resumed.time=ShoreRadioCycle*.72f;resumed.sendPulse();
        check(resumed.visible(stops[3])&&resumed.shoreRadioRoute()==&stops[3],
            "An ordinary on-beat pulse records the western tone and reveals the dock");
        for(const bool watch:{false,true}){
            Game reply;reply.savePath=coast.savePath;reply.s=resumed.s;reply.rebuild();
            reply.s.at=reply.locate(stops[3]);reply.interact(stops[3]);reply.choose(watch);
            Game saved;saved.savePath=reply.savePath;
            const uint32_t wanted=watch?ShoreRadioWatch:ShoreRadioPublic;
            check(saved.resume()&&(saved.s.side&ShoreRadioResult)==wanted&&!saved.shoreRadioRoute(),
                watch?"A private watch channel survives a reload":"A public relay survives a reload");
            saved.interact(stops[3]);
            check(saved.talk.second==L"问问后来的人"&&saved.talk.body.find(watch?L"值班":L"伞骨")!=std::wstring::npos,
                watch?"The dock remembers its night watch":"The dock already received its first public request");
            const uint32_t completedChoice=saved.s.side;
            saved.choose(true);
            check(saved.talk.title==L"第七码头 · 接通以后"&&
                saved.talk.body.find(watch?L"听筒":L"邻居")!=std::wstring::npos,
                "The dock follow-up reflects the saved channel choice");
            saved.choose();
            check(saved.talk.title==L"第七码头 · 换班单","The follow-up offers the next shift conversation");
            saved.choose(true);saved.choose();
            check(saved.talk.title==L"第七码头 · 一段约定"&&saved.talk.body.find(L"说不准")!=std::wstring::npos,
                "A return promise retains uncertainty about the arrival date");
            saved.choose();saved.interact(stops[3]);saved.choose(true);saved.choose(true);saved.choose(true);
            check(saved.talk.title==L"第七码头 · 回程的路"&&
                saved.talk.body.find(watch?L"备用听筒":L"伞骨")!=std::wstring::npos,
                "Asking for needs retains the selected channel's distinct response");
            saved.choose(true);
            check(saved.talk.title==L"第七码头 · 下一段路"&&saved.talk.body.find(saved.goal())!=std::wstring::npos&&
                saved.s.side==completedChoice,"The voyage link preserves completed choices and displays the current objective");
            saved.choose();saved.s.ending=1;saved.interact(shoreStops()[9]);
            check(saved.talk.body.find(watch?L"报平安":L"求助")!=std::wstring::npos,
                watch?"Private channel changes the coast archive":"Public channel changes the coast archive");
            saved.s.finalChoice=1;saved.archiveEpilogue();
            check(saved.talk.body.find(watch?L"接班人":L"修伞匠")!=std::wstring::npos,
                watch?"The watch line persists to the epilogue":"The public call persists to the epilogue");
        }
    }
    {
        Game alternative;alternative.start();alternative.choose();
        alternative.s.reactor=1;alternative.s.crew=1;alternative.s.dead=0x7fu;alternative.rebuild();
        auto& enemy=alternative.enemies.front();
        alternative.s.at={0,0,29.7f};
        alternative.hit(enemy,140.f,0);
        alternative.cast();
        check(!alternative.bridge.shielded()&&alternative.bridge.exposed>3.f&&enemy.hp<lockedHealth&&
            !(alternative.s.side&BridgeSignalRead),"Time magic opens a temporary route without awarding the lamp signature");
        alternative.s.at={0,0,12.f};
        for(int n=0;n<190;n++)alternative.step(.024f,{});
        check(alternative.bridge.shielded(),"A temporary shield opening expires");
        alternative.s.at={0,0,29.7f};alternative.guard=.3f;
        alternative.takeHit(enemy,20.f);
        check(!alternative.bridge.shielded()&&enemy.hp<lockedHealth-50.f,
            "Parrying is an additional live counter without requiring the two-lamp route");
        enemy.stun=0;enemy.pattern=BridgeLunge;enemy.attackBearing=PI;enemy.warning=.96f;enemy.charge=.009f;
        const V source=enemy.at;
        alternative.s.at={2.40f,0,30.7f};
        const float shield=alternative.s.shield;
        alternative.step(.016f,{});
        check(alternative.bridge.echoTimer>0&&alternative.s.shield==shield&&horizontal(enemy.at,source)>.45f,
            "Moving sideways evades the real lunge while still scheduling the second strike");
        const auto& echo=alternative.bridge;
        alternative.s.at=echo.echoOrigin+V{std::sin(echo.echoBearing)*3,0,std::cos(echo.echoBearing)*3};
        enemy.recovery=4.f;
        for(int n=0;n<40;n++)alternative.step(.021f,{});
        check(alternative.bridge.echoTimer<=0&&alternative.s.shield<shield,
            "Remaining inside the blue sector takes a delayed hit from the recorded origin");
        alternative.cast();
        if(alternative.bridge.shielded()){alternative.spellDelay=0;alternative.cast();}
        alternative.hit(enemy,500.f,.2f);
        check(bit(alternative.s.dead,BridgeGuardId)&&!(alternative.s.side&BridgeSignalRead),"The time and parry route can finish without the lamp record");
    }
    check(test.s.at.y>9,"Starting overlook has playable altitude");
    {
        Game early;early.s=test.s;early.rebuild();
        early.interact(shoreStops()[4]);early.end(2);
        check(!early.s.ending&&early.talk.title.empty(),"The beacon cannot commit before three memories");
        check(shoreBeaconLampLevel(1,0,BeaconCommitCue+.60f)>.99f&&
            shoreBeaconLampLevel(1,1,BeaconCommitCue+.60f)==0&&
            shoreBeaconLampLevel(2,0,BeaconCommitCue+1.f)>.99f&&shoreBeaconLampLevel(2,2,BeaconCommitCue+1.f)>.99f,
            "The local beacon stages its lamps while upload turns on the relay group");
    }
    Input jump{};jump.jump=true;test.step(.017f,jump);
    check(!test.grounded&&test.vy>0,"Vertical jump");
    test.vy=-1.0f;test.step(.017f,jump);
    check(test.gliding,"Aerial glide");
    check(terrain(14,16)>terrain(7,16)+4,"Climbable rise exists");
    for(int i:{1,3,2}){test.s.at=test.locate(shoreStops()[i]);test.interact(shoreStops()[i]);test.choose();}
    check(countBits(test.s.echo)==3&&test.part()==2,"Open world echoes in non-linear order");
    for(auto& e:test.enemies)test.hit(e,180,.2f);
    for(int i=0;i<2;i++){test.s.at=test.prism(i);test.pulseDelay=0;test.sendPulse();}
    test.s.at=test.locate(shoreStops()[5]);test.interact(shoreStops()[5]);test.choose();
    check(test.s.puzzle==3&&bit(test.s.relic,0),"Light stone puzzle and relic");
    auto before=test.s;
    test.s.at=test.locate(shoreStops()[4]);test.interact(shoreStops()[4]);test.choose(true);test.choose();
    check(test.s.ending==2,"Upload ending");
    {
        Game received;received.savePath=test.savePath;
        check(received.resume()&&received.s.ending==2&&received.s.echo==before.echo&&
            horizontal(received.s.at,test.s.at)<.01f&&received.route()==&shoreStops()[9],
            "Uploading preserves the shoreline, collected memories and next waypoint in the save");
        received.interact(shoreStops()[4]);received.choose(true);
        check(received.s.ending==2&&received.visited(shoreStops()[4])&&shoreBeaconLampLevel(2,0,-1.f)>.99f,
            "The resolved upload can be inspected without changing its stored state");
        received.interact(shoreStops()[9]);
        check(received.talk.body.find(L"上传的日期")!=std::wstring::npos,"The South Shore hears the uploaded date");
    }
    test.s=before;test.s.at=test.locate(shoreStops()[4]);test.interact(shoreStops()[4]);test.choose();test.choose();
    check(test.s.ending==1,"Local ending");
    test.interact(shoreStops()[9]);
    check(test.talk.body.find(L"最后一盏亮起")!=std::wstring::npos,"The South Shore hears from the independent lights");
    test.choose();
    Game restore;restore.savePath=test.savePath;
    check(restore.resume()&&restore.s.ending==1&&restore.s.archive==8&&restore.s.relic==1,"Save and reload including epilogue");
    test.start(true);test.choose();
    check(restore.resume()&&restore.s.ending==1,"Free exploration leaves campaign save intact");
    test.s.at=vaultPlate(0);
    Input recording{};recording.trace=true;
    test.step(.02f,recording);
    for(int i=0;i<120;i++)test.step(.02f,{});
    check(test.trace.state==TraceState::Playing&&test.onPlate(test.trace.at,0)&&!(test.s.side&VaultOpened),
          "Trace stays on first plate without unlocking it alone");
    Input across{};across.right=1;across.sprint=true;
    for(int i=0;i<70&&!test.onPlate(test.s.at,1);i++)test.step(.02f,across);
    for(int i=0;i<40;i++)test.step(.02f,{});
    check(test.s.side&VaultOpened,"Real movement and recorded position synchronize both plates");
    test.s.at=test.locate(sideStops()[2]);test.interact(sideStops()[2]);test.choose();
    check((test.s.side&VaultRead)&&test.visible(sideStops()[3]),"Recovering the passenger list unlocks the letter");
    test.s.at=test.locate(sideStops()[3]);test.interact(sideStops()[3]);test.choose(true);test.choose();
    check(test.s.reply==2,"Optional letter records the chosen recipient");
    Game replay;replay.start(true);replay.choose();
    V starting=replay.s.at;
    V mark{starting.x,floorAt(2,starting.x,starting.z+1.4f),starting.z+1.4f};
    replay.enemies={{mark,mark,8,160.f,160.f}};
    replay.enemies.front().stun=5.f;
    recording.attack=true;replay.step(.02f,recording);
    check(replay.enemies.front().hp==160&&replay.blade.phase==1&&replay.bladeContacts==0,
          "A light strike has a distinct anticipation before damage");
    for(int i=0;i<4;i++)replay.step(.02f,{});
    const float afterStrike=replay.enemies.front().hp;
    check(afterStrike<160&&replay.blade.impacted&&replay.bladeContacts==1,
          "Sword contact and the damage resolve in the same update");
    for(int i=0;i<126;i++)replay.step(.02f,{});
    check(afterStrike<160&&replay.enemies.front().hp<afterStrike&&replay.trace.state==TraceState::Playing,
          "Echo replays a real strike against an enemy");
    for(int i=0;i<125;i++)replay.step(.02f,{});
    check(replay.trace.state==TraceState::Idle&&replay.trace.cooldown>0,"Trace expires and enters cooldown");
    test.s.at=test.locate(sideStops()[1]);test.interact(sideStops()[1]);test.choose();
    for(int i=0;i<5;i++){
        const auto marker=courseRing(i);
        for(int step=0;step<325&&test.trial.next==i&&test.trial.active;step++){
            test.yaw=std::atan2(marker.x-test.s.at.x,marker.z-test.s.at.z);
            Input running{};running.forward=1;running.sprint=true;test.step(.02f,running);
        }
        check(test.trial.next==i+1,"Course ring "+std::to_string(i+1)+" reached through player input");
    }
    check(!test.trial.active&&test.s.bestTrial>0&&test.s.bestTrial<22000,"Finishing the route sets a personal best");
    test.choose();test.choose();check(test.trial.active&&test.trial.next==0,"Result panel offers immediate retry");
    test.cancelCourse();
    test.s.at=test.locate(sideStops()[4]);test.interact(sideStops()[4]);test.choose();
    const uint32_t deadBeforeArena=test.s.dead;
    for(int wave=1;wave<=3;wave++){
        check(test.arena.wave==wave&&test.arena.active,"Arena wave "+std::to_string(wave)+" spawned");
        for(auto& enemy:test.enemies)if(enemy.simulated)test.hit(enemy,500.f,0);
        for(int i=0;i<(wave==3?2:70);i++)test.step(.02f,{});
    }
    check(!test.arena.active&&test.s.bestArena>0&&test.s.dead==deadBeforeArena,"Arena records a clear without consuming world enemies");
    {
        Game isolation;
        isolation.preview=true;isolation.s.chapter=2;
        isolation.s.at=isolation.locate(sideStops()[4]);
        isolation.enemies.clear();
        Enemy harbor{isolation.s.at,isolation.s.at,HarborGuardFirst,88,88};
        harbor.simulated=true;harbor.stun=100.f;
        isolation.enemies.push_back(harbor);
        Enemy worldGuard{isolation.s.at,isolation.s.at,ArenaEnemyFirst,52,52};
        worldGuard.stun=100.f;
        isolation.enemies.push_back(worldGuard);
        isolation.beginArena();
        const auto untouched=[&]{
            return std::count_if(isolation.enemies.begin(),isolation.enemies.end(),[](const Enemy& enemy){
                return (enemy.id==HarborGuardFirst&&enemy.hp==88)||
                    (enemy.id==ArenaEnemyFirst&&!enemy.simulated&&enemy.hp==52);
            })==2;
        };
        check(isolation.arena.active&&untouched(),"Starting an arena preserves other encounter enemies and world guards");
        for(int wave=1;wave<=3;wave++){
            check(isolation.arena.wave==wave,"Other encounter enemies do not prevent arena wave advancement");
            for(auto& enemy:isolation.enemies)if(isArenaEnemy(enemy))enemy.hp=0;
            isolation.step(1.36f,{});
        }
        check(!isolation.arena.active&&untouched(),"Arena completion preserves other encounter enemies");
        const int ordinaryBest=isolation.s.bestArena;
        isolation.choose();
        isolation.s.at.x+=8.f;
        isolation.beginArena(true);
        check(isolation.arena.active&&isolation.arena.echoChallenge,"Echo retry can start away from the terminal inside the arena");
        for(int hit=0;hit<4;hit++)isolation.hit(isolation.enemies.back(),1.f,0.f,FinishSource::Echo);
        check(isolation.arena.echoHits==3,"Echo cooperation counts and caps actual replay damage");
        for(int wave=1;wave<=3;wave++){
            for(auto& enemy:isolation.enemies)if(isArenaEnemy(enemy))enemy.hp=0;
            isolation.step(1.36f,{});
        }
        check(!isolation.arena.active&&isolation.s.bestArena==ordinaryBest&&untouched(),
              "Echo completion keeps ordinary records and other encounter enemies intact");
    }
    test.choose();
    test.preview=false;test.remember();
    check(restore.resume()&&restore.s.bestArena==test.s.bestArena&&restore.s.bestTrial==test.s.bestTrial&&
          restore.s.side==test.s.side&&restore.s.reply==2,"Expanded save round trip");
    const auto legacy=output.parent_path()/L"legacy-echo-test.save";
    {std::ofstream fixture(legacy);fixture<<"SilentDriftDesktop1 2 0 -35 1 0 0 0 0 0 0 0 0 100 100";}
    restore.savePath=legacy;
    check(restore.resume()&&restore.s.chapter==2&&restore.s.side==0&&restore.s.bestTrial==0,"Previous desktop save remains readable");
    check(restore.s.partialPlayTime&&restore.s.playSeconds==0,"Legacy saves show an unknown historical play time");
    const auto priorSave=restore.saveRevision;
    restore.s.hp=82;restore.s.playSeconds=127;restore.remember();
    check(restore.saveRevision==priorSave+1,"A successful checkpoint write emits one save notification");
    restore.preview=true;restore.remember();restore.preview=false;
    check(restore.saveRevision==priorSave+1,"Preview checkpoints do not emit a persistent save notification");
    {
        std::ifstream current(legacy);
        std::string header;unsigned version=0;
        check(bool(current>>header>>version)&&header==SaveTag&&version==SaveVersion&&restore.resume()&&restore.s.hp==82&&
              restore.s.playSeconds==127&&restore.s.partialPlayTime,
              "An old checkpoint migrates on its next save and retains the current game state");
        Game backup;backup.savePath=legacy;backup.savePath+=L".legacy";
        check(backup.resume()&&backup.s.chapter==2&&backup.s.hp==100,
              "The legacy checkpoint is copied before migration");
        std::istringstream future("SilentDriftSave 9000 2");
        check(!readSaveHeader(future),"A future save format is not interpreted as the current payload");
    }
    Game duel;duel.start();duel.choose();
    duel.s.at={0,0,27};duel.s.crew=1;duel.s.reactor=1;duel.s.order=1;duel.rebuild();
    std::erase_if(duel.enemies,[](const Enemy& e){return !e.boss;});
    auto& boss=duel.enemies.front();
    duel.hit(boss,132,.03f);
    for(int i=0;i<78&&boss.charge<=0;i++)duel.step(.02f,{});
    check(duel.bridge.shielded()&&boss.charge>0&&
        (boss.pattern==BridgeSweep||boss.pattern==BridgeLunge),"The bridge shield phase telegraphs its locked attack");
    duel.s.shield=72;
    boss.charge=.035f;duel.dash=.21f;
    duel.step(.02f,{});duel.step(.02f,{});
    check(duel.precision>0&&duel.s.shield>=72&&duel.bridge.echoTimer>0,
        "A timed dodge grants precision while the bridge attack still leaves an echo");
    Game dawn;
    dawn.savePath=output.parent_path()/L"eleventh-checkpoint.save";
    dawn.start(true);dawn.choose();
    check(!dawn.visible(shoreStops()[10]),"Ferry is locked before the shore ending and receiver");
    dawn.s.ending=1;dawn.s.archive=1<<2;
    dawn.s.at=dawn.locate(shoreStops()[10]);dawn.interact(shoreStops()[10]);dawn.choose();dawn.crossDawn();dawn.choose();
    check(dawn.s.chapter==3&&dawn.route()==&dawnStops()[1]&&!dawn.walk(0,74),"Campaign ferry opens new chapter with tower gate closed");
    const V ward=dawn.locate(dawnStops()[1]);
    for(int step=0;step<250&&horizontal(dawn.s.at,ward)>2.5f;step++){
        dawn.yaw=std::atan2(ward.x-dawn.s.at.x,ward.z-dawn.s.at.z);
        Input go{};go.forward=1;dawn.step(.02f,go);
    }
    Input engage{};engage.interact=true;dawn.step(.020f,engage);dawn.choose();
    check(dawn.s.dawn&DawnWardOpen,"Reach the hospital through movement and receive the wiring map");
    dawn.s.at=dawn.locate(dawnStops()[2]);dawn.interact(dawnStops()[2]);
    check(dawn.talk.title.empty()&&!(dawn.s.dawn&DawnWest),"The west pump requires the two local guards");
    for(auto& enemy:dawn.enemies)if(enemy.id>=12&&enemy.id<=15)dawn.hit(enemy,500,0);
    dawn.interact(dawnStops()[2]);dawn.choose();
    check(dawn.westCharge==DawnWestChargeTime&&!(dawn.s.dawn&DawnWest)&&dawn.route()==&dawnStops()[10],
        "The west pump primes the line and points to the breaker");
    for(int step=0;step<290;step++)dawn.step(.04f,{});
    dawn.s.at=dawn.locate(dawnStops()[10]);dawn.sendPulse();
    check(!dawn.westCharge&&!(dawn.s.dawn&DawnWest)&&dawn.route()==&dawnStops()[2],
        "An expired charge does not lock the west pump and can be retried");
    dawn.s.at=dawn.locate(dawnStops()[2]);dawn.interact(dawnStops()[2]);dawn.choose();dawn.pulseDelay=0;
    const V breaker=dawn.locate(dawnStops()[10]);
    for(int step=0;step<100&&horizontal(dawn.s.at,breaker)>1.8f;step++){
        dawn.yaw=std::atan2(breaker.x-dawn.s.at.x,breaker.z-dawn.s.at.z);
        Input go{};go.forward=1;dawn.step(.02f,go);
    }
    Input feedPulse{};feedPulse.pulse=true;dawn.step(.02f,feedPulse);
    check((dawn.s.dawn&DawnWest)&&dawn.westCharge==0&&dawn.route()==&dawnStops()[3],
        "Ordinary movement and a live pulse at the breaker lock the west feeder");
    dawn.s.at=dawnPlate(0);dawn.grounded=true;dawn.yaw=0;
    Input dawnTrace{};dawnTrace.trace=true;dawn.step(.02f,dawnTrace);
    for(int i=0;i<122;i++)dawn.step(.02f,{});
    for(int i=0;i<75&&!dawn.onDawnPlate(dawn.s.at,1);i++)dawn.step(.02f,across);
    for(int i=0;i<37;i++)dawn.step(.02f,{});
    check(dawn.s.dawn&DawnEastAligned,"Recorded echo and real player input synchronize the east sluice");
    dawn.s.at=dawn.locate(dawnStops()[3]);dawn.interact(dawnStops()[3]);dawn.choose();
    check((dawn.s.dawn&DawnBothPumps)==DawnBothPumps&&dawn.route()==&dawnStops()[4],"Both independent pump quests connect to the next act");
    for(auto& enemy:dawn.enemies)if(enemy.id>=16&&enemy.id<=19)dawn.hit(enemy,500,0);
    dawn.s.at=dawn.locate(dawnStops()[4]);dawn.interact(dawnStops()[4]);dawn.choose();
    check(dawn.walk(0,80)&&(dawn.s.dawn&DawnLinked),"Clearing the link unlocks the tower approach");
    dawn.s.at=dawn.locate(dawnStops()[5]);dawn.interact(dawnStops()[5]);dawn.choose();
    auto& regulator=dawn.enemies.back();
    check(regulator.id==RegulatorId&&(dawn.s.dawn&DawnFight),"Tower starts distinct regulator encounter");
    dawn.hit(regulator,500,0);dawn.hit(regulator,500,0);
    check(dawn.regulatorShielded()&&regulator.hp>0&&regulator.hp<regulator.maxHp,"Regulator phase cannot be bypassed by overkill");
    for(int p=0;p<2;p++){dawn.s.at=dawnPrism(p);dawn.pulseDelay=0;dawn.sendPulse();}
    check((dawn.s.dawn&DawnPrisms)==DawnPrisms&&!dawn.regulatorShielded(),"Both pulse switches break the shield");
    dawn.preview=false;
    dawn.hit(regulator,170,0);
    check((dawn.s.dawn&DawnOverload)&&regulator.hp==regulator.maxHp*DawnOverloadHealth,
        "A large hit cannot skip the overload threshold");
    {
        Game reloadedOverload;reloadedOverload.savePath=dawn.savePath;
        check(reloadedOverload.resume()&&(reloadedOverload.s.dawn&DawnOverload)&&!reloadedOverload.regulator.echoTimer&&
            reloadedOverload.enemies.back().id==RegulatorId&&reloadedOverload.enemies.back().hp==regulator.hp,
            "Reload restores the overload health gate without a stale attack");
    }
    dawn.s.at={0,floorAt(3,0,82),82};
    for(int i=0;i<105&&regulator.charge<=0;i++)dawn.step(.02f,{});
    check(regulator.pattern==DawnTripleScan&&regulator.charge>0,"Final phase telegraphs three lanes");
    const float gapBearing=regulator.attackBearing+dawnScanLayout(DawnReturnScan).headings[1];
    dawn.s.at=regulator.at+V{std::sin(gapBearing)*8.3f,0,std::cos(gapBearing)*8.3f};
    dawn.s.at.y=floorAt(3,dawn.s.at.x,dawn.s.at.z);
    const float oldShield=dawn.s.shield;
    for(int i=0;i<74&&dawn.regulator.echoTimer<=0;i++)dawn.step(.02f,{});
    check(dawn.regulator.echoTimer>0&&dawn.s.shield>=oldShield,"The gap between the orange lanes is safe during the first scan");
    for(int i=0;i<42;i++)dawn.step(.02f,{});
    check(dawn.regulator.echoTimer<=0&&dawn.s.shield<oldShield,"A delayed blue lane crosses the former gap and hits if the player stays");
    dawn.hit(regulator,500,0);
    check(!dawn.regulator.echoTimer&&horizontal(dawn.regulator.shutdownAt,regulator.at)<.01f&&dawn.s.dawnChoice==0,
        "Shutdown stops future scans and leaves the final allocation to the player");
    for(int allocation:{1,2}){
        int initial=0,settled=0;
        for(int station=0;station<DawnStationCount;station++){
            if(dawnStationLevel(allocation,station,0.f)>.235f)initial++;
            if(dawnStationLevel(allocation,station,DawnAllocationDistrict)>.235f)settled++;
        }
        check(initial==0&&settled==dawnStationsPowered(allocation)&&settled==(allocation==1?8:46),
            "Each branch settles at the station count shown in its dialogue");
    }
    const Save endingCheckpoint=dawn.s;
    dawn.s.at=dawn.locate(dawnStops()[5]);dawn.interact(dawnStops()[5]);dawn.choose(true);dawn.choose();
    check(dawn.s.dawnChoice==2,"Distributed ending resolves the chapter");
    dawn.s.at=dawn.locate(dawnStops()[1]);dawn.interact(dawnStops()[1]);
    check(dawn.talk.body.find(L"并到一层")!=std::wstring::npos,"Shared distribution changes the hospital follow-up");
    dawn.choose();
    dawn.s=endingCheckpoint;
    dawn.s.at=dawn.locate(dawnStops()[5]);dawn.interact(dawnStops()[5]);dawn.choose();dawn.choose();
    check(dawn.s.dawnChoice==1,"Hospital-first ending resolves the chapter");
    dawn.s.at=dawn.locate(dawnStops()[6]);dawn.interact(dawnStops()[6]);
    check(dawn.talk.body.find(L"三十八站")!=std::wstring::npos,"Hospital priority changes the watch pavilion follow-up");
    dawn.choose();
    dawn.remember();
    Game reloaded;reloaded.savePath=dawn.savePath;
    check(reloaded.resume()&&reloaded.s.chapter==3&&reloaded.s.dawnChoice==1&&bit(reloaded.s.dead,RegulatorId),
          "Third chapter flags and ending round-trip through save");
    dawn.s.at=dawn.locate(dawnStops()[0]);dawn.interact(dawnStops()[0]);dawn.choose();dawn.crossDawn();dawn.choose();
    check(dawn.s.chapter==2&&dawn.s.ending==1&&dawn.s.dawnChoice==1&&dawn.visible(shoreStops()[10]),
          "Return ferry preserves both endings and re-entry");
    const auto lastSave=output.parent_path()/L"last-day-checkpoint.save";
    {
        std::ofstream fixture(lastSave);
        fixture<<"SilentDriftDesktop1 3 7 91 3 7 12 0 2 1 1 0 2093056 100 100 "
            <<"EchoRoutes1 7 2 14000 35000 Eleventh1 511 3 2";
    }
    Game last;last.savePath=lastSave;
    const auto& sites=archiveStops();
    check(last.resume()&&last.s.finalArc==0&&last.s.dawnChoice==2&&last.route()==&dawnStops()[9],
          "Previous Morning Belt save unlocks the final elevator without migration");
    last.s.dawnChoice=0;last.interact(dawnStops()[9]);
    check(last.talk.title.empty()&&!last.visible(dawnStops()[9]),"Final elevator requires the power allocation");
    last.s.dawnChoice=2;last.interact(dawnStops()[9]);last.choose();last.crossArchive();last.choose();
    check(last.s.chapter==4&&!last.walk(0,59)&&last.route()==&sites[1],"Campaign elevator enters the archive with gate closed");
    const V lobby=last.locate(sites[1]);
    for(int i=0;i<130&&horizontal(last.s.at,lobby)>2.6f;i++){
        last.yaw=std::atan2(lobby.x-last.s.at.x,lobby.z-last.s.at.z);
        Input move{};move.forward=1;last.step(.02f,move);
    }
    last.step(.02f,engage);
    check(last.talk.first==L"亲手拆开信封"&&last.talk.body.find(L"重置钥匙")==std::wstring::npos,
        "Arriving at the lobby leaves the contents of the envelope sealed");
    last.choose(true);
    check(last.talk.title==archiveDocket(2).title&&last.talk.body.find(L"四十六条")!=std::wstring::npos&&
        !(last.s.finalArc&ArchiveConsent)&&last.route()==&sites[1],"Inspecting shared allocation leaves the main objective untouched");
    last.choose();
    last.choose();
    check(last.s.finalArc&ArchiveConsent,"Reach the lobby with movement and read the signed consent");
    Game consentReload;consentReload.savePath=lastSave;
    check(consentReload.resume()&&(consentReload.s.finalArc&ArchiveConsent)&&consentReload.s.dawnChoice==2,
        "Opening the original commits consent and the earlier allocation to the existing save");
    consentReload.s.at=consentReload.locate(sites[1]);consentReload.interact(sites[1]);
    check(consentReload.talk.first==L"合上同意书"&&consentReload.talk.body.find(L"重置钥匙")!=std::wstring::npos,
        "The unlocked original can be reread after loading");
    consentReload.s.dawnChoice=1;consentReload.choose(true);
    check(consentReload.talk.title==archiveDocket(1).title&&consentReload.talk.body.find(L"三十八站")!=std::wstring::npos,
        "The hospital-priority docket retains the backup stations in its record");
    last.s.at=last.locate(sites[3]);last.interact(sites[3]);
    check(last.talk.title.empty()&&!(last.s.finalArc&ArchiveEast),"Witness mast requires clearing its own guards");
    for(int index:{3,2}){
        const int first=index==3?23:21;
        for(Enemy& enemy:last.enemies)if(enemy.id==first||enemy.id==first+1)last.hit(enemy,260,0);
        last.s.at=last.locate(sites[index]);last.interact(sites[index]);
        check(last.talk.first==(index==3?L"去校时盘":L"去第一枚蓝纹")&&!last.walk(0,59),
            "Clearing guards leaves the route-specific apparatus and closed gate");
        last.choose();
        if(index==3){
            Input clock{};clock.spell=true;
            last.s.at=archiveClockPad();last.spellDelay=0;
            last.time=ArchiveDialPeriod*.10f;last.step(.018f,clock);
            check(!last.archiveMastReady(1)&&last.spellDelay<=0,"Casting outside the marked arc leaves the clock running and allows retry");
            last.time=ArchiveDialPeriod*.42f;last.step(.018f,clock);
            const float locked=last.archiveMast.phase(last.time);
            check(last.archiveMastReady(1)&&locked>=ArchiveDialOpen,"Casting in the gold arc locks the reading");
            for(int i=0;i<183;i++)last.step(.020f,{});
            check(!last.archiveMastReady(1)&&!(last.s.finalArc&ArchiveEast),"The east reading expires if the player doesn't collect it");
            last.time=ArchiveDialPeriod*2.42f;last.step(.018f,clock);
            const V dest=last.locate(sites[index]);
            for(int i=0;i<85&&horizontal(last.s.at,dest)>2.2f;i++){
                last.yaw=std::atan2(dest.x-last.s.at.x,dest.z-last.s.at.z);
                Input move{};move.forward=1;last.step(.018f,move);
            }
            last.step(.018f,engage);
            check(last.archiveMastReady(1)&&last.talk.first==L"把证词写入控制环",
                "The player can reach the east reader in time on foot and open the original");
        }else{
            const auto& posts=archiveEchoPosts();
            Input record{};record.trace=true;
            last.s.at=posts[1];last.step(.016f,record);
            for(int i=0;i<300;i++)last.step(.02f,{});
            check(!last.archiveMastReady(0)&&last.archiveMast.echoSamples==0,
                "Recording only the second sound post cannot authenticate the archive");
            for(int i=0;i<380&&last.trace.cooldown>0;i++)last.step(.022f,{});
            last.s.at=posts[0];last.step(.016f,record);
            for(int i=0;i<55&&horizontal(last.s.at,posts[1])>.36f;i++){
                last.yaw=std::atan2(posts[1].x-last.s.at.x,posts[1].z-last.s.at.z);
                Input move{};move.forward=1;last.step(.018f,move);
            }
            check(last.trace.state==TraceState::Recording&&last.archiveMast.echoSamples==0,
                "The player's recording can traverse both sound posts, which read only on replay");
            for(int i=0;i<210&&!last.archiveMastReady(0);i++)last.step(.018f,{});
            check(last.archiveMastReady(0)&&!(last.s.finalArc&ArchiveWest),"A replay in order restores the west original without transmitting it");
            last.s.at=last.locate(sites[index]);last.step(.018f,engage);
        }
        check(last.talk.body.find(index==3?L"四十六个站":L"封好的信")!=std::wstring::npos,
              index==3?"Prior power allocation changes east mast dialogue":"Prior letter changes west mast dialogue");
        last.choose();
    }
    check(last.walk(0,59)&&last.route()==&sites[4],"Masts can be enabled in reverse order and open the control ring");
    Game openRing;openRing.savePath=lastSave;
    check(openRing.resume()&&openRing.walk(0,59)&&openRing.route()==&sites[4]&&
        !openRing.archiveMastActive(0)&&!openRing.archiveMastActive(1),"Completed mast routes and passage survive loading");
    last.s.at=last.locate(sites[5]);last.interact(sites[5]);last.choose();
    check(last.s.finalRecords==1,"Optional archive record is saved");
    last.s.at=last.locate(sites[4]);last.interact(sites[4]);last.choose();
    Enemy& captain=last.enemies.back();
    check(captain.id==CaptainId&&(last.s.finalArc&ArchiveDuel)&&!last.visible(sites[7]),"Duel starts before the epilogue unlocks");
    last.hit(captain,700,0);last.hit(captain,700,0);
    check(last.captainShielded()&&captain.hp==captain.maxHp*.65f,"Mirror seal cannot be bypassed by direct damage");
    Game during;during.savePath=lastSave;
    check(during.resume()&&during.captainShielded()&&during.enemies.back().hp==captain.hp,
          "Reloading at a phase checkpoint restores the sealed duel");
    last.s.at={0,floorAt(4,0,69),69};last.grounded=true;
    for(int i=0;i<110&&!(captain.charge>0&&captain.charge<=.23f);i++)last.step(.02f,{});
    check(captain.pattern==4&&captain.charge>0&&captain.charge<=.23f,"Sealed captain presents a timed guard window");
    Input bladeGuard{};bladeGuard.parry=true;
    last.step(.02f,bladeGuard);
    for(int i=0;i<15&&last.captainShielded();i++)last.step(.02f,{});
    check((last.s.finalArc&ArchiveBroken)&&last.precision>0&&!last.captainShielded(),
          "K timing through gameplay input breaks the mirror seal");
    last.hit(captain,700,0);
    check((last.s.finalArc&ArchiveLast)&&captain.hp==captain.maxHp*.31f,"Third phase starts even on overkill damage");
    for(int i=0;i<110&&captain.charge<=0;i++)last.step(.02f,{});
    check(captain.charge>0&&(captain.pattern==5||captain.pattern==6),"Last phase telegraphs new thrust or sweeping pattern");
    last.hit(captain,700,0);
    check(bit(last.s.dead,CaptainId)&&last.part()==3&&!last.visible(sites[7]),"Captain defeat opens the decision, not the epilogue");
    const Save fork=last.s;
    last.s.at=last.locate(sites[4]);last.interact(sites[4]);last.choose();last.choose();
    check(last.s.finalChoice==1&&during.resume()&&during.s.finalChoice==1&&during.s.finalRecords==1,
          "Ending one and optional archive survive reload");
    last.s=fork;last.s.at=last.locate(sites[4]);last.interact(sites[4]);last.choose(true);last.choose();
    last.s.at=last.locate(sites[7]);last.interact(sites[7]);
    last.choose(true);
    check(last.s.finalChoice==2&&last.talk.body.find(L"四十六站")!=std::wstring::npos&&
          last.talk.body.find(L"等船的人读完了信")!=std::wstring::npos&&last.talk.body.find(L"名字和日期")!=std::wstring::npos,
          "Ending two epilogue reflects all previous decisions");
    last.choose();last.s.at=last.locate(sites[0]);last.interact(sites[0]);last.choose();last.crossArchive();last.choose();
    check(last.s.chapter==3&&last.s.finalChoice==2&&last.route()==&dawnStops()[9],"Postgame exploration can return to the harbor");
    last.interact(dawnStops()[9]);last.choose();last.crossArchive();last.choose();
    check(last.s.chapter==4&&last.s.finalChoice==2&&last.route()==&sites[7]&&last.enemies.empty(),
          "Postgame elevator reentry preserves the completed world");
    last.s.at=last.locate(sites[7]);last.interact(sites[7]);last.choose();
    check(last.archiveFarewellRequested&&!last.route()&&during.resume()&&
        (during.s.finalArc&ArchiveEpilogueSeen)&&!during.route()&&!during.archiveFarewellRequested,
        "The first farewell commits completion without leaving playback pending on reload");
    const uint32_t returnArchive=last.s.finalArc;
    const uint32_t returnRecords=last.s.finalRecords;
    for(int destination:{3,4}){
        const auto& dock=returnBoatStops()[last.s.chapter-3];
        last.s.at=last.locate(dock);last.interact(dock);last.choose();
        check(last.returnBoatRequested&&last.s.chapter==destination&&last.s.finalArc==returnArchive&&
            last.s.finalRecords==returnRecords&&last.s.finalChoice==2&&during.resume()&&during.s.chapter==destination&&
            during.s.finalArc==returnArchive&&during.s.finalRecords==returnRecords&&during.s.finalChoice==2&&
            !during.returnBoatRequested,"Return boat saves the landing and preserves evidence and the ending in either direction");
        last.choose();
    }
    const auto& letterPosts=archiveLetterStops();
    check(last.visible(letterPosts[0])&&!last.visible(letterPosts[1])&&!last.archiveLettersRoute(),
          "Postgame letters remain optional until picked up in the Archive");
    last.interact(letterPosts[0]);last.choose();
    check((last.s.finalArc&ArchiveLettersTaken)&&last.route()==&returnBoatStops()[1]&&during.resume()&&
        during.route()==&returnBoatStops()[1],"Unsent testimony and its waypoint survive reload");
    const Save unsent=last.s;
    for(int first:{1,2}){
        last.s=unsent;last.rebuild();last.crossReturnBoat();last.choose();
        for(int index:{first,3-first}){last.interact(letterPosts[index]);last.choose();}
        check((last.s.finalArc&ArchiveBothReplies)==ArchiveBothReplies&&last.route()==&returnBoatStops()[0],
              "Both sites can stamp the two letters in either order");
        last.crossReturnBoat();last.choose();
        check(last.route()==&letterPosts[0],"Letters point to the Archive desk after the return trip");
        last.interact(letterPosts[0]);last.choose();
        check((last.s.finalArc&ArchiveLettersSealed)&&!last.route()&&during.resume()&&
            (during.s.finalArc&ArchiveLettersSealed)&&during.s.finalChoice==2,
            "Sealing both letters survives reload and restores free exploration");
    }
    last.beginArchivePreview();last.choose();
    check(last.preview&&last.s.finalChoice==0&&during.resume()&&during.s.finalChoice==2,
          "Finale preview leaves campaign progress in place");
    const auto coastPath=output.parent_path()/L"tide-routes-checkpoint.save";
    Game coast;coast.start(true);coast.choose();coast.preview=false;coast.savePath=coastPath;
    const auto& posts=tideStops();
    check(coast.visible(posts[0])&&!coast.visible(posts[1])&&!coast.tideTravelReady(posts[0]),
          "Post office is discoverable before its missions and travel open");
    const auto usePost=[&](int i){
        coast.s.at=coast.locate(posts[i]);coast.grounded=true;coast.vy=0;
        coast.step(.02f,engage);coast.choose();
    };
    usePost(0);
    check((coast.s.tideFlags&TideOpened)&&coast.visible(posts[1])&&coast.tideTravelReady(posts[0])&&!coast.visible(posts[3]),
          "Accepting the three routes opens their starts and first dock");
    usePost(1);
    check(coast.tide.escort&&coast.tide.leg==1,"Escort starts from the white stone post");
    check(!coast.tideTravel(posts[0]),"Cannot fast travel during the escort");
    coast.s.at.x+=45.f;coast.step(.02f,{});
    check(!coast.tideActive()&&!(coast.s.tideFlags&TideDelivered),"Abandoning the escort permits a clean retry");
    usePost(1);
    const auto moveToward=[&](V aim){
        Input run{};const V d=aim-coast.s.at;
        if(std::hypot(d.x,d.z)>2.2f){
            coast.yaw=std::atan2(d.x,d.z);run.forward=1;run.holdJump=true;
        }
        coast.step(.02f,run);
    };
    for(int i=0;i<400&&!coast.tide.ambush;i++)moveToward(coast.tide.courier);
    check(coast.tide.ambush&&coast.tide.leg==2,"Player movement follows the courier to the timed ambush");
    for(int i=0;i<44;i++)coast.step(.02f,{});
    check(coast.tide.integrity<100.f,"Living raiders put the courier light under pressure");
    for(auto& e:coast.enemies)if(e.id>=TideRaidersFirst&&e.id<=TideRaidersLast)coast.hit(e,300,0);
    for(int i=0;i<500&&coast.tide.escort;i++)moveToward(coast.tide.courier);
    check(!coast.tideActive()&&(coast.s.tideFlags&TideDelivered)&&coast.visible(posts[7])&&coast.tideTravelReady(posts[7]),
          "Clearing the ambush and following the courier unlocks White Stone berth");
    coast.choose();
    usePost(2);
    check((coast.s.tideFlags&TideReceiver)&&coast.visible(posts[3]),"Receiving station exposes the colored relay sites");
    const auto tune=[&](int i){
        coast.s.at=coast.locate(posts[i]);coast.pulseDelay=0;
        Input pulse{};pulse.pulse=true;coast.step(.02f,pulse);
    };
    tune(3);
    check(coast.s.tideTones==0&&coast.status.find(L"琥珀")!=std::wstring::npos,"Out-of-order pulse yields a useful clue");
    tune(4);tune(3);
    Game midway;midway.savePath=coastPath;
    check(midway.resume()&&midway.s.tideTones==2&&midway.visited(posts[4]),"Partial relay sequence survives a reload");
    tune(5);coast.choose();
    check(coast.s.tideTones==3&&coast.tideTravelReady(posts[2]),"Three real F inputs complete the frequency chain");
    usePost(6);
    coast.lastHurt=-15;
    check(coast.tide.flight&&std::abs(coast.yaw-PI*.5f)<.001f,"Flight platform aligns the player with the wind route");
    Input launch{};launch.jump=true;launch.forward=1;
    coast.step(.02f,launch);
    Input travel{};travel.forward=1;
    for(int i=0;i<17;i++)coast.step(.02f,travel);
    coast.step(.02f,launch);
    check(coast.gliding,"Second midair jump deploys the wings");
    for(int i=0;i<200&&coast.tide.flight;i++){
        const V next=tideWind(coast.tide.gate)-coast.s.at;
        coast.yaw=std::atan2(next.x,next.z);
        coast.step(.02f,travel);
    }
    check((coast.s.tideFlags&TideAirborne)&&coast.tideCompleted()==3&&coast.tideTravelReady(posts[6]),
          "A continuous real-input flight reaches all three gates and unlocks the North Coast");
    coast.choose();
    coast.s.at=coast.locate(posts[0]);coast.grounded=true;
    coast.interact(posts[0]);coast.choose(true);coast.choose();
    check(coast.s.tideChoice==2&&midway.resume()&&midway.s.tideChoice==2&&midway.tideCompleted()==3,
          "The coast broadcast decision and all three routes persist");
    coast.lastHurt=coast.time;check(!coast.tideTravel(posts[7]),"Fast travel is unavailable just after taking damage");
    coast.lastHurt=-100;
    check(coast.tideTravel(posts[7])&&horizontal(coast.s.at,coast.locate(posts[7]))<.001f&&
          midway.resume()&&horizontal(midway.s.at,midway.locate(posts[7]))<.001f,
          "Fast travel safely moves and saves at the unlocked berth");
    coast.s.chapter=4;coast.s.finalChoice=1;coast.archiveEpilogue();
    check(coast.talk.body.find(L"白石居民")!=std::wstring::npos,"Campaign epilogue reflects the coast decision");
    coast.beginTidePreview();
    check(coast.preview&&coast.s.tideFlags==0&&midway.resume()&&midway.s.tideChoice==2,
          "Tide Routes preview leaves campaign save isolated");
    Game water;water.start(true);water.choose();water.preview=false;
    water.savePath=output.parent_path()/L"well-checkpoint.save";
    const auto& wellSites=wellStops();
    check(!water.visible(wellSites[1])&&!water.visible(wellSites[2]),"Well discovery reveals source and gate");
    water.s.at=water.locate(wellSites[0]);water.step(.02f,engage);water.choose();
    check(water.s.wellSeen&&water.visible(wellSites[2]),"Console interaction opens the well");
    water.s.at=water.locate(wellSites[1]);
    Input pulse{};pulse.pulse=true;water.step(.02f,pulse);
    check(water.s.wellPower&&!water.wellGrid().connected(),"Real F input powers the well without bypassing a broken route");
    const Save emptyWell=water.s;
    const auto stand=[&](V at){water.s.at=at;water.grounded=true;water.vy=0;};
    stand({-21.8f,surface(-21.8f,69),69});
    water.facing=PI*.5f;water.pulseDelay=0;
    water.step(.02f,pulse);
    const float beforeRoll=water.well.cores[0].x;
    for(int i=0;i<80;i++)water.step(.02f,{});
    check(water.well.cores[0].x>beforeRoll+.28f&&wellArea(water.well.cores[0]),"Aimed pulse rolls a copper core while it remains in bounds");
    water.s=emptyWell;water.rebuild();
    const auto moveCore=[&](int index,float x){
        stand(water.well.cores[index]);water.step(.02f,engage);
        check(water.well.carried==index,"Real E input picks up the intended core");
        const V goal{x,surface(x,64),64};
        for(int i=0;i<150&&horizontal(water.s.at,goal)>.24f;i++){
            const V d=goal-water.s.at;
            water.yaw=std::atan2(d.x,d.z);
            Input move{};move.forward=1;water.step(.02f,move);
        }
        check(horizontal(water.s.at,goal)<.28f,"Carrying the core permits movement to the conductive placement");
        water.step(.02f,engage);
    };
    moveCore(0,-18.3f);
    check(!water.wellGrid().connected(),"One copper core leaves a gap without a replaying echo");
    Game waterReload;waterReload.savePath=water.savePath;
    check(waterReload.resume()&&horizontal(waterReload.well.cores[0],water.well.cores[0])<.01f,
          "Placed copper core survives loading");
    const Save oneCore=water.s;
    moveCore(1,-12.6f);
    for(int i=0;i<42;i++)water.step(.02f,{});
    check(water.s.wellMethod==1&&water.wellGrid(false).connected(),"Both copper cores power the gate without an echo");
    stand(water.locate(wellSites[2]));water.step(.02f,engage);water.choose();water.choose();
    check(water.s.wellChoice==1&&waterReload.resume()&&waterReload.s.wellChoice==1,
          "Shallow-channel decision persists");
    water.s=oneCore;water.rebuild();
    stand({-12.6f,surface(-12.6f,64),64});
    Input record{};record.trace=true;water.step(.02f,record);
    for(int i=0;i<123;i++)water.step(.02f,{});
    check(water.trace.state==TraceState::Playing&&water.wellGrid().connected()&&!water.wellGrid(false).connected(),
          "Real recorded echo bridges a gap the metal cores cannot bridge");
    Input away{};away.forward=-1;
    for(int i=0;i<40;i++)water.step(.02f,away);
    check(water.s.wellMethod==2,"Echo plus one copper core opens the same gate");
    stand(water.locate(wellSites[2]));water.step(.02f,engage);water.choose(true);water.choose();
    check(water.s.wellChoice==2&&waterReload.resume()&&waterReload.s.wellMethod==2&&waterReload.s.wellChoice==2,
          "Archive decision and distinct echo solution survive loading");
    Game reward;reward.start(true);reward.choose();
    reward.s.at={-10,25,15};reward.grounded=false;reward.gliding=true;
    reward.s.wellChoice=1;reward.step(.1f,{});
    check(std::abs(reward.s.stamina-99.04f)<.02f,"Shallow-channel reward measurably reduces glide stamina use");
    reward.s.wellChoice=2;reward.rebuild();reward.enemies.clear();
    const V enemyAt{-10.0f,surface(-10,25),25};
    reward.s.at={-10,surface(-10,10),10};
    reward.enemies.push_back({enemyAt,enemyAt,8,100,100});
    reward.sendPulse();
    check(reward.enemies[0].hp<100,"Archive reward extends pulse range beyond the original limit");
    Game coastRelay;coastRelay.beginDawnPreview();coastRelay.choose();
    coastRelay.preview=false;coastRelay.savePath=output.parent_path()/L"regional-relay.save";
    const auto& stations=relayStops();
    coastRelay.s.at=coastRelay.locate(stations[0]);coastRelay.step(.02f,engage);coastRelay.choose();
    check(bit(coastRelay.s.relaySeen,0)&&coastRelay.visible(stations[2]),"Hospital terminal reveals the relay output");
    coastRelay.s.at=relaySource(3);coastRelay.step(.02f,pulse);
    check(bit(coastRelay.s.relayPower,0)&&!(coastRelay.s.relayDone&DawnRelayDone),"F starts the hospital supply");
    coastRelay.s.at=relayPoint(3,-17,-10);coastRelay.s.at.y=floorAt(3,-17,-10);
    coastRelay.relay.phase=PI*.5f;
    for(int i=0;i<370;i++)coastRelay.step(.02f,{});
    check(!(coastRelay.s.relayDone&DawnRelayDone),"An unbraked relay cannot complete the voltage hold");
    for(int i=0;i<260&&!coastRelay.regionalGrid().live[3];i++)coastRelay.step(.02f,{});
    check(coastRelay.regionalGrid().live[3],"Rolling relay visibly reaches a conductive position");
    Input bell{};bell.spell=true;coastRelay.step(.02f,bell);
    check(coastRelay.relay.brake>2.f,"R arrests the moving relay with a real spell input");
    for(int i=0;i<68;i++)coastRelay.step(.02f,{});
    check(coastRelay.s.relayDone&DawnRelayDone,"Holding the circuit restores the clinic");
    coastRelay.s.hp=50;coastRelay.s.at=coastRelay.locate(stations[2]);coastRelay.step(.02f,engage);coastRelay.choose();
    check(coastRelay.s.hp==100,"The restored clinic can treat the player");
    coastRelay.s.chapter=4;coastRelay.s.at={12,0,15};coastRelay.rebuild();coastRelay.remember();
    coastRelay.step(.02f,engage);coastRelay.choose();
    coastRelay.s.at=relaySource(4);coastRelay.step(.02f,pulse);
    check(bit(coastRelay.s.relayPower,1)&&!coastRelay.regionalGrid().live[3]&&!coastRelay.regionalGrid().live[4],
          "Archive power uses the same solver and leaves distant outputs cold");
    for(int branch=0;branch<2;branch++){
        coastRelay.trace={};
        coastRelay.s.at=relayEchoMark(branch);coastRelay.grounded=true;
        coastRelay.step(.02f,record);
        for(int i=0;i<159;i++)coastRelay.step(.02f,{});
        check(bit(coastRelay.s.relayDone,branch+1),branch?"Amber echo restores the passenger recording":"Violet echo restores the handwritten route");
        if(branch==0)check(!(coastRelay.s.relayDone&ArchiveRelaySouth),"The second archive branch still requires its own relay");
    }
    Game relayLoad;relayLoad.savePath=coastRelay.savePath;
    check(relayLoad.resume()&&relayLoad.s.relayDone==7&&relayLoad.s.relayPower==3,
          "Hospital and archive completions persist together");
    Game timing;timing.start(true);timing.choose();timing.enemies.clear();
    Input slash{};slash.attack=true;
    timing.step(.02f,slash);
    for(int i=0;i<7;i++)timing.step(.02f,{});
    timing.step(.02f,slash);
    for(int i=0;i<7;i++)timing.step(.02f,{});
    check(timing.combo==2&&timing.blade.phase==2&&timing.bladeContacts==1,"A short combo input survives the recovery window");
    Game training;training.start(true);training.choose();
    training.s.at=training.locate(sideStops()[4]);training.s.hp=43;
    training.step(.02f,engage);training.choose(true);
    check(training.drill.active&&training.drill.lesson==0&&training.s.bestArena==0,
        "Choosing defense practice at the existing station leaves the regular arena record untouched");
    for(int i=0;i<118;i++)training.step(.02f,{});
    check(training.s.hp==43&&training.drill.lesson==0,
        "A missed practice cue permits another attempt without damaging the protagonist");
    auto dummyCharge=[&](){
        const auto dummy=std::find_if(training.enemies.begin(),training.enemies.end(),[](const Enemy& unit){return unit.id==DefenseDummyId;});
        return dummy==training.enemies.end()?0.f:dummy->charge;
    };
    auto waitForCue=[&](){
        for(int i=0;i<230;i++){
            const float charge=dummyCharge();
            if(charge>.02f&&charge<=.105f)break;
            training.step(.02f,{});
        }
    };
    waitForCue();
    Input practiceBlock{};practiceBlock.parry=true;training.step(.02f,practiceBlock);
    check(defenseFrame(training)==0,"Normal K begins on the authored brace pose");
    for(int i=0;i<9&&!training.drill.passed;i++)training.step(.02f,{});
    check(training.drill.passed&&training.precision>0&&defenseFrame(training)==1,
        "A real incoming practice strike branches into the deflection pose");
    for(int i=0;i<5;i++)training.step(.02f,{});
    check(defenseFrame(training)==2,"The authored return cut follows the deflection beat");
    for(int i=0;i<18&&training.drill.lesson==0;i++)training.step(.02f,{});
    check(training.drill.lesson==1,"The drill waits for the counter animation before the dodge exercise");
    waitForCue();
    Input practiceDodge{};practiceDodge.dodge=true;training.step(.02f,practiceDodge);
    check(defenseFrame(training)==3,"X starts with the authored crouch pose");
    for(int i=0;i<5;i++)training.step(.02f,{});
    check(training.drill.passed&&training.defense.evadeAt>0&&defenseFrame(training)==4,"The highlighted ring drives a precise evasive lunge and afterimage");
    for(int i=0;i<5;i++)training.step(.02f,{});
    check(defenseFrame(training)==5,"The evasive lunge transitions into a planted landing");
    for(int i=0;i<20&&training.drill.active;i++)training.step(.02f,{});
    check(!training.drill.active&&!training.talk.second.empty()&&training.s.hp==43&&training.s.bestArena==0,
        "Completing both precise inputs offers a restart without granting a trial record or changing HP");
    training.choose(true);
    check(training.drill.active&&training.drill.lesson==0,"Practice restarts cleanly from the completion screen");
    training.closeDefenseDrill();
    check(!training.drill.active&&std::none_of(training.enemies.begin(),training.enemies.end(),
        [](const Enemy& unit){return unit.id==DefenseDummyId;}),"Canceling the drill removes only its simulated opponent");
    Game itinerary;itinerary.start();itinerary.choose();
    const auto& voyageRecall=recallStops();
    const auto recallSave=output.parent_path()/L"recall-checkpoint.save";
    const auto walkShip=[](Game& deck,V goal){
        for(int step=0;step<780&&horizontal(deck.s.at,goal)>.20f;step++){
            const V remaining=goal-deck.s.at;
            deck.yaw=std::atan2(remaining.x,remaining.z);
            Input forward{};forward.forward=1;forward.sprint=true;
            deck.step(.016f,forward);
        }
        return horizontal(deck.s.at,goal)<.24f;
    };
    const auto pulseAt=[](Game& deck){
        Input signal{};signal.pulse=true;
        deck.step(.016f,signal);
    };
    const auto tickPanel=[](Game& deck){
        for(int ticks=0;ticks<37;ticks++)deck.step(.018f,{});
    };
    for(int decisionIndex=1;decisionIndex<=2;decisionIndex++){
        Game deck;
        deck.start(true);deck.choose();
        deck.s.at=deck.locate(voyageRecall[0]);deck.step(.016f,engage);
        check(deck.talk.title.empty()&&!deck.visible(voyageRecall[0]),"Return buoy stays locked until the south coast broadcast");
        deck.s.ending=2;deck.s.archive|=1u<<3;deck.s.finalChoice=1;deck.preview=false;deck.savePath=recallSave;
        if(decisionIndex==1){
            deck.remember();
            std::ifstream source(recallSave);std::string bytes;std::getline(source,bytes);
            const auto extension=bytes.find(" ReturnVoyage1 ");
            if(extension==std::string::npos)throw std::runtime_error("Return voyage save extension was not written");
            const auto priorPath=output.parent_path()/L"recall-legacy.save";
            std::ofstream prior(priorPath);prior<<bytes.substr(0,extension);prior.close();
            Game oldShore;oldShore.savePath=priorPath;
            check(oldShore.resume()&&oldShore.s.chapter==2&&oldShore.recallAvailable()&&
                !oldShore.s.recallOpened&&oldShore.s.recallGrid==RecallInitial&&oldShore.s.finalChoice==1,
                "A previous edition's shore save immediately recognizes the new buoy and keeps its existing ending");
        }
        deck.s.at=deck.locate(voyageRecall[0]);deck.step(.016f,engage);deck.choose();deck.choose();
        check(deck.aboardRecall()&&deck.enemies.empty()&&deck.s.recallGrid==RecallInitial&&deck.s.finalChoice==1,
            "Boarding preserves campaign history, starts the conserved six-cell grid, and leaves the original enemies inactive");
        check(!deck.s.reactor&&!bit(deck.s.crew,0)&&deck.canTrace()&&deck.walk(0,-8.f)&&deck.walk(0,16.9f),
            "Returning opens physical ship passages while preserving the old recruitment and reactor fields");
        deck.s.at=deck.locate(voyageRecall[5]);deck.step(.016f,engage);
        check(deck.talk.second.empty()&&deck.s.recallChoice==0,"The bridge cannot be commissioned before routing power");
        deck.choose();
        if(decisionIndex==1){
            deck.s.at={0,0,-23.6f};
            check(walkShip(deck,{0,0,7.2f})&&walkShip(deck,deck.locate(voyageRecall[3])),
                "Normal movement reaches the engine console through the original narrow hull");
            pulseAt(deck);tickPanel(deck);pulseAt(deck);tickPanel(deck);pulseAt(deck);
            check(deck.s.recallGrid==std::array<int,3>{4,0,2},"A depleted source rejects a third transfer without changing the total");
            deck.s.at=deck.locate(voyageRecall[1]);deck.step(.016f,engage);deck.choose();
            check(deck.s.chapter==2&&deck.s.recallGrid==std::array<int,3>{4,0,2},
                "Leaving midway returns to the salt buoy and retains partial routing");
            Game partial;partial.savePath=recallSave;
            check(partial.resume()&&partial.s.chapter==2&&partial.s.recallGrid==deck.s.recallGrid,
                "A shore reload retains the partial ship grid");
            deck.s.at=deck.locate(voyageRecall[0]);deck.step(.016f,engage);deck.choose();
            check(deck.aboardRecall()&&deck.talk.title.empty(),"Reboarding retains the grid without replaying first arrival dialogue");
            check(walkShip(deck,{0,0,-17.1f})&&walkShip(deck,deck.locate(voyageRecall[2])),
                "Normal movement reaches the aft transfer console");
            pulseAt(deck);tickPanel(deck);pulseAt(deck);tickPanel(deck);pulseAt(deck);tickPanel(deck);
            deck.step(.016f,engage);deck.choose(true);
            check(deck.s.recallGrid==std::array<int,3>{2,2,2},"The panel dialogue reverses one transfer");
            pulseAt(deck);tickPanel(deck);
            check(walkShip(deck,{0,0,-17.1f})&&walkShip(deck,{0,0,7.2f})&&walkShip(deck,deck.locate(voyageRecall[3])),
                "The ordinary solution can return through the service corridor");
            pulseAt(deck);
        }else{
            deck.s.at=deck.locate(voyageRecall[4]);pulseAt(deck);tickPanel(deck);
            check(deck.s.recallGrid==RecallInitial,"The bypass rejects a pulse without an echo on the pad");
            deck.s.at=RecallEchoPad;
            Input echoInput{};echoInput.trace=true;deck.step(.016f,echoInput);
            for(int tick=0;tick<160&&deck.trace.state!=TraceState::Playing;tick++)deck.step(.016f,{});
            check(deck.recallEchoReady()&&walkShip(deck,deck.locate(voyageRecall[4])),
                "A live stationary recording permits walking to the bypass while the echo holds");
            pulseAt(deck);tickPanel(deck);pulseAt(deck);tickPanel(deck);pulseAt(deck);
        }
        check(deck.recallAligned()&&deck.recallRoute()==&voyageRecall[5],"Each solution aligns the grid and guides the player to the recorder");
        deck.s.at=deck.locate(voyageRecall[5]);deck.step(.016f,engage);
        check(!deck.talk.second.empty(),"The aligned ship offers both long-term uses");
        deck.choose(decisionIndex==2);deck.choose();
        Game resolved;resolved.savePath=recallSave;
        check(resolved.resume()&&resolved.aboardRecall()&&resolved.s.recallChoice==decisionIndex&&resolved.s.finalChoice==1,
            "Reload preserves both the ship choice and the independently signed main ending");
        resolved.archiveEpilogue();
        check(resolved.talk.body.find(decisionIndex==1?L"返航灯":L"只维持记录器")!=std::wstring::npos,
            "The destination choice reaches the archive epilogue");
    }
    check(climaxShot(0)==ClimaxShot::Approach&&climaxShot(ArchiveClashTime)==ClimaxShot::Clash&&
        climaxShot(ArchiveRecoilTime)==ClimaxShot::Recoil&&ArchiveClimaxDuration>ArchiveRecoilTime+2.f,
        "The climax timeline lands on the strike before leaving time for the actors to settle");
    const auto finishSave=output.parent_path()/L"last-watch-test.save";
    const std::array finishSources={FinishSource::Blade,FinishSource::Parry,FinishSource::Pulse,FinishSource::Spell,FinishSource::Echo};
    const std::array<std::string_view,5> finishChecks={
        "A live sword blow records its combo for the final shot",
        "A live parry records the actual finishing counter",
        "A live pulse records the attacker's ranged origin",
        "A live spell records a distinct finisher",
        "A replaying echo records its own position and strike phase"};
    for(size_t i=0;i<finishSources.size();i++){
        Game finishDuel;
        finishDuel.beginArchivePreview();finishDuel.choose();
        finishDuel.s.finalArc=ArchiveConsent|ArchiveMasts|ArchiveDuel|ArchiveSeal|ArchiveBroken|ArchiveLast;
        finishDuel.rebuild();
        auto finishCaptain=std::find_if(finishDuel.enemies.begin(),finishDuel.enemies.end(),[](const Enemy& e){return e.id==CaptainId;});
        check(finishCaptain!=finishDuel.enemies.end(),"Archive finisher fixture spawns the final-phase captain");
        const V origin=relayPoint(4,finishCaptain->at.x,finishCaptain->at.z-2.3f);
        finishDuel.s.at=origin;finishDuel.facing=0;finishDuel.combo=2;
        finishDuel.savePath=finishSave;finishDuel.preview=false;
        finishCaptain->hp=1;
        switch(finishSources[i]){
        case FinishSource::Blade:finishDuel.bladeImpact();break;
        case FinishSource::Parry:finishDuel.guard=.26f;finishDuel.takeHit(*finishCaptain,30);break;
        case FinishSource::Pulse:finishDuel.s.at.z-=4.5f;finishDuel.sendPulse();break;
        case FinishSource::Spell:finishDuel.cast();break;
        case FinishSource::Echo:
            finishDuel.s.at.x-=4.2f;
            finishDuel.trace.state=TraceState::Playing;
            finishDuel.trace.frames={{0,origin,0,false},{1.f,origin,0,false}};
            finishDuel.trace.swings={{.1f,origin,0,3}};
            finishDuel.step(.11f,{});break;
        }
        const auto& beat=finishDuel.archiveFinish;
        check(finishCaptain->hp<=0&&bit(finishDuel.s.dead,CaptainId)&&finishDuel.s.finalChoice==0&&beat.source==finishSources[i]&&
            length(beat.captain-finishCaptain->at)<.001f&&length(beat.hero-finishDuel.s.at)<.001f&&
            length(beat.origin-(finishSources[i]==FinishSource::Echo?origin:finishDuel.s.at))<.001f&&
            beat.combo==(finishSources[i]==FinishSource::Echo?3:2),finishChecks[i]);
    }
    Game resumedFinish;resumedFinish.savePath=finishSave;
    check(resumedFinish.resume()&&bit(resumedFinish.s.dead,CaptainId)&&!resumedFinish.s.finalChoice&&
        std::none_of(resumedFinish.enemies.begin(),resumedFinish.enemies.end(),[](const Enemy& e){return e.id==CaptainId;}),
        "Resuming from an autosaved victory preserves both ending options and does not respawn the captain");
    resumedFinish.s.at=resumedFinish.locate(archiveStops()[4]);resumedFinish.step(.016f,engage);
    check(!resumedFinish.talk.second.empty(),"Both choices are available after reloading the victory checkpoint");
    const auto& testimony=witnessStops();
    const auto testimonySave=output.parent_path()/L"witness-checkpoint.save";
    const auto walkTo=[&](Game& level,V goal){
        for(int i=0;i<770&&horizontal(level.s.at,goal)>.38f&&level.witness.active();i++){
            const V delta=goal-level.s.at;
            level.yaw=std::atan2(delta.x,delta.z);
            Input walk{};walk.forward=1;walk.sprint=true;
            level.step(.016f,walk);
        }
        return level.witness.active()&&horizontal(level.s.at,goal)<.42f;
    };
    for(int choice=1;choice<=2;choice++){
        Game archive;
        archive.beginArchivePreview();archive.choose();
        archive.s.finalArc=ArchiveConsent;
        archive.enemies.clear();
        archive.preview=false;archive.savePath=testimonySave;
        archive.s.at=archive.locate(testimony[0]);archive.step(.016f,engage);archive.choose();
        check((archive.s.witnessFlags&WitnessOpen)&&archive.witnessRoute()==&archiveStops()[5]&&
            archive.visible(testimony[2]),"The hall reveals two independent paths and routes to the nearest unread report");
        for(int leg=0;leg<2;leg++){
            const int branch=choice==1?leg:1-leg;
            const Stop& source=testimony[branch+1];
            archive.s.at=archive.locate(source);archive.step(.016f,engage);archive.choose();
            check(!archive.witness.active(),"The corresponding report must be read before loading the recording");
            archive.s.at=archive.locate(archiveStops()[5+branch]);archive.step(.016f,engage);archive.choose();
            archive.s.at=archive.locate(source);archive.step(.016f,engage);archive.choose();
            check(archive.witness.active()&&archive.witness.branch==branch&&archive.witnessRoute()==&testimony[0],
                "The live source loads its own branch and guides the player to the hall");
            if(leg==0&&choice==1){
                archive.s.at=witnessField(branch,0,archive.time).at;
                const float beforeNoise=archive.witness.charge;
                archive.step(.18f,{});
                check(archive.witness.exposure>.75f&&archive.witness.charge<beforeNoise-.08f,
                    "Standing in a moving interference field consumes the recording buffer");
                archive.cancelWitness();
                check(!archive.witness.active()&&!(archive.s.witnessFlags&WitnessBoth),"Canceling discards only the attempt");
                archive.s.at=archive.locate(source);archive.step(.016f,engage);archive.choose();
                for(int i=0;i<90&&archive.witness.active();i++){
                    archive.s.at=witnessField(branch,0,archive.time).at;
                    archive.step(.024f,{});
                }
                check(!archive.witness.active()&&!(archive.s.witnessFlags&WitnessBoth)&&archive.s.hp==100,
                    "Signal failure permits a clean retry without changing health or quest delivery");
                archive.s.at=archive.locate(source);archive.step(.016f,engage);archive.choose();
            }
            for(int shelter=0;shelter<2;shelter++){
                check(walkTo(archive,witnessShelter(branch,shelter)),
                    "Normal sprint input can reach each detour beacon without losing the recording");
                const float beforeShelter=archive.witness.charge;
                for(int i=0;i<41;i++)archive.step(.02f,{});
                check(archive.witness.sheltered&&archive.witness.charge>=beforeShelter&&archive.witness.charge>.92f,
                    "Standing at a reachable beacon stabilizes the buffer");
            }
            check(walkTo(archive,archive.locate(testimony[0])),"Both hall approaches are navigable with live movement");
            archive.step(.016f,engage);archive.choose();
            check(!archive.witness.active()&&(archive.s.witnessFlags&witnessDelivery(branch))&&archive.s.finalChoice==0,
                "A live delivery writes its branch and leaves the ending choice untouched");
            Game checkpoint;checkpoint.savePath=testimonySave;
            check(checkpoint.resume()&&checkpoint.s.witnessFlags==archive.s.witnessFlags&&!checkpoint.witness.active(),
                "Checkpoint restores delivered recordings without resurrecting a timed attempt");
        }
        archive.step(.016f,engage);
        check(!archive.talk.second.empty(),"Either delivery order offers both archive decisions");
        archive.choose(choice==2);
        Game decision;decision.savePath=testimonySave;
        check(decision.resume()&&decision.s.witnessChoice==choice&&decision.s.finalChoice==0,
            "Archive choice survives reload and does not sign the main ending");
        decision.s.finalChoice=choice;decision.archiveEpilogue();
        check(decision.talk.body.find(choice==1?L"缺字的地方":L"两把椅子")!=std::wstring::npos,
            "The appropriate witness outcome reaches the playable epilogue");
    }
    for(int branch=0;branch<2;branch++){
        Game shortcut;
        shortcut.beginArchivePreview();shortcut.choose();shortcut.enemies.clear();
        shortcut.s.finalArc=ArchiveConsent;shortcut.s.witnessFlags=WitnessOpen;shortcut.s.finalRecords=1u<<branch;
        shortcut.s.at=shortcut.locate(testimony[branch+1]);
        shortcut.time=branch?3.48f:5.39f;
        shortcut.step(.016f,engage);shortcut.choose();
        check(walkTo(shortcut,shortcut.locate(testimony[0]))&&!shortcut.witness.sheltered,
            "Choosing the right departure phase allows a direct crossing without recharging");
    }
    {
        std::ifstream input(testimonySave);
        std::string bytes;std::getline(input,bytes);
        const auto tail=bytes.find(" WitnessHall1 ");
        check(tail!=std::string::npos,"Witness progress is written as a trailing save extension");
        const auto legacyFile=output.parent_path()/L"witness-legacy.save";
        std::ofstream priorVersion(legacyFile);priorVersion<<bytes.substr(0,tail);priorVersion.close();
        Game loaded;loaded.savePath=legacyFile;
        check(loaded.resume()&&loaded.s.witnessFlags==0&&loaded.s.witnessChoice==0&&loaded.s.finalRecords==3,
            "Previous saves retain both original reports and start with an unopened hall");
    }
    check(voyageLeg(itinerary.s)==VoyageLeg::Rescue&&voyageGuide(itinerary).stop==itinerary.route(),
        "The voyage launches with a reachable main chapter objective");
    itinerary.beginDawnPreview();itinerary.choose();
    check(voyageGuide(itinerary).stop==&dawnStops()[1],"The voyage routes to the hospital before power is available");
    itinerary.s.dawn=DawnWardOpen;itinerary.s.relaySeen=1;
    check(voyageGuide(itinerary).markerName&&horizontal(voyageGuide(itinerary).marker,relaySource(3))<.001f,
        "Voyage guidance highlights the physical emergency power input");
    itinerary.s.relayPower=1;
    check(horizontal(voyageGuide(itinerary).marker,relayTrack(itinerary.relay.phase))<.001f,
        "The interim voyage marker follows the moving relay");
    for(int route=1;route<=2;route++){
        Game escort;escort.beginDawnPreview();escort.choose();
        escort.savePath=output.parent_path()/(route==1?L"rescue-west.save":L"rescue-track.save");
        escort.s.at=escort.locate(rescueStops()[0]);
        escort.step(.02f,engage);
        check(escort.talk.second.empty()&&!escort.rescueReady(),"Rescue desk checks the hospital and backup circuit");
        escort.choose();
        escort.s.dawn|=DawnWardOpen;escort.s.relaySeen=1;escort.s.relayPower=1;escort.s.relayDone=DawnRelayDone;
        escort.preview=false;
        escort.step(.02f,engage);escort.choose(route==2);
        check(escort.s.rescueRoute==route&&escort.s.rescueStage==1&&escort.rescue.active,"E and route choice start the escort");
        auto walkEscort=[&](V target,Input input={}){
            const V d=target-escort.s.at;
            escort.yaw=std::atan2(d.x,d.z);input.forward=1;input.holdJump=true;
            escort.step(.02f,input);
        };
        auto follow=[&](int from){
            for(int i=0;i<900&&escort.s.rescueStage==from&&escort.talk.title.empty();i++){
                if(horizontal(escort.s.at,escort.rescue.at)>1.5f)walkEscort(escort.rescue.at);
                else escort.step(.02f,{});
            }
        };
        follow(1);
        check(escort.s.rescueStage==2,route==1?"West vehicle reaches the gate while followed on foot":"Rail vehicle reaches the gate while followed on foot");
        Game checkpoint;checkpoint.savePath=escort.savePath;
        check(checkpoint.resume()&&checkpoint.rescue.active&&checkpoint.s.rescueStage==2&&checkpoint.s.rescueRoute==route,
            "Gate checkpoint and route survive a native save reload");
        escort.s.at=rescueTerminal(route);
        if(route==1){
            escort.step(.02f,pulse);
            check(escort.s.rescueStage==2,"West gate refuses a lone pulse");
            const V tile=rescueEchoPlate();
            for(int i=0;i<100&&horizontal(escort.s.at,tile)>.44f;i++)walkEscort(tile);
            check(horizontal(escort.s.at,tile)<.65f,"The west echo plate can be reached from the terminal on foot");
            escort.step(.02f,record);
            for(int i=0;i<122;i++)escort.step(.02f,{});
            for(int i=0;i<100&&horizontal(escort.s.at,rescueTerminal(route))>.85f;i++)walkEscort(rescueTerminal(route));
            check(escort.rescueEchoReady(),"Walking to the terminal leaves the replay on the plate");
            escort.step(.02f,pulse);
        }else{
            escort.step(.02f,bell);
            check(escort.s.rescueStage==2&&escort.spellDelay<=0,"A mistimed rail spell leaves the gate and cooldown untouched");
            for(int i=0;i<150&&!escort.rescueClockReady();i++)escort.step(.02f,{});
            escort.step(.02f,bell);
        }
        auto raiders=[&](){return std::count_if(escort.enemies.begin(),escort.enemies.end(),Game::isRescueRaider);};
        check(escort.s.rescueStage==3&&escort.rescue.ambush&&raiders()==route+1,"Solving the gate starts the route-specific ambush");
        escort.interact(dawnStops()[0]);
        check(escort.talk.title.empty()&&escort.s.chapter==3,"An active escort asks the player to pause before leaving");
        for(int i=0;i<95;i++)escort.step(.02f,{});
        const float weakened=escort.rescue.integrity;
        check(weakened<97&&weakened>=1,"Attackers in range deplete the capsule shield");
        Input supply{};supply.shield=true;escort.step(.02f,supply);
        check(escort.rescue.integrity>weakened&&escort.shieldDelay>0,"Q shares a shield with the nearby capsule");
        escort.rescue.integrity=1;
        for(int i=0;i<165&&escort.rescue.active;i++)escort.step(.02f,{});
        check(!escort.rescue.active&&escort.s.rescuePaused&&!escort.talk.second.empty()&&raiders()==0,
            "Depleted capsule enters the retry dialog and removes temporary attackers");
        escort.choose();
        check(escort.rescue.active&&escort.s.rescueStage==3&&raiders()==route+1&&escort.rescue.integrity==100,
            "Retry restores the unlocked gate and recreates the ambush once");
        for(int i=0;i<1350&&escort.rescue.ambush&&escort.talk.title.empty();i++){
            Input combat{};
            combat.attack=true;combat.parry=true;combat.pulse=true;combat.shield=true;combat.spell=true;
            const Enemy* closest=nullptr;
            for(const auto& enemy:escort.enemies){
                if(!Game::isRescueRaider(enemy)||enemy.hp<=0)continue;
                if(!closest||horizontal(enemy.at,escort.s.at)<horizontal(closest->at,escort.s.at))closest=&enemy;
            }
            if(!closest){escort.step(.02f,{});continue;}
            const V aim=closest->at-escort.s.at;
            escort.facing=std::atan2(aim.x,aim.z);
            if(horizontal(closest->at,escort.s.at)>2.15f)walkEscort(closest->at,combat);
            else escort.step(.02f,combat);
        }
        check(escort.rescue.active&&!escort.rescue.ambush&&escort.bladeContacts>0,
            "Normal spell, guard and sword inputs can clear the ambush");
        follow(3);
        check(escort.s.rescueStage==4&&!escort.rescue.active&&raiders()==0&&escort.visible(rescueStops()[1]),
            route==1?"West escort arrives at the north clinic":"Rail escort arrives at the north clinic");
        escort.choose();escort.s.at=escort.locate(rescueStops()[1]);escort.s.hp=30;escort.s.shield=26;
        escort.step(.02f,engage);escort.choose();
        check(escort.s.hp==100&&escort.s.shield==100,"The completed clinic heals through normal interaction");
        check(checkpoint.resume()&&checkpoint.s.rescueStage==4&&checkpoint.s.rescueRoute==route&&!checkpoint.rescue.active,
            "Completed rescue persists without respawning the escort");
        check(voyageLeg(checkpoint.s)==VoyageLeg::Dispatch&&voyageGuide(checkpoint).stop==checkpoint.route(),
            "The rescue checkpoint advances tracking to the required archive transit");
        {
            std::ifstream saved(escort.savePath);std::string previousSave;std::getline(saved,previousSave);
            Game oldDispatch;oldDispatch.savePath=output.parent_path()/L"dispatch-v1-save.txt";
            std::ofstream oldSave(oldDispatch.savePath);oldSave<<previousSave.substr(0,previousSave.find(" LateDispatch1 "));oldSave.close();
            check(oldDispatch.resume()&&oldDispatch.s.rescueStage==4&&oldDispatch.s.rescueRoute==route&&
                oldDispatch.s.dispatchStage==DispatchAvailable,
                "A previous release's rescue save starts with an untouched dispatch");
        }
        escort.s.dawnChoice=1;
        escort.s.at=escort.locate(dawnStops()[9]);escort.step(.02f,engage);escort.choose();escort.crossArchive();escort.choose();
        const auto& dispatchPoints=dispatchStops();
        check(escort.s.chapter==4&&escort.visible(dispatchPoints[0])&&escort.s.rescueRoute==route,
            "Riding the lift carries the actual rescue route to the archive desk");
        const V desk=escort.locate(dispatchPoints[0]);
        for(int i=0;i<220&&horizontal(escort.s.at,desk)>1.3f;i++)walkEscort(desk);
        check(horizontal(escort.s.at,desk)<1.8f,"The archive desk is reachable from the arrival lift on foot");
        escort.s.relayDone|=route==1?ArchiveRelaySouth:ArchiveRelayNorth;
        escort.step(.02f,engage);escort.choose();
        check(escort.s.dispatchStage==DispatchAvailable&&!escort.dispatchReady(),"The wrong relay record cannot substitute for the saved rescue route");
        escort.s.at=escort.locate(relayStops()[1]);escort.step(.02f,engage);escort.choose();
        escort.s.at=relaySource(4);escort.step(.02f,pulse);
        check(voyageGuide(escort).markerName&&horizontal(voyageGuide(escort).marker,relayEchoMark(route-1))<.001f,
            "The voyage points to the right recovered-record tile for the saved route");
        escort.s.at=relayEchoMark(route-1);escort.step(.02f,record);
        for(int i=0;i<165;i++)escort.step(.02f,{});
        check(escort.dispatchReady(),"Routing the matching live echo restores the rescue's supporting record");
        escort.s.at=desk;escort.step(.02f,engage);escort.choose();
        check(escort.s.dispatchStage==DispatchDecode&&!escort.visible(dispatchPoints[1]),"Desk accepts the report and reveals calibration before combat");
        for(int i=0;i<110;i++)escort.step(.02f,{});
        const V receiver=dispatchPad(route,1);
        escort.s.at=receiver;escort.grounded=true;
        if(route==1){
            for(int i=0;i<45;i++)escort.step(.02f,{});
            check(escort.s.dispatchStage==DispatchDecode,"Standing alone on the west receiver cannot verify the report");
            const V origin=dispatchPad(1,0);
            for(int i=0;i<85&&horizontal(escort.s.at,origin)>.35f;i++)walkEscort(origin);
            for(int i=0;i<550&&(escort.trace.state!=TraceState::Idle||escort.trace.cooldown>0);i++)escort.step(.02f,{});
            escort.step(.02f,record);
            for(int i=0;i<122;i++)escort.step(.02f,{});
            for(int i=0;i<85&&horizontal(escort.s.at,receiver)>.43f;i++)walkEscort(receiver);
            for(int i=0;i<43&&escort.s.dispatchStage==DispatchDecode;i++)escort.step(.02f,{});
        }else{
            for(int i=0;i<150&&escort.dispatch.clockReady();i++)escort.step(.02f,{});
            escort.step(.02f,bell);
            check(escort.s.dispatchStage==DispatchDecode&&escort.spellDelay<=0,"Early archive casting keeps the calibration spell ready");
            for(int i=0;i<150&&!escort.dispatch.clockReady();i++)escort.step(.02f,{});
            escort.step(.02f,bell);
        }
        check(escort.s.dispatchStage==DispatchChallenge&&escort.visible(dispatchPoints[1])&&!escort.talk.title.empty(),
            route==1?"West echo and the receiver validate a continuous paired connection":"Rail chronomancy captures the gold timestamp");
        escort.choose();
        const V arenaSite=escort.locate(dispatchPoints[1]);
        for(int i=0;i<255&&horizontal(escort.s.at,arenaSite)>1.1f;i++)walkEscort(arenaSite);
        escort.step(.02f,engage);escort.choose();
        check(escort.s.dispatchStage==DispatchFight&&escort.dispatchShielded(),"Interacting with the calibration arena starts the armored encounter");
        auto guards=[&](){return std::count_if(escort.enemies.begin(),escort.enemies.end(),Game::isDispatchGuard);};
        check(guards()==route,"Rail brings an extra sentry into the encounter");
        auto keeper=std::find_if(escort.enemies.begin(),escort.enemies.end(),[](const Enemy& e){return e.id==DispatchKeeperId;});
        const float keepHp=keeper->hp;
        escort.hit(*keeper,20,0);
        check(keeper->hp==keepHp,"The keeper deflects damage while its shell is closed");
        escort.step(.02f,bell);
        check(!escort.dispatchShielded()&&keeper->hp<keepHp,"R opens the combat shell for a timed damage window");
        check(checkpoint.resume()&&checkpoint.s.dispatchStage==DispatchFight&&checkpoint.dispatchShielded()&&
            std::count_if(checkpoint.enemies.begin(),checkpoint.enemies.end(),Game::isDispatchGuard)==route,
            "Loading the encounter checkpoint restores its opponents and shield");
        auto strikeTest=std::find_if(checkpoint.enemies.begin(),checkpoint.enemies.end(),[](const Enemy& e){return e.id==DispatchKeeperId;});
        checkpoint.s.at=strikeTest->at+V{0,0,-2};checkpoint.s.at.y=floorAt(4,checkpoint.s.at.x,checkpoint.s.at.z);
        strikeTest->stun=0;strikeTest->charge=.01f;
        Input block{};block.parry=true;checkpoint.step(.02f,block);
        check(!checkpoint.dispatchShielded()&&checkpoint.precision>0&&strikeTest->hp<strikeTest->maxHp,
            "A timed K parry opens the same shell and lands a riposte");
        for(int i=0;i<1500&&escort.s.dispatchStage==DispatchFight&&escort.talk.title.empty();i++){
            Input combat{};combat.attack=true;combat.parry=true;combat.pulse=true;combat.shield=true;combat.spell=true;
            const Enemy* nearestGuard=nullptr;
            for(const auto& enemy:escort.enemies){
                if(!Game::isDispatchGuard(enemy)||enemy.hp<=0)continue;
                if(!nearestGuard||horizontal(enemy.at,escort.s.at)<horizontal(nearestGuard->at,escort.s.at))nearestGuard=&enemy;
            }
            if(!nearestGuard){escort.step(.02f,{});continue;}
            const V aim=nearestGuard->at-escort.s.at;
            escort.facing=std::atan2(aim.x,aim.z);
            if(horizontal(nearestGuard->at,escort.s.at)>2.15f)walkEscort(nearestGuard->at,combat);
            else escort.step(.02f,combat);
        }
        check(escort.s.dispatchStage==DispatchReply&&escort.visible(dispatchPoints[2]),"Normal combat opens the delivery window without the main duel");
        escort.choose();
        const V delivery=escort.locate(dispatchPoints[2]);
        for(int i=0;i<185&&horizontal(escort.s.at,delivery)>1.2f;i++)walkEscort(delivery);
        escort.step(.02f,engage);escort.choose(route==2);
        check(escort.s.dispatchStage==DispatchComplete&&escort.s.dispatchChoice==route&&escort.s.finalChoice==0,
            "Each delivery choice resolves the optional chapter without setting the main ending");
        check(checkpoint.resume()&&checkpoint.s.dispatchChoice==route&&checkpoint.s.dispatchStage==DispatchComplete&&
            std::none_of(checkpoint.enemies.begin(),checkpoint.enemies.end(),Game::isDispatchGuard),
            "A completed delivery survives reopening the save without respawning its encounter");
        check(voyageLeg(checkpoint.s)==VoyageLeg::Harbor&&voyageGuide(checkpoint).stop==&archiveStops()[0],
            "The restored voyage points back through the archive lift to the harbor");
        escort.choose();escort.s.finalChoice=1;escort.archiveEpilogue();
        check(escort.talk.body.find(route==1?L"匿名撤离路线":L"三封交接单原件")!=std::wstring::npos,
            "The main epilogue reflects each delivery policy");
        escort.choose();escort.interact(archiveStops()[1]);
        check(escort.talk.body.find(route==1?L"匿名航图":L"下一次见面")!=std::wstring::npos,
            "The waiting hall reflects the delivery choice during exploration");
        escort.choose();
        {
            std::ifstream saved(escort.savePath);std::string previousSave;std::getline(saved,previousSave);
            Game priorRelease;priorRelease.savePath=output.parent_path()/L"harbor-previous.save";
            std::ofstream oldSave(priorRelease.savePath);oldSave<<previousSave.substr(0,previousSave.find(" FarHarbor1 "));oldSave.close();
            check(priorRelease.resume()&&priorRelease.s.dispatchChoice==route&&!priorRelease.s.harborAccepted,
                "A delivery save from before the strait update retains the outcome");
        }
        escort.s.at=escort.locate(archiveStops()[0]);escort.step(.02f,engage);escort.choose();escort.crossArchive();escort.choose();
        escort.s.at=escort.locate(dawnStops()[0]);escort.step(.02f,engage);escort.choose();escort.crossDawn();
        check(escort.s.chapter==2&&!escort.talk.second.empty()&&escort.walk(-139,18)&&!escort.walk(-160,15),
            "The maintenance ferry offers a coast transfer and opens only the new strait bounds");
        escort.choose();
        const auto& straitSites=harborStops();
        check(horizontal(escort.s.at,escort.locate(straitSites[0]))<.3f&&!escort.s.harborAccepted,
            "The new coast transfer lands at the radio station without starting the mission");
        escort.step(.02f,engage);
        check(escort.talk.body.find(route==1?L"匿名航迹":L"亲启")!=std::wstring::npos,
            "The first harbor call reflects the delivery decision");
        escort.choose();
        check(escort.s.harborAccepted&&escort.s.harborMarks==0,"Opening the harbor channel enables three independent surveys");
        auto hike=[&](V destination){
            for(int i=0;i<1550&&escort.talk.title.empty();i++){
                const float gap=horizontal(escort.s.at,destination);
                if(gap<=.34f&&escort.grounded)break;
                Input footing{};
                footing.jump=escort.gliding&&escort.vy<1.6f&&gap<1.4f;
                if(gap>.34f)walkEscort(destination,footing);
                else escort.step(.02f,footing);
            }
        };
        auto requireFooting=[&](V target,std::string_view label){
            if(horizontal(escort.s.at,target)>1.f){
                std::ostringstream actual;
                actual<<label<<" ("<<escort.s.at.x<<", "<<escort.s.at.y<<", "<<escort.s.at.z<<")";
                check(false,actual.str());
            }
            check(escort.grounded,label);
        };
        const int tasks[3]={route==1?0:2,1,route==1?2:0};
        for(int task:tasks){
            if(task==0){
                const V vent=harborVent(),eye=harborWindEye();
                hike(vent);
                check(horizontal(escort.s.at,vent)<.7f&&escort.grounded,"The updraft is reachable from open terrain on foot");
                Input takeoff{};takeoff.jump=true;escort.step(.02f,takeoff);
                for(int i=0;i<35&&escort.vy>=1.5f;i++)escort.step(.02f,{});
                const float jumpHeight=escort.s.at.y;
                escort.step(.02f,takeoff);
                for(int i=0;i<100&&escort.s.at.y<eye.y-2.0f;i++)escort.step(.02f,{});
                check(escort.gliding&&escort.s.at.y>jumpHeight+1.f&&horizontal(escort.s.at,vent)<.8f,
                    "The normal jump and glide inputs let the vent lift the player without horizontal input");
                for(int i=0;i<100&&!(escort.s.harborMarks&HarborWindRead);i++)walkEscort(eye);
                check(escort.s.harborMarks&HarborWindRead,"Steering through the elevated wind mark records the sample");
            }else if(task==1){
                const V lamp=escort.locate(straitSites[1]);hike(lamp);
                requireFooting(lamp,"The pilot light is accessible between the strait islands");
                escort.step(.02f,pulse);
                check(escort.s.harborMarks&HarborLampLit,"F turns the pilot light toward the channel");
            }else{
                const V watch=escort.locate(straitSites[2]);hike(watch);
                requireFooting(watch,"The watch post is reachable with normal terrain movement");
                escort.step(.02f,engage);escort.choose();
                check(escort.s.harborWatch&&!(escort.s.harborMarks&HarborWatchClear),"The watch post opens an encounter independently of the other surveys");
                check(checkpoint.resume()&&std::count_if(checkpoint.enemies.begin(),checkpoint.enemies.end(),Game::isHarborGuard)==2,
                    "The new terrain and watch fight restore from a checkpoint");
                for(int i=0;i<1500&&!(escort.s.harborMarks&HarborWatchClear)&&escort.talk.title.empty();i++){
                    const Enemy* nearestGuard=nullptr;
                    for(const auto& unit:escort.enemies)if(Game::isHarborGuard(unit)&&unit.hp>0&&
                        (!nearestGuard||horizontal(unit.at,escort.s.at)<horizontal(nearestGuard->at,escort.s.at)))nearestGuard=&unit;
                    if(!nearestGuard){escort.step(.02f,{});continue;}
                    Input combat{};combat.attack=combat.parry=combat.spell=combat.pulse=combat.shield=true;
                    const V aim=nearestGuard->at-escort.s.at;escort.facing=std::atan2(aim.x,aim.z);
                    if(horizontal(nearestGuard->at,escort.s.at)>2.1f)walkEscort(nearestGuard->at,combat);
                    else escort.step(.02f,combat);
                }
                check(escort.s.harborMarks&HarborWatchClear,"Regular guard, sword and spell inputs complete the depth survey");
                escort.choose();
            }
        }
        check(escort.s.harborMarks==HarborAll,"All three records can be acquired in either test order");
        hike(escort.locate(straitSites[0]));escort.step(.02f,engage);escort.choose(route==2);
        const Stop& dock=straitSites[route==1?3:4];
        check(escort.s.harborBerth==route&&escort.visible(dock)&&!escort.visible(straitSites[route==1?4:3])&&!escort.s.harborArrived,
            "Selecting a berth changes the open dock and leaves mooring pending");
        const V dockAt=escort.locate(dock);hike(dockAt);
        check(horizontal(escort.s.at,dockAt)<1.f,"The selected berth is reachable by regular movement");
        for(int i=0;i<320&&escort.harbor.moored<1.f;i++)escort.step(.02f,{});
        escort.step(.02f,engage);escort.choose();
        check(escort.s.harborArrived&&escort.harbor.moored==1.f,"The cutter completes its approach before the player takes the line");
        check(checkpoint.resume()&&checkpoint.s.harborBerth==route&&checkpoint.s.harborArrived&&
            checkpoint.harbor.moored==1.f&&checkpoint.s.dispatchChoice==route,"Both harbor outcomes persist alongside their archive choices");
        check(voyageLeg(checkpoint.s)==VoyageLeg::Done&&voyageGuide(checkpoint).stop==nullptr,
            "An arrived vessel closes the tracked voyage without overriding other exploration");
        escort.choose();escort.step(.02f,engage);escort.choose(route==2);
        check(horizontal(escort.s.at,escort.locate(route==1?tideStops()[0]:shoreStops()[10]))<.5f,
            "The finished berth provides the two regular coastal transit destinations");
    }
    {
        Game valley;valley.start(true);valley.choose();
        valley.savePath=output.parent_path()/L"rift-test.save";valley.preview=false;
        const auto& riftSites=riftStops();
        check(!valley.visible(riftSites[1])&&!valley.visible(riftSites[3]),"The new stations reveal with story progress");
        Game groundFirst;groundFirst.start(true);groundFirst.choose();
        groundFirst.s.at=groundFirst.locate(riftSites[0]);groundFirst.step(.02f,engage);groundFirst.choose();
        groundFirst.s.at=groundFirst.locate(riftSites[1]);groundFirst.step(.02f,pulse);
        for(int i=0;i<110;i++)groundFirst.step(.02f,{});
        check((groundFirst.s.riftFlags&RiftGround)&&!(groundFirst.s.riftFlags&RiftRidge)&&!groundFirst.visible(riftSites[3]),
            "The ground reading can be obtained before the ridge without exposing the encounter early");
        valley.s.at=valley.locate(riftSites[0]);valley.step(.02f,engage);valley.choose();
        check((valley.s.riftFlags&RiftOpen)&&valley.visible(riftSites[1])&&valley.visible(riftSites[2])&&!valley.visible(riftSites[3]),
            "Accepting the forecast opens both sample locations on an ordinary shore save");
        auto navigate=[&](V point,float threshold=1.f){
            for(int i=0;i<2100&&horizontal(valley.s.at,point)>threshold&&valley.talk.title.empty();i++){
                const V d=point-valley.s.at;valley.yaw=std::atan2(d.x,d.z);
                Input walk{};walk.forward=1;walk.holdJump=true;valley.step(.02f,walk);
            }
            for(int i=0;i<35&&!valley.grounded&&valley.talk.title.empty();i++)valley.step(.02f,{});
            return horizontal(valley.s.at,point)<threshold+.28f&&std::abs(valley.s.at.y-point.y)<2.05f;
        };
        check(navigate(valley.locate(riftSites[2])),"The ridge weather vane is reachable from the station with normal movement");
        valley.step(.02f,engage);valley.choose();
        check((valley.s.riftFlags&RiftRidge)&&!(valley.s.riftFlags&RiftGround),"The ridge reading can be obtained first");
        check(navigate(valley.locate(riftSites[1])),"The lee sensor is reachable from the ridge");
        valley.step(.02f,pulse);
        check(valley.rift.sampling&&!(valley.s.riftFlags&RiftGround),"A pulse starts a real timed measurement");
        const V sampleExit{80.f,surface(80.f,41.2f),41.2f};
        for(int i=0;i<44&&valley.rift.sampling;i++){
            const V d=sampleExit-valley.s.at;valley.yaw=std::atan2(d.x,d.z);
            Input sprint{};sprint.forward=1;sprint.sprint=true;sprint.holdJump=true;
            valley.step(.02f,sprint);
        }
        check(!valley.rift.sampling&&!(valley.s.riftFlags&RiftGround),"Leaving the sensor aborts sampling without a fictitious result");
        check(navigate(valley.locate(riftSites[1])),"The wind sensor can be approached a second time");
        for(int i=0;i<40;i++)valley.step(.02f,{});
        valley.step(.02f,pulse);for(int i=0;i<170&&valley.rift.sampling;i++)valley.step(.02f,{});
        check((valley.s.riftFlags&RiftSamples)==RiftSamples&&valley.visible(riftSites[3]),"Staying by the sensor unlocks calibration");
        check(navigate(valley.locate(riftSites[3])),"The calibration site is connected to the valley floor");
        valley.step(.02f,engage);valley.choose();
        auto machine=[&]()->Enemy*{
            const auto match=std::find_if(valley.enemies.begin(),valley.enemies.end(),[](const Enemy& e){return e.id==RiftKeeperId;});
            return match==valley.enemies.end()?nullptr:&*match;
        };
        check(machine()&&valley.rift.duel&&valley.riftKeeperShielded(*machine()),"The machine enters with a physical storm shield");
        const float full=machine()->hp;
        valley.hit(*machine(),70,1.f);
        check(machine()->hp==full,"Hits inside the moving gust do not bypass the shell");
        Game returnToValley;returnToValley.savePath=valley.savePath;
        check(returnToValley.resume()&&returnToValley.rift.duel&&!returnToValley.rift.rematch&&
            (returnToValley.s.riftFlags&RiftSamples)==RiftSamples,"The duel checkpoint can be restored with both samples");
        auto finishFight=[&](){
            const V edge{103.2f,surface(103.2f,51.4f),51.4f};
            navigate(edge,.85f);
            for(int i=0;i<2100&&valley.rift.duel&&valley.talk.title.empty();i++){
                Enemy* enemy=machine();
                if(!enemy||enemy->hp<=0){valley.step(.02f,{});continue;}
                const V d=enemy->at-valley.s.at;valley.facing=valley.yaw=std::atan2(d.x,d.z);
                Input combat{};combat.attack=true;combat.parry=true;combat.shield=true;
                if(!valley.riftKeeperShielded(*enemy)){
                    combat.pulse=combat.spell=true;
                    if(horizontal(enemy->at,valley.s.at)>2.75f)combat.forward=1;
                }else if(horizontal(valley.s.at,edge)>1.2f){
                    const V back=edge-valley.s.at;valley.yaw=std::atan2(back.x,back.z);combat.forward=1;
                }
                valley.step(.02f,combat);
            }
            return !valley.rift.duel&&!valley.talk.title.empty();
        };
        check(finishFight()&&(valley.s.riftFlags&RiftCleared),"Normal movement can lure the machine out of the gust and defeat it");
        check(returnToValley.resume(),"The quiet valley is saved before publishing a forecast");
        returnToValley.preview=true;returnToValley.s.at=returnToValley.locate(riftSites[0]);
        returnToValley.step(.02f,engage);returnToValley.choose();
        check(returnToValley.s.riftChoice==1&&!returnToValley.riftStormActive(),
            "The public release option stops the storm and writes a distinct decision");
        returnToValley.choose();returnToValley.interact(shoreStops()[9]);
        check(returnToValley.talk.body.find(L"降风时刻已加入沿岸公开频道")!=std::wstring::npos,
            "The public forecast changes the salt shore radio message");
        valley.choose();check(navigate(valley.locate(riftSites[0])),"The player can return to the station from combat");
        valley.step(.02f,engage);valley.choose(true);
        check(valley.s.riftChoice==2&&!valley.riftStormActive(),"Handing the forecast to the night watch settles the storm");
        valley.choose();check(navigate(valley.locate(riftSites[3])),"Calibration remains reachable after the forecast");
        valley.step(.02f,engage);valley.choose();
        check(valley.rift.rematch&&valley.rift.duel&&valley.riftStormActive(),"A repeatable rematch restores the storm without resetting the story");
        check(finishFight()&&valley.s.bestRift>0&&valley.s.riftChoice==2,"Finishing the rematch writes a personal time without changing the forecast");
        const int previousBest=valley.s.bestRift;
        check(returnToValley.resume()&&returnToValley.s.bestRift==previousBest&&returnToValley.s.riftChoice==2&&
            !returnToValley.rift.duel,"The personal record and narrative decision survive reload without restarting combat");
        valley.choose();check(navigate(valley.locate(riftSites[3])),"The same match can be started again");
        valley.step(.02f,engage);valley.choose();valley.cancelRiftRematch();
        check(!valley.rift.duel&&!machine()&&valley.s.bestRift==previousBest,"Cancel removes the rematch machine and retains its previous best");
    }
    std::ofstream log(output);log<<report.str();
}
