#pragma once
// Desktop member declarations. The isolated runner uses the same key/process
// and draw paths as play. A routed sound action is not proof of audio output.
std::function<void(std::wstring_view)> observeA03Caption;
std::function<void(bool)> observeA03Coast;
std::function<void(const char*)> observeA03Horn;

int verifyEndingA03(const std::filesystem::path& rootA03,bool skipA03){
    const auto a03Proof=rootA03/L"proof";
    const auto a03Save=rootA03/L"isolated.save";
    try{
        if(win||pollController||!g.savePath.empty()||!rootA03.is_absolute()||
           !std::filesystem::is_regular_file(a03Save)||std::filesystem::hard_link_count(a03Save)!=1||
           !std::filesystem::create_directory(a03Proof))return 2;
    }catch(...){return 2;}
    try{
        g.savePath=a03Save;refreshContinueCard();
        std::ofstream a03Trace(a03Proof/L"frames.csv"),a03Events(a03Proof/L"events.csv");
        std::ofstream a03Labels(a03Proof/L"captions.tsv",std::ios::binary);
        a03Trace.precision(10);a03Events.precision(10);
        a03Trace<<"frame,leg,film,cine,world,x,y,z,chapter,arc,choice,pending,checkpoint_pending,revision,dialog,page,pages,"
                    "cue,mix,labels,coast,depth,hero,forward,back,left,right,use,enter,second,next,escape,space,horn_window,resolve_window,horn_action\n";
        a03Events<<"event,frame,film,cine,world,revision,arc,choice,pending,x,z,shot\n";
        a03Labels<<"frame\tline\n";
        unsigned a03Frame=0;
        std::string a03Leg="title";
        const auto a03Check=[&](bool a03Ok,const char* a03Why){
            if(!a03Ok){
                a03Trace.flush();a03Events.flush();a03Labels.flush();
                std::ostringstream a03Message;
                a03Message<<a03Why<<" leg="<<a03Leg<<" frame="<<a03Frame<<" film="<<int(cinema)
                          <<" t="<<cineTime<<" arc="<<g.s.finalArc<<" choice="<<g.s.finalChoice
                          <<" pending="<<g.s.archiveFilmPending<<" revision="<<g.saveRevision;
                throw std::runtime_error(a03Message.str());
            }
        };
        const auto a03Utf8=[](std::wstring_view a03Text){
            if(a03Text.empty())return std::string{};
            const int a03Chars=static_cast<int>(a03Text.size());
            const int a03Bytes=WideCharToMultiByte(CP_UTF8,0,a03Text.data(),a03Chars,nullptr,0,nullptr,nullptr);
            std::string a03Result(static_cast<size_t>(a03Bytes),'\0');
            if(!a03Bytes||WideCharToMultiByte(CP_UTF8,0,a03Text.data(),a03Chars,a03Result.data(),a03Bytes,nullptr,nullptr)!=a03Bytes)
                throw std::runtime_error("A03 UTF-8 conversion failed");
            return a03Result;
        };
        const UINT a03F=bindings.key(Control::Forward),a03B=bindings.key(Control::Back);
        const UINT a03L=bindings.key(Control::Left),a03R=bindings.key(Control::Right),a03E=bindings.key(Control::Interact);
        const auto a03FilmName=[&](){
            if(cinema==Cutscene::None)return "none";
            if(cinema==Cutscene::ArchiveFinish)return "finish";
            if(cinema==Cutscene::ArchiveEnding)return "ending";
            if(cinema==Cutscene::ArchiveFarewell)return "horn";
            return "other";
        };
        const auto a03Cue=[&](){
            const auto a03Track=soundtrack();
            if(a03Track==MusicCue::Key)return "key";
            if(a03Track==MusicCue::Tomorrow)return "tomorrow";
            if(a03Track==MusicCue::FirstHorn)return "first-horn";
            return "other";
        };
        unsigned a03Lines=0;
        int a03Source=-1;
        observeA03Caption=[&](std::wstring_view a03Text){
            ++a03Lines;
            auto a03Encoded=a03Utf8(a03Text);
            for(auto& a03Char:a03Encoded)if(a03Char=='\r'||a03Char=='\n'||a03Char=='\t')a03Char=' ';
            a03Labels<<a03Frame<<'\t'<<a03Encoded<<'\n';
        };
        observeA03Coast=[&](bool a03Movie){a03Source=int(a03Movie);};
        const char* a03Action="none";
        observeA03Horn=[&](const char* a03Signal){a03Action=a03Signal;};
        constexpr float a03Dt=1.f/30.f;
        const auto a03Tick=[&](){
            const auto a03Before=cinema;
            const float a03T=cineTime;
            ++a03Frame;a03Lines=0;a03Source=-1;a03Action="none";
            frame(a03Dt);
            // The timing windows are not audio-playback evidence.
            const bool a03Horn=a03Before==Cutscene::ArchiveFarewell&&a03T<ArchiveFarewellHorn&&cineTime>=ArchiveFarewellHorn;
            const bool a03Resolve=a03Before==Cutscene::ArchiveEnding&&a03T<ArchiveEndingResolve&&cineTime>=ArchiveEndingResolve;
            a03Trace<<a03Frame<<','<<a03Leg<<','<<a03FilmName()<<','<<cineTime<<','<<g.time
                    <<','<<g.s.at.x<<','<<g.s.at.y<<','<<g.s.at.z<<','<<g.s.chapter<<','<<g.s.finalArc<<','<<g.s.finalChoice
                    <<','<<g.s.archiveFilmPending<<','<<g.checkpoint.archiveFilmPending<<','<<g.saveRevision<<','<<!g.talk.title.empty()
                    <<','<<talkPage<<','<<talkPages<<','<<a03Cue()<<','<<musicVolumeDuringScene()<<','<<a03Lines<<','<<a03Source
                    <<','<<r.usesPlayLayerDepth()<<','<<r.drewPlayerInWorld();
            for(UINT a03Key:{a03F,a03B,a03L,a03R,a03E,UINT(VK_RETURN),UINT('2'),UINT(VK_NEXT),UINT(VK_ESCAPE),UINT(VK_SPACE)})
                a03Trace<<','<<int(held[a03Key]);
            a03Trace<<','<<a03Horn<<','<<a03Resolve<<','<<a03Action<<'\n';
            a03Check(bool(a03Trace)&&bool(a03Labels)&&a03Frame<2600u&&!longMovie&&!g.preview&&!g.saveFailed&&
                (a03Frame==1u||(screen==Screen::Play&&g.s.chapter==4&&g.s.hp>0.f)),"Recording or story interrupted");
            a03Check(!a03Lines||cinema!=Cutscene::None,"Cinematic subtitle after return");
            a03Check(a03Source<0||(cinema==Cutscene::ArchiveEnding&&cineTime>=ArchiveEndingCoast&&cineTime<ArchiveEndingHandoff),
                     "Coast layer outside ending");
        };
        const auto a03Tap=[&](UINT a03Key){key(a03Key,true);a03Tick();key(a03Key,false);};
        a03Tick();
        auto a03Seed=std::make_unique<Save>(),a03Disk=std::make_unique<Save>();
        a03Check(screen==Screen::Title&&g.hasSave&&g.read(*a03Seed)&&a03Seed->chapter==4&&
            a03Seed->archiveFilmPending==ArchiveFilmFinish&&a03Seed->finalArc==127u&&!a03Seed->finalChoice&&
            bit(a03Seed->dead,CaptainId)&&a03Seed->crew==1u&&a03Seed->dawn==1023u&&
            (a03Seed->ending==1||a03Seed->ending==2)&&a03Seed->ending==a03Seed->dawnChoice,"Unexpected V78 seed");
        const bool a03Shared=a03Seed->ending==1;
        const int a03Choice=a03Shared?2:1;
        const auto a03Shot=[&](const std::string& a03Name){
            const auto a03File=a03Name+".png";
            r.snapshot((a03Proof/a03File).c_str());
            a03Events<<a03Name<<','<<a03Frame<<','<<a03FilmName()<<','<<cineTime<<','<<g.time
                     <<','<<g.saveRevision<<','<<g.s.finalArc<<','<<g.s.finalChoice<<','<<g.s.archiveFilmPending
                     <<','<<g.s.at.x<<','<<g.s.at.z<<','<<a03File<<'\n';
            a03Events.flush();a03Check(bool(a03Events),"Event stream failed");
            if(!g.talk.title.empty()){
                std::ofstream a03Out(a03Proof/(a03Name+".txt"),std::ios::binary);
                a03Out<<a03Utf8(g.talk.title+L"\n"+g.talk.body+L"\n"+g.talk.first+L"\n"+g.talk.second+L"\n");
                a03Out.flush();a03Check(bool(a03Out),"Dialogue evidence missing");
            }
        };
        const auto a03Commit=[&](const std::string& a03Name,unsigned a03Revision,int a03Pending,int a03Final,uint32_t a03Arc){
            const auto a03Match=[&](const Save& a03Data){
                return a03Data.chapter==4&&a03Data.finalArc==a03Arc&&a03Data.finalChoice==a03Final&&
                    a03Data.archiveFilmPending==a03Pending&&a03Data.dead==a03Seed->dead&&a03Data.dawn==a03Seed->dawn&&
                    a03Data.dawnChoice==a03Seed->dawnChoice&&a03Data.ending==a03Seed->ending&&a03Data.echo==a03Seed->echo&&
                    a03Data.side==a03Seed->side&&a03Data.archive==a03Seed->archive&&a03Data.crew==a03Seed->crew;
            };
            a03Check(g.saveRevision==a03Revision&&g.read(*a03Disk)&&a03Match(g.s)&&a03Match(g.checkpoint)&&
                     a03Match(*a03Disk)&&horizontal(g.checkpoint.at,a03Disk->at)<.01f,"Checkpoint or progression diverged");
            std::filesystem::copy_file(a03Save,a03Proof/(a03Name+".save"));
            a03Shot(a03Name);
        };
        const auto a03Film=[&](const std::string& a03Name,Cutscene a03Cut,UINT a03SkipKey,float a03SkipAt,float a03Handoff){
            a03Leg=a03Name;
            const float a03Time=g.time,a03Duration=duration();
            const V a03At=g.s.at;
            const auto a03Revision=g.saveRevision;
            const auto a03Pending=g.s.archiveFilmPending;
            a03Check(cinema==a03Cut&&cineTime==0.f&&a03SkipAt<a03Duration,"Missing cutscene entry");
            bool a03Used=false;
            for(int a03I=0;a03I<600&&cinema==a03Cut;++a03I){
                const float a03Prior=cineTime;
                if(a03I==4)key(a03F,true);
                if(a03I==8)key(a03F,false);
                if(a03SkipKey&&cineTime>=a03SkipAt){
                    a03Shot(a03Name+"-before-skip");a03Tap(a03SkipKey);a03Used=true;
                }else a03Tick();
                a03Check(g.time==a03Time&&length(g.s.at-a03At)<.0001f&&
                         std::abs(cineTime-a03Prior-a03Dt)<.0002f,"Cutscene advanced play or lost timing");
                if(cinema==a03Cut){
                    a03Check(!a03Used&&g.saveRevision==a03Revision&&g.s.archiveFilmPending==a03Pending,"Early save or ignored skip");
                    const auto a03Track=a03Cut==Cutscene::ArchiveFarewell?MusicCue::FirstHorn:
                        a03Cut==Cutscene::ArchiveFinish&&cineTime<ArchiveFinishPortrait?MusicCue::Key:MusicCue::Tomorrow;
                    a03Check(soundtrack()==a03Track,"Incorrect music routing");
                    if(a03Cut!=Cutscene::ArchiveFinish&&cineTime>=a03Handoff)
                        a03Check(!a03Lines&&r.usesPlayLayerDepth(),"Incomplete HUD handoff");
                    const auto a03Crossed=[&](float a03CueAt){return a03Prior<a03CueAt&&cineTime>=a03CueAt;};
                    if(a03Crossed(1.4f))a03Shot(a03Name+"-opening");
                    if(a03Crossed(a03Handoff-.10f))a03Shot(a03Name+"-last-caption");
                    if(a03Crossed(a03Handoff+.08f))a03Shot(a03Name+"-handoff");
                    if(a03Crossed(a03Duration-.046f))a03Shot(a03Name+"-last");
                    if(a03Cut==Cutscene::ArchiveEnding&&a03Crossed(ArchiveEndingResolve+.16f))a03Shot("key-resolved");
                    if(a03Cut==Cutscene::ArchiveEnding&&a03Crossed(ArchiveEndingCoast+.30f))a03Shot("original-coast");
                    if(a03Cut==Cutscene::ArchiveFarewell&&a03Crossed(ArchiveFarewellHorn-.08f))a03Shot(a03Name+"-pre-cue");
                    if(a03Cut==Cutscene::ArchiveFarewell&&a03Crossed(ArchiveFarewellHorn+.08f))a03Shot(a03Name+"-post-cue");
                }
            }
            a03Check(cinema==Cutscene::None&&soundtrack()==MusicCue::Tomorrow&&
                     (a03SkipKey?(a03Used&&cineTime<a03Duration):(cineTime>=a03Duration&&cineTime<a03Duration+a03Dt+.001f)),
                     "Playback did not hand back on time");
        };
        const auto a03Pages=[&](const std::string& a03Name){
            for(int a03N=0;a03N<18&&talkPage+1<talkPages;++a03N){
                const auto a03Old=talkPage;
                a03Tap(VK_NEXT);a03Check(talkPage==a03Old+1,"Page did not advance");
                a03Shot(a03Name+"-page-"+std::to_string(talkPage+1));
            }
            a03Check(talkPages>0&&talkPage+1==talkPages,"Incomplete pages");
        };
        const auto a03Walk=[&](const std::string& a03Name,V a03Goal){
            a03Leg=a03Name;
            const V a03Start=g.s.at;
            const float a03Time=g.time;
            for(int a03N=0;a03N<260&&horizontal(a03Goal,g.s.at)>.34f;++a03N){
                const V a03Delta=a03Goal-g.s.at;
                const float a03Angle=std::atan2(a03Delta.x,a03Delta.z)-g.yaw;
                const float a03X=std::sin(a03Angle),a03Z=std::cos(a03Angle);
                key(a03F,a03Z>.38268f);key(a03B,a03Z<-.38268f);key(a03L,a03X<-.38268f);key(a03R,a03X>.38268f);
                a03Tick();
                a03Check(g.talk.title.empty()&&cinema==Cutscene::None&&soundtrack()==MusicCue::Tomorrow,"Free control interrupted");
                if(!a03N){
                    a03Check(g.time>a03Time&&horizontal(g.s.at,a03Start)>.001f,"First steering frame lost");
                    a03Shot(a03Name+"-first-input");
                }
            }
            for(UINT a03Key:{a03F,a03B,a03L,a03R})key(a03Key,false);
            a03Tick();
            a03Check(horizontal(a03Goal,g.s.at)<.6f&&g.grounded&&g.talk.title.empty()&&cinema==Cutscene::None&&
                     r.usesPlayLayerDepth(),"Unreachable route point or missing camera");
        };
        a03Leg="continue";a03Tap(VK_RETURN);
        a03Check(!finishPreview&&horizontal(g.s.at,a03Seed->at)<.01f&&
            g.archiveFinish.source==a03Seed->archiveFilmFinish.source&&
            length(g.archiveFinish.hero-a03Seed->archiveFilmFinish.hero)<.001f&&
            length(g.archiveFinish.captain-a03Seed->archiveFilmFinish.captain)<.001f,"Restored staging mismatch");
        a03Commit("continued",0,ArchiveFilmFinish,0,127u);
        a03Film("finish",Cutscene::ArchiveFinish,skipA03?VK_ESCAPE:0,1.52f,ArchiveFinishHandoff);
        a03Commit("finish-return",1,0,0,127u);
        a03Walk("ring",g.locate(archiveStops()[4]));
        a03Check(g.target==&archiveStops()[4],"Ring target missing");
        a03Tap(a03E);
        a03Check(g.talk.first==L"结束重置"&&g.talk.second==L"交给众站共管","Unexpected key options");
        a03Commit("offer",1,0,0,127u);a03Pages("offer");
        a03Leg="decision";a03Tap(a03Shared?UINT('2'):UINT(VK_RETURN));
        a03Commit("decision",2,ArchiveFilmEnding,a03Choice,127u);
        a03Film("ending",Cutscene::ArchiveEnding,skipA03?VK_RETURN:0,ArchiveEndingCoast+.46f,ArchiveEndingHandoff);
        a03Check(g.talk.first==L"去海边听第一声船笛"&&g.talk.title==(a03Shared?L"第一次公开交接":L"明天无法重来"),
                 "Wrong receipt or skip consumed the confirmation");
        a03Commit("receipt",3,0,a03Choice,127u);
        a03Tick();a03Check(g.talk.first==L"去海边听第一声船笛","Receipt dismissed without input");
        a03Pages("receipt");a03Tap(VK_RETURN);
        a03Check(g.talk.title.empty()&&g.route()==&archiveStops()[7],"Wrong coastal objective");
        a03Walk("to-coast",g.locate(archiveStops()[7]));
        const auto a03OpenHorn=[&](bool a03Replay){
            a03Check(g.target==&archiveStops()[7]&&cinema==Cutscene::None&&g.talk.title.empty(),"Missing shore target");
            a03Tap(a03E);
            a03Check(g.talk.first==(a03Replay?L"重听第一声船笛":L"听第一声船笛")&&
                     g.talk.second==L"翻看各地回信","Unexpected coastal choices");
            a03Pages(a03Leg);
        };
        a03Leg="letters";a03OpenHorn(false);a03Shot("letters-offer");a03Tap('2');
        a03Check(g.talk.first==L"收起回信"&&cinema==Cutscene::None&&
            g.talk.body.find(a03Shared?L"第一次听证会":L"熔炉冷了")!=std::wstring::npos&&
            g.talk.body.find(a03Shared?L"停电日历":L"四十六站")!=std::wstring::npos&&
            g.talk.body.find(a03Shared?L"盐海岸边":L"来自盐海的广播")!=std::wstring::npos,"Regional reply mismatch");
        a03Commit("letters",3,0,a03Choice,127u);
        a03Pages("letters-read");a03Tap(VK_RETURN);a03Tick();
        a03Leg="listen";a03OpenHorn(false);a03Tap(VK_RETURN);
        a03Commit("listening",4,ArchiveFilmHorn,a03Choice,255u);
        a03Film("horn",Cutscene::ArchiveFarewell,skipA03?VK_ESCAPE:0,ArchiveFarewellHorn+.15f,ArchiveFarewellHandoff);
        a03Check(g.talk.title.empty()&&g.returnBoatAvailable()&&!g.route(),"Horn did not release the coast");
        a03Commit("horn-return",5,0,a03Choice,255u);
        a03Leg="free";
        const V a03Shore=g.s.at;
        a03Walk("first-free",{0.f,0.f,79.f});
        a03Check(horizontal(g.s.at,a03Shore)>3.f,"Failed to leave the shore");
        a03Commit("free",5,0,a03Choice,255u);
        a03Walk("back-to-coast",g.locate(archiveStops()[7]));
        a03Leg="repeat";a03OpenHorn(true);a03Tap(VK_RETURN);
        a03Commit("replay",5,0,a03Choice,255u);
        // The skip matrix also hits the exact frame that crosses the horn
        // cue. The full matrix instead exits the replay before any cue.
        a03Film("replay",Cutscene::ArchiveFarewell,VK_SPACE,skipA03?ArchiveFarewellHorn-a03Dt:.53f,ArchiveFarewellHandoff);
        a03Check(!g.archiveFarewellRequested&&g.talk.title.empty()&&!g.route(),"Replay not released");
        a03Commit("replay-return",5,0,a03Choice,255u);
        a03Walk("second-free",{0.f,0.f,79.f});
        for(int a03I=0;a03I<36;++a03I){
            a03Tick();
            a03Check(cinema==Cutscene::None&&g.talk.title.empty()&&soundtrack()==MusicCue::Tomorrow&&
                     r.usesPlayLayerDepth()&&!g.archiveFarewellRequested,"Stale cue or repeated handoff");
        }
        a03Commit("finished",5,0,a03Choice,255u);
        a03Trace.flush();a03Labels.flush();
        a03Check(bool(a03Trace)&&bool(a03Labels),"Incomplete evidence");
        observeA03Caption={};observeA03Coast={};observeA03Horn={};
        return 0;
    }catch(const std::exception& a03Ex){
        observeA03Caption={};observeA03Coast={};observeA03Horn={};
        std::ofstream(a03Proof/L"failure.txt")<<a03Ex.what()<<'\n';
        return 1;
    }catch(...){
        observeA03Caption={};observeA03Coast={};observeA03Horn={};
        std::ofstream(a03Proof/L"failure.txt")<<"Unknown A03 failure\n";
        return 1;
    }
}
