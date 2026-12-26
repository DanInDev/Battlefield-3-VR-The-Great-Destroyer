// The jet's stick and grab handles by hand: the game's side (jetgripsrun.h; the rule in jetgrips.h).

#include "jetgripsrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "handpose.h"
#include "input.h"
#include "jetgrips.h"
#include "jetwholerun.h"
#include "log.h"
#include "mountseat.h"
#include "takeoffrun.h"
#include "thumbsuprun.h"
#include "weaponwords.h"

namespace jetgripsrun {
namespace {

std::atomic<bool> g_on{jetgrips::kDefault};

// Where the room stands in the jet, from the view builder's thread.
SRWLOCK g_lock = SRWLOCK_INIT;
float g_shift[3] = {};
ULONGLONG g_shiftAt = 0, g_scriptedAt = 0;  // the last build of the seat's own picture, and of a scripted shot's there

// The drawing thread's own.
jetgrips::Hand g_hand[2];
jetgrips::Stick g_stick;
ULONGLONG g_handAt[2] = {};
float g_most = 0.0f;  // the stick's furthest this hold

constexpr ULONGLONG kStale = 300;     // ms of a scripted shot, or without that hand: let go
constexpr ULONGLONG kStalled = 2000;  // ... of no picture at all: a hitch lets go of nothing (the room stands where it stood in the jet)

const char* Side(int side) { return side ? "right" : "left"; }

void SayOff(int side, int which, jetgrips::Why why, float held) {
    if (which == jetgrips::kStick)
        Log("Jet grips: the %s hand off the stick after %.1f s: %s (tilted at most %.0f degrees; it steers nothing)", Side(side), held, jetgrips::WhyWords(why), g_most * jetgrips::kTilt);
    else
        Log("Jet grips: the %s hand off %s after %.1f s: %s", Side(side), jetgrips::Name(which, side), held, jetgrips::WhyWords(why));
}

}  // namespace

void ReadWords(char* text) {
    bool on = jetgrips::kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "jetgrips")) {
            int v = 1;
            std::sscanf(at + 8, "%d", &v);
            on = v != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Jet grips: %s", on ? "on (weapon.txt jetgrips 1, the default): in the jet's back seat a squeezed grip takes the stick or a grab handle"
                                : "off (weapon.txt jetgrips 0): the hands pass through the jet's stick and handles");
}

bool On() { return g_on.load(std::memory_order_relaxed); }

void NoteEye(const jetseat::Frame& jet, const float* gameEye, const float* move, const float* head, bool scripted) {
    // (Only the jet's own back seat, its frame as measured (the mesh's x to the viewer's left), and a head whose place is known: with none it's all nought.)
    if (scripted && mountseat::Jet() == jetseat::Kind::kBack) {
        AcquireSRWLockExclusive(&g_lock);
        g_scriptedAt = GetTickCount64();
        ReleaseSRWLockExclusive(&g_lock);
    }
    if (scripted || !(On() || jetwholerun::On()) || mountseat::Jet() != jetseat::Kind::kBack || !(jet.rightDot < 0.0f) || (head[0] == 0.0f && head[1] == 0.0f && head[2] == 0.0f))
        return;
    float world[3], eye[3], shift[3];
    for (int i = 0; i < 3; ++i)
        world[i] = gameEye[i] + move[i] - jet.place[i];
    jetseat::IntoJet(jet, world, eye);
    for (int i = 0; i < 3; ++i) {
        shift[i] = eye[i] - head[i];
        if (!std::isfinite(shift[i]) || std::fabs(shift[i]) > 20.0f)
            return;
    }
    AcquireSRWLockExclusive(&g_lock);
    std::memcpy(g_shift, shift, sizeof(g_shift));
    g_shiftAt = GetTickCount64();
    ReleaseSRWLockExclusive(&g_lock);
}

bool RoomShift(float* shift) {
    AcquireSRWLockShared(&g_lock);
    std::memcpy(shift, g_shift, sizeof(g_shift));
    const bool known = g_shiftAt != 0;
    ReleaseSRWLockShared(&g_lock);
    return known;
}

