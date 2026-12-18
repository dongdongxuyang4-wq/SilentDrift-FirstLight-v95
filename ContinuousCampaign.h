// Include inside Desktop in an authorized candidate only. Each direction requires a new process.
void verifyContinuousCampaign(const std::filesystem::path& runRoot,bool routeEast,bool roundTrip100=false,bool passageOnly153=false){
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
    for(const auto bName:{L"isolated.save",L"isolated.save.tmp",L"isolated.save.legacy",L"controls.txt",L"controls.txt.tmp",L"proof"}){
        if(GetFileAttributesW((runRoot/bName).c_str())!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND)
            throw std::runtime_error("Campaign requires a fresh profile");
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
    const char* bStage="ship";
    std::string bLast="none";
    std::wstring bPrevious;
    unsigned bFrame=0,bRevision=0;
    double bSim=0;
    const auto bRequire=[](bool bOk,const char* bReason){if(!bOk)throw std::runtime_error(bReason);};
    // Optional additive evidence for one offscreen round trip; never active in foreground play.
    wchar_t archiveDefenseOpt[2]={};
    const bool archiveDefense=roundTrip100&&
        GetEnvironmentVariableW(L"SILENTDRIFT_ARCHIVE_DEFENSE_HANDOFF",archiveDefenseOpt,2u)==1u&&
        archiveDefenseOpt[0]==L'1';
    std::ofstream defenseArchive;
    if(archiveDefense){
        defenseArchive.open(bProof/L"defense-handoff.csv");
        if(!defenseArchive)throw std::runtime_error("Cannot open defense-composite evidence log");
        defenseArchive<<"frame,pid,screen,film,stage,normal_body,action_body,composite_png,status\n";
    }
    wchar_t frameOpt125[2]={};
    const bool focus125=!archiveDefense&&roundTrip100&&
        GetEnvironmentVariableW(L"SILENTDRIFT_FOCUS_RETURN",frameOpt125,2u)==1u&&
        frameOpt125[0]==L'1';
    const auto bShot=[&](const std::string& bTag){
        if(focus125&&bTag!="defense-layer"&&bTag!="landing"&&bTag!="lookout-receipt-101"&&
           bTag!="home-lookout"&&bTag!="failure")return;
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
    // A separate recording path. The shipped campaign replay and its original
    // event/checkpoint schemas are not repurposed to assert the return journey.
    std::ofstream journey100;bool shotReceipt101=false;
    if(roundTrip100){
        journey100.exceptions(std::ios::failbit|std::ios::badbit);
        journey100.open(bProof/L"journey.csv");journey100.precision(12);
        journey100<<"frame,pid,stage,wx,wy,wz,grounded,live,seen,depth,camera_reset,hard_cut,center,left,right,arm,eye_x,eye_y,eye_z,fov,aboard_recall,walked_ashore,paint_action,hurt_gap,guard0_hp,guard0_x,guard0_y,guard0_z,guard0_gap,guard0_charge,guard0_separated,guard1_hp,guard1_x,guard1_y,guard1_z,guard1_gap,guard1_charge,guard1_separated\n";
        v80InspectCamera=true;
    }
    const auto bTick=[&](float bDt){
        const auto bHeld=bKeys(held),bEdge=bKeys(edge);
        if(roundTrip100){v80Fov=0.f;r.heroActionPaint101=0;} // Invalidate diagnostics only, never move the camera.
        frame(bDt);++bFrame;bSim+=bDt;
        if(roundTrip100){
            if(archiveDefense&&(bFrame==656u||bFrame==718u||bFrame==724u)){
                try{bShot("first-guard-context");}
                catch(const std::exception&){std::ofstream missing(bProof/L"guard-context-missing.txt",std::ios::app);missing<<bFrame<<'\n';}
            }
            if(archiveDefense&&bFrame>=808u&&bFrame<=832u){
                const auto png=std::to_string(bFrame)+"-defense-handoff.png";
                bool archived=false;
                try{
                    bShot("defense-handoff"); // after the complete composed frame
                    archived=true;
                }catch(const std::exception&){
                    // Keep checkpoint/route evidence. This sidecar is not a pass if any original is absent.
                }
                defenseArchive<<bFrame<<','<<bPid<<','<<int(screen)<<','<<int(cinema)<<','<<bStage
                              <<','<<r.drewPlayerInWorld()<<','<<r.heroActionPaint101
                              <<','<<png<<','<<(archived?"saved":"missing")<<'\n';
                defenseArchive.flush();
                if(!defenseArchive)
                    throw std::runtime_error("Cannot record defense-composite evidence receipt");
            }
            // Record composited frames on both sides of the observed handoff, including any nearby shifted action.
            if(focus125&&((bFrame>=813u&&bFrame<=824u)||
                (bFrame>=781u&&bFrame<=856u&&r.heroActionPaint101&&!r.drewPlayerInWorld())))bShot("defense-layer");
            if(!shotReceipt101&&!g.saveFailed&&g.saveRevision&&g.s.chapter==1&&g.s.shipWalkedAshore&&
               g.s.shipDeck==ShipDeck::Lookout&&g.checkpoint.shipDeck==ShipDeck::Lookout&&
               g.checkpoint.lookoutSavedThisVisit&&saveNotice>.62f&&saveNotice<.92f){
                bShot("lookout-receipt-101");shotReceipt101=true;
            }
            const V p100=g.worldPlayerAt();
            const bool live100=screen==Screen::Play&&cinema==Cutscene::None&&v80Fov>0.f;
            journey100<<bFrame<<','<<bPid<<','<<bStage<<','<<p100.x<<','<<p100.y<<','<<p100.z
                      <<','<<g.grounded<<','<<live100;
            if(live100){
                const V eye100=g.s.chapter==1?flightToWorld(eye):eye;
                journey100<<','<<r.drewPlayerInWorld()<<','<<r.usesPlayLayerDepth()<<','<<v80CameraReset
                          <<','<<v80HardCut<<','<<v80CenterClear<<','<<v80LeftClear<<','<<v80RightClear
                          <<','<<v84ArmClear<<','<<eye100.x<<','<<eye100.y<<','<<eye100.z<<','<<v80Fov;
            }else journey100<<",,,,,,,,,,,,";
            journey100<<','<<g.aboardRecall()<<','<<g.s.shipWalkedAshore<<','<<r.heroActionPaint101
                      <<','<<(g.time-g.lastHurt);
            for(int who101:{0,1}){
                const Enemy* patrol101=nullptr;
                if(g.s.chapter==1)for(const auto& foe101:g.enemies)
                    if(foe101.id==who101&&!foe101.simulated){patrol101=&foe101;break;}
                if(!patrol101){journey100<<",,,,,,,";continue;}
                journey100<<','<<patrol101->hp<<','<<patrol101->at.x<<','<<patrol101->at.y
                          <<','<<patrol101->at.z<<','<<horizontal(patrol101->at,g.s.at)
                          <<','<<patrol101->charge<<','<<g.separatedAftPatrol101(*patrol101);
            }
            journey100<<'\n';
        }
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
        #include "01-Ship.h"
        if(roundTrip100){
            journey100.close();bWords.close();bDisk.close();bEvents.close();bFrames.close();
            return;
        }
        bStage="coast";
        #include "02-Coast.h"
        bStage="dawn";
        #include "03-Dawn.h"
        bStage="archive";
        #include "04-Archive.h"
        bRequire(screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.finalChoice==(routeEast?1:2)&&
                 g.s.ending==(routeEast?2:1)&&g.s.dawnChoice==(routeEast?2:1)&&g.s.crew==1&&g.s.finalArc==255u&&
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
