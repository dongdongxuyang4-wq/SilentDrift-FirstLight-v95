// Included only inside Desktop. One sealed no-window replay of the east palm plate.
void verifyEastHandoff156(const std::filesystem::path& root){
    if(win||interactive||pollController||g.preview||screen!=Screen::Title||!g.savePath.empty())
        throw std::runtime_error("East palm plate requires a fresh no-window Desktop");
    const auto copy=root/L"isolated.save";
    const std::filesystem::path mother(
        L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v154/acceptance/same-build-wide-v154/campaign/east/proof/saves/45.save");
    const auto bytes=[](const std::filesystem::path& file){
        for(auto p=file;;p=p.parent_path()){
            const DWORD attr=GetFileAttributesW(p.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)||
               (p==file?bool(attr&FILE_ATTRIBUTE_DIRECTORY):!(attr&FILE_ATTRIBUTE_DIRECTORY)))
                throw std::runtime_error("Unsafe east palm plate fixture");
            if(p==p.root_path())break;
        }
        std::array<char,370> data{};
        if(std::filesystem::hard_link_count(file)!=1||std::filesystem::file_size(file)!=data.size())
            throw std::runtime_error("Not the archived F11288 fixture size");
        std::ifstream input(file,std::ios::binary);
        if(!input.read(data.data(),static_cast<std::streamsize>(data.size())))
            throw std::runtime_error("Cannot read the east palm plate fixture");
        return data;
    };
    const auto before=bytes(copy);
    if(before!=bytes(mother))throw std::runtime_error("Copy does not match archived east checkpoint F11288");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Proof must be new");
    std::ofstream audit(proof/L"east-handoff.csv");
    audit.exceptions(std::ios::badbit|std::ios::failbit);
    audit.precision(9);
    audit<<"stage,frame,pid,sim_s,game_s,x,y,z,yaw,facing,grounded,near_threats,local_target,ordinary_target,"
           "route_kind,crew,dead,final_arc,old_archive,archive_pending,revision,save_failed,pressed,age,cue,press_amount\n";

    g.savePath=copy;refreshContinueCard();
    constexpr float dt=1.f/60.f;
    unsigned n=0;
    const UINT go=bindings.key(Control::Forward),back=bindings.key(Control::Back);
    const UINT left=bindings.key(Control::Left),right=bindings.key(Control::Right);
    const UINT use=bindings.key(Control::Interact);
    const auto release=[&](){for(auto k:{go,back,left,right,use,UINT(VK_RETURN)})key(k,false);};
    const auto step=[&](){frame(dt);++n;};
    const auto live=[&](){
        return screen==Screen::Play&&cinema==Cutscene::None&&!g.preview&&g.talk.title.empty()&&
            g.s.chapter==4&&g.s.hp>0.f&&!g.saveFailed&&g.s.archiveFilmPending==ArchiveFilmNone;
    };
    const auto selected=[&](){return g.target&&g.target->kind==Kind::EastHandoffTouch;};
    const auto emit=[&](const char* tag,bool png){
        unsigned threats=0;
        for(const auto& e:g.enemies)
            if(e.hp>0.f&&std::abs(e.at.y-g.s.at.y)<=5.f&&horizontal(g.s.at,e.at)<
               ((e.charge>0.f||e.warning>0.f||e.boss)?18.f:10.f))++threats;
        const auto* quest=g.route();
        audit<<tag<<','<<n<<','<<GetCurrentProcessId()<<','<<n*double(dt)<<','<<g.time<<','
             <<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.yaw<<','<<g.facing<<','<<g.grounded<<','
             <<threats<<','<<selected()<<','<<(g.target&&!selected()?int(g.target->kind):-1)<<','
             <<(quest?int(quest->kind):-1)<<','<<g.s.crew<<','<<g.s.dead<<','<<g.s.finalArc<<','
             <<g.s.archive<<','<<g.s.archiveFilmPending<<','<<g.saveRevision<<','<<g.saveFailed<<','
             <<g.eastHandoff.active<<','<<g.eastHandoff.age<<','<<g.eastHandoff.cue<<','<<g.eastHandoff.press<<'\n';
        audit.flush();
        if(png)r.snapshot((proof/(std::string(tag)+".png")).c_str());
    };
    const auto need=[&](bool ok,const char* why){
        if(ok)return;
        release();
        std::ofstream(proof/L"failed.txt")<<why<<" at frame "<<n<<'\n';
        if(n)emit("failure",true);
        throw std::runtime_error(why);
    };
    Save base{};
    need(g.hasSave&&g.read(base)&&base.chapter==4&&base.finalArc==(ArchiveConsent|ArchiveEast)&&
         (base.dead&(1u<<23))&&(base.dead&(1u<<24))&&base.archiveFilmPending==ArchiveFilmNone&&
         horizontal(base.at,V{31.0648f,0.f,27.8758f})<.04f,"Expected the finished original east testimony");
    step();key(VK_RETURN,true);step();key(VK_RETURN,false);
    for(int i=0;i<9;++i)step();
    need(live()&&g.grounded&&horizontal(g.s.at,base.at)<.07f&&std::abs(wrap(g.yaw))<.06f,
         "Normal Continue did not restore the east checkpoint");
    const auto revision=g.saveRevision;
    const auto sameStory=[&](){
        return g.s.finalArc==base.finalArc&&g.s.archive==base.archive&&g.s.crew==base.crew&&
            g.s.dead==base.dead&&g.s.finalChoice==base.finalChoice&&g.saveRevision==revision;
    };
    emit("01-continue",true);
    const auto walk=[&](V goal,float radius){
        for(unsigned f=0;f<200&&horizontal(g.s.at,goal)>radius;++f){
            const V d=goal-g.s.at;
            const float angle=std::atan2(d.x,d.z)-g.yaw,side=std::sin(angle),ahead=std::cos(angle);
            key(go,ahead>.38268f);key(back,ahead<-.38268f);key(left,side<-.38268f);key(right,side>.38268f);
            step();need(live()&&sameStory(),"Normal east route interrupted");
        }
        release();step();step();
        need(live()&&g.grounded&&horizontal(g.s.at,goal)<radius+.07f,"Normal walk did not reach its route point");
    };
    // Read only the fixed physical approach. Walking north last settles the
    // actor's facing, unlike setting yaw or turning the camera in place.
    walk({29.15f,0.f,23.90f},.18f);
    walk({EastHandoffTouch::standX,0.f,23.87f},.105f);
    key(go,true);
    for(unsigned f=0;f<36&&g.s.at.z<24.54f;++f){
        step();need(live()&&sameStory(),"Normal north approach interrupted");
    }
    release();
    for(int i=0;i<11;++i)step();
    need(live()&&sameStory()&&g.grounded&&selected()&&g.eastHandoffSafe()&&
         !g.eastHandoff.active&&g.eastHandoff.press<=.001f,
         "Actual east palm plate was not the ordinary interaction");
    emit("02-empty-before",true);
    key(use,true);step();key(use,false);
    need(live()&&sameStory()&&g.eastHandoff.active,"Ordinary interact key did not press the plate");

    for(unsigned which:{1u,2u}){
        for(unsigned f=0;f<26&&(g.eastHandoff.cue&which)==0u;++f){
            step();need(live()&&sameStory()&&g.eastHandoff.active,"Actual full press interrupted");
        }
        const float from=which==1u?EastHandoffTouch::firstContact:EastHandoffTouch::latchContact;
        need(g.eastHandoff.cue==which&&g.eastHandoff.age>=from&&g.eastHandoff.age<from+dt+.001f&&
             (which==1u?g.eastHandoff.press<.75f:g.eastHandoff.press>=.999f),
             "Distinct physical detent did not appear");
        emit(which==1u?"03-first-detent":"04-second-detent",true);
    }
    const V beforeExit=g.s.at;
    walk({EastHandoffTouch::standX,0.f,23.41f},.18f);
    // Read before the unbroken animation timer would have released itself.
    for(unsigned f=0;f<22&&g.eastHandoff.press>.001f;++f)step();
    need(live()&&sameStory()&&g.grounded&&horizontal(g.s.at,beforeExit)>.93f&&
         !selected()&&!g.eastHandoff.active&&g.eastHandoff.press<=.001f&&
         g.eastHandoff.age<EastHandoffTouch::holdEnd&&bytes(copy)==before,
         "Walking away did not return normal movement, restore the tray or preserve the save");
    emit("05-left-and-restored",true);
    std::ofstream(proof/L"physical-route-observed.txt")<<"native-input-only=1\ncopy-byte-equal=1\n"
        "continue=1\nempty=1\nfirst_detent=1\nsecond_detent=1\nwalk_control_and_reset=1\nvisual_review=pending\n";
}
