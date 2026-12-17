// Exact isolated original save. Calls ordinary input, never writes quest/crew bits.
void verifyWallPoem147(const std::filesystem::path& root){
    if(win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected a separate offscreen wall poem case");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Existing wall poem evidence");
    const auto file=root/L"isolated.save";
    const auto bytes=[&](){
        const auto count=std::filesystem::file_size(file);
        if(count<32||count>1024u*1024u)throw std::runtime_error("Invalid wall poem copy length");
        std::string raw(size_t(count),'\0');
        std::ifstream in(file,std::ios::binary);
        if(!in.read(raw.data(),static_cast<std::streamsize>(raw.size())))throw std::runtime_error("Could not read the isolated copy");
        return raw;
    };
    const auto original=bytes();
    g.savePath=file;refreshContinueCard();
    std::ofstream pathLog(proof/L"wall-poem.csv");
    pathLog.exceptions(std::ios::failbit|std::ios::badbit);
    pathLog<<"event,game_frame,pid,chapter,deck,x,y,z,yaw,lid,crew,revision,original_save,has_normal_target,native_physical_mode\\n";
    unsigned counter=0;
    const auto tick=[&](){frame(1.f/30.f);++counter;};
    const auto tap=[&](UINT press){key(press,true);tick();key(press,false);tick();};
    const auto normal=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.s.chapter==1&&
        g.s.shipDeck==ShipDeck::Lower&&!g.preview&&g.s.hp>0.f&&g.talk.title.empty();};
    const auto shot=[&](const char* label){
        pathLog<<label<<','<<counter<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<int(g.s.shipDeck)
            <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<g.wallPoem147.progress
            <<','<<g.s.crew<<','<<g.saveRevision<<','<<(bytes()==original)<<','<<(g.target&&g.target->kind==Kind::Crew)
            <<",0\\n";
        pathLog.flush();r.snapshot((proof/(std::string(label)+".png")).c_str());
    };
    const UINT go=bindings.key(Control::Forward),back=bindings.key(Control::Back),
        sideLeft=bindings.key(Control::Left),sideRight=bindings.key(Control::Right),use=bindings.key(Control::Interact);
    const auto release=[&](){for(const UINT code:{go,back,sideLeft,sideRight})key(code,false);};
    const auto need=[&](bool okay,const char* why){
        if(okay)return;
        release();std::ofstream(proof/L"failure.txt")<<why<<" frame="<<counter<<'\n';
        shot("failure");throw std::runtime_error(why);
    };
    const auto walk=[&](float x,float z){
        const V goal{x,0,z};
        for(unsigned n=0;n<230u&&horizontal(goal,g.s.at)>.205f;++n){
            const V d=goal-g.s.at;
            const float turn=wrap(std::atan2(d.x,d.z)-g.yaw);
            key(go,std::cos(turn)>.38268f);key(back,std::cos(turn)<-.38268f);
            key(sideRight,std::sin(turn)>.38268f);key(sideLeft,std::sin(turn)<-.38268f);
            tick();need(normal(),"Ordinary walking was interrupted");
        }
        release();for(unsigned n=0;n<5;++n)tick();
        need(normal()&&g.grounded&&horizontal(goal,g.s.at)<.29f,"The original lower-deck path did not reach a dry footing");
    };
    Save seed{};
    tick();
    need(g.hasSave&&g.read(seed)&&seed.chapter==1&&seed.shipDeck==ShipDeck::Lower&&seed.dead==28&&seed.crew==1&&
        horizontal(seed.at,{1.13086f,0,-.701414f})<.06f,"Expected the actual post-guard route save without the poet");
    tap(VK_RETURN);
    need(normal()&&bytes()==original&&g.s.crew==seed.crew&&horizontal(g.s.at,seed.at)<.07f,
        "Normal Continue did not restore the post-guard waypoint");
    const auto revision=g.saveRevision;
    walk(4.02f,-.78f);walk(7.72f,-1.17f);walk(9.61f,WallPoem147::z);
    need(g.target==&g.wallPoemStop147()&&g.wallPoem147.progress==0.f,"Ordinary wall interaction is not visible");
    shot("01-original-view-latch");
    tap(use);
    for(unsigned i=0;i<9u;++i)tick();
    need(normal()&&g.wallPoem147.progress>.16f&&g.wallPoem147.progress<1.f&&bytes()==original,
         "Opening did not physically start a visible cover movement");
    shot("02-cover-moving");
    for(unsigned i=0;i<16u;++i)tick();
    need(normal()&&g.wallPoem147.progress==1.f&&g.wallPoem147.responding()&&g.saveRevision==revision&&bytes()==original,
         "The cover did not become fully open in normal play");
    shot("03-open-original-view");
    // Compare absolute natural vantage if the normal pose is ambiguous; no camera override.
    tap(VK_RIGHT);
    shot("04-open-normal-look-input");
    walk(8.46f,-1.17f);
    for(unsigned i=0;i<22u;++i)tick();
    need(normal()&&g.wallPoem147.progress==0.f&&bytes()==original,
        "Walking away did not freely close the cover");
    shot("05-left-closed");
    walk(9.61f,WallPoem147::z);
    tap(use);
    for(unsigned i=0;i<22u;++i)tick();
    need(normal()&&g.wallPoem147.progress==1.f&&bytes()==original,
        "Ordinary repeat did not reopen the same cover");
    shot("06-before-recruit-repeat");
    walk(6.24f,-1.46f);
    need(g.target==&flightStops()[5]&&g.wallPoem147.progress==0.f,"Original poet's target did not take priority");
    tap(use);
    need(g.talk.title==flightStops()[5].title&&g.talk.first==L"加入队伍"&&g.talk.second.empty()&&
         g.talk.body.find(L"本设备")!=std::wstring::npos&&bytes()==original,
        "Original poet dialogue/recruitment was replaced");
    shot("07-original-recruit");
    for(unsigned i=0;i<8u&&talkPage+1<talkPages;++i)tap(VK_NEXT);
    tap(use);
    need(normal()&&g.s.crew==(seed.crew|(1<<WallPoem147::member))&&g.saveRevision==revision+1u&&bytes()!=original,
        "The only intended save change, old recruitment, did not occur");
    const auto recruited=bytes();
    walk(8.46f,-1.17f);walk(9.61f,WallPoem147::z);
    tap(use);
    for(unsigned i=0;i<22u;++i)tick();
    need(normal()&&g.wallPoem147.progress==1.f&&bytes()==recruited&&g.saveRevision==revision+1u,
        "After recruitment there was no ordinary inspection, or the activity wrote progress");
    shot("08-open-after-legitimate-recruit");
    walk(8.46f,-1.17f);
    for(unsigned i=0;i<22u;++i)tick();
    need(normal()&&g.wallPoem147.progress==0.f&&bytes()==recruited&&g.saveRevision==revision+1u,
        "Post-recruit ordinary exit was obstructed");
    shot("09-free-control");
}
