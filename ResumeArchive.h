{
    // Arrive from the prism tower, the upper station or a committed key choice.
    const Save a4Entry = g.s;
    const int a4Power = routeEast ? 2 : 1;
    const int a4Choice = routeEast ? 1 : 2;

    bRequire(screen == Screen::Play && !g.preview && a4Entry.hp > 0 && a4Entry.shipWindowSeen && a4Entry.shipWalkedAshore
        && a4Entry.order && a4Entry.reactor && bit(a4Entry.crew,0) && bit(a4Entry.dead,RegulatorId)
        && a4Entry.echo == (routeEast ? 11 : 7) && a4Entry.ending == a4Power && a4Entry.dawn == 1023u
        && a4Entry.dawnChoice == a4Power && !a4Entry.dawnFilmPending && !g.archivePassagePending,
        "Prism and coast decisions missing");
    constexpr float a4Dt = 1.f / 30.f;
    const UINT a4F = bindings.key(Control::Forward), a4B = bindings.key(Control::Back);
    const UINT a4L = bindings.key(Control::Left), a4R = bindings.key(Control::Right);
    const UINT a4Jump = bindings.key(Control::Jump), a4UseKey = bindings.key(Control::Interact);
    const UINT a4Attack = bindings.key(Control::Attack), a4Pulse = bindings.key(Control::Pulse);
    const UINT a4Parry = bindings.key(Control::Parry), a4Shield = bindings.key(Control::Shield);
    const UINT a4Trace = bindings.key(Control::Trace), a4Spell = bindings.key(Control::Spell);
    const auto a4Check = [&](){
        bRequire(screen == Screen::Play && !g.preview && !g.saveFailed && g.s.hp > 0.f
            && (g.s.chapter == 3 || g.s.chapter == 4), "Archive: campaign interrupted or player defeated");
        bRequire(g.s.echo == a4Entry.echo && g.s.ending == a4Entry.ending && g.s.crew == a4Entry.crew
            && g.s.dawn == a4Entry.dawn && g.s.dawnChoice == a4Power && g.s.side == a4Entry.side
            && g.s.archive == a4Entry.archive && g.s.reply == a4Entry.reply
            && (g.s.dead & a4Entry.dead) == a4Entry.dead && (!g.s.finalChoice || g.s.finalChoice == a4Choice),
            "Archive: earlier campaign state changed");
    };
    const auto a4Tick = [&](){ bTick(a4Dt); a4Check(); };
    const auto a4Tap = [&](UINT a4Code){ bTap(a4Code, a4Dt); a4Check(); };
    const auto a4Stop = [&](){
        for (const UINT a4Code : {a4F,a4B,a4L,a4R,a4Jump,a4Attack,a4Pulse,a4Parry,a4Shield,a4Trace,a4Spell})
            key(a4Code, false);
    };
    const auto a4Steer = [&](const V& a4Goal, float a4Radius, float a4Offset){
        const V a4Delta = a4Goal - g.s.at;
        const float a4Angle = wrap(std::atan2(a4Delta.x,a4Delta.z) - g.yaw) + a4Offset;
        const float a4X = std::sin(a4Angle), a4Z = std::cos(a4Angle);
        const bool a4Move = horizontal(g.s.at,a4Goal) > a4Radius;
        key(a4F,a4Move && a4Z > .38268f); key(a4B,a4Move && a4Z < -.38268f);
        key(a4R,a4Move && a4X > .38268f); key(a4L,a4Move && a4X < -.38268f);
    };
    const auto a4Walk = [&](float a4X, float a4Z){
        const V a4Goal{a4X,0,a4Z};
        int a4Stale = 0, a4Climb = 0;
        float a4Best = horizontal(g.s.at,a4Goal);
        for (int a4N=0; a4N<520; ++a4N){
            bRequire(g.talk.title.empty() && cinema == Cutscene::None, "Archive: unexpected interruption on foot");
            if (horizontal(g.s.at,a4Goal) < .24f){ a4Stop(); return; }
            if (a4Stale == 4 && g.grounded) a4Climb = 14;
            float a4Offset = 0.f;
            if (a4Stale >= 15){
                const int a4Cycle = (a4Stale-15)%80;
                if (a4Cycle < 12) a4Offset = PI*.5f;
                else if (a4Cycle >= 32 && a4Cycle < 59) a4Offset = -PI*.5f;
            }
            a4Steer(a4Goal,0.f,a4Offset);
            key(a4Jump,a4Climb > 0);
            if (a4Climb > 0) --a4Climb;
            a4Tick();
            const float a4Gap = horizontal(g.s.at,a4Goal);
            if (a4Gap < a4Best-.015f){ a4Best = a4Gap; a4Stale = 0; }
            else ++a4Stale;
        }
        a4Stop();
        bRequire(false,"Archive: waypoint unreachable");
    };
    const auto a4Settle = [&](){
        a4Stop(); a4Tick();
        for (int a4N=0; a4N<72 && !g.grounded; ++a4N) a4Tick();
        bRequire(g.grounded && g.talk.title.empty() && cinema == Cutscene::None, "Archive: unstable interaction");
    };
    // Keep the live dialogue text for route-to-route comparison, including optional lines.
    std::ofstream a4Text(bProof / L"archive-dialogue.txt",std::ios::binary);
    const auto a4Pages = [&](const std::string& a4Name){
        bRequire(!g.talk.title.empty() && talkPages > 0, "Archive: dialogue missing");
        const std::wstring a4Words = g.talk.title+L"\n"+g.talk.body+L"\n"+g.talk.first+L"\n"+g.talk.second+L"\n\n";
        const int a4Length = static_cast<int>(a4Words.size());
        const int a4Size = WideCharToMultiByte(CP_UTF8,0,a4Words.data(),a4Length,nullptr,0,nullptr,nullptr);
        bRequire(a4Size > 0, "Archive: empty dialogue record");
        std::string a4Utf8(static_cast<size_t>(a4Size),'\0');
        bRequire(WideCharToMultiByte(CP_UTF8,0,a4Words.data(),a4Length,a4Utf8.data(),a4Size,nullptr,nullptr) == a4Size,
            "Archive: dialogue encoding failed");
        a4Text << "[" << a4Name << "]\n" << a4Utf8 << std::flush;
        bRequire(a4Text.good(), "Archive: dialogue write failed");
        bMark("archive-"+a4Name);
        for (int a4N=0; a4N<16 && talkPage+1<talkPages; ++a4N){
            a4Tap(VK_NEXT);
            bMark("archive-"+a4Name+"-page-"+std::to_string(talkPage+1));
        }
        bRequire(talkPage+1 == talkPages, "Archive: dialogue truncated");
    };
    const auto a4Use = [&](const std::string& a4Name, const Stop& a4Site, const wchar_t* a4Label,
                           bool a4Second, bool a4Writes){
        a4Settle();
        bRequire(g.target == &a4Site,"Archive: unexpected interaction target");
        const auto a4Revision = g.saveRevision;
        a4Tap(a4UseKey);
        bRequire((a4Second ? g.talk.second : g.talk.first) == a4Label,"Archive: incorrect interaction option");
        a4Pages(a4Name+"-offer");
        bRequire(g.saveRevision == a4Revision,"Archive: early interaction commit");
        a4Tap(a4Second ? UINT('2') : UINT(VK_RETURN));
        bRequire(g.saveRevision == a4Revision+(a4Writes ? 1u : 0u),"Archive: incorrect interaction commit count");
        bMark("archive-"+a4Name+"-selected");
    };
    const auto a4Film = [&](const std::string& a4Name, Cutscene a4Movie, int a4Pending, float a4Duration){
        a4Stop();
        bRequire(cinema == a4Movie && cineTime < .05f && g.s.archiveFilmPending == a4Pending,
            "Archive: incorrect film handoff");
        bMark("archive-"+a4Name+"-begin");
        const auto a4Revision = g.saveRevision;
        int a4Frames = 0;
        while (a4Frames < 520 && cinema == a4Movie){
            const float a4Before = cineTime;
            a4Tick(); ++a4Frames;
            if (a4Movie == Cutscene::ArchiveFarewell && a4Before < ArchiveFarewellHorn && cineTime >= ArchiveFarewellHorn)
                bMark("archive-horn-cue");
            if (cinema == a4Movie)
                bRequire(g.saveRevision == a4Revision && g.s.archiveFilmPending == a4Pending,"Archive: early film commit");
        }
        const bool a4Lift = a4Movie == Cutscene::ArchiveLiftRide;
        bRequire(cinema == (a4Lift ? Cutscene::ArchiveArrival : Cutscene::None) && float(a4Frames)*a4Dt >= a4Duration-.001f
            && g.saveRevision == a4Revision+1u && g.s.archiveFilmPending == (a4Lift ? ArchiveFilmArrival : ArchiveFilmNone),
            "Archive: incomplete film or stale pending state");
        bMark("archive-"+a4Name+"-end");
    };

    const auto a4Combat = [&](int a4First, int a4Last, uint32_t a4Until){
        a4Stop();
        for (int a4N=0; a4N<1200 && cinema == Cutscene::None && !(g.s.finalArc & a4Until); ++a4N){
            bRequire(g.talk.title.empty(),"Archive: unexpected dialogue during combat");
            const Enemy* a4Nearest = nullptr;
            float a4Range = 10000.f;
            bool a4Threat = false;
            for (const auto& a4Foe : g.enemies){
                if (a4Foe.hp <= 0.f) continue;
                const float a4Gap = horizontal(g.s.at,a4Foe.at);
                if (a4Foe.charge > 0.f && a4Foe.charge < .18f && a4Gap < (a4Foe.id == CaptainId ? 10.5f : 3.25f))
                    a4Threat = true;
                if (a4Foe.id >= a4First && a4Foe.id <= a4Last && a4Gap < a4Range){
                    a4Nearest = &a4Foe; a4Range = a4Gap;
                }
            }
            if (!a4Nearest) break;
            a4Steer(a4Nearest->at,1.56f,0.f);
            key(a4Attack,a4Range < 3.30f && !g.captainShielded());
            key(a4Pulse,a4Range < 10.f && g.pulseDelay <= 0.f && !g.captainShielded());
            key(a4Parry,a4Threat && g.guardDelay <= 0.f);
            key(a4Shield,g.s.shield < 50.f && g.shieldDelay <= 0.f);
            const auto a4Dead = g.s.dead;
            const float a4Parried = g.defense.parryAt;
            a4Tick();
            key(a4Pulse,false); key(a4Shield,false); key(a4Parry,false);
            if (g.defense.parryAt != a4Parried) bMark("archive-parry");
            for (int a4Id=a4First; a4Id<=a4Last; ++a4Id)
                if (!bit(a4Dead,a4Id) && bit(g.s.dead,a4Id)) bMark("archive-defeated-"+std::to_string(a4Id));
        }
        a4Stop();
        if (a4Until) bRequire((g.s.finalArc & a4Until) != 0,"Archive: duel phase not reached");
        else for (int a4Id=a4First; a4Id<=a4Last; ++a4Id)
            bRequire(bit(g.s.dead,a4Id),"Archive: enemy still alive");
    };
    const auto& a4Sites = archiveStops();
    const auto a4Tower = [&](int a4Index){
        const bool a4East = a4Index == 1;
        bMark(a4East ? "archive-east-guards" : "archive-west-guards");
        const int a4First = 21+2*a4Index;
        a4Combat(a4First,a4First+1,0);
        bRequire(g.archiveMastActive(a4Index),"Archive: inactive mast");
        if (!a4East){
            const auto& a4Posts = archiveEchoPosts();
            for (int a4Try=0; a4Try<3 && !g.archiveMastReady(0); ++a4Try){
                a4Walk(a4Posts[0].x,a4Posts[0].z); a4Settle();
                for (int a4N=0; a4N<480 && (g.trace.state != TraceState::Idle || g.trace.cooldown > 0.f); ++a4N)
                    a4Tick();
                bRequire(onArchivePad(g.s.at,a4Posts[0]),"Archive: missed first echo post");
                a4Tap(a4Trace);
                bRequire(g.trace.state == TraceState::Recording,"Archive: trace did not start");
                bMark("archive-echo-record");
                a4Walk(a4Posts[1].x,a4Posts[1].z); a4Settle();
                bRequire(onArchivePad(g.s.at,a4Posts[1]),"Archive: missed second echo post");
                bMark("archive-echo-second");
                for (int a4N=0; a4N<170 && !g.archiveMastReady(0); ++a4N){
                    const auto a4Samples = g.archiveMast.echoSamples;
                    a4Tick();
                    if (a4Samples != g.archiveMast.echoSamples)
                        bMark("archive-echo-samples-"+std::to_string(g.archiveMast.echoSamples));
                }
            }
            a4Walk(-31,15);
        }else{
            const V a4Pad = archiveClockPad();
            for (int a4Try=0; a4Try<3; ++a4Try){
                a4Walk(a4Pad.x,a4Pad.z); a4Settle();
                bRequire(onArchivePad(g.s.at,a4Pad,1.55f),"Archive: missed clock pad");
                for (int a4N=0; a4N<460; ++a4N){
                    const float a4Phase = g.archiveMast.phase(g.time);
                    if (g.spellDelay <= 0.f && g.archiveMast.remaining(g.time) <= 0.f && a4Phase > .39f && a4Phase < .56f)
                        break;
                    a4Tick();
                }
                a4Tap(a4Spell);
                bMark("archive-clock-cast");
                if (!g.archiveMastReady(1)) continue;
                a4Walk(31,28); a4Settle();
                if (g.archiveMast.remaining(g.time) > .20f) break;
            }
        }
        bRequire(g.archiveMastReady(a4Index),"Archive: mast puzzle unresolved");
        a4Use(a4East ? "east" : "west",a4Sites[2+a4Index],L"把证词写入控制环",false,true);
        bRequire((g.s.finalArc & (a4East ? ArchiveEast : ArchiveWest)) != 0,"Archive: mast submission missing");
    };

    if(rbAllocation){
        bRequire(cinema==Cutscene::None && g.talk.title.empty() && a4Entry.chapter==3 &&
                 !a4Entry.finalArc && !a4Entry.finalChoice && !a4Entry.archiveFilmPending,"Unexpected tower departure");
        bMark("archive-prism-exit");
        a4Walk(ArchiveLiftLower.x,ArchiveLiftLower.z);
        a4Use("board",dawnStops()[9],L"登上零号升降梯",false,true);
        a4Film("lift",Cutscene::ArchiveLiftRide,ArchiveFilmNone,ArchiveLiftDuration);
        bRequire(g.s.chapter == 4 && !g.archivePassagePending,"Archive: lift did not reach the upper station");
    }else if(rbArchive){
        bRequire(g.s.chapter==4&&!g.s.finalArc&&!g.s.finalChoice&&g.s.archiveFilmPending==ArchiveFilmArrival,
                 "Arrival did not survive restart");
        a4Film("arrival",Cutscene::ArchiveArrival,ArchiveFilmArrival,ArchiveArrivalDuration);
        bRequire(g.talk.first == L"走向候船厅","Archive: introduction missing");
        a4Pages("intro"); a4Tap(VK_RETURN); a4Tick();
        a4Walk(-5,-11);
        a4Use("docket",a4Sites[1],L"查阅配电回执",true,false);
        const auto a4ReceiptRevision = g.saveRevision;
        bRequire(g.talk.title == archiveDocket(a4Power).title && g.talk.first == L"回到招领柜","Archive: wrong docket");
        a4Pages("docket-reading"); a4Tap(VK_RETURN);
        bRequire(g.talk.first == L"亲手拆开信封" && !g.s.finalArc && g.saveRevision == a4ReceiptRevision,
            "Archive: docket changed envelope state");
        a4Pages("consent"); a4Tap(VK_RETURN);
        bRequire(g.s.finalArc == ArchiveConsent && g.saveRevision == a4ReceiptRevision+1u,"Archive: no consent checkpoint");
        a4Film("signature",Cutscene::ArchiveSignature,ArchiveFilmSignature,ArchiveSignatureDuration);

        const int a4FirstMast = routeEast ? 1 : 0;
        a4Walk(0,0); a4Tower(a4FirstMast);
        bRequire(cinema == Cutscene::None && (g.s.finalArc & ArchiveMasts) == (routeEast ? ArchiveEast : ArchiveWest),
            "Archive: incorrect first mast or early merge");
        a4Walk(0,21); a4Tower(1-a4FirstMast);
        bRequire((g.s.finalArc & ArchiveMasts) == ArchiveMasts,"Archive: missing mast");
        a4Film(routeEast ? "merge-west" : "merge-east",Cutscene::ArchiveConfluence,
            routeEast ? ArchiveFilmWest : ArchiveFilmEast,ArchiveConfluenceDuration);
        const auto& a4Path = archiveConduits()[1-a4FirstMast];
        for (size_t a4I=1; a4I<a4Path.size(); ++a4I) a4Walk(a4Path[a4I].x,a4Path[a4I].z);
        a4Use("challenge",a4Sites[4],L"带原件对质",false,true);
        a4Film("duel",Cutscene::ArchiveDuel,ArchiveFilmDuel,ArchiveDuelDuration);
        a4Combat(CaptainId,CaptainId,ArchiveSeal);
        bRequire(g.captainShielded(),"Archive: mirror shield missing");
        bMark("archive-mirror-shield");
        const float a4PreCounter = g.defense.parryAt;
        a4Combat(CaptainId,CaptainId,ArchiveBroken);
        bRequire(!g.captainShielded() && g.defense.parryAt != a4PreCounter,"Archive: mirror counter missing");
        bMark("archive-mirror-break");
        a4Combat(CaptainId,CaptainId,ArchiveLast);
        a4Film("overload",Cutscene::ArchiveClimax,ArchiveFilmOverload,ArchiveClimaxDuration);
        a4Combat(CaptainId,CaptainId,0);
        a4Film("finish",Cutscene::ArchiveFinish,ArchiveFilmFinish,ArchiveFinishDuration);
        bRequire(!g.s.finalChoice,"Archive: premature key decision");

        a4Walk(0,67);
        a4Use("key",a4Sites[4],routeEast ? L"结束重置" : L"交给众站共管",!routeEast,true);
        bRequire(g.s.finalChoice==a4Choice&&g.s.archiveFilmPending==ArchiveFilmEnding&&cinema==Cutscene::ArchiveEnding,
                 "Archive choice not pending on exit");
    }else{
        bRequire(rbKey&&g.s.chapter==4&&g.s.finalChoice==a4Choice&&g.s.archiveFilmPending==ArchiveFilmEnding,
                 "Archive choice did not survive restart");
        a4Film("ending",Cutscene::ArchiveEnding,ArchiveFilmEnding,ArchiveEndingDuration);
        bRequire(g.s.finalChoice == a4Choice && g.talk.first == L"去海边听第一声船笛"
            && g.talk.title == (routeEast ? L"明天无法重来" : L"第一次公开交接"),"Archive: wrong key decision receipt");
        a4Pages(routeEast ? "key-1" : "key-2"); a4Tap(VK_RETURN); a4Tick();
        a4Walk(0,83);
        a4Use("letters",a4Sites[7],L"翻看各地回信",true,false);
        bRequire(g.talk.first == L"收起回信" && !(g.s.finalArc & ArchiveEpilogueSeen),"Archive: early epilogue");
        a4Pages("letters-reading");
        const auto a4Contains = [&](const wchar_t* a4Line){ return g.talk.body.find(a4Line) != std::wstring::npos; };
        bRequire(a4Contains(routeEast ? L"熔炉冷了" : L"第一次听证会")
            && a4Contains(routeEast ? L"来自盐海的广播" : L"盐海岸边")
            && a4Contains(routeEast ? L"四十六站又报" : L"三楼的窗开着"),
            "Archive: epilogue letters disagree with earlier choices");
        bMark("archive-letters-verified");
        a4Tap(VK_RETURN); a4Tick();
        a4Use("listen",a4Sites[7],L"听第一声船笛",false,true);
        a4Film("horn",Cutscene::ArchiveFarewell,ArchiveFilmHorn,ArchiveFarewellDuration);
        const V a4Coast = g.s.at;
        const auto a4HornRevision = g.saveRevision;
        bMark("archive-free-start");
        a4Walk(0,79); a4Settle();
        bRequire(horizontal(g.s.at,a4Coast) > 3.f && g.s.chapter == 4 && g.returnBoatAvailable()
            && g.s.finalArc == 255u && g.s.finalChoice == a4Choice && bit(g.s.dead,CaptainId)
            && !g.s.archiveFilmPending && !g.archivePassagePending && g.saveRevision == a4HornRevision,
            "Archive: free movement or final campaign state missing");
        bMark("archive-free-moved");
    }
}
