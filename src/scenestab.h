#pragma once
// The adrenaline shot goes home (weapon.txt "scenestab 1", on without a line; 0: as the game has it). docs/research/scene-hands.md.
//
// Night Shift's dying man on the pavement: the left hand drives an auto-injector into his chest, and the owner saw it stop over him, touching nothing. That's no fault of the
// headset's cameras: the game's own clips of the three men and of the injector (30 pictures a second) set side by side, his chest's real mesh on his bones, have the
// injector's end stop 7.2 to 9.0 cm short of him for the whole of the press, 2.9 seconds of it. The flat game looks down the injector from behind its other end and hides
// it; two eyes see it. So the gap is closed where it is: from the stab's last tenth of a second he and what he holds are moved along the injector till its end is on the
// chest, eased over 0.2 s, held there as the gap goes (kGap), and let go in 0.2 s as the hand lifts. All of him above the hips, so no arm is stretched
// and no shoulder parts; the injector by just the same, so it stays in the glove. The glove itself stays 4 cm clear of him (its lowest edge is that far behind the end).
//
// When: the injector is known by its own mesh (scenehold.h kThings), the stab by the left palm's place in the game's camera (kHeld) with the injector pointing down: in the
// clip's 82.8 seconds with it that's those 88 pictures and no other. Pure: scenestabrun.h runs it, tools/scenestabtest.cpp tests it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

namespace scenestab {

constexpr bool kOnByDefault = true;
constexpr float kHeld[3] = {0.0014f, -0.1930f, 0.5087f};  // the left palm's middle from the game's camera (metres: right, up, ahead) while it presses
constexpr float kIn = 0.12f;                               // so near it: pressing
constexpr float kDown = 0.88f;                             // the injector's end so far down (1: straight)
constexpr float kEase = 0.2f;                              // seconds
constexpr float kHit = 0.9f;                               // of the ease: the end's within 2 mm of him
constexpr float kPress = 0.002f;                           // metres past the gap: on the skin, not over it
// The gap (metres) from the first picture of the press, a value every 0.2 s from the fourth of them (0.13 s).
constexpr float kFrom = 0.133f, kEvery = 0.2f;
constexpr float kGap[] = {.0789f, .0883f, .0877f, .0902f, .0870f, .0796f, .0758f, .0746f, .0759f, .0788f, .0753f, .0723f, .0732f, .0744f};
inline float GapAt(float seconds) {
    const float t = std::clamp((seconds - kFrom) / kEvery, 0.0f, static_cast<float>(std::size(kGap) - 1));
    const int i = std::min(static_cast<int>(t), static_cast<int>(std::size(kGap)) - 2);
    return kGap[i] + (kGap[i + 1] - kGap[i]) * (t - static_cast<float>(i));
}

struct State {
    bool on = false, hit = false;
    float since = 0.0f;  // seconds of this press
    float share = 0.0f;
    float shift[3] = {};  // metres, the world's axes (the arms' space has the same)
};
struct Picture {
    float dt = 0.0f;
    bool injector = false;  // drawn in it
    float axis[3] = {};     // its length, towards the end that goes in
    bool palm = false;
    float at[3] = {};  // the left palm's middle from the game's camera: right, up, ahead
};
// Once a picture. True: this is the picture its end meets him in.
inline bool Step(State& s, const Picture& p) {
    if (!p.injector) {
        s = State{};
        return false;
    }
    const float d[3] = {p.at[0] - kHeld[0], p.at[1] - kHeld[1], p.at[2] - kHeld[2]};
    const float off = p.palm ? std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) : 9.0f;
    const bool was = s.on;
    s.on = off < kIn && -p.axis[1] > kDown;
    if (s.on && !was)
        s.since = 0.0f, s.hit = false;
    const float dt = std::clamp(p.dt, 0.0f, 0.1f);
    s.since += dt;
    s.share = std::clamp(s.share + (s.on ? dt : -dt) / kEase, 0.0f, 1.0f);
    const float by = s.share * s.share * (3.0f - 2.0f * s.share) * (GapAt(s.since) + kPress);
    for (int i = 0; i < 3; ++i)
        s.shift[i] = by * p.axis[i];
    const bool met = s.on && !s.hit && s.share >= kHit;
    s.hit = s.hit || met;
    return met;
}

// Which of his bones go with it (the first-person skeleton's): all but the hips' and the legs'.
constexpr bool Goes(int bone) { return bone < 14 || bone > 36; }
// A palette (3 rows of 4 a bone) moved: bones, its list of the skeleton's; null: all of them.
inline void Move(const State& s, const uint8_t* bones, int count, float* palette) {
    for (int i = 0; i < count; ++i)
        if (!bones || Goes(bones[i]))
            for (int r = 0; r < 3; ++r)
                palette[i * 12 + r * 4 + 3] += s.shift[r];
}

}  // namespace scenestab
