void verifyReading144(const std::filesystem::path& root,bool compactCase){
    if(win||interactive||pollController||!g.savePath.empty()||screen!=Screen::Title)
        throw std::runtime_error("Expected offscreen reading case");
    const auto proof=root/L"proof";
    if(!std::filesystem::create_directory(proof))throw std::runtime_error("Reading proof already exists");
    const auto file=root/L"isolated.save";
    const auto bytes=[&](){
        const auto count=std::filesystem::file_size(file);
        if(count<32||count>1024u*1024u)throw std::runtime_error("Invalid reading save length");
        std::string saved(static_cast<size_t>(count),'\0');
        std::ifstream in(file,std::ios::binary);
        if(!in.read(saved.data(),static_cast<std::streamsize>(saved.size())))
            throw std::runtime_error("Could not read isolated save");
        return saved;
    };
    const auto original=bytes();
    g.savePath=file;refreshContinueCard();
    std::ofstream log(proof/L"reading.csv");
    log.exceptions(std::ios::failbit|std::ios::badbit);
    log<<"event,frame,pid,width,height,dialog,mode,large,page,pages,anchor,first_offset,last_offset,font,action_count,chapter,choice,revision,bytes_same\n";
    int frame144=0;
    const auto tick=[&](){frame(1.f/30.f);++frame144;};
    const auto tap=[&](UINT code){key(code,true);tick();key(code,false);tick();};
    const auto write=[&](const char* label){
        const bool d=!g.talk.title.empty();
        log<<label<<','<<frame144<<','<<GetCurrentProcessId()<<','<<r.width<<','<<r.height<<','<<d<<','
           <<focusReading144<<','<<focusReadingLarge144<<','<<talkPage<<','<<talkPages<<','<<readingAnchor<<','
           <<(d&&talkFirstVisible<readingOffsets.size()?readingOffsets[talkFirstVisible]:0)<<','
           <<(d?(talkLastVisible<readingOffsets.size()?readingOffsets[talkLastVisible]:g.talk.body.size()):0)<<','
           <<readingSize<<','<<buttons.size()<<','<<g.s.chapter<<','<<g.s.finalChoice<<','<<g.saveRevision<<','
           <<(bytes()==original)<<'\n';
        log.flush();
        r.snapshot((proof/(std::string(label)+".png")).c_str());
    };
    const auto need=[&](bool okay,const char* why){
        if(okay)return;
        std::ofstream(proof/L"failure.txt")<<why<<" frame="<<frame144<<'\n';
        write("failure");throw std::runtime_error(why);
    };
    const auto clickButton=[&](size_t i){
        const auto& b=buttons.at(i);
        position(int(b.x+b.w*.5f),int(b.y+b.h*.5f));click();tick();
    };
    const auto containsAnchor=[&](){
        return talkFirstVisible<readingOffsets.size()&&readingOffsets[talkFirstVisible]<=readingAnchor&&
            (talkLastVisible==readingOffsets.size()||readingOffsets[talkLastVisible]>readingAnchor);
    };
    const auto boxes=[&](){
        return std::all_of(buttons.begin(),buttons.end(),[&](const Button& b){
            return b.x>=0.f&&b.y>=0.f&&b.w>0.f&&b.h>0.f&&b.x+b.w<=w+.01f&&b.y+b.h<=h+.01f;
        });
    };
    Save seed{};
    tick();
    need(g.hasSave&&g.read(seed)&&seed.chapter==4&&seed.finalChoice==2&&
         horizontal(seed.at,{.0367936f,0,82.978f})<.05f,"Expected genuine chapter-four epilogue save");
    tap(VK_RETURN);
    need(screen==Screen::Play&&cinema==Cutscene::None&&horizontal(seed.at,g.s.at)<.07f&&
         g.s.finalChoice==seed.finalChoice&&bytes()==original,"Continue did not restore the real shoreline");
    const auto revision=g.saveRevision;
    const auto source=&archiveStops()[7];
    const auto goal=g.locate(*source);
    const UINT front=bindings.key(Control::Forward),back=bindings.key(Control::Back),
        left=bindings.key(Control::Left),right=bindings.key(Control::Right),use=bindings.key(Control::Interact);
    for(unsigned i=0;i<105&&horizontal(g.s.at,goal)>.23f;++i){
        const auto d=goal-g.s.at;const float a=wrap(std::atan2(d.x,d.z)-g.yaw);
        key(front,std::cos(a)>.38268f);key(back,std::cos(a)<-.38268f);
        key(right,std::sin(a)>.38268f);key(left,std::sin(a)<-.38268f);tick();
    }
    for(UINT code:{front,back,left,right})key(code,false);
    tick();
    need(g.target==source&&g.grounded,"Original farewell target is unavailable");
    tap(use);
    need(g.talk.second==L"翻看各地回信","No optional letter");
    for(unsigned n=0;n<8&&talkPage+1<talkPages;++n)tap(VK_NEXT);
    tap('2');
    need(g.talk.first==L"收起回信"&&g.talk.body.size()>=120&&!focusReading144&&boxes(),"Ordinary reading did not open");
    const auto body=g.talk.body;
    const float ordinary=readingSize;
    // The normal large viewport can fit the whole letter. That case still
    // checks the source anchor inside the focus reader before closing it.
    if(talkPages>1)tap(VK_NEXT);
    const auto entered=readingAnchor;
    write("01-normal-letter");
    if(compactCase)clickButton(buttons.size()-1);else tap(VK_F6);
    need(focusReading144&&!focusReadingLarge144&&readingSize>ordinary&&containsAnchor()&&
         readingAnchor==entered&&talkPages>1&&boxes(),"Opening focus lost the source anchor or failed to enlarge");
    write("02-focus-large");
    // Actual page choices, not test writes to the cursor.
    if(talkPage==0){if(compactCase)clickButton(0);else tap(VK_NEXT);}
    need(talkPage>0&&readingAnchor>0&&containsAnchor(),"Ordinary next page did not expose a new source range");
    write("03-focus-page");
    const auto anchor=readingAnchor;const float font=readingSize;
    if(compactCase)clickButton(buttons.size()-2);else tap(VK_OEM_PLUS);
    need(focusReadingLarge144&&readingSize>font&&readingAnchor==anchor&&containsAnchor()&&boxes(),
        "Large-text reflow lost place or clipped the buttons");
    write("04-focus-extra-large");
    tap(VK_RETURN);tap('2');tap(use);
    need(focusReading144&&g.talk.body==body&&readingAnchor==anchor&&
         revision==g.saveRevision&&bytes()==original,"A reading-only input committed dialogue");
    write("05-confirm-blocked");
    if(talkPage==0)tap(VK_NEXT);
    const auto previousFrom=readingAnchor;
    tap(VK_PRIOR);
    need(readingAnchor<previousFrom&&containsAnchor(),"Previous page did not move through source");
    tap(VK_NEXT);
    need(readingAnchor>0&&containsAnchor(),"Could not page forward again in large type");
    const auto returned=readingAnchor;
    // Restore the exact source cursor within the original layout, not its page number.
    if(compactCase)clickButton(buttons.size()-1);else tap(VK_ESCAPE);
    need(!focusReading144&&g.talk.body==body&&readingSize==ordinary&&
         readingAnchor==returned&&containsAnchor()&&revision==g.saveRevision&&bytes()==original,
        "Leaving focus advanced dialogue or lost the original reading point");
    write("06-original-anchor-restored");
    for(unsigned n=0;n<12&&talkPage+1<talkPages;++n)tap(VK_NEXT);
    tap(use);
    need(g.talk.title.empty()&&!focusReading144&&cinema==Cutscene::None&&
         g.s.finalChoice==seed.finalChoice&&revision==g.saveRevision&&bytes()==original,
        "The original close action or original save changed");
    write("07-normal-control");
}
