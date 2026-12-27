// The thumbs up in the game (thumbsuprun.h; the rules and the pose in thumbsup.h).

#include "thumbsuprun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "fingerfollow.h"
#include "handpose.h"
#include "log.h"
#include "mountseat.h"
#include "skin.h"
#include "thumbsup.h"
#include "weaponwords.h"

namespace thumbsuprun {
namespace {

std::atomic<bool> g_on{thumbsup::kDefault};
thumbsup::Hand g_hand[2];
float g_share[2] = {}, g_up[2] = {-1.0f, -1.0f};
bool g_signs[2] = {};
int g_who = thumbsup::kMarine;

// Whose hand is drawn (docs/research/arms-by-level.md): the pilot's in the jet, Dima's, the bare ones, else the marines' glove.
int Who() {
    if (mountseat::Jet() != jetseat::Kind::kNone)
        return thumbsup::kPilot;
    if (skin::DimaArmsLately())
        return thumbsup::kDima;
    return skin::BareHold() && skin::BareArmsLately() ? thumbsup::kBare : thumbsup::kMarine;
}

}  // namespace

void ReadWords(char* text) {
    bool on = thumbsup::kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "thumbsup")) {
            int v = 1;
            std::sscanf(at + 8, "%d", &v);
            on = v != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Thumbs up: %s", on ? "on (weapon.txt thumbsup 1, the default): an empty hand's fist with the thumb off everything is a thumbs up" : "off (weapon.txt thumbsup 0): the fingers as the controller has them");
}

bool On() { return g_on.load(std::memory_order_relaxed); }

void Step(const bool empty[2], const XrPosef* const grip[2], const float pull[2], const float squeeze[2], float seconds) {
    static ULONGLONG s_said = 0;
    const bool on = On();
    g_who = Who();
    for (int side = 0; side < 2; ++side) {
        thumbsup::Sense s;
        s.free = on && empty[side] && grip[side];
        s.feels = fingerfollow::ThumbFelt(side);
        s.up = fingerfollow::ThumbUp(side);
        s.feels = s.feels || s.up;  // (a test's pretended one)
        s.pull = pull[side], s.squeeze = squeeze[side];
        if (grip[side])
            s.thumb = thumbsup::ThumbSideUp(grip[side]->orientation.x, grip[side]->orientation.y, grip[side]->orientation.z, grip[side]->orientation.w);
        g_up[side] = grip[side] ? s.thumb : -1.0f;
        g_signs[side] = on && grip[side] && thumbsup::Signs(s);
        const bool was = g_hand[side].on;
        g_share[side] = thumbsup::Step(g_hand[side], s, seconds);
        if (g_hand[side].on && !was && GetTickCount64() - s_said > 5000) {
            s_said = GetTickCount64();
            Log("Thumbs up: the %s hand (%s, %s; the thumb's side %.0f degrees from up)", side ? "right" : "left", thumbsup::kWhoName[g_who],
                s.feels ? "the controller feels the thumb off everything" : "a controller that feels no thumb: grip and trigger held, the hand turned thumb up",
                static_cast<double>(std::acos(std::fmin(1.0f, std::fmax(-1.0f, s.thumb))) * 57.29578f));
        }
    }
}

void Fingers(int side, handpose::Fingers& fingers, float by) {
    if (side != 0 && side != 1)
        return;
    fingers.up = g_share[side] * (by > 0.0f ? (by < 1.0f ? by : 1.0f) : 0.0f);
    fingers.upWho = g_who;
}

float Up(int side) { return side == 0 || side == 1 ? g_up[side] : -1.0f; }
float Share(int side) { return side == 0 || side == 1 ? g_share[side] : 0.0f; }
bool Signs(int side) { return (side == 0 || side == 1) && g_signs[side]; }

}  // namespace thumbsuprun
