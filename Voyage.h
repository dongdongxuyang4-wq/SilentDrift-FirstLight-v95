#pragma once

enum class VoyageLeg { Rescue, Dispatch, Harbor, Done };

struct VoyageGuide {
    const wchar_t* instruction=L"继续当前章节";
    const Stop* stop=nullptr;
    const wchar_t* markerName=nullptr;
    V marker{};
};

inline VoyageLeg voyageLeg(const Save& save){
    if(save.rescueStage<4)return VoyageLeg::Rescue;
    if(save.dispatchStage<DispatchComplete)return VoyageLeg::Dispatch;
    if(!save.harborArrived)return VoyageLeg::Harbor;
    return VoyageLeg::Done;
}

inline VoyageGuide voyageGuide(const Game& game){
    const Save& save=game.s;
    const auto leg=voyageLeg(save);
    if(leg==VoyageLeg::Done)return {L"第十九舰已靠岸，可从泊位乘沿岸接驳。"};
    if(save.chapter==1)return {L"继续逃生舰主线，抵达盐海后再联系第十一舰。",game.route()};
    if(save.chapter==4&&leg!=VoyageLeg::Dispatch&&(save.finalArc&ArchiveDuel)&&!bit(save.dead,CaptainId))
        return {L"先解决控制环的决斗，再乘升降梯离开。",&archiveStops()[4]};
    if(save.chapter==2&&leg!=VoyageLeg::Harbor){
        if(save.ending&&bit(save.archive,2))return {L"乘维护船去第十一舰。",&shoreStops()[10]};
        return {save.ending?L"跟随主线接收晨昏带频率。":L"在盐海收集残响并完成潮汐信标。",game.route()};
    }
    if(leg==VoyageLeg::Rescue){
        if(save.chapter==4)return {L"乘零号升降梯返回晨昏带。",&archiveStops()[0]};
        if(!(save.dawn&DawnWardOpen))return {L"去蓝窗医院领取配电图。",&dawnStops()[1]};
        if(!(save.relayDone&DawnRelayDone)){
            if(!bit(save.relaySeen,0))return {L"在暗潮检修台查看应急输电线。",&relayStops()[0]};
            if(!bit(save.relayPower,0))return {L"靠近应急电源，按 F 送电。",nullptr,L"应急电源",relaySource(3)};
            return {L"等活动中继接通导灯，按 R 稳住电压。",nullptr,L"活动中继",relayTrack(game.relay.phase)};
        }
        if(game.rescue.active){
            if(save.rescueStage==2)return {save.rescueRoute==1?L"在踏板录回声，再到牵引台按 F。":L"闸锁亮金时，在闸前按 R。"};
            return {game.rescue.ambush?L"在转运舱附近迎战，Q 可分享护盾。":L"留在转运舱附近，跟着它走。"};
        }
        return {save.rescuePaused?L"回蓝窗撤离台继续已保存的撤离。":L"到蓝窗撤离台选择西堤或内轨。",&rescueStops()[0]};
    }
    if(leg==VoyageLeg::Dispatch){
        if(save.chapter==3){
            if(save.dawnChoice)return {L"乘零号升降梯进入档案环。",&dawnStops()[9]};
            return {L"继续晨昏带主线，在折光塔完成供电分配。",game.route()};
        }
        const bool west=save.rescueRoute==1;
        const auto& desks=dispatchStops();
        if(!game.dispatchReady()){
            if(!bit(save.relaySeen,1))return {L"在分路检修台查看档案环的两条线。",&relayStops()[1]};
            if(!bit(save.relayPower,1))return {L"靠近抄录线电源，按 F 送电。",nullptr,L"抄录线电源",relaySource(4)};
            return {west?L"在紫色踏板按 V，恢复离岸航迹。":L"在琥珀踏板按 V，恢复候船留声。",
                nullptr,west?L"紫色踏板":L"琥珀踏板",relayEchoMark(west?0:1)};
        }
        if(save.dispatchStage==DispatchAvailable)return {L"到错签受理窗核对蓝窗的交接单。",&desks[0]};
        if(save.dispatchStage==DispatchDecode)return {west?L"留回声在紫色踏板，重放时站上另一块。":L"在收件踏板上等金灯，再按 R。"};
        if(save.dispatchStage==DispatchChallenge)return {L"在旧时校验台启动校验。",&desks[1]};
        if(save.dispatchStage==DispatchFight)return {L"用引钟术或精准格挡打开外壳。",&desks[1]};
        return {L"带着改签单去迟到件投递窗。",&desks[2]};
    }
    if(save.chapter==4)return {L"向南乘零号升降梯，回到第十一舰。",&archiveStops()[0]};
    if(save.chapter==3)return {L"搭维护船回盐海，选择「去长风角」。",&dawnStops()[0]};
    const auto& harbor=harborStops();
    if(save.harborBerth)return {L"去选定的泊位，等船就位后按 E 接缆绳。",&harbor[save.harborBerth==1?3:4]};
    if(!save.harborAccepted)return {L"在长风角应答站接通第十九舰的频道。",&harbor[0]};
    if(save.harborMarks==HarborAll)return {L"回应答站为第十九舰选一个泊位。",&harbor[0]};
    if(!game.nearHarbor())return {L"回迟潮海峡，完成剩余的引航记录。",&harbor[0]};
    return {L"勘查引水灯、空中风向和候潮台，顺序由你决定。"};
}
