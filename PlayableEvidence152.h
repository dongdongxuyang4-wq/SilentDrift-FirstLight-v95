// Optional offline evidence. Uses real save, title Continue, and ordinary input.
void verifyLocalLandmark152(const std::filesystem::path& rootEv152,bool dawnEv152){
    if(win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected a new offscreen profile");
    const auto saveEv152=rootEv152/L"isolated.save",proofEv152=rootEv152/L"proof";
    if(!std::filesystem::create_directory(proofEv152))throw std::runtime_error("Evidence already exists");
    const auto bytesEv152=[&](){
        const auto sizeEv152=std::filesystem::file_size(saveEv152);
        if(sizeEv152<32||sizeEv152>1048576)throw std::runtime_error("Invalid isolated profile size");
        std::string dataEv152(static_cast<size_t>(sizeEv152),'\0');
        std::ifstream fileEv152(saveEv152,std::ios::binary);
        if(!fileEv152.read(dataEv152.data(),static_cast<std::streamsize>(dataEv152.size())))throw std::runtime_error("Cannot read isolated profile");
        return dataEv152;
    };
    std::ofstream logEv152(proofEv152/L"real-input.csv");
    logEv152.exceptions(std::ios::badbit|std::ios::failbit);logEv152.precision(10);
    logEv152<<"stage,frame,pid,x,y,z,yaw,pitch,grounded,chapter,revision,dead,relic,stowed,dawn,shell,boss_hp,turned,reveal,target,input\n";
    const UINT fEv152=bindings.key(Control::Forward),bEv152=bindings.key(Control::Back),lEv152=bindings.key(Control::Left),
        rightEv152=bindings.key(Control::Right),jumpEv152=bindings.key(Control::Jump),eEv152=bindings.key(Control::Interact),
        swordEv152=bindings.key(Control::Attack),parryKeyEv152=bindings.key(Control::Parry),pulseEv152=bindings.key(Control::Pulse),
        shieldKeyEv152=bindings.key(Control::Shield);
    unsigned tickEv152=0;
    const auto stepEv152=[&](){frame(1.f/30.f);++tickEv152;};
    const auto tapEv152=[&](UINT kEv152){key(kEv152,true);stepEv152();key(kEv152,false);};
    const auto releaseEv152=[&](){for(UINT kEv152:{fEv152,bEv152,lEv152,rightEv152,jumpEv152,swordEv152,parryKeyEv152,pulseEv152,shieldKeyEv152,UINT(VK_LEFT),UINT(VK_RIGHT)})key(kEv152,false);};
    const auto waitEv152=[&](unsigned nEv152){releaseEv152();for(unsigned kEv152=0;kEv152<nEv152;++kEv152)stepEv152();};
    const auto findMobEv152=[&](int id)->const Enemy*{
        for(const auto& itemEv152:g.enemies)if(itemEv152.id==id&&!itemEv152.simulated&&itemEv152.hp>0.f)return &itemEv152;
        return nullptr;
    };
    const auto pictureEv152=[&](const char* stageEv152,const char* inputEv152){
        const auto* bossEv152=findMobEv152(RegulatorId);
        logEv152<<stageEv152<<','<<tickEv152<<','<<GetCurrentProcessId()<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z
            <<','<<g.yaw<<','<<g.pitch<<','<<g.grounded<<','<<g.s.chapter<<','<<g.saveRevision<<','<<g.s.dead
            <<','<<g.s.relic<<','<<g.s.stowedRelics<<','<<g.s.dawn<<','<<g.regulatorShielded()<<','<<(bossEv152?bossEv152->hp:0.f)
            <<','<<g.breakwaterLens.turned<<','<<g.breakwaterLens.reveal<<','<<(g.target?int(g.target->kind):-1)<<','<<inputEv152<<'\n';
        logEv152.flush();r.snapshot((proofEv152/(std::string(stageEv152)+".png")).c_str());
    };
    const auto requireEv152=[&](bool ok,const char* whyEv152){if(ok)return;releaseEv152();
        std::ofstream(proofEv152/L"failure.txt")<<whyEv152<<" at frame "<<tickEv152<<'\n';
        pictureEv152("failure","observed");throw std::runtime_error(whyEv152);
    };
    const auto liveEv152=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&!g.preview&&
        !g.saveFailed&&g.s.chapter==(dawnEv152?3:2)&&g.s.hp>0.f;};
    const auto steerEv152=[&](V pointEv152,float rangeEv152=0.f,float turnEv152=0.f){
        const V diffEv152=pointEv152-g.s.at;const float aEv152=std::atan2(diffEv152.x,diffEv152.z)-g.yaw+turnEv152;
        const float xEv152=std::sin(aEv152),zEv152=std::cos(aEv152);const bool movingEv152=horizontal(g.s.at,pointEv152)>rangeEv152;
        key(fEv152,movingEv152&&zEv152>.38268f);key(bEv152,movingEv152&&zEv152<-.38268f);key(lEv152,movingEv152&&xEv152<-.38268f);key(rightEv152,movingEv152&&xEv152>.38268f);
    };
    const auto defendEv152=[&](){
        bool threat=dawnEv152&&g.regulator.echoTimer>0.f&&g.regulator.echoTimer<.18f;
        for(const auto& mobEv152:g.enemies)if(mobEv152.hp>0.f&&mobEv152.charge>0.f&&mobEv152.charge<.18f&&
            horizontal(g.s.at,mobEv152.at)<(mobEv152.id==RegulatorId?14.f:3.25f))threat=true;
        key(parryKeyEv152,threat&&g.guardDelay<=0.f);key(shieldKeyEv152,g.s.shield<50.f&&g.shieldDelay<=0.f);
    };
    const auto edgesEv152=[&](){key(pulseEv152,false);key(parryKeyEv152,false);key(shieldKeyEv152,false);};
    const auto walkEv152=[&](V pointEv152){
        float bestEv152=horizontal(g.s.at,pointEv152);unsigned staleEv152=0,climbEv152=0;
        for(unsigned nEv152=0;nEv152<510&&horizontal(g.s.at,pointEv152)>.23f;++nEv152){
            if(staleEv152==8&&g.grounded)climbEv152=12;
            const unsigned sideEv152=staleEv152>=24?(staleEv152-24)%70:69;
            steerEv152(pointEv152,0.f,sideEv152<12?PI*.5f:sideEv152>=32&&sideEv152<53?-PI*.5f:0.f);
            key(jumpEv152,climbEv152>0);if(climbEv152)--climbEv152;
            defendEv152();stepEv152();edgesEv152();requireEv152(liveEv152(),"Walk interrupted before target");
            const float gapEv152=horizontal(g.s.at,pointEv152);if(gapEv152<bestEv152-.025f){bestEv152=gapEv152;staleEv152=0;}else ++staleEv152;
        }
        waitEv152(2);for(unsigned nEv152=0;nEv152<42&&!g.grounded;++nEv152)stepEv152();
        requireEv152(liveEv152()&&g.grounded&&horizontal(g.s.at,pointEv152)<.35f,"Could not reach physical point with ordinary input");
    };
    const auto faceEv152=[&](V pointEv152){
        for(unsigned nEv152=0;nEv152<100;++nEv152){
            const float aEv152=wrap(std::atan2(pointEv152.x-g.s.at.x,pointEv152.z-g.s.at.z)-g.yaw);
            if(std::abs(aEv152)<.12f)break;
            key(VK_LEFT,aEv152<0);key(VK_RIGHT,aEv152>0);stepEv152();requireEv152(liveEv152(),"Ordinary view interrupted");
        }
        waitEv152(2);
    };
    const auto strikeEv152=[&](V pointEv152,bool boost){
        const float gapEv152=horizontal(g.s.at,pointEv152);steerEv152(pointEv152,1.54f);
        key(swordEv152,gapEv152<3.10f);key(pulseEv152,boost&&gapEv152<8.5f&&g.pulseDelay<=0.f);defendEv152();stepEv152();edgesEv152();
    };
    const auto parentEv152=bytesEv152();
    g.savePath=saveEv152;refreshContinueCard();stepEv152();
    Save seedEv152{};
    requireEv152(g.hasSave&&g.read(seedEv152)&&seedEv152.chapter==(dawnEv152?3:2)&&
        (dawnEv152?((seedEv152.dawn&DawnFight)&&!(seedEv152.dawn&(DawnPhase|DawnPrisms|DawnOverload))&&!seedEv152.dawnFilmPending&&
                  !bit(seedEv152.dead,RegulatorId)&&horizontal(seedEv152.at,V{0.f,0.f,80.f})<.25f):
            (!bit(seedEv152.relic,1)&&!bit(seedEv152.dead,10)&&!bit(seedEv152.dead,11)&&
                  horizontal(seedEv152.at,V{-46.7859f,0.f,108.512f})<.10f)),"Expected true source checkpoint");
    pictureEv152("01-title","none");tapEv152(VK_RETURN);stepEv152();
    requireEv152(liveEv152()&&horizontal(g.s.at,seedEv152.at)<.07f&&bytesEv152()==parentEv152,"Normal Continue did not preserve the real checkpoint");
    pictureEv152("02-continued","Enter");
    if(dawnEv152){
        std::ofstream contactLogEv152(proofEv152/L"regulator-contacts.csv");
        contactLogEv152.exceptions(std::ios::badbit|std::ios::failbit);
        contactLogEv152<<"closed,frame,serial,kind,hp_before,hp_after,damage\n";
        for(unsigned nEv152=0;nEv152<900&&!(g.s.dawn&DawnPhase);++nEv152){
            const auto* bossEv152=findMobEv152(RegulatorId);
            requireEv152(liveEv152()&&bossEv152,"Normal fight did not load");
            strikeEv152(bossEv152->at,true);
        }
        releaseEv152();requireEv152(liveEv152()&&g.regulatorShielded()&&!(g.s.dawn&DawnPrisms),"Original shield phase not reached");
        pictureEv152("03-shell-closed","combat");
        const auto contactEv152=[&](bool closedEv152){
            for(unsigned nEv152=0;nEv152<460;++nEv152){
                const auto* bossEv152=findMobEv152(RegulatorId);
                requireEv152(liveEv152()&&bossEv152&&g.regulatorShielded()==closedEv152,"Unexpected state before actual blade contact");
                const float beforeEv152=bossEv152->hp;const auto serialEv152=g.combatSerial;
                strikeEv152(bossEv152->at,false);
                for(const auto& hitEv152:g.combatContacts)if(hitEv152.serial>serialEv152&&hitEv152.enemyId==RegulatorId&&hitEv152.source==CombatSource::Blade){
                    const auto* afterBossEv152=findMobEv152(RegulatorId);
                    const float afterEv152=afterBossEv152?afterBossEv152->hp:0.f;
                    contactLogEv152<<closedEv152<<','<<tickEv152<<','<<hitEv152.serial<<','<<int(hitEv152.kind)<<','<<beforeEv152<<','<<afterEv152<<','<<hitEv152.damage<<'\n';
                    contactLogEv152.flush();releaseEv152();
                    pictureEv152(closedEv152?"04-closed-contact":"08-open-contact","actual-blade");
                    requireEv152(closedEv152?(hitEv152.kind==CombatKind::Blocked&&hitEv152.damage==0.f&&beforeEv152==afterEv152):
                        (hitEv152.kind==CombatKind::Hit&&hitEv152.damage>0.f&&beforeEv152>afterEv152),"Actual contact damage did not match shield");
                    return;
                }
            }
            requireEv152(false,"No genuine blade contact");
        };
        contactEv152(true);
        waitEv152(16);
        requireEv152(liveEv152()&&g.regulatorShielded(),"Actual closed feedback was interrupted");
        pictureEv152("05-closed-counter-window","normal-wait");
        for(unsigned iEv152=0;iEv152<2;++iEv152){
            const V pointEv152=dawnPrism(int(iEv152));const uint32_t flagEv152=iEv152?DawnPrismRight:DawnPrismLeft;
            for(unsigned nEv152=0;nEv152<320&&!(g.s.dawn&flagEv152);++nEv152){
                requireEv152(liveEv152()&&g.regulatorShielded(),"Shield opened before both prisms");
                steerEv152(pointEv152,.95f);
                key(pulseEv152,horizontal(g.s.at,pointEv152)<4.2f&&std::abs(g.s.at.y-pointEv152.y)<3.5f&&g.pulseDelay<=0.f);
                defendEv152();stepEv152();edgesEv152();
            }
            releaseEv152();requireEv152(liveEv152()&&(g.s.dawn&flagEv152)&&g.regulatorShielded()==(iEv152==0),"Prism did not produce original shield state");
            if(const auto* bossEv152=findMobEv152(RegulatorId))faceEv152(bossEv152->at);
            pictureEv152(iEv152?"07-two-prisms-open":"06-one-prism-still-closed","actual-pulse");
        }
        contactEv152(false);
        std::ofstream(proofEv152/L"completed.txt")<<"closed_contact=1\none_prism_still_closed=1\ntwo_prisms_open=1\nopen_damage=1\n";
        return;
    }
    const auto& old=shoreStops()[6];
    const V deskEv152{BreakwaterLens::x,0.f,BreakwaterLens::z},poseEv152{BreakwaterLens::stepX,0.f,BreakwaterLens::stepZ},
        oldApproachEv152{old.x+1.1f,0.f,old.z};
    walkEv152({-42.1f,0.f,95.9f});walkEv152({-41.7f,0.f,86.4f});walkEv152(poseEv152);
    requireEv152(!g.breakwaterLensTarget()&&!g.breakwaterLens.turned,"New interaction present before reward");
    pictureEv152("03-no-new-interaction","walk");
    walkEv152(oldApproachEv152);
    requireEv152(g.target==&old&&(!bit(g.s.dead,10)||!bit(g.s.dead,11)),"Missing actual guarded old interaction");
    tapEv152(eEv152);stepEv152();
    requireEv152(liveEv152()&&!bit(g.s.relic,1)&&g.status.find(L"故障守卫")!=std::wstring::npos,"Old E did not require both guards");
    pictureEv152("04-old-guard-gate","old-E");
    for(unsigned nEv152=0;nEv152<1250&&(!bit(g.s.dead,10)||!bit(g.s.dead,11));++nEv152){
        const auto* firstEv152=findMobEv152(10);const auto* secondEv152=findMobEv152(11);
        const auto* pickEv152=!firstEv152?secondEv152:(!secondEv152||horizontal(g.s.at,firstEv152->at)<horizontal(g.s.at,secondEv152->at)?firstEv152:secondEv152);
        requireEv152(liveEv152()&&pickEv152,"Old guard missing");strikeEv152(pickEv152->at,true);
    }
    releaseEv152();requireEv152(liveEv152()&&bit(g.s.dead,10)&&bit(g.s.dead,11)&&!bit(g.s.relic,1),"Both original guards were not really cleared");
    pictureEv152("05-guards-cleared","combat");
    walkEv152(oldApproachEv152);requireEv152(g.target==&old,"Old reward marker missing");
    tapEv152(eEv152);requireEv152(g.talk.title==old.title&&g.talk.first==L"取走装备","Old E did not open the real reward");
    pictureEv152("06-old-reward","old-E");
    for(unsigned nEv152=0;nEv152<6&&talkPage+1<talkPages;++nEv152){tapEv152(VK_NEXT);stepEv152();}
    tapEv152(VK_RETURN);stepEv152();
    Save rewardEv152{};
    const auto afterEv152=bytesEv152();
    requireEv152(liveEv152()&&g.read(rewardEv152)&&afterEv152!=parentEv152&&bit(rewardEv152.relic,1)&&g.relicEquipped(1)&&
        bit(rewardEv152.dead,10)&&bit(rewardEv152.dead,11)&&g.s.echo==seedEv152.echo&&g.s.archive==seedEv152.archive,
        "Old confirmation did not produce the actual equipment record");
    const auto revisionEv152=g.saveRevision;
    requireEv152(g.status!=L"先击败守护遗迹的两台故障守卫","Stale actual guard denial remained after true saved award");
    pictureEv152("07-old-reward-claimed","Enter");
    walkEv152(poseEv152);faceEv152(deskEv152);
    requireEv152(g.target&&g.target->kind==Kind::BreakwaterLens&&g.grounded&&!g.swimming,"No recorder prompt from solid dry position");
    pictureEv152("08-original-view-closed","normal-look");
    walkEv152({-37.7264f,0.f,79.4320f});walkEv152({-37.598858f,0.f,78.123194f});
    requireEv152(g.target&&g.target->kind==Kind::BreakwaterLens&&g.grounded&&!g.swimming,
                 "No ordinary E from the dry side, separate from captured view");
    pictureEv152("08b-recorder-closed-side","ordinary-side-walk");
    tapEv152(eEv152);waitEv152(17);
    requireEv152(liveEv152()&&g.breakwaterLens.turned&&g.breakwaterLens.reveal>=.99f&&g.saveRevision==revisionEv152&&bytesEv152()==afterEv152,
            "Ordinary recorder E did not open, or changed archive");
    pictureEv152("09-recorder-open-side","new-E");
    walkEv152({-35.8f,0.f,82.f});waitEv152(18);
    requireEv152(liveEv152()&&!g.breakwaterLens.turned&&g.breakwaterLens.reveal<=.001f&&g.saveRevision==revisionEv152&&bytesEv152()==afterEv152,
            "Leaving did not restore local recorder or changed archive");
    pictureEv152("10-left-and-closed","walk");
    walkEv152(poseEv152);faceEv152(deskEv152);
    requireEv152(g.target&&g.target->kind==Kind::BreakwaterLens&&!g.breakwaterLens.turned,"Return did not permit reuse");
    pictureEv152("11-returned-and-closed","normal-look");
    tapEv152(eEv152);waitEv152(17);
    requireEv152(liveEv152()&&g.breakwaterLens.turned&&g.breakwaterLens.reveal>=.99f,"No ordinary repeat");
    waitEv152(143);
    requireEv152(liveEv152()&&!g.breakwaterLens.turned&&g.breakwaterLens.reveal<=.001f&&g.saveRevision==revisionEv152&&bytesEv152()==afterEv152&&
        g.relicEquipped(1)&&std::abs(g.guardWindow()-.51f)<.001f,"Automatic reset or original equipment guard effect missing");
    pictureEv152("12-timed-close-and-control","normal-wait");
    std::ofstream(proofEv152/L"completed.txt")<<"old_guard_gate=1\nreward_and_guard=1\ndry_recorder=1\nleave_and_reset=1\nrepeat_timeout=1\n";
}
