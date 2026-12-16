// Included in Desktop. The shared hidden window never receives physical input.
    int auditInputV87(const std::filesystem::path& root87,const std::filesystem::path& copy87,
                      const UINT& hostW,const UINT& hostH){
        const auto proof87=root87/L"proof";
        if(!win||interactive||pollController||audio.focusTape.observe||!g.savePath.empty()||
           screen!=Screen::Title||copy87!=root87/L"isolated.save"||!std::filesystem::create_directory(proof87))return 2;
        const auto need87=[&](bool valid87,const char* why87){
            if(valid87)return;
            std::ofstream(proof87/L"error.txt")<<why87<<'\n';
            throw std::runtime_error(why87);
        };
        g.savePath=copy87;refreshContinueCard();loadMenuPreferences();
        Save seed87{};
        const bool letters87=root87.filename()==L"archive";
        need87(g.hasSave&&g.read(seed87)&&seed87.chapter==(letters87?4:3)&&
               bindings.keys==DefaultKeys&&bindings.pads==DefaultPad,"Invalid isolated checkpoint or controls");
        // Invalid or absent bindings must never address a key array, change a real profile or alias a live action.
        ControlBindings trial87;
        unsigned checked87=0;
        for(int id87=0;id87<ControlCount;++id87){
            const auto action87=Control(id87);
            need87(trial87.key(action87)==DefaultKeys[id87]&&
                trial87.pad(action87)==(id87<FirstPadControl?0u:DefaultPad[id87-FirstPadControl]),"Default routing");
            for(UINT raw87:{0u,256u,0xffffffffu}){
                trial87.rebindKey(id87,raw87);
                trial87.rebindPad(id87,raw87==256u?3u:raw87);
                need87(trial87.keys==DefaultKeys&&trial87.pads==DefaultPad,"Invalid binding changed routing");
                auto broken87=trial87;
                broken87.keys[id87]=raw87;
                if(id87>=FirstPadControl)broken87.pads[id87-FirstPadControl]=raw87==256u?3u:raw87;
                need87(!broken87.key(action87)&&!broken87.pad(action87),"Invalid binding exposed");
                ++checked87;
            }
        }
        for(int bad87:{-1,ControlCount}){
            trial87.rebindKey(bad87,'Q');trial87.rebindPad(bad87,PadButton::A);
            need87(!trial87.key(Control(bad87))&&!trial87.pad(Control(bad87))&&
                trial87.keys==DefaultKeys&&trial87.pads==DefaultPad,"Invalid action routed");
            ++checked87;
        }
        std::ofstream log87(proof87/L"events.csv");
        log87.exceptions(std::ios::badbit|std::ios::failbit);
        log87<<std::setprecision(10)<<"frame,event,width,height,visible,active,chapter,screen,vk,click,raw,pressed,pad,keyboard,"
            "focus,count,pane,capture,attack_key,attack_pad,blocked_key,blocked_pad,attack_held,blade,buffer,swing,time,shield,"
            "dialog,chars,page,pages,anchor,revision,failed,preview,cinema,invalid_checks,x,z,"
            "key_edge,one_held,one_edge,enter_edge,prior_edge,next_edge,first,last,mouse_x,mouse_y\n";
        static WORD sample87=0;
        static DWORD reads87=0;
        sample87=0;reads87=0;
        controller=Gamepad(+[](DWORD slot87,XINPUT_STATE* result87)->DWORD{
            if(slot87!=0)return ERROR_DEVICE_NOT_CONNECTED;
            *result87={};result87->dwPacketNumber=++reads87;
            result87->Gamepad.wButtons=sample87;return ERROR_SUCCESS;
        });
        pollController=true;
        int number87=0;
        const auto tick87=[&](const char* tag87,UINT vk87=0,int clicked87=-1){
            need87(!IsWindowVisible(win)&&GetActiveWindow()!=win&&GetFocus()!=win&&!captured&&!interactive,
                   "Input isolation lost");
            r.resize(hostW,hostH);
            const bool vkEdge88=vk87&&vk87<edge.size()&&edge[vk87];
            const bool one88=held['1'],oneEdge88=edge['1'],enter88=edge[VK_RETURN];
            const bool prior88=edge[VK_PRIOR],next88=edge[VK_NEXT];
            frame(1.f/30.f);
            const bool reading88=!g.talk.title.empty();
            const size_t first88=reading88?readingOffsets.at(talkFirstVisible):0;
            const size_t last88=!reading88?0:talkLastVisible<readingOffsets.size()?
                readingOffsets[talkLastVisible]:g.talk.body.size();
            const char* scene87=screen==Screen::Title?"title":screen==Screen::Play?"play":
                screen==Screen::Pause?"pause":screen==Screen::Settings?"settings":screen==Screen::Bindings?"bindings":"other";
            const auto attack87=bindings.key(Control::Attack);
            log87<<++number87<<','<<tag87<<','<<r.width<<','<<r.height<<','<<IsWindowVisible(win)<<','<<active
                 <<','<<g.s.chapter<<','<<scene87<<','<<vk87<<','<<clicked87<<','<<sample87<<','<<pad.pressed
                 <<','<<preferPad<<','<<keyboardMenu<<','<<padIndex<<','<<buttons.size()<<','<<orbitPane<<','<<captureControl
                 <<','<<attack87<<','<<bindings.pad(Control::Attack)<<','<<(attack87&&attack87<held.size()&&blockedControlKeys[attack87])
                 <<','<<blockedControlPad<<','<<bindingHeld(Control::Attack)<<','<<g.blade.phase<<','<<g.attackBuffer
                 <<','<<g.swingDelay<<','<<g.time<<','<<g.s.shield<<','<<!g.talk.title.empty()<<','<<g.talk.body.size()
                 <<','<<talkPage<<','<<talkPages<<','<<readingAnchor<<','<<g.saveRevision<<','<<g.saveFailed
                 <<','<<g.preview<<','<<int(cinema)<<','<<checked87<<','<<g.s.at.x<<','<<g.s.at.z
                 <<','<<vkEdge88<<','<<one88<<','<<oneEdge88<<','<<enter88<<','<<prior88<<','<<next88
                 <<','<<first88<<','<<last88<<','<<mouse.x<<','<<mouse.y<<'\n';
            log87.flush();
            need87(!g.saveRevision&&!g.saveFailed&&!g.preview&&cinema==Cutscene::None&&!IsWindowVisible(win),
                   "Unexpected gameplay or window change");
        };
        const auto tap87=[&](const char* tag87,UINT code87){
            key(code87,true);tick87(tag87,code87);key(code87,false);
        };
        const auto press87=[&](const char* tag87,WORD mask87){
            sample87=mask87;tick87(tag87);sample87=0;tick87("release");
        };
        const auto click87=[&](const char* tag87,int row87){
            need87(row87>=0&&size_t(row87)<buttons.size(),"Button unavailable");
            const auto& rect87=buttons[size_t(row87)];
            position(int(rect87.x+.5f*rect87.w),int(rect87.y+.5f*rect87.h));
            click();tick87(tag87,0,row87);
        };
        const auto quiet87=[&](){
            need87(!bindingHeld(Control::Attack)&&!g.blade.phase&&g.attackBuffer==0.f&&g.swingDelay<=0.f,
                   "Menu input reached attack");
        };
        tick87("title");tap87("continued",VK_RETURN);
        need87(screen==Screen::Play&&horizontal(g.s.at,seed87.at)<.05f,"Could not resume checkpoint");
        tap87("pause",VK_ESCAPE);
        sample87=XINPUT_GAMEPAD_DPAD_DOWN;tick87("down");
        tap87("keyboard-up",VK_UP);
        need87(padIndex==0&&keyboardMenu&&!preferPad,"Keyboard focus recovery");
        sample87|=XINPUT_GAMEPAD_A;tick87("held-confirm");
        need87(screen==Screen::Play,"Held direction repeated before confirmation");
        sample87=0;tick87("release");
        tap87("pause-terminal",VK_ESCAPE);tap87("terminal-entry",VK_LEFT);tap87("terminal",VK_RETURN);
        press87("nav-row",XINPUT_GAMEPAD_DPAD_DOWN);press87("nav",XINPUT_GAMEPAD_A);
        need87(orbitPane==1,"Could not enter terminal navigation");
        tap87("terminal-back",VK_ESCAPE);
        need87(screen==Screen::Pause&&orbitPane<0&&padIndex==0&&keyboardMenu,"Stale terminal focus");
        press87("terminal-resume",XINPUT_GAMEPAD_A);
        need87(screen==Screen::Play,"Unexpected pause action");
        tap87("pause-settings",VK_ESCAPE);tap87("settings-row",VK_DOWN);tap87("settings",VK_RETURN);
        need87(screen==Screen::Settings,"Settings not reached");
        click87("bindings",int(buttons.size())-2);
        need87(screen==Screen::Bindings&&!padBindings,"Keyboard bindings unavailable");
        click87("key-capture",2+int(Control::Attack));tap87("key-one",'1');
        need87(keyboardMenu&&padIndex==8&&bindings.key(Control::Attack)=='1',"Keyboard capture focus");
        press87("key-reopen",XINPUT_GAMEPAD_A);
        need87(captureControl==int(Control::Attack),"Wrong row after switch");
        tap87("key-repeat",'1');
        need87(keyboardMenu&&padIndex==8&&captureControl<0,"Lost remap focus");
        click87("pad-tab",1);click87("pad-capture",2+int(Control::Attack)-FirstPadControl);
        need87(padBindings&&captureNeutral&&captureControl==int(Control::Attack),"Pad remap unavailable");
        sample87=XINPUT_GAMEPAD_DPAD_DOWN;tick87("bind-down");
        for(int hold87=0;hold87<16;++hold87){
            tick87("hold-down");
            need87(padIndex==4&&captureControl<0&&bindings.pad(Control::Attack)==PadButton::Down,"Capture leaked direction");
        }
        sample87=0;tick87("release");
        press87("pad-reopen",XINPUT_GAMEPAD_A);press87("bind-a",XINPUT_GAMEPAD_A);
        const auto disk87=readControlBindings(root87/L"controls.txt");
        need87(padIndex==4&&captureControl<0&&bindings.pad(Control::Attack)==PadButton::A&&
               disk87.pads==bindings.pads&&disk87.keys==bindings.keys,"Remap persistence or focus");
        tap87("settings-back",VK_ESCAPE);tap87("pause-back",VK_ESCAPE);
        sample87=XINPUT_GAMEPAD_A;tick87("resume-held");
        need87(screen==Screen::Play,"Remapped A failed to resume");
        for(int h87=0;h87<4;++h87){tick87("resume-still-held");quiet87();}
        focus(false);tick87("lost");
        key('1',true);tick87("unfocused-key",'1');key('1',false);
        focus(true);tick87("reactivated");
        need87(screen==Screen::Pause&&!pad.buttons,"Held A escaped focus gate");
        sample87=0;tick87("release");
        tap87("key-resume",VK_ESCAPE);tick87("focus-play");quiet87();
        // Enter and A land on the same frame after remapping A to attack.
        // The terminal should open once and its first tab must not activate twice.
        tap87("again-pause",VK_ESCAPE);tap87("again-entry",VK_LEFT);
        sample87=XINPUT_GAMEPAD_A;tap87("again-enter-a",VK_RETURN);
        need87(screen==Screen::Pause&&orbitPane==0&&padIndex==0,"Remapped terminal confirmation");
        sample87=0;tick87("again-release");
        tap87("again-back",VK_ESCAPE);
        need87(screen==Screen::Pause&&orbitPane<0&&padIndex==0,"Terminal did not restore resume");
        key('1',true);sample87=XINPUT_GAMEPAD_A;tick87("dual-resume",'1');
        need87(screen==Screen::Play,"Simultaneous confirmation did not resume");
        quiet87();
        for(int hold88=0;hold88<3;++hold88){tick87("dual-resume-held",'1');quiet87();}
        sample87=0;tick87("pad-first-release",'1');quiet87();
        key('1',false);tick87("all-released");quiet87();
        if(letters87){
            const V stop87=g.locate(archiveStops()[7]);
            for(int walk87=0;walk87<120&&horizontal(g.s.at,stop87)>.24f;++walk87){
                const V step87=stop87-g.s.at;
                const float angle87=wrap(std::atan2(step87.x,step87.z)-g.yaw);
                key('W',std::cos(angle87)>.38268f);key('S',std::cos(angle87)<-.38268f);
                key('D',std::sin(angle87)>.38268f);key('A',std::sin(angle87)<-.38268f);
                tick87("walk");
            }
            for(UINT direction87:{'W','S','A','D'})key(direction87,false);
            tick87("desk");
            need87(g.target==&archiveStops()[7],"Missing letter desk");
            tap87("offer",'E');tap87("open",'2');
            need87(g.talk.body.size()==206&&talkPage==0&&talkPages>=2,"Unexpected archive text");
            tap87("key-page",VK_NEXT);
            const size_t anchor87=readingAnchor;
            need87(talkPage==1&&anchor87>0,"Keyboard page unavailable");
            press87("pad-page-back",XINPUT_GAMEPAD_LEFT_SHOULDER);
            need87(talkPage==0,"Pad previous page");
            press87("pad-page-forward",XINPUT_GAMEPAD_RIGHT_SHOULDER);
            need87(talkPage==1&&readingAnchor==anchor87,"Page anchor changed");
            tap87("key-back",VK_PRIOR);
            need87(talkPage==0&&padIndex==0,"Keyboard retained a stale page action");
            for(int n87=0;n87<12&&talkPage+1<talkPages;++n87)tap87("key-last",VK_NEXT);
            sample87=XINPUT_GAMEPAD_A;tick87("pad-close");
            need87(g.talk.title.empty(),"Pad did not close the last page");
            for(int a87=0;a87<6;++a87){tick87("pad-closed-held");quiet87();}
            sample87=0;tick87("release");
            tap87("offer-again",'E');tap87("open-again",'2');
            need87(g.talk.body.size()==206&&talkPage==0,"Archive text did not reopen");
            for(int n87=0;n87<12&&talkPage+1<talkPages;++n87)press87("pad-last",XINPUT_GAMEPAD_RIGHT_SHOULDER);
            key('1',true);tick87("key-close",'1');
            need87(g.talk.title.empty(),"Keyboard did not close the last page");
            for(int k87=0;k87<6;++k87){tick87("key-closed-held",'1');quiet87();}
            key('1',false);tick87("key-release");
            tap87("offer-chords",'E');tap87("open-chords",'2');
            const auto letter88=g.talk.body;
            need87(letter88.size()==206&&talkPage==0&&talkPages>=2,"Mixed-input letter unavailable");
            const auto chord88=[&](const char* name88,UINT vk88,WORD mask88,size_t expected88){
                sample87=mask88;tap87(name88,vk88);
                need87(g.talk.body==letter88&&talkPage==expected88,"Unexpected confirmation or page turn");
                sample87=0;tick87("chord-release");
                need87(g.talk.body==letter88&&talkPage==expected88,"Delayed second page action");
            };
            chord88("first-prior-a",VK_PRIOR,XINPUT_GAMEPAD_A,0);
            chord88("next-a",VK_NEXT,XINPUT_GAMEPAD_A,1);
            for(int p88=0;p88<12&&talkPage+1<talkPages;++p88)tap87("chord-last",VK_NEXT);
            need87(talkPage+1==talkPages,"Last page unavailable");
            const size_t final88=talkPage;
            chord88("last-next-a",VK_NEXT,XINPUT_GAMEPAD_A,final88);
            chord88("last-rb-enter",VK_RETURN,XINPUT_GAMEPAD_RIGHT_SHOULDER,final88);
            chord88("prior-rb",VK_PRIOR,XINPUT_GAMEPAD_RIGHT_SHOULDER,final88-1);
            // Use the rendered Next button. Its mouse action occurs before the controller poll.
            need87(buttons.size()>=2,"Next button missing");
            sample87=XINPUT_GAMEPAD_A;click87("mouse-next-a",int(buttons.size())-1);
            need87(g.talk.body==letter88&&talkPage==final88,"Mouse turn also confirmed the letter");
            sample87=0;tick87("mouse-release");
            key('1',true);sample87=XINPUT_GAMEPAD_A;tick87("dual-close",'1');
            need87(g.talk.title.empty()&&screen==Screen::Play,"Mixed confirmation did not close letter");
            quiet87();
            for(int hold88=0;hold88<6;++hold88){tick87("dual-close-held",'1');quiet87();}
            key('1',false);tick87("key-first-release");quiet87();
            sample87=0;tick87("letter-neutral");quiet87();
        }else{
            // Resume the live pre-overload checkpoint. Do not create or advance enemies by script.
            need87(!g.enemies.empty(),"No combat actors");
            tap87("battle-pause",VK_ESCAPE);
            key('1',true);tick87("pause-attack",'1');
            sample87=XINPUT_GAMEPAD_A;tick87("both-resume",'1');
            need87(screen==Screen::Play,"Cannot resume battle");
            for(int both87=0;both87<6;++both87){tick87("both-held",'1');quiet87();}
            key('1',false);sample87=0;tick87("both-released");quiet87();
        }
        // A positive control distinguishes suppression from a disconnected input path.
        sample87=XINPUT_GAMEPAD_A;tick87("new-press");
        need87(bindingHeld(Control::Attack)&&g.blade.phase&&g.swingDelay>0.f,"Fresh attack lost");
        sample87=0;tick87("new-release");
        need87(!bindingHeld(Control::Attack)&&reads87>0,"Attack did not release");
        return 0;
    }
