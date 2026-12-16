    // Include in Desktop's public section, behind the isolated test entry only.
    int verifyCameraA04(const std::filesystem::path& a4Root,std::wstring_view a4Mode){
        const bool a4Fresh=a4Mode==L"fresh",a4Sea=a4Mode==L"shore";
        if((!a4Fresh&&!a4Sea&&a4Mode!=L"watch")||win||screen!=Screen::Title||!g.savePath.empty()||
           r.width!=1280u||r.height!=720u||a4Root.filename().wstring()!=a4Mode)return 2;
        const auto a4Proof=a4Root/L"proof";
        if(!std::filesystem::create_directory(a4Proof))return 2;
        std::ofstream a4F(a4Proof/L"frames.csv"),a4M(a4Proof/L"events.csv"),a4A(a4Proof/L"actors.csv");
        for(auto* a4Out:{&a4F,&a4M,&a4A}){
            a4Out->exceptions(std::ios::failbit|std::ios::badbit);
            *a4Out<<std::setprecision(10);
        }
        a4F<<"frame,leg,keys,click,mx,my,play,cinema,dialog,guide,watch,assist,crew,dead,hp,shield,revision,failed,preview,"
              "chapter,deck,grounded,x,y,z,wx,wy,wz,yaw,pitch,meet,duel,target,enemy_x,enemy_z,enemy_hp,charge,parry,"
              "sample,reset,c,l,r,arm,hard,span,fov,ex,ey,ez,px,py,pz,ax,ay,az,dx,dy,dz,sx,sy,sz,depth,drawn,site,side,time,"
              "reactor89,convoy89,tail_slot89,tail89,convoyRoom89,nominal_world_z89,sideMemory89,counter89,release89\n";
        a4M<<"event,frame,shot\n";
        a4A<<"frame,id,listed,deck,x,y,z,submitted,hidden,opacity,foot_x,foot_y,foot_z,body,px,py,slab,terrain\n";
        const UINT a4Fwd=bindings.key(Control::Forward),a4Back=bindings.key(Control::Back);
        const UINT a4L=bindings.key(Control::Left),a4R=bindings.key(Control::Right);
        const UINT a4E=bindings.key(Control::Interact),a4Q=bindings.key(Control::Pulse);
        const UINT a4Block=bindings.key(Control::Parry);
        const UINT a4Keys[]={a4Fwd,a4Back,a4L,a4R,VK_LEFT,VK_RIGHT,a4E,a4Q,a4Block,VK_RETURN,VK_NEXT,'2',VK_ESCAPE};
        std::ofstream a4KeyFile(a4Proof/L"keys.csv");
        a4KeyFile<<"bit,vk\n";
        for(unsigned a4I=0;a4I<std::size(a4Keys);++a4I)a4KeyFile<<a4I<<','<<a4Keys[a4I]<<'\n';
        a4KeyFile.close();
        if(!a4KeyFile)return 2;
        int a4N=0;
        bool a4Click=false;
        const char* a4Leg="title";
        const auto a4Mark=[&](const char* a4Name){
            const std::string a4Pic=std::to_string(a4N)+"-"+a4Name+".png";
            a4M<<a4Name<<','<<a4N<<','<<a4Pic<<'\n';
            a4M.flush();a4F.flush();a4A.flush();
            r.snapshot((a4Proof/a4Pic).c_str());
        };
        const auto a4Check=[&](bool a4Ok,const char* a4Reason){
            if(a4Ok)return;
            std::ofstream(a4Proof/L"failure.txt")<<a4Reason<<" frame "<<a4N<<" leg "<<a4Leg<<'\n';
            if(a4N)a4Mark("failure");
            throw std::runtime_error(a4Reason);
        };
        g.savePath=a4Root/L"isolated.save";
        refreshContinueCard();
        v80InspectCamera=true;
        const auto a4Tick=[&](){
            unsigned a4Mask=0;
            for(unsigned a4I=0;a4I<std::size(a4Keys);++a4I)if(held[a4Keys[a4I]])a4Mask|=1u<<a4I;
            v80Fov=0.f; // Only invalidate telemetry. Do not touch the lens, actors, clock or world.
            frame(1.f/30.f);++a4N;
            const bool a4Live=screen==Screen::Play&&cinema==Cutscene::None&&v80Fov>0.f;
            const auto a4Vec=[&](V a4V){a4F<<','<<a4V.x<<','<<a4V.y<<','<<a4V.z;};
            int a4Site=-1;
            if(g.s.chapter==1){
                for(size_t a4K=0;a4K<flightStops().size();++a4K)
                    if(g.target==&flightStops()[a4K])a4Site=int(a4K);
            }else if(g.target==&shoreRadioStops()[0])a4Site=100;
            a4F<<a4N<<','<<a4Leg<<','<<a4Mask<<','<<a4Click<<','<<mouse.x<<','<<mouse.y
               <<','<<(screen==Screen::Play)<<','<<(cinema!=Cutscene::None)<<','<<!g.talk.title.empty()
               <<','<<flActive<<','<<flWatchLive<<','<<g.firstWatch<<','<<g.s.crew<<','<<g.s.dead<<','<<g.s.hp
               <<','<<g.s.shield<<','<<g.saveRevision<<','<<g.saveFailed<<','<<g.preview<<','<<g.s.chapter
               <<','<<int(g.s.shipDeck)<<','<<g.grounded;
            a4Vec(g.s.at);a4Vec(g.worldPlayerAt());
            a4F<<','<<g.yaw<<','<<g.pitch<<','<<flMeetBlend<<','<<flDuelBlend<<','<<flDuelTarget;
            const Enemy* a4Enemy=nullptr;
            for(const auto& a4Unit:g.enemies)if(a4Unit.id==2)a4Enemy=&a4Unit;
            if(a4Enemy)a4F<<','<<a4Enemy->at.x<<','<<a4Enemy->at.z<<','<<a4Enemy->hp<<','<<a4Enemy->charge;
            else a4F<<",,,,";
            a4F<<','<<g.defense.parryAt<<','<<a4Live;
            if(a4Live){
                a4F<<','<<v80CameraReset<<','<<v80CenterClear<<','<<v80LeftClear<<','<<v80RightClear<<','<<v84ArmClear
                   <<','<<v80HardCut<<','<<horizontal(eye,v80Pivot)<<','<<v80Fov;
                const auto a4World=[&](V a4Point){return g.s.chapter==1?flightToWorld(a4Point):a4Point;};
                a4Vec(a4World(eye));a4Vec(a4World(v80Pivot));a4Vec(a4World(v80Aim));
                a4Vec(a4World(v80Desired));a4Vec(a4World(v80Supported));
                a4F<<','<<r.usesPlayLayerDepth()<<','<<r.drewPlayerInWorld();
                std::array<bool,4> a4Listed{};
                std::array<V,4> a4Feet{};
                g.forFlightFollowers([&](int a4Id,V a4At){
                    if(a4Id>=0&&a4Id<4){a4Listed[a4Id]=true;a4Feet[a4Id]=a4At;}
                });
                for(int a4Id=-1;a4Id<4;++a4Id){
                    const auto& a4Model=r.actorFooting(a4Id);
                    const bool a4Here=a4Id<0||a4Listed[a4Id];
                    const V a4At=a4Id<0?g.s.at:a4Feet[a4Id];
                    float a4X=0,a4Y=0;
                    const bool a4Visible=a4Here&&r.project(a4At+V{0,1.1f,0},a4X,a4Y)&&
                        a4X>=0&&a4X<1280.f&&a4Y>=0&&a4Y<720.f;
                    a4A<<a4N<<','<<a4Id<<','<<a4Here<<','<<int(a4Id<0?g.s.shipDeck:g.followerDeck[a4Id])
                       <<','<<a4At.x<<','<<a4At.y<<','<<a4At.z<<','<<a4Model.submitted<<','<<a4Model.occluded
                       <<','<<a4Model.opacity<<','<<a4Model.foot.x<<','<<a4Model.foot.y<<','<<a4Model.foot.z
                       <<','<<a4Visible<<','<<a4X<<','<<a4Y<<','<<(a4Here&&r.deckOccludesLayer(a4At,1.1f))
                       <<','<<(a4Here&&r.groundOccludes(a4At,1.1f))<<'\n';
                }
            }else for(int a4I=0;a4I<25;++a4I)a4F<<',';
            a4F<<','<<a4Site<<','<<g.s.side<<','<<g.time;
            if(a4Live){
                a4F<<','<<g.s.reactor<<','<<v89Convoy.active<<','<<v89Convoy.slot
                   <<','<<v89Convoy.tail<<','<<v89Convoy.room<<',';
                if(v89Convoy.active)a4F<<v89Convoy.nominalZ;
                a4F<<','<<v89SideMemory<<','<<v89Counter<<','<<v89Release;
            }else a4F<<",,,,,,,,,";
            a4F<<'\n';
            a4Click=false;
            a4Check(a4N<5500&&!g.preview&&!g.saveFailed&&(a4N==1||
                ((screen==Screen::Play||screen==Screen::Pause)&&g.s.hp>0.f&&!g.aboardRecall())),"Campaign interrupted");
        };
        const auto a4Idle=[&](int a4Ticks){for(int a4I=0;a4I<a4Ticks;++a4I)a4Tick();};
        const auto a4Tap=[&](UINT a4Code){key(a4Code,true);a4Tick();key(a4Code,false);};
        const auto a4Release=[&](){for(UINT a4Code:a4Keys)key(a4Code,false);};
        const auto a4Free=[&](){return screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty();};
        const auto a4Confirm=[&](bool a4Second=false){
            a4Check(!g.talk.title.empty()&&(!a4Second||!g.talk.second.empty()),"Missing dialogue choice");
            for(int a4I=0;a4I<16&&talkPage+1<talkPages;++a4I)a4Tap(VK_NEXT);
            a4Check(talkPage+1==talkPages,"Page navigation failed");
            a4Tap(a4Second?UINT('2'):UINT(VK_RETURN));
        };
        const auto a4Face=[&](float a4Yaw){
            for(int a4I=0;a4I<90;++a4I){
                const float a4Turn=wrap(a4Yaw-g.yaw);
                if(std::abs(a4Turn)<=.035f){a4Release();return;}
                key(VK_LEFT,a4Turn<0);key(VK_RIGHT,a4Turn>0);a4Tick();
            }
            a4Check(false,"Camera turn stalled");
        };
        const auto a4Walk=[&](float a4X,float a4Z,bool a4Cross=false){
            const V a4Goal{a4X,0,a4Z};
            for(int a4I=0;a4I<230;++a4I){
                a4Check(a4Free(),"Walking blocked by an unexpected screen");
                const V a4Delta=a4Goal-(a4Cross?g.worldPlayerAt():g.s.at);
                if(horizontal(a4Delta,V{})<.20f){a4Release();return;}
                const float a4Angle=wrap(std::atan2(a4Delta.x,a4Delta.z)-g.yaw);
                const float a4DX=std::sin(a4Angle),a4DZ=std::cos(a4Angle);
                key(a4L,a4DX<-.38268f);key(a4R,a4DX>.38268f);
                key(a4Fwd,a4DZ>.38268f);key(a4Back,a4DZ<-.38268f);a4Tick();
            }
            a4Check(false,"Waypoint not reached");
        };
        const auto a4Pair=[&](float a4X,float a4Z,const char* a4Name,ShipDeck a4Level,bool a4Cross=false){
            a4Walk(a4X,a4Z,a4Cross);a4Idle(8);
            a4Check(a4Free()&&g.grounded&&v80Fov>0.f&&g.s.shipDeck==a4Level,"Wrong surface or camera");
            a4Mark(a4Name);
        };
        a4Tick();
        a4Check(screen==Screen::Title&&g.hasSave!=a4Fresh&&!buttons.empty(),"Unexpected title state");
        const auto a4Disk=std::make_unique<Save>();
        if(!a4Fresh)a4Check(g.read(*a4Disk)&&a4Disk->chapter==1&&(a4Sea?
            a4Disk->crew==255&&a4Disk->shipWalkedAshore&&a4Disk->shipDeck==ShipDeck::Ramp&&a4Disk->finalChoice==2:
            a4Disk->crew==1&&!a4Disk->order&&!a4Disk->reactor&&!(a4Disk->dead&28u)),"Unexpected historical source");
        a4Leg="entry";a4Tap(VK_RETURN);
        if(a4Fresh){
            a4Check(cinema==Cutscene::Opening,"Opening missing");
            for(int a4I=0;a4I<1500&&cinema==Cutscene::Opening;++a4I)a4Tick();
            for(int a4I=1;a4I<=6;++a4I){
                a4Check(flVoicePage==a4I,"Wristband event missing");
                a4Confirm();a4Tick();
            }
            a4Check(a4Free()&&flActive&&wakeStage()==0,"Wake tutorial missing");
            a4Leg="meeting";
            const V a4Lin=g.locate(flightStops()[0])-g.s.at;
            a4Face(std::atan2(a4Lin.x,a4Lin.z));
            a4Check(flLook,"Look cue failed");
            key(a4Fwd,true);
            for(int a4I=0;a4I<60&&!flMove;++a4I)a4Tick();
            a4Release();a4Check(flMove&&wakeStage()==2,"Walk cue failed");
            a4Tap(a4Q);
            for(int a4I=0;a4I<90&&!flReply;++a4I)a4Tick();
            a4Check(flEcho&&flReply,"Reply missing");a4Confirm();a4Tick();
            key(a4Fwd,true);
            for(int a4I=0;a4I<150&&!wakeNearLin()&&a4Free();++a4I)a4Tick();
            a4Release();a4Idle(12);
            a4Check(flActive&&wakeNearLin()&&g.target==&flightStops()[0],"Wrong recruit");
            a4Mark("meet-before");a4Tap(a4E);a4Idle(8);a4Mark("meet-dialog");
            a4Check(g.talk.title==flightStops()[0].title&&!(g.s.crew&1),"Recruit interaction missing");
            a4Confirm();a4Tick();
            a4Check((g.s.crew&1)&&g.talk.alternate&&!flActive,"Practice offer missing");
            a4Confirm(true);a4Idle(44);a4Mark("meet-after");
            a4Check(a4Free()&&!wakeRunning()&&g.read(*a4Disk)&&(a4Disk->crew&1),"Recruitment not saved");
            a4Face(0.f);
        }else{
            a4Check(a4Free()&&horizontal(g.s.at,a4Disk->at)<.01f&&g.s.crew==a4Disk->crew&&
                g.s.dead==a4Disk->dead&&g.s.shipDeck==a4Disk->shipDeck&&!flWatchLive&&!g.saveRevision,"Continue mismatch");
        }
        constexpr auto a4Low=ShipDeck::Lower,a4Ramp=ShipDeck::Ramp,a4High=ShipDeck::Lookout;
        a4Leg="climb";
        if(!a4Sea){a4Walk(0,-18);a4Walk(0,-27.4f);a4Walk(-6.9f,-27.4f);}
        a4Walk(-6.9f,-15.2f);
        a4Pair(0,-13,"out-upper",a4High);
        a4Leg="descent";a4Walk(-6.9f,-15.2f);
        a4Pair(-6.9f,-22,"out-ramp",a4Ramp);
        a4Walk(-6.9f,-27.4f);
        a4Pair(0,-27.4f,"out-foot",a4Low);
        a4Leg="aisle";
        a4Pair(0,-13,"out-under",a4Low);
        a4Pair(0,-8.45f,"out-neck",a4Low);
        if(!a4Sea){
            const auto a4Hint=[&](bool a4Enable){
                a4Check(flOnDeck()&&g.s.at.z>=-9.f&&(g.s.dead&28u)!=28u,"Practice menu would shadow hint");
                a4Tap(VK_ESCAPE);
                a4Check(screen==Screen::Pause&&buttons.size()>=5u,"Pause action missing");
                const auto a4Btn=buttons[3];
                position(int(a4Btn.x+a4Btn.w*.5f),int(a4Btn.y+a4Btn.h*.5f));click();a4Click=true;a4Tick();
                a4Check(a4Free()&&g.firstWatch==a4Enable&&flWatchLive==a4Enable,"Watch toggle failed");
            };
            a4Leg="watch-on";a4Hint(true);a4Mark("watch-on");
            a4Leg="duel";a4Walk(0,-2.65f);
            const auto a4StartParry=g.defense.parryAt;
            bool a4Focused=false;
            for(int a4I=0;a4I<250&&g.defense.parryAt<=a4StartParry;++a4I){
                const Enemy* a4Sentry=nullptr;
                for(const auto& a4Unit:g.enemies)if(a4Unit.id==2&&a4Unit.hp>0.f)a4Sentry=&a4Unit;
                a4Check(a4Free()&&a4Sentry&&!g.watchSentryWaiting(*a4Sentry),"First sentry unavailable");
                const V a4D=a4Sentry->at-g.s.at;
                const float a4Turn=wrap(std::atan2(a4D.x,a4D.z)-g.yaw);
                key(VK_LEFT,a4Turn<-.035f);key(VK_RIGHT,a4Turn>.035f);
                key(a4Block,a4Sentry->charge>0.f&&a4Sentry->charge<=Game::watchGold&&a4Sentry->stun<=0.f&&
                    horizontal(a4Sentry->at,g.s.at)<3.2f&&g.guardDelay<=0.f);
                a4Tick();key(a4Block,false);
                if(!a4Focused&&flDuelTarget==2&&flDuelBlend>.5f){a4Focused=true;a4Mark("duel-enter");}
            }
            a4Release();
            a4Check(a4Focused&&g.defense.parryAt>a4StartParry&&(g.s.dead&28u)==0u,"No live focused parry");
            a4Mark("duel-parry");
            if(!a4Fresh){a4Leg="watch-off";a4Hint(false);a4Mark("watch-off");}
            a4Leg="retreat";a4Walk(0,-6.6f);a4Face(0.f);
            a4Idle(50);a4Mark("duel-exit");
        }else{
            a4Leg="bow";
            a4Pair(0,-3.7f,"out-bay",a4Low);a4Walk(.48f,9.35f);
            a4Pair(.48f,13.65f,"out-throat",a4Low);a4Walk(.48f,21.8f);
            a4Pair(0,33,"out-bow",a4Low);a4Walk(0,39.35f);
            a4Leg="gangway-out";a4Pair(0,-64,"out-gangway",a4Low,true);
            a4Check(g.s.chapter==2&&g.gangwayAt(g.s.at.x,g.s.at.z),"Did not leave ship");
            a4Walk(0,-55);a4Pair(0,-52.25f,"out-landing",a4Low);
            a4Leg="shore";
            constexpr float a4Trail[]={-50.8f,-47.2f,-43.f,-39.f,-34.2f,-29.2f};
            for(float a4Z:a4Trail)a4Walk(shoreLandingTrailCenter(a4Z),a4Z);
            a4Pair(RadioPathFork.x,RadioPathFork.z,"radio-before",a4Low);
            a4Check(g.target==&shoreRadioStops()[0],"Radio target missing");
            a4Tap(a4E);a4Idle(12);a4Mark("radio-dialog");
            a4Check(g.talk.title==shoreRadioStops()[0].title,"Radio dialogue missing");
            a4Confirm();a4Idle(40);a4Mark("radio-after");
            a4Check(a4Free()&&(g.s.side&ShoreRadioStarted),"Radio handback failed");
            a4Leg="gangway-in";
            for(size_t a4I=std::size(a4Trail);a4I>0;--a4I)a4Walk(shoreLandingTrailCenter(a4Trail[a4I-1]),a4Trail[a4I-1]);
            a4Pair(0,-52.25f,"in-landing",a4Low);a4Walk(0,-55);
            a4Pair(0,-64,"in-gangway",a4Low);a4Walk(0,-70.4f,true);
            a4Check(g.s.chapter==1&&!g.aboardRecall(),"Not ordinary boarding");
            a4Leg="bow-in";a4Pair(0,33,"in-bow",a4Low);a4Walk(.48f,21.8f);
            a4Pair(.48f,13.65f,"in-throat",a4Low);a4Walk(.48f,9.35f);
            a4Pair(0,-3.7f,"in-bay",a4Low);
        }
        a4Leg="aisle-in";
        a4Pair(0,-8.45f,"in-neck",a4Low);a4Pair(0,-13,"in-under",a4Low);
        a4Pair(0,-27.4f,"in-foot",a4Low);a4Walk(-6.9f,-27.4f);
        a4Leg="climb-in";
        a4Pair(-6.9f,-22,"in-ramp",a4Ramp);a4Walk(-6.9f,-15.2f);
        a4Pair(0,-13,"in-upper",a4High);a4Idle(50);
        a4Check(a4Free()&&g.read(*a4Disk)&&a4Disk->chapter==1&&a4Disk->crew==g.s.crew&&
            !g.firstWatch&&!flWatchLive&&!wakeRunning(),"Final checkpoint or camera state invalid");
        a4Mark("complete");
        a4F.close();a4M.close();a4A.close();
        return 0;
    }
