#pragma once
// Gadgets used by hand the way the real ones are (#80's rules; #86): engine-free, the hands read them; nothing of the game here.
//   - Placeables (C4, M18 Claymore, M15 mine, T-UGS, radio beacon, mortar): let go of, set where the hand is if a surface is within reach.
//     C4 sticks to anything (a wall, the ground, a vehicle); the others need ground flat enough; the Claymore faces the way the hand faced it
//     and its legs unfold. Nothing in reach: a placeable drops, C4 is thrown with the hand's speed (as BF3's is).
//   - The C4 clacker (M57-type): the safety bail flipped off, then a firm squeeze fires every placed charge.
//   - The defibrillator: both paddles held, charged by rubbing them together, pressed on a downed teammate's chest apart: one shock.
//   - The repair tool: welds with its tip at a vehicle and the trigger held; heats while welding, overheats at 100%, restarts once cooled.
//   - The medic bag and ammo box: let go fast, thrown with the hand's speed; let go slowly near a surface, set down.
// Numbers marked "tuning" are first guesses for the headset.

#include <algorithm>
#include <cmath>

namespace gadgetrules {

struct Vec {
    double x = 0, y = 0, z = 0;  // y up
};
inline double Dot(const Vec& a, const Vec& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double Len(const Vec& a) { return std::sqrt(Dot(a, a)); }
inline Vec Sub(const Vec& a, const Vec& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

// ---- Placeables ----
enum class Placeable { kC4, kClaymore, kMine, kTugs, kBeacon, kMortar };
enum class Kind { kVehicle, kWorld };

// The nearest surface the hand's ray (or sphere) found: its distance from the palm, its normal (unit), and whether it is a vehicle.
struct Surface {
    bool found = false;
    double distance = 0;
    Vec normal{0, 1, 0};
    Kind kind = Kind::kWorld;
};

constexpr double kPlaceReach = 0.12;      // m: the palm this close to a surface sets the thing on it (tuning)
constexpr double kFlatEnough = 0.866;     // cos 30 degrees: ground up to 30 degrees steep (tuning)
constexpr double kThrowSpeed = 1.5;       // m/s: let go faster than this, a bag or C4 flies (tuning)

enum class Outcome { kSet, kStuck, kDropped, kThrown, kRefused };

struct Placed {
    Outcome outcome = Outcome::kDropped;
    double facingYaw = 0;  // the Claymore's front, the hand's yaw as it let go (degrees)
    bool legsOut = false;
};

// The hand opens holding a placeable: `surface` what it found, `handSpeed` its speed (m/s), `handYaw` the way it faced (degrees).
inline Placed LetGo(Placeable p, const Surface& surface, double handSpeed, double handYaw) {
    Placed r;
    const bool inReach = surface.found && surface.distance <= kPlaceReach;
    if (p == Placeable::kC4) {
        if (inReach)
            r.outcome = Outcome::kStuck;  // on anything, a vehicle included
        else
            r.outcome = handSpeed > kThrowSpeed ? Outcome::kThrown : Outcome::kDropped;
        return r;
    }
    const bool ground = inReach && surface.kind == Kind::kWorld && surface.normal.y >= kFlatEnough;
    if (!inReach) {
        r.outcome = Outcome::kDropped;
        return r;
    }
    if (!ground) {
        r.outcome = Outcome::kRefused;  // a wall, too steep, a vehicle: it stays in the hand
        return r;
    }
    r.outcome = Outcome::kSet;
    if (p == Placeable::kClaymore)
        r.facingYaw = handYaw, r.legsOut = true;  // "FRONT TOWARD ENEMY": the way the hand faced it
    return r;
}

// ---- The C4 clacker (M57-type firing device) ----
constexpr double kFirmSqueeze = 0.85;  // the grip's squeeze, 0-1, that closes the handle fully (tuning)

class Clacker {
public:
    void FlipBail(bool off) { bailOff_ = off; }
    bool BailOff() const { return bailOff_; }
    // Each frame: the hand's squeeze (0-1). A firm squeeze with the bail off fires once; it must open again before the next.
    bool Squeeze(double squeeze) {
        const bool closed = squeeze >= kFirmSqueeze;
        const bool fire = closed && !wasClosed_ && bailOff_;
        wasClosed_ = closed;
        return fire;
    }

private:
    bool bailOff_ = false, wasClosed_ = false;
};

// ---- The defibrillator ----
constexpr double kRubReach = 0.10;       // m: the paddles this close rub (tuning)
constexpr double kRubSpeed = 0.3;        // m/s: their speed against each other while rubbing (tuning)
constexpr double kChargeTime = 1.0;      // s of rubbing to charge (tuning)
constexpr double kChestReach = 0.20;     // m: a paddle this close to the chest's centre is on the chest (tuning)
constexpr double kPaddlesApart = 0.15;   // m: the two pads' places (right of the sternum, the left side) at least this far apart (tuning)

class Defib {
public:
    // Each frame: whether each hand holds its paddle, the paddles' places and their speed against each other, the frame's time (s).
    void Update(bool leftHeld, bool rightHeld, const Vec& left, const Vec& right, double relativeSpeed, double dt) {
        both_ = leftHeld && rightHeld;
        if (!both_) {
            rubbed_ = 0;
            return;
        }
        if (!charged_ && Len(Sub(left, right)) <= kRubReach && relativeSpeed >= kRubSpeed) {
            rubbed_ += dt;
            if (rubbed_ >= kChargeTime - 1e-9)  // (frame times summed: 10 x 0.1 s is a hair under 1)
                charged_ = true, rubbed_ = 0;
        } else {
            rubbed_ = 0;  // one rub: parted, slowed or let go, it starts again (the headset may want it otherwise)
        }
    }
    // Both paddles pressed on the downed teammate's chest (`chest` its centre): a shock when charged, both on the body and apart.
    bool Press(const Vec& left, const Vec& right, const Vec& chest) {
        if (!both_ || !charged_)
            return false;
        const bool onBody = Len(Sub(left, chest)) <= kChestReach && Len(Sub(right, chest)) <= kChestReach;
        if (!onBody || Len(Sub(left, right)) < kPaddlesApart)
            return false;
        charged_ = false;  // spent: charge again
        return true;
    }
    bool Charged() const { return charged_; }

private:
    bool both_ = false, charged_ = false;
    double rubbed_ = 0;
};

// ---- The repair tool ----
constexpr double kWeldReach = 0.30;     // m: the tip this close to a vehicle welds (tuning)
constexpr double kHeatPerSecond = 0.2;  // the heat gained a second of welding: 5 s to overheat (tuning)
constexpr double kCoolPerSecond = 0.25; // lost a second otherwise (tuning)
constexpr double kRestart = 0.3;        // overheated, it works again below this (tuning)

class RepairTool {
public:
    // Each frame: the tip's distance to the nearest vehicle (negative: none), the trigger held, the frame's time. True while it welds.
    bool Update(double vehicleDistance, bool trigger, double dt) {
        const bool canWeld = !overheated_ && trigger && vehicleDistance >= 0 && vehicleDistance <= kWeldReach;
        if (canWeld) {
            heat_ = std::min(1.0, heat_ + kHeatPerSecond * dt);
            if (heat_ >= 1.0)
                overheated_ = true;
        } else {
            heat_ = std::max(0.0, heat_ - kCoolPerSecond * dt);
            if (overheated_ && heat_ < kRestart)
                overheated_ = false;
        }
        return canWeld;
    }
    double Heat() const { return heat_; }
    bool Overheated() const { return overheated_; }

private:
    double heat_ = 0;
    bool overheated_ = false;
};

// ---- The medic bag and ammo box ----
inline Outcome LetGoBag(const Surface& surface, double handSpeed) {
    if (handSpeed > kThrowSpeed)
        return Outcome::kThrown;
    if (surface.found && surface.distance <= kPlaceReach)
        return Outcome::kSet;
    return Outcome::kDropped;
}

}  // namespace gadgetrules
