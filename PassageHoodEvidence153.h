// Offscreen evidence from normal lower-deck input. No actor/scene/camera overrides.
void verifyPassageHoodRoute153(const std::filesystem::path& dir153,bool accompanied153){
    if(win||interactive||pollController||g.preview||g.savePath!=dir153/L"isolated.save")
        throw std::runtime_error("Expected an isolated lower-deck session");
    const auto proof153=dir153/L"proof";
    const auto bytes153=[&](){
        const auto len153=std::filesystem::file_size(g.savePath);
        if(len153<32||len153>1048576)throw std::runtime_error("Expected the real ship checkpoint");
        std::string data153(static_cast<size_t>(len153),'\0');
        std::ifstream in153(g.savePath,std::ios::binary);
        if(!in153.read(data153.data(),static_cast<std::streamsize>(data153.size())))throw std::runtime_error("Checkpoint unreadable");
        return data153;
    };
    const auto before153=bytes153();
    const auto revision153=g.saveRevision;
    const auto crew153=g.s.crew;
    std::ofstream events153(proof153/L"passage-real-input.csv");
    events153.exceptions(std::ios::failbit|std::ios::badbit);events153.precision(10);
    events153<<"stage,steps,pid,x,y,z,yaw,pitch,crew,first_watch,grounded,prompt,opened,angle,revision,input\n";
    const UINT forward153=bindings.key(Control::Forward),back153=bindings.key(Control::Back),
        left153=bindings.key(Control::Left),right153=bindings.key(Control::Right),
        e153=bindings.key(Control::Interact),dodge153=bindings.key(Control::Dodge);
    unsigned n153=0;
    const auto step153=[&](){frame(1.f/30.f);++n153;};
    const auto release153=[&](){
        for(UINT key153:{forward153,back153,left153,right153,e153,dodge153,UINT(VK_LEFT),UINT(VK_RIGHT)})key(key153,false);
    };
    const auto pause153=[&](unsigned frames153){release153();for(unsigned f153=0;f153<frames153;++f153)step153();};
    const auto saveFrame153=[&](const char* tag153,const char* input153){
        events153<<tag153<<','<<n153<<','<<GetCurrentProcessId()<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z
            <<','<<g.yaw<<','<<g.pitch<<','<<g.s.crew<<','<<g.firstWatch<<','<<g.grounded<<','
            <<(g.target&&g.target->kind==Kind::PassageHood)<<','<<g.passageHood.open<<','<<g.passageHood.angle<<','
            <<g.saveRevision<<','<<input153<<'\n';
        events153.flush();r.snapshot((proof153/(std::string("hood-")+tag153+".png")).c_str());
    };
    const auto require153=[&](bool ok153,const char* why153){
        if(ok153)return;release153();
        std::ofstream(proof153/L"passage-failure.txt")<<why153<<" at step "<<n153<<'\n';
        saveFrame153("failure","observed");throw std::runtime_error(why153);
    };
    const auto live153=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
        g.s.chapter==1&&g.s.shipDeck==ShipDeck::Lower&&g.s.hp>0.f&&!g.s.reactor&&!g.preview&&!g.saveFailed;};
    const auto walk153=[&](V goal153){
        for(unsigned k153=0;k153<540&&horizontal(g.s.at,goal153)>.17f;++k153){
            const V delta153=goal153-g.s.at;
            const float angle153=std::atan2(delta153.x,delta153.z)-g.yaw;
            const float sx153=std::sin(angle153),sz153=std::cos(angle153);
            key(forward153,sz153>.38268f);key(back153,sz153<-.38268f);
            key(left153,sx153<-.38268f);key(right153,sx153>.38268f);
            step153();require153(live153(),"Ordinary movement interrupted");
        }
        pause153(2);
        require153(live153()&&g.grounded&&horizontal(g.s.at,goal153)<.30f,"Could not walk to the true inspection side");
    };
    const auto face153=[&](V point153){
        for(unsigned turn153=0;turn153<110;++turn153){
            const float diff153=wrap(std::atan2(point153.x-g.s.at.x,point153.z-g.s.at.z)-g.yaw);
            if(std::abs(diff153)<.13f)break;
            key(VK_LEFT,diff153<0.f);key(VK_RIGHT,diff153>0.f);step153();
            require153(live153(),"Look interrupted");
        }
        pause153(2);
    };
    require153(live153()&&((crew153&1)!=0)==accompanied153&&g.firstWatch==accompanied153,
               "Expected true solo or actual guided follower");
    saveFrame153("01-actual-start","normal-state");
    const V stand153{PassageHood::standX,0.f,PassageHood::standZ};
    walk153({6.39f,0.f,-13.01f});walk153({6.39f,0.f,-10.20f});walk153({6.39f,0.f,-8.14f});walk153(stand153);
    for(unsigned quiet153=0;quiet153<120&&(!g.target||g.target->kind!=Kind::PassageHood);++quiet153){
        step153();require153(live153(),"Ordinary nearby threat interrupted inspection approach");
    }
    require153(g.target&&g.target->kind==Kind::PassageHood&&!g.passageHood.open,"Original walk did not offer the optional inspection");
    saveFrame153("02-closed-default","ordinary-walk");
    // Move a little past the handle without acknowledging it; no trigger or forced camera.
    walk153({6.21f,0.f,-5.38f});
    require153(!g.passageHood.open&&g.passageHood.angle==0.f,"Walking past was not optional");
    saveFrame153("03-pass-without-operating","ordinary-walk");
    walk153(stand153);
    face153({5.77f,0.f,-3.92f});
    require153(g.target&&g.target->kind==Kind::PassageHood,"Original input did not reach the inspect prompt");
    key(e153,true);key(dodge153,true);step153();release153();
    require153(!g.passageHood.open&&g.passageHood.angle==0.f,"E plus dodge improperly activated optional inspection");
    saveFrame153("04-prioritize-dodge","E+dodge");
    pause153(18);
    walk153(stand153);
    face153({5.77f,0.f,-3.92f});
    require153(g.target&&g.target->kind==Kind::PassageHood&&g.firstWatch==accompanied153,"Legitimate post-dodge E missing");
    saveFrame153("05-closed-read","normal-view");
    key(e153,true);step153();key(e153,false);pause153(19);
    require153(live153()&&g.passageHood.open&&g.passageHood.angle>=.99f&&g.s.crew==crew153&&
               g.saveRevision==revision153&&bytes153()==before153,"A real E did not open or altered the saved checkpoint");
    saveFrame153("06-open","ordinary-E");
    // Observe toward the wider power-room entrance using normal look; no programmed camera pose.
    face153({5.77f,0.f,-3.92f});
    saveFrame153("07-look-toward-power","ordinary-look-keys");
    walk153({6.38f,0.f,-3.70f});pause153(14);
    require153(live153()&&g.s.at.z>ShipServicePassage.fore&&!g.passageHood.open&&g.passageHood.angle<=.001f&&
               g.s.crew==crew153&&g.saveRevision==revision153&&bytes153()==before153,
               "Leaving failed to restore or changed the ordinary path/save");
    saveFrame153("08-leave-and-restore","ordinary-walk");
    std::ofstream(proof153/L"passage-completed.txt")<<"actual_original_lane=1\nphysical_e=1\ncombat_input_priority=1\nleave_restore=1\nunchanged_save=1\n";
}
void verifyPassageHoodSolo153(const std::filesystem::path& dir153){
    if(win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected fresh no-window session");
    g.savePath=dir153/L"isolated.save";
    if(!std::filesystem::create_directory(dir153/L"proof"))throw std::runtime_error("Existing proof folder");
    refreshContinueCard();frame(1.f/30.f);
    Save source153{};
    if(!g.hasSave||!g.read(source153)||source153.chapter!=1||source153.crew||source153.reactor||
       horizontal(source153.at,V{0.f,0.f,-24.f})>.04f)throw std::runtime_error("Expected true unaccompanied departure checkpoint");
    r.snapshot((dir153/L"proof"/L"hood-title.png").c_str());
    key(VK_RETURN,true);frame(1.f/30.f);key(VK_RETURN,false);frame(1.f/30.f);
    if(horizontal(source153.at,g.s.at)>.04f)throw std::runtime_error("Real Continue did not restore the actual location");
    verifyPassageHoodRoute153(dir153,false);
}
