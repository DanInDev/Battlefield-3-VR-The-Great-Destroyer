#pragma once
// The light and laser button (weapon.txt "lightbutton 1"; off by default): the game's own key for the held gun's flashlight and laser, which the mod sent
// from nothing. Kaffarov's basement asks for it in words (the game shows its key), and its case hands the player two guns with a light on each.
//
// The gesture: the hand that is free reaches the light or the laser where it sits on the gun, its grip open, and pulls its trigger: as a real one's
// pressure pad or cap. The game's key goes down once and the game does the rest: light and laser together, as its own key has them.
//
// Why that hand's trigger. Every other control is somebody's already, on every controller there is (Quest 3 and 2, Index, Steam Frame):
//   - A the magazine's on Quest and Index, B its hold the pause menu and its tap the fire mode ("fireselect"), X the reload, Y use and the swap;
//   - the right stick's click the jump, the left's the sprint, both sticks walking, turning, crouch and prone;
//   - both grips the hands': the gun, its front, magazines, handles, doors, ladders, holsters, the events' keys;
//   - the trigger of the hand on the pistol grip fires.
// The trigger of a hand that holds nothing is on every controller, and does one thing already: by the gun it takes the gun's own parts, as the grip does
// (handmag.h: the bolt handle within 12 cm, the seated magazine within 9, a belt fed gun's lid; the M1014's handle). On most guns that reach and the
// module's overlap, by up to three tenths of the module's (tools/lightbuttontest.cpp L3; the M16A4, M4A1, M416, M240, Mk11 and MP7: none). There a pull is
// the nearer one's (LightHas): the gun's own part unless the module is nearer by kHandleNearer, so a hand on the handle as each gun's own hold has it
// always gets the handle, and a hand past the handle at the module isn't robbed by it. Out of the module's reach nothing changes, and with the word off
// nothing anywhere. The grip takes as ever: it is never the light's.
//
// "lightbutton 2": besides, the trigger tapped by the hand that holds the gun's front, wherever along it, let go within kTapMs: no letting go of the gun
// to reach the light, as a pressure pad under the front hand is. Not the default of the word: a finger resting there may tap by mistake.
//
// Never in a scripted scene, during an event's key, in a vehicle or a gun's seat, with the game's menu up or another window in front, nor with the key
// (or the weapon keys: a switch, the fire mode, the grenade launcher's shot) down already: input.cpp's TapWeaponLight refuses those. The gun must be in the hand, and its module drawn: the game draws a light only on the guns that carry one, so the draw is what
// says it is there (NoteDraw), and the table below only where.
//
// Pure and header only: tools/lightbuttontest.cpp runs it. hands.cpp's side is lighthands.inl, the key's input.cpp (TapWeaponLight).

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "weaponwords.h"

