// Include in Desktop's public section. No save editor or preview path.
// filmSubtitle() calls recordBridgeSubtitleA02(line,alpha) after its draw when a02Collect is true.
bool a02Collect=false;
std::wstring a02Subtitle;
float a02SubtitleAlpha=0.f;
int a02SubtitleCount=0;
void recordBridgeSubtitleA02(std::wstring_view lineA02,float alphaA02){
    a02Subtitle.assign(lineA02);
    a02SubtitleAlpha=alphaA02;
    ++a02SubtitleCount;
}

int verifyBridgeA02(const std::filesystem::path& rootA02,bool skipA02){
    const auto copyA02=rootA02/L"isolated.save",proofA02=rootA02/L"proof";
    if(win||screen!=Screen::Title||!g.savePath.empty()||g.preview||r.width!=1366u||r.height!=768u||
       !rootA02.is_absolute()||rootA02!=rootA02.lexically_normal()||rootA02.filename().empty()||
       !std::filesystem::is_regular_file(copyA02)||std::filesystem::hard_link_count(copyA02)!=1||
       (GetFileAttributesW(copyA02.c_str())&FILE_ATTRIBUTE_REPARSE_POINT))return 2;
    for(auto parentA02=rootA02;parentA02!=parentA02.root_path();parentA02=parentA02.parent_path())
        if(GetFileAttributesW(parentA02.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)return 2;
    for(const auto* nameA02:{L"isolated.save.tmp",L"isolated.save.legacy",L"controls.txt",L"controls.txt.tmp",L"audio.txt",L"audio.tmp"})
        if(std::filesystem::exists(std::filesystem::symlink_status(rootA02/nameA02)))return 2;
    if(!std::filesystem::create_directory(proofA02))return 2;
    int stepA02=0;
    const char* stageA02="init";
    try{
        std::ofstream framesA02(proofA02/L"frames.csv"),hitsA02(proofA02/L"contacts.csv"),
            textA02(proofA02/L"lines.csv"),eventsA02(proofA02/L"events.csv");
        for(auto* fileA02:{&framesA02,&hitsA02,&textA02,&eventsA02}){
            fileA02->exceptions(std::ios::badbit|std::ios::failbit);
            *fileA02<<std::setprecision(10);
        }
        framesA02<<"frame,leg,play,cut,intro,cine_time,time,dialog,page,pages,submissions,alpha,preview,failed,chapter,dead,side,"
            "crew,order,pending,cp_pending,revision,x,y,z,yaw,pitch,facing,hp,shield,hurt_at,stamina,guard,guard_cd,dash,swing_cd,"
            "blade,age,contacts,serial,phase,lamps,echo,pass,camera,reset,eye_x,eye_y,eye_z,aim_x,aim_y,aim_z,"
            "fov,center_ok,left_ok,right_ok,projected,px,py,forward,left,right,use,enter,esc,attack";
        for(int idA02=5;idA02<=7;++idA02)for(const char* fieldA02:{"x","y","z","hp","charge","recovery","stun","pattern","seq","bearing"})
            framesA02<<",e"<<idA02<<'_'<<fieldA02;
        framesA02<<'\n';
        hitsA02<<"frame,serial,kind,source,id,time,damage,shield,ox,oy,oz\n";
        textA02<<"frame,type,page,alpha,utf16be_hex\n";
        eventsA02<<"event,frame,time,revision,disk_order,disk_pending,disk_dead,disk_x,disk_z,disk_hp,disk_shield\n";
        const auto needA02=[](bool validA02,const char* whyA02){
            if(!validA02)throw std::runtime_error(whyA02);
        };
        g.savePath=copyA02;refreshContinueCard();
        Save seedA02{};
        needA02(g.hasSave&&g.read(seedA02)&&seedA02.chapter==1&&seedA02.shipDeck==ShipDeck::Lower&&
            seedA02.reactor&&!seedA02.order&&!seedA02.bridgeIntroPending&&seedA02.dead==28u&&(seedA02.crew&1u),
            "Expected the normal post-reactor checkpoint");
        const UINT goA02=bindings.key(Control::Forward),useA02=bindings.key(Control::Interact),attackA02=bindings.key(Control::Attack);
        const auto enemyA02=[&](int idA02)->const Enemy*{
            for(const auto& foeA02:g.enemies)if(foeA02.id==idA02&&!foeA02.simulated)return &foeA02;
            return nullptr;
        };
        const auto liveA02=[&](){
            return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.hp>0.f;
        };
        const auto wordsA02=[&](const char* typeA02,std::wstring_view valueA02,float alphaA02){
            textA02<<stepA02<<','<<typeA02<<','<<talkPage<<','<<alphaA02<<','<<std::hex<<std::setfill('0');
            for(const wchar_t chA02:valueA02)textA02<<std::setw(4)<<static_cast<unsigned>(chA02);
            textA02<<std::dec<<'\n';
        };
        v80InspectCamera=true;
        a02Collect=true;
        const auto tickA02=[&](const char* legA02){
            stageA02=legA02;
            const auto previousA02=g.combatSerial;
            v80Fov=0.f;a02Subtitle.clear();a02SubtitleCount=0;a02SubtitleAlpha=0.f;
            frame(1.f/30.f);++stepA02;
            const bool validCamA02=v80Fov>0.f;
            float pxA02=0.f,pyA02=0.f;
            const bool projectedA02=validCamA02&&r.project(g.s.at+V{0,1.45f,0},pxA02,pyA02);
            const bool dialogA02=!g.talk.title.empty();
            framesA02<<stepA02<<','<<legA02<<','<<(screen==Screen::Play)<<','<<int(cinema)<<','<<(cinema==Cutscene::Confrontation)
                <<','<<cineTime<<','<<g.time<<','<<dialogA02<<','<<talkPage<<','<<talkPages<<','<<a02SubtitleCount
                <<','<<a02SubtitleAlpha<<','<<g.preview<<','<<g.saveFailed<<','<<g.s.chapter<<','<<g.s.dead<<','<<g.s.side
                <<','<<g.s.crew<<','<<g.s.order<<','<<g.s.bridgeIntroPending<<','<<g.checkpoint.bridgeIntroPending<<','<<g.saveRevision
                <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<g.pitch<<','<<g.facing
                <<','<<g.s.hp<<','<<g.s.shield<<','<<g.lastHurt<<','<<g.s.stamina<<','<<g.guard<<','<<g.guardDelay<<','<<g.dash<<','<<g.swingDelay
                <<','<<g.blade.phase<<','<<g.blade.age<<','<<g.bladeContacts<<','<<g.combatSerial<<','<<g.bridge.phase
                <<','<<g.bridge.lamps<<','<<g.bridge.echoTimer<<','<<g.combatDrawPass<<','<<validCamA02<<','<<(validCamA02&&v80CameraReset);
            for(const V vecA02:{validCamA02?eye:V{},validCamA02?v80Aim:V{}})
                framesA02<<','<<vecA02.x<<','<<vecA02.y<<','<<vecA02.z;
            framesA02<<','<<v80Fov<<','<<(validCamA02&&v80CenterClear)<<','<<(validCamA02&&v80LeftClear)<<','
                <<(validCamA02&&v80RightClear)<<','<<projectedA02<<','<<pxA02<<','<<pyA02;
            for(const UINT codeA02:{goA02,UINT(VK_LEFT),UINT(VK_RIGHT),useA02,UINT(VK_RETURN),UINT(VK_ESCAPE),attackA02})
                framesA02<<','<<int(held[codeA02]);
            for(int idA02=5;idA02<=7;++idA02){
                const auto* foeA02=enemyA02(idA02);
                if(!foeA02){framesA02<<",0,0,0,0,0,0,0,0,0,0";continue;}
                framesA02<<','<<foeA02->at.x<<','<<foeA02->at.y<<','<<foeA02->at.z<<','<<foeA02->hp<<','<<foeA02->charge
                    <<','<<foeA02->recovery<<','<<foeA02->stun<<','<<foeA02->pattern<<','<<foeA02->sequence<<','<<foeA02->attackBearing;
            }
            framesA02<<'\n';
            for(const auto& hitA02:g.combatContacts)if(hitA02.serial>previousA02)
                hitsA02<<stepA02<<','<<hitA02.serial<<','<<int(hitA02.kind)<<','<<int(hitA02.source)<<','<<hitA02.enemyId
                    <<','<<hitA02.time<<','<<hitA02.damage<<','<<hitA02.shield<<','<<hitA02.origin.x<<','<<hitA02.origin.y<<','<<hitA02.origin.z<<'\n';
            if(a02SubtitleCount)wordsA02("subtitle",a02Subtitle,a02SubtitleAlpha);
            if(dialogA02){
                wordsA02("title",g.talk.title,1.f);wordsA02("body",g.talk.body,1.f);wordsA02("confirm",g.talk.first,1.f);
            }
            framesA02.flush();hitsA02.flush();textA02.flush();
            needA02(!g.preview&&!g.saveFailed&&(stepA02==1||(screen==Screen::Play&&g.s.chapter==1)),
                "Unexpected menu, chapter, preview or save failure");
        };
        const auto tapA02=[&](UINT codeA02,const char* legA02){
            key(codeA02,true);tickA02(legA02);key(codeA02,false);
        };
        const auto markA02=[&](const char* eventA02){
            Save diskA02{};
            needA02(g.read(diskA02),"Unreadable checkpoint");
            eventsA02<<eventA02<<','<<stepA02<<','<<g.time<<','<<g.saveRevision<<','<<diskA02.order
                <<','<<diskA02.bridgeIntroPending<<','<<diskA02.dead<<','<<diskA02.at.x<<','<<diskA02.at.z<<','<<diskA02.hp<<','<<diskA02.shield<<'\n';
            eventsA02.flush();
            needA02(g.checkpoint.order==diskA02.order&&g.checkpoint.bridgeIntroPending==diskA02.bridgeIntroPending&&
                g.checkpoint.dead==diskA02.dead&&horizontal(g.checkpoint.at,diskA02.at)<.005f,"Memory and disk disagree");
            std::filesystem::copy_file(copyA02,proofA02/(std::string(eventA02)+".save"));
        };
        tickA02("title");
        needA02(screen==Screen::Title&&!buttons.empty(),"Continue card absent");
        tapA02(VK_RETURN,"resume");
        needA02(liveA02()&&horizontal(g.s.at,seedA02.at)<.01f&&g.s.dead==seedA02.dead&&g.saveRevision==0u,
            "Title did not restore the original checkpoint");
        markA02("resume");
        for(const V goalA02:{V{.48f,0,9.52f},V{.48f,0,13.60f},V{.48f,0,18.60f},V{.40f,0,22.80f},V{5.19f,0,24.20f}}){
            for(int walkA02=0;walkA02<230&&horizontal(goalA02,g.s.at)>.23f&&liveA02();++walkA02){
                const auto deltaA02=goalA02-g.s.at;
                const float turnA02=wrap(std::atan2(deltaA02.x,deltaA02.z)-g.yaw);
                key(VK_LEFT,turnA02<-.035f);key(VK_RIGHT,turnA02>.035f);key(goA02,std::abs(turnA02)<.075f);
                tickA02("walk");
            }
            key(VK_LEFT,false);key(VK_RIGHT,false);key(goA02,false);tickA02("settle");
            needA02(liveA02()&&horizontal(g.s.at,goalA02)<.35f,"Black box approach blocked");
        }
        needA02(g.target==&flightStops()[10],"Missing black box target");
        tapA02(useA02,"open");
        needA02(g.talk.title==flightStops()[10].title&&g.talk.first==L"写入航志","Unexpected black box dialogue");
        markA02("dialog");
        for(int pageA02=0;pageA02<20&&!g.talk.title.empty();++pageA02){
            for(int readA02=0;readA02<15;++readA02)tickA02("read");
            tapA02(VK_RETURN,talkPage+1<talkPages?"page":"confirm");
        }
        needA02(cinema==Cutscene::Confrontation&&cineTime==0.f&&g.s.bridgeIntroPending&&g.saveRevision==1u,
            "Signature did not start the confrontation");
        markA02("signed");
        const float freezeA02=g.time;
        bool sawFirstA02=false,sawSecondA02=false;
        for(int shotA02=0;shotA02<210&&cinema==Cutscene::Confrontation;++shotA02){
            if(skipA02&&shotA02==24)tapA02(VK_ESCAPE,"skip");
            else tickA02("film");
            needA02(g.time==freezeA02,"Combat advanced before handoff");
            if(cinema==Cutscene::Confrontation&&a02SubtitleCount&&a02SubtitleAlpha>.5f){
                if(cineTime<3.25f)sawFirstA02=true;
                else sawSecondA02=true;
            }
        }
        needA02(liveA02()&&!g.s.bridgeIntroPending&&g.s.order&&g.saveRevision==2u&&a02SubtitleCount==0,
            "Intro did not return cleanly");
        markA02("handoff");
        const auto firstInputA02=[&](bool retryA02){
            const auto oldContactsA02=g.bladeContacts;
            const float yawA02=g.yaw;
            key(VK_RIGHT,true);key(attackA02,true);
            tickA02(retryA02?"retry_input":"first_input");
            key(attackA02,false);key(VK_RIGHT,false);
            markA02(retryA02?"retry_input":"first_input");
            needA02(liveA02()&&g.blade.phase==1&&wrap(g.yaw-yawA02)>.01f,
                "First blade or view input was dropped");
            for(int windowA02=0;windowA02<12&&liveA02();++windowA02)tickA02(retryA02?"retry_follow":"first_follow");
            needA02(g.bladeContacts==oldContactsA02+1u,"The first blade input did not produce one contact");
        };
        firstInputA02(false);
        // Stay exposed following the first swing. No edits to enemies, gear or health.
        for(int waitA02=0;waitA02<950&&g.talk.title.empty();++waitA02){
            needA02(cinema==Cutscene::None||cinema==Cutscene::BridgeFracture,"Unexpected interlude");
            if(cinema==Cutscene::BridgeFracture&&skipA02&&cineTime>.75f)tapA02(VK_ESCAPE,"late_skip");
            else tickA02("receive");
        }
        needA02(g.s.hp==0.f&&g.talk.title==L"生命信号中断"&&g.talk.first==L"返回检查点",
            "No real defeat or missing retry prompt");
        markA02("defeat");
        for(int hangA02=0;hangA02<10;++hangA02)tickA02("defeat_hold");
        tapA02(VK_RETURN,"retry");
        needA02(liveA02()&&g.s.hp==100.f&&g.s.shield==100.f&&g.s.stamina==100.f&&g.s.order&&!g.s.bridgeIntroPending&&
            g.s.dead==g.checkpoint.dead&&horizontal(g.s.at,g.checkpoint.at)<.01f&&g.bladeContacts==0u&&
            g.bridge.echoTimer==0.f&&!g.bridge.phase&&g.bridge.lamps==0u,"Retry restored stale combat state");
        markA02("restored");
        firstInputA02(true);
        bool encounteredA02=false;
        for(int retryStepA02=0;retryStepA02<160&&liveA02();++retryStepA02){
            const auto serialA02=g.combatSerial;
            tickA02("reengage");
            for(const auto& contactA02:g.combatContacts)
                if(contactA02.serial>serialA02&&contactA02.source==CombatSource::Enemy&&contactA02.enemyId==BridgeGuardId)
                    encounteredA02=true;
            if(encounteredA02)break;
        }
        needA02(liveA02()&&encounteredA02&&!g.s.bridgeIntroPending&&g.saveRevision==2u,
            "Bridge guard did not reengage cleanly");
        markA02("reengaged");
        needA02(sawFirstA02&&sawSecondA02!=skipA02,"Missing or unexpected submitted confrontation lines");
        a02Collect=false;v80InspectCamera=false;
        return 0;
    }catch(const std::exception& errorA02){
        a02Collect=false;v80InspectCamera=false;
        std::ofstream(proofA02/L"failure.txt")<<stageA02<<" frame="<<stepA02<<" reason="<<errorA02.what()<<'\n';
        return 1;
    }
}
