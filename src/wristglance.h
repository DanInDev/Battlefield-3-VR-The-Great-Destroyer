#pragma once

// The wrist glance (issue #58): looking at the inside of a wrist shows what's worn there, the minimap on the left (#53) and the ammo counter on the
// right (#22) (the owner, 2026-12-02: "use the minimap on our left wrist, while having the ammo counter on the right wrist if we look at it").
// Worked out on its own so tools/wristglancetest.cpp runs it without the game: no game calls, no logs, header only.
//
// Ported from BF4-VR (..\..\bf4-vr, the owner's sibling mod): src/input/gestures.hpp/.cpp, forearm_glance and its helpers (transform_point,
// gaze_angle, palm_normal, head_pitch_down, forearm_in_view, advance), with the thresholds its headset sessions set (#55 there: the minimap only on
// a deliberate glance, never while the support arm braces the gun):
//   - the inner wrist (8 cm from the grip pose towards the elbow) within 20 degrees of the gaze, closer than 0.5 m to the eyes, the head at least
//     25 degrees down, and the palm's side facing the eyes within 40 degrees; for 0.25 s before it shows;
//   - it stays while the point is within 35 degrees of the gaze and the palm's side still faces the head, and hides 0.3 s after that fails;
//   - a hand that isn't tracked counts as looking away (hidden 0.3 s later, so a one-frame dropout doesn't flicker it); a busy hand never shows
//     and hides after the delay. Busy is the caller's: the left hand on the handguard, a magazine or a grenade; the right hand's gun shouldered or
//     aimed down the sights (the head's pitch keeps a level aim out anyway: wristglancetest 4).
//
// Poses are the controllers' grip poses and the eyes' midpoint in the room (OpenXR LOCAL as the tracking gives it), metres. The grip's axes are
// OpenXR's: -z along the handle, from the little finger to the thumb (NOT away from the wrist, as this said till 2026-12-16 and BF4-VR took it: the
// map then hung under the little finger, 10 cm off the drawn wrist, in the simulated headset's pictures); the elbow's way is kToElbow below; +x is the palm's normal out of the left palm and into the right one (for both hands held
// naturally +x points to the player's right). BF4-VR's note: check on SteamVR's Touch bindings in the headset that the palm's side isn't flipped
// (then the glance becomes the back of the hand: one sign).

#include <algorithm>
#include <cmath>

namespace wristglance {

struct V3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
struct Q4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};
struct Pose {
    V3 position;
    Q4 orientation;
};

inline V3 Rotate(const Q4& r, const V3& v) {
    const float tx = 2.0f * (r.y * v.z - r.z * v.y), ty = 2.0f * (r.z * v.x - r.x * v.z), tz = 2.0f * (r.x * v.y - r.y * v.x);
    return {v.x + r.w * tx + (r.y * tz - r.z * ty), v.y + r.w * ty + (r.z * tx - r.x * tz), v.z + r.w * tz + (r.x * ty - r.y * tx)};
}

namespace detail {
inline V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Length(V3 a) { return std::sqrt(Dot(a, a)); }
inline Q4 Normalized(Q4 q) {
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return l > 1e-9f ? Q4{q.x / l, q.y / l, q.z / l, q.w / l} : Q4{};
}
inline V3 Forward(const Pose& p) { return Rotate(Normalized(p.orientation), {0.0f, 0.0f, -1.0f}); }
inline float AngleBetween(V3 a, V3 b) {
    const float lengths = Length(a) * Length(b);
    if (lengths <= 1e-9f)
        return 3.14159265f;
    return std::acos(std::clamp(Dot(a, b) / lengths, -1.0f, 1.0f));
}
}  // namespace detail

