void changeFocusPage144(int delta){
    if(!focusReading144||talkPage!=readingPaintedPage)return;
    if(delta<0&&talkPage>0)--talkPage;
    if(delta>0&&talkPage+1<talkPages)++talkPage;
}
void toggleFocusReading144(){
    if(screen!=Screen::Play||g.talk.title.empty()||g.talk.body.empty()||
       cinema!=Cutscene::None||talkPage!=readingPaintedPage)return;
    if(!focusReading144){
        focusReadingPage144=talkPage;
        focusReadingButton144=padIndex;
        focusReading144=true;
        padIndex=0;
    }else{
        focusReading144=false;
        restoreReadingFocus144=true;
    }
}
void drawFocusReading144(float left,float span,float firstY,float font,float pitch,
                         size_t first,size_t last,size_t anchorRow){
    const V readerInk144=rgb(255,253,247), muted=rgb(226,233,240), rule=rgb(130,172,194);
    const V focus=rgb(255,220,128), backdrop=rgb(10,15,24);
    r.panel(0,0,w,h,backdrop,1.f); // No masked scene pixels, particles or subtitles behind text.
    r.line(left,ui(116),left+span,ui(116),rule,.70f,ui(1.2f));
    panelLabel(L"专注阅读",left,ui(21),span,ui(27),std::max(17.f,ui(18)),focus,true,false);
    panelLabel(g.talk.title,left,ui(52),span,ui(49),std::max(22.f,ui(30)),readerInk144,true,false,1.f,true);
    for(size_t row=first;row<last;++row){
        const float y=firstY+pitch*float(row-first);
        if(row==anchorRow)r.panel(left-ui(10),y+pitch*.27f,ui(2.5f),pitch*.47f,focus,1.f);
        panelLabel(readingLines[row],left,y,span,pitch,font,readerInk144,false,false,1.f,false,true);
    }
    const float separator=h-ui(104);
    r.line(left,separator,left+span,separator,rule,.70f,ui(1.2f));
    const float buttonY=separator+ui(9),buttonH=ui(45),gap=ui(12),bw=(span-gap*3.f)*.25f;
    const auto button144=[&](int slot,std::wstring_view label,bool enabled,std::function<void()> go){
        const float x=left+float(slot)*(bw+gap);
        const bool illuminated=enabled&&(preferPad?int(buttons.size())==padIndex:over(x,buttonY,bw,buttonH));
        r.panel(x,buttonY,bw,buttonH,illuminated?rgb(35,54,67):rgb(22,35,48),1.f);
        r.line(x,buttonY+buttonH,x+bw,buttonY+buttonH,illuminated?focus:rule,enabled?1.f:.40f,ui(1.3f));
        panelLabel(label,x+ui(5),buttonY+ui(4),bw-ui(10),buttonH-ui(8),
            std::max(17.f,ui(18)),enabled?readerInk144:rgb(155,173,188),illuminated,true);
        if(enabled)buttons.push_back({x,buttonY,bw,buttonH,std::move(go)});
    };
    button144(0,L"上一页",talkPage>0,[this]{changeFocusPage144(-1);});
    button144(1,L"下一页",talkPage+1<talkPages,[this]{changeFocusPage144(1);});
    button144(2,focusReadingLarge144?L"字号：特大":L"字号：大",true,[this]{
        focusReadingLarge144=!focusReadingLarge144;
    });
    button144(3,L"返回原文",true,[this]{toggleFocusReading144();});
    const auto page=std::to_wstring(talkPage+1)+L" / "+std::to_wstring(talkPages);
    const std::wstring help=page+(preferPad?L" 页　　LB / RB 翻页　 B 返回":L" 页　　PgUp / PgDn 翻页　 + / − 字号　 Esc 返回");
    panelLabel(help,left,separator+ui(60),span,ui(26),std::max(15.f,ui(16)),muted,false,false);
}
