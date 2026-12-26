#pragma once

// The M1014's bolt handle, and the train M9's slide, drawn back by the player's hand: when its sound is played (src/hands.cpp's shotgun part and
// PistolSlide). Once a squeeze, as the handle passes 2 cm (the slide, whose whole travel is 4.6: 8 mm); the scrape's loudest, 0.17 s into its clip, is then about where the handle stops. Not when the bolt was held open as the hand took it (that's the
// small tug that lets it go). Pure: tools/handlevelstest.cpp L5.

namespace tubelever {

constexpr float kAt = 0.020f;       // m from home
constexpr float kSlideAt = 0.008f;  // ... the M9's slide

class Drawn {
public:
    // This frame: a hand on the handle, and the bolt back this far (m). True: play it now.
    bool Frame(bool held, float back, float at = kAt) {
        if (held && !held_)
            armed_ = was_ < at || back < at;  // (from home: a quick pull is past 2 cm in its first frame)
        held_ = held, was_ = back;
        if (!held || !armed_ || back < at)
            return false;
        armed_ = false;
        return true;
    }

private:
    bool held_ = false, armed_ = false;
    float was_ = 1.0f;  // the last frame's
};

}  // namespace tubelever
