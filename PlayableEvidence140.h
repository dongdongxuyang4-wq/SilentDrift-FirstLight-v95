// One background-only review entry. Neither a gameplay shortcut nor a real display test.
void verifyWindowWalkPlay140(const std::filesystem::path& root){
    if(win||interactive||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected fresh isolated no-window map review desktop");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Window-walk proof already exists");
    const auto source=root/L"isolated.save";
    const auto raw=[&](){
        const auto n=std::filesystem::file_size(source);
        if(n<32||n>1024u*1024u)throw std::runtime_error("Expected ordinary save bytes");
        std::string b(static_cast<size_t>(n),'\0');
        std::ifstream f(source,std::ios::binary);
        if(!f.read(b.data(),static_cast<std::streamsize>(b.size())))throw std::runtime_error("Cannot read isolated save");
        return b;
    };
    const auto before=raw();
    g.savePath=source;refreshContinueCard();
    using Guide=WindowWalk140;
    constexpr float dt=1.f/30.f;
    unsigned n=0;
    std::ofstream evidence(proof/L"window-walk-ordinary.csv");
    evidence.exceptions(std::ios::failbit|std::ios::badbit);
    evidence.precision(10);
    evidence<<"stage,frame,pid,screen,chapter,deck,x,y,z,yaw,grounded,guide,leaf,travel,return_checkpoint,save_revision,original_bytes,manual_mark,input\n";
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back),
        l=bindings.key(Control::Left),right=bindings.key(Control::Right);
    const auto release=[&](){for(UINT k:{f,b,l,right})key(k,false);};
    const auto tick=[&](){frame(dt);++n;};
    const auto tap=[&](UINT k){key(k,true);tick();key(k,false);tick();};
    const auto record=[&](const char* name,const char* input,bool png=true){
        evidence<<name<<','<<n<<','<<GetCurrentProcessId()<<','<<int(screen)<<','<<g.s.chapter
                <<','<<int(g.s.shipDeck)<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw
                <<','<<g.grounded<<','<<int(windowWalkGuide140)<<','<<windowWalkLeaf<<','<<windowWalkTravel140
                <<','<<g.s.lookoutSavedThisVisit<<','<<g.saveRevision<<','<<(raw()==before)<<','<<(waypoint!=nullptr)<<','<<input<<'\n';
        evidence.flush();
        if(png)r.snapshot((proof/(std::string(name)+".png")).c_str());
    };
    const auto require=[&](bool okay,const char* why){
        if(okay)return;
        release();
        std::ofstream(proof/L"failure.txt")<<why<<" at step "<<n<<'\n';
        record("failure","observed");
        throw std::runtime_error(why);
    };
    const auto live=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.chapter==1&&g.s.hp>0.f;};
    const auto mouseButton=[&](float x,float y,float width,float height){
        const auto nearest=std::find_if(buttons.begin(),buttons.end(),[&](const Button& btn){
            return std::abs(btn.x-x)<.10f&&std::abs(btn.y-y)<.10f&&
                std::abs(btn.w-width)<.10f&&std::abs(btn.h-height)<.10f;
        });
        require(nearest!=buttons.end(),"Expected button is absent from the ordinary rendered map");
        position(int(nearest->x+nearest->w*.5f),int(nearest->y+nearest->h*.5f));
        click();tick();tick();
    };
    const auto showFold=[&](){
        tap('M');
        require(screen==Screen::Map&&windowWalkLeaf<0&&!regionChart,"Ordinary local map did not open");
        const float x=(w-ui(890))*.5f,y=(h-ui(562))*.5f;
        mouseButton(x+ui(205),y+ui(24),ui(161),ui(32));
        require(screen==Screen::Map&&windowWalkLeaf==windowWalkOrigin(),"Ordinary folder did not start at real current deck");
    };
    const auto engage=[&](){
        const float x=(w-ui(890))*.5f,y=(h-ui(562))*.5f;
        mouseButton(x+ui(566),y+ui(500),ui(290),ui(36));
        require(live()&&windowWalkLeaf==-1&&windowWalkGuide140==Guide::Foot,
                "Ordinary voluntary start did not release control into the first leg");
    };
    const auto walk=[&](V goal){
        for(unsigned i=0;i<550&&horizontal(goal,g.s.at)>.185f;++i){
            const V d=goal-g.s.at;
            const float angle=std::atan2(d.x,d.z)-g.yaw,x=std::sin(angle),z=std::cos(angle);
            key(f,z>.38268f);key(b,z<-.38268f);key(l,x<-.38268f);key(right,x>.38268f);
            tick();require(live(),"Walk was interrupted outside normal play");
        }
        release();
        for(unsigned i=0;i<4;++i)tick();
        require(live()&&g.grounded&&horizontal(goal,g.s.at)<.32f,"Ordinary inputs did not reach the indicated support");
    };
    Save seed{};
    tick();
    require(g.hasSave&&g.read(seed)&&seed.chapter==1&&seed.shipDeck==ShipDeck::Lower&&
        seed.reactor&&seed.shipWalkedAshore&&!seed.recallAboard&&!seed.lookoutSavedThisVisit&&
        std::abs(seed.at.x)<.23f&&std::abs(seed.at.z-39.9342f)<.11f,
        "Expected the genuine lower-deck shore return checkpoint, before the lookout autosave");
    record("01-title","none");
    tap(VK_RETURN);
    require(live()&&horizontal(g.s.at,seed.at)<.04f&&windowWalkGuide140==Guide::Off&&raw()==before,
        "Ordinary Continue did not restore authentic lower-deck play without starting a guide");
    walk({.01f,0,36.8f});
    require(canReadWindowWalk()&&windowWalkGuide140==Guide::Off,"No truthful lower-deck foldout point after return");
    const auto rev=g.saveRevision;
    const auto* originalPin=waypoint;
    record("02-returned-on-lower","WASD-after-Continue");
    showFold();
    record("03-real-map-fold","M-and-real-click");
    tap(VK_NEXT);
    require(windowWalkLeaf==1&&windowWalkGuide140==Guide::Off,"Merely turning a page advanced real walking");
    tap(VK_PRIOR);
    require(windowWalkLeaf==0&&raw()==before&&g.saveRevision==rev&&waypoint==originalPin,
        "Leaf reading changed existing pin or archive state");
    engage();
    for(unsigned i=0;i<24;++i)tick();
    require(windowWalkGuide140==Guide::Foot&&g.saveRevision==rev&&raw()==before,"Stationary wait faked a leg or wrote progress");
    record("04-real-opt-in","actual-click-wait");
    showFold();
    const float x=(w-ui(890))*.5f,y=(h-ui(562))*.5f;
    mouseButton(x+ui(566),y+ui(500),ui(290),ui(36));
    require(screen==Screen::Map&&windowWalkGuide140==Guide::Off&&g.saveRevision==rev&&raw()==before,
        "Ordinary stop was not optional or changed the save");
    record("05-ordinary-cancel","actual-stop-click");
    engage();
    walk({.14f,0,27.f});
    walk({.53f,0,21.7f});
    walk({.57f,0,-1.3f});
    walk({.14f,0,-4.4f});
    walk({.14f,0,ShipRamp.aft-.64f});
    const auto foot=windowWalkPoint140(Guide::Foot);
    walk(foot.at);
    require(windowWalkGuide140==Guide::Ramp&&g.s.shipDeck==ShipDeck::Lower&&g.grounded&&
        g.saveRevision==rev&&raw()==before,"Physical foot or unchanged lower-deck save not proven");
    record("06-foot-contact","WASD");
    walk(windowWalkPoint140(Guide::Ramp).at);
    require(windowWalkGuide140==Guide::Landing&&g.s.shipDeck==ShipDeck::Ramp&&
        g.saveRevision==rev&&raw()==before,"Physical middle slope or unchanged slope save not proven");
    record("07-ramp-contact","WASD");
    walk(windowWalkPoint140(Guide::Landing).at);
    require(windowWalkGuide140==Guide::Glass&&g.s.shipDeck==ShipDeck::Lookout&&g.grounded,
        "Physical landing did not resume the final window leg");
    record("08-upper-landing","WASD");
    walk(windowWalkPoint140(Guide::Glass).at);
    Save after{};
    const bool ordinaryCheckpoint=g.saveRevision==rev+1&&g.s.lookoutSavedThisVisit&&g.read(after)&&
        after.lookoutSavedThisVisit&&after.shipDeck==ShipDeck::Lookout&&after.reactor==seed.reactor&&
        after.shipWalkedAshore&&after.order==seed.order&&after.crew==seed.crew&&after.side==seed.side;
    require(windowWalkGuide140==Guide::Finished&&g.s.shipDeck==ShipDeck::Lookout&&g.grounded&&
        std::hypot(g.s.at.x-Survey116::x,g.s.at.z-Survey116::z)<=2.12f&&waypoint==originalPin&&
        ((g.saveRevision==rev&&raw()==before)||ordinaryCheckpoint),
        "Final physical window arrival, unchanged pin, or ordinary checkpoint boundary failed");
    record("09-arrived-window","WASD");
    const auto finalRevision=g.saveRevision;
    const auto finalBytes=raw();
    const V windowAt=g.s.at;
    walk({windowAt.x+.48f,windowAt.y,windowAt.z+.43f});
    require(live()&&horizontal(g.s.at,windowAt)>.22f&&g.saveRevision==finalRevision&&raw()==finalBytes&&waypoint==originalPin,
        "Free walk after guide was lost or the guide wrote progress");
    record("10-ordinary-free-movement","WASD");
}