// p's position plus its orientation times offset.
inline V3 TransformPoint(const Pose& p, const V3& offset) {
    const V3 r = Rotate(detail::Normalized(p.orientation), offset);
    return {p.position.x + r.x, p.position.y + r.y, p.position.z + r.z};
}
// The angle between the head's forward (-z) and the way from the head to point.
inline float GazeAngle(const Pose& head, const V3& point) { return detail::AngleBetween(detail::Forward(head), detail::Sub(point, head.position)); }
// The unit normal out of the palm (and the inner forearm): +x of the left grip, -x of the right. hand: 0 the left controller, 1 the right.
inline V3 PalmNormal(const Pose& grip, int hand) { return Rotate(detail::Normalized(grip.orientation), {hand == 1 ? -1.0f : 1.0f, 0.0f, 0.0f}); }
// How far the head looks below the horizon, radians (negative: above).
inline float HeadPitchDown(const Pose& head) { return std::asin(std::clamp(-detail::Forward(head).y, -1.0f, 1.0f)); }

// The way from the grip to the elbow in the grip's axes, the wrist straight: straight back from where the controller points. A Touch controller's aim is
// its handle's -z turned 60 degrees down about x (the mod's learned grip to aim, tools/simxr kGripFromAim), so back along the aim is (0, sin 60, cos 60).
inline constexpr float kToElbow[3] = {0.0f, 0.8660254f, 0.5f};

// A grip's orientation with its +x along x and the elbow along elbow (made square to x): the bench's made-up poses.
inline Q4 GripAlong(V3 x, V3 elbow) {
    const auto unit = [](V3 v) {
        const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        return l > 1e-9f ? V3{v.x / l, v.y / l, v.z / l} : V3{1.0f, 0.0f, 0.0f};
    };
    x = unit(x);
    const float along = detail::Dot(x, elbow);
    elbow = unit({elbow.x - x.x * along, elbow.y - x.y * along, elbow.z - x.z * along});
    // The grip's y and z from the elbow's way e and s = e x x: e = y sin 60 + z cos 60, s = y cos 60 - z sin 60.
    const V3 s{elbow.y * x.z - elbow.z * x.y, elbow.z * x.x - elbow.x * x.z, elbow.x * x.y - elbow.y * x.x};
    const V3 y{elbow.x * kToElbow[1] + s.x * kToElbow[2], elbow.y * kToElbow[1] + s.y * kToElbow[2], elbow.z * kToElbow[1] + s.z * kToElbow[2]};
    const V3 z{elbow.x * kToElbow[2] - s.x * kToElbow[1], elbow.y * kToElbow[2] - s.y * kToElbow[1], elbow.z * kToElbow[2] - s.z * kToElbow[1]};
    // The quaternion of the rotation whose columns are x, y, z (Shepperd's way, the largest of the four first).
    const float t[4] = {x.x + y.y + z.z, x.x - y.y - z.z, y.y - x.x - z.z, z.z - x.x - y.y};
    const int most = static_cast<int>(std::max_element(t, t + 4) - t);
    const float r = std::sqrt(std::max(0.0f, 1.0f + t[most])), h = 0.5f / r;
    switch (most) {
    case 0: return {(y.z - z.y) * h, (z.x - x.z) * h, (x.y - y.x) * h, 0.5f * r};
    case 1: return {0.5f * r, (x.y + y.x) * h, (z.x + x.z) * h, (y.z - z.y) * h};
    case 2: return {(x.y + y.x) * h, 0.5f * r, (y.z + z.y) * h, (z.x - x.z) * h};
    default: return {(z.x + x.z) * h, (y.z + z.y) * h, 0.5f * r, (x.y - y.x) * h};
    }
}

// What faces the eyes for a glance: the inside of the wrist (the palm's side), or a held gun's side or underside (its magazine looked at,
// not along its barrel).
enum class Facing { kPalm, kGunSide };

struct Config {
    int hand = 0;                        // the controller whose axes the grip has: 0 the left, 1 the right
    float offset[3] = {0.0f, 0.08f * kToElbow[1], 0.08f * kToElbow[2]};  // the glance point (the inner wrist, 8 cm towards the elbow) from the grip
                                         // pose, grip axes, the left hand's (x mirrored for the right)
    float showCone = 0.35f;              // the gaze within 20 degrees of the point to show
    float hideCone = 0.61f;              // kept within 35 degrees
    float facing = 0.766f;               // kPalm: cos of the largest angle between the palm's side and the way to the eyes (40 degrees)
                                         // kGunSide: the largest |cos| between the barrel (the grip's -z) and the way to the eyes
    float maxDistance = 0.5f;            // the point at most this far from the eyes, metres
    float minHeadPitch = 0.436f;         // radians the head looks below the horizon (25 degrees); 0: any
    float dwell = 0.25f;                 // seconds the show condition holds before it shows
    float hideDelay = 0.3f;              // seconds outside the stay condition before it hides
    Facing kind = Facing::kPalm;
};