namespace lightbutton {

constexpr int kDefaultMode = 0;  // weapon.txt "lightbutton" without its line (0 off, 1 the free hand, 2 the front hand's tap too)
// The press is heard: the game's own switch (gamesounds.cpp's "lightswitch"), played by the mod by the hand that pressed. Every gun's own sound graph has
// that switch in it too, so the game may play it as well: "lightclick 0" leaves it to the game, once someone has heard that it does.
constexpr bool kClickByDefault = true;

constexpr float kReach = 0.11f;       // from the hand's palm to the module's box: a hand's length less its palm, the fingers on it
constexpr float kReachOn = 0.15f;     // ... to stay on it while the press settles
constexpr float kNearMiss = 0.30f;    // a pull this near it that didn't reach is said in the log, to tune by
constexpr float kPulled = 0.60f, kLetGo = 0.30f;  // the trigger, as the other triggers here
constexpr float kGripOpen = 0.35f;    // the hand's grip: more than this and the hand is taking hold of something
constexpr float kHandleNearer = 0.02f;            // a pull is the module's only with it this much nearer than the gun's own part it would take
constexpr float kPullFrom = 0.40f;                // whose a pull is: said as it passes this (handmag.cpp's kArm: before anything takes on it), till let go of
constexpr unsigned long long kSettleMs = 120;  // the pull waits this long for a grip that comes with it (a fist closing on the front pulls both)
constexpr unsigned long long kTapMs = 350;     // "lightbutton 2": the front hand's trigger let go within this
constexpr unsigned long long kKeyMs = 120;     // the key held: a few of the game's frames
constexpr unsigned long long kDrawnMs = 250;   // a module not drawn this long isn't on the gun

// ------------------------------------------------------------------- the modules -------------------------------------------------------------------

// The four meshes the game hangs on its guns, each by its colour pass's draw and the box its vertices fill in its own space (metres; read from the game's
// meshes, 2026-12-21).
enum Kind : uint8_t { kNone, kFlashLight, kTacticalLight, kPointer, kPistolLaser, kKinds };
struct Mesh {
    unsigned count, start;        // the colour pass
    float lo[3], hi[3];
    bool laser;
    const char* name;
};
inline constexpr Mesh kMesh[kKinds] = {
    {0, 0, {}, {}, false, "none"},
    {2058, 0, {-0.0025f, -0.0184f, -0.0490f}, {0.0307f, 0.0151f, 0.0922f}, false, "light"},
    {1161, 0, {-0.0156f, -0.0310f, -0.0266f}, {0.0154f, 0.0025f, 0.0684f}, false, "light"},
    {2940, 0, {-0.0025f, -0.0323f, -0.0921f}, {0.0256f, 0.0323f, 0.0464f}, true, "laser"},
    {1158, 0, {-0.0112f, -0.0207f, -0.0266f}, {0.0108f, 0.0025f, 0.0328f}, true, "laser"},
};
constexpr Kind KindOf(unsigned count, unsigned start) {
    for (int k = 1; k < kKinds; ++k)
        if (count == kMesh[k].count && start == kMesh[k].start)
            return static_cast<Kind>(k);
    return kNone;
}

struct Part {
    Kind kind = kNone;
    float at[3] = {};             // on the gun's Wep_Root (x its left, y up, z along the barrel)
    float x[2] = {1.0f, 0.0f};    // the module's own x axis there (x and y; its z is the gun's): how it is rolled round the barrel
};
struct Row {
    unsigned body;                // the gun's body's colour draw (skin::HeldGunKind; the M416's 12768)
    const char* name;
    Part part[2];                 // its light, its laser
};
// Every gun a campaign kit or a campaign soldier carries that can have one, from the game's own blueprints (the TargetPointer's and the Flashlight's sockets,
// all of them on Wep_Root; 2026-12-21). The guns not in the hands yet (PP-2000, M27 IAR, M82A3 and the rest) have their rows ready: they work the day the
// gun is a held one. The mod holds each gun by its Wep_Root, so these are places on the pose it is drawn with.
inline constexpr unsigned kM416 = 12768;
inline constexpr Row kRows[] = {
    {12768, "M416", {{kFlashLight, {-0.0251f, 0.0475f, 0.6686f}, {-1.0f, 0.0f}}, {kPointer, {-0.0262f, 0.0461f, 0.6788f}, {-1.0f, 0.0f}}}},
    {21585, "AEK-971", {{kFlashLight, {-0.0207f, 0.0693f, 0.6349f}, {-0.9887f, 0.1498f}}, {kPointer, {-0.0207f, 0.0693f, 0.6349f}, {-0.9887f, 0.1498f}}}},
    {21723, "AK-74M", {{kFlashLight, {-0.0193f, 0.0376f, 0.6337f}, {-1.0f, 0.0f}}, {kPointer, {-0.0193f, 0.0376f, 0.6337f}, {-1.0f, 0.0f}}}},
    {16188, "AN-94", {{kFlashLight, {0.0131f, 0.0739f, 0.616f}, {0.9435f, 0.3312f}}, {kPointer, {-0.016f, 0.0548f, 0.6334f}, {-1.0f, 0.0f}}}},
    {15012, "AS Val", {{kFlashLight, {0.0149f, 0.0385f, 0.5324f}, {0.9243f, 0.3818f}}, {kPistolLaser, {0.0149f, 0.0385f, 0.5257f}, {-0.3818f, 0.9243f}}}},
    {17991, "AKS-74u", {{kFlashLight, {0.0177f, 0.0392f, 0.5646f}, {1.0f, 0.0f}}, {kPointer, {-0.0177f, 0.0392f, 0.5646f}, {-1.0f, 0.0f}}}},
    {24492, "RPK-74M", {{kFlashLight, {0.021f, 0.0578f, 0.6062f}, {1.0f, 0.0f}}, {kPointer, {-0.021f, 0.0578f, 0.6401f}, {-1.0f, 0.0f}}}},
    {15237, "KH2002", {{kFlashLight, {0.0f, -0.0105f, 0.5919f}, {0.0f, -1.0f}}, {kPointer, {-0.0199f, 0.0033f, 0.472f}, {-1.0f, 0.0f}}}},
    {23064, "G3A3", {{kFlashLight, {-0.0157f, 0.0684f, 0.7772f}, {-0.9659f, 0.2589f}}, {kPointer, {-0.0157f, 0.0684f, 0.7772f}, {-0.9659f, 0.2589f}}}},
    {18720, "F2000", {{kFlashLight, {0.0372f, -0.0366f, 0.5898f}, {1.0f, 0.0f}}, {kPointer, {0.0372f, -0.0366f, 0.611f}, {1.0f, 0.0f}}}},
    {17937, "SG 553", {{kFlashLight, {-0.0217f, 0.0071f, 0.6539f}, {-1.0f, 0.0f}}, {kPointer, {-0.022f, 0.0056f, 0.644f}, {-1.0f, 0.0f}}}},
    {15030, "SCAR-H", {{kFlashLight, {-0.0269f, 0.0261f, 0.6645f}, {-1.0f, 0.0f}}, {kPointer, {-0.0269f, 0.0261f, 0.6645f}, {-1.0f, 0.0f}}}},
    {17013, "M16A4", {{kFlashLight, {-0.0294f, 0.0247f, 0.7545f}, {-1.0f, 0.0f}}, {kPointer, {-0.0283f, 0.0254f, 0.7564f}, {-1.0f, 0.0f}}}},
    {22194, "M4A1", {{kFlashLight, {-0.0293f, 0.0236f, 0.6813f}, {-1.0f, 0.0f}}, {kPointer, {-0.0293f, 0.0236f, 0.6813f}, {-1.0f, 0.0f}}}},
    {13392, "M27 IAR", {{kFlashLight, {0.0257f, 0.0438f, 0.6998f}, {1.0f, 0.0f}}, {kPointer, {-0.0257f, 0.0438f, 0.6774f}, {-1.0f, 0.0f}}}},
    {21105, "G36C", {{kFlashLight, {0.0323f, 0.0276f, 0.6436f}, {1.0f, 0.0f}}, {kPointer, {-0.032f, 0.0276f, 0.6436f}, {-1.0f, 0.0f}}}},
    {24186, "MP7", {{kFlashLight, {-0.0177f, 0.0f, 0.4653f}, {-1.0f, 0.0f}}, {kPistolLaser, {-0.0177f, 0.0f, 0.4653f}, {0.0f, -1.0f}}}},
    {16398, "P90", {{kTacticalLight, {0.0181f, 0.0721f, 0.4774f}, {0.0f, 1.0f}}, {kPistolLaser, {0.0182f, 0.0722f, 0.475f}, {0.0f, 1.0f}}}},
    {19314, "UMP-45", {{kFlashLight, {-0.0245f, 0.0342f, 0.5686f}, {-1.0f, 0.0f}}, {kPointer, {-0.0245f, 0.0342f, 0.5686f}, {-1.0f, 0.0f}}}},
    {12819, "PP-2000", {{kTacticalLight, {0.0f, -0.0655f, 0.5115f}, {1.0f, 0.0f}}, {kPistolLaser, {0.0f, -0.0655f, 0.5115f}, {1.0f, 0.0f}}}},
    {12336, "PDW-R", {{kTacticalLight, {-0.0002f, 0.0133f, 0.5568f}, {1.0f, 0.0f}}, {kPistolLaser, {-0.0002f, 0.0098f, 0.5568f}, {1.0f, 0.0f}}}},
    {24291, "M249", {{kFlashLight, {0.0376f, 0.0233f, 0.6523f}, {1.0f, 0.0f}}, {kPointer, {0.0376f, 0.0233f, 0.6649f}, {1.0f, 0.0f}}}},
    {23298, "PKP", {{kFlashLight, {0.0248f, 0.0174f, 0.6053f}, {1.0f, 0.0f}}, {kPointer, {0.0239f, 0.0174f, 0.6285f}, {1.0f, 0.0f}}}},
    {27588, "M240", {{kFlashLight, {0.0378f, 0.0078f, 0.8588f}, {1.0f, 0.0f}}, {kPointer, {0.0378f, 0.0078f, 0.8606f}, {1.0f, 0.0f}}}},
    {25248, "M60E4", {{kFlashLight, {-0.0489f, 0.0471f, 0.6683f}, {-1.0f, 0.0f}}, {kPointer, {0.0489f, 0.0455f, 0.6765f}, {1.0f, 0.0f}}}},
    {20703, "Type 88", {{kFlashLight, {0.0201f, 0.0f, 0.7366f}, {1.0f, 0.0f}}, {kPointer, {0.0201f, 0.0f, 0.7366f}, {1.0f, 0.0f}}}},
    // (The 870's light is the one its carriers drop with it, the game's own AI_Torch: its socket says HideByLightToggle False, so the game's light key may
    // turn only the laser, or nothing: docs/research/r870.md, "The weapon light". The key is sent all the same till someone has seen what it does there;
    // if it does nothing, this first part goes.)
    {12246, "870 MCS", {{kFlashLight, {0.0146f, 0.1013f, 0.7741f}, {1.0f, 0.0f}}, {kPistolLaser, {0.0146f, 0.1013f, 0.8351f}, {0.0f, 1.0f}}}},
    {14970, "Saiga 12K", {{kFlashLight, {-0.0207f, 0.0356f, 0.6748f}, {-0.9988f, 0.0499f}}, {kPointer, {-0.0207f, 0.0356f, 0.6547f}, {-0.9988f, 0.0499f}}}},
    {13377, "M1014", {{kFlashLight, {0.022f, 0.0926f, 0.6104f}, {1.0f, 0.0f}}, {kPistolLaser, {0.022f, 0.0926f, 0.6104f}, {0.0f, 1.0f}}}},
    {14136, "USAS-12", {{kFlashLight, {-0.0243f, 0.0513f, 0.7154f}, {-1.0f, 0.0f}}, {kPointer, {-0.0252f, 0.0511f, 0.7106f}, {-1.0f, 0.0f}}}},
    {14559, "DAO-12", {{kFlashLight, {0.0f, 0.0298f, 0.6859f}, {0.0f, -1.0f}}, {kPistolLaser, {0.0f, 0.0305f, 0.7097f}, {1.0f, 0.0f}}}},
    {12456, "Mk11", {{kFlashLight, {0.0226f, 0.0257f, 0.8088f}, {1.0f, 0.0f}}, {kPointer, {0.0226f, 0.0257f, 0.8088f}, {1.0f, 0.0f}}}},
    {25074, "M39 EMR", {{kFlashLight, {-0.0358f, 0.0368f, 0.8715f}, {-1.0f, 0.0f}}, {kPointer, {-0.0362f, 0.0368f, 0.8729f}, {-1.0f, 0.0f}}}},
    {17529, "SVD", {{kFlashLight, {0.0203f, 0.0432f, 0.7971f}, {1.0f, 0.0f}}, {kPointer, {0.0203f, 0.0432f, 0.8226f}, {1.0f, 0.0f}}}},
    {17274, "M98B", {{kFlashLight, {0.027f, 0.0727f, 0.8117f}, {1.0f, 0.0f}}, {kPointer, {0.027f, 0.0727f, 0.8331f}, {1.0f, 0.0f}}}},
    {17022, "M82A3", {{kFlashLight, {0.0245f, 0.0601f, 0.9439f}, {1.0f, 0.0f}}, {kPointer, {0.0245f, 0.0601f, 0.9439f}, {1.0f, 0.0f}}}},
    {14127, "M40A5", {{kFlashLight, {0.0208f, 0.0201f, 0.8249f}, {1.0f, 0.0f}}, {kPointer, {0.0209f, 0.0201f, 0.8477f}, {1.0f, 0.0f}}}},
    {16866, "SV-98", {{kFlashLight, {0.0257f, 0.0228f, 0.8404f}, {1.0f, 0.0f}}, {kPointer, {0.0267f, 0.0225f, 0.8428f}, {1.0f, 0.0f}}}},
    {11970, "M9", {{kTacticalLight, {0.0f, 0.0256f, 0.1877f}, {1.0f, 0.0f}}, {kPistolLaser, {0.0f, 0.0259f, 0.197f}, {1.0f, 0.0f}}}},
    {8265, "MP-443", {{kTacticalLight, {0.0f, 0.0252f, 0.1675f}, {1.0f, 0.0f}}, {}}},
};
inline constexpr int kRowCount = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));

