#pragma once

// Thunder Run's tank (the M1A2; Fear No Evil's is the same mesh): the player's seat told, its controls, its quiet list, its level picture, the sight's
// dark box and weapon.txt's words for it. Pure: no game calls, no reads (tools/tankseattest.cpp runs it as src/tankrun.cpp and src/input.cpp do).
// docs/research/tank.md has where every number comes from (measured in the game 2026-12-21), each behind a live word.
//
// The controls are the owner's own (2026-12-18): the turret and the gun on the right stick, never by the hand's pointing; the left stick forward gas, back
// brake or reverse, sideways the steering; the right trigger fires. The rest: A switches the cannon and the machine gun, the left stick's click held
// boosts (one click keeps it: tankboost.h), the right stick's quick click the thermal camera (held it recenters), X held reloads, the left trigger held the tank's own zoom (tankzoom.h; with
// "tankzoom 0" the smoke's key as before, which this tank doesn't answer: docs/research/tank.md), Y the use button, B held the pause menu.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "jetseat.h"
#include "mountgun.h"
#include "tankboost.h"
#include "tankgovern.h"
#include "tankzoom.h"
#include "weaponwords.h"

namespace tankseat {

constexpr float kPi = 3.14159265358979f;
constexpr float kDeg = kPi / 180.0f;

inline bool Finite2(float x, float y) { return std::isfinite(x) && std::isfinite(y); }
inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// ------------------------------------------------------------------ the seat ------------------------------------------------------------------

enum class Kind : int { kNone = 0, kDriver = 1 };

// The player's tank by its mesh, as the seat's reader names it: "vehicles/m1a2/m1abrams_sp007_Mesh" in both levels (each one's MeshVariationDb lists it).
// The others' tanks there are m1abrams_ai_sp007_Mesh, multiplayer's m1abrams_Mesh: never those.
constexpr char kFamily[] = "m1abrams_sp007";
constexpr int kDriverEntry = 0;  // its driver, who has the turret and the guns too; the later entries (the roof's gunner) aren't the player's

inline char Low(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
inline bool Has(const char* text, const char* part) {
    if (!text || !part || !*part)
        return false;
    for (; *text; ++text) {
        const char *t = text, *p = part;
        while (*t && *p && Low(*t) == Low(*p))
            ++t, ++p;
        if (!*p)
            return true;
    }
    return false;
}

inline Kind Tell(const mountgun::SeatRead& r, bool on) {
    if (!on || !r.known || !r.vehicle || !r.controls || r.entry != kDriverEntry || !Has(r.name, kFamily))
        return Kind::kNone;
    return Kind::kDriver;
}

// A read missed for a moment (jetseat::Known false) changes nothing for kHoldSeconds; after that, not the tank.
constexpr double kHoldSeconds = 0.25;
struct Hold {
    Kind kind = Kind::kNone;
    bool missing = false;
    double missedAt = 0.0;
};
inline Kind HoldStep(Hold& h, Kind told, bool known, double now) {
    if (known) {
        h.kind = told;
        h.missing = false;
        return h.kind;
    }
    if (!h.missing) {
        h.missing = true;
        h.missedAt = now;
    }
    if (!(now - h.missedAt < kHoldSeconds))
        h.kind = Kind::kNone;
    return h.kind;
}

// What's quiet in the tank (mountgun::What): everything of play on foot but the fire, the use button, the recenter, the grips' quick-time presses and the
// left stick's click (the boost). X's own rule (a magazine tapped out, R held only with a gun in the hands) is quiet too: the reload is RouteButtons'.
inline bool Quiet(Kind k, mountgun::What w) {
    if (k == Kind::kNone)
        return false;
    return w != mountgun::kFire && w != mountgun::kUse && w != mountgun::kRecenter && w != mountgun::kQuickTimeGrips && w != mountgun::kSprintKey;
}

// ------------------------------------------------------------------ the words ------------------------------------------------------------------

constexpr float kTurnDefault = 48.0f;   // degrees a second, the turret's most: the game's own (kTurretPad)
constexpr int kGasDefault = 10;         // the smallest trigger byte (16 moves the tank, 0.7 m/s after 3 s)
constexpr float kSteerDefault = 0.32f;  // the steering's dead zone (0.30 nothing, 0.35 turns the hull 7.5 degrees a second)
constexpr int kGlassHidden = 0, kGlassBoth = 1, kGlassGame = 2;

struct Raw {  // "tanktest": the pad's own numbers for a while, for measuring
    bool asked = false;
    int rt = 0, lt = 0;
    float steer = 0.0f, turnX = 0.0f, turnY = 0.0f, seconds = 0.0f;
};
struct Words {
    bool seat = true;    // "tankseat": 0 the tank as before
    bool box = true;     // "tankbox": the sight's dark box hidden; 0 as the game draws it
    int hud = kGlassBoth;  // "tankhud": the sight's glass (the crosshair, the shells, the heading): 0 hidden, 1 drawn for both eyes from the game camera's
                           // place, as far off as its target, 2 as the game draws it
    int bright = 2;      // "tankbright": times it's drawn over itself, for the bright desert (tankhud 1)
    bool bars = false;   // "tankbars": the sight's own screen effect (the black bars at the top and the bottom, the scan lines); 1 as the game draws it
    bool invert = false; // "tankinvert": the right stick forward lowers the gun
    bool log = false;    // "tanklog": a line a second
    float turn = kTurnDefault;  // "tankturn": the turret's most, degrees a second
    int view = 0;               // "tankview": the picture's way from 0 the weapon camera's yaw, 1 the picture camera's own
    float smooth = 0.0f;        // "tanksmooth": seconds the picture's way is evened over
    int gas = kGasDefault;      // "tankgas": the smallest trigger byte
    float steer = kSteerDefault;  // "tanksteer": the steering's dead zone in the game
    float full = 0.0f;            // "tankfull": the turret's rate at the pad's full stick, degrees a second; 0: as measured, a faster one found as it turns
    bool govern = true;           // "tankgovern": 0 the turret's most kept as before 2026-12-23 (GovernStep), which could stay at 3 percent
    bool zoom = tankzoom::kOnByDefault;  // "tankzoom": the left trigger the tank's own zoom, the eyes' picture magnified; 0 as before: the smoke's key
    float fine = 1.0f;                   // "tankfine": what of the turret's rate the stick asks for while zoomed (the game takes its own two thirds off too)
    tankboost::Words boost;              // "tankboost": one click of the left stick keeps the boost; 0 held only, as before
    Raw raw;
};

inline bool ReadOn(const char* line, const char* word, size_t length, bool& on) {
    const char* at = weaponwords::WordAt(line, word);
    if (!at)
        return false;
    int n = 1;
    if (sscanf_s(at + length, "%d", &n) != 1)
        n = 1;
    on = n != 0;
    return true;
}
inline bool ReadNumber(const char* line, const char* word, size_t length, float lo, float hi, float without, float& out) {
    const char* at = weaponwords::WordAt(line, word);
    if (!at)
        return false;
    float n = without;
    if (sscanf_s(at + length, "%f", &n) != 1 || !std::isfinite(n))
        n = without;
    out = Clamp(n, lo, hi);
    return true;
}
// A line of weapon.txt: true when it's one of the tank's.
inline bool ReadWord(const char* line, Words& w) {
    if (!line)
        return false;
    if (ReadOn(line, "tankseat", 8, w.seat) || ReadOn(line, "tankbox", 7, w.box) || ReadOn(line, "tankbars", 8, w.bars) ||
        ReadOn(line, "tankinvert", 10, w.invert) || ReadOn(line, "tanklog", 7, w.log) || ReadOn(line, "tankgovern", 10, w.govern) ||
        ReadOn(line, "tankzoom", 8, w.zoom) || tankboost::ReadWord(line, w.boost))
        return true;
    if (ReadNumber(line, "tankturn", 8, 5.0f, 360.0f, kTurnDefault, w.turn) || ReadNumber(line, "tanksmooth", 10, 0.0f, 1.0f, 0.0f, w.smooth) ||
        ReadNumber(line, "tanksteer", 9, 0.0f, 0.9f, kSteerDefault, w.steer) ||
        ReadNumber(line, "tankfull", 8, 0.0f, 2000.0f, 0.0f, w.full) || ReadNumber(line, "tankfine", 8, 0.05f, 2.0f, 1.0f, w.fine))
        return true;
    float n = 0.0f;
    if (ReadNumber(line, "tankhud", 7, 0.0f, 2.0f, 1.0f, n)) {
        w.hud = static_cast<int>(n);
        return true;
    }
    if (ReadNumber(line, "tankbright", 10, 1.0f, 4.0f, 2.0f, n)) {
        w.bright = static_cast<int>(n);
        return true;
    }
    if (ReadNumber(line, "tankgas", 7, 0.0f, 255.0f, static_cast<float>(kGasDefault), n)) {
        w.gas = static_cast<int>(n);
        return true;
    }
    if (ReadNumber(line, "tankview", 8, 0.0f, 1.0f, 0.0f, n)) {
        w.view = static_cast<int>(n);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "tanktest")) {
        Raw r;
        if (sscanf_s(at + 8, "%d %d %f %f %f %f", &r.rt, &r.lt, &r.steer, &r.turnX, &r.turnY, &r.seconds) == 6 && Finite2(r.steer, r.turnX) &&
            Finite2(r.turnY, r.seconds) && r.seconds > 0.0f) {
            r.asked = true;
            r.rt = r.rt < 0 ? 0 : r.rt > 255 ? 255 : r.rt;
            r.lt = r.lt < 0 ? 0 : r.lt > 255 ? 255 : r.lt;
            r.steer = Clamp(r.steer, -1.0f, 1.0f), r.turnX = Clamp(r.turnX, -1.0f, 1.0f), r.turnY = Clamp(r.turnY, -1.0f, 1.0f);
            r.seconds = Clamp(r.seconds, 0.0f, 60.0f);
        } else {
            r = Raw{};
        }
        w.raw = r;
        return true;
    }
    return false;
}

inline short Thumb(float v) { return static_cast<short>(std::lround(Clamp(v, -1.0f, 1.0f) * 32767.0f)); }

// ------------------------------------------------------------------ the left stick ------------------------------------------------------------------

// The stick's own way, never the head's. Each way rests a little wider the further the stick is pushed the other way, so a push straight forward doesn't
// steer and one straight aside doesn't creep.
constexpr float kRest = 0.12f, kCross = 0.15f;
// (The hull answers steeply past its dead zone, 34 degrees a second at 0.6 of the pad's stick and 43 from 0.8: a small push stays small.)
constexpr float kSteerCurve = 1.5f;
inline float PastRest(float v, float other) {
    const float rest = kRest + kCross * std::fabs(other);
    const float past = (std::fabs(v) - rest) / (1.0f - rest);
    return past > 0.0f ? (past > 1.0f ? 1.0f : past) : 0.0f;
}
struct DriveOut {
    uint8_t rt = 0, lt = 0;  // the gas and the brake or reverse, never both
    short steer = 0;
    bool w = false, s = false, a = false, d = false;  // the same on the keys, for when the game isn't reading its pad
};
// Whether the stick has come back to its middle since the seat began: one still held through a scene never lurches the tank.
struct Drive {
    bool ready = false;
};
inline DriveOut DriveStick(Drive& st, float x, float y, const Words& w) {
    DriveOut o;
    if (!Finite2(x, y))
        return o;
    x = Clamp(x, -1.0f, 1.0f), y = Clamp(y, -1.0f, 1.0f);
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (!st.ready) {
        st.ready = ax < kRest && ay < kRest;
        return o;
    }
    // (The gas as a square's stick: full gas still on the diagonal, where a round stick's own forward is 0.7.)
    const float length = std::sqrt(x * x + y * y), most = ax > ay ? ax : ay;
    const float square = most > 1e-4f ? Clamp(y * length / most, -1.0f, 1.0f) : 0.0f;
    if (const float gas = PastRest(y, x) > 0.0f ? PastRest(square, x) : 0.0f; gas > 0.0f) {
        const float byte = static_cast<float>(w.gas) + (255.0f - static_cast<float>(w.gas)) * gas;
        (y > 0.0f ? o.rt : o.lt) = static_cast<uint8_t>(Clamp(std::round(byte), 1.0f, 255.0f));
    }
    if (const float turn = PastRest(x, y); turn > 0.0f)
        o.steer = Thumb((x > 0.0f ? 1.0f : -1.0f) * (w.steer + (1.0f - w.steer) * std::pow(turn, kSteerCurve)));
    o.w = y > 0.5f, o.s = y < -0.5f, o.a = x < -0.5f, o.d = x > 0.5f;
    return o;
}

// ------------------------------------------------------------------ the right stick ------------------------------------------------------------------

// The turret's rate by the pad's stick, degrees a second once steady (measured in the game 2026-12-21 21:28, both ways and up alike): nothing to 0.40, then
// nearly flat to 0.8, then steep. Its dead zone is round: the stick's length counts. It takes about half a second to speed up.
struct PadRate {
    float pad, rate;
};
constexpr PadRate kTurretPad[] = {{0.38f, 0.0f},  {0.40f, 0.1f},  {0.45f, 4.8f},  {0.50f, 7.8f},  {0.60f, 10.0f}, {0.70f, 11.9f}, {0.75f, 12.8f},
                                  {0.80f, 13.9f}, {0.85f, 19.3f}, {0.90f, 29.1f}, {0.95f, 43.5f}, {1.00f, 48.3f}};
constexpr float kTurretFull = 48.3f;
// The pad's stick for a rate wanted: the table turned round.
inline float PadFor(float rate) {
    if (!(rate > 0.0f))
        return 0.0f;
    constexpr int n = static_cast<int>(sizeof(kTurretPad) / sizeof(kTurretPad[0]));
    for (int i = 1; i < n; ++i)
        if (rate <= kTurretPad[i].rate) {
            const PadRate &a = kTurretPad[i - 1], &b = kTurretPad[i];
            return a.pad + (b.pad - a.pad) * (rate - a.rate) / (b.rate - a.rate);
        }
    return 1.0f;
}

// (The way it was till 2026-12-23, "tankgovern 0"; now tankgovern.h's.)
// How much of the rate asked for is asked of the table, on one way: 1 with the turret measured, less where it's seen to turn faster than that (another
// player's own settings), so the most (weapon.txt "tankturn") holds there too. asked: that way's rate asked for; seen: the sight's own, both degrees a second
// in the hull (the hull's own turning isn't the stick's). Learned only from a push steady for a second, the turret's own speeding up and slowing down over,
// and one that moves (at its stop it learns nothing), up slower than down.
constexpr float kGovernLeast = 0.03f, kGovernFrom = 0.5f, kGovernWait = 1.0f, kGovernTau = 0.15f, kGovernBack = 0.8f;
struct Governor {
    float share = 1.0f;
    float steady = 0.0f;  // seconds the push has been steady
    float was = 0.0f;
    float hold = 0.0f;  // seconds till what's seen shows the last cut
};
// (Well over the most: cut at once by as much, then once the cut can be seen again. A turret far faster than asked is caught within 0.7 s.)
constexpr float kGovernOver = 1.15f, kGovernSees = 0.15f;
inline void GovernStep(Governor& g, float asked, float most, float seen, bool seenKnown, float dt) {
    g.hold = g.hold > dt ? g.hold - dt : 0.0f;
    if (seenKnown && std::isfinite(seen) && std::fabs(seen) > kGovernOver * most && std::fabs(asked) > 0.2f * most) {
        if (g.hold > 0.0f)
            return;
        g.share = Clamp(g.share * most / std::fabs(seen), kGovernLeast, 1.0f);
        g.hold = kGovernSees;
        g.steady = 0.0f;
        return;
    }
    if (std::fabs(asked - g.was) > 0.1f * most || std::fabs(asked) < kGovernFrom * most) {
        g.steady = 0.0f;
        g.was = asked;
        return;
    }
    g.steady += dt;
    if (!seenKnown || g.hold > 0.0f || g.steady < kGovernWait || !std::isfinite(seen) || std::fabs(seen) < 0.3f * std::fabs(asked))
        return;
    const float to = Clamp(g.share * std::fabs(asked / seen), kGovernLeast, 1.0f);
    g.share += (to - g.share) * (1.0f - std::exp(-dt / (to < g.share ? kGovernTau : kGovernBack)));
}

constexpr float kCurve = 1.5f;   // fine aim near the middle
constexpr float kEase = 0.08f;   // seconds
struct Turret {
    bool ready = false;  // (as Drive's)
    float x = 0.0f, y = 0.0f;  // eased, of the most asked for
    Governor yaw, pitch;
    tankgovern::Governor now[2];  // (yaw's and pitch's, "tankgovern 1"; their shares are the ones above too)
    tankgovern::Governor zoomed[2];  // (the same while zoomed: what one learns is nothing to the other)
};
struct TurretOut {
    short rx = 0, ry = 0;
};
// up: the gun up with the stick forward ("tankinvert" the other way). seenYaw and seenPitch: the turret's own rates in the hull,
// degrees a second, for the governors.
// seenAt: when they were measured; zoom: how many times the picture is magnified (1 not at all): the turret then turns that much slower at the most.
inline TurretOut TurretStick(Turret& t, float x, float y, float dt, const Words& w, float seenYaw, float seenPitch, bool seenKnown, double seenAt = 0.0,
                             float zoom = 1.0f) {
    TurretOut o;
    if (!Finite2(x, y) || !std::isfinite(dt))
        x = y = 0.0f, dt = 0.0f;
    dt = Clamp(dt, 0.0f, 0.1f);
    const float length = std::sqrt(x * x + y * y);
    if (!t.ready || !(length > kRest)) {
        t.ready = t.ready || length <= kRest;
        t.x = t.y = 0.0f;  // (let go: still the same frame)
        t.yaw.steady = t.pitch.steady = 0.0f;
        for (int i = 0; i < 2; ++i)
            tankgovern::Rest(t.now[i]), tankgovern::Rest(t.zoomed[i]);
        return o;
    }
    const float past = Clamp((length - kRest) / (1.0f - kRest), 0.0f, 1.0f), v = std::pow(past, kCurve);
    const float ease = 1.0f - std::exp(-dt / kEase);
    t.x += (v * x / length - t.x) * ease;
    t.y += (v * y / length - t.y) * ease;
    const float most = w.turn < kTurretFull ? w.turn : kTurretFull;
    if (w.full > 0.0f) {
        t.yaw.share = t.pitch.share = Clamp(kTurretFull / w.full, kGovernLeast, 1.0f);
    } else if (w.govern) {
        tankgovern::Governor *g = zoom > 1.0f ? t.zoomed : t.now, *other = zoom > 1.0f ? t.now : t.zoomed;
        tankgovern::Rest(other[0]), tankgovern::Rest(other[1]);  // (in or out with the stick held: the other's measuring is over)
        const float wanted = zoom > 1.0f ? (w.fine > 1.0f ? w.fine : 1.0f) / zoom : 1.0f;  // (more asked for by "tankfine": no fault of the turret's)
        tankgovern::Step(g[0], t.x * most, most, seenYaw, seenAt, seenKnown, dt, wanted);
        tankgovern::Step(g[1], t.y * most, most, seenPitch, seenAt, seenKnown, dt, wanted);
        t.yaw.share = g[0].share, t.pitch.share = g[1].share;
    } else {
        GovernStep(t.yaw, t.x * most, most, seenYaw, seenKnown, dt);
        GovernStep(t.pitch, t.y * most, most, seenPitch, seenKnown, dt);
    }
    const float fine = zoom > 1.0f ? w.fine : 1.0f;
    const float wantX = t.x * most * t.yaw.share * fine, wantY = t.y * most * t.pitch.share * fine;
    const float rate = std::sqrt(wantX * wantX + wantY * wantY);
    if (!(rate > 1e-4f))
        return o;
    const float push = PadFor(rate) / rate;
    o.rx = Thumb(wantX * push);
    o.ry = Thumb(w.invert ? -wantY * push : wantY * push);
    return o;
}

// The turret's rates from the sight's yaw and pitch in the hull as they're read (seconds, degrees): over 0.08 s and more, so a frame's noise doesn't count.
struct Rates {
    bool have = false, known = false;
    double at = 0.0;
    float yaw = 0.0f, pitch = 0.0f;
    float yawRate = 0.0f, pitchRate = 0.0f;
};
inline void RatesStep(Rates& r, float yaw, float pitch, double at) {
    const double dt = at - r.at;
    if (!r.have || !(dt >= 0.0) || dt > 0.5) {
        r = Rates{};
        r.have = true;
        r.at = at, r.yaw = yaw, r.pitch = pitch;
        return;
    }
    if (dt < 0.08)
        return;
    r.yawRate = std::remainder(yaw - r.yaw, 360.0f) / static_cast<float>(dt);
    r.pitchRate = (pitch - r.pitch) / static_cast<float>(dt);
    r.known = std::isfinite(r.yawRate) && std::isfinite(r.pitchRate);
    r.at = at, r.yaw = yaw, r.pitch = pitch;
}

// ------------------------------------------------------------------ the buttons ------------------------------------------------------------------

constexpr float kPress = 0.6f, kLetGo = 0.4f;
constexpr double kReloadHold = 0.6;  // X, as on foot
struct ButtonsIn {
    float rightTrigger = 0.0f, leftTrigger = 0.0f;
    bool a = false, x = false, leftClick = false;
    bool rightClick = false;  // the right stick's quick click, let go this frame (inputrules::StepClick's)
};
// One held as the seat began does nothing till it has been let go.
struct Button {
    bool down = false, wait = true;
    bool Step(bool held) {  // true the frame a press begins
        if (!held)
            wait = down = false;
        else if (!wait && !down)
            return down = true;
        return false;
    }
};
struct Buttons {
    Kind kind = Kind::kNone;
    Button fire, smoke, a, x, boost;
    double xAt = 0.0;
    bool reloaded = false;
};
struct ButtonsOut {
    bool fire = false, boost = false, zoom = false;                 // held
    bool smoke = false, change = false, thermal = false, reload = false;  // once a press
};
inline ButtonsOut RouteButtons(Buttons& b, Kind k, const ButtonsIn& in, double now) {
    ButtonsOut o;
    if (k != b.kind) {
        b = Buttons{};
        b.kind = k;
    }
    if (k == Kind::kNone)
        return o;
    b.fire.Step(in.rightTrigger > (b.fire.down || b.fire.wait ? kLetGo : kPress));  // (not a number: never held)
    o.fire = b.fire.down;
    o.smoke = b.smoke.Step(in.leftTrigger > (b.smoke.down || b.smoke.wait ? kLetGo : kPress));
    o.zoom = b.smoke.down;
    o.change = b.a.Step(in.a);
    b.boost.Step(in.leftClick);
    o.boost = b.boost.down;
    o.thermal = in.rightClick;
    if (b.x.Step(in.x))
        b.xAt = now, b.reloaded = false;
    if (b.x.down && !b.reloaded && now - b.xAt >= kReloadHold)
        o.reload = b.reloaded = true;
    return o;
}

// ------------------------------------------------------------------ the sight's own mesh ------------------------------------------------------------------

// vehicles/m1a2/m1a2_screen_sp_tank_mesh, hung on the game's camera: its draws by their index count, first index and vertex size (the game's files,
// tools/gamesounds.cpp --mesh, 2026-12-21; its one model). The fourth is the frame's and the lamps' again for the depth (1170 + 1080 indices): left in, it
// would leave the box's shape cut out of the world.
constexpr int kBox = 1, kGlass = 2;
struct Section {
    const char* name;
    unsigned count, start, stride;
    int what;
};
constexpr Section kSections[] = {{"box", 1170, 0, 32, kBox},
                                 {"glass", 42, 1170, 32, kGlass},
                                 {"lamps", 1080, 1212, 32, kBox},
                                 {"box and lamps for the depth", 2250, 2292, 16, kBox}};
constexpr int kSectionCount = static_cast<int>(sizeof(kSections) / sizeof(kSections[0]));
// Which one a draw may be by its indices alone (its vertex size asked for only then); -1 none.
inline int SectionOf(unsigned count, unsigned start) {
    for (int i = 0; i < kSectionCount; ++i)
        if (kSections[i].count == count && kSections[i].start == start)
            return i;
    return -1;
}

// The glass drawn for both eyes (jethud.h's way for the jet's helmet display): each eye's is seen from the game camera's own place, where the glass hangs,
// so it stands in the same direction in both, on what the gun aims at, as far off as that. eye: the draw's eye; game: the game camera's place in its build.
constexpr float kGlassFarthest = 1.0f;  // metres: more is no eye of this seat's
inline bool GlassMove(const float eye[3], const float game[3], float out16[16]) {
    float off = 0.0f;
    for (int i = 0; i < 16; ++i)
        out16[i] = i % 5 == 0 ? 1.0f : 0.0f;
    for (int i = 0; i < 3; ++i) {
        const float d = eye[i] - game[i];
        out16[4 * i + 3] = d;
        off += d * d;
    }
    return off <= kGlassFarthest * kGlassFarthest;  // (not a number: false)
}

// ------------------------------------------------------------------ the sight's screen effect ------------------------------------------------------------------

// The black bars and the scan lines are the tone map's own vignette and film grain with the sight's numbers (Vehicles/common/LogicalPrefabs/Tank1pFX; the log
// of 2026-12-21: vignetteParams 0.1 3.9 2.8, the grain's texture scale 0.0005 0.4688): a vignette by the height alone that goes under zero 5 percent from the
// top and the bottom, a grain stretched flat across. What of the tone map's constants (postpin.cpp's copy for one draw) is that is taken out; an ordinary
// vignette or grain stays. Bits: 1 the bars, 2 the lines.
constexpr unsigned kGrainColorAt = 69, kGrainScaleAt = 72, kVignetteAt = 96, kVignetteAmountAt = 103;  // floats
inline int LeaveSightEffect(float* c, unsigned floats) {
    int out = 0;
    if (floats <= kVignetteAmountAt)
        return out;
    if (std::fabs(c[kVignetteAt + 1]) > 3.0f * std::fabs(c[kVignetteAt]))
        c[kVignetteAmountAt] = 0.0f, out |= 1;
    if (std::fabs(c[kGrainScaleAt]) < 0.01f && std::fabs(c[kGrainScaleAt + 1]) > 0.05f)
        c[kGrainColorAt] = c[kGrainColorAt + 1] = c[kGrainColorAt + 2] = 0.0f, out |= 2;
    return out;
}

// ------------------------------------------------------------------ the picture ------------------------------------------------------------------

// The picture's frame: level, facing where the sight does; the head turns in it (camera::SetFrameJet). The gun's rise and the hull's tilt aren't in it; the
// hull's turning is, for the game's turret goes round with its hull (measured 2026-12-21: 37 degrees a second both), and the gun stays before the player. A
// camera's rows are right, up, back; yaw is its back row's, atan2(x, z).
inline bool YawOf(const float* back, float& yaw) {
    if (!std::isfinite(back[0]) || !std::isfinite(back[1]) || !std::isfinite(back[2]) || !(back[0] * back[0] + back[2] * back[2] > 0.05f))
        return false;
    yaw = std::atan2(back[0], back[2]);
    return true;
}
inline float PitchOf(const float* back) { return -std::asin(Clamp(back[1], -1.0f, 1.0f)); }  // up positive
inline void LevelFrame(float yaw, int hand, jetseat::Frame& f) {
    f = jetseat::Frame{};
    f.back[0] = std::sin(yaw), f.back[1] = 0.0f, f.back[2] = std::cos(yaw);
    f.up[0] = 0.0f, f.up[1] = 1.0f, f.up[2] = 0.0f;
    f.right[0] = f.back[2], f.right[1] = 0.0f, f.right[2] = -f.back[0];
    if (hand < 0)
        for (float& v : f.right)
            v = -v;
}

enum class From : int { kNone = 0, kWeapon, kCamera, kHeld };
inline const char* FromName(From f) {
    return f == From::kWeapon ? "the weapon camera" : f == From::kCamera ? "the picture camera" : f == From::kHeld ? "the last one" : "nothing";
}
constexpr double kWeaponFreshMs = 60.0;
struct Sight {
    bool have = false;
    float yaw = 0.0f;
    float shown = 0.0f;  // evened ("tanksmooth")
};
// The sight's way this build: the weapon camera's as the game wrote it, else the picture camera's where its rows are the game's own (not the ones the mod
// left there), else the last one. view 1: the picture camera's first.
inline From SightStep(Sight& s, int view, bool weaponFresh, float weaponYaw, bool cameraOwn, float cameraYaw, float smooth, float dt) {
    From from = From::kNone;
    float yaw = s.yaw;
    if (weaponFresh && (view == 0 || !cameraOwn))
        yaw = weaponYaw, from = From::kWeapon;
    else if (cameraOwn)
        yaw = cameraYaw, from = From::kCamera;
    else if (s.have)
        from = From::kHeld;
    if (from == From::kNone)
        return from;
    const bool first = !s.have;
    s.have = true;
    s.yaw = yaw;
    if (first || !(smooth > 0.0f) || !(dt > 0.0f))
        s.shown = yaw;
    else
        s.shown = std::remainder(s.shown + std::remainder(yaw - s.shown, 2 * kPi) * (1.0f - std::exp(-dt / smooth)), 2 * kPi);
    return from;
}

}  // namespace tankseat
