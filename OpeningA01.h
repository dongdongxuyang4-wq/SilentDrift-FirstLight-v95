// Include in Desktop's public section in the candidate build only.
int verifyOpeningA01(const std::filesystem::path& rootA01,bool skipA01){
    namespace fsA01=std::filesystem;
    if(win||pollController||screen!=Screen::Title||!active||!g.savePath.empty()||
       r.width!=1366u||r.height!=768u||!rootA01.is_absolute()||
       rootA01!=rootA01.lexically_normal()||rootA01.filename().empty())return 2;
    for(auto partA01=rootA01;partA01!=partA01.root_path();partA01=partA01.parent_path()){
        const DWORD attrA01=GetFileAttributesW(partA01.c_str());
        if(attrA01==INVALID_FILE_ATTRIBUTES||!(attrA01&FILE_ATTRIBUTE_DIRECTORY)||
           (attrA01&FILE_ATTRIBUTE_REPARSE_POINT))return 2;
    }
    // No imported profile. The only permitted writer is the regular title button.
    for(const auto nameA01:{L"isolated.save",L"isolated.save.tmp",L"isolated.save.legacy",
                            L"controls.txt",L"controls.txt.tmp",L"audio.txt",L"audio.tmp",
                            L"display.txt",L"display.txt.tmp",L"proof"})
        if(GetFileAttributesW((rootA01/nameA01).c_str())!=INVALID_FILE_ATTRIBUTES||
           GetLastError()!=ERROR_FILE_NOT_FOUND)return 2;
    const auto proofA01=rootA01/L"proof";
    if(!fsA01::create_directory(proofA01))return 2;
    g.savePath=rootA01/L"isolated.save";
    refreshContinueCard();
    v80InspectCamera=true; // Existing read-only camera instrumentation.
    const auto diskA01=std::make_unique<Save>();
    std::ofstream rowsA01(proofA01/L"frames.csv"),eventsA01(proofA01/L"events.csv");
    for(auto* logA01:{&rowsA01,&eventsA01}){
        logA01->exceptions(std::ios::badbit|std::ios::failbit);
        *logA01<<std::setprecision(12);
    }
    rowsA01<<"frame,action,wall_ms,dt,screen,opening,film_s,play_s,time,chapter,deck,voice,dialog,page,pages,"
             "guide,drill,step,look,move,pulse,reply,enters,x,y,z,yaw,pitch,hp,shield,crew,dead,blade,contacts,guard,dash,"
             "pulse_cd,serial,revision,failed,preview,held,pressed,blocked,after_edges,after_held,pad,confirm,repeat,"
             "cues,mask,camera,ex,ey,ez,ax,ay,az,px,py,pz,fov,reset,center,left,right,focus,buttons,title_hex,option_hex\n";
    eventsA01<<"event,frame,time,play_s,film_s,voice,stage,revision,shot\n";
    constexpr float dtA01=1.f/30.f;
    const auto startA01=std::chrono::steady_clock::now();
    const UINT forwardA01=bindings.key(Control::Forward),pulseA01=bindings.key(Control::Pulse);
    unsigned frameA01=0,entersA01=0;
    const auto requireA01=[&](bool okA01,const char* reasonA01){
        if(okA01)return;
        rowsA01.flush();eventsA01.flush();
        std::ofstream(proofA01/L"failure.txt")<<reasonA01<<" frame="<<frameA01<<" voice="<<flVoicePage
            <<" cinema="<<int(cinema)<<" time="<<g.time<<" revision="<<g.saveRevision<<'\n';
        r.snapshot((proofA01/L"failure.png").c_str());
        throw std::runtime_error(reasonA01);
    };
    const auto markA01=[&](const std::string& nameA01){
        const auto shotA01=nameA01+".png";
        eventsA01<<nameA01<<','<<frameA01<<','<<g.time<<','<<g.s.playSeconds<<','<<cineTime<<','
                 <<flVoicePage<<','<<(flActive?wakeStage():-1)<<','<<g.saveRevision<<','<<shotA01<<'\n';
        eventsA01.flush();rowsA01.flush();r.snapshot((proofA01/shotA01).c_str());
    };
    const auto keysA01=[](const auto& statesA01){
        std::string codesA01;
        for(size_t kA01=0;kA01<statesA01.size();++kA01)
            if(statesA01[kA01])codesA01+=std::to_string(kA01)+"|";
        return codesA01;
    };
    const auto hexA01=[](std::wstring_view valueA01){
        std::ostringstream streamA01;
        streamA01<<std::hex<<std::setfill('0');
        for(const wchar_t unitA01:valueA01)streamA01<<std::setw(4)<<unsigned(unitA01);
        return streamA01.str();
    };
    const auto tickA01=[&](const char* actionA01,bool repeatA01=false){
        if(repeatA01)key(VK_RETURN,true,true);
        const auto downA01=keysA01(held),pressedA01=keysA01(edge),blockedA01=keysA01(blockedControlKeys);
        const bool wasGuideA01=flActive,confirmEdgeA01=edge[VK_RETURN];
        frame(dtA01);++frameA01;
        const auto msA01=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-startA01).count();
        if(flActive&&!wasGuideA01)++entersA01;
        const bool cameraA01=screen==Screen::Play&&cinema==Cutscene::None;
        rowsA01<<frameA01<<','<<actionA01<<','<<msA01<<','<<dtA01<<','<<int(screen)<<','<<(cinema==Cutscene::Opening)
            <<','<<cineTime<<','<<g.s.playSeconds<<','<<g.time<<','<<g.s.chapter<<','<<int(g.s.shipDeck)
            <<','<<flVoicePage<<','<<!g.talk.title.empty()<<','<<talkPage<<','<<talkPages<<','<<flActive<<','<<flDrill
            <<','<<(flActive?wakeStage():-1)<<','<<flLook<<','<<flMove<<','<<flEcho<<','<<flReply<<','<<entersA01
            <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<g.pitch<<','<<g.s.hp<<','<<g.s.shield
            <<','<<g.s.crew<<','<<g.s.dead<<','<<g.blade.phase<<','<<g.bladeContacts<<','<<g.guard<<','<<g.dash
            <<','<<g.pulseDelay<<','<<g.combatSerial<<','<<g.saveRevision<<','<<g.saveFailed<<','<<g.preview
            <<','<<downA01<<','<<pressedA01<<','<<blockedA01<<','<<keysA01(edge)<<','<<keysA01(held)
            <<','<<pad.buttons<<','<<held[VK_RETURN]<<','<<repeatA01<<','<<flSfxCount<<','<<flSfxMask<<','<<cameraA01;
        if(cameraA01){
            rowsA01<<','<<eye.x<<','<<eye.y<<','<<eye.z<<','<<v80Aim.x<<','<<v80Aim.y<<','<<v80Aim.z
                <<','<<v80Pivot.x<<','<<v80Pivot.y<<','<<v80Pivot.z<<','<<v80Fov<<','<<v80CameraReset
                <<','<<v80CenterClear<<','<<v80LeftClear<<','<<v80RightClear;
        }else for(int iA01=0;iA01<14;++iA01)rowsA01<<',';
        rowsA01<<','<<padIndex<<','<<buttons.size()<<','<<hexA01(g.talk.title)<<','<<hexA01(g.talk.first)<<'\n';
        if(frameA01%30u==0u)rowsA01.flush();
        requireA01(frameA01<650u&&!g.preview&&!g.saveFailed&&!pad.buttons&&!preferPad&&keysA01(edge).empty()&&
            (!repeatA01||!confirmEdgeA01),"Input leak or frame limit");
        if(frameA01>1u)requireA01(screen==Screen::Play&&g.s.chapter==1&&g.s.shipDeck==ShipDeck::Lower&&
            !g.s.crew&&g.saveRevision==1u&&!g.blade.phase&&!g.bladeContacts&&!g.combatSerial&&
            g.guard<=0.f&&g.dash<=0.f&&!flDrill&&entersA01<=1u,"Unexpected action, chapter or repeated lesson");
        if(cameraA01)requireA01(v80Fov>0.f&&std::isfinite(v80Fov)&&std::isfinite(length(eye-v80Aim))&&
            length(eye-v80Aim)>.09f,"Missing follow camera");
    };
    const auto checkpointA01=[&](const char* fileA01){
        requireA01(g.hasSave&&fsA01::is_regular_file(g.savePath)&&fsA01::hard_link_count(g.savePath)==1&&
            !(GetFileAttributesW(g.savePath.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)&&g.read(*diskA01)&&
            diskA01->chapter==1&&diskA01->shipDeck==ShipDeck::Lower&&!diskA01->crew&&!diskA01->order&&!diskA01->reactor,
            "Invalid initial campaign checkpoint");
        fsA01::copy_file(g.savePath,proofA01/fileA01);
    };
    tickA01("title");
    requireA01(screen==Screen::Title&&!buttons.empty()&&!g.hasSave&&!g.saveRevision,"Expected fresh title");
    markA01("title");
    key(VK_RETURN,true);tickA01("new");
    requireA01(cinema==Cutscene::Opening&&duration()==12.f&&cineTime==0.f&&flVoicePage==1&&
        !wakeRunning()&&!g.talk.title.empty(),"Original opening not reached by default action");
    checkpointA01("new.save");markA01("new");
    const V spawnA01=g.s.at;
    const float worldA01=g.time,headingA01=g.yaw;
    // Full: hold the title confirm without a second press. Skip: release, then
    // deliver an independent press before the original door cue at 4.55 s.
    if(skipA01)key(VK_RETURN,false);
    unsigned ticksA01=0;
    while(cinema==Cutscene::Opening&&ticksA01<370u){
        const bool skipNowA01=skipA01&&ticksA01==30u;
        if(skipNowA01)key(VK_RETURN,true);
        tickA01(skipNowA01?"skip":"film",!skipA01);
        ++ticksA01;
        requireA01(g.time==worldA01&&length(g.s.at-spawnA01)<.0001f&&!wakeRunning()&&flVoicePage==1,
                   "World or guidance advanced before handoff");
        if(ticksA01==15u)markA01("original");
        if(!skipA01&&ticksA01==355u)markA01("final-shot");
        if(skipNowA01)requireA01(cinema==Cutscene::None,"Skip key did not return immediately");
    }
    const unsigned releaseA01=skipA01?0u:1u;
    requireA01(cinema==Cutscene::None&&
        (skipA01?ticksA01==31u&&cineTime<SoundDeck::ReleaseTime:cineTime>=12.f&&cineTime<=12.f+dtA01+.001f)&&
        flSfxCount==releaseA01&&flSfxMask==releaseA01&&g.talk.first==L"听听腕带里的声音"&&
        talkPage==0&&held[VK_RETURN]&&v80CameraReset,"Opening length, cue or initial action incorrect");
    markA01("handoff");
    for(int settleA01=0;settleA01<3;++settleA01){
        tickA01("repeat",true);
        requireA01(flVoicePage==1&&!wakeRunning()&&g.time==worldA01&&g.talk.first==L"听听腕带里的声音",
                   "Repeated confirm bypassed first choice");
    }
    key(VK_RETURN,false);tickA01("released");markA01("ready");
    for(int pageA01=1;pageA01<=6;++pageA01){
        requireA01(flVoicePage==pageA01&&!g.talk.title.empty()&&!wakeRunning()&&talkPage==0&&
                   talkPages==1&&g.time==worldA01,"Missing wristband page");
        key(VK_RETURN,true);tickA01("confirm");
        if(pageA01<6){
            requireA01(flVoicePage==pageA01+1&&!g.talk.title.empty(),"First available confirm did not act exactly once");
            markA01("voice-"+std::to_string(pageA01+1));
            tickA01("repeat",true);key(VK_RETURN,false);tickA01("released");
        }
    }
    requireA01(flActive&&entersA01==1u&&!flVoicePage&&wakeStage()==0&&g.talk.title.empty()&&
               flSfxCount==releaseA01+3u&&flSfxMask==(14u|releaseA01)&&g.time==worldA01&&
               length(g.s.at-spawnA01)<.0001f&&g.yaw==headingA01,"Lesson entry changed the world or duplicated a cue");
    markA01("guided");
    const UINT turnA01=flBearingToLin()<0.f?VK_LEFT:VK_RIGHT;
    key(turnA01,true);tickA01("turn-first",true);
    requireA01(g.time>worldA01&&std::abs(wrap(g.yaw-headingA01))>.01f&&!flMove&&!flEcho&&
               flActive&&g.talk.title.empty(),"First world update ignored the new turn or leaked confirm");
    markA01("turn-first");
    key(VK_RETURN,false);
    for(int iA01=0;iA01<35&&!flLook;++iA01)tickA01("turn");
    key(turnA01,false);
    requireA01(flLook&&wakeStage()==1,"Look lesson failed");
    markA01("walk-enabled");
    key(forwardA01,true);tickA01("walk-first");
    requireA01(horizontal(g.s.at,spawnA01)>.001f,"First walking frame did not move");
    markA01("walk-first");
    for(int iA01=0;iA01<35&&!flMove;++iA01)tickA01("walk");
    key(forwardA01,false);
    requireA01(flMove&&wakeStage()==2&&!flEcho&&g.pulseDelay<=0.f,"Unexpected pulse before input");
    markA01("pulse-enabled");
    key(pulseA01,true);tickA01("pulse-first");key(pulseA01,false);
    requireA01(flEcho&&!flReply&&wakeStage()==3&&g.pulseDelay>0.f&&g.talk.title.empty(),"Private pulse missing");
    markA01("pulse-first");
    for(int iA01=0;iA01<45&&!flReply;++iA01)tickA01("wait");
    requireA01(flReply&&g.time-flLinkAt>=.82f&&g.talk.first==L"去见林照夜","Missing private reply");
    markA01("reply");
    key(VK_RETURN,true);tickA01("accept-reply");key(VK_RETURN,false);
    const V afterReplyA01=g.s.at;
    key(forwardA01,true);tickA01("resume-first");key(forwardA01,false);
    requireA01(horizontal(g.s.at,afterReplyA01)>.001f&&g.talk.title.empty()&&flReply&&flActive&&
               !flVoicePage&&entersA01==1u,"Follow-up movement blocked or tutorial restarted");
    markA01("resume-first");
    for(int iA01=0;iA01<8;++iA01)tickA01("idle");
    requireA01(flReply&&flActive&&flEcho&&flLook&&flMove&&wakeStage()==3&&g.talk.title.empty()&&
               keysA01(held).empty()&&keysA01(blockedControlKeys).empty(),"Residual input or repeated reply");
    checkpointA01("after.save");markA01("done");
    return 0;
}
