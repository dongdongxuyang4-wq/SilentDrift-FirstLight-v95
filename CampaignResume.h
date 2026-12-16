// B03. Each visit begins with the real title, with only an isolated copy on disk.
void verifyCampaignResume(const std::filesystem::path& resumeRoot,const std::wstring& resumeMode){
    const bool routeEast=resumeMode.compare(0,5,L"east-")==0;
    const auto rbMode=resumeMode.size()>5?resumeMode.substr(5):std::wstring{};
    const bool rbShip=rbMode==L"ship",rbCoast=rbMode==L"coast",rbAbility=rbMode==L"ability";
    const bool rbBeacon=rbMode==L"beacon",rbDawn=rbMode==L"dawn",rbAllocation=rbMode==L"allocation";
    const bool rbArchive=rbMode==L"archive",rbKey=rbMode==L"key";
    if((!routeEast&&resumeMode.compare(0,5,L"west-")!=0)||
       !(rbShip||rbCoast||rbAbility||rbBeacon||rbDawn||rbAllocation||rbArchive||rbKey))
        throw std::runtime_error("Unexpected B03 mode");
    const auto bProfile=resumeRoot/L"isolated.save",bProof=resumeRoot/L"proof",bSaves=bProof/L"saves";
    if(win||interactive||pollController||!g.savePath.empty()||g.saveRevision||g.hasSave||
       screen!=Screen::Title||r.width!=1366u||r.height!=768u||!resumeRoot.is_absolute()||
       resumeRoot.lexically_normal()!=resumeRoot||resumeRoot.filename()!=resumeMode||
       (GetFileAttributesW(bProfile.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||
       !std::filesystem::is_regular_file(bProfile)||std::filesystem::hard_link_count(bProfile)!=1)
        throw std::runtime_error("Expected isolated offscreen campaign continuation");
    for(auto bPath=resumeRoot;;bPath=bPath.parent_path()){
        const auto bAttributes=GetFileAttributesW(bPath.c_str());
        if(bAttributes==INVALID_FILE_ATTRIBUTES||!(bAttributes&FILE_ATTRIBUTE_DIRECTORY)||
           (bAttributes&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("Unsafe campaign directory");
        if(bPath==bPath.root_path())break;
    }
    for(const auto bName:{L"isolated.save.tmp",L"isolated.save.legacy",L"controls.txt",L"controls.txt.tmp",L"proof"}){
        if(GetFileAttributesW((resumeRoot/bName).c_str())!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)
            throw std::runtime_error("Campaign evidence already present");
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
    const char* bStage=rbShip?"ship":(rbCoast||rbAbility||rbBeacon)?"coast":(rbDawn||rbAllocation)?"dawn":"archive";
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
        constexpr float rbTitleDt=1.f/30.f;
        const auto rbDisk=std::make_unique<Save>();
        bTick(rbTitleDt);
        bRequire(screen==Screen::Title&&g.hasSave&&!buttons.empty()&&g.saveRevision==0&&g.read(*rbDisk),
                 "No Continue action on the original title");
        bMark("resume-title");
        bTap(VK_RETURN,rbTitleDt);
        bMark("resume-loaded");
        bRequire(screen==Screen::Play&&!g.preview&&g.s.hp>0.f&&g.saveRevision==0&&
                 g.s.chapter==rbDisk->chapter&&g.s.shipDeck==rbDisk->shipDeck&&horizontal(g.s.at,rbDisk->at)<.01f&&
                 g.s.crew==1&&g.s.crew==rbDisk->crew&&g.s.dead==rbDisk->dead&&g.s.side==rbDisk->side&&
                 g.s.ending==rbDisk->ending&&g.s.dawnChoice==rbDisk->dawnChoice&&g.s.finalChoice==rbDisk->finalChoice&&
                 g.s.echo==rbDisk->echo&&g.s.archive==rbDisk->archive&&g.canTrace()&&!g.aboardRecall(),
                 "Title continuation changed checkpoint state or landing");
        const auto rbFilm=rbBeacon?Cutscene::Ending:rbAllocation?Cutscene::DawnEnding:
                          rbArchive?Cutscene::ArchiveArrival:rbKey?Cutscene::ArchiveEnding:Cutscene::None;
        bRequire(cinema==rbFilm&&(rbFilm==Cutscene::None?g.talk.title.empty():cineTime<.05f),
                 "Wrong film on continuation");
        if(rbShip){
            #include "ResumeShip.h"
        }
        if(rbCoast||rbAbility||rbBeacon){
            #include "ResumeCoast.h"
        }
        if(rbDawn||rbAllocation){
            #include "ResumeDawn.h"
        }
        if(rbAllocation||rbArchive||rbKey){
            bStage="archive";
            #include "ResumeArchive.h"
        }
        bRequire(g.saveRevision>0&&g.s.hp>0.f&&g.s.crew==1&&bSaved->chapter==g.s.chapter&&
                 bSaved->shipDeck==g.s.shipDeck&&bSaved->crew==g.s.crew&&bSaved->side==g.s.side&&
                 bSaved->echo==g.s.echo&&bSaved->ending==g.s.ending&&bSaved->dawnChoice==g.s.dawnChoice&&
                 bSaved->finalChoice==g.s.finalChoice&&bSaved->finalArc==g.s.finalArc&&
                 bSaved->beaconIntroPending==g.s.beaconIntroPending&&bSaved->dawnFilmPending==g.s.dawnFilmPending&&
                 bSaved->archiveFilmPending==g.s.archiveFilmPending,"Uncommitted restart boundary");
        if(rbKey){
            bRequire(screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.finalChoice==(routeEast?1:2)&&
                     g.s.ending==(routeEast?2:1)&&g.s.dawnChoice==(routeEast?2:1)&&g.s.finalArc==255u&&
                     !g.s.archiveFilmPending&&!g.s.dawnFilmPending&&!g.s.bridgeIntroPending&&!g.s.beaconIntroPending,
                     "Final campaign state incomplete");
            bMark("campaign-complete");
        }
        bMark("resume-exit");bShot("resume-exit");
        bWords.close();bDisk.close();bEvents.close();bFrames.close();
    }catch(const std::exception& bError){
        std::ofstream(bProof/L"failure.txt")<<bStage<<' '<<bFrame<<' '<<bLast<<' '<<bError.what()<<'\n';
        try{bShot("failure");}catch(...){}
        throw;
    }
}
