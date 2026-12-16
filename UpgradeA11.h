// Included in Desktop for the isolated A11 CLI. The game never edits the package.
    int verifyUpgradeV84(const std::filesystem::path& root84,const std::filesystem::path& copy84,std::wstring_view mode84){
        if(win||interactive||pollController||screen!=Screen::Title||!g.savePath.empty()||
           r.width!=1280u||r.height!=720u||copy84!=root84/L"isolated.save"||
           (mode84!=L"clean"&&mode84!=L"upgrade"))return 2;
        const auto proof84=root84/L"proof";
        if(!std::filesystem::create_directory(proof84))return 2;
        const auto require84=[&](bool good84,const char* reason84){
            if(good84)return;
            std::ofstream(proof84/L"error.txt")<<reason84<<'\n';
            throw std::runtime_error(reason84);
        };
        g.savePath=copy84;
        refreshContinueCard();
        loadMenuPreferences();
        Save seed84{};
        require84(g.hasSave&&g.read(seed84)&&seed84.chapter==4,"No archive continue card");
        std::ofstream events84(proof84/L"events.csv"),banks84(proof84/L"resources.csv");
        for(auto* out84:{&events84,&banks84}){
            out84->exceptions(std::ios::badbit|std::ios::failbit);
            *out84<<std::setprecision(10);
        }
        // Exercise the shipping loaders and mixers without starting a sound device.
        // No alternate directory or bytes are passed into either loader.
        StationScore score84;
        score84.set(true,4.f,0u,0.f,false);
        score84.letter.set(true,true);
        double station84=0.0,letter84=0.0;
        for(int frame84=0;frame84<64000;++frame84){
            float l84=0.f,r84=0.f;
            score84.mixStation(l84,r84);
            station84+=std::abs(l84)+std::abs(r84);
            l84=0.f;r84=0.f;
            score84.letter.mix(l84,r84);
            letter84+=std::abs(l84)+std::abs(r84);
        }
        banks84<<"station_frames,station_position,station_abs,letter_position,letter_abs,movie_bytes,drift_bytes,drift_samples\n"
               <<score84.length()<<','<<score84.position()<<','<<station84<<','<<score84.letter.position()<<','<<letter84
               <<','<<embeddedResource(2001).size()<<','<<embeddedResource(1000).size()<<','
               <<MusicDeck::decode(MusicCue::Drift).size()<<'\n';
        banks84.close();
        events84<<"event,key,screen,has_save,chapter,x,z,side,archive,crew,ending,dawn,dawn_choice,arc,choice,echo,"
                  "music,sound,track,fx,effects,subtitles,backing,interact,pulse,revision,failed,preview,cinema,dialog,chars\n";
        const auto record84=[&](const char* event84,UINT vk84,const Save& state84){
            events84<<event84<<','<<vk84<<','<<(screen==Screen::Title?"title":screen==Screen::Play?"play":"other")
                    <<','<<g.hasSave<<','<<state84.chapter<<','<<state84.at.x<<','<<state84.at.z<<','<<state84.side
                    <<','<<state84.archive<<','<<state84.crew<<','<<state84.ending<<','<<state84.dawn<<','<<state84.dawnChoice
                    <<','<<state84.finalArc<<','<<state84.finalChoice<<','<<state84.echo<<','<<music.volume<<','<<audio.enabled
                    <<','<<trackVoyage<<','<<fullFx<<','<<audio.volume()<<','<<subtitlePercent<<','<<subtitleBackground
                    <<','<<bindings.key(Control::Interact)<<','<<bindings.key(Control::Pulse)<<','<<g.saveRevision
                    <<','<<g.saveFailed<<','<<g.preview<<','<<int(cinema)<<','<<!g.talk.title.empty()<<','<<g.talk.body.size()<<'\n';
            events84.flush();
        };
        const auto step84=[&](){frame(1.f/30.f);};
        const auto tap84=[&](UINT code84){key(code84,true);step84();key(code84,false);};
        step84();record84("card",0,seed84);
        tap84(VK_RETURN);record84("continued",VK_RETURN,g.s);
        require84(screen==Screen::Play&&g.s.chapter==4&&horizontal(seed84.at,g.s.at)<.05f,"Archive continue mismatch");
        const V destination84=g.locate(archiveStops()[7]);
        const auto forward84=bindings.key(Control::Forward),back84=bindings.key(Control::Back);
        const auto left84=bindings.key(Control::Left),right84=bindings.key(Control::Right);
        for(int stepIndex84=0;stepIndex84<120&&horizontal(g.s.at,destination84)>.24f;++stepIndex84){
            const V delta84=destination84-g.s.at;
            const float angle84=wrap(std::atan2(delta84.x,delta84.z)-g.yaw);
            key(forward84,std::cos(angle84)>.38268f);key(back84,std::cos(angle84)<-.38268f);
            key(right84,std::sin(angle84)>.38268f);key(left84,std::sin(angle84)<-.38268f);
            step84();
        }
        for(UINT code84:{forward84,back84,left84,right84})key(code84,false);
        step84();record84("desk",0,g.s);
        require84(g.target==&archiveStops()[7],"Letter desk unavailable");
        const UINT use84=bindings.key(Control::Interact);
        tap84(use84);record84("offer",use84,g.s);
        require84(g.talk.second==L"翻看各地回信","Saved interaction key did not open the letter desk");
        tap84('2');record84("letters",'2',g.s);
        require84(g.talk.first==L"收起回信","Archive letter missing");
        std::ofstream body84(proof84/L"letter.utf16le",std::ios::binary);
        body84.exceptions(std::ios::badbit|std::ios::failbit);
        body84.write(reinterpret_cast<const char*>(g.talk.body.data()),std::streamsize(g.talk.body.size()*sizeof(wchar_t)));
        body84.close();
        return 0;
    }
