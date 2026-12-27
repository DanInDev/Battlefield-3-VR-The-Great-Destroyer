#pragma once
// The hands on a mounted gun's handles, for every gun that roofgun.h runs (docs/research/mounted_gun.md 20): what takes a handle, what lets go of it and why,
// which trigger fires, and where the player stands behind the gun. weapon.txt's words (turretwords.h), each on without its line, 0 as before 2026-12-23:
//
//   "turrethold"     A closed hand never loses the gun. Till now one more than 25 cm from its handle let go: the gun turned about the ring's axis and the
//                    hands about the player, who sat 11 cm behind it, so far enough round the two were that far apart with the gun just where the hands
//                    pointed (2026-12-22, eleven times in five minutes). Now only an open grip lets go, or a controller not seen for kLostFor. A recenter
//                    (which threw them off too) takes the gun, the hands and the player round together: nothing of them moves against another.
//   "turrettrigger"  With one hand on the gun either trigger fires it. A trigger pulled within kTriggerReach of a handle takes it by itself and fires.
//   "turretcenter"   He stands behind the gun. Till now his place on the ring faced where the stick had turned him, whatever his hands had done with the gun:
//                    a quarter turn round he looked past it from 16 cm beside it. Now his place goes round the ring with the gun in his hands, as a gunner
//                    walks round it (where he looks stays his own), and as both hands take it whatever is still between his head and the
//                    gunner's place goes in kEase. So the hands' angle about him is the gun's, one for one.
//
// Pure (tools/turrettest.cpp).

#include <cmath>
#include <cstdint>

#include "mountgun.h"

