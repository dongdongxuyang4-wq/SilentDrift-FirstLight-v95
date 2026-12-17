#pragma once
#include <algorithm>
#include <optional>
#include <string>

enum class ShipDeck { Lower, Ramp, Lookout };

struct ShipDeckFootprint {
    float west, east, aft, fore;

    constexpr bool contains(float x, float z, float inset = 0.f) const {
        return x >= west + inset && x <= east - inset &&
               z >= aft + inset && z <= fore - inset;
    }
};

inline constexpr ShipDeckFootprint ShipRamp{-8.20f, -5.72f, -26.50f, -16.50f};
inline constexpr ShipDeckFootprint ShipLookout{-8.20f, 3.40f, ShipRamp.fore, -10.55f};
inline constexpr ShipDeckFootprint ShipServicePassage{5.18f, 7.62f, -10.68f, -4.32f};
inline constexpr float ShipLookoutHeight = 4.40f;
inline constexpr float ShipLookoutSlab = .22f;

// One physical survey plate. Its in-world engraving, interaction volume and
// close shot all read the very same copper trace; no new save fields.
namespace Survey116{
    inline constexpr float x=ShipLookout.west+1.445f,z=ShipLookout.fore+.069f;
    inline constexpr float u[]{-.742f,-.63f,-.48f,-.38f,-.24f,-.13f,.06f,.24f,.44f,.58f,.742f};
    inline constexpr float v[]{.62f,.64f,.74f,.705f,.722f,.80f,.785f,.71f,.728f,.671f,.659f};
    inline constexpr float spacing=.047f;
    inline constexpr wchar_t inspect[]=L"旧水线 · 窗下的铜尺",measure[]=L"旧水线 · 三枚铆钉";
    inline constexpr wchar_t miss[]=L"旧水线 · 错开一格",seat[]=L"旧水线 · 一条小船";
    inline constexpr wchar_t reply[]=L"旧水线 · 最后一个人";
    inline constexpr wchar_t together119[]=L"旧水线 · 窗边的两个人";
    inline bool plate(const std::wstring& label116){
        return label116==inspect||label116==measure||label116==miss||label116==seat||label116==reply||label116==together119;
    }
}
inline constexpr float ShipWalkerRadius = .25f;

inline float shipDeckHeight(ShipDeck deck, float z) {
    if (deck == ShipDeck::Lookout) return ShipLookoutHeight;
    if (deck == ShipDeck::Lower) return 0.f;
    const float progress = std::clamp((z - ShipRamp.aft) / (ShipRamp.fore - ShipRamp.aft), 0.f, 1.f);
    return progress * progress * (3.f - 2.f * progress) * ShipLookoutHeight;
}

inline bool shipRampLane(float x) {
    return x >= ShipRamp.west + ShipWalkerRadius && x <= ShipRamp.east - ShipWalkerRadius;
}

inline bool lowerShipRampBlocked(float x, float z) {
    return z > ShipRamp.aft && ShipRamp.contains(x, z, -ShipWalkerRadius);
}

inline bool validShipDeckPosition(ShipDeck deck, float x, float z) {
    switch (deck) {
    case ShipDeck::Lower: return true;
    case ShipDeck::Ramp: return shipRampLane(x) && z >= ShipRamp.aft && z < ShipRamp.fore;
    case ShipDeck::Lookout:
        return ShipLookout.contains(x, z, ShipWalkerRadius) ||
               (shipRampLane(x) && z >= ShipLookout.aft && z < ShipLookout.aft + ShipWalkerRadius);
    }
    return false;
}

// A movement substep selects a support surface. An empty result means a rail
// or the side of the ramp blocks the proposed horizontal movement.
inline std::optional<ShipDeck> nextShipDeck(ShipDeck current, float fromX, float fromZ, float x, float z) {
    const bool rampLane = shipRampLane(x);
    if (current == ShipDeck::Lower) {
        if (fromZ <= ShipRamp.aft && z >= ShipRamp.aft && z < ShipRamp.fore &&
            shipRampLane(fromX) && rampLane) return ShipDeck::Ramp;
        if (lowerShipRampBlocked(x, z)) return std::nullopt;
        return ShipDeck::Lower;
    }
    if (current == ShipDeck::Ramp) {
        if (!rampLane) return std::nullopt;
        if (z < ShipRamp.aft) return ShipDeck::Lower;
        if (z >= ShipRamp.fore)
            return ShipLookout.contains(x, z + ShipWalkerRadius, ShipWalkerRadius)
                ? std::optional{ShipDeck::Lookout} : std::nullopt;
        return ShipDeck::Ramp;
    }
    if (z < ShipLookout.aft + ShipWalkerRadius && rampLane && shipRampLane(fromX)) {
        if (z >= ShipLookout.aft) return ShipDeck::Lookout;
        if (z >= ShipRamp.aft) return ShipDeck::Ramp;
    }
    if (ShipLookout.contains(x, z, ShipWalkerRadius)) return ShipDeck::Lookout;
    return std::nullopt;
}
