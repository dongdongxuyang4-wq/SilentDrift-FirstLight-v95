// Included inside Desktop. Only authentic post-horn pickup and first crossing.
void verifyLettersDeparture157(const std::filesystem::path& root){
    if(win||interactive||pollController||g.preview||screen!=Screen::Title||!g.savePath.empty())
        throw std::runtime_error("Letter departure needs a new isolated no-window Desktop");
    const auto copy=root/L"isolated.save";
    const std::filesystem::path mother(
        L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v154/acceptance/same-build-wide-v154/campaign/east/proof/saves/59.save");
    const auto bytes=[](const std::filesystem::path& file){
        for(auto p=file;;p=p.parent_path()){
            const DWORD attr=GetFileAttributesW(p.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)||
               (p==file?bool(attr&FILE_ATTRIBUTE_DIRECTORY):!(attr&FILE_ATTRIBUTE_DIRECTORY)))
                throw std::runtime_error("Unsafe archive letter fixture");
            if(p==p.root_path())break;
        }
        const auto size=std::filesystem::file_size(file);
        if(size<64||size>16384||std::filesystem::hard_link_count(file)!=1)
            throw std::runtime_error("Not a private archive letter save");
        std::string data(static_cast<size_t>(size),'\0');
        std::ifstream input(file,std::ios::binary);
        if(!input.read(data.data(),static_cast<std::streamsize>(data.size())))
            throw std::runtime_error("Cannot read letter checkpoint bytes");
        return data;
    };
    const auto seedBytes=bytes(copy);
    if(seedBytes.size()!=373||seedBytes!=bytes(mother))
        throw std::runtime_error("Copy is not the archived F14141 checkpoint");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Proof must be new");
    std::ofstream audit(proof/L"letters-departure.csv");
    audit.exceptions(std::ios::badbit|std::ios::failbit);audit.precision(9);
    audit<<"stage,frame,pid,chapter,x,y,z,grounded,crew,arc,ending_choice,archive_pending,revision,"
          "target_kind,target_index,film,film_s,dialog,page,pages,disk_ok,disk_chapter,disk_arc,disk_crew,disk_bytes\n";
    g.savePath=copy;refreshContinueCard();
    constexpr float dt=1.f/30.f;
    unsigned n=0;
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back);
    const UINT l=bindings.key(Control::Left),rr=bindings.key(Control::Right);
    const UINT e=bindings.key(Control::Interact);
    const auto release=[&](){for(auto k:{f,b,l,rr,e,UINT(VK_RETURN),UINT(VK_NEXT)})key(k,false);};
    const auto step=[&](){frame(dt);++n;};
    const auto tap=[&](UINT k){key(k,true);step();key(k,false);};
    const auto journal=[&](const char* tag,bool capture){
        Save disk{};
        const bool read=g.read(disk);
        std::error_code ec;
        const auto byteCount=std::filesystem::file_size(copy,ec);
        audit<<tag<<','<<n<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.s.at.x<<','<<g.s.at.y<<','
             <<g.s.at.z<<','<<g.grounded<<','<<g.s.crew<<','<<g.s.finalArc<<','<<g.s.finalChoice<<','
             <<g.s.archiveFilmPending<<','<<g.saveRevision<<','<<(g.target?int(g.target->kind):-1)<<','
             <<(g.target?g.target->index:-1)<<','<<int(cinema)<<','<<cineTime<<','<<!g.talk.title.empty()<<','
             <<talkPage<<','<<talkPages<<','<<read<<','<<(read?disk.chapter:0)<<','<<(read?disk.finalArc:0u)<<','
             <<(read?disk.crew:0u)<<','<<(ec?0:byteCount)<<'\n';
        audit.flush();
        if(capture)r.snapshot((proof/(std::string(tag)+".png")).c_str());
    };
    const auto need=[&](bool ok,const char* why){
        if(ok)return;
        release();
        std::ofstream(proof/L"failed.txt")<<why<<" at frame "<<n<<'\n';
        if(n)journal("failure",true);
        throw std::runtime_error(why);
    };
    Save source{};
    need(g.hasSave&&g.read(source)&&source.chapter==4&&source.finalArc==255u&&source.crew==1u&&
         source.finalChoice==1&&source.archiveFilmPending==ArchiveFilmNone&&
         horizontal(source.at,V{.087147f,0.f,82.8574f})<.045f,"Expected the real archive-horn-end save");
    const auto clean=[&](int chapter,uint32_t arc){
        return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&!g.preview&&
            !g.saveFailed&&g.s.hp>0.f&&g.s.chapter==chapter&&g.s.finalArc==arc&&g.s.crew==source.crew&&
            g.s.finalChoice==source.finalChoice&&g.s.archiveFilmPending==ArchiveFilmNone;
    };
    const auto persisted=[&](int chapter,uint32_t arc){
        Save disk{};
        return g.read(disk)&&disk.chapter==chapter&&disk.finalArc==arc&&
            disk.crew==source.crew&&disk.finalChoice==source.finalChoice&&
            disk.finalRecords==source.finalRecords&&disk.archiveFilmPending==ArchiveFilmNone;
    };
    const auto confirm=[&](std::wstring_view action){
        need(!g.talk.title.empty()&&g.talk.first==action,"Wrong native dialog action");
        for(unsigned k=0;k<16&&talkPage+1<talkPages;++k){
            tap(VK_NEXT);
            need(!g.talk.title.empty()&&g.talk.first==action,"Native pagination lost its action");
        }
        need(talkPages>0&&talkPage+1==talkPages,"Native dialog pagination did not reach its choice");
        tap(VK_RETURN);
    };
    const auto walk=[&](V goal,float radius,uint32_t arc){
        for(unsigned k=0;k<150&&horizontal(g.s.at,goal)>radius;++k){
            const V delta=goal-g.s.at;const float turn=std::atan2(delta.x,delta.z)-g.yaw;
            const float side=std::sin(turn),fore=std::cos(turn);
            key(f,fore>.38268f);key(b,fore<-.38268f);key(l,side<-.38268f);key(rr,side>.38268f);
            step();need(clean(4,arc),"Original sea-walk interrupted");
        }
        release();for(unsigned k=0;k<6;++k)step();
        for(unsigned k=0;k<24&&!g.grounded;++k)step();
        need(clean(4,arc)&&g.grounded&&horizontal(g.s.at,goal)<=radius+.14f,"Could not walk to physical sea-walk point");
    };
    const auto use=[&](const Stop& stop,std::wstring_view label){
        need(g.grounded&&g.target==&stop,"Wrong original return-letter interaction");
        tap(e);
        need(g.talk.title==stop.title&&g.talk.first==label&&!g.preview,"Expected original letter or ferry dialog");
    };

    step();tap(VK_RETURN);for(unsigned k=0;k<6;++k)step();
    need(clean(4,255u)&&g.grounded&&horizontal(g.s.at,source.at)<.08f&&bytes(copy)==seedBytes,
         "Real Continue did not restore the unclaimed east archive");
    const auto revision=g.saveRevision;
    journal("01-real-continue",true);
    walk({2.20f,0.f,83.61f},.46f,255u);
    const auto& desk=archiveLetterStops()[0];
    walk(g.locate(desk),1.13f,255u);use(desk,L"带上两份证词");
    journal("02-original-pickup-choice",true);confirm(L"带上两份证词");
    const auto pickup=255u|ArchiveLettersTaken;
    need(clean(4,pickup)&&persisted(4,pickup)&&g.saveRevision==revision+1&&bytes(copy)!=seedBytes,
         "Pickup was not normally committed to the copy");
    journal("03-letters-actually-taken",true);
    std::filesystem::copy_file(copy,proof/L"03-letters-actually-taken.save");

    walk({.06f,0.f,83.73f},.46f,pickup);
    const auto& boat=returnBoatStops()[1];
    walk(g.locate(boat),1.13f,pickup);use(boat,L"登船");
    confirm(L"登船");
    need(cinema==Cutscene::ReturnBoatVoyage&&!g.preview&&!g.saveFailed&&g.s.chapter==3&&
         g.s.finalArc==pickup&&persisted(3,pickup)&&g.saveRevision==revision+2,
         "Real boarding did not launch its voyage and store arrival");
    const auto arrivingBytes=bytes(copy);
    need(arrivingBytes!=bytes(proof/L"03-letters-actually-taken.save"),
         "Ferry checkpoint did not change shores on disk");
    bool sawVoyage=false;
    for(unsigned k=0;k<530&&cinema==Cutscene::ReturnBoatVoyage;++k){
        step();
        if(!sawVoyage&&cinema==Cutscene::ReturnBoatVoyage&&cineTime>=ReturnBoatLeave+.35f){
            sawVoyage=true;journal("04-actual-voyage",true);
        }
    }
    const auto& dawndock=returnBoatStops()[0];
    need(sawVoyage&&cinema==Cutscene::None&&g.talk.title==dawndock.name&&g.talk.first==L"踏上岸"&&
         g.s.chapter==3&&g.s.finalArc==pickup&&persisted(3,pickup),
         "Voyage did not finish at the original dawn shore prompt");
    journal("05-real-arrival-choice",true);
    confirm(L"踏上岸");for(unsigned k=0;k<6;++k)step();
    need(clean(3,pickup)&&g.grounded&&horizontal(g.s.at,V{4.f,0.f,-23.95f})<.1f&&
         persisted(3,pickup)&&g.saveRevision==revision+2&&bytes(copy)==arrivingBytes,
         "Landing did not return normal movement with the genuine letters intact");
    const V landed=g.s.at;
    key(f,true);for(unsigned k=0;k<5;++k)step();key(f,false);step();
    need(clean(3,pickup)&&g.grounded&&horizontal(landed,g.s.at)>.22f&&
         bytes(copy)==arrivingBytes,"Landing confirmed but ordinary movement did not return");
    journal("06-dawn-play-restored",true);
    std::filesystem::copy_file(copy,proof/L"06-dawn-play-restored.save");
    std::ofstream(proof/L"stage-a-only.txt")<<"pickup_511=1\nreal_return_boat_film=1\ndawn_play_restored=1\n"
        "both_replies_not_attempted=1\nseal_not_attempted=1\n";
}
