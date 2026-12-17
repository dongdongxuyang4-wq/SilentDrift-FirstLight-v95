// Windowless ordinary input only. The archive mother is a copy of real travel.
void verifyPostalSort143(const std::filesystem::path& root){
    if(win||interactive||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected an isolated no-window post office");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Post office proof already exists");
    const auto source=root/L"isolated.save";
    const auto bytes143=[&](){
        const auto count143=std::filesystem::file_size(source);
        if(count143<32||count143>1024u*1024u)throw std::runtime_error("Unexpected copy length");
        std::string raw143(static_cast<size_t>(count143),'\0');
        std::ifstream reader143(source,std::ios::binary);
        if(!reader143.read(raw143.data(),static_cast<std::streamsize>(raw143.size())))
            throw std::runtime_error("Unable to read the copied post office save");
        return raw143;
    };
    const auto original143=bytes143();
    g.savePath=source;refreshContinueCard();
    using Phase143=Game::PostalSort143::Phase;
    const Stop& office143=shoreStops()[1];
    constexpr float dt143=1.f/30.f;
    unsigned frame143=0;
    std::ofstream report143(proof/L"postal-live.csv");
    report143.exceptions(std::ios::failbit|std::ios::badbit);
    report143.precision(10);
    report143<<"event,frame,pid,chapter,x,y,z,yaw,eye_x,eye_y,eye_z,grounded,swimming,phase,age,echo,ending,revision,disk_same,input\n";
    const UINT front143=bindings.key(Control::Forward),back143=bindings.key(Control::Back),
        left143=bindings.key(Control::Left),right143=bindings.key(Control::Right),use143=bindings.key(Control::Interact);
    const auto release143=[&](){for(UINT k143:{front143,back143,left143,right143,UINT(VK_LEFT),UINT(VK_RIGHT)})key(k143,false);};
    const auto tick143=[&](){frame(dt143);++frame143;};
    const auto tap143=[&](UINT k143){key(k143,true);tick143();key(k143,false);tick143();};
    const auto mark143=[&](const char* name143,const char* input143){
        report143<<name143<<','<<frame143<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.s.at.x<<','<<g.s.at.y
             <<','<<g.s.at.z<<','<<g.yaw<<','<<eye.x<<','<<eye.y<<','<<eye.z<<','<<g.grounded<<','<<g.swimming
             <<','<<int(g.postalSort143.phase)<<','<<g.time-g.postalSort143.since<<','<<g.s.echo<<','<<g.s.ending
             <<','<<g.saveRevision<<','<<(bytes143()==original143)<<','<<input143<<'\n';
        report143.flush();r.snapshot((proof/(std::string(name143)+".png")).c_str());
    };
    const auto require143=[&](bool okay143,const char* why143){
        if(okay143)return;
        release143();
        std::ofstream(proof/L"failure.txt")<<why143<<" frame="<<frame143<<'\n';
        mark143("failure","observed");
        throw std::runtime_error(why143);
    };
    const auto live143=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&g.s.chapter==2&&g.s.hp>0.f;};
    const auto walk143=[&](V goal143){
        for(unsigned i143=0;i143<180&&horizontal(goal143,g.s.at)>.17f;++i143){
            const V diff143=goal143-g.s.at;
            const float a143=std::atan2(diff143.x,diff143.z)-g.yaw;
            const float x143=std::sin(a143),z143=std::cos(a143);
            key(front143,z143>.38268f);key(back143,z143<-.38268f);
            key(left143,x143<-.38268f);key(right143,x143>.38268f);
            tick143();require143(live143(),"Post office ordinary movement was interrupted");
        }
        release143();for(unsigned i143=0;i143<5;++i143)tick143();
        require143(live143()&&g.grounded&&!g.swimming&&horizontal(goal143,g.s.at)<.32f,
            "Could not stand on the actual dry post office lane");
    };
    const auto face143=[&](V at143){
        for(unsigned i143=0;i143<115;++i143){
            const float a143=wrap(std::atan2(at143.x-g.s.at.x,at143.z-g.s.at.z)-g.yaw);
            if(std::abs(a143)<.075f)break;
            key(VK_LEFT,a143<0.f);key(VK_RIGHT,a143>0.f);tick143();
            require143(live143(),"Ordinary observation camera interrupted");
        }
        release143();for(unsigned i143=0;i143<11;++i143)tick143();
    };
    const auto open143=[&](){
        require143(g.target==&office143,"Original post office E target is not in physical reach");
        tap143(use143);
        require143(g.talk.title==office143.title&&!g.talk.second.empty(),"Original post office reading and voluntary choice unavailable");
        for(unsigned p143=0;talkPage+1<talkPages&&p143<8;++p143)tap143(VK_NEXT);
        require143(talkPage+1==talkPages,"Old post office echo did not page normally");
    };
    Save seed143{};
    tick143();
    require143(g.hasSave&&g.read(seed143)&&seed143.chapter==2&&bit(seed143.echo,1)&&
        horizontal(seed143.at,{33.1079f,0.f,35.4917f})<.085f,"Expected authentic eastbound post office reading save");
    mark143("01-title","none");
    tap143(VK_RETURN);
    require143(live143()&&horizontal(g.s.at,seed143.at)<.04f&&g.postalSort143.phase==Phase143::Off&&
        g.s.echo==seed143.echo&&bytes143()==original143,"Continue did not restore the real post office without starting a new task");
    const auto revision143=g.saveRevision;
    const V originalLane143{33.108f,0.f,34.04f};
    const auto north143=Game::postalFoot143(0),south143=Game::postalFoot143(1);
    walk143(originalLane143);open143();
    require143(g.talk.first==L"离开"&&g.talk.second==L"留下整理空位","First reading must keep original leave");
    mark143("02-old-echo-and-choice","ordinary-E");
    tap143('1');
    require143(live143()&&g.postalSort143.phase==Phase143::Off&&g.saveRevision==revision143&&bytes143()==original143,
             "Decline changed existing archive or did not release control");
    open143();tap143('2');
    require143(live143()&&g.postalSort143.phase==Phase143::Turn,"Ordinary affirmative choice failed to start shelf");
    walk143(south143);
    require143(g.target==&g.postalControls143()[1],"Wrong-side physical press was not actually reachable");
    tap143(use143);
    require143(live143()&&g.postalSort143.phase==Phase143::Turn&&bytes143()==original143,
            "Wrong-order real press already advanced the empty slot");
    mark143("03-wrong-order","ordinary-E-south");
    walk143(originalLane143);open143();
    require143(g.talk.second==L"合上分拣架","Original record did not offer clean cancel during activity");
    tap143('2');
    require143(live143()&&g.postalSort143.phase==Phase143::Off&&g.saveRevision==revision143&&bytes143()==original143,
            "Ordinary cancel changed archive or left a task armed");
    mark143("04-cancelled","ordinary-E-2");
    open143();tap143('2');walk143(north143);
    require143(g.target==&g.postalControls143()[0]&&g.postalSort143.phase==Phase143::Turn,
             "First actual control is absent from its dry northern stop");
    tap143(use143);
    require143(live143()&&g.postalSort143.phase==Phase143::Press&&bytes143()==original143,
             "Turning the northern flap did not set the ordinary next playable step");
    mark143("05-north-turned","ordinary-E-north");
    walk143(south143);
    for(unsigned n143=0;n143<18&&g.time-g.postalSort143.since<.44f;++n143)tick143();
    face143({32.05f,0.f,34.84f});
    require143(g.target==&g.postalControls143()[1]&&horizontal(north143,g.s.at)>2.15f&&g.grounded&&!g.swimming,
             "Second control requires a genuine walk to the opposite dry station");
    const V at143=g.s.at,eye143=eye;
    const float yaw143=g.yaw;
    mark143("06-south-before-press","ordinary-WASD-look");
    tap143(use143);
    require143(live143()&&g.postalSort143.phase==Phase143::Seen,"Real complete sequence did not reveal the still-empty compartment");
    for(unsigned i143=0;i143<20;++i143)tick143();
    require143(live143()&&g.postalSort143.phase==Phase143::Seen&&g.time-g.postalSort143.since>.56f&&
        horizontal(g.s.at,at143)<.025f&&horizontal(eye,eye143)<.30f&&std::abs(wrap(g.yaw-yaw143))<.03f&&
        g.s.echo==seed143.echo&&g.s.ending==seed143.ending&&g.saveRevision==revision143&&bytes143()==original143,
        "Empty slot response changed the ordinary camera, save, or main choice");
    mark143("07-empty-slot","ordinary-E-south-wait");
    face143({33.42f,0.f,35.14f});
    mark143("08-empty-near-side-readable","ordinary-view-turn");
    walk143({33.10f,0.f,33.53f});
    require143(live143()&&horizontal(g.s.at,at143)>.4f&&g.saveRevision==revision143&&bytes143()==original143,
        "Freedom of movement was lost after the optional sort");
    mark143("09-back-to-exploration","ordinary-WASD");
}
