// Offline draft; include inside Desktop in a future locked candidate only.
// Seal stage, fixed real predecessor; no provisional actor placement or story writes.
void verifyLettersSeal159(const std::filesystem::path& root){
    if(win||interactive||pollController||g.preview||screen!=Screen::Title||!g.savePath.empty())
        throw std::runtime_error("Sealing evidence needs a fresh isolated no-window Desktop");
    const std::filesystem::path upstream(
        L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v158/acceptance/archive-letters-replies/watch");
    const auto predecessor=upstream/L"proof"/L"03-watch-both-received.save";
    const auto marker=upstream/L"proof"/L"watch-complete.txt";
    const auto profile=root/L"isolated.save";
    const auto plain=[](const std::filesystem::path& file){
        for(auto p=file;;p=p.parent_path()){
            const DWORD attr=GetFileAttributesW(p.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES||(attr&FILE_ATTRIBUTE_REPARSE_POINT)||
               (p==file?bool(attr&FILE_ATTRIBUTE_DIRECTORY):!(attr&FILE_ATTRIBUTE_DIRECTORY)))
                throw std::runtime_error("Real B2 predecessor is missing or unsafe");
            if(p==p.root_path())break;
        }
        if(std::filesystem::hard_link_count(file)!=1)throw std::runtime_error("Not a private save or receipt");
    };
    const auto bytes=[&](const std::filesystem::path& file){
        plain(file);
        const auto size=std::filesystem::file_size(file);
        if(size<64||size>16384)throw std::runtime_error("Not a real save checkpoint");
        std::string data(static_cast<size_t>(size),'\0');
        std::ifstream input(file,std::ios::binary);
        if(!input.read(data.data(),static_cast<std::streamsize>(data.size())))
            throw std::runtime_error("Cannot read the real B2 checkpoint bytes");
        return data;
    };
    plain(marker);
    if(std::filesystem::file_size(marker)>256)throw std::runtime_error("Wrong B2 completion marker");
    {
        std::ifstream proof(marker);
        std::string first,second;
        if(!std::getline(proof,first)||!std::getline(proof,second)||
           first!="both_2047=1"||second!="seal_not_attempted=1")
            throw std::runtime_error("B2 has not observed both real receipts");
    }
    const auto before=bytes(profile);
    if(before!=bytes(predecessor)||before!=bytes(upstream/L"isolated.save"))
        throw std::runtime_error("Copy is not the native B2 final save");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Proof must be new");
    std::ofstream audit(proof/L"letters-seal.csv");
    audit.exceptions(std::ios::badbit|std::ios::failbit);audit.precision(9);
    audit<<"tag,frame,pid,chapter,x,y,z,grounded,crew_ledger,arc,revision,film,film_s,"
           "dialog,target_kind,target_index,disk_arc,disk_chapter,player_world_submit,crew_world_submit\n";
    constexpr float dt=1.f/30.f;
    unsigned n=0;
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back);
    const UINT l=bindings.key(Control::Left),rr=bindings.key(Control::Right),e=bindings.key(Control::Interact);
    const auto release=[&](){for(auto k:{f,b,l,rr,e,UINT(VK_RETURN),UINT(VK_NEXT)})key(k,false);};
    const auto step=[&](){frame(dt);++n;};
    const auto tap=[&](UINT k){key(k,true);step();key(k,false);};
    g.savePath=profile;refreshContinueCard();
    const auto emit=[&](const std::string& tag,bool png){
        Save disk{};const bool ok=g.read(disk);
        audit<<tag<<','<<n<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.s.at.x<<','<<g.s.at.y<<','
             <<g.s.at.z<<','<<g.grounded<<','<<g.s.crew<<','<<g.s.finalArc<<','<<g.saveRevision<<','
             <<int(cinema)<<','<<cineTime<<','<<!g.talk.title.empty()<<','<<(g.target?int(g.target->kind):-1)<<','
             <<(g.target?g.target->index:-1)<<','<<(ok?disk.finalArc:0u)<<','<<(ok?disk.chapter:0)<<','
             <<r.drewPlayerInWorld()<<','<<r.drewCrewInWorld()<<'\n';
        audit.flush();
        if(png)r.snapshot((proof/(tag+".png")).c_str());
    };
    const auto need=[&](bool ok,const std::string& why){
        if(ok)return;
        release();
        std::ofstream(proof/L"failed.txt")<<why<<" at frame "<<n<<'\n';
        if(n)emit("failure",true);
        throw std::runtime_error(why);
    };
    constexpr uint32_t got=255u|ArchiveLettersTaken|ArchiveBothReplies;
    constexpr uint32_t sealed=got|ArchiveLettersSealed;
    constexpr uint32_t clearedDawn=(1u<<21)-(1u<<12);
    const auto& watch=archiveLetterStops()[2];
    Save seed{};
    need(g.hasSave&&g.read(seed)&&seed.chapter==3&&seed.finalArc==got&&seed.finalChoice==1&&
         (seed.dead&clearedDawn)==clearedDawn&&seed.archiveFilmPending==ArchiveFilmNone&&!seed.dawnFilmPending&&
         horizontal(seed.at,V{watch.x+1.28f,0.f,watch.z-1.08f})<.43f,
         "Expected only genuinely received, not yet sealed, east-line letters");
    const auto same=[&](uint32_t value,int chapter){
        return screen==Screen::Play&&!g.preview&&!g.saveFailed&&g.s.hp>0.f&&g.s.chapter==chapter&&
            g.s.finalArc==value&&g.s.crew==seed.crew&&g.s.dead==seed.dead&&
            g.s.finalChoice==seed.finalChoice&&g.s.finalRecords==seed.finalRecords&&
            g.s.archiveFilmPending==ArchiveFilmNone&&!g.s.dawnFilmPending;
    };
    const auto clean=[&](uint32_t value,int chapter){
        return same(value,chapter)&&cinema==Cutscene::None&&g.talk.title.empty();
    };
    const auto onDisk=[&](uint32_t value,int chapter){
        Save disk{};
        return g.read(disk)&&disk.chapter==chapter&&disk.finalArc==value&&disk.crew==seed.crew&&
            disk.dead==seed.dead&&disk.finalChoice==seed.finalChoice&&disk.finalRecords==seed.finalRecords&&
            disk.archiveFilmPending==ArchiveFilmNone&&!disk.dawnFilmPending;
    };
    const auto confirm=[&](std::wstring_view action){
        need(!g.talk.title.empty()&&g.talk.first==action,"Wrong original ferry or seal choice");
        for(unsigned k=0;k<16&&talkPage+1<talkPages;++k){
            tap(VK_NEXT);
            need(!g.talk.title.empty()&&g.talk.first==action,"Original choice lost during ordinary pagination");
        }
        need(talkPages>0&&talkPage+1==talkPages,"Original choice page was not reached");
        tap(VK_RETURN);
    };
    const auto walk=[&](const char* label,V point,float radius,int chapter,uint32_t state){
        unsigned stalled=0;float best=horizontal(g.s.at,point);
        const float priorHurt=g.lastHurt;
        for(unsigned k=0;k<225&&horizontal(g.s.at,point)>radius;++k){
            const V delta=point-g.s.at;const float bearing=std::atan2(delta.x,delta.z)-g.yaw;
            const float side=std::sin(bearing),fore=std::cos(bearing);
            key(f,fore>.38268f);key(b,fore<-.38268f);key(l,side<-.38268f);key(rr,side>.38268f);
            step();
            const bool danger=std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& foe){
                return foe.hp>0.f&&std::abs(foe.at.y-g.s.at.y)<4.f&&
                    horizontal(foe.at,g.s.at)<(foe.charge>0.f?12.f:5.f);
            });
            if(!clean(state,chapter)||g.swimming||g.lastHurt>priorHurt||danger)
                need(false,std::string("Original travel or live danger interrupted at ")+label);
            const float gap=horizontal(g.s.at,point);
            if(gap<best-.04f){best=gap;stalled=0;}else ++stalled;
            if(stalled>=28)need(false,std::string("No native progress at ")+label);
        }
        release();for(unsigned k=0;k<5;++k)step();
        need(clean(state,chapter)&&g.grounded&&!g.swimming&&horizontal(g.s.at,point)<=radius+.14f,
             std::string("Normal feet did not reach ")+label);
        emit(label,false);
    };
    const auto use=[&](const Stop& stop,std::wstring_view choice){
        need(cinema==Cutscene::None&&g.grounded&&g.target==&stop,"Incorrect physical ferry or archive stop");
        tap(e);
        need(g.talk.title==stop.title&&g.talk.first==choice&&!g.preview,"Incorrect original ferry or filing dialog");
    };

    step();tap(VK_RETURN);for(unsigned k=0;k<6;++k)step();
    need(clean(got,3)&&g.grounded&&horizontal(g.s.at,seed.at)<.09f&&bytes(profile)==before,
         "Real Continue did not restore both unsealed replies");
    const auto revision=g.saveRevision;
    emit("01-true-2047-continue",true);

    // Exact inverse of the candidate B2 dry corridor; the old rail is not a teleport.
    walk("watch-apron",{-32.f,0.f,45.2f},.23f,3,got);
    walk("north-bank-middle",{-22.f,0.f,44.f},.23f,3,got);
    walk("north-bank-east",{-10.f,0.f,42.f},.23f,3,got);
    walk("north-turn",{2.f,0.f,42.f},.23f,3,got);
    walk("inlet-north",{2.f,0.f,38.f},.23f,3,got);
    walk("inlet-south",{2.f,0.f,29.f},.23f,3,got);
    walk("middle-bank",{0.f,0.f,12.f},.23f,3,got);
    walk("first-ridge-north",{-4.f,0.f,2.f},.23f,3,got);
    walk("first-ridge-south",{-5.f,0.f,-8.f},.23f,3,got);
    walk("clinic-north-apron",{-10.2f,0.f,-14.5f},.23f,3,got);
    // Reverse the existing A->B1 shore corridor via the actual clinic-side stance.
    walk("clinic-south-eave",{-12.42f,0.f,-16.68f},.23f,3,got);
    walk("clinic-south-entrance",{-10.2f,0.f,-17.1f},.23f,3,got);
    walk("dawn-road-east",{-4.5f,0.f,-20.4f},.23f,3,got);
    walk("dawn-walkway",{4.f,0.f,-23.95f},.35f,3,got);
    const auto& dawnPier=returnBoatStops()[0];
    walk("real-dawn-pier",g.locate(dawnPier),1.05f,3,got);
    need(g.saveRevision==revision&&bytes(profile)==before,"Original pier walk unexpectedly changed the archive");
    use(dawnPier,L"登船");
    emit("02-original-board-choice",true);
    confirm(L"登船");
    need(same(got,4)&&cinema==Cutscene::ReturnBoatVoyage&&g.saveRevision==revision+1&&onDisk(got,4),
         "Original boarding did not write and launch the real return passage");
    const auto aboard=bytes(profile);
    bool capturedFerry=false;
    for(unsigned k=0;k<530&&cinema==Cutscene::ReturnBoatVoyage;++k){
        step();
        if(!capturedFerry&&cinema==Cutscene::ReturnBoatVoyage&&cineTime>=ReturnBoatLeave+.35f){
            capturedFerry=true;
            emit("03-real-return-voyage",true);
        }
    }
    const auto& seaPier=returnBoatStops()[1];
    need(capturedFerry&&same(got,4)&&cinema==Cutscene::None&&g.talk.title==seaPier.name&&
         g.talk.first==L"踏上岸"&&onDisk(got,4),"Return passage did not reach the original landing prompt");
    emit("04-original-ashore-choice",true);
    confirm(L"踏上岸");for(unsigned k=0;k<6;++k)step();
    need(clean(got,4)&&g.grounded&&horizontal(g.s.at,V{-4.4f,0.f,86.15f})<.13f&&
         g.saveRevision==revision+1&&bytes(profile)==aboard,"Normal shore return did not reach the actual sea walk");
    walk("sea-walk-footing",{-2.40f,0.f,85.64f},.33f,4,got);
    emit("05-actual-seawall-walk",true);
    walk("sea-walk-center",{.06f,0.f,83.73f},.33f,4,got);
    walk("letter-desk-apron",{2.20f,0.f,83.61f},.33f,4,got);
    const auto& desk=archiveLetterStops()[0];
    walk("original-file-desk",g.locate(desk),1.13f,4,got);
    need(g.saveRevision==revision+1&&bytes(profile)==aboard,"Pre-seal walk unexpectedly altered the real save");
    use(desk,L"合卷存档");
    emit("06-both-originals-unsealed",true);
    confirm(L"合卷存档");
    need(same(sealed,4)&&cinema==Cutscene::ArchiveLetters&&g.saveRevision==revision+2&&onDisk(sealed,4),
         "The first ordinary archive seal did not write and launch the real scene");
    const auto written=bytes(profile);
    need(written!=aboard,"Sealing scene did not produce different genuine local bytes");
    std::filesystem::copy_file(profile,proof/L"first-real-4095.save");

    constexpr float at[]={3.16f,4.10f,5.50f,6.20f};
    constexpr const char* tags[]={"07-seal-3p16","08-seal-4p10","09-seal-5p50","10-seal-6p20"};
    unsigned image=0;
    for(unsigned k=0;k<320&&cinema==Cutscene::ArchiveLetters;++k){
        step();
        if(cinema==Cutscene::ArchiveLetters&&image<4&&cineTime>=at[image]){
            need(same(sealed,4)&&g.saveRevision==revision+2&&cineTime<at[image]+dt+.005f,
                 "Film time jumped or the actual seal changed");
            emit(tags[image++],true);
        }
    }
    need(image==4&&clean(sealed,4)&&g.grounded&&g.saveRevision==revision+2&&bytes(profile)==written,
         "Film did not hand back normal play with all four original frames");
    const V beforeInput=g.s.at;
    walk("free-walk-away-from-desk",{2.20f,0.f,83.61f},.35f,4,sealed);
    need(horizontal(beforeInput,g.s.at)>.45f&&bytes(profile)==written&&onDisk(sealed,4),
         "Input or sealed file was not retained after the actual scene");
    emit("11-real-control-return",true);
    std::filesystem::copy_file(profile,proof/L"after-real-control-4095.save");
    std::ofstream(proof/L"c-functional-only.txt")<<"real_ferry_and_ashore=1\nfirst_real_seal_4095=1\n"
        "normal_input_returned=1\ncrew_ledger_and_render_submissions_are_not_actor_presence=1\n"
        "cast_and_image_review=pending\nforeground_and_audio_review=not_run\n";
}
