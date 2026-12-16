#pragma once

inline constexpr uint32_t ShoreRadioStarted=1u<<4,ShoreRadioWest=1u<<5,ShoreRadioEast=1u<<6,
    ShoreRadioPublic=1u<<7,ShoreRadioWatch=1u<<8;
inline constexpr uint32_t ShoreRadioTones=ShoreRadioWest|ShoreRadioEast,
    ShoreRadioResult=ShoreRadioPublic|ShoreRadioWatch,
    ShoreRadioMask=ShoreRadioStarted|ShoreRadioTones|ShoreRadioResult;
inline constexpr float ShoreRadioRange=4.35f,ShoreRadioCycle=3.4f,
    ShoreRadioOpen=.58f,ShoreRadioClose=.91f,ShoreRadioHold=2.6f;
inline constexpr float ShoreRadioCineDuration=8.72f,ShoreRadioCineReturn=7.65f;

inline const auto& shoreRadioStops(){
    static constexpr std::array<Stop,4> stops={{
        {Kind::ShoreRadio,0,SaltReceiverX,SaltReceiverZ,L"听潮桩",L"渡口还开着",
            L"盐海短波：认准塔顶。西坡挂着两只铜铃，盐脊立着三支瓷管。\n先去哪座都行。靠近天线，等灯变金，用脉冲收录呼号。\n两段收齐了，就来听潮桩西北边的第七码头值班台找我。",{.41f,.83f,.90f}},
        {Kind::ShoreRadio,1,-23,-17,L"西坡转发塔",L"西坡有一声回铃",
            L"西坡这段呼号夹着一声回铃。等灯变金，发出脉冲收录。\n也可以先用引钟术稳住信号，再发出脉冲。错过就等下一拍。",{.51f,.76f,.93f}},
        {Kind::ShoreRadio,2,16,-10,L"盐脊转发塔",L"盐脊还在报时",
            L"盐脊这段呼号里还能听见报时声。等灯变金，发出脉冲收录。\n也可以先用引钟术稳住信号，再发出脉冲。错过就等下一拍。",{.73f,.62f,.99f}},
        {Kind::ShoreRadio,3,-34,4,L"第七码头值班台",L"渡口还开着。听见了。",L"",{.51f,.88f,.76f}}
    }};
    return stops;
}

inline constexpr uint32_t shoreRadioTone(int index){return index==0?ShoreRadioWest:ShoreRadioEast;}
inline V shoreRadioKeeper(){
    const auto& desk=shoreRadioStops()[3];
    return {desk.x+2.2f,floorAt(2,desk.x+2.2f,desk.z+.7f),desk.z+.7f};
}
inline uint32_t normalizeShoreRadio(uint32_t side){
    if(!(side&ShoreRadioStarted))return side&~ShoreRadioMask;
    if((side&ShoreRadioTones)!=ShoreRadioTones||(side&ShoreRadioResult)==ShoreRadioResult)
        return side&~ShoreRadioResult;
    return side;
}

struct ShoreRadioRun{
    std::array<float,2> heldUntil{};
    bool held(int index,float time) const{return heldUntil[index]>time;}
    float phase(int index,float time) const{
        return held(index,time)?(ShoreRadioOpen+ShoreRadioClose)*.5f:
            std::fmod(time+index*1.57f,ShoreRadioCycle)/ShoreRadioCycle;
    }
    bool ready(int index,float time) const{
        const float beat=phase(index,time);
        return beat>=ShoreRadioOpen&&beat<=ShoreRadioClose;
    }
};
