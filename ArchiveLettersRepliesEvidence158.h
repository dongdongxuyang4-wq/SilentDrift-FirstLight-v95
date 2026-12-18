// Included inside Desktop. Two short sealed return-letter stages; no story state is authored here.
void verifyLettersReplies158(const std::filesystem::path& root,bool watch){
    if(win||interactive||pollController||g.preview||screen!=Screen::Title||!g.savePath.empty())
        throw std::runtime_error("Letter receipts need a fresh isolated no-window Desktop");
    // Retarget this one fixed predecessor only when the real Stage A was released elsewhere.
    const auto upstream=watch?root.parent_path()/L"ward":
        std::filesystem::path(L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v158/acceptance/archive-letters-departure");
    const auto upstreamProof=upstream/L"proof";
    const auto saved=upstreamProof/(watch?L"03-blue-window-received.save":L"06-dawn-play-restored.save");
    const auto marker=upstreamProof/(watch?L"ward-complete.txt":L"stage-a-only.txt");
    const auto copy=root/L"isolated.save";
    const auto plainFile=[](const std::filesystem::path& file){
        for(auto p=file;;p=p.parent_path()){
            const DWORD attr=GetFileAttributesW(p.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)||
               (p==file?bool(attr&FILE_ATTRIBUTE_DIRECTORY):!(attr&FILE_ATTRIBUTE_DIRECTORY)))
                throw std::runtime_error("Missing or unsafe real letter-stage predecessor");
            if(p==p.root_path())break;
        }
        if(std::filesystem::hard_link_count(file)!=1)throw std::runtime_error("Letter input must be private");
    };
    const auto bytes=[&](const std::filesystem::path& file){
        plainFile(file);
        const auto size=std::filesystem::file_size(file);
        if(size<64||size>16384)throw std::runtime_error("Not a real letter checkpoint");
        std::string data(static_cast<size_t>(size),'\0');
        std::ifstream input(file,std::ios::binary);
        if(!input.read(data.data(),static_cast<std::streamsize>(data.size())))
            throw std::runtime_error("Cannot read real letter checkpoint bytes");
        return data;
    };
    plainFile(marker);
    {
        if(std::filesystem::file_size(marker)>256)throw std::runtime_error("Wrong predecessor completion marker");
        std::ifstream in(marker);
        const auto line=[&](const char* expected){
            std::string seen;
            if(!std::getline(in,seen)||seen!=expected)throw std::runtime_error("Predecessor did not complete natively");
        };
        if(watch){line("ward_1023=1");line("watch_not_attempted=1");line("seal_not_attempted=1");}
        else{
            line("pickup_511=1");line("real_return_boat_film=1");line("dawn_play_restored=1");
            line("both_replies_not_attempted=1");line("seal_not_attempted=1");
        }
    }
    const auto seedBytes=bytes(copy);
    if(seedBytes!=bytes(saved)||seedBytes!=bytes(upstream/L"isolated.save"))
        throw std::runtime_error("Copy is not the native predecessor's exact final save");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Proof must be new");
    std::ofstream audit(proof/L"letters-receipt.csv");
    audit.exceptions(std::ios::badbit|std::ios::failbit);audit.precision(9);
    audit<<"stage,frame,pid,x,y,z,grounded,swimming,crew,dead,arc,revision,target_kind,target_index,"
           "dialog,page,pages,disk_arc,disk_chapter,disk_crew,disk_bytes\n";
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back);
    const UINT l=bindings.key(Control::Left),rr=bindings.key(Control::Right),e=bindings.key(Control::Interact);
    const auto release=[&](){for(auto k:{f,b,l,rr,e,UINT(VK_RETURN),UINT(VK_NEXT)})key(k,false);};
    constexpr float dt=1.f/30.f;
    unsigned n=0;
    const auto step=[&](){frame(dt);++n;};
    const auto tap=[&](UINT k){key(k,true);step();key(k,false);};
    g.savePath=copy;refreshContinueCard();
    const auto& ward=archiveLetterStops()[1];
    const auto& post=archiveLetterStops()[watch?2:1];
    const uint32_t oldArc=255u|ArchiveLettersTaken|(watch?ArchiveWardReply:0u);
    const uint32_t newArc=oldArc|(watch?ArchiveWatchReply:ArchiveWardReply);
    const auto journal=[&](const std::string& tag,bool png){
        Save disk{};const bool diskOk=g.read(disk);
        std::error_code ec;const auto count=std::filesystem::file_size(copy,ec);
        audit<<tag<<','<<n<<','<<GetCurrentProcessId()<<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','
             <<g.grounded<<','<<g.swimming<<','<<g.s.crew<<','<<g.s.dead<<','<<g.s.finalArc<<','<<g.saveRevision<<','
             <<(g.target?int(g.target->kind):-1)<<','<<(g.target?g.target->index:-1)<<','
             <<!g.talk.title.empty()<<','<<talkPage<<','<<talkPages<<','<<(diskOk?disk.finalArc:0u)<<','
             <<(diskOk?disk.chapter:0)<<','<<(diskOk?disk.crew:0u)<<','<<(ec?0:count)<<'\n';
        audit.flush();
        if(png)r.snapshot((proof/(tag+".png")).c_str());
    };
    const auto need=[&](bool ok,const std::string& reason){
        if(ok)return;
        release();
        std::ofstream(proof/L"failed.txt")<<reason<<" at frame "<<n<<'\n';
        if(n)journal("failure",true);
        throw std::runtime_error(reason);
    };
    Save seed{};
    constexpr uint32_t clearedDawn=(1u<<21)-(1u<<12);
    // Stand south-east of the fixtures so neither actor nor lens is put on the furniture.
    const V wardStand{ward.x+1.28f,0.f,ward.z-1.08f};
    const V spawn=watch?wardStand:V{4.f,0.f,-23.95f};
    need(g.hasSave&&g.read(seed)&&seed.chapter==3&&seed.finalArc==oldArc&&
         seed.finalChoice==1&&seed.crew==1u&&(seed.dead&clearedDawn)==clearedDawn&&
         seed.archiveFilmPending==ArchiveFilmNone&&!seed.dawnFilmPending&&
         horizontal(seed.at,spawn)<(watch?.43f:.12f),"Expected only the real prior letter stage");
    const auto clean=[&](uint32_t arc){
        return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty()&&!g.preview&&
            g.s.hp>0.f&&!g.saveFailed&&g.s.chapter==3&&g.s.finalArc==arc&&g.s.crew==seed.crew&&
            g.s.dead==seed.dead&&g.s.finalChoice==seed.finalChoice&&
            g.s.archiveFilmPending==ArchiveFilmNone&&!g.s.dawnFilmPending;
    };
    step();tap(VK_RETURN);for(unsigned k=0;k<6;++k)step();
    need(clean(oldArc)&&g.grounded&&horizontal(g.s.at,seed.at)<.09f&&bytes(copy)==seedBytes,
         "Normal Continue did not restore the prior receipt");
    const auto revision=g.saveRevision;
    journal(watch?"01-true-1023-continue":"01-true-511-continue",true);

    const auto walk=[&](const char* label,V point,float radius){
        unsigned stalled=0;
        float best=horizontal(g.s.at,point);
        for(unsigned k=0;k<225&&horizontal(g.s.at,point)>radius;++k){
            const V delta=point-g.s.at;const float bearing=std::atan2(delta.x,delta.z)-g.yaw;
            const float side=std::sin(bearing),fore=std::cos(bearing);
            key(f,fore>.38268f);key(b,fore<-.38268f);key(l,side<-.38268f);key(rr,side>.38268f);
            step();
            if(!clean(oldArc)||g.swimming||g.saveRevision!=revision)
                need(false,std::string("Interrupted at ")+label);
            const float gap=horizontal(g.s.at,point);
            if(gap<best-.04f){best=gap;stalled=0;}else ++stalled;
            if(stalled>=28)need(false,std::string("No native walking progress at ")+label);
        }
        release();for(unsigned k=0;k<5;++k)step();
        need(clean(oldArc)&&g.grounded&&!g.swimming&&horizontal(g.s.at,point)<=radius+.14f,
             std::string("Native route did not reach ")+label);
        journal(label,false);
    };
    if(watch){
        // Southern bridge and inlet follow original ridges; the northern bank
        // is a static dry-route candidate, not a recorded previous playthrough.
        walk("south-apron",{-10.2f,0.f,-14.5f},.23f);
        walk("first-ridge-approach",{-5.f,0.f,-8.f},.23f);
        walk("first-ridge-crossed",{-4.f,0.f,2.f},.23f);
        walk("middle-bank",{0.f,0.f,12.f},.23f);
        walk("inlet-approach",{2.f,0.f,29.f},.23f);
        walk("inlet-crossed",{2.f,0.f,38.f},.23f);
        walk("north-turn",{2.f,0.f,42.f},.23f);
        walk("north-bank-east",{-10.f,0.f,42.f},.23f);
        walk("north-bank-middle",{-22.f,0.f,44.f},.23f);
        walk("north-bank-west",{-32.f,0.f,45.2f},.23f);
    }else{
        walk("dawn-road-west",{-4.5f,0.f,-20.4f},.23f);
        walk("clinic-south-entrance",{-10.2f,0.f,-17.1f},.23f);
    }
    const V stand=watch?V{post.x+1.28f,0.f,post.z-1.08f}:wardStand;
    walk(watch?"original-watch-register":"original-blue-window-ledger",stand,.23f);
    need(clean(oldArc)&&g.target==&post&&g.saveRevision==revision&&bytes(copy)==seedBytes,
         "Wrong actual return-letter target or the old file changed before contact");
    tap(e);
    const std::wstring_view accept=L"收下地方回信";
    need(g.talk.title==post.title&&g.talk.first==accept&&g.s.finalArc==oldArc&&g.saveRevision==revision,
         "Not the original local letter dialog");
    journal(watch?"02-watch-original-choice":"02-blue-window-original-choice",true);
    for(unsigned k=0;k<16&&talkPage+1<talkPages;++k){
        tap(VK_NEXT);
        need(g.talk.title==post.title&&g.talk.first==accept,"Native pagination lost the return-letter action");
    }
    need(talkPages>0&&talkPage+1==talkPages,"Native receipt action not visible");
    tap(VK_RETURN);for(unsigned k=0;k<5;++k)step();

    Save disk{};
    need(clean(newArc)&&g.grounded&&g.saveRevision==revision+1&&g.read(disk)&&
         disk.chapter==3&&disk.finalArc==newArc&&disk.finalChoice==seed.finalChoice&&
         disk.crew==seed.crew&&disk.dead==seed.dead&&disk.finalRecords==seed.finalRecords&&
         disk.archiveFilmPending==ArchiveFilmNone&&!disk.dawnFilmPending&&
         horizontal(disk.at,g.s.at)<.11f&&bytes(copy)!=seedBytes,
         "Receipt was not committed once with the original story and coordinates");
    journal(watch?"03-watch-both-received":"03-blue-window-received",true);
    std::filesystem::copy_file(copy,proof/(watch?L"03-watch-both-received.save":L"03-blue-window-received.save"));
    std::ofstream(proof/(watch?L"watch-complete.txt":L"ward-complete.txt"))<<
        (watch?"both_2047=1\nseal_not_attempted=1\n":"ward_1023=1\nwatch_not_attempted=1\nseal_not_attempted=1\n");
}
