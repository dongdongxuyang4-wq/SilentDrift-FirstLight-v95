#pragma once
// Silent Drift v138 | Dawn's unlit planter. Scripted, non-modal narrative cues;
// authoring asset only. Never mutates the world, inventory, camera, route or save.
namespace GardenStory138 {
    enum class Beat { NoteClosed, DryLever, ValveOpened, TrayWatered, RevisitedWet };
    struct Cue { const wchar_t* subtitle; float holdSeconds; };
    // on-screen lifetime is not a pause. Fire on the action edge, not every frame.
    // "alongside" means the existing companion is physically present in this scene.
    // A recruited companion away on the ship must use the solo fallback.
    inline Cue line(Beat beat, bool alongside) {
        switch (beat) {
        case Beat::NoteClosed:
            return {L"纸角压在隔板下。槽里是干的，一道旧水痕通向水栓。", 3.8f};
        case Beat::DryLever:
            return {L"扳片抬起来，又落了回去。槽底没有水。", 3.0f};
        case Beat::ValveOpened:
            return {L"水停在槽口。沿槽外走到另一头，压下铜柄。", 3.1f};
        case Beat::TrayWatered:
            return alongside
                ? Cue{L"林照夜：「到了。你看最小的那棵。」", 3.1f}
                : Cue{L"靠里的那棵芽轻轻一偏，又站直了。", 3.1f};
        case Beat::RevisitedWet:
            return {L"扳片已经落回原处。最里一棵芽脚下的土也是湿的。", 3.5f};
        }
        return {L"",0.0f};
    }
    // Measured from the accepted tray press, not from entry to the area. Values are
    // optional visual staging marks; the world state and interaction complete at press.
    // If the shot cannot show a reaction, use this plain-text solo fallback instead.
    inline const wchar_t* soloWithoutShootMotion(){
        return L"最里一棵芽脚下的土，颜色也深了一层。";
    }
    constexpr float leverDownAt = 0.0f;
    constexpr float lipClearsAt = 0.16f;
    constexpr float reachesExistingRootsAt = 0.78f;
    constexpr float responseAt = 0.92f;
}
// Integration:
// 1. Preserve DawnRecord[2] original paper verbatim. Only after voluntary reading,
//    and only while nearby, use NoteClosed; no quest acceptance/marker or map override.
// 2. Optional wrong-order response DryLever on true interaction, not on proximity.
//    No bag item or water bucket, so inventory fullness is not a gate. Busy hand /
//    dialogue / combat: defer to normal input ownership, do not queue a future action.
// 3. Successful valve open -> ValveOpened once. A player can leave and resume using
//    the existing runtime state; never write new checkpoint, record bit or ending.
// 4. TrayWatered only on first real transfer, after water reaches the existing roots.
//    Preserve live input/camera; if real combat/dialogue or leaving interrupts before
//    responseAt, drop the pending line, not the world effect. No follow-up forced line.
// 5. RevisitedWet on voluntary examination only while the in-world tray is wet.
//    Don't assert next-day growth or persistent completion. No repeats from lingering.
// No graphics, generated images, music, or tests in this handoff.