namespace turrethold {

using mountgun::V3;

struct Way {
    bool keep = false, trigger = false, centre = false;
    bool Any() const { return keep || trigger || centre; }
};

constexpr float kTriggerReach = 0.15f;  // m
constexpr double kLinger = 0.6;         // s: a handle taken by a trigger alone is held so long past its last pull (taps never drop the gun between them)
constexpr double kLostFor = 2.0;        // s
constexpr float kAgain = 0.40f;         // m
constexpr float kEase = 0.5f;           // s
constexpr float kShiftMost = 0.5f;      // m
constexpr float kAheadOfGun = 12.0f * mountgun::kDeg;  // his place is never further round than this from where the gun is
constexpr float kPlaceLag = 0.05f;      // s: ... and drawn to it in this time (a hand's shake never shakes the picture)
constexpr double kResettle = 0.12;      // s after a recenter till the pictures and the hands are of one room again

// How far a recenter turned the room under him: where his head last looked in the room as it was, for in the new one it looks straight ahead. Never the
// difference of two readings in the runtime's own room: its own recenter (the headset's button) moves that one between them. One thread's.
struct Room {
    float headYaw = 0.0f, turned = 0.0f;  // radians, left positive
    bool moved = false;
};
// A head's turn to the left out of its orientation (OpenXR's quaternion).
inline float YawOf(float x, float y, float z, float w) { return std::atan2(2.0f * (w * y + x * z), 1.0f - 2.0f * (x * x + y * y)); }
inline void NoteHead(Room& r, float yaw) { r.headYaw = std::isfinite(yaw) ? yaw : r.headYaw; }
inline void NoteMoved(Room& r) {
    r.turned = mountgun::Wrap(r.turned + r.headYaw);
    r.headYaw = 0.0f;
    r.moved = true;
}
inline bool TakeMoved(Room& r, float& turned) {
    const bool moved = r.moved;
    turned = r.turned;
    r.moved = false, r.turned = 0.0f;
    return moved;
}

enum class Why : uint8_t { kNone, kOpened, kTooFar, kLost, kScene, kRoom };
inline const char* WhyName(Why w) {
    static const char* const k[] = {"no reason known", "its grip opened", "too far from its handle", "its controller not seen", "a scene of the game's took the gun",
                                    "the room moved under him"};
    return k[static_cast<int>(w) <= 5 ? static_cast<int>(w) : 0];
}

struct Grip {
    bool pulled = false;
    bool stale = true;       // the trigger held since before the seat or the scene: nothing till let go of
    bool byTrigger = false;  // held by its trigger alone so far
    double pulledAt = -1e30;
    double lostAt = -1.0;
    bool again = false;      // off the gun by a scene or a controller not seen, its hand closed ever since: on it again by itself, within kAgain
    bool haveAt = false;
    V3 at;                   // from the head, in the room: where the controller was last seen
};
struct State {
    Grip grip[2];
    // His place on the ring (the level frame, from the ring's axis): the gunner's own at this heading, and shifted (the body's frame).
    bool have = false;
    float yaw = 0.0f;
    float apart = 0.0f, apartFrom = 0.0f;  // from the gun's heading, while a hand holds it
    V3 shift, shiftFrom, shiftTo;
    float eased = 1.0f;      // 0 to 1
    bool held = false, both = false;
    double settleAt = -1.0;  // a recenter: the hands' places taken for true again then
};
inline V3 Level2(V3 v) { return {v.x, 0.0f, v.z}; }
// The gun as its handles go round his place instead of the ring's axis: what the hands' places from there are solved with, so his own place's moves never turn it.
inline mountgun::Geometry FromHisPlace(mountgun::Geometry g) {
    g.pivot = g.pivot - g.eye;
    g.eye = V3{};
    return g;
}

struct HandIn {
    bool tracked = false, squeezed = false;
    float pull = 0.0f;
    float apart = 1e30f;  // from the nearest handle as the gun is (m)
};
struct GripOut {
    bool hold[2] = {};  // on the gun after this frame, as far as the grips and the triggers say
    bool take[2] = {};  // ... newly
    Why why[2] = {Why::kNone, Why::kNone};
};
// was: each grip squeezed the frame before (mountgun::Holds::was; brought on by HoldStep).
inline GripOut GripStep(State& s, const HandIn in[2], const bool on[2], const bool was[2], const Way& way, double now) {
    GripOut out;
    for (int i = 0; i < 2; ++i) {
        Grip& g = s.grip[i];
        const float pull = std::isfinite(in[i].pull) ? in[i].pull : 0.0f;
        const bool pulledWas = g.pulled;
        g.pulled = pull > (g.pulled ? 0.4f : 0.6f);
        if (pull < 0.4f)
            g.stale = false;
        if (g.pulled && !g.stale)
            g.pulledAt = now;
        g.again = g.again && in[i].squeezed;
        g.lostAt = in[i].tracked ? -1.0 : g.lostAt < 0.0 ? now : g.lostAt;
        if (on[i]) {
            if (in[i].squeezed)
                g.byTrigger = false;
            const bool pulling = way.trigger && g.pulled && !g.stale, closed = in[i].squeezed || pulling || (g.byTrigger && now - g.pulledAt < kLinger);
            const bool lost = !in[i].tracked && (!way.keep || now - g.lostAt > kLostFor);
            out.hold[i] = closed && !lost;
            if (!out.hold[i])
                out.why[i] = closed ? Why::kLost : Why::kOpened, g.byTrigger = false, g.again = closed && way.keep;
            continue;
        }
        if (!in[i].tracked)
            continue;
        const bool squeeze = in[i].squeezed && ((!was[i] && in[i].apart <= mountgun::kReach) || (g.again && in[i].apart <= kAgain));
        const bool trigger = way.trigger && g.pulled && !pulledWas && !g.stale && in[i].apart <= kTriggerReach;
        out.hold[i] = out.take[i] = squeeze || trigger;
        g.byTrigger = trigger && !in[i].squeezed;
        g.again = g.again && !out.take[i];
    }
    return out;
}

// The fire with "turrettrigger": either trigger while any hand holds the gun. One pulled already as the first hand took it waits to be let go of (no burst by
// closing a hand on it), but for the very pull that took it.
inline bool FireStep(mountgun::Fire& f, const float trigger[2], const bool holds[2], const State& s) {
    const bool held = holds[0] || holds[1];
    bool any = false;
    for (int i = 0; i < 2; ++i) {
        const float pull = std::isfinite(trigger[i]) ? trigger[i] : 0.0f;
        f.pulled[i] = pull > (f.pulled[i] ? 0.4f : 0.6f);
        if (held && !f.holding[i] && f.last[i] >= 0.4f && pull >= 0.4f)
            f.heldOff[i] = !(holds[i] && s.grip[i].byTrigger);
        if (pull < 0.4f || !held)
            f.heldOff[i] = false;
        f.holding[i] = held;
        f.last[i] = pull;
        any = any || (held && f.pulled[i] && !f.heldOff[i]);
    }
    f.down = any;
    return any;
}

struct CentreIn {
    float bodyYaw = 0.0f, turned = 0.0f;    // the body's heading, and what the stick turned it by this frame (right positive)
    bool holding = false, both = false;
    float wantedYaw = 0.0f, gunYaw = 0.0f;  // the hands' gun, eased; the game's
    V3 head;                                // the head from his place, the body's frame: his own lean in the room
    float dt = 0.0f;
};
inline void CentreStep(State& s, const CentreIn& in) {
    if (!s.have)
        s.have = true, s.yaw = mountgun::Wrap(in.bodyYaw - in.turned);
    if (!in.holding) {
        s.yaw = mountgun::Wrap(s.yaw + in.turned);
        s.held = s.both = false;
        s.eased = 1.0f;
        return;
    }
    const float gun = mountgun::Wrap(in.gunYaw + mountgun::Clamp(mountgun::Wrap(in.wantedYaw - in.gunYaw), -kAheadOfGun, kAheadOfGun));
    if (!s.held)
        s.apart = mountgun::Wrap(s.yaw - gun), s.eased = 1.0f;
    if (in.both && !s.both) {
        s.apartFrom = s.apart, s.shiftFrom = s.shift;
        const V3 to = Level2(in.head) * -1.0f;
        const float off = mountgun::Length(to);
        s.shiftTo = off > kShiftMost ? to * (kShiftMost / off) : to;
        s.eased = 0.0f;
    }
    s.held = true, s.both = in.both;
    if (s.eased < 1.0f) {  // (one hand opened in the middle of it: it goes on)
        s.eased = std::fmin(1.0f, s.eased + in.dt / kEase);
        const float t = s.eased * s.eased * (3.0f - 2.0f * s.eased);
        s.apart = s.apartFrom * (1.0f - t);
        s.shift = s.shiftFrom + (s.shiftTo - s.shiftFrom) * t;
    }
    const float left = mountgun::Wrap(gun + s.apart - s.yaw);
    s.yaw = mountgun::Wrap(s.yaw + left * (in.dt > 0.0f ? 1.0f - std::exp(-in.dt / kPlaceLag) : 0.0f));
}

// The steering's own rules with "turrethold". A push answered 1.5 degrees the wrong way is an inverted mouse, half a degree the ring's own last turning
// (2026-12-22: its way turned round twice in a quarter of a second on a mouse that wasn't inverted). The first push of a sitting may ask more than two
// degrees (kProbeMost), and its answer is told on the move. An axis that didn't answer asks again after a quarter of a second. The ring takes all of its
// vehicle's turning or none, by its own data (roofgun::kMounts keeps), never the shares between them that a moment's swings were read as.
constexpr float kProbeAnswer = 1.5f, kProbeMost = 45.0f;  // degrees
constexpr double kStopWait = 0.25;                       // s
constexpr float kSureTurn = 6.0f;                        // degrees: a way once known is turned round only by a turn asked of this much (mountgun::AngleRules)
constexpr float kOneWay = 0.8f;                         // of all that was asked: a turn that went one way (there and back leaves only the errors of both: the same, and TellBySweeps)

// Before an axis's step: its answer told on the move (AngleStep waits for a rest, which a gun swung right after sitting down doesn't come to): from 1.5 degrees of
// the turn asked, what it turned for them. angle: the game's now (degrees); slack: what else than the mouse may have moved it since its last rest (degrees: the
// vehicle's tipping). Returns what every degree asked since then was really worth of what was taken (1: nothing changed); all that was asked and is still on
// its way is put into the new measure.
inline float TellOnTheMove(mountgun::AngleAxis& x, float delay, float angle, double now, bool wrap, const mountgun::AngleRules& rules, float slack) {
    // (The answer comes eased in: what shows now was asked between a tenth of a second and nothing before its delay. Of all the gains these two bounds leave,
    // what is known stands unless it is none of them; told once the two are near each other, or far enough on.)
    float least = 0.0f, most = 0.0f;
    if (x.confirmed || x.rested || !x.haveCommand || !rules.guards || !mountgun::AskedThen(x, now - delay - 2.0f * rules.latency, least) || !mountgun::AskedThen(x, now - delay, most))
        return 1.0f;
    const float a = least - x.restAsked, z = most - x.restAsked, at = x.angle + (wrap ? mountgun::WrapDegrees(angle - x.angle) : angle - x.angle), turn = at - x.restAngle;
    if (!(std::fabs(a) >= 1.5f) || !(a * z > 0.0f) || !(turn / a > rules.wrongShare) || !(slack < 0.2f * std::fabs(a)))
        return 1.0f;
    const float lowest = std::fmin(turn / a, turn / z) - slack / std::fabs(a), highest = std::fmax(turn / a, turn / z) + slack / std::fabs(a);
    const float low = std::fmax(lowest * 0.93f, 0.01f), high = std::fmax(highest * 1.07f, 0.01f);
    const bool known = low <= 1.0f && high >= 1.0f;
    if (!(z / a < 1.35f) && !(std::fabs(a) >= (known ? 20.0f : 10.0f)))
        return 1.0f;
    x.confirmed = true;
    if (known)
        return 1.0f;
    // (on the whole a turn shows a fortieth of a second after its delay)
    float middle = 0.0f;
    const bool half = mountgun::AskedThen(x, now - delay - 0.5f * rules.latency, middle) && std::fabs(middle - x.restAsked) > 1.0f;
    const float was = x.gain, seen = half ? mountgun::Clamp(turn / (middle - x.restAsked), low, high) : std::sqrt(low * high);
    x.gain = mountgun::Clamp(x.gain * mountgun::Clamp(seen, rules.firstLow, rules.firstHigh), rules.gainLow, rules.gainHigh);
    const float worth = x.gain / was, more = (x.asked - x.restAsked) * (worth - 1.0f);
    x.asked += more, x.command += more, x.path += std::fabs(more);
    for (float& h : x.historyAsked)
        h = x.restAsked + (h - x.restAsked) * worth;
    return worth;
}
// What a count is worth, once known, told again by whole sweeps: from a moment the gun nearly stands to the next one, the turn it made against the turn asked of it, where that went one
// way and ten degrees or more. No rest is waited for (a gun whose count is taken for more or less than it is hunts at its place and hardly comes to one). What the sweep says within
// kDoubt of what's known is half taken; more than that only once the next sweep says the same: one sweep in which the game missed a beat, or something else turned the gun, changes nothing.
constexpr float kSweepLeast = 10.0f;               // degrees asked
constexpr float kSweepStill = 1.5f;                // degrees: asked within the answer's own spread (a tenth of a second) and less: it nearly stands
constexpr float kSweepSure = 0.04f;                // of the sweep: the most both ends may leave open together
constexpr float kDoubt = 0.12f, kSameWorth = 0.03f;
constexpr double kSweepMost = 6.0;                 // s
struct Sweeps {
    bool open = false;
    double at = 0.0;                                            // where the sweep began: when, ...
    float asked = 0.0f, gun = 0.0f, loose = 0.0f, path = 0.0f;  // ... the turn asked that showed by then and how much of it is open, the gun's angle, all that was ever asked
    float heard = 0.0f;                                         // what the last sweep said, too far off what's known to be taken at once (0: it wasn't)
    int told = 0;                                               // how often it was learned from
};
// Each frame after the axis's step. alone: nothing but the mouse turns the gun now (its vehicle doesn't turn, it doesn't fire, its readings are believed).
inline void TellBySweeps(Sweeps& w, mountgun::AngleAxis& x, float delay, double now, bool alone, const mountgun::AngleRules& rules) {
    float least = 0.0f, middle = 0.0f, most = 0.0f;
    if (!alone || !x.confirmed || !x.haveCommand || !mountgun::AskedThen(x, now - delay - 2.0f * rules.latency, least) ||
        !mountgun::AskedThen(x, now - delay - 0.5f * rules.latency, middle) || !mountgun::AskedThen(x, now - delay, most)) {
        w.open = false;
        return;
    }
    const float loose = std::fmax(std::fabs(most - least), std::fmax(std::fabs(most - middle), std::fabs(middle - least)));
    if (loose > kSweepStill)
        return;  // (on its way)
    const auto apart = [](float a, float b, float by) { return a > b * (1.0f + by) || b > a * (1.0f + by); };
    const float asked = middle - w.asked, way = x.path - w.path;
    const bool wide = std::fabs(asked) >= kSweepLeast, sure = loose + w.loose <= kSweepSure * std::fabs(asked);
    if (w.open && wide && !sure && now - w.at <= kSweepMost)
        return;  // (it stands stiller in a moment)
    if (w.open && wide && sure && now - w.at <= kSweepMost && std::fabs(asked) >= kOneWay * way) {
        const float ratio = (x.angle - w.gun) / asked;
        if (!(ratio > 0.2f && ratio < 5.0f) || !apart(ratio, 1.0f, kSameWorth)) {
            w.heard = 0.0f;  // (none at all: the game took no mouse, or a stop; or as known)
        } else if (!apart(ratio, 1.0f, kDoubt) || (w.heard > 0.0f && !apart(ratio, w.heard, kDoubt))) {
            x.gain = mountgun::Clamp(x.gain * std::sqrt(w.heard > 0.0f ? ratio * w.heard : ratio), rules.gainLow, rules.gainHigh);
            w.heard = 0.0f;
            ++w.told;
        } else {
            w.heard = ratio;
        }
    } else if (w.open && way < kSweepLeast && loose > w.loose + 0.3f) {
        return;  // (still where it began, and told less surely than then)
    }
    w.open = true;
    w.at = now, w.asked = middle, w.gun = x.angle, w.loose = loose, w.path = x.path;
}
// A stop found where the gun gave no answer is asked again half a second later: a moment the game took no mouse in never shortens the gun's reach.
inline void ForgetStop(mountgun::AngleAxis& x, double& foundAt, double now) {
    if (!x.stopsFound) {
        foundAt = -1.0;
    } else if (foundAt < 0.0) {
        foundAt = now;
    } else if (now - foundAt > 0.5) {
        x.stopsFound = 0;
        x.foundLo = -mountgun::kInf, x.foundHi = mountgun::kInf;
        foundAt = -1.0;
    }
}

}  // namespace turrethold
