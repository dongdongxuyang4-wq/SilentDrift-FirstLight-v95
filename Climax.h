#pragma once

inline constexpr float ArchiveDuelCloseShot=4.28f;
inline constexpr float ArchiveDuelDraw=8.08f;
inline constexpr float ArchiveDuelHandoff=11.38f;
inline constexpr float ArchiveDuelDuration=13.32f;

inline constexpr float ArchiveClimaxDuration=8.6f;
inline constexpr float ArchiveClashTime=2.08f;
inline constexpr float ArchiveRecoilTime=2.91f;
inline constexpr float ArchiveClimaxReply=6.0f;

enum class ClimaxShot { Approach, Clash, Recoil };
inline ClimaxShot climaxShot(float time){
    if(time<ArchiveClashTime)return ClimaxShot::Approach;
    if(time<ArchiveRecoilTime)return ClimaxShot::Clash;
    return ClimaxShot::Recoil;
}

enum class FinishSource { Blade, Parry, Pulse, Spell, Echo };

struct ArchiveFinish {
    FinishSource source=FinishSource::Blade;
    V hero{},captain{},origin{};
    int combo=1;
};

inline constexpr float ArchiveFinishContact=.48f;
inline constexpr float ArchiveFinishPortrait=2.80f;
inline constexpr float ArchiveFinishHandoff=8.18f;
inline constexpr float ArchiveFinishDuration=8.65f;

inline constexpr float ArchiveKeyOffer=5.32f;
inline constexpr float ArchiveEndingResolve=4.64f;
inline constexpr float ArchiveEndingCoast=9.1f;
inline constexpr int ArchiveCoastFrames=81;
inline constexpr float ArchiveCoastFps=24.f;
inline constexpr float ArchiveEndingHandoff=12.66f;
inline constexpr float ArchiveEndingDuration=13.8f;
inline constexpr float ArchiveFarewellClose=4.14f;
inline constexpr float ArchiveFarewellHorn=6.42f;
inline constexpr float ArchiveFarewellHandoff=10.86f;
inline constexpr float ArchiveFarewellDuration=12.06f;
inline constexpr float ArchiveLettersStamp=3.16f;
inline constexpr float ArchiveLettersHandoff=6.08f;
inline constexpr float ArchiveLettersDuration=7.26f;
inline constexpr float ShipOrderCut=3.75f;
inline constexpr float ShipOrderSend=5.10f;
inline constexpr float ShipOrderHandoff=9.25f;
inline constexpr float ShipOrderDuration=10.05f;
