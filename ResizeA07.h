// Included inside Desktop. Only the private, non-activating window can enter here.
    int auditResizeV87(const std::filesystem::path& a7Root,const std::filesystem::path& a7Copy,
                       const UINT& a7W,const UINT& a7H,const std::array<UINT,3>& a7Messages){
        const auto a7Proof=a7Root/L"proof";
        if(!win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title||
           a7Copy!=a7Root/L"isolated.save"||!std::filesystem::create_directory(a7Proof))return 2;
        g.savePath=a7Copy;refreshContinueCard();
        Save a7Seed{};
        if(!g.hasSave||!g.read(a7Seed)||a7Seed.chapter!=4||a7Seed.finalChoice!=2)return 3;
        std::ofstream a7Log(a7Proof/L"events.csv"),a7Text(a7Proof/L"labels.csv"),a7Mon(a7Proof/L"monitors.csv");
        const bool a7LiveLayout=a7Root.parent_path().filename()==L"SilentDrift-FirstLight-v90";
        std::ofstream a7Sheet(a7Proof/L"layout.csv"),a7Hits(a7Proof/L"letter-clicks.csv");
        for(auto* a7Out:{&a7Log,&a7Text,&a7Mon,&a7Sheet,&a7Hits}){
            a7Out->exceptions(std::ios::badbit|std::ios::failbit);*a7Out<<std::setprecision(10);
        }
        a7Log<<"event,frame,width,height,client_w,client_h,render_w,render_h,dpi,size_messages,dpi_messages,requested,mode,visible,foreground,focused,app_active,screen,pane,detail,slot,keyboard,pad,raw,pressed,dialog,chars,shown,page,pages,rows,anchor,first,last,choice,revision,failed,preview,cinema\n";
        a7Text<<"event,x,y,w,h,tw,th,font,text_hex,center\n";
        a7Sheet<<"event,row,first,last,anchor,star_x,star_y,radius,button_x,button_y,button_w,button_h\n";
        a7Hits<<"event,slot,x,y,w,h,px,py,pending,page_before,page_after,enter\n";
        a7Mon<<"index,dpi,size_messages,dpi_messages\n";
        const auto a7Need=[&](bool a7Ok,const char* a7Why){
            if(a7Ok)return;
            std::ofstream(a7Proof/L"error.txt")<<a7Why<<'\n';
            throw std::runtime_error(a7Why);
        };
        static XINPUT_GAMEPAD a7Raw{};
        a7Raw={};
        controller=Gamepad(+[](DWORD a7Port,XINPUT_STATE* a7State)->DWORD{
            if(a7Port!=0)return ERROR_DEVICE_NOT_CONNECTED;
            a7State->Gamepad=a7Raw;return ERROR_SUCCESS;
        });
        pollController=true;
        int a7Frame=0;
        const auto a7Tick=[&](){
            a7Need(!IsWindowVisible(win)&&GetActiveWindow()!=win&&GetFocus()!=win&&active&&!captured,
                   "Private window unexpectedly active or captured");
            r.resize(a7W,a7H);frame(1.f/30.f);++a7Frame;
        };
        const auto a7Tap=[&](UINT a7VK){key(a7VK,true);a7Tick();key(a7VK,false);};
        const auto a7Mark=[&](const char* a7Event,const char* a7Mode="ordinary"){
            inspectedReadingX=inspectedReadingY=inspectedReadingRadius=0.f;
            inspectLabel=[&](std::wstring_view a7Caption,float a7X,float a7Y,float a7Width,float a7Height,
                             float a7Tw,float a7Th,float a7Em){
                if(a7Caption.empty())return;
                const int a7Length=WideCharToMultiByte(CP_UTF8,0,a7Caption.data(),int(a7Caption.size()),nullptr,0,nullptr,nullptr);
                std::string a7Utf8(size_t(a7Length),'\0');
                a7Need(a7Length>0&&WideCharToMultiByte(CP_UTF8,0,a7Caption.data(),int(a7Caption.size()),a7Utf8.data(),
                       a7Length,nullptr,nullptr)==a7Length,"Caption encoding");
                a7Text<<a7Event<<','<<a7X<<','<<a7Y<<','<<a7Width<<','<<a7Height<<','<<a7Tw<<','<<a7Th<<','<<a7Em<<',';
                constexpr char a7Hex[]="0123456789abcdef";
                for(const char a7Byte:a7Utf8){
                    const auto a7Val=static_cast<unsigned char>(a7Byte);
                    a7Text<<a7Hex[a7Val>>4]<<a7Hex[a7Val&15];
                }
                a7Text<<','<<inspectedLabelCentered<<'\n';
            };
            a7Tick();inspectLabel={};
            const bool a7Reading=!g.talk.title.empty();
            if(a7LiveLayout&&a7Reading){
                a7Need(!buttons.empty()&&talkFirstVisible<talkLastVisible,"Missing live text or controls");
                for(size_t a7Row=talkFirstVisible;a7Row<talkLastVisible;++a7Row){
                    const size_t a7Past=a7Row+1<readingOffsets.size()?readingOffsets[a7Row+1]:g.talk.body.size();
                    const auto& a7MainButton=buttons.front();
                    a7Sheet<<a7Event<<','<<a7Row<<','<<readingOffsets.at(a7Row)<<','<<a7Past<<','<<readingAnchor
                           <<','<<inspectedReadingX<<','<<inspectedReadingY<<','<<inspectedReadingRadius
                           <<','<<a7MainButton.x<<','<<a7MainButton.y<<','<<a7MainButton.w<<','<<a7MainButton.h<<'\n';
                }
                a7Sheet.flush();
            }
            const size_t a7First=a7Reading?readingOffsets.at(talkFirstVisible):0;
            const size_t a7Last=!a7Reading?0:talkLastVisible<readingOffsets.size()?readingOffsets[talkLastVisible]:g.talk.body.size();
            RECT a7Client{};
            a7Need(GetClientRect(win,&a7Client)!=FALSE,"Client bounds unavailable");
            a7Log<<a7Event<<','<<a7Frame<<','<<a7W<<','<<a7H<<','<<a7Client.right<<','<<a7Client.bottom<<','<<r.width<<','<<r.height
                 <<','<<GetDpiForWindow(win)<<','<<a7Messages[0]<<','<<a7Messages[1]<<','<<a7Messages[2]<<','<<a7Mode
                 <<','<<(IsWindowVisible(win)!=FALSE)<<','<<(GetActiveWindow()==win)<<','<<(GetFocus()==win)<<','<<active
                 <<','<<(screen==Screen::Pause?"pause":screen==Screen::Play?"play":"other")<<','<<orbitPane<<','<<orbitDetail
                 <<','<<padIndex<<','<<keyboardMenu<<','<<preferPad<<','<<a7Raw.wButtons<<','<<pad.pressed<<','<<a7Reading
                 <<','<<g.talk.body.size()<<','<<pagedTalkBody.size()<<','<<talkPage<<','<<talkPages<<','<<readingLines.size()
                 <<','<<readingAnchor<<','<<a7First<<','<<a7Last<<','<<g.s.finalChoice<<','<<g.saveRevision<<','<<g.saveFailed
                 <<','<<g.preview<<','<<int(cinema)<<'\n';
            a7Log.flush();a7Text.flush();
            a7Need(!clientGeometryPending&&LONG(a7W)==a7Client.right&&LONG(a7H)==a7Client.bottom&&
                   r.width==a7W&&r.height==a7H&&!g.saveRevision&&!g.saveFailed&&!g.preview&&cinema==Cutscene::None&&
                   g.s.finalChoice==a7Seed.finalChoice,"Window or story divergence");
            for(const auto& a7Item:buttons)
                a7Need(a7Item.x>=-.1f&&a7Item.y>=-.1f&&a7Item.w>0.f&&a7Item.h>0.f&&a7Item.x+a7Item.w<=w+.1f&&
                       a7Item.y+a7Item.h<=h+.1f,"Out-of-bounds button");
        };
        const bool abShield94=a7Root==std::filesystem::path(L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v94/terminal");
        if(abShield94||a7Root==std::filesystem::path(L"D:/SilentDrift/Reviews/SilentDrift-FirstLight-v92/terminal")){
            std::ofstream abState94;
            if(abShield94){
                abState94.exceptions(std::ios::badbit|std::ios::failbit);
                abState94.open(a7Proof/L"shield.csv");
                abState94<<std::setprecision(12)
                    <<"event,frame,shield,delay,active,ambush,integrity,x,z,cart_x,cart_z,distance,self,cart,near,cooling,usable,revision\n";
            }
            std::ofstream abRows(a7Proof/L"abilities.csv"),abTaps(a7Proof/L"targets.csv");
            for(auto* abOut:{&abRows,&abTaps}){
                abOut->exceptions(std::ios::badbit|std::ios::failbit);*abOut<<std::setprecision(10);
            }
            abRows<<"event,row,join,focus,gold,stripe,x,y,scale,shield_key,trace_pad\n";
            abTaps<<"event,slot,x,y,w,h,px,py,click\n";
            const auto abHit=[&](const std::string& abTag,size_t abSlot,bool abPress){
                const auto abButton=buttons.at(abSlot);
                const int abX=int(abButton.x+abButton.w*.5f),abY=int(abButton.y+abButton.h*.5f);
                const LPARAM abPt=MAKELPARAM(WORD(abX),WORD(abY));
                abTaps<<abTag<<','<<abSlot<<','<<abButton.x<<','<<abButton.y<<','<<abButton.w<<','
                      <<abButton.h<<','<<abX<<','<<abY<<','<<abPress<<'\n';
                abTaps.flush();
                SendMessageW(win,WM_MOUSEMOVE,0,abPt);
                if(abPress){
                    SendMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,abPt);
                    SendMessageW(win,WM_LBUTTONUP,0,abPt);
                }
            };
            const auto abSamplePad=[&](WORD abMask){
                a7Raw.wButtons=abMask;a7Tick();a7Raw={};a7Tick();
            };
            const auto abResize=[&](bool abLarge){
                MINMAXINFO abBounds{};
                SendMessageW(win,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&abBounds));
                RECT abArea{0,0,1440,720};
                a7Need(AdjustWindowRectExForDpi(&abArea,WS_OVERLAPPEDWINDOW,FALSE,WS_EX_NOACTIVATE,GetDpiForWindow(win))!=FALSE,
                       "Unable to size terminal test");
                const int abW=abLarge?int(abArea.right-abArea.left):int(abBounds.ptMinTrackSize.x);
                const int abH=abLarge?int(abArea.bottom-abArea.top):int(abBounds.ptMinTrackSize.y);
                const UINT abOldCount=a7Messages[0];
                a7Need(SetWindowPos(win,nullptr,0,0,abW,abH,SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER)!=FALSE&&
                       a7Messages[0]>abOldCount&&clientGeometryPending,"Missing private WM_SIZE");
                a7Tick();
            };
            a7Tick();a7Tap(VK_RETURN);
            a7Need(screen==Screen::Play&&g.s.chapter==4&&g.canTrace(),"Archive powers not available");
            a7Tap(VK_ESCAPE);
            for(int abPass=0;abPass<2;++abPass){
                abResize(abPass==1);
                if(abPass==1){
                    // Use the actual menu and capture path. Only the isolated settings file may change.
                    a7Tap(VK_DOWN);a7Tap(VK_RETURN);
                    a7Need(screen==Screen::Settings&&buttons.size()>=2,"Cannot reach settings");
                    abHit("bindings",buttons.size()-2,true);a7Tick();
                    a7Need(screen==Screen::Bindings&&!padBindings,"No keyboard bindings");
                    abHit("bind-shield",2+size_t(Control::Shield),true);a7Tick();
                    a7Need(captureControl==int(Control::Shield),"Wrong keyboard capture");
                    a7Tap('G');
                    a7Need(captureControl<0&&bindings.key(Control::Shield)=='G',"Shield binding unchanged");
                    abHit("pad-tab",1,true);a7Tick();
                    a7Need(padBindings,"Missing pad tab");
                    abHit("bind-trace",2+size_t(Control::Trace)-size_t(FirstPadControl),true);a7Tick();
                    a7Need(captureControl==int(Control::Trace),"Wrong controller capture");
                    abSamplePad(XINPUT_GAMEPAD_LEFT_THUMB);
                    const auto abSaved=readControlBindings(a7Root/L"controls.txt");
                    a7Need(captureControl<0&&bindings.pad(Control::Trace)==PadButton::LS&&
                           abSaved.keys==bindings.keys&&abSaved.pads==bindings.pads,"Isolated remap mismatch");
                    a7Tap(VK_ESCAPE);a7Tap(VK_ESCAPE);
                }
                a7Need(screen==Screen::Pause&&orbitPane<0,"Expected pause menu");
                const std::string abPrefix=abPass==0?"small-":"wide-";
                const auto abView=[&](const char* abName){
                    const std::string abTag=abPrefix+abName;
                    int abSeen=0;
                    inspectAbilityRow=[&](int abRow,int abJoin,bool abFocus,bool abGold,bool abStripe,
                                          float abX,float abY,float abScale){
                        abRows<<abTag<<','<<abRow<<','<<abJoin<<','<<abFocus<<','<<abGold<<','<<abStripe
                              <<','<<abX<<','<<abY<<','<<abScale<<','<<bindings.key(Control::Shield)
                              <<','<<bindings.pad(Control::Trace)<<'\n';
                        if(abShield94&&abRow==1){
                            const auto abCue94=shieldCue94();
                            abState94<<abTag<<','<<a7Frame+1<<','<<g.s.shield<<','<<g.shieldDelay
                                <<','<<g.rescue.active<<','<<g.rescue.ambush<<','<<g.rescue.integrity
                                <<','<<g.s.at.x<<','<<g.s.at.z<<','<<g.rescue.at.x<<','<<g.rescue.at.z
                                <<','<<horizontal(g.s.at,g.rescue.at)<<','<<abCue94.self<<','<<abCue94.cart
                                <<','<<abCue94.nearCart<<','<<abCue94.cooling<<','<<(!abCue94.cooling&&abCue94.useful())
                                <<','<<g.saveRevision<<'\n';
                            abState94.flush();
                        }
                        ++abSeen;
                    };
                    a7Mark(abTag.c_str());inspectAbilityRow={};abRows.flush();
                    a7Need(abSeen==3&&orbitPane==2&&screen==Screen::Pause&&buttons.size()==8,"Missing ability rows");
                };
                a7Tap(VK_LEFT);a7Tap(VK_RETURN);
                for(int abFrame=0;abFrame<12;++abFrame)a7Tick();
                a7Tap(VK_DOWN);a7Tap(VK_DOWN);a7Tap(VK_RETURN);
                for(int abFrame=0;abFrame<12;++abFrame)a7Tick();
                a7Tap(VK_RIGHT);a7Tap(VK_DOWN);a7Tap(VK_RETURN);abView("key-shield");
                a7Tap(VK_DOWN);abView("key-trace-focus");
                abSamplePad(XINPUT_GAMEPAD_LEFT_THUMB);abView("pad-trace-focus");
                abSamplePad(XINPUT_GAMEPAD_A);abView("pad-trace");
                abSamplePad(XINPUT_GAMEPAD_DPAD_UP);abView("pad-shield-focus");
                abHit(abPrefix+"mouse-pulse-focus",5,false);abView("mouse-pulse-focus");
                abHit(abPrefix+"mouse-pulse",5,true);abView("mouse-pulse");
                abHit(abPrefix+"mouse-close",5,true);abView("mouse-close");
                abHit(abPrefix+"mouse-trace",7,true);abView("mouse-trace");
                abHit(abPrefix+"mouse-shield-focus",6,false);abView("mouse-shield-focus");
                a7Tap(VK_ESCAPE);abView("clear");
                a7Tap(VK_ESCAPE);
                a7Need(screen==Screen::Pause&&orbitPane<0&&orbitDetail<0,"Ability menu did not close");
            }
            a7Tap(VK_ESCAPE);
            a7Need(screen==Screen::Play&&!g.saveRevision&&!g.saveFailed&&g.s.finalChoice==2,"Resume or checkpoint error");
            if(abShield94){
                abState94.close();
                std::ofstream abPlay94(a7Proof/L"play-shield.csv");
                abPlay94.exceptions(std::ios::badbit|std::ios::failbit);
                abPlay94<<std::setprecision(12)<<"source,key,padmask,trigger,pressed,pad,time0,time1,shield0,shield1,delay0,delay1,active,revision,play\n";
                a7Tick();
                for(int abDevice94=0;abDevice94<2;++abDevice94){
                    const auto abKey94=bindings.key(Control::Shield);
                    const auto abMask94=bindings.pad(Control::Shield);
                    const auto abTime94=g.time;
                    const auto abBefore94=g.s.shield,abDelay94=g.shieldDelay;
                    if(abDevice94==0)key(abKey94,true);else a7Raw.bLeftTrigger=255;
                    const bool abKeyboard94=abDevice94==0&&bindingPressed(Control::Shield);
                    a7Tick();
                    const bool abPressed94=abDevice94==0?abKeyboard94:bindingPressed(Control::Shield);
                    const bool abPlaying94=screen==Screen::Play&&cinema==Cutscene::None&&g.talk.title.empty();
                    abPlay94<<(abDevice94==0?"key":"pad")<<','<<abKey94<<','<<abMask94<<','<<int(a7Raw.bLeftTrigger)
                        <<','<<abPressed94<<','<<preferPad<<','<<abTime94<<','<<g.time<<','<<abBefore94<<','<<g.s.shield
                        <<','<<abDelay94<<','<<g.shieldDelay<<','<<g.rescue.active<<','<<g.saveRevision<<','<<abPlaying94<<'\n';
                    abPlay94.flush();
                    if(abDevice94==0)key(abKey94,false);else a7Raw={};
                    a7Tick();
                    a7Need(abPlaying94&&!g.saveRevision&&!g.saveFailed,"Shield sample interrupted play");
                }
                abPlay94.close();
            }
            abRows.close();abTaps.close();a7Log.close();a7Text.close();return 0;
        }
        const auto a7Pad=[&](const char* a7Event){
            a7Raw.wButtons=XINPUT_GAMEPAD_LEFT_THUMB;a7Mark(a7Event);a7Raw={};a7Tick();
        };
        const auto a7Place=[&](const RECT& a7Area){
            a7Need(SetWindowPos(win,nullptr,a7Area.left,a7Area.top,a7Area.right-a7Area.left,a7Area.bottom-a7Area.top,
                   SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOOWNERZORDER)!=FALSE,"Cannot reposition private window");
        };
        const auto a7Rect=[&](){
            RECT a7Bounds{};a7Need(GetWindowRect(win,&a7Bounds)!=FALSE,"Cannot measure private window");return a7Bounds;
        };
        const auto a7Work=[&](HMONITOR a7Monitor){
            MONITORINFO a7Info{sizeof(a7Info)};
            a7Need(GetMonitorInfoW(a7Monitor,&a7Info)!=FALSE,"Monitor unavailable");
            return a7Info.rcWork;
        };
        // Enumerate display rectangles only. Determine actual per-window DPI by
        // moving our own hidden HWND, never by changing monitor configuration.
        struct A7Displays {std::array<HMONITOR,64> ids{};size_t used=0;} a7Displays;
        a7Need(EnumDisplayMonitors(nullptr,nullptr,+[](HMONITOR a7ID,HDC,LPRECT,LPARAM a7Data)->BOOL{
            auto& a7List=*reinterpret_cast<A7Displays*>(a7Data);
            if(a7List.used>=a7List.ids.size())return FALSE;
            a7List.ids[a7List.used++]=a7ID;return TRUE;
        },reinterpret_cast<LPARAM>(&a7Displays))!=FALSE&&a7Displays.used>0,"Cannot inspect display count");
        const auto a7Home=a7Rect();
        const UINT a7BaseDpi=GetDpiForWindow(win);
        HMONITOR a7Alternate=nullptr;
        for(size_t a7N=0;a7N<a7Displays.used;++a7N){
            const auto a7ID=a7Displays.ids[a7N];
            if(a7ID!=MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST))a7Place(fitWindowRect(a7Home,a7Work(a7ID)));
            a7Need(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST)==a7ID,"Probe monitor unreachable");
            const auto a7Dpi=GetDpiForWindow(win);
            a7Need(a7Dpi&&a7BaseDpi,"DPI unavailable");
            a7Mon<<a7N<<','<<a7Dpi<<','<<a7Messages[0]<<','<<a7Messages[1]<<'\n';
            if(a7Dpi!=a7BaseDpi)a7Alternate=a7ID;
        }
        a7Mon.close();
        if(a7Displays.used>1){a7Place(a7Home);a7Place(a7Home);}
        a7Tick();
        a7Need(GetDpiForWindow(win)==a7BaseDpi,"Original monitor not restored");
        const auto a7Transition=[&](const char* a7Event){
            const auto a7Before=a7Messages[1];
            if(a7Alternate){
                a7Place(fitWindowRect(a7Home,a7Work(a7Alternate)));
                a7Need(GetDpiForWindow(win)!=a7BaseDpi,"Real DPI did not change");
            }else{
                // Only this window receives a synthetic suggested rectangle.
                // Windows' actual monitor DPI is deliberately left unchanged.
                const UINT a7Requested=a7BaseDpi<120?144u:96u;
                RECT a7Suggestion=a7Home;
                a7Suggestion.right=a7Suggestion.left+1210;a7Suggestion.bottom=a7Suggestion.top+708;
                SendMessageW(win,WM_DPICHANGED,MAKEWPARAM(WORD(a7Requested),WORD(a7Requested)),reinterpret_cast<LPARAM>(&a7Suggestion));
                a7Need(GetDpiForWindow(win)==a7BaseDpi&&a7Messages[2]==a7Requested,"Synthetic DPI not isolated");
            }
            a7Need(clientGeometryPending&&a7Messages[1]>a7Before,"No WM_DPICHANGED observed");
            a7Mark(a7Event,a7Alternate?"monitor":"simulated");
        };
        const auto a7Restore=[&](const RECT& a7Target,const char* a7Event){
            a7Place(a7Target);
            if(a7Alternate)a7Place(a7Target);
            a7Mark(a7Event,a7Alternate?"monitor-return":"size");
            a7Need(GetDpiForWindow(win)==a7BaseDpi,"Did not return to original DPI");
        };
        a7Tap(VK_RETURN);a7Need(screen==Screen::Play&&g.s.chapter==4,"Expected archive continue");
        a7Tap(VK_ESCAPE);a7Tap(VK_LEFT);a7Tap(VK_RETURN);
        for(int a7N=0;a7N<12;++a7N)a7Tick();
        a7Tap(VK_DOWN);a7Tap(VK_DOWN);a7Tap(VK_RETURN);
        for(int a7N=0;a7N<12;++a7N)a7Tick();
        a7Tap(VK_RIGHT);a7Tap(VK_DOWN);a7Tap(VK_RETURN);
        a7Mark("shield-key");
        a7Need(orbitPane==2&&orbitDetail==1&&padIndex==6&&keyboardMenu,"Missing shield focus");
        a7Pad("shield-pad");
        a7Transition("shield-dpi");
        a7Restore(a7Home,"shield-return");
        a7Tap(VK_RIGHT);a7Mark("shield-back");
        a7Need(orbitPane==2&&orbitDetail==1&&padIndex==6&&keyboardMenu,"Lost ability or selection");
        a7Tap(VK_ESCAPE);a7Tap(VK_ESCAPE);a7Tap(VK_ESCAPE);
        a7Need(screen==Screen::Play,"Cannot leave ability details");
        MINMAXINFO a7Limits{};
        SendMessageW(win,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&a7Limits));
        RECT a7Small=a7Home;a7Small.right=a7Small.left+a7Limits.ptMinTrackSize.x;
        const auto a7PreviousSize=a7Messages[0];
        a7Place(a7Small);a7Tick();
        a7Need(a7Messages[0]>a7PreviousSize,"No native resize");
        const V a7Goal=g.locate(archiveStops()[7]);
        const UINT a7F=bindings.key(Control::Forward),a7B=bindings.key(Control::Back);
        const UINT a7L=bindings.key(Control::Left),a7R=bindings.key(Control::Right);
        for(int a7Step=0;a7Step<120&&horizontal(g.s.at,a7Goal)>.24f;++a7Step){
            const V a7Delta=a7Goal-g.s.at;
            const float a7Angle=wrap(std::atan2(a7Delta.x,a7Delta.z)-g.yaw);
            key(a7F,std::cos(a7Angle)>.38268f);key(a7B,std::cos(a7Angle)<-.38268f);
            key(a7R,std::sin(a7Angle)>.38268f);key(a7L,std::sin(a7Angle)<-.38268f);a7Tick();
        }
        for(UINT a7Code:{a7F,a7B,a7L,a7R})key(a7Code,false);
        a7Tick();a7Need(g.target==&archiveStops()[7],"Did not reach letter");
        a7Tap(bindings.key(Control::Interact));a7Need(g.talk.second==L"翻看各地回信","No letter option");
        a7Tap('2');
        if(a7LiveLayout)a7Mark("letter-first");
        a7Tap(VK_NEXT);a7Mark("archive-key");
        const auto a7Letter=g.talk.body;
        const auto a7Anchor=readingAnchor;
        a7Need(a7Letter.size()==206&&talkPage==1&&a7Anchor>0,"No second archive page");
        a7Pad("archive-pad");a7Transition("archive-dpi");
        a7Restore(a7Small,"archive-return");a7Tap(VK_SHIFT);a7Mark("archive-back");
        a7Need(g.talk.body==a7Letter&&talkPage==1&&readingAnchor==a7Anchor,"Lost real letter position");
        if(a7LiveLayout){
            const auto a7LetterClick=[&](const char* a7Name,size_t a7Slot){
                const auto a7RectHit=buttons.at(a7Slot);
                const size_t a7BeforeClick=talkPage;
                const int a7Px=int(a7RectHit.x+a7RectHit.w*.5f),a7Py=int(a7RectHit.y+a7RectHit.h*.5f);
                const LPARAM a7Point=MAKELPARAM(WORD(a7Px),WORD(a7Py));
                SendMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,a7Point);
                SendMessageW(win,WM_LBUTTONUP,0,a7Point);
                key(VK_RETURN,true);
                a7Hits<<a7Name<<','<<a7Slot<<','<<a7RectHit.x<<','<<a7RectHit.y<<','<<a7RectHit.w<<','<<a7RectHit.h
                      <<','<<a7Px<<','<<a7Py<<','<<clientGeometryPending<<','<<a7BeforeClick<<','<<talkPage<<','<<edge[VK_RETURN]<<'\n';
                a7Hits.flush();
                a7Mark(a7Name);key(VK_RETURN,false);a7Tick();
                a7Need(g.talk.body==a7Letter&&!g.saveRevision,"Letter dismissed by conflicting controls");
            };
            a7Place(a7Home);
            a7Need(clientGeometryPending,"Missing pending resize before stale click");
            a7LetterClick("letter-wide",0);
            a7Restore(a7Small,"letter-return");
            a7Need(talkPage==1&&readingAnchor==a7Anchor,"Stale click changed active reading anchor");
            a7LetterClick("letter-prior",1);
            a7Need(talkPage==0&&!readingAnchor,"Previous page and Enter advanced twice");
            a7LetterClick("letter-advance",1);
            a7Need(talkPage==1&&readingAnchor==a7Anchor,"Next page and Enter changed letter choice");
        }
        a7Hits.close();
        a7Tap(VK_RETURN);a7Need(g.talk.title.empty(),"Cannot close real letter");
        // Separate text-layout fixture, composed only of existing mission copy.
        // No gameplay callback or campaign mutation is attached.
        const std::wstring a7Lesson=std::wstring(dawnStops()[1].lines)+L"\n"+dawnStops()[3].lines+
            dawnStops()[10].lines+L"\n"+sideStops()[2].lines;
        // Supplemental layout only. Neither branch may execute during a turn.
        const auto a7Confirmed=std::make_shared<int>(0);
        g.popup(dawnStops()[3].title,a7Lesson,L"收起",[a7Confirmed]{++*a7Confirmed;},L"返回",[a7Confirmed]{*a7Confirmed+=2;});
        std::ofstream a7Turns(a7Proof/L"turns.csv");
        a7Turns.exceptions(std::ios::badbit|std::ios::failbit);
        a7Turns<<"event,frame,vk,enter,buttons,old_pad,new_pad,old_page,new_page,pages,old_first,old_last,first,last,focus,confirmed,revision\n";
        const auto a7VisibleRange=[&](){
            return std::array<size_t,2>{readingOffsets.at(talkFirstVisible),
                talkLastVisible<readingOffsets.size()?readingOffsets[talkLastVisible]:a7Lesson.size()};
        };
        const auto a7Command=[&](const char* a7Tag,UINT a7VK,WORD a7Buttons,int a7Direction){
            const size_t a7OldPage=talkPage;
            const auto a7OldRange=a7VisibleRange();
            const bool a7WasPad=preferPad;
            const bool a7Enter=a7VK!=0&&std::string_view(a7Tag)!="pad-to-pgdn";
            if(a7VK)key(a7VK,true);
            if(a7Enter)key(VK_RETURN,true);
            a7Raw.wButtons=a7Buttons;
            a7Tick();
            if(a7VK)key(a7VK,false);
            if(a7Enter)key(VK_RETURN,false);
            a7Raw={};
            a7Need(g.talk.body==a7Lesson&&!*a7Confirmed&&!g.saveRevision,"Turn activated dialogue option");
            const auto a7NewRange=a7VisibleRange();
            a7Turns<<a7Tag<<','<<a7Frame<<','<<a7VK<<','<<a7Enter<<','<<a7Buttons<<','<<a7WasPad<<','<<preferPad
                   <<','<<a7OldPage<<','<<talkPage<<','<<talkPages<<','<<a7OldRange[0]<<','<<a7OldRange[1]
                   <<','<<a7NewRange[0]<<','<<a7NewRange[1]<<','<<padIndex<<','<<*a7Confirmed<<','<<g.saveRevision<<'\n';
            a7Turns.flush();
            const bool a7Moved=a7Direction>0?talkPage==a7OldPage+1&&a7NewRange[0]<=a7OldRange[1]&&
                a7NewRange[1]>a7OldRange[1]:a7Direction<0?talkPage+1==a7OldPage&&a7NewRange[0]<a7OldRange[0]&&
                a7NewRange[1]>=a7OldRange[0]:talkPage==a7OldPage&&a7NewRange==a7OldRange;
            a7Need(a7Moved&&preferPad==bool(a7Buttons),"Page input stalled, skipped source text or changed device incorrectly");
            const size_t a7Expected=talkPage;
            a7Tick();
            a7Need(talkPage==a7Expected&&a7VisibleRange()==a7NewRange&&g.talk.body==a7Lesson&&!*a7Confirmed,
                   "Release frame repeated the dialogue action");
        };
        a7Mark("fixture-first");a7Pad("fixture-first-pad");
        a7Command("pad-to-pgdn",VK_NEXT,0,1);a7Mark("fixture-key");
        const auto a7Start=readingAnchor;
        const auto a7Breaks=readingOffsets;
        a7Pad("fixture-pad");
        a7Need(readingAnchor==a7Start&&a7Start>0&&readingOffsets!=a7Breaks,"No independent prompt rewrap");
        a7Restore(a7Home,"fixture-wide");
        a7Restore(a7Small,"fixture-narrow");
        a7Tap(VK_SHIFT);a7Mark("fixture-back");
        a7Need(g.talk.body==a7Lesson&&readingOffsets==a7Breaks&&readingAnchor==a7Start&&
               g.s.finalChoice==a7Seed.finalChoice&&!g.saveRevision,"Lesson reflow altered state");
        a7Command("key-to-lb",0,WORD(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_A),-1);
        a7Command("pad-to-pgdn-repeat",VK_NEXT,0,1);
        a7Command("key-prior",VK_PRIOR,0,-1);
        a7Command("key-to-rb",0,WORD(XINPUT_GAMEPAD_RIGHT_SHOULDER|XINPUT_GAMEPAD_A),1);
        a7Command("pad-to-pgup",VK_PRIOR,0,-1);
        for(int a7Turn=0;a7Turn<16&&talkPage+1<talkPages;++a7Turn)a7Command("read-next",VK_NEXT,0,1);
        a7Need(talkPage+1==talkPages&&a7VisibleRange()[1]==a7Lesson.size(),"Missing lesson ending");
        a7Command("last-boundary",VK_NEXT,0,0);
        a7Turns.close();
        // Deliver clicks only to this hidden HWND. Reuse the last painted hit
        // rectangles, including a second stale click before the next frame.
        std::ofstream a7Mouse(a7Proof/L"mouse.csv");
        a7Mouse.exceptions(std::ios::badbit|std::ios::failbit);
        a7Mouse<<std::setprecision(10)<<"event,frame,slot,x,y,w,h,px,py,key,old_page,clicked_page,new_page,pages,old_first,old_last,first,last,confirmed,revision,open\n";
        const auto a7ClickBatch=[&](const char* a7Tag,int a7Direction){
            const auto a7OldRange=a7VisibleRange();
            const size_t a7OldPage=talkPage;
            const bool a7Dismiss=a7Direction==2;
            const bool a7Conflict=a7Direction==0;
            const size_t a7Count=a7Dismiss||a7Conflict?1u:2u;
            const UINT a7Edge=a7Conflict?VK_NEXT:a7Dismiss?0u:VK_RETURN;
            const auto a7Painted=buttons;
            a7Need(a7Painted.size()>=2&&(!a7Conflict||a7Painted.size()==3),"Missing dialogue buttons");
            const std::array<size_t,2> a7Slots{a7Count==1?1u:a7Painted.size()-1,
                                              a7Direction<0?1u:a7Painted.size()-1};
            std::array<size_t,2> a7Clicked{};
            if(a7Conflict)key(a7Edge,true);
            std::ostringstream a7Points[2];
            for(size_t a7I=0;a7I<a7Count;++a7I){
                const auto& a7Box=a7Painted.at(a7Slots[a7I]);
                const int a7Px=int(a7Box.x+a7Box.w*.5f),a7Py=int(a7Box.y+a7Box.h*.5f);
                const LPARAM a7Point=MAKELPARAM(WORD(a7Px),WORD(a7Py));
                SendMessageW(win,WM_LBUTTONDOWN,MK_LBUTTON,a7Point);
                SendMessageW(win,WM_LBUTTONUP,0,a7Point);
                a7Clicked[a7I]=talkPage;
                a7Points[a7I]<<std::setprecision(10)<<a7Slots[a7I]<<','<<a7Box.x<<','<<a7Box.y<<','<<a7Box.w
                             <<','<<a7Box.h<<','<<a7Px<<','<<a7Py;
            }
            if(!a7Conflict&&a7Edge)key(a7Edge,true);
            a7Tick();
            if(a7Edge)key(a7Edge,false);
            const bool a7Open=!g.talk.title.empty();
            const auto a7After=a7Open?a7VisibleRange():std::array<size_t,2>{};
            for(size_t a7I=0;a7I<a7Count;++a7I)
                a7Mouse<<a7Tag<<','<<a7Frame<<','<<a7Points[a7I].str()<<','<<a7Edge<<','<<a7OldPage
                       <<','<<a7Clicked[a7I]<<','<<talkPage<<','<<talkPages<<','<<a7OldRange[0]<<','<<a7OldRange[1]
                       <<','<<a7After[0]<<','<<a7After[1]<<','<<*a7Confirmed<<','<<g.saveRevision<<','<<a7Open<<'\n';
            a7Mouse.flush();
            a7Need(!g.saveRevision&&!g.saveFailed&&a7Open!=a7Dismiss&&*a7Confirmed==(a7Dismiss?2:0),
                   "Stale click selected a dialogue branch or changed the save");
            if(!a7Dismiss){
                const bool a7Moved=a7Direction<0?talkPage+1==a7OldPage&&a7After[1]==a7OldRange[0]:
                    a7Direction>0?talkPage==a7OldPage+1&&a7After[0]==a7OldRange[1]:
                    talkPage==a7OldPage&&a7After==a7OldRange;
                a7Need(a7Moved&&g.talk.body==a7Lesson,"Mouse turn lost its source position");
                a7Tick();
                a7Need(g.talk.body==a7Lesson&&a7VisibleRange()==a7After&&!*a7Confirmed,"Mouse release repeated");
            }
        };
        a7ClickBatch("page-key-before-choice",0);
        a7ClickBatch("previous-before-choice",-1);
        a7ClickBatch("next-before-repeat",1);
        a7ClickBatch("explicit-alternate",2);
        a7Mouse.close();
        a7Sheet.close();a7Log.close();a7Text.close();return 0;
    }
