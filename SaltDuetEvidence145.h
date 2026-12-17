// Included in Desktop. Opt-in, exact D-owned copy, normal source input only.
void verifySaltDuet145(const std::filesystem::path& root){
    if(win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected an offscreen listening case");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Salt duet proof already exists");
    const auto file=root/L"isolated.save";
    const auto bytes=[&](){
        const auto n=std::filesystem::file_size(file);
        if(n<32||n>1024u*1024u)throw std::runtime_error("Unexpected copy length");
        std::string text(size_t(n),'\0');
        std::ifstream in(file,std::ios::binary);
        if(!in.read(text.data(),static_cast<std::streamsize>(text.size())))throw std::runtime_error("Could not read isolated save");
        return text;
    };
    const auto original=bytes();
    g.savePath=file;refreshContinueCard();
    std::ofstream log(proof/L"salt-duet.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"event,frame,pid,chapter,grounded,alive,session,active,relative_mix,clock,archive,radio,revision,same\n";
    constexpr float dt=1.f/30.f;
    unsigned elapsed=0;
    const auto tick=[&](){frame(dt);++elapsed;};
    const auto tap=[&](UINT keyCode){key(keyCode,true);tick();key(keyCode,false);tick();};
    const auto live=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.s.chapter==2&&g.s.hp>0&&!g.preview&&g.talk.title.empty();};
    const auto capture=[&](const char* name){
        const auto mix=stationDecision88(soundtrack()).saltDuet145;
        log<<name<<','<<elapsed<<','<<GetCurrentProcessId()<<','<<g.s.chapter<<','<<g.grounded<<','<<(g.s.hp>0)<<','
           <<mix.number<<','<<mix.play<<','<<mix.pan<<','<<(g.time-g.saltDuet145.started)
           <<','<<g.s.archive<<','<<(g.s.side&ShoreRadioMask)<<','<<g.saveRevision<<','<<(bytes()==original)<<'\n';
        log.flush();r.snapshot((proof/(std::string(name)+".png")).c_str());
    };
    const UINT f=bindings.key(Control::Forward),b=bindings.key(Control::Back),
        l=bindings.key(Control::Left),q=bindings.key(Control::Right),use=bindings.key(Control::Interact);
    const auto release=[&](){for(UINT k:{f,b,l,q})key(k,false);};
    const auto need=[&](bool okay,const char* why){
        if(okay)return;
        release();std::ofstream(proof/L"failure.txt")<<why<<" frame="<<elapsed<<'\n';
        capture("failure");throw std::runtime_error(why);
    };
    const auto walk=[&](float x,float z,unsigned maxFrames=230u){
        const V goal{x,0,z};
        for(unsigned j=0;j<maxFrames&&horizontal(goal,g.s.at)>.23f;++j){
            const auto d=goal-g.s.at; const float a=wrap(std::atan2(d.x,d.z)-g.yaw);
            key(f,std::cos(a)>.38268f);key(b,std::cos(a)<-.38268f);
            key(q,std::sin(a)>.38268f);key(l,std::sin(a)<-.38268f);tick();
            need(live(),"Ordinary play interrupted on the salt lane");
        }
        release();for(int j=0;j<4;++j)tick();
        need(horizontal(goal,g.s.at)<.34f&&g.grounded&&!g.swimming,"Could not reach the actual dry marked listening lane");
    };
    Save seed{};
    tick();
    need(g.hasSave&&g.read(seed)&&seed.chapter==2&&seed.shipWalkedAshore&&
         horizontal(seed.at,{-.00132f,0,-52.9746f})<.10f,"Expected the actual westbound shore save");
    tap(VK_RETURN);
    need(live()&&horizontal(seed.at,g.s.at)<.10f&&bytes()==original,"Normal Continue changed the mother copy");
    const auto revision=g.saveRevision;
    const auto unchanged=[&](){
        return bytes()==original&&g.saveRevision==revision&&g.s.side==seed.side&&g.s.archive==seed.archive&&g.s.echo==seed.echo;
    };
    for(float z:{-50.8f,-47.2f,-43.f,-39.f,-34.2f,-29.2f})walk(shoreLandingTrailCenter(z),z);
    walk(RadioPathFork.x,RadioPathFork.z);
    const auto start=[&](){
        need(g.target==&shoreRadioStops()[0],"Ordinary listening post interaction is unavailable");
        tap(use);
        // The verified world target is the pole; the title is its authored line.
        need(g.talk.title==shoreRadioStops()[0].title&&g.talk.second==L"试听 · 一岸两声",
            "The optional local score is missing from the actual pole dialogue");
        for(unsigned j=0;j<8&&talkPage+1<talkPages;++j)tap(VK_NEXT);
        capture("01-original-entry");
        tap('2');
        need(live()&&g.saltDuet145.active&&unchanged(),"Opt-in changed a radio or save flag");
    };
    start();
    const float center=stationDecision88(soundtrack()).saltDuet145.pan;
    need(std::abs(center)<.28f,"No center balance at the real rack");
    capture("02-center-original-voices");
    walk(RadioPathFork.x+1.20f,RadioPathFork.z+.49f);
    const auto copperState146=stationDecision88(soundtrack());
    const auto copper=copperState146.saltDuet145;
    need(copper.play&&copper.pan<-.56f&&unchanged(),"Walking toward copper did not affect the real audio snapshot");
    capture("03-copper-crossbar");
    walk(RadioPathFork.x,RadioPathFork.z);
    walk(RadioPathFork.x-1.20f,RadioPathFork.z-.49f);
    const auto porcelainState146=stationDecision88(soundtrack());
    const auto porcelain=porcelainState146.saltDuet145;
    need(porcelain.play&&porcelain.pan>.56f&&porcelain.number==copper.number&&unchanged(),
        "Walking toward porcelain did not rebalance the same score");
    capture("04-porcelain-three-bars");
    // Normal production snapshot, normal MusicDeck, memory-only PCM:
    // compare against the identical deck/snapshot with only this local mix removed.
    // The authored first beat has no porcelain; the third has no copper.
    std::ofstream energy146(proof/L"salt-duet-digital-energy.csv");
    energy146.exceptions(std::ios::failbit|std::ios::badbit);
    energy146<<"actual_position,session,pan,beat,frames,delta_left_sq,delta_right_sq,normalized_pcm_not_device\n";
    const auto digital146=[&](const char* stage146,const ScoreFrame88& source146){
        auto wet146=std::make_unique<MusicDeck>(),reference146=std::make_unique<MusicDeck>();
        auto base146=source146;base146.saltDuet145={};
        const int duck146=source146.applyTo(*wet146),refDuck146=base146.applyTo(*reference146);
        need(duck146==refDuck146&&source146.wanted!=MusicCue::Count,"In-memory mix needs the same live score/level");
        std::array<int16_t,1024> on146{},off146{};
        std::array<std::array<uint64_t,2>,2> squares146{};
        std::array<unsigned,2> counts146{};
        for(unsigned cursor146=0;cursor146<3u*SaltDuet145::step;){
            const int block146=int(std::min(512u,3u*SaltDuet145::step-cursor146));
            need(wet146->renderPcm(source146.wanted,on146.data(),block146,duck146)&&
                 reference146->renderPcm(source146.wanted,off146.data(),block146,refDuck146),
                "Production MusicDeck did not produce isolated digital frames");
            for(int k146=0;k146<block146;++k146){
                const unsigned sample146=cursor146+unsigned(k146),beat146=sample146/SaltDuet145::step;
                if(beat146!=0&&beat146!=2)continue;
                const auto voice146=beat146/2; ++counts146[voice146];
                for(unsigned channel146=0;channel146<2;++channel146){
                    const int64_t diff146=int64_t(on146[2*k146+channel146])-off146[2*k146+channel146];
                    squares146[voice146][channel146]+=uint64_t(diff146*diff146);
                }
            }
            cursor146+=unsigned(block146);
        }
        for(unsigned voice146=0;voice146<2;++voice146)
            energy146<<stage146<<','<<source146.saltDuet145.number<<','<<source146.saltDuet145.pan<<','
                <<voice146*2<<','<<counts146[voice146]<<','<<squares146[voice146][0]<<','<<squares146[voice146][1]<<",1\n";
        energy146.flush();
        return squares146;
    };
    const auto c146=digital146("true-copper-position",copperState146);
    const auto p146=digital146("true-porcelain-position",porcelainState146);
    const auto level146=[](const auto& energy,unsigned voice){return energy[voice][0]+energy[voice][1];};
    need(level146(c146,0)>2*level146(p146,0)&&level146(p146,1)>2*level146(c146,1)&&
         level146(c146,0)>1000000u&&level146(p146,1)>1000000u,
         "Verified foot positions did not separate the actual copper and porcelain mixer contributions");
    energy146.close();
    // Leave by the already-proven dry approach, then choose again rather than jumping or changing flags.
    walk(RadioPathFork.x,RadioPathFork.z);
    walk(shoreLandingTrailCenter(-29.2f),-29.2f);
    need(live()&&!g.saltDuet145.active&&!stationDecision88(soundtrack()).saltDuet145.play&&unchanged(),
         "Leaving did not stop offering the local score");
    capture("05-walk-away");
    walk(RadioPathFork.x,RadioPathFork.z);
    need(!g.saltDuet145.active,"Returning alone restarted the scene");
    // Same proven affordance, normal keyboard and optional title-page selection.
    tap(use);
    for(unsigned j=0;j<8&&talkPage+1<talkPages;++j)tap(VK_NEXT);
    need(g.talk.second==L"试听 · 一岸两声","Replay disappeared after going back");
    tap('2');
    need(live()&&g.saltDuet145.active&&g.saltDuet145.number!=porcelain.number&&
         g.time-g.saltDuet145.started<.25f&&unchanged(),"Replay did not begin from the first phrase");
    capture("06-optional-replay-from-start");
    for(unsigned j=0;j<1230u&&g.saltDuet145.active;++j)tick();
    need(live()&&!g.saltDuet145.active&&g.time-g.saltDuet145.started>=40.f&&unchanged(),
        "Stay-through did not reach natural end");
    capture("07-natural-end");
    const auto before=g.saltDuet145.number;
    tap(use);
    for(unsigned j=0;j<8&&talkPage+1<talkPages;++j)tap(VK_NEXT);
    need(g.talk.second==L"试听 · 一岸两声","Normal finish lost its future optional action");
    tap('2');
    need(live()&&g.saltDuet145.active&&g.saltDuet145.number!=before&&unchanged(),"Normal end could not be replayed");
    tap(VK_ESCAPE);
    need(screen==Screen::Pause&&!g.saltDuet145.active&&unchanged(),"Pause did not cleanly stop the temporary session");
    capture("08-pause-clean-no-save");
}
