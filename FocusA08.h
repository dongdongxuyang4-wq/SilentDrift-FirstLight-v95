    // A08 samples the same score mixer at 32 kHz. Never infer hardware success from these records.
    inline static XINPUT_STATE inputA08{};
    static DWORD WINAPI readPadA08(DWORD indexA08,XINPUT_STATE* destA08){
        if(indexA08||!destA08)return ERROR_DEVICE_NOT_CONNECTED;
        *destA08=inputA08;
        return ERROR_SUCCESS;
    }
    // Device-free four-slot sink. One synchronous pump per foreground frame.
    // The worker never polls this sink between acknowledged commands.
    struct FocusScoreSinkA08 final : ScoreOutput88 {
        static constexpr unsigned blockFrames=1536;
        struct Block {
            std::array<int16_t,blockFrames*2> samples{};
            unsigned slot=0;
            int cueId=0;
            float gainBefore=0,gainAfter=0;
            uint64_t offset=0,consumedAt=0,priorEnd=0;
            DWORD writer=0;
        };
        std::vector<Block> blocks;
        struct FocusEdgeA89 {
            bool muted;
            DWORD threadId;
            unsigned applied;
            uint64_t lastPlay,readAt,written;
            std::array<uint64_t,4> pending;
        };
        std::vector<FocusEdgeA89> edgesA89;
        std::array<uint64_t,4> ends{};
        uint64_t consumed=0,submitted=0;
        unsigned pauses=0,resumes=0,violations=0;
        unsigned decisions=0;
        uint64_t decisionSerial=0;
        DWORD decisionThread=0;
        int recordedCue=-1,recordedVolume=-1,recordedGain=-1;
        DWORD focusThread=0;
        bool paused=false;
        bool realtime()const override{return false;}
        void apply(uint64_t sequence,int wanted,int volumeValue,int sceneDuck) override{
            if(paused||sequence<=decisionSerial)++violations;
            ++decisions;decisionSerial=sequence;decisionThread=GetCurrentThreadId();
            recordedCue=wanted;recordedVolume=volumeValue;recordedGain=sceneDuck;
        }
        bool writable(unsigned slot) override{
            if(slot>=ends.size()){++violations;return false;}
            return !paused&&ends[slot]<=consumed;
        }
        bool write(unsigned slot,const int16_t* pcm,int frames,int selected,float before,float after) override{
            if(!pcm||frames!=int(blockFrames)||!writable(slot)||blocks.size()>=blocks.capacity()){
                ++violations;return false;
            }
            auto& emission=blocks.emplace_back();
            emission.slot=slot;emission.cueId=selected;
            emission.gainBefore=before;emission.gainAfter=after;
            emission.offset=submitted;emission.consumedAt=consumed;emission.priorEnd=ends[slot];
            emission.writer=GetCurrentThreadId();
            std::copy_n(pcm,emission.samples.size(),emission.samples.begin());
            submitted+=blockFrames;ends[slot]=submitted;
            return true;
        }
        void focus(bool pauseRequest) override{
            focusThread=GetCurrentThreadId();
            // Record the worker boundary itself, before the next scene or write can modify the slots.
            edgesA89.push_back({pauseRequest,focusThread,decisions,decisionSerial,consumed,submitted,ends});
            if(paused==pauseRequest)++violations;
            if(pauseRequest)++pauses;else ++resumes;
            paused=pauseRequest;
        }
    } endpointA08;
    MusicCue selectedA08=MusicCue::Count;
    unsigned chunksA08=0,pcmHashA08=0;
    int gainA08=-1;
    uint64_t pcmFramesA08=0;
    void mixFocusA08(MusicCue musicIdA08,int levelA08){
        selectedA08=musicIdA08;
        const int countA08=chunksA08%3u==0u?1066:1067;
        std::array<int16_t,2134> pcmA08{};
        if(!music.renderPcm(musicIdA08,pcmA08.data(),countA08,levelA08))
            throw std::runtime_error("A08 digital mix failed");
        ++chunksA08;pcmFramesA08+=uint64_t(countA08);gainA08=levelA08;
        pcmHashA08=2166136261u;
        for(int nA08=0;nA08<2*countA08;++nA08)
            pcmHashA08=(pcmHashA08^uint16_t(pcmA08[nA08]))*16777619u;
    }
    int verifyFocusA08(const std::filesystem::path& focusRoot){
        const auto proofA08=focusRoot/L"proof",copyA08=focusRoot/L"isolated.save",modeA08=focusRoot.filename();
        if(!win||interactive||!pollController||screen!=Screen::Title||!g.savePath.empty()||
           r.width!=1366u||r.height!=768u||!std::filesystem::create_directory(proofA08))return 2;
        const bool padCaseA08=modeA08==L"pad",mouseCaseA08=modeA08==L"mouse",windowCaseA08=modeA08==L"window";
        std::ofstream rowsA08(proofA08/L"frames.csv"),notesA08(proofA08/L"messages.csv");
        rowsA08.exceptions(std::ios::failbit|std::ios::badbit);notesA08.exceptions(std::ios::failbit|std::ios::badbit);
        rowsA08<<std::setprecision(10)
               <<"frame,stage,step,advanced,active,screen,time,play_seconds,hp,shield,stamina,x,y,z,yaw,pitch,"
                 "charge,echo,pattern,enemy_hp,guard,delay,parry_at,phase,age,buffer,contacts,serial,pulse,grounded,"
                 "held_j,held_w,held_right,block_j,block_w,block_right,raw_buttons,raw_rt,raw_lx,raw_rx,"
                 "buttons,pressed,pad_block,left_x,right_x,wait_move,wait_look,"
                 "fx,fx_last,fx_bytes,foot,stop,chunks,frames,hash,duck,cue,prism,weight,paused_device,restarted_device,"
                 "preview,revision,dead,chapter,cinema,dialog,visible,os_active,captured,attack,forward,parry,pulse_in\n";
        notesA08<<"after_frame,step,action,msg,wp,lp,reply,active,play,pause,held_j,edge_j,held_escape,edge_escape,stops,"
                   "seq,j,w,s,held_w,edge_w,held_s,edge_s,held_right,edge_right,held_guard,edge_guard,held_rmb,edge_rmb,"
                   "block_j,block_w,block_s,keep_w,keep_s,pad_buttons,pad_pressed,pad_block,prefer_pad,wait_move,wait_look,"
                   "bound_forward,bound_back,bound_attack\n";
        int frameA08=0,stepA08=0;
        int seqA08=0;
        const auto needA08=[&](bool okA08,const char* whyA08){
            if(okA08)return;
            std::ofstream(proofA08/L"failure.txt")<<frameA08<<' '<<stepA08<<' '<<whyA08<<'\n';
            throw std::runtime_error(whyA08);
        };
        audio.focusTape.observe=true;
        g.savePath=copyA08;refreshContinueCard();loadMenuPreferences();
        Save initialA08{};
        needA08(g.hasSave&&g.read(initialA08)&&initialA08.chapter==3&&initialA08.dawn==1023u&&
            !initialA08.dawnFilmPending&&!bit(initialA08.dead,RegulatorId),"A08 expected real overload checkpoint");
        const UINT strikeA08=bindings.key(Control::Attack),forwardA08=bindings.key(Control::Forward);
        const UINT guardA08=bindings.key(Control::Parry);
        const UINT backA08=bindings.key(Control::Back);
        const bool pauseCaseA08=modeA08==L"pause";
        const bool guardCaseA89=modeA08==L"guard";
        for(const UINT boundA08:{strikeA08,forwardA08,guardA08,backA08})
            needA08(boundA08!=0u&&boundA08<held.size(),"Invalid A08 binding");
        const auto noteA08=[&](const char* whatA08,UINT msgA08,WPARAM wpA08,LPARAM lpA08,LRESULT replyA08){
            notesA08<<frameA08<<','<<stepA08<<','<<whatA08<<','<<msgA08<<','<<wpA08<<','<<lpA08<<','<<replyA08
                    <<','<<active<<','<<(screen==Screen::Play)<<','<<(screen==Screen::Pause)<<','<<held[strikeA08]
                    <<','<<edge[strikeA08]<<','<<held[VK_ESCAPE]<<','<<edge[VK_ESCAPE]<<','<<audio.focusTape.stops
                    <<','<<++seqA08<<','<<strikeA08<<','<<forwardA08<<','<<backA08
                    <<','<<held[forwardA08]<<','<<edge[forwardA08]<<','<<held[backA08]<<','<<edge[backA08]
                    <<','<<held[VK_RIGHT]<<','<<edge[VK_RIGHT]<<','<<held[guardA08]<<','<<edge[guardA08]
                    <<','<<held[VK_RBUTTON]<<','<<edge[VK_RBUTTON]<<','<<blockedControlKeys[strikeA08]
                    <<','<<blockedControlKeys[forwardA08]<<','<<blockedControlKeys[backA08]
                    <<','<<(pausedWalkA08[0]==forwardA08)<<','<<(pausedWalkA08[1]==backA08)
                    <<','<<pad.buttons<<','<<pad.pressed<<','<<blockedControlPad<<','<<preferPad
                    <<','<<waitMoveCenter<<','<<waitLookCenter<<','<<bindingHeld(Control::Forward)
                    <<','<<bindingHeld(Control::Back)<<','<<bindingHeld(Control::Attack)<<'\n';
            notesA08.flush();
        };
        const auto sendA08=[&](const char* tagA08,UINT msgA08,WPARAM wpA08,LPARAM lpA08){
            const auto replyA08=SendMessageW(win,msgA08,wpA08,lpA08);
            noteA08(tagA08,msgA08,wpA08,lpA08,replyA08);
            return replyA08;
        };
        const auto downA08=[&](UINT codeA08){sendA08("down",WM_KEYDOWN,codeA08,1);};
        const auto upA08=[&](UINT codeA08){sendA08("up",WM_KEYUP,codeA08,LPARAM(0xc0000001u));};
        const auto repeatA08=[&](UINT codeA08){sendA08("repeat",WM_KEYDOWN,codeA08,LPARAM(0x40000001u));};
        std::ofstream blockLogA08(proofA08/L"score-blocks.csv"),pumpLogA08(proofA08/L"score-pumps.csv");
        std::ofstream audioBytesA08(proofA08/L"worker-stereo-32000.s16le",std::ios::binary);
        std::ofstream edgesLogA89(proofA08/L"score-focus.csv");
        for(auto* streamA08:{&blockLogA08,&pumpLogA08,&audioBytesA08,&edgesLogA89})
            streamA08->exceptions(std::ios::failbit|std::ios::badbit);
        edgesLogA89<<"seen_frame,game_step,paused,thread,applied,last_play,consumed,submitted,end0,end1,end2,end3\n";
        blockLogA08<<std::setprecision(10)
            <<"frame,block,slot,cue,before,after,offset,consumed,prior_end,writer,hash,reference,different,peak\n";
        pumpLogA08<<"frame,step,active,ui_thread,focus_thread,volume,duck,cue,paused,pauses,resumes,violations,"
                    "blocks,submitted,consumed,end0,end1,end2,end3,decisions,command,worker,cue_rcvd,volume_rcvd,duck_rcvd\n";
        auto referenceA08=std::make_unique<MusicDeck>();
        size_t sentA08=0;
        size_t seenEdgeA89=0;
        endpointA08.blocks.reserve(160);
        endpointA08.edgesA89.reserve(8);
        struct JoinFocusA08{
            Desktop& appA08;
            ~JoinFocusA08(){appA08.liveMusic88.stop();}
        } joinFocusA08{*this};
        liveMusic88.attach(&endpointA08);
        const auto reportPumpA08=[&](){
            for(;seenEdgeA89<endpointA08.edgesA89.size();++seenEdgeA89){
                const auto& eventA89=endpointA08.edgesA89[seenEdgeA89];
                edgesLogA89<<frameA08<<','<<stepA08<<','<<eventA89.muted<<','<<eventA89.threadId<<','
                           <<eventA89.applied<<','<<eventA89.lastPlay<<','<<eventA89.readAt<<','<<eventA89.written;
                for(auto endA89:eventA89.pending)edgesLogA89<<','<<endA89;
                edgesLogA89<<'\n';
                edgesLogA89.flush();
            }
            // Match selectTrack on *every* active pump, even when all four slots are busy.
            referenceA08->volume=music.volume;
            if(active)needA08(referenceA08->selectTrack(selectedA08),"A08 independent score selection failed");
            for(;sentA08<endpointA08.blocks.size();++sentA08){
                const auto& itemA08=endpointA08.blocks[sentA08];
                std::array<int16_t,3072> expectedA08{};
                needA08(referenceA08->renderPcm(selectedA08,expectedA08.data(),1536,gainA08),"A08 reference mix failed");
                unsigned hashA08=2166136261u,checkHashA08=2166136261u;
                int mismatchA08=0,peakA08=0;
                for(size_t kA08=0;kA08<expectedA08.size();++kA08){
                    const auto realA08=itemA08.samples[kA08];
                    hashA08=(hashA08^uint16_t(realA08))*16777619u;
                    checkHashA08=(checkHashA08^uint16_t(expectedA08[kA08]))*16777619u;
                    if(realA08!=expectedA08[kA08])++mismatchA08;
                    peakA08=std::max(peakA08,std::abs(int(realA08)));
                }
                audioBytesA08.write(reinterpret_cast<const char*>(itemA08.samples.data()),
                                    static_cast<std::streamsize>(itemA08.samples.size()*sizeof(int16_t)));
                blockLogA08<<frameA08<<','<<sentA08<<','<<itemA08.slot<<','<<itemA08.cueId
                           <<','<<itemA08.gainBefore<<','<<itemA08.gainAfter<<','<<itemA08.offset
                           <<','<<itemA08.consumedAt<<','<<itemA08.priorEnd<<','<<itemA08.writer
                           <<','<<hashA08<<','<<checkHashA08<<','<<mismatchA08<<','<<peakA08<<'\n';
            }
            // Model consumption only at the foreground frame boundary, never on a timer.
            if(active)endpointA08.consumed=pcmFramesA08;
            pumpLogA08<<frameA08<<','<<stepA08<<','<<active<<','<<GetCurrentThreadId()<<','<<endpointA08.focusThread
                      <<','<<music.volume<<','<<gainA08<<','<<int(selectedA08)<<','<<endpointA08.paused
                      <<','<<endpointA08.pauses<<','<<endpointA08.resumes<<','<<endpointA08.violations
                      <<','<<sentA08<<','<<endpointA08.submitted<<','<<endpointA08.consumed;
            for(auto endA08:endpointA08.ends)pumpLogA08<<','<<endA08;
            pumpLogA08<<','<<endpointA08.decisions<<','<<endpointA08.decisionSerial<<','<<endpointA08.decisionThread
                      <<','<<endpointA08.recordedCue<<','<<endpointA08.recordedVolume<<','<<endpointA08.recordedGain<<'\n';
            pumpLogA08.flush();blockLogA08.flush();audioBytesA08.flush();
        };
        const auto tickA08=[&](const char* tagA08,bool advanceA08=false){
            const float oldA08=g.time;
            const auto oldMixA08=chunksA08;
            frame(1.f/30.f);++frameA08;
            const bool advancedA08=g.time>oldA08&&frameA08>2;
            if(advancedA08)++stepA08;
            reportPumpA08();
            const Enemy* foeA08=nullptr;
            for(const auto& unitA08:g.enemies)
                if(unitA08.id==RegulatorId&&!unitA08.simulated&&unitA08.hp>0.f)foeA08=&unitA08;
            const auto& rawA08=inputA08.Gamepad;
            const auto& tapeA08=audio.focusTape;
            const auto& stateA08=g.s;
            const bool visibleA08=IsWindowVisible(win)!=FALSE,osActiveA08=GetActiveWindow()==win||GetFocus()==win;
            rowsA08<<frameA08<<','<<tagA08<<','<<stepA08<<','<<advancedA08<<','<<active<<','
                   <<(screen==Screen::Title?"title":screen==Screen::Pause?"pause":screen==Screen::Play?"play":"other")
                   <<','<<g.time<<','<<stateA08.playSeconds<<','<<stateA08.hp<<','<<stateA08.shield<<','<<stateA08.stamina
                   <<','<<stateA08.at.x<<','<<stateA08.at.y<<','<<stateA08.at.z<<','<<g.yaw<<','<<g.pitch
                   <<','<<(foeA08?foeA08->charge:0.f)<<','<<g.regulator.echoTimer<<','<<(foeA08?int(foeA08->pattern):0)
                   <<','<<(foeA08?foeA08->hp:0.f)<<','<<g.guard<<','<<g.guardDelay<<','<<g.defense.parryAt
                   <<','<<int(g.blade.phase)<<','<<g.blade.age<<','<<g.attackBuffer<<','<<g.bladeContacts
                   <<','<<g.combatSerial<<','<<g.pulseDelay<<','<<g.grounded
                   <<','<<held[strikeA08]<<','<<held[forwardA08]<<','<<held[VK_RIGHT]
                   <<','<<blockedControlKeys[strikeA08]<<','<<blockedControlKeys[forwardA08]<<','<<blockedControlKeys[VK_RIGHT]
                   <<','<<rawA08.wButtons<<','<<int(rawA08.bRightTrigger)<<','<<rawA08.sThumbLX<<','<<rawA08.sThumbRX
                   <<','<<pad.buttons<<','<<pad.pressed<<','<<blockedControlPad<<','<<pad.move.x<<','<<pad.look.x
                   <<','<<waitMoveCenter<<','<<waitLookCenter<<','<<tapeA08.effects<<','<<int(tapeA08.last)
                   <<','<<tapeA08.clipBytes<<','<<tapeA08.steps<<','<<tapeA08.stops
                   <<','<<chunksA08<<','<<pcmFramesA08<<','<<pcmHashA08<<','<<gainA08<<','<<int(soundtrack())
                   <<','<<music.trackFrame(MusicCue::Prism)<<','<<music.trackWeight(MusicCue::Prism)
                   <<','<<music.focusAudio.pauseCalls<<','<<music.focusAudio.restartCalls<<','<<g.preview<<','<<g.saveRevision
                   <<','<<stateA08.dead<<','<<stateA08.chapter<<','<<int(cinema)<<','<<!g.talk.title.empty()
                   <<','<<visibleA08<<','<<osActiveA08<<','<<captured<<','<<focusAttackA08<<','<<focusMoveA08
                   <<','<<focusGuardA08<<','<<focusPulseA08<<'\n';
            rowsA08.flush();
            needA08(!visibleA08&&!osActiveA08&&!captured&&!interactive&&g.savePath==copyA08,
                    "A08 left isolated mode");
            needA08(advanceA08==advancedA08&&chunksA08==oldMixA08+unsigned(active),
                    "A08 unexpected combat or mixer advance");
            needA08(frameA08==1||(foeA08&&!g.preview&&!g.saveFailed&&g.talk.title.empty()&&cinema==Cutscene::None&&
                    stateA08.hp>0.f&&stateA08.chapter==3&&stateA08.dead==initialA08.dead&&
                    (screen==Screen::Play||screen==Screen::Pause)&&!g.saveRevision),"A08 unexpected encounter change");
        };
        tickA08("title");downA08(VK_RETURN);tickA08("continue");upA08(VK_RETURN);
        needA08(screen==Screen::Play&&horizontal(g.s.at,initialA08.at)<.05f&&g.s.hp==initialA08.hp&&
                g.s.shield==initialA08.shield,"A08 title did not continue selected save");
        const auto disturbA08=[&](){
            const bool cutA08=windowCaseA08||mouseCaseA08||(padCaseA08&&stepA08==48)||
                (guardCaseA89&&stepA08!=61);
            const bool minimizeA08=(windowCaseA08&&stepA08==48)||(guardCaseA89&&stepA08==63);
            auto& deviceA08=inputA08.Gamepad;
            // Keep a previously submitted attack distinct from a button pressed only in a menu.
            if(cutA08){
                if(stepA08!=77)downA08(strikeA08);
                downA08(forwardA08);downA08(guardA08);downA08(VK_RIGHT);
                noteA08("before-blur",0,0,0,0);
                if(minimizeA08)sendA08("minimize",WM_SIZE,SIZE_MINIMIZED,0);
                else if(stepA08==32||(guardCaseA89&&stepA08==60))sendA08("blur",WM_KILLFOCUS,0,0);
                sendA08("inactive",WM_ACTIVATE,WA_INACTIVE,0);
                sendA08("duplicate",WM_KILLFOCUS,0,0);
                needA08(!active&&screen==Screen::Pause&&!held[strikeA08]&&!edge[guardA08],"A08 blur left live input");
                downA08(VK_ESCAPE);downA08(strikeA08);
                sendA08("inactive-right",WM_RBUTTONDOWN,MK_RBUTTON,0);
                if(minimizeA08){
                    // No frames while minimized, matching the message-loop branch.
                    sendA08("restore-inactive",WM_SIZE,SIZE_RESTORED,MAKELPARAM(1366,768));
                    needA08(!active,"A08 restored inactive window resumed automatically");
                }
                for(int kA08=0;kA08<7;++kA08)tickA08("inactive");
                needA08(sendA08("activation-click",WM_MOUSEACTIVATE,reinterpret_cast<WPARAM>(win),
                       MAKELPARAM(HTCLIENT,WM_LBUTTONDOWN))==MA_ACTIVATEANDEAT,"A08 activation click not consumed");
                // Do not request real OS focus. Exercise the foreground half at Desktop's boundary.
                focus(true);noteA08("desktop-foreground",0,0,0,0);
                repeatA08(VK_ESCAPE);repeatA08(strikeA08);repeatA08(forwardA08);
                if(padCaseA08){
                    deviceA08.wButtons=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_RIGHT_SHOULDER;
                    deviceA08.bRightTrigger=190;deviceA08.sThumbLX=20000;deviceA08.sThumbRX=20000;
                }
                tickA08("refocus-held");
                needA08(screen==Screen::Pause&&!held[strikeA08]&&!held[VK_ESCAPE]&&!pad.buttons,
                        "A08 held input resumed or armed on return");
                upA08(VK_ESCAPE);upA08(strikeA08);upA08(forwardA08);upA08(guardA08);upA08(VK_RIGHT);
                sendA08("right-up",WM_RBUTTONUP,0,0);
                deviceA08={};
            }else if(padCaseA08){
                deviceA08.wButtons=XINPUT_GAMEPAD_START;tickA08("pause-start");deviceA08={};
            }else{
                downA08(VK_ESCAPE);tickA08("pause-escape");upA08(VK_ESCAPE);
            }
            needA08(screen==Screen::Pause,"A08 pause unavailable");
            tickA08("pause-neutral");tickA08("pause-idle");
            noteA08("pause-ready",0,0,0,0);
            if(padCaseA08){
                deviceA08.wButtons=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_RIGHT_SHOULDER;
                deviceA08.bRightTrigger=190;
                // Outside both input dead zones but below the menu navigation threshold.
                deviceA08.sThumbLX=14000;deviceA08.sThumbRX=14200;
                tickA08("resume-a");
            }else{
                if(pauseCaseA08&&stepA08==48){
                    // Both axes cancelled on step 48. Re-press in this message batch,
                    // before the menu gets another frame, to revoke the old key's continuity.
                    upA08(forwardA08);downA08(forwardA08);upA08(backA08);
                }
                if(!held[strikeA08])downA08(strikeA08);
                if(!held[forwardA08])downA08(forwardA08);
                downA08(VK_RIGHT);
                noteA08("menu-held",0,0,0,0);
                if(mouseCaseA08){
                    needA08(!buttons.empty(),"A08 missing pause actions");
                    const auto& itemA08=buttons.front();
                    const LPARAM atA08=MAKELPARAM(int(itemA08.x+itemA08.w*.5f),int(itemA08.y+itemA08.h*.5f));
                    downA08(guardA08);upA08(guardA08);
                    sendA08("continue-click",WM_LBUTTONDOWN,MK_LBUTTON,atA08);
                    sendA08("left-up",WM_LBUTTONUP,0,atA08);
                }else{
                    downA08(VK_ESCAPE);tickA08("resume-escape");upA08(VK_ESCAPE);
                }
            }
            needA08(active&&screen==Screen::Play,"A08 explicit continue did not close pause");
            noteA08("continued",0,0,0,0);
        };
        bool counterA08=false;
        for(int nextA08=1;nextA08<=94;++nextA08){
            // Fixed adjacent edges: before the guard input, after input, just before contact and after contact.
            const bool interruptA08=guardCaseA89?(nextA08==61||nextA08==62||nextA08==64||nextA08==65):
                modeA08!=L"baseline"&&(nextA08==33||nextA08==49||nextA08==78);
            if(guardCaseA89&&(nextA08==62||nextA08==64||nextA08==65||nextA08==66)){
                upA08(strikeA08);upA08(forwardA08);upA08(VK_RIGHT);
            }
            if(interruptA08)disturbA08();
            if(nextA08==36||nextA08==52||nextA08==81){
                upA08(strikeA08);upA08(forwardA08);upA08(VK_RIGHT);inputA08.Gamepad={};
                if(pauseCaseA08&&nextA08==81)upA08(backA08);
            }
            // Step 48 re-presses in the menu. At 77 keep both directions through the first live tick.
            // Opposite inputs cancel on the original motion path while each binding is observable.
            if(pauseCaseA08&&(nextA08==48||nextA08==77)){downA08(forwardA08);downA08(backA08);}
            if(nextA08==76)downA08(strikeA08);
            if(nextA08==78&&(modeA08==L"baseline"||guardCaseA89))upA08(strikeA08);
            if(nextA08==87){
                if(padCaseA08)inputA08.Gamepad.wButtons=XINPUT_GAMEPAD_RIGHT_SHOULDER;
                else downA08(strikeA08);
            }
            if(nextA08==88){upA08(strikeA08);inputA08.Gamepad={};}
            if(nextA08==89){downA08(forwardA08);downA08(VK_RIGHT);}
            if(nextA08==92){upA08(forwardA08);upA08(VK_RIGHT);}
            const bool defendA08=!counterA08&&g.regulator.echoTimer>0.f&&g.regulator.echoTimer<=.14f;
            if(defendA08)downA08(guardA08);
            tickA08(defendA08?"guard-return":interruptA08?"first-live":"fight",true);
            if(interruptA08)noteA08("first-step",0,0,0,0);
            if(defendA08){upA08(guardA08);counterA08=true;}
        }
        needA08(counterA08&&stepA08==94&&g.bladeContacts>0,"A08 incomplete return or attack coverage");
        return 0;
    }
    bool focusAttackA08=false,focusGuardA08=false,focusPulseA08=false;
    float focusMoveA08=0.f;