constexpr const Row* RowOf(unsigned body) {
    if (!body)
        return nullptr;
    for (const Row& r : kRows)
        if (r.body == body)
            return &r;
    return nullptr;
}

// How far a point on the gun is from a module's box (0 inside it).
inline float Distance(const Part& p, const float* point) {
    if (p.kind == kNone)
        return 1e9f;
    const Mesh& m = kMesh[p.kind];
    const float d[3] = {point[0] - p.at[0], point[1] - p.at[1], point[2] - p.at[2]};
    const float l[3] = {p.x[0] * d[0] + p.x[1] * d[1], -p.x[1] * d[0] + p.x[0] * d[1], d[2]};
    float sum = 0.0f;
    for (int k = 0; k < 3; ++k) {
        const float out = l[k] < m.lo[k] ? m.lo[k] - l[k] : l[k] > m.hi[k] ? l[k] - m.hi[k] : 0.0f;
        sum += out * out;
    }
    return std::sqrt(sum);
}

// ------------------------------------------------------------- drawn on the player's gun -------------------------------------------------------------

inline std::atomic<int> g_mode{kDefaultMode};
inline std::atomic<bool> g_click{kClickByDefault};  // weapon.txt "lightclick 0/1": the mod plays the switch's sound itself
inline std::atomic<int> g_tests{0};       // weapon.txt "lightbuttontest N": presses owed with nobody in the headset
inline std::atomic<unsigned long long> g_drawnAt[kKinds] = {};
inline int Mode() { return g_mode.load(std::memory_order_relaxed); }

