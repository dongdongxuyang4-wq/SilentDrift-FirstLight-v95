#pragma once

inline constexpr float ArchiveDockShot=3.48f,ArchiveWalkShot=7.02f,
    ArchiveArrivalReturn=11.18f,ArchiveArrivalDuration=12.24f;
inline constexpr float ArchiveOpenSheet=1.76f,ArchiveReadSignature=3.17f,
    ArchiveSignatureReturn=7.42f,ArchiveSignatureDuration=8.46f;
inline constexpr V ArchiveLiftLower{7.f,0.f,91.f};
inline constexpr V ArchiveLiftUpper{0.f,0.f,-24.f};
inline constexpr float ArchiveLiftDuration=6.40f;
inline constexpr V ArchiveWorldOrigin{
    DawnWorldOrigin.x+ArchiveLiftLower.x-ArchiveLiftUpper.x,41.f,
    DawnWorldOrigin.z+ArchiveLiftLower.z-ArchiveLiftUpper.z
};

inline V archiveLiftWorldPosition(float progress){
    const V lower=V{ArchiveLiftLower.x,floorAt(3,ArchiveLiftLower.x,ArchiveLiftLower.z),ArchiveLiftLower.z}
        +DawnWorldOrigin;
    const V upper=V{ArchiveLiftUpper.x,floorAt(4,ArchiveLiftUpper.x,ArchiveLiftUpper.z),ArchiveLiftUpper.z}
        +ArchiveWorldOrigin;
    return mix(lower,upper,smooth(progress));
}

struct ArchiveDocket {
    const wchar_t* title;
    const wchar_t* record;
    const wchar_t* arrival;
    V color;
    int stamps;
};
inline const ArchiveDocket& archiveDocket(int allocation){
    static constexpr ArchiveDocket ward{
        L"蓝窗医院交接单",
        L"本班配电回执。医院和储水的八站满载，三楼设备恢复。护士白芦笙签了交接单。\n附页列着其余三十八站的地址。今晚，这些站还得点备用灯。",
        L"白芦笙：交接单上有我的签名。别漏了背面那三十八站。",
        {1.f,.79f,.43f},DawnEssentialStations
    };
    static constexpr ArchiveDocket shared{
        L"四十六站应答单",
        L"本班配电回执。四十六站各领一份节电配额。应答共四十六条，最后一条来自蓝窗医院。\n白芦笙在表尾写道：「两间病房并到一层，转运床从东门进。」",
        L"白芦笙：我们最后报到。医院那条搬床记录也请留着。",
        {.49f,.86f,1.f},DawnStationCount
    };
    static constexpr ArchiveDocket relay{
        L"零号升降井收件单",
        L"档案环收到了升降井的进站记录。回执上保留了签收的实际时刻。",
        L"收件窗亮了。升降梯的到站时间已经记下。",
        {.74f,.82f,.93f},0
    };
    return allocation==1?ward:allocation==2?shared:relay;
}
