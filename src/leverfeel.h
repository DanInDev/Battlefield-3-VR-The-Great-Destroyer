#pragma once
// A gun's handle, slide, bolt and fore-end as they feel and what they do to its rounds (the owner, 2026-12-21: "when levers from guns are pulled ... a
// quick vibration when it's pulled all the way back into its end ... and then when it's let go"; "when pulling levers with a loaded mag in the gun a
// bullet ejects through the siding, which also wastes ammo"; "even if you eject a guns magazine that is still full, there's always THAT ONE BULLET still
// in the chamber"; the empty gun's click with "a tap vibration"). docs/research/levers.md. Pure, header only: no game calls and no logs
// (tools/leverfeeltest.cpp runs it); src/leverfeelrun.cpp gives it the hands' frame and sends its pulses, src/ammo.cpp and src/reload.cpp go by its rules
// for the chamber.
//
// weapon.txt: "leverbuzz 0/1 [strength]" the pulses (the tap with them), "racklive 0/1" the round thrown out and the one in the chamber.
//
// ---- The count ----
// The mod's count L of a gun reloaded by hand (ammo::Get) has one round in it that never fires: its floor, the trigger's stop (at 0 the game would reload
// by itself). What fires is L - 1. With racklive, for a gun that keeps a round in its chamber (a closed bolt):
//     L = 1 (the floor) + the chamber's round (0 or 1) + the magazine's rounds
// The chamber is empty when the hands say so (hands.cpp's g_heldDry, reload.cpp's bolt back or home on nothing), else it has a round while L is 2 or more.
//   - The magazine out: the floor and the chamber's round stay (2), the rest goes with it. That round fires; then the gun clicks. (Before: 1 stayed, and
//     nothing at all fired with the magazine out, so it never could.)
//   - A magazine in: as before, its rounds on top. On a loaded chamber: 30 + 1 fire.
//   - The handle drawn to its end on a loaded chamber: L less one at once, the spare ones as they were (lost); the chamber empty. Let go, or eased home by
//     the hand, the next is fed, by the same rule that has always chambered one (workhand::LeverChambers, reload.cpp's Chamber).
// A gun that fires from an open bolt has nothing in its chamber till the trigger's pulled: nothing thrown, nothing kept (OpenBolt below).

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>

#include "chamberround.h"
#include "loose.h"
#include "recoilguns.h"

