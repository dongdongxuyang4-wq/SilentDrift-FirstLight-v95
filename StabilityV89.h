    // V89. Replay the V81 route through normal controls in a single paced session.
    // Capture completed frames, not queued draws or a synthetic time counter.
    int verifyStabilityV89(const std::filesystem::path& stRoot,const std::filesystem::path& stCopy){
        const auto stProof=stRoot/L"proof";
        if(win||pollController||!active||r.width!=1366u||r.height!=768u||screen!=Screen::Title||
           !g.savePath.empty()||stCopy!=stRoot/L"isolated.save"||!std::filesystem::is_regular_file(stCopy)||
           std::filesystem::hard_link_count(stCopy)!=1||
           (GetFileAttributesW(stCopy.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)||
           !std::filesystem::create_directory(stProof))
            throw std::runtime_error("A new stability session requires one isolated profile");
        g.savePath=stCopy;refreshContinueCard();
        {
            std::ofstream stAdapter(stProof/L"adapter.utf16",std::ios::binary);
            const std::wstring stDescription=r.adapter()+L"\n"+r.presentationModel()+L"\n";
            stAdapter.write(reinterpret_cast<const char*>(stDescription.data()),
                static_cast<std::streamsize>(stDescription.size()*sizeof(wchar_t)));
            stAdapter.flush();
            if(!stAdapter)throw std::runtime_error("Adapter report unavailable");
        }
        const auto stSeed=std::make_unique<Save>(),stDisk=std::make_unique<Save>();
        using StTimer=std::chrono::steady_clock;
        const auto stBegin=StTimer::now();
        auto stPrior=stBegin,stDeadline=stBegin;
        const auto stPeriod=std::chrono::duration_cast<StTimer::duration>(std::chrono::duration<double>(1./30.));
        double stMoving=0.;
        const UINT stF=bindings.key(Control::Forward),stB=bindings.key(Control::Back),stR=bindings.key(Control::Right);
        const UINT stL=bindings.key(Control::Left),stJ=bindings.key(Control::Jump),stE=bindings.key(Control::Interact);
        std::ofstream stFrames(stProof/L"frames.csv"),stEvents(stProof/L"events.csv"),stSamples(stProof/L"process.csv");
        std::ofstream stParty(stProof/L"party.csv");
        for(auto* stLog:{&stFrames,&stEvents,&stSamples,&stParty}){
            stLog->precision(12);
            stLog->exceptions(std::ios::badbit|std::ios::failbit);
        }
        stParty<<"frame,lap,event,slot,chapter,aboard,deck,crew_deck,x,y,z,gap\n";
        stFrames<<"frame,lap,leg,wall_s,sim_s,play_s,game_s,frame_ms,interval_ms,screen,cinema,dialog,orbit,region,chapter,deck,x,y,z,"
                  "world_x,world_y,world_z,floor,grounded,hp,crew,side,dead,ending,dawn,choice,arc,key,opened,nav,light,voice,recall,aboard,"
                  "revision,failed,preview,enemies,stationed,forward,back,left,right,jump,use,enter,next,map,tab,log,esc,click,hit_x,hit_y,active_s,dxz,world_advanced,eligible,pace_ms\n";
        stEvents<<"event,frame,lap,leg,wall_s,sim_s,play_s,chapter,deck,x,y,z,revision,disk_chapter,disk_deck,disk_x,disk_z,disk_aboard,"
                  "crew,side,dead,ending,dawn_choice,arc,choice,recall_choice,nav,light,voice\n";
        stSamples<<"frame,lap,leg,wall_s,pid,handles,working_bytes,private_bytes,peak_working_bytes,page_faults\n";
        unsigned stFrame=0;
        int stLap=0;
        bool stClicked=false;
        const char* stLeg="title";
        V stGoal{};
        double stWall=0;
        const auto stRequire=[&](bool stOK,const char* stWhy){
            if(stOK)return;
            stFrames.flush();stSamples.flush();stEvents.flush();
            std::ostringstream stError;
            stError<<stWhy<<" frame="<<stFrame<<" leg="<<stLeg<<" lap="<<stLap<<" revision="<<g.saveRevision
                   <<" chapter="<<g.s.chapter<<" position="<<g.s.at.x<<','<<g.s.at.z<<" goal="<<stGoal.x<<','<<stGoal.z
                   <<" screen="<<int(screen)<<" movie="<<int(cinema)<<" winerr="<<GetLastError();
            std::ofstream(stProof/L"failure.txt")<<stError.str()<<'\n';
            stParty.flush();
            throw std::runtime_error(stError.str());
        };
        const auto stHistory=[&](const Save& stState){
            return stState.crew==stSeed->crew&&stState.echo==stSeed->echo&&stState.archive==stSeed->archive&&
                stState.side==stSeed->side&&(stState.dead&stSeed->dead)==stSeed->dead&&stState.ending==stSeed->ending&&
                stState.order==stSeed->order&&stState.reactor==stSeed->reactor&&stState.dawn==stSeed->dawn&&
                stState.dawnChoice==stSeed->dawnChoice&&stState.finalArc==stSeed->finalArc&&stState.finalChoice==stSeed->finalChoice&&
                stState.recallOpened&&stState.recallGrid==stSeed->recallGrid&&stState.recallChoice==stSeed->recallChoice&&
                stState.shipWindowSeen&&stState.shipWalkedAshore;
        };
        const auto stSample=[&](){
            DWORD stHandles=0;
            PROCESS_MEMORY_COUNTERS_EX stMemory{};
            stMemory.cb=static_cast<DWORD>(sizeof(stMemory));
            stRequire(GetProcessHandleCount(GetCurrentProcess(),&stHandles)!=0&&GetProcessMemoryInfo(GetCurrentProcess(),
                reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&stMemory),stMemory.cb)!=0,"Process counters unavailable");
            stSamples<<stFrame<<','<<stLap<<','<<stLeg<<','<<stWall<<','<<GetCurrentProcessId()<<','<<stHandles
                     <<','<<stMemory.WorkingSetSize<<','<<stMemory.PrivateUsage<<','<<stMemory.PeakWorkingSetSize
                     <<','<<stMemory.PageFaultCount<<'\n';
        };
        const auto stTick=[&](){
            const auto stPaceStart=StTimer::now();
            stDeadline+=stPeriod;
            while(StTimer::now()<stDeadline)Sleep(1);
            const auto stStart=StTimer::now();
            if(stStart-stDeadline>=stPeriod)stDeadline=stStart;
            const bool stWalking=screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
                (held[stF]||held[stB]||held[stL]||held[stR]);
            const auto stPrevAt=g.s.at;
            const auto stPrevGame=g.time;
            const auto stPrevChapter=g.s.chapter;
            frame(1.f/30.f);
            r.sync();
            const auto stNow=StTimer::now();
            const double stGapSeconds=std::chrono::duration<double>(stNow-stPrior).count();
            const auto stMoved=horizontal(g.s.at,stPrevAt);
            const bool stCredit=stWalking&&screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
                g.s.chapter==stPrevChapter&&g.time>stPrevGame&&stMoved>.001f;
            if(stCredit)stMoving+=stGapSeconds<.05?stGapSeconds:.05;
            ++stFrame;
            stWall=std::chrono::duration<double>(stNow-stBegin).count();
            const auto& stState=g.s;
            const V stWorld=g.worldPlayerAt();
            int stSameDeck=0;
            for(size_t stSlot=0;stSlot<g.followerDeck.size();++stSlot)
                if(stState.chapter==1&&!g.aboardRecall()&&g.followerDeck[stSlot]==stState.shipDeck)++stSameDeck;
            stFrames<<stFrame<<','<<stLap<<','<<stLeg<<','<<stWall<<','<<double(stFrame)/30.<<','<<stState.playSeconds<<','<<g.time
                    <<','<<std::chrono::duration<double,std::milli>(stNow-stStart).count()
                    <<','<<std::chrono::duration<double,std::milli>(stNow-stPrior).count()
                    <<','<<int(screen)<<','<<int(cinema)<<','<<!g.talk.title.empty()<<','<<orbitPane<<','<<regionChart
                    <<','<<stState.chapter<<','<<int(stState.shipDeck)<<','<<stState.at.x<<','<<stState.at.y<<','<<stState.at.z
                    <<','<<stWorld.x<<','<<stWorld.y<<','<<stWorld.z<<','<<g.playerFloor()<<','<<g.grounded<<','<<stState.hp
                    <<','<<stState.crew<<','<<stState.side<<','<<stState.dead<<','<<stState.ending<<','<<stState.dawn
                    <<','<<stState.dawnChoice<<','<<stState.finalArc<<','<<stState.finalChoice<<','<<stState.recallOpened
                    <<','<<stState.recallGrid[0]<<','<<stState.recallGrid[1]<<','<<stState.recallGrid[2]<<','<<stState.recallChoice
                    <<','<<g.aboardRecall()<<','<<g.saveRevision<<','<<g.saveFailed<<','<<g.preview<<','<<g.enemies.size()<<','<<stSameDeck;
            for(const UINT stKey:{stF,stB,stL,stR,stJ,stE,UINT(VK_RETURN),UINT(VK_NEXT),UINT('M'),UINT(VK_TAB),UINT('L'),UINT(VK_ESCAPE)})
                stFrames<<','<<int(held[stKey]);
            stFrames<<','<<stClicked<<','<<mouse.x<<','<<mouse.y<<','<<stMoving<<','<<stMoved<<','<<(g.time>stPrevGame)
                    <<','<<stCredit<<','<<std::chrono::duration<double,std::milli>(stStart-stPaceStart).count()<<'\n';
            stClicked=false;stPrior=stNow;
            if(stFrame%30u==0u||stFrame==1u)stSample();
            if(stFrame%30u==0u||stFrame==1u){stFrames.flush();stSamples.flush();}
            stRequire(stGapSeconds>0.&&stGapSeconds<=5.&&!pad.buttons&&!preferPad,"Frame stall or controller input");
            stRequire(bool(stFrames)&&bool(stSamples)&&!g.preview&&!g.saveFailed&&stFrame<34000u&&
                (stFrame==1u||(stHistory(stState)&&stState.hp>0.f&&std::isfinite(stWorld.x)&&std::isfinite(stWorld.y)&&
                std::isfinite(stWorld.z)&&screen!=Screen::Title)),"Session lost, state changed, invalid coordinates or input limit reached");
        };
        const auto stMark=[&](const char* stEvent){
            stRequire(g.read(*stDisk)&&stHistory(*stDisk)&&stHistory(g.checkpoint)&&stDisk->chapter==g.s.chapter&&
                      stDisk->recallAboard==g.aboardRecall()&&stDisk->shipDeck==g.checkpoint.shipDeck&&
                      horizontal(g.checkpoint.at,stDisk->at)<.01f,"Checkpoint integrity failure");
            stEvents<<stEvent<<','<<stFrame<<','<<stLap<<','<<stLeg<<','<<stWall<<','<<double(stFrame)/30.<<','<<g.s.playSeconds
                    <<','<<g.s.chapter<<','<<int(g.s.shipDeck)<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.saveRevision
                    <<','<<stDisk->chapter<<','<<int(stDisk->shipDeck)<<','<<stDisk->at.x<<','<<stDisk->at.z<<','<<stDisk->recallAboard
                    <<','<<stDisk->crew<<','<<stDisk->side<<','<<stDisk->dead<<','<<stDisk->ending<<','<<stDisk->dawnChoice
                    <<','<<stDisk->finalArc<<','<<stDisk->finalChoice<<','<<stDisk->recallChoice<<','<<stDisk->recallGrid[0]
                    <<','<<stDisk->recallGrid[1]<<','<<stDisk->recallGrid[2]<<'\n';
            for(size_t stIndex=0;stIndex<g.followers.size();++stIndex){
                const auto stPoint=g.followers[stIndex];
                const float stGapParty=horizontal(stPoint,g.s.at);
                stRequire(std::isfinite(stGapParty)&&std::isfinite(stPoint.y),"Invalid crew coordinates");
                stParty<<stFrame<<','<<stLap<<','<<stEvent<<','<<stIndex<<','<<g.s.chapter<<','<<g.aboardRecall()
                       <<','<<int(g.s.shipDeck)<<','<<int(g.followerDeck[stIndex])<<','<<stPoint.x<<','<<stPoint.y
                       <<','<<stPoint.z<<','<<stGapParty<<'\n';
            }
            stSample();stFrames.flush();stEvents.flush();stSamples.flush();stParty.flush();
            stRequire(bool(stEvents),"Event log unavailable");
        };
        const auto stTap=[&](UINT stKey){key(stKey,true);stTick();key(stKey,false);};
        const auto stStop=[&](){for(const UINT stKey:{stF,stB,stL,stR,stJ})key(stKey,false);};
        const auto stWalk=[&](float stX,float stZ,bool stHatch=false){
            const auto stPosition=[&](){return stHatch?g.worldPlayerAt():g.s.at;};
            stGoal={stX,0,stZ};
            int stStale=0,stClimb=0;
            float stBest=horizontal(stPosition(),stGoal);
            for(int stN=0;stN<520;++stN){
                stRequire(g.talk.title.empty()&&cinema==Cutscene::None,"Unexpected dialogue during movement");
                if(horizontal(stPosition(),stGoal)<.24f){stStop();return;}
                // Choose one of eight movement vectors in the live camera basis. If progress
                // stalls on a slope, hold jump, then try sidestepping in both directions.
                const V stDelta=stGoal-stPosition();
                float stA=wrap(std::atan2(stDelta.x,stDelta.z)-g.yaw);
                if(stStale==4&&g.grounded){stClimb=14;stMark("attempt-climb");}
                if(stStale>=15){
                    const int stCycle=(stStale-15)%80;
                    if(stCycle==0||stCycle==32)stMark("sidestep");
                    if(stCycle<12)stA+=PI*.5f;
                    else if(stCycle>=32&&stCycle<59)stA-=PI*.5f;
                }
                const float stDx=std::sin(stA),stDz=std::cos(stA);
                key(stF,stDz>.38268f);key(stB,stDz<-.38268f);
                key(stR,stDx>.38268f);key(stL,stDx<-.38268f);
                key(stJ,stClimb>0);if(stClimb>0)--stClimb;
                const int stPriorChapter=g.s.chapter;
                stTick();
                if(stPriorChapter!=g.s.chapter){
                    stRequire(stHatch&&!g.aboardRecall(),"Unexpected regional crossing");
                    stMark(g.s.chapter==1?"gangway-in":"gangway-out");
                }
                const float stGap=horizontal(stPosition(),stGoal);
                if(stGap<stBest-.015f){stBest=stGap;stStale=0;}else ++stStale;
                stRequire(stStale<150,"No progress for 150 movement frames");
            }
            stRequire(false,"Walking and detours did not reach the next route point");
        };
        const auto stSettle=[&](){
            stStop();stTick();
            for(int stN=0;stN<72&&!g.grounded;++stN)stTick();
            stRequire(g.grounded&&g.talk.title.empty()&&cinema==Cutscene::None,"Unstable interaction position");
        };
        const auto stTrail=[&](bool stOut){
            constexpr float stStops[]={-29.2f,-34.2f,-39.f,-43.f,-47.2f,-50.8f,-52.3f};
            for(int stI=0;stI<7;++stI){
                const float stZ=stStops[stOut?6-stI:stI];
                stWalk(shoreLandingTrailCenter(stZ),stZ);
            }
        };
        const auto stCoast=[&](bool stInbound){
            // Follow the same clear paths used by the east radio and ferry routes.
            const V stRoad[]={{63.5f,0,111.6f},{60,0,108},{55,0,111},{46,0,116},{31,0,118},{15,0,118},{2,0,117.7f},
                {4,0,108},{4,0,90},{4,0,69},{4,0,49},{14,0,49},{29,0,49},{38,0,45},{38,0,34},
                {38,0,19},{38,0,1},{31,0,-4},{23,0,-8}};
            if(stInbound){
                for(const auto& stPt:stRoad)stWalk(stPt.x,stPt.z);
                for(size_t stI=RadioEastPath.size();stI>0;--stI)stWalk(RadioEastPath[stI-1].x,RadioEastPath[stI-1].z);
            }else{
                for(const auto& stPt:RadioEastPath)stWalk(stPt.x,stPt.z);
                for(size_t stI=std::size(stRoad);stI>0;--stI)stWalk(stRoad[stI-1].x,stRoad[stI-1].z);
            }
        };
        const auto stIdle=[&](int stCount){for(int stN=0;stN<stCount;++stN)stTick();};
        const auto stConfirm=[&](){
            for(int stN=0;stN<16&&talkPage+1<talkPages;++stN)stTap(VK_NEXT);
            stRequire(talkPage+1==talkPages,"Dialogue pagination failed");
            stTap(VK_RETURN);
        };
        const auto stUse=[&](const Stop& stSite,const wchar_t* stLabel){
            stSettle();
            stRequire(screen==Screen::Play&&g.target==&stSite,"Incorrect transit target");
            stTap(stE);
            stRequire(!g.talk.title.empty()&&g.talk.first==stLabel,"Missing boarding action");
            stConfirm();
        };
        const auto stVoyage=[&](Cutscene stMovie,const wchar_t* stExit){
            stRequire(cinema==stMovie,"Missing passage");
            for(int stN=0;stN<530&&cinema==stMovie;++stN)stTick();
            stRequire(cinema==Cutscene::None&&g.talk.first==stExit,"Arrival failed");
            stConfirm();stSettle();
        };
        const auto stMenus=[&](){
            stSettle();
            const auto stBefore=g.saveRevision;
            const auto stAt=g.s.at;
            stTap('M');stIdle(3);
            stRequire(screen==Screen::Map&&!regionChart,"Local map failed");
            stTap(VK_TAB);stIdle(3);
            stRequire(screen==Screen::Map&&regionChart,"Regional map failed");
            stTap('M');stRequire(screen==Screen::Play,"Map did not close");
            stTap('L');stIdle(3);
            stRequire(screen==Screen::Journal,"Log did not open");
            stTap(VK_TAB);stIdle(3);
            stRequire(screen==Screen::Voyage,"Voyage did not open");
            stTap(VK_ESCAPE);
            stRequire(screen==Screen::Play,"Voyage did not close");
            stTap(VK_ESCAPE);
            stRequire(screen==Screen::Pause&&orbitPane<0&&!buttons.empty(),"Pause entry unavailable");
            const auto stPausedAt=g.time;
            stMark("paused");
            const auto& stHit=buttons.back();
            position(int(stHit.x+stHit.w*.5f),int(stHit.y+stHit.h*.5f));click();stClicked=true;
            stIdle(14);
            stRequire(screen==Screen::Pause&&orbitPane==0&&orbitButtonsLive,"Terminal did not open");
            stRequire(g.time==stPausedAt&&g.saveRevision==stBefore&&horizontal(g.s.at,stAt)<.001f,
                      "Position, world time or checkpoint changed during pause");
            stMark("terminal");
            stTap(VK_ESCAPE);stRequire(screen==Screen::Pause&&orbitPane<0,"Terminal did not close");
            stTap(VK_ESCAPE);
            stRequire(screen==Screen::Play&&g.saveRevision==stBefore&&horizontal(g.s.at,stAt)<.001f,"Menus moved the party or wrote a save");
            stMark("menus-closed");
        };
        stTick();
        stRequire(screen==Screen::Title&&g.hasSave&&g.read(*stSeed)&&stSeed->chapter==4&&stSeed->crew==255&&
                  stSeed->finalChoice==2&&stSeed->finalArc==255u&&stSeed->recallChoice==1&&stSeed->recallGrid==RecallTarget,
                  "Expected completed western campaign");
        stTap(VK_RETURN);
        stRequire(screen==Screen::Play&&g.saveRevision==0&&horizontal(g.s.at,stSeed->at)<.01f,"Continue failed");
        stMark("continued");
        stLeg="outbound";
        stWalk(-4.4f,84.1f);
        stUse(returnBoatStops()[1],L"登船");stVoyage(Cutscene::ReturnBoatVoyage,L"踏上岸");
        stMark("dawn-pier");
        stWalk(0,-29);
        stUse(dawnStops()[0],L"返回盐海");stVoyage(Cutscene::DawnArrival,L"踏上盐海");
        stMark("salt-pier");
        stLeg="coast";
        stCoast(true);stSettle();stMark("coast");
        for(int stTrip=1;stTrip<=12&&(stTrip<=8||stMoving<300.1);++stTrip){
            stLap=stTrip;
            const auto stRevision=g.saveRevision;
            stLeg="approach";stTrail(false);stWalk(0,-70.4f,true);stSettle();
            stRequire(g.s.chapter==1&&!g.aboardRecall()&&g.saveRevision==stRevision+1u,"Ordinary boarding failed");
            stLeg="bow";stMenus();
            stLeg="ascent";
            stWalk(.48f,21.8f);stWalk(.48f,13.65f);stWalk(.48f,9.35f);
            stWalk(0,-3.7f);stWalk(0,-11.4f);stWalk(0,-27.4f);stWalk(-6.9f,-27.4f);
            stWalk(-6.9f,-15.2f);stWalk(0,-13);stSettle();stIdle(120);
            stRequire(g.s.shipDeck==ShipDeck::Lookout&&g.s.lookoutSavedThisVisit&&g.saveRevision==stRevision+2u,
                      "No new lookout checkpoint");
            stMark("lookout");stLeg="top";stMenus();
            stLeg="descent";
            stWalk(-6.9f,-15.2f);stWalk(-6.9f,-27.4f);stWalk(0,-27.4f);stWalk(0,-13);stSettle();stIdle(60);
            stRequire(g.s.shipDeck==ShipDeck::Lower&&g.saveRevision==stRevision+2u,"Lower deck failed");
            stMark("lower");
            stLeg="exit";
            stWalk(0,-3.7f);stWalk(.48f,9.35f);stWalk(.48f,13.65f);stWalk(.48f,21.8f);
            stWalk(0,39.35f);stWalk(0,-52.25f,true);stSettle();
            stRequire(g.s.chapter==2&&!g.aboardRecall()&&g.saveRevision==stRevision+3u,"Disembarkation failed");
            stLeg="shore";stMenus();stTrail(true);stSettle();stMark("roundtrip");
            if(stLap==4||stLap==8){
                stLeg="buoy";
                stWalk(-8,-32);stWalk(-10.05f,-35.75f);
                stUse(recallStops()[0],L"登上余响号");stSettle();
                stRequire(g.aboardRecall()&&g.enemies.empty()&&g.saveRevision==stRevision+4u,"Auxiliary boarding failed");
                stMark("auxiliary");stMenus();
                stWalk(0,-25.6f);stUse(recallStops()[1],L"返回盐海");stSettle();
                stRequire(g.s.chapter==2&&!g.aboardRecall()&&g.saveRevision==stRevision+5u,"Buoy exit failed");
                stMark("buoy-exit");stWalk(-8,-32);
            }
        }
        stRequire(stMoving>=300.&&stLap>=8,"Insufficient sustained movement time");
        stLap=0;stLeg="home";stCoast(false);
        stUse(shoreStops()[10],L"登上维护船");stVoyage(Cutscene::DawnArrival,L"踏上岸");stMark("dawn-return");
        stWalk(4,-26);
        stUse(returnBoatStops()[0],L"登船");stVoyage(Cutscene::ReturnBoatVoyage,L"踏上岸");
        stRequire(g.s.chapter==4&&screen==Screen::Play&&g.s.hp>0&&horizontal(g.s.at,stSeed->at)<.02f,
                  "Return did not reach the original pier");
        stMark("returned");
        std::filesystem::copy_file(g.savePath,stProof/L"returned.save");
        return 0;
    }
