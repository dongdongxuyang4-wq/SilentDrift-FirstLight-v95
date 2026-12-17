// Test evidence entry points. Included inside Desktop and never called by ordinary play.
void verifyGardenPlay139(const std::filesystem::path& root){
    if(win||interactive||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected a fresh no-window garden review desktop");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Garden proof already exists");
    const auto source=root/L"isolated.save";
    const auto readRaw=[&](){
        const auto bytes=std::filesystem::file_size(source);
        if(bytes<32||bytes>1024u*1024u)throw std::runtime_error("Unexpected game save size");
        std::string raw(static_cast<size_t>(bytes),'\0');
        std::ifstream file(source,std::ios::binary);
        if(!file.read(raw.data(),static_cast<std::streamsize>(raw.size())))throw std::runtime_error("Could not read the isolated save");
        return raw;
    };
    const auto original=readRaw();
    g.savePath=source;refreshContinueCard();
    constexpr float dt=1.f/30.f;
    std::ofstream events(proof/L"garden-real-input.csv");
    events.exceptions(std::ios::failbit|std::ios::badbit);
    events.precision(10);
    events<<"stage,frame,pid,chapter,x,y,z,yaw,pitch,eye_x,eye_y,eye_z,grounded,phase,flow,revision,dawn_archive,dawn_choice,crew,dialog,target_kind,target_index,disk_matches,input\n";
    unsigned n=0;
    const auto step=[&](){frame(dt);++n;};
    const auto tap=[&](UINT k){key(k,true);step();key(k,false);};
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back),
        l=bindings.key(Control::Left),rgt=bindings.key(Control::Right),e=bindings.key(Control::Interact);
    const auto release=[&](){for(UINT k:{f,b,l,rgt,UINT(VK_LEFT),UINT(VK_RIGHT)})key(k,false);};
    const auto stop=[&](){release();for(int i=0;i<9;++i)step();};
    using Phase=DawnGarden138::Phase;
    const auto record=[&](const char* name,const char* input){
        events<<name<<','<<n<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z
              <<','<<g.yaw<<','<<g.pitch<<','<<eye.x<<','<<eye.y<<','<<eye.z<<','<<g.grounded
              <<','<<int(g.dawnGarden138.phase)<<','<<g.dawnGardenFlow138()<<','<<g.saveRevision<<','<<g.s.dawnArchive
              <<','<<g.s.dawnChoice<<','<<g.s.crew<<','<<!g.talk.title.empty()<<','
              <<(g.target?int(g.target->kind):-1)<<','<<(g.target?g.target->index:-1)<<','<<(readRaw()==original)<<','<<input<<'\n';
        events.flush();
        this->r.snapshot((proof/(std::string(name)+".png")).c_str());
    };
    const auto require=[&](bool okay,const char* error){
        if(okay)return;
        release();
        std::ofstream(proof/L"failure.txt")<<error<<" at step "<<n<<'\n';
        record("failure","observed");
        throw std::runtime_error(error);
    };
    const auto live=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.hp>0.f&&g.s.chapter==3;};
    const auto walk=[&](V goal){
        for(unsigned i=0;i<450&&horizontal(goal,g.s.at)>.23f;++i){
            const V d=goal-g.s.at;
            const float a=std::atan2(d.x,d.z)-g.yaw;
            const float x=std::sin(a),z=std::cos(a);
            key(f,z>.38268f);key(b,z<-.38268f);
            key(l,x<-.38268f);key(rgt,x>.38268f);
            step();require(live(),"Normal movement was interrupted");
        }
        stop();
        require(live()&&g.grounded&&horizontal(goal,g.s.at)<.36f,"Could not reach requested physical point by ordinary input");
    };
    const auto face=[&](V goal){
        for(unsigned i=0;i<100;++i){
            const float a=wrap(std::atan2(goal.x-g.s.at.x,goal.z-g.s.at.z)-g.yaw);
            if(std::abs(a)<.095f)break;
            key(VK_LEFT,a<0);key(VK_RIGHT,a>0);step();
            require(live(),"View turned outside normal gameplay");
        }
        stop();
    };
    const Stop& board=dawnStops()[8];
    const Stop& valve=dawnGardenStops138()[0];
    const Stop& bed=dawnGardenStops138()[1];
    const V readPoint{board.x,0,board.z-.40f};
    const V bedPoint{bed.x,0,bed.z};
    const V oldSide{-19.3461f,0,73.42065f};
    const V grip=DawnGardenArt138::serviceFoot;
    const auto open=[&](const char* stage){
        require(g.target==&board,"Original flowerbed reading marker missing");
        tap(e);
        require(g.talk.title==board.title&&!g.talk.second.empty(),"Normal E did not show the original note and optional water choice");
        record(stage,"E");
        for(unsigned page=0;talkPage+1<talkPages&&page<8;++page){tap(VK_NEXT);step();}
        require(talkPage+1==talkPages,"Original note paging did not finish normally");
        tap('2');step();
        require(live()&&g.dawnGarden138.phase==Phase::ToValve,"Ordinary second choice did not return live control to the water valve");
    };
    Save seed{};
    step();
    require(g.hasSave&&g.read(seed)&&seed.chapter==3&&(seed.dawn&DawnLinked)&&!seed.dawnFilmPending&&
        horizontal(seed.at,locateReviewGarden139())<20.f,"Existing DawnLinked near-garden mother save expected");
    record("01-title","no-input");
    tap(VK_RETURN);step();
    require(live()&&horizontal(g.s.at,seed.at)<.04f&&g.dawnGarden138.phase==Phase::Idle,"Native title Continue did not restore the genuine mother");
    const unsigned revision=g.saveRevision;
    const auto recordMask=g.s.dawnArchive;
    record("02-continued","Enter");
    walk({-11.75f,0,74.70f});walk({-17.75f,0,71.80f});walk(readPoint);
    open("03-reading-option");
    // Walking away opts out without writing to the original record or swallowing a route input.
    walk({-37.25f,0,69.35f});
    require(g.dawnGarden138.phase==Phase::Idle&&readRaw()==original&&g.saveRevision==revision,"Leaving the optional route did not cancel cleanly");
    record("04-left-optional","WASD");
    walk(readPoint);open("05-reopen");
    walk(oldSide);walk(bedPoint);face(grip);
    tap(e);step();
    require(live()&&g.dawnGarden138.phase==Phase::ToValve&&g.dawnGardenFlow138()==0.f&&
        horizontal(g.s.at,g.locate(bed))<DawnGarden138::reach,"Wrong-order handle unexpectedly advanced or lacked legitimate reach");
    record("06-dry-wrong-order","E-at-missing-water");
    walk({valve.x,0,valve.z-.25f});
    require(g.target==&valve,"Native valve interaction not selected at its physical stop");
    record("07-valve-before","WASD");
    tap(e);step();
    require(live()&&g.dawnGarden138.phase==Phase::ToBed,"Native E did not open the physical valve");
    record("08-valve-open","E");
    walk({-23.60f,0,68.65f});walk({-19.90f,0,69.05f});walk(oldSide);
    require(g.target!=&bed&&g.dawnGarden138.phase==Phase::ToBed,
        "Former side unexpectedly offers the relocated handle");
    record("08a-previous-side-no-lever","ordinary-valid-route");
    walk(bedPoint);face(grip);
    // Check actual interaction eligibility, independently from visual comparability.
    // Full normal eyes and yaw are recorded; never force them or gate Use on an angle.
    require(live()&&g.target==&bed&&g.grounded&&horizontal(g.s.at,g.locate(bed))<=DawnGarden138::reach,
        "Reached the new tray end but ordinary grounded Use was unavailable");
    record("08b-feed-at-closed-divider","ordinary-walk-before-press");
    tap(e);step();
    require(live()&&g.dawnGarden138.phase==Phase::Watering,"Native E did not start the water response");
    record("09-handle-pressed","E");
    for(unsigned i=0;i<23;++i)step();
    require(g.dawnGardenFlow138()>.34f&&g.dawnGardenFlow138()<1.f,"Intermediate flow not visible in normal timeline");
    record("10-flow-mid","wait-under-normal-play");
    for(unsigned i=0;i<30;++i)step();
    require(live()&&g.dawnGarden138.phase==Phase::Watered&&g.dawnGardenFlow138()==1.f&&
        g.grounded&&g.saveRevision==revision&&g.s.dawnArchive==recordMask&&
        g.s.dawnChoice==seed.dawnChoice&&readRaw()==original,"Completed garden, camera, or untouched save did not hold");
    record("11-existing-shoots-wet","normal-wait");
    tap(VK_RIGHT);step();
    record("11b-normal-look-after-watering","ordinary-look-key");
    key(VK_DOWN,true);for(unsigned n151=0;n151<9;++n151)step();key(VK_DOWN,false);
    stop();
    record("11c-normal-down-look-at-roots","ordinary-look-down-key");
    const V at=g.s.at;
    key(b,true);for(unsigned i=0;i<5;++i)step();
    stop();
    require(live()&&horizontal(at,g.s.at)>.14f&&g.saveRevision==revision&&readRaw()==original,
            "Ordinary movement did not resume or write occurred");
    record("12-normal-control","WASD");
}
V locateReviewGarden139()const{return {DawnGarden138::boardX,0,DawnGarden138::boardZ};}

