#pragma once
#include <algorithm>
#include <cmath>

// Coordinates are screen pixels. Do not feed the player's projected height
// into the vertical anchor: the two characters move at different depths.
class FirstLightBeacon {
    int shoulder_ = 0;
public:
    void reset() { shoulder_ = 0; }

    float place(float targetX, float heroX, float halfWidth, float pixelScale,
                float screenWidth) {
        const float distance = targetX - heroX;
        const float clearance = halfWidth + 34.f * pixelScale;
        const float edge = halfWidth + 14.f * pixelScale;
        const bool leftRoom = heroX - clearance > edge;
        const bool rightRoom = heroX + clearance < screenWidth - edge;
        // Keep the current shoulder during a crossing. Only transfer when
        // the opposite side can take the entire label without an overlap.
        if (!shoulder_ || std::abs(distance) >= clearance)
            shoulder_ = distance < 0.f ? -1 : 1;
        if (!leftRoom && rightRoom) shoulder_ = 1;
        if (!rightRoom && leftRoom) shoulder_ = -1;
        if (std::abs(distance) >= clearance) return targetX;
        return heroX + float(shoulder_) * clearance;
    }
};
