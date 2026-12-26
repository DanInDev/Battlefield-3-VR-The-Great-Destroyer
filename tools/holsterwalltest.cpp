// The gun shown from the squeeze on (src/holsternow.h) at a wall, in solidtest's own made-up world (tools/solidtest.cpp taken in whole, its main left out): given
// to the solid world from its first picture (hands.cpp's NowSolidGun), as the game's own is after it, under the same gun's number.
//   HW1  drawn close to a wall: its muzzle outside of it from 0.2 s on, before the game's own comes, and where it is as that one takes over
//   HW2  ... not given to it, as it was at first: in the wall all the while, then a jump (what HW1 is for)
// Usage: holsterwalltest (from the repository's folder). The exit code is the number of failed checks.

#define main SolidTestMain
#include "solidtest.cpp"
#undef main

namespace {

struct Seen {
    float deep = 0.0f;  // the muzzle in the wall, from kIn after the squeeze till the game's own is there: the most
    float jump = 0.0f;  // the most the muzzle moves from one picture to the next from kIn on, the hand still
};
constexpr float kIn = 0.20f;  // the answers' way (2 pictures or more), then the push eased in over solid::kEaseIn
Seen Drawn(bool given, float into, float degrees, float hz, int late) {
    Sim s = Standing(hz, late);
    s.noise = 0.0f;
    s.boxes.push_back(s.WallAhead(-into, degrees));
    s.gun = false;  // (the other one put away: no gun in a hand)
    s.Run(0.5f);
    Seen seen;
    float was[3] = {};
    const int show = static_cast<int>(0.33f * hz + 0.5f), after = static_cast<int>(kIn * hz + 0.5f);
    for (int k = 0; k < static_cast<int>(1.2f * hz); ++k) {
        s.gun = given || k >= show;
        s.Frame();
        if (k >= after && k < show)
            seen.deep = std::fmax(seen.deep, Past(s.boxes[0], s.drawnTip));
        if (k > after)
            seen.jump = std::fmax(seen.jump, solid::Apart(s.drawnTip, was));
        std::memcpy(was, s.drawnTip, sizeof(was));
    }
    return seen;
}

void Rows() {
    Seen with, without;
    float least = 1.0f;
    int cases = 0;
    for (const float hz : {60.0f, 72.0f, 90.0f, 144.0f})
        for (const float into : {0.08f, 0.15f, 0.25f, 0.35f})
            for (const float degrees : {0.0f, 25.0f, -40.0f}) {
                const Seen a = Drawn(true, into, degrees, hz, hz > 100.0f ? 4 : 2), b = Drawn(false, into, degrees, hz, hz > 100.0f ? 4 : 2);
                with.deep = std::fmax(with.deep, a.deep), with.jump = std::fmax(with.jump, a.jump);
                without.deep = std::fmax(without.deep, b.deep), without.jump = std::fmax(without.jump, b.jump);
                least = std::fmin(least, b.jump);
                ++cases;
            }
    Report("HW1", "drawn at a wall: outside of it before the game's own is there, and no jump as that one takes over", with.deep < 0.002f && with.jump < 0.003f, "%d cases: %.1f mm in at the most, %.1f mm from one picture to the next", cases,
           static_cast<double>(with.deep * 1000.0f), static_cast<double>(with.jump * 1000.0f));
    Report("HW2", "... not given to the solid world: in the wall, then a jump", without.deep > 0.2f && least > 0.005f, "%.0f mm in, a jump of %.0f mm at the most, %.0f at the least", static_cast<double>(without.deep * 1000.0f),
           static_cast<double>(without.jump * 1000.0f), static_cast<double>(least * 1000.0f));
}

}  // namespace

int main() {
    Rows();
    std::printf("holsterwalltest: %d failed\n", g_failed);
    return g_failed;
}