void Hand(int side, float squeeze, float seconds, float* glove) {
    if (side != 0 && side != 1)
        return;
    const ULONGLONG now = GetTickCount64();
    jetgrips::Hand& h = g_hand[side];
    if (now - g_handAt[side] > kStale) {  // (not seen for a while, or the seat's first picture: as new)
        if (h.on != jetgrips::kNone) {
            if (h.on == jetgrips::kStick)
                g_stick = {};
            Log("Jet grips: the %s hand off %s: its controller not seen", Side(side), jetgrips::Name(h.on, side));
        }
        h = {};
    }
    g_handAt[side] = now;
    float shift[3];
    AcquireSRWLockShared(&g_lock);
    std::memcpy(shift, g_shift, sizeof(shift));
    const ULONGLONG since = g_shiftAt ? now - g_shiftAt : ~0ull;
    const jetgrips::Seen seen = !g_shiftAt || (since > kStale && g_scriptedAt > g_shiftAt) ? jetgrips::Seen::kGone
                                : !On()                                                    ? jetgrips::Seen::kOff
                                : since > kStalled                                         ? jetgrips::Seen::kStalled
                                                                                           : jetgrips::Seen::kHere;
    ReleaseSRWLockShared(&g_lock);
    float inJet[12];
    jetgrips::IntoMesh(shift, glove, inJet);
    const int was = h.on;
    const jetgrips::Why why = jetgrips::Step(h, side, seen, squeeze, seconds, g_hand[1 - side].on, inJet, g_stick, takeoffrun::Awaited() && thumbsuprun::Signs(side));
    if (h.shown != jetgrips::kNone)
        jetgrips::OutOfMesh(shift, inJet, glove);
    static ULONGLONG s_said = 0;
    switch (why) {
    case jetgrips::Why::kStill:
        if (h.on == jetgrips::kStick)
            g_most = std::fmax(g_most, std::sqrt(g_stick.right * g_stick.right + g_stick.ahead * g_stick.ahead));
        break;
    case jetgrips::Why::kTook:
        g_most = h.on == jetgrips::kStick ? 0.0f : g_most;
        input::Buzz(side, 0.25f, 0.025f);
        Log("Jet grips: the %s hand on %s, its palm %.0f cm off where it lies (weapon.txt jetgrips 0: never)", Side(side), jetgrips::Name(h.on, side), h.off * 100.0f);
        break;
    case jetgrips::Why::kTooFar:
    case jetgrips::Why::kBusy:
        if (now - s_said > 2000) {
            s_said = now;
            if (why == jetgrips::Why::kBusy)
                Log("Jet grips: the %s hand squeezed at what the other hand holds (%s): not taken", Side(side), jetgrips::Name(g_hand[1 - side].on, 1 - side));
            else
                Log("Jet grips: the %s hand squeezed %.0f cm from the nearest hold: not taken (within %.0f)", Side(side), h.off * 100.0f, jetgrips::kReach * 100.0f);
        }
        break;
    default:
        input::Buzz(side, 0.15f, 0.020f);
        SayOff(side, was, why, h.held);
        break;
    }
}

void Fingers(int side, handpose::Fingers& fingers) {
    if (side != 0 && side != 1)
        return;
    const float by = jetgrips::Shown(g_hand[side]);
    fingers.held = by > 0.0f ? jetgrips::FingersOf(g_hand[side].shown, side) : nullptr;
    fingers.heldBy = by;
}

bool Holding(int side) { return (side == 0 || side == 1) && g_hand[side].shown != jetgrips::kNone && GetTickCount64() - g_handAt[side] <= kStale; }

bool Stick(float& right, float& ahead) {
    right = g_stick.right, ahead = g_stick.ahead;
    return (g_hand[0].on == jetgrips::kStick && Holding(0)) || (g_hand[1].on == jetgrips::kStick && Holding(1));
}

}  // namespace jetgripsrun
