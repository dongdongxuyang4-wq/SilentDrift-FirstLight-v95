#pragma once

inline constexpr uint32_t TideOpened=1, TideDelivered=2, TideReceiver=4, TideAirborne=8;
inline constexpr int TideRaidersFirst=26, TideRaidersLast=27;
inline constexpr int tideOrder[]={1,0,2};
inline constexpr float courierSpeed=4.8f;
inline constexpr ShipDeckFootprint TidePostWalls{-15.76f,-10.04f,-14.94f,-9.54f};
inline float tidePostFoundation(){
    const auto w=TidePostWalls;
    return std::max({surface(w.west,w.aft),surface(w.west,w.fore),
        surface(w.east,w.aft),surface(w.east,w.fore)})+.12f;
}
// The southern flight follows the uphill road. Z increases towards the door.
// All elevations here are in world units, independent of the facade proportions.
struct TidePorch {
    static constexpr float west=TidePostWalls.east-.02f;
    static constexpr float east=TidePostWalls.east+2.77f;
    static constexpr float midX=(west+east)*.5f;
    static constexpr float midZ=(TidePostWalls.aft+TidePostWalls.fore)*.5f;
    static constexpr float sill=midZ-1.31f,back=midZ+1.39f,tread=.47f;
    float top=tidePostFoundation()+.45f*1.24f;
    int steps=3;
    float riser=0;
    TidePorch(){
        // Stop extending when the last step meets the uphill road.
        while(steps<14&&top-surface(midX,start())>.273f*(steps+1))++steps;
        riser=std::clamp((top-surface(midX,start()))/(steps+1),.055f,.272f);
    }
    float start() const{return sill-steps*tread;}
    float level(int k) const{return top-riser*(steps-k);}
    bool inside(float x,float z) const{
        return x>=west&&x<=east-.18f&&z>=start()&&z<=back-.18f;
    }
    int index(float z) const{
        if(z>=sill)return steps;
        return std::clamp(int((z-start())/tread),0,steps-1);
    }
    float support(float x,float z) const{
        return std::max(surface(x,z),level(index(z)));
    }
    bool railBetween(float ax,float az,float bx,float bz) const{
        // The bottom is open in both directions. Do not block a character
        // already travelling along the road on the outside of the railing.
        if(inside(ax,az)==inside(bx,bz))return false;
        if(std::min(az,bz)<start())return false;
        return true;
    }
};
inline const TidePorch& tidePorch(){
    static const TidePorch layout;
    return layout;
}

inline const auto& tideStops(){
    static constexpr std::array<Stop,8> stops={{
        {Kind::TideHub,0,-8,-12,L"回潮驿站",L"等一封从海上寄来的信",
         L"林照夜把湿地图压在桌角。上面画着三条旧邮路。\n「护送鹭灯、找回三枚频标、把纸翼送回北岸。分开做也行。等都走过一遍，我们再决定把路线留给谁。」",{.99f,.76f,.45f}},
        {Kind::TideEscort,0,-29,16,L"白石邮亭",L"鹭灯不认旧时刻表",
         L"鹭灯抖了抖纸翼。它以前沿白石路给独自留守的人送药。\n跟着鹭灯走，守卫会在石坎附近拦路。离开太远时，它会停下等你。",{.98f,.68f,.37f}},
        {Kind::TideReceiver,0,26,18,L"潮痕接收站",L"有人改了三次频段",
         L"沈见潮：「旧频段在潮底。先敲琥珀，再敲青蓝，最后敲淡紫。靠近各自的频标，用 F 发一次脉冲。错了就听下一声。」",{.41f,.87f,.95f}},
        {Kind::TideRelay,0,20,27,L"青蓝频标",L"第二声短波",
         L"底座刻着两条并行的线。三声短波中，这里该是第二声。",{.40f,.89f,1.f}},
        {Kind::TideRelay,1,27,9,L"琥珀频标",L"第一声短波",
         L"调谐盘边嵌着一小块橙色盐晶。三声短波中，这里最先响应。",{1.f,.71f,.34f}},
        {Kind::TideRelay,2,34,27,L"淡紫频标",L"第三声短波",
         L"淡紫色的罩壳内装着一只机械秒针。它会等另外两声都响过。",{.80f,.66f,1.f}},
        {Kind::TideFlight,0,-46,102,L"北岸试翼台",L"纸翼沿着风去",
         L"程回音把纸翼交到你手里。朝正东方跳，在空中再按空格打开滑翔翼，沿着三道青色风标走。风标会轻轻托住你。\n落地可以返回试翼台重试。",{.59f,.90f,.93f}},
        {Kind::TideDock,0,-46,33,L"白石泊点",L"鹭灯停在长椅上",
         L"岸边的人把灯罩擦了一遍，留下半张今天的药单。鹭灯把它夹在翼骨里。",{.99f,.76f,.46f}}
    }};
    return stops;
}

inline V courierWaypoint(int i){
    static constexpr float points[][2]={{-29,16},{-37,21},{-43,27},{-46,33}};
    const float x=points[i][0],z=points[i][1];
    return {x,surface(x,z),z};
}
inline V tideWind(int i){
    static constexpr V points[]={{-38,21.8f,103},{-28,21.1f,103.8f},{-18,20.5f,105.2f}};
    return points[i];
}

struct TideRun {
    V courier{};
    int leg=0,gate=0;
    float integrity=100.f;
    bool escort=false,ambush=false,flight=false,lifted=false;
};