void verifySaltGlassPlay139(const std::filesystem::path& root){
    if(win||interactive||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected an empty no-window salt-glass review desktop");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Salt-glass proof already exists");
    const auto source=root/L"isolated.save";
    const auto raw=[&](){
        const auto bytes=std::filesystem::file_size(source);
        if(bytes<32||bytes>1024u*1024u)throw std::runtime_error("Invalid isolated salt-glass save size");
        std::string data(static_cast<size_t>(bytes),'\0');
        std::ifstream stream(source,std::ios::binary);
        if(!stream.read(data.data(),static_cast<std::streamsize>(data.size())))throw std::runtime_error("Unable to read isolated salt-glass save");
        return data;
    };
    const auto original=raw();
    g.savePath=source;refreshContinueCard();
    const Stop& site=shoreStops()[2];
    const auto wellAnchor=g.locate(site);
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back),l=bindings.key(Control::Left),
        rgt=bindings.key(Control::Right),e=bindings.key(Control::Interact);
    using Visit=Game::GlassBreathVisit;
    unsigned n=0;
    std::ofstream proofline(proof/L"salt-glass-actual.csv");
    proofline.exceptions(std::ios::failbit|std::ios::badbit);
    proofline.precision(10);
    proofline<<"stage,frame,pid,chapter,x,y,z,yaw,grounded,beat,hold,first_at,answer_at,echo,choice,revision,dialog,disk_matches,input\n";
    const auto step=[&](){frame(1.f/30.f);++n;};
    const auto tap=[&](UINT keycode){key(keycode,true);step();key(keycode,false);};
    const auto release=[&](){for(UINT k:{f,b,l,rgt})key(k,false);};
    const auto finish=[&](unsigned frames){release();for(unsigned i=0;i<frames;++i)step();};
    const auto snapshot=[&](const char* name,const char* input){
        const auto& v=g.glassBreath;
        proofline<<name<<','<<n<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z
                 <<','<<g.yaw<<','<<g.grounded<<','<<int(v.beat)<<','<<v.hold<<','<<v.firstAt<<','<<v.answerAt<<','
                 <<g.s.echo<<','<<g.s.ending<<','<<g.saveRevision<<','<<!g.talk.title.empty()<<','<<(raw()==original)<<','<<input<<'\n';
        proofline.flush();this->r.snapshot((proof/(std::string(name)+".png")).c_str());
    };
    const auto require=[&](bool yes,const char* why){
        if(yes)return;
        release();
        std::ofstream(proof/L"failure.txt")<<why<<" frame="<<n<<'\n';
        snapshot("failure","observed");
        throw std::runtime_error(why);
    };
    const auto live=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.chapter==2&&g.s.hp>0.f;};
    const auto walk=[&](V goal){
        for(unsigned i=0;i<650&&horizontal(goal,g.s.at)>.19f;++i){
            const V d=goal-g.s.at;
            const float a=std::atan2(d.x,d.z)-g.yaw;
            const float x=std::sin(a),z=std::cos(a);
            key(f,z>.38268f);key(b,z<-.38268f);key(l,x<-.38268f);key(rgt,x>.38268f);
            step();require(live(),"Salt-glass ordinary walk interrupted");
        }
        finish(2);
        require(live()&&g.grounded&&horizontal(goal,g.s.at)<.33f,"Salt-glass point not reached by normal controls");
    };
    const auto open=[&](){
        require(g.target==&site,"Existing well is not the ordinary E target");
        tap(e);
        require(g.talk.title==site.title&&g.talk.first==L"离开"&&g.talk.second==L"在玻璃上听一回",
                "Existing well did not show the two natural revisit choices");
        for(unsigned p=0;p<8&&talkPage+1<talkPages;++p){tap(VK_NEXT);step();}
        require(talkPage+1==talkPages,"Well dialogue paging did not finish normally");
    };
    Save seed{};
    step();
    require(g.hasSave&&g.read(seed)&&seed.chapter==2&&bit(seed.echo,2)&&horizontal(seed.at,wellAnchor)<27.f,"Expected an authentic nearby collected-well save");
    snapshot("01-title","no-input");
    tap(VK_RETURN);step();
    require(live()&&horizontal(g.s.at,seed.at)<.04f,"Original well-area Continue did not restore the mother");
    const unsigned revision=g.saveRevision;
    snapshot("02-continued","Enter");
    walk(wellAnchor);
    open();snapshot("03-revisit-choice","E");
    tap('1');step();
    require(live()&&g.glassBreath.beat==Visit::Off&&raw()==original&&g.saveRevision==revision,"Decline should preserve control and the original record");
    snapshot("04-declined","1");
    open();tap('2');step();
    require(live()&&g.glassBreath.beat==Visit::First,"Normal second choice did not start voluntary listen");
    snapshot("05-one-notch","2");
    walk(g.glassBreathStation(1));finish(13);
    require(g.glassBreath.beat==Visit::First&&g.glassBreath.hold==0.f,"Wrong-order station pretended to advance");
    snapshot("06-wrong-order","WASD-stand");
    walk(g.glassBreathStation(0));finish(11);
    require(g.glassBreath.beat==Visit::Second&&g.glassBreath.firstAt>=0.f,"First stationary contact did not advance");
    snapshot("07-first-response","WASD-stand");
    walk(g.glassBreathStation(1));finish(11);
    require(g.glassBreath.beat==Visit::Answer&&g.glassBreath.answerAt>g.glassBreath.firstAt&&
        g.s.echo==seed.echo&&g.s.ending==seed.ending&&g.saveRevision==revision&&raw()==original,"Second stationary contact or untouched save not proved");
    snapshot("08-second-response","WASD-stand");
    finish(80);
    require(live()&&g.glassBreath.beat==Visit::Off&&raw()==original&&g.saveRevision==revision,"Response did not finish without a save or control change");
    snapshot("09-ended","normal-wait");
}
