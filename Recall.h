#pragma once

inline constexpr int RecallCapacity=4;
inline constexpr std::array<int,3> RecallInitial{4,2,0},RecallTarget{1,2,3};
inline constexpr const wchar_t* RecallBusNames[]={L"导航",L"照明",L"留声"};
inline constexpr V RecallBusColors[]={{.48f,.87f,.97f},{1,.76f,.42f},{.72f,1,.78f}};

inline const auto& recallStops(){
    static constexpr std::array<Stop,6> stops={{
        {Kind::RecallGate,0,-11.f,-36.f,L"回舰浮标",L"余响归航",L"",{.61f,.90f,1}},
        {Kind::RecallGate,1,0,-25.6f,L"返岸舷门",L"回到无人盐海",L"",{.61f,.90f,1}},
        {Kind::RecallPanel,0,-5.5f,-17.1f,L"后舱分流器",L"导航与照明",L"",{.52f,.86f,.98f}},
        {Kind::RecallPanel,1,7.1f,7.2f,L"机房分流器",L"照明与留声",L"",{1,.75f,.44f}},
        {Kind::RecallPanel,2,-5.4f,24.5f,L"旧式旁路",L"给另一双手留一秒",L"",{.76f,.73f,1}},
        {Kind::RecallBridge,0,0,35.0f,L"出航录音器",L"舷窗第一次打开",L"",{.68f,.96f,.78f}}
    }};
    return stops;
}
inline constexpr V RecallEchoPad{-.15f,0,24.5f};
inline constexpr std::array<std::array<int,2>,3> RecallPairs={{ {0,1},{1,2},{0,2} }};
