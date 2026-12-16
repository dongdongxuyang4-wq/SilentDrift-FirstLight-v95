#pragma once

inline constexpr float RevealReadoutTime=3.62f;
inline constexpr float RevealBreakTime=8.23f;
inline constexpr float RevealShoreTime=8.57f;
inline constexpr float RevealHandoffTime=14.20f;
inline constexpr float RevealDuration=15.55f;

enum class RevealTestimony{None,Public,Sealed};

inline const wchar_t* revealLine(float time,bool signature,RevealTestimony testimony=RevealTestimony::None){
    if(time<.42f)return L"";
    if(time<RevealReadoutTime)return L"林照夜：看那颗星。刚才也是这样亮的。";
    if(time<5.84f)return L"男主：它替玩家记了六千零二十一次。我一次也想不起来。";
    if(time<RevealBreakTime)
        return signature?L"男主：给下一轮的我……这一句，是我写的。":
            L"林照夜：那就给这一次留点东西。别再按重开了。";
    if(time<9.62f)return L"";
    if(time<12.04f)return L"盐海短波：渡口还开着。认得灯的话，就往这边走。";
    if(time<RevealHandoffTime){
        if(testimony==RevealTestimony::Public)return L"主角：广播还能传到这里。也许姚苇听得见。";
        if(testimony==RevealTestimony::Sealed)return L"主角：原声在我这里。等见到姚苇，再交给他。";
        return L"主角：这句话，舰桥里从来没播过。";
    }
    return L"";
}