// The draw hook, on a draw with the player's own bones.
inline void NoteDraw(Kind k, unsigned long long nowMs) { g_drawnAt[k].store(nowMs, std::memory_order_relaxed); }
inline bool Drawn(Kind k, unsigned long long nowMs) {
    const unsigned long long at = g_drawnAt[k].load(std::memory_order_relaxed);
    return k != kNone && at && nowMs - at <= kDrawnMs;
}

// ---------------------------------------------------------------------- the words ----------------------------------------------------------------------

struct Words {
    int mode = kDefaultMode;
    bool click = kClickByDefault;
    int tests = 0;
};
// A line of these (true).
inline bool ReadWord(const char* line, Words& w) {
    int n = 0;
    if (const char* at = weaponwords::WordAt(line, "lightbutton")) {
        n = 1;
        sscanf_s(at + 11, "%d", &n);
        w.mode = n < 0 ? 0 : n > 2 ? 2 : n;
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "lightclick")) {
        n = 1;
        sscanf_s(at + 10, "%d", &n);
        w.click = n != 0;
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "lightbuttontest")) {
        n = 1;
        sscanf_s(at + 15, "%d", &n);
        w.tests = n < 0 ? 0 : n > 20 ? 20 : n;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------- the press ----------------------------------------------------------------------

enum class Why : uint8_t {
    kPress,     // the key
    kOff,
    kScene,     // a scripted scene has the hands
    kEvent,     // an event's key is asked for, or a fight's
    kSeat,      // a vehicle, a gun's seat
    kMenu,      // the game paused
};
inline const char* WhyWord(Why w) {
    switch (w) {
    case Why::kPress: return "pressed";
    case Why::kOff: return "the word is off";
    case Why::kScene: return "a scripted scene has the hands";
    case Why::kEvent: return "a scripted moment waits for a key";
    case Why::kSeat: return "a vehicle's or a gun's seat";
    case Why::kMenu: return "the game's menu is up";
    }
    return "";
}

struct HandIn {
    bool read = false;    // seen now and its buttons read
    bool empty = false;   // holds nothing at all: not the gun, its front, a magazine, a handle, a grenade, a rung
    bool front = false;   // holds the gun's front (not the grenade launcher's own grip under it)
    float palm[3] = {};   // on the gun
    float trigger = 0.0f, squeeze = 0.0f;
};
struct In {
    unsigned long long nowMs = 0;
    int mode = 0;
    const Row* row = nullptr;   // the gun in the hand (null: none, or one with no light to it)
    bool drawn[2] = {};         // its light, its laser: on it now
    bool scene = false, event = false, seat = false, menu = false;
    HandIn hand[2];
};
struct Out {
    bool press = false;     // the key, now
    bool refused = false;   // a press that was meant and isn't sent: why
    bool missed = false;    // a trigger pulled near the module but out of reach: once a pull
    Why why = Why::kOff;
    int side = -1;
    int part = -1;          // 0 its light, 1 its laser; -1 the front hand's tap
    float distance = 0.0f;  // the palm's, metres
};
struct State {
    bool fresh[2] = {};     // the trigger let go since: only a new pull counts
    bool pending[2] = {};   // pulled at the module, settling
    bool tap[2] = {};       // the front hand's, pulled
    unsigned long long at[2] = {};
    int part[2] = {-1, -1};
};
inline void Stop(State& s) { s = State{}; }

// The nearest module on the gun: its place and distance (-1 none drawn).
inline int Nearest(const In& in, const float* palm, float& distance) {
    int best = -1;
    distance = 1e9f;
    for (int k = 0; k < 2; ++k) {
        if (!in.row || !in.drawn[k])
            continue;
        const float d = Distance(in.row->part[k], palm);
        if (d < distance)
            distance = d, best = k;
    }
    return best;
}

inline Why Gate(const In& in) {
    if (in.mode <= 0)
        return Why::kOff;
    if (in.menu)
        return Why::kMenu;
    if (in.scene)
        return Why::kScene;
    if (in.event)
        return Why::kEvent;
    return in.seat ? Why::kSeat : Why::kPress;
}

// Whose a hand's pull is, the light's or the gun's own (the header): asked by both before either acts on it.
struct Pull {
    bool pulled = false, light = false;
};
// free: that hand holds nothing, its grip open, and a press would be sent now (Gate). toModule: Nearest's. toGun: what the gun's own takes would have from
// this pull (handmag::TriggerNear; 1e9 nothing). True: the light's, and the gun's own takes see no pull at all till it's let go of.
inline bool LightHas(Pull& p, float trigger, bool free, float toModule, float toGun) {
    if (trigger < (p.pulled ? kLetGo : kPullFrom)) {
        p = Pull{};
        return false;
    }
    if (!p.pulled) {
        p.pulled = true;
        p.light = free && toModule <= kReach && toModule + kHandleNearer <= toGun;
    }
    return p.light;
}

inline Out Step(State& s, const In& in) {
    Out o;
    if (in.mode <= 0) {
        Stop(s);
        return o;
    }
    const auto press = [&](int side, int part, float distance) {
        o.why = Gate(in);
        o.press = o.why == Why::kPress;
        o.refused = !o.press;
        o.side = side, o.part = part, o.distance = distance;
    };
    for (int side = 0; side < 2; ++side) {
        const HandIn& h = in.hand[side];
        if (!h.read) {
            s.fresh[side] = s.pending[side] = s.tap[side] = false;  // (back from out of sight with its trigger held: no press of it)
            continue;
        }
        float distance = 1e9f;
        const int part = Nearest(in, h.palm, distance);
        // A pull already at the module: still a free, open hand on it, or it was no press of the light's.
        if (s.pending[side] && (!h.empty || h.squeeze > kGripOpen || part < 0 || distance > kReachOn))
            s.pending[side] = false;
        if (h.trigger < kLetGo) {
            const bool quick = s.pending[side];  // (let go before it settled: a quick press, as meant)
            const bool tapped = s.tap[side] && h.front && in.mode >= 2 && in.nowMs - s.at[side] <= kTapMs && (in.drawn[0] || in.drawn[1]);
            s.pending[side] = s.tap[side] = false;
            s.fresh[side] = true;
            if (!o.press && quick)
                press(side, s.part[side], distance);
            else if (!o.press && tapped)
                press(side, -1, distance);
            continue;
        }
        if (h.trigger > kPulled && s.fresh[side]) {
            s.fresh[side] = false;
            s.at[side] = in.nowMs;
            if (h.empty && h.squeeze < kGripOpen && part >= 0) {
                if (distance <= kReach)
                    s.pending[side] = true, s.part[side] = part;
                else if (distance <= kNearMiss && !o.press)
                    o.missed = true, o.side = side, o.part = part, o.distance = distance;
            } else if (h.front && in.mode >= 2) {
                s.tap[side] = true;
            }
        }
        if (s.tap[side] && !h.front)
            s.tap[side] = false;
        if (s.pending[side] && in.nowMs - s.at[side] >= kSettleMs) {
            s.pending[side] = false;
            if (!o.press)
                press(side, s.part[side], distance);
        }
    }
    return o;
}

}  // namespace lightbutton