namespace leverfeel {

constexpr bool kBuzzOnByDefault = true;      // "leverbuzz"
constexpr bool kRackLiveByDefault = true;    // "racklive"
constexpr float kStrengthMost = 2.0f;

// ---- What other files ask or tell without a call into the run (reload.cpp, recoilrun.cpp and effects.cpp are built into tests without it) ----
inline std::atomic<bool> g_rackLive{kRackLiveByDefault};
inline bool RackLive() {
    return g_rackLive.load(std::memory_order_relaxed);
}
// Recoil sent this hand a pulse of so many seconds: none of these over it.
inline std::atomic<uint64_t> g_recoilUntil[2] = {};
inline void NoteRecoil(int side, float seconds, uint64_t nowMs) {
    if ((side == 0 || side == 1) && std::isfinite(seconds) && seconds > 0.0f)
        g_recoilUntil[side].store(nowMs + static_cast<uint64_t>(std::fmin(seconds, 1.0f) * 1000.0f) + 1, std::memory_order_relaxed);
}
inline bool RecoilRuns(int side, uint64_t nowMs) {
    return (side == 0 || side == 1) && nowMs < g_recoilUntil[side].load(std::memory_order_relaxed);
}
// The M416's bolt release slapped by this hand and its bolt gone home (reload.cpp): felt once (leverfeelrun.cpp's Rifle).
inline std::atomic<int> g_slappedBy{-1};
inline void NoteSlap(int side) {
    g_slappedBy.store(side, std::memory_order_relaxed);
}
inline int TakeSlap() {
    return g_slappedBy.exchange(-1, std::memory_order_relaxed);
}
// The count went down by one because the handle threw a round out: no shot (effects.cpp's count of them).
constexpr uint64_t kThrownFor = 250;  // ms: the count is looked at each frame; older than this it's of no drop still to be seen
inline std::atomic<uint64_t> g_thrownAt{0};
inline void NoteThrown(uint64_t nowMs) {
    g_thrownAt.store(nowMs, std::memory_order_relaxed);
}
inline bool TakeThrown(uint64_t nowMs) {
    const uint64_t at = g_thrownAt.exchange(0, std::memory_order_relaxed);
    return at && nowMs - at < kThrownFor;
}

// ---- Which guns keep a round in the chamber ----
// By the game's own data, each gun's Ammo.MagazineCapacity (recoilguns.h, from its weapon's own file): the game counts a magazine and the round in the
// chamber for a gun it fires from a closed bolt (the M416 31, the SCAR-H 21, the UMP-45 26, the M9 16, the RPK-74M 46), and the box alone for one it fires
// from an open bolt: the M249, the M240B, the PKP, the Type 88 and the M60E4, 100. The real guns are the same: those five are the campaign's open bolts.
// (By its row, so a gun given a shape later is known by its own number.) No row, or no shape: a closed bolt.
inline bool OpenBolt(const char* shape) {
    const recoilguns::Row* row = recoilguns::ByShape(shape);
    return row && row->kind == recoil::Kind::kMg && row->magazine > 0 && row->magazine % 100 == 0;
}

constexpr int kFloor = 1;
// A live round in the chamber: dry, the hands' word that it's empty.
inline bool ChamberLive(bool on, bool openBolt, bool dry, int loaded) {
    return on && !openBolt && !dry && loaded > kFloor;
}
// What stays in the gun as its magazine goes: the floor and the chamber's round, else as before racklive (pickrules::StaysAtEject).
inline int KeptAtEject(bool live, int loaded, int spare) {
    if (live)
        return kFloor + 1;
    return loaded >= 1 || spare >= 1 ? kFloor : 0;
}
// A count met new (a checkpoint's new life) with the mod's hidden round in it already: the game never has more than capacity (its MagazineCapacity, the
// chamber's round counted), and the most the mod writes is two on top, the floor and the hidden round over a full magazine on a loaded chamber. Another hidden
// round each such time had it grow by one a checkpoint, with no end; so it stops there. (One on top is told by nothing: a full gun's count back with a
// checkpoint, or a 30 + 1 gun back out of a pickup, whose count is handed over without the hidden round. Taken as the second: a checkpoint can give one round.)
inline bool HiddenIn(bool on, bool openBolt, int capacity, int raw) {
    return on && !openBolt && capacity >= 5 && raw == capacity + 2;
}
// The most the game itself counted in a gun (its record's `fullest`, which its magazine's size is made of: pickrules::MagazineHolds): one or two over its
// table's is the mod's own count met again (HiddenIn's two, or what a hand hands over: the floor on a 30 + 1), never a bigger magazine. Taken as one, each
// checkpoint and each gun put down and taken up made its magazines a round or two bigger. More than two over stays: a magazine the table doesn't know.
inline int GameMost(bool on, bool openBolt, int capacity, int fullest) {
    return on && !openBolt && capacity >= 5 && fullest > capacity && fullest <= capacity + 2 ? capacity : fullest;
}
// A gun with the game's own full count in it, 30 and the one in its chamber: the floor is one of those 31, so 30 fired. Its floor from the spare ones on
// top (1), as an open bolt's box has it (pickrules::FloorFromSpare): 31 fire. Not on an empty chamber: that count is a whole magazine and the floor already.
inline int FloorFromSpare(bool on, bool live, int capacity, int raw, int spare) {
    return on && live && capacity >= 5 && raw == capacity && spare >= 1 ? 1 : 0;
}
// The trigger on a tube shotgun with nothing to fire (shotgunammo.h's Pulled gives its click once a cocked hammer): a click each pull while it's empty or
// has nothing in its chamber (shells up the tube, the bolt still held open or gone home on nothing), its action not held or off home, as every other gun's.
// chamberEmpty: neither a shell nor a fired hull in it (a hull with shells up the tube: a pump's not worked yet, silent as before).
inline bool TubeClicks(bool click, bool on, int shells, bool chamberEmpty, bool handleHeld) {
    return click || (on && (shells <= 0 || chamberEmpty) && !handleHeld);
}

// ---- A handle followed ----
constexpr float kHomeAt = 0.003f;        // m from home: it's home
constexpr float kRifleTravel = 0.07f;    // the M416's handle's way (reload.cpp's kPullTravel)
constexpr float kToCharge = 0.5f;        // drawn this share of its way it has the next round (handmag.cpp's kLeverToCharge)
constexpr float kReArm = 0.6f;           // back inside this share of its way before its end is told again
constexpr float kSoftFrom = 0.15f;       // let go of from less than this share of its way: it only drops home
// Its real stop, a hair short of the end of its travel (the hand's clamp there is exact, a controller held at it isn't): never the reload's threshold,
// which is half way on the held guns.
inline float EndAt(float travel) {
    return travel - std::fmax(0.0015f, 0.03f * travel);
}
struct LeverIn {
    float back = 0.0f;    // drawn back now (m), as it's drawn
    float travel = 0.0f;  // as far as it goes; 0: no handle this frame (another gun, none)
    float rest = 0.0f;    // where it rests in a notch, back there; 0: none
    int hand = -1;        // the hand on it, 0 the left, 1 the right; -1 none
    bool stays = false;   // its bolt stays caught back as the handle goes home
};
struct LeverOut {
    bool end = false;     // at its stop, a hand on it: once a pull
    bool letGo = false;   // let go of, drawn back far enough to be felt
    bool home = false;    // home from a real draw
    bool ridden = false;  // ... with the hand still on it (or let go of just short of home): it doesn't slam
    bool stays = false;
    int hand = -1;        // whose hand it is or was
    float back = 0.0f;    // where it was let go of, or its end
    float most = 0.0f;    // the furthest back it has been since it was last home, this frame in it
};
struct Lever {
    bool armed = true, away = false;
    int hand = -1, last = -1;
    float back = 0.0f, from = 0.0f, most = 0.0f;
};
inline LeverOut Step(Lever& s, const LeverIn& in) {
    LeverOut out;
    if (!(in.travel > 0.005f) || !std::isfinite(in.back) || !std::isfinite(in.travel)) {
        s = Lever{};
        return out;
    }
    const float back = std::fmin(std::fmax(in.back, 0.0f), in.travel);
    const float end = EndAt(in.travel);
    const bool had = s.hand >= 0, has = in.hand == 0 || in.hand == 1;
    if (has)
        s.last = in.hand;
    out.hand = s.last;
    s.most = out.most = std::fmax(s.most, back);
    if (back <= kHomeAt)
        s.most = 0.0f;
    if (back <= kReArm * in.travel)
        s.armed = true;
    if (back >= std::fmax(0.015f, 0.25f * in.travel))
        s.away = true;
    // Where it goes home from: the hand's place for it, or further back if it's caught or sent there with no hand on it (the last shot's hold, a notch).
    s.from = has ? back : std::fmax(s.from, back);
    if (has && !had && s.back >= end)
        s.armed = false;  // (taken hold of where it's held open, at its end already: nothing hits its stop)
    if (has && s.armed && back >= end) {
        s.armed = false;
        out.end = true;
        out.back = back;
    }
    if (had && !has) {
        s.from = std::fmax(back, s.back);
        // (Into its notch isn't let go of to go home: it rests.)
        const bool rests = in.rest > 0.0f && std::fabs(back - in.rest) < 0.004f;
        if (!rests && s.from >= std::fmin(0.02f, 0.3f * in.travel)) {
            out.letGo = true;
            out.back = s.from;
        }
    }
    if (s.away && back <= kHomeAt) {
        s.away = false;
        out.home = true;
        out.ridden = has || s.from < kSoftFrom * in.travel;
        out.stays = in.stays;
        out.back = s.from;
        s.from = 0.0f;
    }
    s.hand = has ? in.hand : -1;
    s.back = back;
    return out;
}

// ---- The pulses ----
struct Pulse {
    float amplitude = 0.0f, seconds = 0.0f;
};
// How hard a gun's parts hit, by its weight empty (kg: gunbodies.h's, the published figures): the pistol 0.6, a rifle of 3.4 kg 1, the PKP 1.2, at most
// 1.25. Not known: a rifle's.
inline float ShareOf(float kg) {
    if (!(kg > 0.0f))
        return 1.0f;
    const float share = kg < 3.4f ? 0.6f + 0.4f * (kg - 0.95f) / (3.4f - 0.95f) : 1.0f + 0.05f * (kg - 3.4f);
    return std::fmin(std::fmax(share, 0.6f), 1.25f);
}
enum class Feel : uint8_t {
    kEndPull,     // the handle at its stop: the hand that drew it ...
    kEndGun,      // ... and the gun's
    kLetGo,       // it slips out of the hand
    kHomeGun,     // it slams home: the gun's hand
    kStaysGun,    // ... its bolt caught back: the handle alone
    kRidden,      // eased home by the hand
    kPressed,     // a bolt's release or a latch under the hand that pressed it
    kLidPull,     // a lid at the top of its way or down: the hand on it
    kLidGun,      // ... down: the gun's
    kPumpPull,    // a pump's fore-end at either end: the hand on it
    kPumpGun,     // ... at its back: the gun's
    kPumpHome,    // ... home: the gun's
    kTap,         // the trigger on an empty gun
};
// 15 to 50 ms each. The two that say something by themselves, the stop under the hand and the slam in the gun's, are the strong ones.
inline Pulse PulseOf(Feel feel, float share, float strength) {
    Pulse p;
    switch (feel) {
    case Feel::kEndPull: p = {0.70f * share, 0.025f}; break;
    case Feel::kEndGun: p = {0.35f * share, 0.020f}; break;
    case Feel::kLetGo: p = {0.35f * share, 0.015f}; break;
    case Feel::kHomeGun: p = {0.80f * share, 0.025f + 0.030f * std::fmax(share - 0.6f, 0.0f)}; break;
    case Feel::kStaysGun: p = {0.32f * share, 0.018f}; break;
    case Feel::kRidden: p = {0.12f, 0.015f}; break;
    case Feel::kPressed: p = {0.45f, 0.020f}; break;
    case Feel::kLidPull: p = {0.50f, 0.025f}; break;
    case Feel::kLidGun: p = {0.60f * share, 0.030f}; break;
    case Feel::kPumpPull: p = {0.60f * share, 0.030f}; break;
    case Feel::kPumpGun: p = {0.35f * share, 0.025f}; break;
    case Feel::kPumpHome: p = {0.65f * share, 0.035f}; break;
    // (The same on every gun: a trigger is a trigger. Two thirds of the weakest stop there is, the pistol's 0.42, two fifths of a rifle's, and shorter; a
    // shot's least is 0.67, recoil.h.)
    case Feel::kTap: p = {0.28f, 0.018f}; break;
    }
    p.amplitude = std::fmin(p.amplitude * std::fmin(std::fmax(strength, 0.0f), kStrengthMost), 1.0f);
    return p;
}

// The pulses of a frame, one a hand (a later one would cut the earlier short in the controller): the strongest.
struct Queue {
    Pulse want[2];
    void Add(int side, const Pulse& p) {
        if ((side == 0 || side == 1) && p.amplitude > want[side].amplitude)
            want[side] = p;
    }
    bool Any() const {
        return want[0].amplitude > 0.0f || want[1].amplitude > 0.0f;
    }
};
struct Gate {
    const char* notInPlay = "";     // why the game isn't in play on foot ("" it is)
    bool awake[2] = {};             // that hand's controller seen this frame (or the pretend one stands in)
    bool recoil[2] = {};            // recoil's own pulse is running there
};
// Whether that hand's pulse goes, or why not ("" it goes).
inline const char* LeftOut(const Gate& g, int side) {
    if (g.notInPlay && *g.notInPlay)
        return g.notInPlay;
    if (!g.awake[side])
        return "its controller isn't seen";
    if (g.recoil[side])
        return "recoil's own is running";
    return "";
}

// ---- The round thrown out ----
// Drawn with the gun's own upper magazine round (chamberround.h's rows: its run of the gun's own draw) wherever loose has it; the kinds from kLooseRound
// on are those rows, in their order. A gun with no row there throws one all the same, counted and lost, with nothing to draw it by.
constexpr int kLooseRound = 100;
inline std::atomic<bool> g_anyLoose{false};  // one has been thrown since the start (nothing looked at in a draw before)
inline int RowOf(const char* shape) {
    const chamberround::Row* row = chamberround::Of(shape);
    return row ? static_cast<int>(row - chamberround::kRows) : -1;
}
constexpr bool IsRound(int kind) {
    return kind >= kLooseRound && kind < kLooseRound + static_cast<int>(std::size(chamberround::kRows));
}
// The cartridge by its caliber: its length and widest radius (m) and its weight (kg), as published. (A mesh's round is a few mm longer than its real one:
// the body is the real one's.)
struct Cartridge {
    float length, radius, mass;
};
inline Cartridge CartridgeOf(const char* shape) {
    const auto is = [shape](const char* s) { return shape && std::strcmp(shape, s) == 0; };
    if (is("scarh") || is("mk11") || is("g3a3"))
        return {0.0711f, 0.0060f, 0.0240f};  // 7.62x51
    if (is("asval"))
        return {0.0560f, 0.0057f, 0.0230f};  // 9x39
    if (is("an94") || is("ak74") || is("aks74u") || is("rpk") || is("aek971"))
        return {0.0570f, 0.0050f, 0.0106f};  // 5.45x39
    return {0.0574f, 0.0048f, 0.0123f};      // 5.56x45
}
// Its body as loose has it: round about z, its base's middle at 0, its nose along +z; the case to its shoulder, the bullet to its point.
inline loose::Spec RoundSpec(const char* shape) {
    const Cartridge c = CartridgeOf(shape);
    loose::Spec s{};
    s.name = "a live round";
    s.round = 2;
    s.rings = 3;
    s.ringAt[0] = 0.0f, s.ringAt[1] = 0.62f * c.length, s.ringAt[2] = c.length;
    s.ringRadius[0] = c.radius, s.ringRadius[1] = c.radius, s.ringRadius[2] = 0.35f * c.radius;
    s.boxMin[0] = s.boxMin[1] = -c.radius, s.boxMin[2] = 0.0f;
    s.boxMax[0] = s.boxMax[1] = c.radius, s.boxMax[2] = c.length;
    s.massEmpty = c.mass, s.massRound = 0.0f;
    s.capacity = 1;
    s.bounce = 0.7f;  // (full of powder and lead: less than its empty case's)
    s.head = 0.1f;
    s.casing = true;
    return s;
}
// One spec a row, made once (loose keeps the pointer).
inline const loose::Spec* SpecOf(int row) {
    static const auto s_specs = [] {
        struct {
            loose::Spec of[std::size(chamberround::kRows)];
        } all;
        for (std::size_t i = 0; i < std::size(chamberround::kRows); ++i)
            all.of[i] = RoundSpec(chamberround::kRows[i].shape);
        return all;
    }();
    return row >= 0 && row < static_cast<int>(std::size(chamberround::kRows)) ? &s_specs.of[row] : nullptr;
}
// Where it leaves the gun, its body on the gun's frame (rows, rotation | translation): in the port as the chamber check has the round there, the bolt this
// far back. Its base's middle is its body's 0, half its length behind its middle.
inline void InPort(const chamberround::Row& r, float back, float* out) {
    const float b = std::fmin(std::fmax(back, 0.0f), chamberround::kMostBack);
    const float at[3] = {r.port[0] + r.place[0], r.port[1] + r.place[1], r.port[2] + r.place[2] - b - 0.5f * CartridgeOf(r.shape).length};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = j == 3 ? at[i] : i == j ? 1.0f : 0.0f;
}
// Its speed on the gun (m/s: x its left, y up, z forward): out of the port's own side (every gun here throws to its right, its port at x under 0), up and a
// little back, as a bolt drawn by hand flips one out; a hand's draw is far slower than a shot's, so it's the M1014's rack's, not a casing's 2 to 3.
inline void ThrownAt(const chamberround::Row& r, float* out) {
    out[0] = r.port[0] > 0.0f ? 1.5f : -1.5f, out[1] = 0.8f, out[2] = -0.3f;
}
// From its body to the bone its draw's vertices are on: the cartridge's middle there, half its length in front of the body's 0.
inline void ToBone(const chamberround::Row& r, float* out) {
    const float half = 0.5f * CartridgeOf(r.shape).length;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = j == 3 ? -r.middle[i] + (i == 2 ? half : 0.0f) : i == j ? 1.0f : 0.0f;
}

}  // namespace leverfeel
