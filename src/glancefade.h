#pragma once

// A glance panel's fade (the owner, 2026-12-16: the HUD shown by natural movements): how much of a panel is drawn while its gesture comes and goes, so
// it neither pops up nor vanishes in one frame. The gesture's own start and end (wristglance.h, browglance.h: a dwell, a looser stay, a delay) keep it
// from flickering; this only eases what they say. Header only, no game: tools/browglancetest.cpp checks it.

namespace glancefade {

class Fade {
public:
    explicit Fade(float in = 0.12f, float out = 0.20f) : in_(in), out_(out) {}
    // The share drawn after this frame (0 nothing, 1 all): up over in seconds while shown, down over out seconds after.
    float Step(bool shown, float seconds) {
        seconds = seconds > 0.0f ? seconds : 0.0f;
        level_ += shown ? seconds / in_ : -seconds / out_;
        level_ = level_ < 0.0f ? 0.0f : level_ > 1.0f ? 1.0f : level_;
        return level_;
    }
    float Level() const { return level_; }

private:
    float in_, out_, level_ = 0.0f;
};

}  // namespace glancefade
