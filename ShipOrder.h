#pragma once

inline constexpr uint32_t ShipOrderStarted=1u<<24,ShipOrderWardLog=1u<<25,ShipOrderControlLog=1u<<26,
    ShipOrderSigned=1u<<27,ShipOrderSealed=1u<<28;
inline constexpr uint32_t ShipOrderLogs=ShipOrderWardLog|ShipOrderControlLog,
    ShipOrderResult=ShipOrderSigned|ShipOrderSealed,ShipOrderMask=ShipOrderStarted|ShipOrderLogs|ShipOrderResult;
static_assert((ShipOrderMask&ShoreRadioMask)==0);
inline constexpr V ShipOrderEchoPad{5.35f,0,5.1f};

inline uint32_t shipOrderFlags(int index){
    switch(index){
    case 0:return ShipOrderStarted;
    case 1:return ShipOrderWardLog;
    case 2:return ShipOrderControlLog;
    default:return ShipOrderResult;
    }
}

inline uint32_t normalizeShipOrder(uint32_t side){
    if(!(side&ShipOrderStarted))return side&~ShipOrderMask;
    if((side&ShipOrderLogs)!=ShipOrderLogs||(side&ShipOrderResult)==ShipOrderResult)return side&~ShipOrderResult;
    return side;
}

inline const wchar_t* shipOrderBridgeReply(uint32_t side){
    if(side&ShipOrderSigned)return L"广播传出来了。叫姚苇的那个人，我只在设备表里见过。等他把话说完。";
    if(side&ShipOrderSealed)return L"闭门时间可以公开。原声留给姚苇，我签字，让他先听。";
    if((side&ShipOrderLogs)==ShipOrderLogs)return L"接令盘和录音都在你手上？先把时间戳对齐，我要看是哪一句没收到。";
    return L"你要我放掉下一轮。先告诉我，上一轮那些没上船的人，名单是谁签的？";
}

inline const wchar_t* shipOrderArchiveReply(uint32_t side){
    if(side&ShipOrderSigned)return L"纪绯羽：姚苇的广播我听完了。他叫我等他。那时我只盯着关门的钟。";
    if(side&ShipOrderSealed)return L"纪绯羽：闭舱时间公开，声音留给姚苇。你给了他拒绝的权利。我没有。";
    if((side&ShipOrderLogs)==ShipOrderLogs)return L"纪绯羽：你带来了两份底稿。那四十七秒，原来没有任何一边真正等到。";
    return L"纪绯羽：第一轮我没抓住绳子。再给我一轮，我能把他们拉回来。";
}

inline const auto& shipOrderStops(){
    static const std::array<Stop,4> stops={{
        {Kind::ShipOrder,0,-5.2f,-18.f,L"停走的计时器",L"钟响以前 · 四十七秒",
            L"林照夜：封舱铃响过两遍。第二遍之后，我听见有人从里面敲门。\n计时器比指令记录慢四十七秒。去动力舱找原声。校验座要两个人，你可以让回声站在黄线内，再去碰读头。",
            {.99f,.73f,.41f}},
        {Kind::ShipOrder,1,5.35f,9.f,L"医务舱录音匣",L"关门前的一句话",
            L"不明乘员：我叫姚苇。两个人已经过去了。还有一个，我背得动。再等我四十秒。\n舱门旁的记录上，他们三人都被标成了设备。",
            {.53f,.82f,.98f}},
        {Kind::ShipOrder,2,1.0f,23.f,L"隔舱接令盘",L"四十七秒空白",
            L"纪绯羽：延迟封舱四十七秒，把最后三名乘客移到撤离名单。\n回执里只收到第二句，时间戳显示舱门那时已经闭合。",
            {.76f,.65f,1.f}},
        {Kind::ShipOrder,3,-5.0f,32.f,L"撤离留声台",L"谁能听见录音",
            L"许知弦：两份副本放在一起，能证明当时里面有人。随撤离广播发送，所有人都能听见姚苇的声音。也可以只公开闭舱时间，原声交给当事人自己决定。",
            {.99f,.76f,.54f}}
    }};
    return stops;
}