// The minimap's wrist (the off hand's: the left, the right when left-handed) and the ammo counter's (the gun hand's): BF4-VR's thresholds.
inline Config LeftWrist(bool leftHanded = false) {
    Config c;
    c.hand = leftHanded ? 1 : 0;
    return c;
}
inline Config RightWrist(bool leftHanded = false) {
    Config c;
    c.hand = leftHanded ? 0 : 1;
    return c;
}

// The minimap's wrist, quick (the owner, 2026-12-05: "a lot more responsive and quick than BF4-VR's, where it is a little finicky"): the wrist
// within 30 degrees of the gaze (BF4-VR 20), the palm's side within 55 degrees of the eyes (40), the head 10 degrees down (25), up to 0.6 m (0.5),
// shown after 0.08 s (0.25); kept within 45 degrees, hidden 0.25 s after. The left hand on the handguard still never shows it: its palm faces the
// gun, not the eyes (wristglancetest).
inline Config QuickWrist(bool leftHanded = false) {
    Config c = LeftWrist(leftHanded);
    c.showCone = 0.524f;
    c.hideCone = 0.785f;
    c.facing = 0.574f;
    c.maxDistance = 0.6f;
    c.minHeadPitch = 0.175f;
    // (#110, the owner 2026-12-21: the map "often appears when you are just using the weapon": 0.08 s let a wrist swept past the eyes show it.
    // Held a moment now; the hand's being free is the caller's, MapHandBusy.)
    c.dwell = 0.2f;  // (a moment, still under BF4-VR's 0.25)
    c.hideDelay = 0.25f;
    return c;
}

// The wrist map's hand is busy (#110): the gun in two hands, the map's hand holding something (an item, a gadget, a grenade) or a magazine, or
// on the gun in any way (inUse: the handguard alone with the right away, a regrip, the grip in that hand; the verifier, 2026-12-21). A busy hand
// never shows the map, and hides it after the glance's delay.
inline bool MapHandBusy(bool twoHands, bool holds, bool magazine, bool inUse) {
    return twoHands || holds || magazine || inUse;
}

// A magazine held in a hand, looked into (the owner, 2026-12-14, #92: the ammo readout shows only so, never for the gun hand alone): the point in the
// palm, a little ahead of the grip; the gaze close on it (within 17 degrees, kept within 30), the hand near (45 cm at most: brought up to the eyes),
// the palm's side not turned away from the eyes (90 degrees: any of it seen), any head pitch. Which hand holds one is the caller's (hands::MagazineIn).
inline Config HeldMagazine(int hand) {
    Config c;
    c.hand = hand == 0 ? 0 : 1;
    c.offset[0] = 0.0f, c.offset[1] = -0.02f, c.offset[2] = -0.03f;
    // (#103, the owner 2026-12-21: "I can barely if at all get the magazine check working": the look 17 degrees and the palm square to the eyes
    // were too narrow for a magazine turned over to read its top. Now 26 degrees, the palm up to 107 degrees off, 55 cm.)
    c.showCone = 0.45f;
    c.hideCone = 0.62f;
    c.facing = -0.3f;
    c.maxDistance = 0.55f;
    c.minHeadPitch = 0.0f;
    c.dwell = 0.15f;
    c.hideDelay = 0.3f;
    c.kind = Facing::kPalm;
    return c;
}

namespace detail {
inline V3 GlancePoint(const Pose& grip, const Config& c) {
    return TransformPoint(grip, {c.hand == 1 ? -c.offset[0] : c.offset[0], c.offset[1], c.offset[2]});
}
}  // namespace detail

