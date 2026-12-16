// B04. Include inside Desktop. Each direction starts from its own isolated V84 copy.
void verifyRevisitV85(const std::filesystem::path& runRoot,bool routeEast){
    const auto bProfile=runRoot/L"isolated.save",bProof=runRoot/L"proof",bSaves=bProof/L"saves";
    if(win||interactive||pollController||!g.savePath.empty()||g.saveRevision||g.hasSave||
       screen!=Screen::Title||r.width!=1366u||r.height!=768u||!runRoot.is_absolute()||
       runRoot.lexically_normal()!=runRoot||runRoot.filename()!=(routeEast?L"east":L"west"))
        throw std::runtime_error("Expected fresh offscreen campaign session");
    for(auto bPath=runRoot;;bPath=bPath.parent_path()){
        const auto bAttributes=GetFileAttributesW(bPath.c_str());
        if(bAttributes==INVALID_FILE_ATTRIBUTES||!(bAttributes&FILE_ATTRIBUTE_DIRECTORY)||
           (bAttributes&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("Unsafe campaign directory");
        if(bPath==bPath.root_path())break;
    }
    if(!std::filesystem::is_regular_file(bProfile)||std::filesystem::hard_link_count(bProfile)!=1||
       (GetFileAttributesW(bProfile.c_str())&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("Missing standalone profile copy");
    for(const auto bName:{L"isolated.save.tmp",L"isolated.save.legacy",L"controls.txt",L"controls.txt.tmp",L"proof"}){
        if(GetFileAttributesW((runRoot/bName).c_str())!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)
            throw std::runtime_error("Revisit requires a fresh output directory");
    }
    if(!std::filesystem::create_directory(bProof)||!std::filesystem::create_directory(bSaves))
        throw std::runtime_error("Campaign evidence already exists");
    g.savePath=bProfile;refreshContinueCard();
    std::ofstream bFrames(bProof/L"frames.csv"),bEvents(bProof/L"events.csv"),bDisk(bProof/L"checkpoints.csv");
    std::ofstream bWords(bProof/L"dialogue.txt",std::ios::binary);
    for(auto* bStream:{&bFrames,&bEvents,&bDisk,&bWords}){
        bStream->exceptions(std::ios::failbit|std::ios::badbit);
        bStream->precision(12);
    }
    const char* bFields="chapter,deck,x,y,z,crew,hp,shield,stamina,dead,side,order,reactor,window,ashore,echo,archive,"
        "ending,reply,puzzle,relic,stowed,dawn,dawn_archive,dawn_choice,final_arc,final_records,final_choice,"
        "bridge_pending,beacon_pending,dawn_pending,archive_pending,play_seconds,partial_time,recall_open,recall_aboard,"
        "grid0,grid1,grid2,recall_choice,lookout_saved,tide,tide_tones,tide_choice,well_seen,well_power,well_method,well_choice,"
        "relay_seen,relay_power,relay_done,rescue_route,rescue_stage,rescue_condition,rescue_paused,rescue_cleared,"
        "dispatch_stage,dispatch_choice,harbor_marks,harbor_berth,harbor_accepted,harbor_watch,harbor_arrived,rift,rift_choice,"
        "witness,witness_choice,best_trial,best_arena,best_rift";
    const auto bState=[](std::ostream& bOut,const Save& tSave){
        bOut<<tSave.chapter<<','<<int(tSave.shipDeck)<<','<<tSave.at.x<<','<<tSave.at.y<<','<<tSave.at.z<<','<<tSave.crew
            <<','<<tSave.hp<<','<<tSave.shield<<','<<tSave.stamina<<','<<tSave.dead<<','<<tSave.side<<','<<tSave.order
            <<','<<tSave.reactor<<','<<tSave.shipWindowSeen<<','<<tSave.shipWalkedAshore<<','<<tSave.echo<<','<<tSave.archive
            <<','<<tSave.ending<<','<<tSave.reply<<','<<tSave.puzzle<<','<<tSave.relic<<','<<tSave.stowedRelics<<','<<tSave.dawn
            <<','<<tSave.dawnArchive<<','<<tSave.dawnChoice<<','<<tSave.finalArc<<','<<tSave.finalRecords<<','<<tSave.finalChoice
            <<','<<tSave.bridgeIntroPending<<','<<tSave.beaconIntroPending<<','<<tSave.dawnFilmPending<<','<<tSave.archiveFilmPending
            <<','<<tSave.playSeconds<<','<<tSave.partialPlayTime<<','<<tSave.recallOpened<<','<<tSave.recallAboard
            <<','<<tSave.recallGrid[0]<<','<<tSave.recallGrid[1]<<','<<tSave.recallGrid[2]<<','<<tSave.recallChoice
            <<','<<tSave.lookoutSavedThisVisit<<','<<tSave.tideFlags<<','<<tSave.tideTones<<','<<tSave.tideChoice
            <<','<<tSave.wellSeen<<','<<tSave.wellPower<<','<<tSave.wellMethod<<','<<tSave.wellChoice
            <<','<<tSave.relaySeen<<','<<tSave.relayPower<<','<<tSave.relayDone<<','<<tSave.rescueRoute
            <<','<<tSave.rescueStage<<','<<tSave.rescueCondition<<','<<tSave.rescuePaused<<','<<tSave.rescueAmbushCleared
            <<','<<tSave.dispatchStage<<','<<tSave.dispatchChoice<<','<<tSave.harborMarks<<','<<tSave.harborBerth
            <<','<<tSave.harborAccepted<<','<<tSave.harborWatch<<','<<tSave.harborArrived<<','<<tSave.riftFlags
            <<','<<tSave.riftChoice<<','<<tSave.witnessFlags<<','<<tSave.witnessChoice<<','<<tSave.bestTrial
            <<','<<tSave.bestArena<<','<<tSave.bestRift<<'\n';
    };
    bFrames<<"frame,pid,stage,dt,sim_seconds,wall_seconds,held,edge,screen,film,cine_time,dialog,page,pages,revision,"
             "save_failed,preview,yaw,grounded,can_trace,trace_state,cooldown,cooldown_total,vault,spell_delay,watch,"<<bFields<<'\n';
    bEvents<<"event,frame,stage,revision,screen,film,dialog,"<<bFields<<'\n';
    bDisk<<"revision,frame,stage,delta,previous_event,path,live_x,live_y,live_z,"<<bFields<<'\n';
    using BClock=std::chrono::steady_clock;
    const auto bBegin=BClock::now();
    const auto bPid=GetCurrentProcessId();
    const auto bSaved=std::make_unique<Save>();
    const char* bStage="coast";
    std::string bLast="none";
    std::wstring bPrevious;
    unsigned bFrame=0,bRevision=0;
    double bSim=0;
    const auto bRequire=[](bool bOk,const char* bReason){if(!bOk)throw std::runtime_error(bReason);};
    const auto bShot=[&](const std::string& bTag){
        r.snapshot((bProof/(std::to_string(bFrame)+"-"+bTag+".png")).c_str());
    };
    const auto bMark=[&](const std::string& bName){
        bRequire(!bName.empty()&&bName.find_first_of(",\n\r")==std::string::npos,"Invalid event");
        bLast=bName;
        bEvents<<bName<<','<<bFrame<<','<<bStage<<','<<g.saveRevision<<','<<int(screen)<<','<<int(cinema)
               <<','<<!g.talk.title.empty()<<',';
        bState(bEvents,g.s);bEvents.flush();bFrames.flush();bWords.flush();
    };
    const auto bKeys=[](const auto& bArray){
        std::string bText;
        for(size_t bI=0;bI<bArray.size();++bI)if(bArray[bI]){
            if(!bText.empty())bText+='.';
            bText+=std::to_string(bI);
        }
        return bText;
    };
    const auto bTick=[&](float bDt){
        const auto bHeld=bKeys(held),bEdge=bKeys(edge);
        frame(bDt);++bFrame;bSim+=bDt;
        const double bWall=std::chrono::duration<double>(BClock::now()-bBegin).count();
        bFrames<<bFrame<<','<<bPid<<','<<bStage<<','<<bDt<<','<<bSim<<','<<bWall<<','<<bHeld<<','<<bEdge
               <<','<<int(screen)<<','<<int(cinema)<<','<<cineTime<<','<<!g.talk.title.empty()<<','<<talkPage<<','<<talkPages
               <<','<<g.saveRevision<<','<<g.saveFailed<<','<<g.preview<<','<<g.yaw<<','<<g.grounded<<','<<g.canTrace()
               <<','<<int(g.trace.state)<<','<<g.trace.cooldown<<','<<g.trace.cooldownTotal<<','<<bool(g.s.side&VaultRead)
               <<','<<g.spellDelay<<','<<g.firstWatch<<',';
        bState(bFrames,g.s);
        if(g.talk.title.empty())bPrevious.clear();
        else{
            const auto bMessage=g.talk.title+L"\n"+g.talk.body+L"\n"+g.talk.first+L" | "+g.talk.second;
            if(bMessage!=bPrevious){
                const int bBytes=WideCharToMultiByte(CP_UTF8,0,bMessage.c_str(),-1,nullptr,0,nullptr,nullptr);
                bRequire(bBytes>1,"No readable dialogue");
                std::string bText(size_t(bBytes),'\0');
                bRequire(WideCharToMultiByte(CP_UTF8,0,bMessage.c_str(),-1,bText.data(),bBytes,nullptr,nullptr)==bBytes,
                         "Dialogue conversion failed");
                bText.pop_back();bWords<<'['<<bFrame<<' '<<bStage<<"]\n"<<bText<<"\n\n";
                bPrevious=bMessage;
            }
        }
        bRequire(g.savePath==bProfile&&!g.preview&&!g.saveFailed,"Campaign isolation or save failed");
        bRequire(bFrame<=1||screen!=Screen::Title,"Returned to title during campaign");
        if(g.saveRevision!=bRevision){
            bRequire(g.saveRevision>bRevision&&g.hasSave,"Campaign revision regressed");
            const std::string bRelative="saves/"+std::to_string(g.saveRevision)+".save";
            bRequire(std::filesystem::copy_file(bProfile,bProof/bRelative),"Checkpoint copy failed");
            bRequire(g.read(*bSaved),"Campaign checkpoint read failed");
            bDisk<<g.saveRevision<<','<<bFrame<<','<<bStage<<','<<(g.saveRevision-bRevision)<<','<<bLast<<','<<bRelative
                 <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<',';
            bState(bDisk,*bSaved);bDisk.flush();bFrames.flush();bRevision=g.saveRevision;
        }
    };
    const auto bTap=[&](UINT bKey,float bDt){key(bKey,true);bTick(bDt);key(bKey,false);};
    try{

{
    // Begin at an unlocked but unread vault. Do not take the list before the first crossing.
    constexpr float coastDt=1.f/30.f;
    const UINT coastF=bindings.key(Control::Forward),coastB=bindings.key(Control::Back);
    const UINT coastL=bindings.key(Control::Left),coastR=bindings.key(Control::Right);
    const UINT coastJump=bindings.key(Control::Jump),coastTrace=bindings.key(Control::Trace);
    const UINT coastInteract=bindings.key(Control::Interact);
    const auto& coastSites=shoreStops();
    const auto coastSide=BridgeSignalRead|VaultOpened|(routeEast?0u:ShoreRadioStarted);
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
                 disk.reply==g.s.reply&&disk.side==g.s.side&&disk.echo==g.s.echo&&disk.archive==g.s.archive&&disk.ending==g.s.ending&&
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


    bTick(coastDt);
    bRequire(g.hasSave&&screen==Screen::Title&&g.saveRevision==0&&g.read(*bSaved),"No valid Continue entry");
    coastMark("title");
    coastTap(VK_RETURN);
    bRequire(g.s.chapter==2&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.side==coastSide&&
             !g.s.reply&&!g.s.ending&&g.s.echo==(routeEast?2:0)&&g.s.archive==coastDock&&g.s.dead==252u&&
             !g.s.dawn&&!g.s.finalArc&&!g.s.finalChoice&&g.saveRevision==0&&horizontal(g.s.at,bSaved->at)<.01f&&
             g.onPlate(g.s.at,routeEast?0:1),"Expected V84 unread list checkpoint");
    coastCheck("continued");
    coastWalk(-22,25);coastSettle();
    bRequire(g.target==&sideStops()[2]&&!g.visited(sideStops()[2])&&!g.visible(sideStops()[3]),
             "Unread vault or locked reply desk missing");
    coastMark("manifest-deferred");
    bShot("unread-vault");
    const auto coastPost=[&](){
        coastWalk(33,45);coastFace(PI);coastWalk(33,40);coastWalk(33,35.5f);coastSettle();
        coastUse("post-office",coastSites[1],L"收录残响",true,false,
                 L"你想起档案馆里那句话");
        bRequire(g.s.echo==3,"Post office collected out of order");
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
    coastRecord("base");coastCooldown(8.f);
    coastWalk(-22,30.4f);coastWalk(-23,33);coastWalk(-33.3f,33);coastSettle();
    bRequire(g.target!=&sideStops()[3]&&!g.visible(sideStops()[3])&&!g.s.reply&&g.saveRevision==0,
             "Reply desk became available before the manifest");
    coastMark("desk-locked");
    coastWalk(-33,37);coastWalk(-39,40);
    coastFace(-1.04f);coastWalk(-45.5f,43);coastSettle();
    coastUse("archive-hall",coastSites[0],L"收录残响",true,false,
             routeEast?L"你想起邮局留的空位":L"你往后退了两步");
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

    // Run each movie to its own handoff. No confirm input until the receipt is visible.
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
    coastUse("beacon-vote",coastSites[4],routeEast?L"上传这一刻":L"把时钟留在这里",true,routeEast,
             routeEast?L"林照夜：「救生舱的录音":L"主角：「天线要是还有电");
    bRequire(g.s.ending==coastVote&&g.s.beaconIntroPending,"Beacon decision not pending");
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
    bStage="return";
    const auto rvTransfer=[&](bool rvToWard){
        const std::string rvTag=rvToWard?"reboard":"return";
        coastUse(rvTag,rvToWard?coastSites[10]:dawnStops()[0],rvToWard?L"登上维护船":L"返回盐海",true);
        bRequire(cinema==Cutscene::DawnArrival&&cineTime<.05f&&g.dawnPassagePending,"Revisit ferry did not depart");
        const auto rvRevision=g.saveRevision;
        int rvFrames=0;
        while(cinema==Cutscene::DawnArrival&&rvFrames<510){coastTick();++rvFrames;}
        bRequire(cinema==Cutscene::None&&float(rvFrames)*coastDt>=FerryDuration-.001f&&!g.dawnPassagePending&&
                 g.saveRevision==rvRevision+1u&&g.s.chapter==(rvToWard?3:2)&&g.s.dawn==DawnWardOpen&&
                 g.s.ending==coastVote&&g.s.archive==(coastDock|12)&&g.s.echo==coastEcho&&
                 g.s.reply==(rvToWard?coastVote:0)&&g.s.side==(rvToWard?(coastSide|VaultRead):coastSide)&&
                 g.talk.title==(rvToWard?L"再次抵达晨昏带":L"回到盐海")&&
                 g.talk.first==(rvToWard?L"踏上岸":L"踏上盐海")&&
                 g.talk.body.find(rvToWard?L"白芦笙":L"林照夜")!=std::wstring::npos,
                 "Revisit ferry lost previous progress or dialogue");
        coastPages(rvTag+"-receipt");
        coastTap(VK_RETURN);coastTick();
        bRequire(g.talk.title.empty()&&g.saveRevision==rvRevision+1u,"Ferry receipt changed progress");
        coastCheck(rvTag+"-landed");
    };
    coastWalk(-12,-21);coastWalk(-5,-25);coastWalk(0,-29);
    rvTransfer(false);
    const V rvRoad[]={{63.5f,0,111.6f},{60,0,108},{55,0,111},{46,0,116},{31,0,118},{15,0,118},
                      {2,0,117.7f},{4,0,108},{4,0,90},{4,0,69},{4,0,49},{4,0,35},{1,0,25},
                      {-10,0,22},{-19.3f,0,23.6f},{-22,0,23.6f},{-22,0,25}};
    const auto rvUnclaimed=g.saveRevision;
    for(const V& rvPoint:rvRoad)coastWalk(rvPoint.x,rvPoint.z);
    coastSettle();
    bRequire(g.target==&sideStops()[2]&&!g.visited(sideStops()[2])&&!g.visible(sideStops()[3])&&
             !g.s.reply&&g.s.side==coastSide&&g.saveRevision==rvUnclaimed,"Deferred list was lost or claimed in transit");
    coastMark("manifest-still-open");
    coastRecord("returned-base");coastCooldown(8.f);
    coastUse("late-manifest",sideStops()[2],L"带走名单",true,false,L"名单上记着回信台的位置");
    const auto rvClaim=g.saveRevision;
    bRequire(rvClaim==rvUnclaimed+1u&&g.s.side==(coastSide|VaultRead)&&g.visible(sideStops()[3])&&
             g.visited(sideStops()[2])&&!g.s.reply,"List reward did not unlock the reply desk once");
    const auto rvReplay=[&](const std::string& rvTag){
        for(int rvN=0;rvN<255&&g.trace.cooldown>0.f;++rvN)coastTick();
        coastRecord(rvTag);coastCooldown(5.5f);
        bRequire(std::abs(g.trace.cooldownTotal-5.5f)<.001f,"Unexpected upgraded cooldown total");
    };
    rvReplay("late-upgrade");
    coastWalk(-22,30.4f);coastSettle();
    bRequire(g.target!=&sideStops()[2],"Did not leave the vault");
    coastMark("left-vault");
    coastWalk(-22,25);
    coastUse("list-recheck",sideStops()[2],L"收好名单",false,false,L"无名者的回信台");
    bRequire(g.saveRevision==rvClaim&&g.s.side==(coastSide|VaultRead)&&!g.s.reply,"Repeated list award");
    rvReplay("repeat-upgrade");
    coastWalk(-22,30.4f);coastWalk(-23,33);coastWalk(-33.3f,33);coastSettle();
    bRequire(g.target==&sideStops()[3]&&!g.visited(sideStops()[3])&&g.saveRevision==rvClaim,"Reply desk unavailable");
    coastTap(coastInteract);coastPages("recipient");
    bRequire(g.talk.first==L"留给下次的自己"&&g.talk.second==L"留给等船的人"&&
             g.talk.body.find(L"林照夜：「我一直替你捏着那张纸")!=std::wstring::npos&&g.saveRevision==rvClaim,
             "Recipient choice or companion line missing");
    coastTap(routeEast?UINT('2'):UINT(VK_RETURN));
    const auto rvSealed=g.saveRevision;
    bRequire(rvSealed==rvClaim+1u&&g.s.reply==coastVote&&g.talk.title==L"林照夜收下了信"&&g.talk.first==L"把信交给她"&&
             g.talk.body.find(routeEast?L"到了码头，我会一个个叫他们来领信":L"他如果问是谁写的，我就让他先读最后一句")!=std::wstring::npos,
             "Wrong companion reply or duplicate recipient commit");
    coastPages("lin-received");bShot("recipient");
    coastTap(VK_RETURN);coastTick();coastCheck("letter-sealed");
    coastWalk(-27,33);coastSettle();
    bRequire(g.target!=&sideStops()[3],"Did not leave the desk");
    coastMark("left-desk");
    coastWalk(-33.3f,33);coastSettle();
    bRequire(g.target==&sideStops()[3]&&g.visited(sideStops()[3]),"Sealed letter is missing");
    coastTap(coastInteract);coastPages("sealed-recheck");
    bRequire(g.talk.title==L"回信已封存"&&g.talk.first==L"收好信封"&&g.talk.second.empty()&&
             g.talk.body.find(routeEast?L"寄给还记得我的人":L"寄给下一次醒来的我")!=std::wstring::npos,
             "Revisit offered another recipient");
    coastTap(VK_RETURN);coastTick();
    coastWalk(-23,33);coastWalk(-22,30.4f);coastWalk(-22,25);
    coastUse("list-after-letter",sideStops()[2],L"收好名单",false,false,L"那封信已经交给了林照夜");
    bRequire(g.saveRevision==rvSealed&&g.s.reply==coastVote&&g.s.side==(coastSide|VaultRead),
             "Repeated dialog changed letter or list");
    for(size_t rvI=std::size(rvRoad);rvI>0;--rvI)coastWalk(rvRoad[rvI-1].x,rvRoad[rvI-1].z);
    bRequire(g.saveRevision==rvSealed,"Unexpected checkpoint before boarding");
    rvTransfer(true);
    coastWalk(-5,-25);coastWalk(-12,-21);coastWalk(-17.2f,-17.5f);coastSettle();
    bRequire(g.target==&dawnStops()[1]&&g.visited(dawnStops()[1])&&g.s.dead==252u&&
             g.s.dawn==DawnWardOpen&&!g.s.dawnChoice,"Ward not ready after crossing");
    coastCheck("ward-resumed");
}
        bStage="dawn";
        #include "03-Dawn.h"
        bStage="archive";
        #include "04-Archive.h"
        bRequire(screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.finalChoice==(routeEast?1:2)&&
                 g.s.ending==(routeEast?2:1)&&g.s.dawnChoice==(routeEast?2:1)&&g.s.crew==1&&g.s.reply==(routeEast?2:1)&&bSaved->reply==g.s.reply&&g.s.finalArc==255u&&
                 !g.s.archiveFilmPending&&!g.s.dawnFilmPending&&!g.s.bridgeIntroPending&&!g.s.beaconIntroPending&&
                 bSaved->finalChoice==g.s.finalChoice&&bSaved->finalArc==g.s.finalArc&&!bSaved->archiveFilmPending,
                 "Final campaign state incomplete");
        bMark("campaign-complete");bShot("free-movement");
        bWords.close();bDisk.close();bEvents.close();bFrames.close();
    }catch(const std::exception& bError){
        std::ofstream(bProof/L"failure.txt")<<bStage<<' '<<bFrame<<' '<<bLast<<' '<<bError.what()<<'\n';
        try{bShot("failure");}catch(...){}
        throw;
    }
}
