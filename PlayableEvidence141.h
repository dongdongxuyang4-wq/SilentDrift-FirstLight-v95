// Isolated ordinary-control check. No real audio device, cursor, or desktop moved.
void verifyThirdKnockPlay141(const std::filesystem::path& root){
    if(win||interactive||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected fresh isolated no-window aural scene review");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Third-knock proof already exists");
    const auto source=root/L"isolated.save";
    const auto raw=[&](){
        const auto length141=std::filesystem::file_size(source);
        if(length141<32||length141>1024u*1024u)throw std::runtime_error("Unexpected isolated save length");
        std::string bytes141(static_cast<size_t>(length141),'\0');
        std::ifstream file141(source,std::ios::binary);
        if(!file141.read(bytes141.data(),static_cast<std::streamsize>(bytes141.size())))
            throw std::runtime_error("Could not read authentic isolated save");
        return bytes141;
    };
    const auto original=raw();
    g.savePath=source;refreshContinueCard();
    const auto& station141=flightStops()[2];
    constexpr float dt141=1.f/30.f;
    unsigned frame141=0;
    std::ofstream csv141(proof/L"third-knock-ordinary.csv");
    csv141.exceptions(std::ios::failbit|std::ios::badbit);csv141.precision(10);
    csv141<<"event,frame,pid,time,elapsed,x,y,z,yaw,grounded,active,heard,last_edge,crew,reactor,revision,byte_match,head_m,shoulder_m,grille_m,input\n";
    const UINT front141=bindings.key(Control::Forward),back141=bindings.key(Control::Back),
        left141=bindings.key(Control::Left),right141=bindings.key(Control::Right),interact141=bindings.key(Control::Interact);
    const auto release=[&](){for(UINT k141:{front141,back141,left141,right141,UINT(VK_LEFT),UINT(VK_RIGHT)})key(k141,false);};
    const auto tick=[&](){frame(dt141);++frame141;};
    const auto tap=[&](UINT k141){key(k141,true);tick();key(k141,false);tick();};
    const auto mark=[&](const char* name141,const char* input141,bool png141=true){
        const auto& listening141=g.thirdKnock141;
        const float elapsed141=listening141.live?g.time-listening141.started:-1.f;
        const auto pose141=ThirdKnockStory141::pose(elapsed141);
        csv141<<name141<<','<<frame141<<','<<GetCurrentProcessId()<<','<<g.time<<','<<elapsed141
              <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<g.grounded
              <<','<<listening141.live<<','<<listening141.heard<<','<<listening141.lastAt<<','<<g.s.crew<<','<<g.s.reactor
              <<','<<g.saveRevision<<','<<(raw()==original)<<','<<pose141.headTowardSourceM<<','
              <<pose141.shoulderAwayM<<','<<pose141.grilleOffsetM<<','<<input141<<'\n';
        csv141.flush();
        if(png141)r.snapshot((proof/(std::string(name141)+".png")).c_str());
    };
    const auto require=[&](bool okay141,const char* why141){
        if(okay141)return;
        release();
        std::ofstream(proof/L"failure.txt")<<why141<<" frame="<<frame141<<'\n';
        mark("failure","observed");
        throw std::runtime_error(why141);
    };
    const auto live=[&](){
        return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&
            g.s.chapter==1&&g.s.shipDeck==ShipDeck::Lower&&g.s.hp>0.f;
    };
    const auto walk=[&](V goal141){
        for(unsigned i141=0;i141<220&&horizontal(goal141,g.s.at)>.20f;++i141){
            const V d141=goal141-g.s.at;
            const float a141=std::atan2(d141.x,d141.z)-g.yaw,x141=std::sin(a141),z141=std::cos(a141);
            key(front141,z141>.38268f);key(back141,z141<-.38268f);
            key(left141,x141<-.38268f);key(right141,x141>.38268f);
            tick();require(live(),"Ordinary walk interrupted");
        }
        release();for(unsigned i141=0;i141<4;++i141)tick();
        require(live()&&g.grounded&&horizontal(goal141,g.s.at)<.35f,"Ordinary physical station not reached");
    };
    const auto face=[&](V point141){
        for(unsigned i141=0;i141<120;++i141){
            const float d141=wrap(std::atan2(point141.x-g.s.at.x,point141.z-g.s.at.z)-g.yaw);
            if(std::abs(d141)<.095f)break;
            key(VK_LEFT,d141<0.f);key(VK_RIGHT,d141>0.f);
            tick();require(live(),"Ordinary view adjustment was interrupted");
        }
        release();for(unsigned i141=0;i141<4;++i141)tick();
    };
    const auto open=[&](){
        require(g.target==&station141,"Expected actual Shen Jianchao E target");
        tap(interact141);
        require(g.talk.title==station141.title&&g.talk.first==L"加入队伍"&&g.talk.second==ThirdKnockStory141::kListenLabel,
                "Expected old recruitment plus genuinely optional third-knock choice");
        for(unsigned p141=0;talkPage+1<talkPages&&p141<8;++p141)tap(VK_NEXT);
        require(talkPage+1==talkPages,"Original recruitment dialogue did not page normally");
    };
    Save seed141{};
    tick();
    require(g.hasSave&&g.read(seed141)&&seed141.chapter==1&&seed141.shipDeck==ShipDeck::Lower&&
        !seed141.reactor&&!seed141.order&&!(seed141.crew&4)&&!seed141.recallAboard&&
        (seed141.dead&28u)==28u&&horizontal(seed141.at,g.locate(station141))<12.f,
        "Expected a real old cleared-engine checkpoint before recruitment and restart");
    mark("01-title","none");
    tap(VK_RETURN);
    require(live()&&horizontal(g.s.at,seed141.at)<.04f&&!g.thirdKnock141.live&&raw()==original,
        "Authentic Continue moved hero, wrote the save, or faked an opt-in");
    const auto revision141=g.saveRevision;
    const V listenPoint141{5.64f,0,5.48f};
    walk({3.6f,0,3.7f});walk(listenPoint141);face(Game::thirdKnockGrille141);
    open();mark("02-old-and-optional","ordinary-E");
    tap('2');
    require(live()&&g.thirdKnock141.live&&g.thirdKnock141.heard==0&&!(g.s.crew&4),
            "Second choice failed to hand control back before the first hit");
    mark("03-opt-in","ordinary-2");
    const V leaveAt141=g.s.at;
    walk({5.7f,0,1.72f});
    require(live()&&!g.thirdKnock141.live&&horizontal(g.s.at,leaveAt141)>3.f&&
        g.saveRevision==revision141&&raw()==original,"Walking away left a live scene, blocked movement, or wrote progress");
    for(unsigned i141=0;i141<47;++i141)tick();
    require(!g.thirdKnock141.live&&g.thirdKnock141.heard==0,"Abandoned taps leaked through ordinary play");
    mark("04-walked-away","WASD-wait");
    walk(listenPoint141);face(Game::thirdKnockGrille141);open();tap('2');
    require(live()&&g.thirdKnock141.live&&g.thirdKnock141.heard==0,"Real second voluntary start did not reset timing");
    const float began141=g.thirdKnock141.started;
    const V planted141=g.s.at;
    unsigned previous141=0;
    bool reaction141=false,reply141=false;
    constexpr std::array<float,3> moments141{ThirdKnockStory141::kNearSec,ThirdKnockStory141::kRepeatSec,ThirdKnockStory141::kAnswerSec};
    constexpr const char* photographs141[]{"05-first-edge","06-second-edge","07-third-edge"};
    for(unsigned i141=0;i141<100&&g.thirdKnock141.live;++i141){
        tick();require(live(),"Scene took control or moved to a cinematic");
        if(g.thirdKnock141.heard>previous141){
            require(g.thirdKnock141.heard==previous141+1&&previous141<moments141.size()&&
                std::abs(g.thirdKnock141.lastAt-began141-moments141[previous141])<=dt141+.002f,
                "An actual event skipped sequence or missed its beat");
            mark(photographs141[previous141],"native-tick");
            ++previous141;
        }
        const float age141=g.time-began141;
        if(previous141==3&&!reaction141&&age141>=2.20f){
            reaction141=true;
            require(ThirdKnockStory141::pose(age141).headTowardSourceM>.045f,"Late original actor reaction did not reach side-ear phase");
            mark("08-same-stationary-actor","native-tick");
        }
        if(previous141==3&&!reply141&&age141>=2.72f){
            reply141=true;
            require(ThirdKnockStory141::pose(age141).shoulderAwayM>.02f,"Original actor did not yield after actual third beat");
            mark("09-original-actor-yields","native-tick");
        }
    }
    require(previous141==3&&reaction141&&reply141&&!g.thirdKnock141.live&&live()&&
        horizontal(g.s.at,planted141)<.03f&&g.saveRevision==revision141&&raw()==original&&g.s.crew==seed141.crew,
        "Full timed sequence changed the route/crew/save or did not settle normally");
    mark("10-ended-still-free","native-tick");
    open();tap('1');
    Save recruited141{};
    require(live()&&!g.thirdKnock141.live&&g.read(recruited141)&&(recruited141.crew&4)&&
        (g.s.crew&4)&&!g.s.reactor&&g.saveRevision==revision141+1,
        "Original first choice did not recruit with its existing single checkpoint");
    mark("11-original-recruit","ordinary-1");
}
