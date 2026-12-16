{
    // Re-enter at the shore, the manifest checkpoint, or the beacon decision.
    constexpr float coastDt=1.f/30.f;
    const UINT coastF=bindings.key(Control::Forward),coastB=bindings.key(Control::Back);
    const UINT coastL=bindings.key(Control::Left),coastR=bindings.key(Control::Right);
    const UINT coastJump=bindings.key(Control::Jump),coastTrace=bindings.key(Control::Trace);
    const UINT coastInteract=bindings.key(Control::Interact);
    const auto& coastSites=shoreStops();
    const auto coastShipSide=g.s.side&~(VaultOpened|VaultRead|ShoreRadioMask);
    const auto coastSide=coastShipSide|VaultOpened|VaultRead|(routeEast?0u:ShoreRadioStarted);
    const int coastDock=routeEast?0:2,coastEcho=routeEast?11:7,coastVote=routeEast?2:1;
    std::ofstream coastText(bProof/L"coast-dialogues.txt",std::ios::binary);
    bRequire(coastText.good(),"Cannot open coast dialogue evidence");
    const auto coastMark=[&](const std::string& name){bMark("coast-"+name);};
    const auto coastLive=[&](){
        bRequire(screen==Screen::Play&&!g.preview&&!g.saveFailed&&g.s.hp>0.f&&
                 (g.s.chapter==2||g.s.chapter==3)&&g.s.shipWindowSeen&&g.s.shipWalkedAshore&&
                 g.s.crew==1&&g.s.order&&g.s.reactor,"Coast campaign interrupted");
    };
    const auto coastTick=[&](){bTick(coastDt);coastLive();};
    const auto coastTap=[&](UINT code){bTap(code,coastDt);coastLive();};
    const auto coastCheck=[&](const std::string& name){
        coastLive();
        Save disk{};
        bRequire(g.read(disk)&&disk.chapter==g.s.chapter&&disk.shipWindowSeen&&disk.shipWalkedAshore&&
                 disk.order==g.s.order&&disk.reactor==g.s.reactor&&disk.hp>0.f&&disk.crew==g.s.crew&&
                 disk.side==g.s.side&&disk.echo==g.s.echo&&disk.archive==g.s.archive&&disk.ending==g.s.ending&&
                 disk.beaconIntroPending==g.s.beaconIntroPending&&disk.dawn==g.s.dawn&&
                 disk.dawnChoice==g.s.dawnChoice&&disk.finalChoice==g.s.finalChoice,
                 "Coast checkpoint does not match live campaign");
        coastMark(name);
    };
    const auto coastStop=[&](){
        for(UINT code:{coastF,coastB,coastL,coastR,coastJump})key(code,false);
    };
    const auto coastWalk=[&](float x,float z){
        const V goal{x,0,z};
        float best=horizontal(g.s.at,goal);
        int stale=0,climb=0;
        for(int n=0;n<520;++n){
            bRequire(cinema==Cutscene::None&&g.talk.title.empty(),"Coast walking interrupted");
            if(horizontal(g.s.at,goal)<.24f){coastStop();return;}
            const V delta=goal-g.s.at;
            float bearing=wrap(std::atan2(delta.x,delta.z)-g.yaw);
            if(stale==4&&g.grounded)climb=14;
            if(stale>=15){
                const int cycle=(stale-15)%80;
                if(cycle<12)bearing+=PI*.5f;
                else if(cycle>=32&&cycle<59)bearing-=PI*.5f;
            }
            const float dx=std::sin(bearing),dz=std::cos(bearing);
            key(coastF,dz>.38268f);key(coastB,dz<-.38268f);
            key(coastR,dx>.38268f);key(coastL,dx<-.38268f);
            key(coastJump,climb>0);if(climb>0)--climb;
            coastTick();
            const float gap=horizontal(g.s.at,goal);
            if(gap<best-.015f){best=gap;stale=0;}else ++stale;
        }
        coastStop();
        coastMark("blocked-x"+std::to_string(x)+"-z"+std::to_string(z));
        bRequire(false,"Coast waypoint unreachable");
    };
    const auto coastFace=[&](float bearing){
        for(int n=0;n<68;++n){
            const float turn=wrap(bearing-g.yaw);
            if(std::abs(turn)<.034f)break;
            key(VK_LEFT,turn<0.f);key(VK_RIGHT,turn>0.f);coastTick();
        }
        key(VK_LEFT,false);key(VK_RIGHT,false);coastTick();
        bRequire(std::abs(wrap(bearing-g.yaw))<.034f,"Coast camera turn failed");
    };
    const auto coastSettle=[&](){
        coastStop();coastTick();
        for(int n=0;n<72&&!g.grounded;++n)coastTick();
        bRequire(g.grounded&&cinema==Cutscene::None&&g.talk.title.empty(),"Coast interaction interrupted");
    };
    const auto coastPages=[&](const std::string& name){
        const auto revision=g.saveRevision;
        const std::wstring words=g.talk.title+L"\n"+g.talk.body+L"\n"+g.talk.first+L"\n"+g.talk.second+L"\n";
        const int length=static_cast<int>(words.size());
        const int sizeBytes=WideCharToMultiByte(CP_UTF8,0,words.data(),length,nullptr,0,nullptr,nullptr);
        bRequire(sizeBytes>0&&!g.talk.title.empty()&&talkPage==0,"Coast dialogue failed to open");
        std::string utf8(static_cast<size_t>(sizeBytes),'\0');
        bRequire(WideCharToMultiByte(CP_UTF8,0,words.data(),length,utf8.data(),sizeBytes,nullptr,nullptr)==sizeBytes,
                 "Coast dialogue conversion failed");
        coastText<<"[coast-"<<name<<"] revision="<<revision<<" pages="<<talkPages<<'\n'<<utf8<<'\n';
        coastText.flush();bRequire(coastText.good(),"Coast dialogue write failed");
        coastMark(name+"-dialog");
        for(int n=0;n<16&&talkPage+1<talkPages;++n){
            const auto prior=talkPage;
            coastTap(VK_NEXT);
            bRequire(talkPage==prior+1,"Coast dialogue did not advance one page");
        }
        bRequire(talkPage+1==talkPages&&revision==g.saveRevision,"Incomplete coast dialogue or early save");
    };
    const auto coastUse=[&](const std::string& name,const Stop& site,const wchar_t* label,
                            bool writes,bool second=false,const wchar_t* clue=nullptr){
        coastSettle();
        coastMark(name+"-before");
        bRequire(g.target==&site,"Wrong coast interaction target");
        const auto revision=g.saveRevision;
        coastTap(coastInteract);
        coastPages(name);
        const auto* title=(site.kind==Kind::Vault&&(g.s.side&VaultOpened))?L"借来的那一秒":site.title;
        bRequire(g.talk.title==title&&(second?g.talk.second:g.talk.first)==label&&
                 (!clue||g.talk.body.find(clue)!=std::wstring::npos)&&g.saveRevision==revision,
                 "Coast dialogue, branch clue or save timing mismatch");
        coastTap(second?UINT('2'):UINT(VK_RETURN));
        bRequire(g.saveRevision==revision+(writes?1u:0u)&&(cinema!=Cutscene::None||g.talk.title.empty()),
                 "Coast selection did not close or committed an unexpected number of times");
        coastCheck(name);
    };


    const auto coastPost=[&](){
        coastWalk(33,45);coastFace(PI);coastWalk(33,40);coastWalk(33,35.5f);coastSettle();
        coastUse("post-office",coastSites[1],L"收录残响",true,false,
                 routeEast?L"笔该落在哪儿":L"你从名单上念了个名字");
        bRequire(g.s.echo==(routeEast?2:3),"Post office collected out of order");
        coastTick();
    };
    const auto coastRecord=[&](const std::string& name){
        coastTap(coastTrace);
        bRequire(g.trace.state==TraceState::Recording,"Coast recording did not start");
        coastMark(name+"-recording");
        for(int n=0;n<90&&g.trace.state==TraceState::Recording;++n)coastTick();
        bRequire(g.trace.state==TraceState::Playing,"Coast playback did not start");
        coastMark(name+"-playing");
    };
    const auto coastCooldown=[&](float expected){
        for(int n=0;n<90&&g.trace.state==TraceState::Playing;++n)coastTick();
        bRequire(g.trace.state==TraceState::Idle&&std::abs(g.trace.cooldown-expected)<.001f,
                 "Unexpected vault cooldown");
        coastMark("cooldown-"+std::to_string(g.trace.cooldown));
    };
    const auto coastFilm=[&](bool ferry){
        const std::string name=ferry?"ferry":"beacon";
        const auto movie=ferry?Cutscene::DawnArrival:Cutscene::Ending;
        const float duration=ferry?FerryDuration:BeaconCinemaDuration;
        const auto revision=g.saveRevision;
        bRequire(cinema==movie&&cineTime<.05f&&g.s.chapter==2,"Coast film failed to launch");
        coastMark(name+"-start");
        int frames=0;
        bool arrived=false;
        while(cinema==movie&&frames<510){
            coastTick();++frames;
            if(ferry&&!arrived&&g.s.chapter==3){
                bRequire(!g.dawnPassagePending&&g.saveRevision==revision+1u,"Ferry did not commit at berth");
                coastCheck("arrival");arrived=true;
            }
        }
        bRequire(cinema==Cutscene::None&&float(frames)*coastDt>=duration-.001f&&arrived==ferry&&
                 g.saveRevision==revision+1u&&!g.s.beaconIntroPending&&g.s.ending==coastVote&&
                 g.s.chapter==(ferry?3:2),"Coast film skipped or checkpoint mismatch");
        coastCheck(name+"-finished");coastPages(name+"-receipt");
        bRequire(g.talk.title==(ferry?L"第三章 · 晨昏带":routeEast?L"舰桥收到了今天":L"一盏灯晚亮了三分钟")&&
                 g.talk.first==(ferry?L"走向蓝窗":L"继续盐海旅程"),"Coast film receipt mismatch");
        coastTap(VK_RETURN);coastTick();
        bRequire(g.talk.title.empty()&&cinema==Cutscene::None&&g.saveRevision==revision+1u,
                 "Coast receipt did not return control cleanly");
        coastMark(name+"-control");
    };
    if(rbCoast){
        coastCheck("landed");
        bRequire(g.s.chapter==2&&cinema==Cutscene::None&&g.talk.title.empty()&&(coastShipSide&BridgeSignalRead)&&
                 g.s.side==coastShipSide&&!g.s.echo&&!g.s.archive&&!g.s.ending&&
                 !g.s.beaconIntroPending&&!g.dawnPassagePending&&!g.s.dawn&&!g.s.dawnChoice&&!g.s.finalArc&&!g.s.finalChoice,
                 "Expected fresh shore progress after the bridge");
        for(float z:{-50.8f,-47.2f,-43.f,-39.f,-34.2f,-29.2f})coastWalk(shoreLandingTrailCenter(z),z);
        coastWalk(RadioPathFork.x,RadioPathFork.z);coastSettle();
        bRequire(g.target==&shoreRadioStops()[0],"No radio offer at fork");
        coastMark("radio-offer");
        if(routeEast){
            coastMark("east-radio-bypassed");
            for(V p:RadioEastPath)coastWalk(p.x,p.z);
            coastWalk(23,-8);coastWalk(31,-4);coastWalk(38,1);coastWalk(38,19);coastWalk(38,34);coastWalk(38,45);
            coastPost();
            bRequire(g.s.side==coastShipSide&&!g.s.archive,"East route triggered a skipped objective");
            coastFace(0);coastWalk(33,49);coastWalk(14,49);coastWalk(6,49);
            coastWalk(4,35);coastWalk(1,25);coastWalk(-10,22);coastWalk(-19.3f,23.6f);
        }else{
            coastUse("west-receiver",shoreRadioStops()[0],L"查找两座天线",true);
            bRequire((g.s.side&ShoreRadioMask)==ShoreRadioStarted,"Radio task not accepted");
            coastTick();
            for(V p:RadioWestPath)coastWalk(p.x,p.z);
            for(V p:RadioDockPath)coastWalk(p.x,p.z);
            coastWalk(-29,4.3f);coastUse("west-dock",coastSites[7],L"写入航志",true);
            bRequire(g.s.archive==2&&!g.s.echo,"Dock archive affected memory progress");
            coastTick();coastWalk(-26,11);coastWalk(-24.7f,19);
        }

        coastWalk(-22,23.6f);coastUse("vault-instructions",sideStops()[2],L"去看踏板",false);coastTick();
        const int coastStart=routeEast?1:0;
        const V coastFrom=vaultPlate(coastStart),coastTo=vaultPlate(1-coastStart);
        coastWalk(coastFrom.x,coastFrom.z);coastSettle();
        const auto coastBefore=g.saveRevision;
        bRequire(g.onPlate(g.s.at,coastStart)&&!(g.s.side&(VaultOpened|VaultRead)),"Invalid vault start");
        coastRecord("vault");
        coastWalk(coastTo.x,coastTo.z);
        bRequire(g.trace.state==TraceState::Playing&&g.onPlate(g.s.at,1-coastStart)&&
                 g.onPlate(g.trace.at,coastStart)&&g.plateSync>0.f,"Vault plates did not link");
        coastMark("vault-linked");
        for(int n=0;n<70&&!(g.s.side&VaultOpened);++n)coastTick();
        bRequire(g.plateSync>=VaultHold&&(g.s.side&VaultOpened)&&!(g.s.side&VaultRead)&&
                 g.saveRevision==coastBefore+1u,"Vault did not open once");
        coastCheck("vault-open");
        coastCooldown(8.f);
        coastWalk(-22,25);coastUse("vault-manifest",sideStops()[2],L"带走名单",true);
        bRequire(g.s.side==coastSide&&g.s.echo==(routeEast?2:0),"Unexpected vault reward");
    }else if(rbAbility){
        bRequire(g.s.side==coastSide&&g.s.echo==(routeEast?2:0)&&g.s.archive==coastDock&&!g.s.ending&&
                 g.trace.state==TraceState::Idle&&g.canTrace(),"Manifest did not survive restart");
        coastCheck("manifest-restored");
        for(int n=0;n<255&&g.trace.cooldown>0.f;++n)coastTick();
        coastRecord("upgraded");coastCooldown(5.5f);

        coastWalk(-22,30.4f);coastWalk(-23,33);coastWalk(-33.3f,33);coastWalk(-33,37);coastWalk(-39,40);
        coastFace(-1.04f);coastWalk(-45.5f,43);coastSettle();
        coastUse("archive-hall",coastSites[0],L"收录残响",true,false,
                 routeEast?L"邮局留的那个空位":L"你低头看着候船名单");
        bRequire(g.s.echo==(routeEast?3:1),"Archive hall collected out of order");
        coastTick();
        if(!routeEast){
            coastFace(0);coastWalk(-39,48);coastWalk(-22,49);coastWalk(0,49);coastWalk(14,49);coastWalk(29,49);
            coastPost();
        }
        bRequire(g.s.echo==3&&g.s.archive==coastDock&&g.s.side==coastSide&&!g.s.ending,
                 "Coast two-memory route mismatch");
        coastMark("two-echoes");
        coastFace(0);
        if(routeEast){
            coastWalk(-45,44);coastWalk(-42,44);coastWalk(-39,48);coastWalk(-22,49);coastWalk(-16,54);
            coastWalk(-16,72);coastWalk(-16,94);coastWalk(-24,108);coastWalk(-34,111);coastWalk(-42,111);coastWalk(-47,108.5f);
        }else{
            coastWalk(33,40);coastWalk(33,45);coastWalk(29,49);coastWalk(29,64);
            coastWalk(29,82);coastWalk(32,91);coastWalk(35.8f,95.5f);
        }
        const auto& coastThird=coastSites[routeEast?3:2];
        const wchar_t* coastMissing=routeEast?L"盐玻璃井的呼吸声":L"逆潮天线的潮声";
        coastUse(routeEast?"antenna":"glass-well",coastThird,L"收录残响",true,false,coastMissing);
        bRequire(g.s.echo==coastEcho&&!g.s.ending,"Third memory mismatch");
        coastTick();coastUse("echo-revisit",coastThird,L"离开",false);
        if(routeEast){
            coastWalk(-42,111);coastWalk(-34,111);coastWalk(-24,108);coastWalk(-16,94);coastWalk(-16,74);coastWalk(2,69);
        }else{
            coastWalk(30,91);coastWalk(15,83);coastWalk(4,70);
        }
        coastWalk(4,49);coastWalk(4,35);coastWalk(1,25);coastWalk(-3.5f,17.3f);
        coastUse("beacon-vote",coastSites[4],routeEast?L"上传这一刻":L"把时钟留在这里",true,routeEast,
                 routeEast?L"林照夜：「救生舱的录音":L"主角：「天线要是还有电");
        bRequire(g.s.ending==coastVote&&g.s.beaconIntroPending,"Beacon decision not pending");
    }else{
        bRequire(rbBeacon&&g.s.beaconIntroPending&&g.s.side==coastSide&&g.s.echo==coastEcho&&
                 g.s.ending==coastVote&&g.s.archive==coastDock,"Beacon choice did not survive restart");
        coastFilm(false);
        coastUse("beacon-revisit",coastSites[4],L"回到盐海",false,false,
                 routeEast?L"塔顶还在转发这一天":L"三盏近灯走着各自的刻度");
        coastWalk(1,25);coastWalk(4,35);coastWalk(4,49);coastWalk(4,69);coastWalk(4,90);coastWalk(4,108);coastWalk(2,117.7f);
        coastUse("south-radio",coastSites[9],L"写入航志",true,false,
                 routeEast?L"余响号用你上传的日期":L"盐海各岸的灯分开亮了");
        bRequire(g.s.archive==(coastDock|8),"Missing south radio receipt");
        coastWalk(15,118);coastWalk(31,118);coastWalk(46,116);coastWalk(55,111);coastWalk(60,108);
        coastUse("frequency",coastSites[8],L"写入航志",true);
        bRequire(g.s.archive==(coastDock|12),"Missing ferry frequency");
        coastWalk(63.5f,111.6f);
        coastUse("stay",coastSites[10],L"继续留在这里",false,true);
        bRequire(!g.dawnPassagePending&&g.s.chapter==2&&cinema==Cutscene::None,"Stay action boarded ferry");
        coastUse("board",coastSites[10],L"登上维护船",true);
        bRequire(g.dawnPassagePending&&g.s.chapter==2,"Ferry departure not pending");
        coastFilm(true);
        coastWalk(-5,-25);coastWalk(-12,-21);coastWalk(-17.2f,-17.5f);
        coastUse("ward",dawnStops()[1],L"接过配电图",true);
        coastTick();
        bRequire(g.s.chapter==3&&g.s.dawn==DawnWardOpen&&!g.s.dawnChoice&&g.s.side==coastSide&&g.s.echo==coastEcho&&
                 g.s.ending==coastVote&&g.s.archive==(coastDock|12)&&cinema==Cutscene::None&&g.talk.title.empty()&&
                 !g.dawnPassagePending&&!g.s.beaconIntroPending,"Ward handoff lost chart or coast decisions");
        coastCheck("ward-control");
    }
}
