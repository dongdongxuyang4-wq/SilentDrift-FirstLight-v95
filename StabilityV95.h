    // V95. Replay the V81 route through normal controls in a single paced session.
    // Capture completed frames, not queued draws or a synthetic time counter.
    int verifyStabilityV95(const std::filesystem::path& stRoot,const std::filesystem::path& stCopy){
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
        boat92::Trace stBoat92;
        // A mapped progress page replaces synchronous sample-file writes. Its first
        // aligned LONG is the number of fully published sample groups, never a clock.
        struct StPulse95 final {
            HANDLE file=INVALID_HANDLE_VALUE,mapping=nullptr;
            LONG* page=nullptr;
            void open(const std::filesystem::path& path95){
                file=CreateFileW(path95.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                                 nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
                if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Progress file unavailable");
                mapping=CreateFileMappingW(file,nullptr,PAGE_READWRITE,0,4096,nullptr);
                if(!mapping)throw std::runtime_error("Progress mapping unavailable");
                page=static_cast<LONG*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,4096));
                if(!page)throw std::runtime_error("Progress page unavailable");
                page[1]=static_cast<LONG>(GetCurrentProcessId());
            }
            void close(){
                if(!FlushViewOfFile(page,4096)||!FlushFileBuffers(file))throw std::runtime_error("Progress flush failed");
                if(!UnmapViewOfFile(page))throw std::runtime_error("Progress unmap failed");
                page=nullptr;
                if(!CloseHandle(mapping))throw std::runtime_error("Progress map close failed");
                mapping=nullptr;
                if(!CloseHandle(file))throw std::runtime_error("Progress close failed");
                file=INVALID_HANDLE_VALUE;
            }
            ~StPulse95(){
                if(page)UnmapViewOfFile(page);
                if(mapping)CloseHandle(mapping);
                if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);
            }
        } stPulse95;
        stPulse95.open(stProof/L"progress.bin");
        struct StSave95 final : CheckpointObserver95 {
            struct Entry{
                std::array<StTimer::time_point,6> at{};
                unsigned frame=0,revision=0;
                bool inside=false;
            };
            std::array<Entry,128> entries{};
            unsigned nextFrame=1,count=0,expected=0;
            bool inside=false,invalid=false;
            void boundary(unsigned stage,uint32_t revision) noexcept override{
                if(count>=entries.size()||stage!=expected||stage>=6u){invalid=true;return;}
                auto& entry95=entries[count];
                entry95.at[stage]=StTimer::now();
                if(!stage){entry95.frame=nextFrame;entry95.revision=revision;entry95.inside=inside;}
                if(++expected==6u){++count;expected=0;}
            }
            ~StSave95() override {if(checkpointObserver95==this)checkpointObserver95=nullptr;}
        } stSave95;
        if(checkpointObserver95)throw std::runtime_error("Checkpoint observer already active");
        checkpointObserver95=&stSave95;
        struct StGroup95{
            unsigned frame;
            bool all;
            double buffers,publication;
        };
        std::vector<StGroup95> stGroups95;
        stGroups95.reserve(2048);
        // Keep the two high-rate traces out of the filesystem during gameplay.
        // Pre-touch fixed heap storage before the frame clock. A full buffer sets
        // badbit on its exception-enabled stream. Never overwrite an earlier row.
        struct StBuffer92 final : std::streambuf {
            std::vector<char> storage;
            std::filesystem::path target;
            bool attempted=false;
            explicit StBuffer92(std::filesystem::path file92,size_t capacity92)
                :storage(capacity92,0),target(std::move(file92)){
                setp(storage.data(),storage.data()+storage.size());
            }
            StBuffer92(const StBuffer92&)=delete;
            StBuffer92& operator=(const StBuffer92&)=delete;
            size_t used()const{return static_cast<size_t>(pptr()-pbase());}
            void drain(){
                if(attempted)throw std::runtime_error("Repeated stability log drain");
                attempted=true;
                HANDLE output92=CreateFileW(target.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
                if(output92==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create stability trace");
                DWORD written92=0;
                const DWORD bytes92=static_cast<DWORD>(used());
                const bool complete92=bytes92>0&&WriteFile(output92,storage.data(),bytes92,&written92,nullptr)!=0&&
                    written92==bytes92&&FlushFileBuffers(output92)!=0;
                const bool closed92=CloseHandle(output92)!=0;
                if(!complete92||!closed92)throw std::runtime_error("Incomplete stability trace drain");
            }
            ~StBuffer92() override {
                if(!attempted&&used()!=0u){try{drain();}catch(...){}} // Preserve partial rows on ordinary unwind.
            }
        };
        const auto stAllocBegin92=StTimer::now();
        StBuffer92 stFrameBuffer92(stProof/L"frames.csv",24u<<20u);
        StBuffer92 stTimingBuffer92(stProof/L"timing.csv",20u<<20u);
        StBuffer92 stEventBuffer95(stProof/L"events.csv",256u<<10u);
        StBuffer92 stSampleBuffer95(stProof/L"process.csv",512u<<10u);
        StBuffer92 stPartyBuffer95(stProof/L"party.csv",512u<<10u);
        const auto stAllocEnd92=StTimer::now();
        // Between completed GPU fences, charge each span once. CSV and readback work
        // following frame N belongs to the interval ending at N+1, never frame N.
        struct StBetween91{
            double frameLog=0.,eventLog=0.,sample=0.,sampleLog=0.,flush=0.,read=0.,input=0.,probe=0.,timingLog=0.;
            unsigned reads=0,samples=0,flushes=0;
            double sum()const{return frameLog+eventLog+sample+sampleLog+flush+read+input+probe+timingLog;}
        } stPending91;
        const auto stMs91=[](StTimer::duration stD91){return std::chrono::duration<double,std::milli>(stD91).count();};
        const auto stCpu91=[](){
            FILETIME stCreated91{},stExited91{},stKernel91{},stUser91{};
            if(!GetThreadTimes(GetCurrentThread(),&stCreated91,&stExited91,&stKernel91,&stUser91))
                throw std::runtime_error("Thread time unavailable");
            const auto stToTicks91=[](FILETIME stT91){
                return (static_cast<ULONGLONG>(stT91.dwHighDateTime)<<32u)|stT91.dwLowDateTime;
            };
            return stToTicks91(stKernel91)+stToTicks91(stUser91);
        };
        const auto stIO91=[](){
            IO_COUNTERS stCounts91{};
            if(!GetProcessIoCounters(GetCurrentProcess(),&stCounts91))throw std::runtime_error("I/O counters unavailable");
            return stCounts91;
        };
        const auto stKey91=[&](UINT stCode91,bool stDown91){
            const auto stT91=StTimer::now();key(stCode91,stDown91);
            stPending91.input+=stMs91(StTimer::now()-stT91);
        };
        const auto stRead91=[&](Save& stSaved91){
            const auto stT91=StTimer::now();
            const bool stOK91=g.read(stSaved91);
            stPending91.read+=stMs91(StTimer::now()-stT91);++stPending91.reads;
            return stOK91;
        };
        std::ostream stTiming91(&stTimingBuffer92);
        stTiming91.exceptions(std::ios::badbit|std::ios::failbit);
        stTiming91.precision(12);
        stTiming91<<"frame,prior_frame,between_ms,frame_log_ms,event_log_ms,sample_ms,sample_log_ms,flush_ms,read_ms,"
                    "input_ms,probe_ms,timing_log_ms,residual_ms,reads,samples,flushes,pace_ms,setup_ms,desktop_ms,"
                    "sync_ms,interval_ms,cpu_between_ms,cpu_loop_ms,io_read_bytes,io_write_bytes,tab_region,late_ms,"
                    "salt_before,salt_after,strait_before,strait_after,contour_before,contour_after,prep_disabled\n";
        auto stPriorCPU91=stCpu91();
        auto stPriorIO91=stIO91();
        const auto stBegin=StTimer::now();
        auto stPrior=stBegin,stDeadline=stBegin;
        const auto stPeriod=std::chrono::duration_cast<StTimer::duration>(std::chrono::duration<double>(1./30.));
        double stMoving=0.;
        const UINT stF=bindings.key(Control::Forward),stB=bindings.key(Control::Back),stR=bindings.key(Control::Right);
        const UINT stL=bindings.key(Control::Left),stJ=bindings.key(Control::Jump),stE=bindings.key(Control::Interact);
        std::ostream stFrames(&stFrameBuffer92);
        std::ostream stEvents(&stEventBuffer95),stSamples(&stSampleBuffer95);
        std::ostream stParty(&stPartyBuffer95);
        for(auto* stLog:std::array<std::ostream*,4>{&stFrames,&stEvents,&stSamples,&stParty}){
            stLog->precision(12);
            stLog->exceptions(std::ios::badbit|std::ios::failbit);
        }
        stParty<<"frame,lap,event,slot,chapter,aboard,deck,crew_deck,x,y,z,space,gap,world_x,world_y,world_z,player_x,player_y,player_z\r\n";
        stFrames<<"frame,lap,leg,wall_s,sim_s,play_s,game_s,frame_ms,interval_ms,screen,cinema,dialog,orbit,region,chapter,deck,x,y,z,"
                  "world_x,world_y,world_z,floor,grounded,hp,crew,side,dead,ending,dawn,choice,arc,key,opened,nav,light,voice,recall,aboard,"
                  "revision,failed,preview,enemies,stationed,forward,back,left,right,jump,use,enter,next,map,tab,log,esc,click,hit_x,hit_y,active_s,dxz,world_advanced,eligible,pace_ms\n";
        stEvents<<"event,frame,lap,leg,wall_s,sim_s,play_s,chapter,deck,x,y,z,revision,disk_chapter,disk_deck,disk_x,disk_z,disk_aboard,"
                  "crew,side,dead,ending,dawn_choice,arc,choice,recall_choice,nav,light,voice\r\n";
        stSamples<<"frame,lap,leg,wall_s,pid,handles,working_bytes,private_bytes,peak_working_bytes,page_faults,available_ram,trigger\r\n";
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
            stParty.flush();stTiming91.flush();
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
        const auto stFlush91=[&](bool stAll91){
            const auto stT91=StTimer::now();
            stFrames.flush();stSamples.flush();stTiming91.flush();
            if(stAll91){stEvents.flush();stParty.flush();}
            const auto stBuf95=StTimer::now();
            stPulse95.page[2]=static_cast<LONG>(stFrame);
            stPulse95.page[3]=static_cast<LONG>(stLap);
            stPulse95.page[4]=static_cast<LONG>(g.s.chapter);
            stPulse95.page[5]=static_cast<LONG>(g.saveRevision);
            InterlockedIncrement(stPulse95.page);
            const auto stSent95=StTimer::now();
            stPending91.flush+=stMs91(stSent95-stT91);++stPending91.flushes;
            stGroups95.push_back({stFrame,stAll91,stMs91(stBuf95-stT91),stMs91(stSent95-stBuf95)});
        };
        const auto stSample=[&](const char* stTrigger91){
            const auto stT91=StTimer::now();
            MEMORYSTATUSEX stRAM91{};
            stRAM91.dwLength=static_cast<DWORD>(sizeof(stRAM91));
            stRequire(GlobalMemoryStatusEx(&stRAM91)!=0,"Physical memory counters unavailable");
            DWORD stHandles=0;
            PROCESS_MEMORY_COUNTERS_EX stMemory{};
            stMemory.cb=static_cast<DWORD>(sizeof(stMemory));
            stRequire(GetProcessHandleCount(GetCurrentProcess(),&stHandles)!=0&&GetProcessMemoryInfo(GetCurrentProcess(),
                reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&stMemory),stMemory.cb)!=0,"Process counters unavailable");
            const auto stAcquired91=StTimer::now();
            stPending91.sample+=stMs91(stAcquired91-stT91);++stPending91.samples;
            stSamples<<stFrame<<','<<stLap<<','<<stLeg<<','<<stWall<<','<<GetCurrentProcessId()<<','<<stHandles
                     <<','<<stMemory.WorkingSetSize<<','<<stMemory.PrivateUsage<<','<<stMemory.PeakWorkingSetSize
                     <<','<<stMemory.PageFaultCount<<','<<stRAM91.ullAvailPhys<<','<<stTrigger91<<"\r\n";
            stPending91.sampleLog+=stMs91(StTimer::now()-stAcquired91);
        };
        const auto stTick=[&](){
            const auto stCheck91=StTimer::now();
            const auto stPreCPU91=stCpu91();
            const auto stPaceStart=StTimer::now();
            stPending91.probe+=stMs91(stPaceStart-stCheck91);
            const double stBetween91=stMs91(stPaceStart-stPrior);
            stDeadline+=stPeriod;
            while(StTimer::now()<stDeadline)Sleep(1);
            const auto stStart=StTimer::now();
            const double stLate91=stMs91(stStart-stDeadline);
            if(stStart-stDeadline>=stPeriod)stDeadline=stStart;
            const bool stTab91=screen==Screen::Map&&!regionChart&&edge[VK_TAB];
            const bool stWalking=screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
                (held[stF]||held[stB]||held[stL]||held[stR]);
            const auto stPrevAt=g.s.at;
            const auto stPrevGame=g.time;
            const auto stPrevChapter=g.s.chapter;
            // Observe only. Do not call the preparation or contour-building functions.
            const UINT stSaltBefore91=r.saltRows91(false),stStraitBefore91=r.saltRows91(true);
            const bool stContourBefore91=saltContourReady91;
            stBoat92.frame=stFrame+1u;
            stSave95.inside=true;
            const auto stCall91=StTimer::now();
            stBoat92.origin=stCall91;
            frame(1.f/30.f);
            const auto stSubmit91=StTimer::now();
            stSave95.inside=false;
            ++stSave95.nextFrame;
            r.sync();
            const auto stNow=StTimer::now();
            const auto stCompletedCPU91=stCpu91();
            const auto stCompletedIO91=stIO91();
            stBoat92.finish(stSubmit91);
            const auto stProbeEnd91=StTimer::now();
            const auto stCosts91=stPending91;
            stPending91={};
            stPending91.probe=stMs91(stProbeEnd91-stNow);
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
            const auto stLogStart91=StTimer::now();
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
            const auto stLogEnd91=StTimer::now();
            stPending91.frameLog=stMs91(stLogEnd91-stLogStart91);
            stTiming91<<stFrame<<','<<stFrame-1u<<','<<stBetween91<<','<<stCosts91.frameLog<<','<<stCosts91.eventLog
                      <<','<<stCosts91.sample<<','<<stCosts91.sampleLog<<','<<stCosts91.flush<<','<<stCosts91.read
                      <<','<<stCosts91.input<<','<<stCosts91.probe<<','<<stCosts91.timingLog<<','<<stBetween91-stCosts91.sum()
                      <<','<<stCosts91.reads<<','<<stCosts91.samples<<','<<stCosts91.flushes<<','<<stMs91(stStart-stPaceStart)
                      <<','<<stMs91(stCall91-stStart)<<','<<stMs91(stSubmit91-stCall91)<<','<<stMs91(stNow-stSubmit91)
                      <<','<<stMs91(stNow-stPrior)<<','<<static_cast<double>(stPreCPU91-stPriorCPU91)/10000.
                      <<','<<static_cast<double>(stCompletedCPU91-stPreCPU91)/10000.
                      <<','<<stCompletedIO91.ReadTransferCount-stPriorIO91.ReadTransferCount
                      <<','<<stCompletedIO91.WriteTransferCount-stPriorIO91.WriteTransferCount
                      <<','<<(stTab91&&screen==Screen::Map&&regionChart)<<','<<stLate91
                      <<','<<stSaltBefore91<<','<<r.saltRows91(false)<<','<<stStraitBefore91<<','<<r.saltRows91(true)
                      <<','<<stContourBefore91<<','<<saltContourReady91<<','<<skipMapPrep91<<'\n';
            stPending91.timingLog=stMs91(StTimer::now()-stLogEnd91);
            stClicked=false;stPrior=stNow;stPriorCPU91=stCompletedCPU91;stPriorIO91=stCompletedIO91;
            if(stFrame%30u==0u||stFrame==1u){stSample("tick");stFlush91(false);}
            stRequire(stGapSeconds>0.&&stGapSeconds<=5.&&!pad.buttons&&!preferPad,"Frame stall or controller input");
            stRequire(bool(stFrames)&&bool(stSamples)&&!g.preview&&!g.saveFailed&&stFrame<34000u&&
                (stFrame==1u||(stHistory(stState)&&stState.hp>0.f&&std::isfinite(stWorld.x)&&std::isfinite(stWorld.y)&&
                std::isfinite(stWorld.z)&&screen!=Screen::Title)),"Session lost, state changed, invalid coordinates or input limit reached");
        };
        const auto stMark=[&](const char* stEvent){
            stRequire(stRead91(*stDisk)&&stHistory(*stDisk)&&stHistory(g.checkpoint)&&stDisk->chapter==g.s.chapter&&
                      stDisk->recallAboard==g.aboardRecall()&&stDisk->shipDeck==g.checkpoint.shipDeck&&
                      horizontal(g.checkpoint.at,stDisk->at)<.01f,"Checkpoint integrity failure");
            const auto stEventStart91=StTimer::now();
            stEvents<<stEvent<<','<<stFrame<<','<<stLap<<','<<stLeg<<','<<stWall<<','<<double(stFrame)/30.<<','<<g.s.playSeconds
                    <<','<<g.s.chapter<<','<<int(g.s.shipDeck)<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.saveRevision
                    <<','<<stDisk->chapter<<','<<int(stDisk->shipDeck)<<','<<stDisk->at.x<<','<<stDisk->at.z<<','<<stDisk->recallAboard
                    <<','<<stDisk->crew<<','<<stDisk->side<<','<<stDisk->dead<<','<<stDisk->ending<<','<<stDisk->dawnChoice
                    <<','<<stDisk->finalArc<<','<<stDisk->finalChoice<<','<<stDisk->recallChoice<<','<<stDisk->recallGrid[0]
                    <<','<<stDisk->recallGrid[1]<<','<<stDisk->recallGrid[2]<<"\r\n";
            // Match the game visitor. An inactive ship-local slot has no distance to a shore player.
            std::array<bool,4> stVisible91{};
            std::array<V,4> stSubmitted91{};
            g.forFlightFollowers([&](int stMember91,V stPosition91){
                const auto stID91=static_cast<size_t>(stMember91);
                stRequire(stID91<stVisible91.size(),"Unexpected follower slot");
                stVisible91[stID91]=true;stSubmitted91[stID91]=stPosition91;
            });
            stRequire(g.followers.size()==stVisible91.size(),"Unexpected formation width");
            const V stHero91=g.worldPlayerAt();
            for(size_t stIndex=0;stIndex<g.followers.size();++stIndex){
                const auto stPoint=g.followers[stIndex];
                stRequire(std::isfinite(stPoint.x)&&std::isfinite(stPoint.y)&&std::isfinite(stPoint.z),"Invalid crew coordinates");
                stParty<<stFrame<<','<<stLap<<','<<stEvent<<','<<stIndex<<','<<g.s.chapter<<','<<g.aboardRecall()
                       <<','<<int(g.s.shipDeck)<<','<<int(g.followerDeck[stIndex])<<','<<stPoint.x<<','<<stPoint.y
                       <<','<<stPoint.z<<',';
                if(stVisible91[stIndex]){
                    const bool stShip91=g.s.chapter==1&&!g.aboardRecall();
                    const V stMemberWorld91=stShip91?flightToWorld(stSubmitted91[stIndex]):stSubmitted91[stIndex];
                    const float stGap91=horizontal(stHero91,stMemberWorld91);
                    stRequire((stShip91||g.s.chapter==2)&&std::isfinite(stGap91)&&std::isfinite(stMemberWorld91.y),
                              "Invalid follower reference frame");
                    stParty<<(stShip91?"ship":"shore-linked")<<','<<stGap91<<','<<stMemberWorld91.x<<','
                           <<stMemberWorld91.y<<','<<stMemberWorld91.z;
                }else stParty<<"inactive,,,,";
                stParty<<','<<stHero91.x<<','<<stHero91.y<<','<<stHero91.z<<"\r\n";
            }
            stPending91.eventLog+=stMs91(StTimer::now()-stEventStart91);
            stSample(stEvent);stFlush91(true);
            stRequire(bool(stEvents),"Event log unavailable");
        };
        const auto stTap=[&](UINT stKey){stKey91(stKey,true);stTick();stKey91(stKey,false);};
        const auto stStop=[&](){for(const UINT stKey:{stF,stB,stL,stR,stJ})stKey91(stKey,false);};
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
                stKey91(stF,stDz>.38268f);stKey91(stB,stDz<-.38268f);
                stKey91(stR,stDx>.38268f);stKey91(stL,stDx<-.38268f);
                stKey91(stJ,stClimb>0);if(stClimb>0)--stClimb;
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
            const auto stClick91=StTimer::now();
            position(int(stHit.x+stHit.w*.5f),int(stHit.y+stHit.h*.5f));click();stClicked=true;
            stPending91.input+=stMs91(StTimer::now()-stClick91);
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
        stRequire(screen==Screen::Title&&g.hasSave&&stRead91(*stSeed)&&stSeed->chapter==4&&stSeed->crew==255&&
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
        checkpointObserver95=nullptr;
        stRequire(!stSave95.invalid&&!stSave95.expected&&stSave95.count==g.saveRevision,"Incomplete checkpoint timing");
        const auto stCopyStart91=StTimer::now();
        std::filesystem::copy_file(g.savePath,stProof/L"returned.save");
        const auto stCopyEnd91=StTimer::now();
        std::ofstream stTail91(stProof/L"tail.csv");
        stTail91.exceptions(std::ios::badbit|std::ios::failbit);
        stTail91.precision(12);
        stTail91<<"after_frame,elapsed_ms,read_ms,sample_ms,flush_ms,copy_ms,reads,samples,flushes\n"
                <<stFrame<<','<<stMs91(stCopyEnd91-stPrior)<<','<<stPending91.read<<','<<stPending91.sample
                <<','<<stPending91.flush<<','<<stMs91(stCopyEnd91-stCopyStart91)<<','<<stPending91.reads
                <<','<<stPending91.samples<<','<<stPending91.flushes<<'\n';
        stTail91.flush();
        const auto stBoatBegin92=StTimer::now();
        stBoat92.save(stProof);
        const auto stBoatEnd92=StTimer::now();
        stFrameBuffer92.drain();
        const auto stFramesEnd92=StTimer::now();
        stTimingBuffer92.drain();
        const auto stTimingEnd92=StTimer::now();
        stSampleBuffer95.drain();
        const auto stSampleEnd95=StTimer::now();
        stEventBuffer95.drain();
        const auto stEventEnd95=StTimer::now();
        stPartyBuffer95.drain();
        const auto stPartyEnd95=StTimer::now();
        stPulse95.close();
        const auto stPulseEnd95=StTimer::now();
        std::ofstream stSaveLog95(stProof/L"checkpoint.csv");
        stSaveLog95.exceptions(std::ios::badbit|std::ios::failbit);
        stSaveLog95.precision(14);
        stSaveLog95<<"frame,inside_desktop,prior_revision,begin_ms,prepare_ms,open_ms,serialize_ms,close_ms,replace_ms,end_ms,total_ms\n";
        for(unsigned stI95=0;stI95<stSave95.count;++stI95){
            const auto& stItem95=stSave95.entries[stI95];
            const auto& stTimes95=stItem95.at;
            stSaveLog95<<stItem95.frame<<','<<stItem95.inside<<','<<stItem95.revision<<','<<stMs91(stTimes95[0]-stBegin);
            for(size_t stK95=1;stK95<stTimes95.size();++stK95)
                stSaveLog95<<','<<stMs91(stTimes95[stK95]-stTimes95[stK95-1]);
            stSaveLog95<<','<<stMs91(stTimes95.back()-stBegin)<<','<<stMs91(stTimes95.back()-stTimes95[0])<<'\n';
        }
        stSaveLog95.close();
        const auto stSaveEnd95=StTimer::now();
        std::ofstream stGroupLog95(stProof/L"publication.csv");
        stGroupLog95.exceptions(std::ios::badbit|std::ios::failbit);
        stGroupLog95.precision(12);
        stGroupLog95<<"frame,event,buffers_ms,publication_ms\n";
        for(const auto& stGroup95:stGroups95)
            stGroupLog95<<stGroup95.frame<<','<<stGroup95.all<<','<<stGroup95.buffers<<','<<stGroup95.publication<<'\n';
        stGroupLog95.close();
        const auto stGroupEnd95=StTimer::now();
        std::ofstream stDrain92(stProof/L"log-drain.csv");
        stDrain92.exceptions(std::ios::badbit|std::ios::failbit);
        stDrain92.precision(12);
        stDrain92<<"frame,alloc_ms,frames_capacity,timing_capacity,frames_bytes,timing_bytes,boat_rows,"
                   "boat_write_close_ms,frames_write_flush_close_ms,timing_write_flush_close_ms,"
                   "all_three_logs_ms,final_frame_to_drain_ms,process_bytes,events_bytes,party_bytes,"
                   "process_write_flush_close_ms,events_write_flush_close_ms,party_write_flush_close_ms,"
                   "progress_flush_close_ms,checkpoint_write_close_ms,publication_write_close_ms,"
                   "all_logs_ms,final_frame_to_all_logs_ms\n"
                 <<stFrame<<','<<stMs91(stAllocEnd92-stAllocBegin92)<<','<<stFrameBuffer92.storage.size()
                 <<','<<stTimingBuffer92.storage.size()<<','<<stFrameBuffer92.used()<<','<<stTimingBuffer92.used()
                 <<','<<stBoat92.rows.size()<<','<<stMs91(stBoatEnd92-stBoatBegin92)
                 <<','<<stMs91(stFramesEnd92-stBoatEnd92)<<','<<stMs91(stTimingEnd92-stFramesEnd92)
                 <<','<<stMs91(stTimingEnd92-stBoatBegin92)<<','<<stMs91(stTimingEnd92-stPrior)
                 <<','<<stSampleBuffer95.used()<<','<<stEventBuffer95.used()<<','<<stPartyBuffer95.used()
                 <<','<<stMs91(stSampleEnd95-stTimingEnd92)<<','<<stMs91(stEventEnd95-stSampleEnd95)
                 <<','<<stMs91(stPartyEnd95-stEventEnd95)<<','<<stMs91(stPulseEnd95-stPartyEnd95)
                 <<','<<stMs91(stSaveEnd95-stPulseEnd95)<<','<<stMs91(stGroupEnd95-stSaveEnd95)
                 <<','<<stMs91(stGroupEnd95-stBoatBegin92)<<','<<stMs91(stGroupEnd95-stPrior)<<'\n';
        stDrain92.close();
        return 0;
    }