namespace detail {
// Whether the glance's side faces the eyes (toEyes from the point, distance its length): the palm's side within the facing angle, or the
// gun seen from the side (|cos| of the barrel to the eyes at most facing). loose: the stay condition's (the palm's side merely towards the
// eyes; the gun's barrel not pointing at them within 25 degrees).
inline bool Faces(const Pose& grip, const Config& c, const V3& toEyes, float distance, bool loose) {
    if (c.kind == Facing::kGunSide) {
        const float along = std::fabs(Dot(Forward(grip), toEyes)) / distance;
        return along <= (loose ? 0.906f : c.facing);
    }
    const float palm = Dot(PalmNormal(grip, c.hand), toEyes) / distance;
    // (The stay condition never stricter than the show condition: with the magazine's facing below 0 (#103) a palm 90-107 degrees off showed,
    // failed to stay, hid 0.3 s later and showed again, a flicker on the bench. 0.2 looser than the show's, 0 at most as before.)
    return loose ? palm > std::min(0.0f, c.facing - 0.2f) : palm >= c.facing;
}
}  // namespace detail

// The show condition, this frame.
inline bool InView(const Pose& head, const Pose& grip, const Config& c) {
    const V3 point = detail::GlancePoint(grip, c);
    const V3 toEyes = detail::Sub(head.position, point);
    const float distance = detail::Length(toEyes);
    if (distance > c.maxDistance || (c.minHeadPitch > 0.0f && HeadPitchDown(head) < c.minHeadPitch) || distance <= 1e-6f)
        return false;
    return GazeAngle(head, point) <= c.showCone && detail::Faces(grip, c, toEyes, distance, false);
}

// Why the show condition fails this frame, for the log (#103): nullptr when it holds.
inline const char* Refusal(const Pose& head, const Pose& grip, const Config& c) {
    const V3 point = detail::GlancePoint(grip, c);
    const V3 toEyes = detail::Sub(head.position, point);
    const float distance = detail::Length(toEyes);
    if (distance <= 1e-6f || distance > c.maxDistance)
        return "too far from the eyes";
    if (c.minHeadPitch > 0.0f && HeadPitchDown(head) < c.minHeadPitch)
        return "the head not tipped down enough";
    if (GazeAngle(head, point) > c.showCone)
        return "not looked at (off the look's middle)";
    if (!detail::Faces(grip, c, toEyes, distance, false))
        return c.kind == Facing::kGunSide ? "the gun not seen from its side" : "the palm turned away";
    return nullptr;
}

class Glance {
public:
    explicit Glance(const Config& config = {}) : config_(config) {}
    void Configure(const Config& config) { config_ = config; }
    const Config& config() const { return config_; }

    // Whether it's shown after this frame. tracked false counts as looking away; busy never shows and hides after the delay.
    bool Update(const Pose& head, const Pose& grip, bool tracked, float seconds, bool busy = false) {
        bool show = false, stay = false;
        if (tracked && !busy) {
            show = InView(head, grip, config_);
            const V3 point = detail::GlancePoint(grip, config_);
            const V3 toEyes = detail::Sub(head.position, point);
            const float distance = detail::Length(toEyes);
            stay = distance > 1e-6f && GazeAngle(head, point) <= config_.hideCone && detail::Faces(grip, config_, toEyes, distance, true);
        }
        Advance(show, stay, std::max(seconds, 0.0f));
        return visible_;
    }
    bool Visible() const { return visible_; }
    void Reset() {
        visible_ = false;
        timer_ = 0.0f;
    }

private:
    // Shown after the show condition held dwell seconds; hidden after the stay condition failed hideDelay seconds (BF4-VR's advance).
    void Advance(bool show, bool stay, float seconds) {
        if (!visible_) {
            timer_ = show ? timer_ + seconds : 0.0f;
            if (show && timer_ >= config_.dwell) {
                visible_ = true;
                timer_ = 0.0f;
            }
            return;
        }
        timer_ = stay ? 0.0f : timer_ + seconds;
        if (!stay && timer_ >= config_.hideDelay) {
            visible_ = false;
            timer_ = 0.0f;
        }
    }

    Config config_;
    bool visible_ = false;
    float timer_ = 0.0f;
};

}  // namespace wristglance
