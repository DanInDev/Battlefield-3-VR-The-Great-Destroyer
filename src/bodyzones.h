#pragma once

// The body's places in together mode (issue #56; the owner, 2026-12-02: "the 3d rendered grenade and the right side of chest, knife on the left
// side, main on the sling, secondary right hip, shoulders for gadgets", as in BF4-VR). Worked out on its own so tools/bodyzonetest.cpp runs it
// without the game: no game calls, no logs, header only.
//
// Ported from BF4-VR (..\..\bf4-vr, the owner's sibling mod): src/weapon/body_rig.hpp/.cpp (sized_offset, level_head, body_point,
// slot_model_point, grenade_pouch, sling_point), src/weapon/holsters.hpp/.cpp (holster_config's zones, holsters::update, draw_for) and
// src/body/body_size.hpp (size_for), with the measurements and the owner's headset notes that set them there:
//   the sling          the primary, the gun hand only: belly height, gun side, a hand's width in front, where a let-go rifle hangs (BF4-VR #38)
//   the right hip      the secondary; the sling and the hip 30 cm apart, 14 cm each, the nearer centre wins (BF4-VR #57)
//   the left chest     the knife, high, a cross draw with the gun hand
//   over the shoulders gadget 1 (the gun side) and gadget 2 (the off side), 31 cm round (BF4-VR #71, the owner: "barely worked" at 15 cm), either
//                      hand while it's free; the cheek (aiming) and the mouth stay outside, at every height (below)
// One change from BF4-VR: the zones' radii scale with the player's height as their centres do. BF4-VR scales only the centres, and its own note
// says "below about 1.62 m the mouth is inside" the shoulders' zones: a 1.60 m player's grip at the mouth or the cheek drew a gadget there
// (#56's verifier). In proportion, every height keeps the reference body's margins (bodyzonetest 6).
//   the right chest    the grenades: the off hand's pouch (reaches across), no holster (#54, #60)
// The campaign's own holsters (holster.h: the primary on the right shoulder, the secondary on the left ...) are the original's and stay as they are.
//
// Space: the room's (OpenXR LOCAL as the tracking gives it), metres, y up. A body yaw of 0 faces -z and +yaw turns left: forward is (-sin, 0, -cos),
// right (cos, 0, -sin): pouch.h's BodyFrame heading is the same. Offsets are in the body's frame: x towards the gun side, y up, z back, from
// between the eyes. Mirrored for a left-handed player (x flipped).

#include <cmath>

namespace bodyzones {

struct V3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
struct Q4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};

// The player's size (BF4-VR #46, #50). The places are laid out for a 1.78 m body; a measure left at 0 follows the height.
inline constexpr float kReferenceStature = 1.78f;
inline constexpr float kReferenceChestDepth = 0.10f;  // the chest's places in front of the eyes
inline constexpr float kReferenceHipDrop = 0.75f;     // the hip below the eyes
// A place lower than this below the eyes is a hip place (the hip at -0.75); the sling (-0.50) and the chest's are not.
inline constexpr float kHipZoneLine = -0.6f;

struct SizeSettings {
    float height = 0.0f;      // metres; 0: the reference body
    float chestDepth = 0.0f;  // metres; 0: from the height (BF4-VR's shoulder drop is left out: no place here uses it)
    float hipDrop = 0.0f;     // metres; 0: from the height
};

struct Size {
    float scale = 1.0f;  // the height against the reference: widths, heights, the shoulders, the zones' radii
    float chestDepth = kReferenceChestDepth;
    float hipDrop = kReferenceHipDrop;
};

inline Size SizeFor(const SizeSettings& s) {
    Size size;
    const float ratio = s.height / kReferenceStature;
    size.scale = std::isfinite(ratio) && ratio > 0.5f && ratio < 1.5f ? ratio : 1.0f;
    const auto pick = [&](float manual, float reference, float low, float high) {
        return std::isfinite(manual) && manual >= low && manual <= high ? manual : reference * size.scale;
    };
    size.chestDepth = pick(s.chestDepth, kReferenceChestDepth, 0.02f, 0.30f);
    size.hipDrop = pick(s.hipDrop, kReferenceHipDrop, 0.40f, 1.10f);
    return size;
}

// The places (body frame, the reference body).
inline constexpr V3 kSling{0.10f, -0.50f, -0.12f};
inline constexpr V3 kHip{0.22f, -0.75f, 0.0f};
inline constexpr V3 kKnife{-0.10f, -0.27f, -0.10f};
inline constexpr V3 kGadget1{0.20f, 0.05f, 0.15f};
inline constexpr V3 kGadget2{-0.20f, 0.05f, 0.15f};
inline constexpr V3 kGrenade{0.11f, -0.27f, -0.10f};

// An offset laid out for the reference body, fitted to this one: widths and heights scale with the height, a hip place sits at the hip drop, a
// place in front of the eyes at the chest depth.
inline V3 SizedOffset(const V3& o, const Size& size) {
    const float y = o.y <= kHipZoneLine ? o.y * size.hipDrop / kReferenceHipDrop : o.y * size.scale;
    const float z = o.z < 0.0f ? o.z * size.chestDepth / kReferenceChestDepth : o.z * size.scale;
    return {o.x * size.scale, y, z};
}

inline V3 Rotate(const Q4& r, const V3& v) {
    const float tx = 2.0f * (r.y * v.z - r.z * v.y), ty = 2.0f * (r.z * v.x - r.x * v.z), tz = 2.0f * (r.x * v.y - r.y * v.x);
    return {v.x + r.w * tx + (r.y * tz - r.z * ty), v.y + r.w * ty + (r.z * tx - r.x * tz), v.z + r.w * tz + (r.x * ty - r.y * tx)};
}

// Where the eyes would be with the head level (BF4-VR's headset note, 2026-11-14: looking down at a pouch or the hip tipped the eyes forward and
// down about the neck, and every place with them: 70 degrees down drops them 12.5 cm by this neck model, bodyzonetest 5; BF4-VR's note says ~11). The neck pivot sits kEyeAboveNeck below and kEyeAheadOfNeck
// behind the eyes (the usual VR neck model, pouch.h's neck point too); the head's pitch and roll are taken out about it, its yaw kept.
// q: the eyes' orientation (y up, -z forward).
inline constexpr float kEyeAboveNeck = 0.075f;
inline constexpr float kEyeAheadOfNeck = 0.08f;
inline V3 LevelHead(const V3& eyes, const Q4& q) {
    const V3 now = Rotate(q, {0.0f, kEyeAboveNeck, -kEyeAheadOfNeck});
    const V3 neck{eyes.x - now.x, eyes.y - now.y, eyes.z - now.z};
    const V3 forward = Rotate(q, {0.0f, 0.0f, -1.0f});
    const float flat = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    if (!(flat > 1e-3f))
        return eyes;  // straight up or down: no yaw to keep
    const float fx = forward.x / flat, fz = forward.z / flat;
    return {neck.x + fx * kEyeAheadOfNeck, neck.y + kEyeAboveNeck, neck.z + fz * kEyeAheadOfNeck};
}

// A body-frame offset in the room, for a body at yaw (radians) with its eyes at head.
inline V3 BodyPoint(const V3& head, float yaw, const V3& offset, bool leftHanded, const Size& size = {}) {
    const float s = std::sin(yaw), c = std::cos(yaw);
    const V3 sized = SizedOffset(offset, size);
    const float x = leftHanded ? -sized.x : sized.x;
    return {head.x + x * c + sized.z * s, head.y + sized.y, head.z - x * s + sized.z * c};
}

// Where an item's copy is drawn for its place at point: moved ahead along the body's facing so it sits on the chest, not in it (BF4-VR #41, the
// owner: "the knife and grenades were drawn inside the body"; slot_models_ahead 8 cm). The grab zone stays at point.
inline V3 SlotModelPoint(const V3& point, float yaw, float ahead) {
    return {point.x - std::sin(yaw) * ahead, point.y, point.z - std::cos(yaw) * ahead};
}

enum class Item { None, Primary, Secondary, Knife, Gadget1, Gadget2 };
inline constexpr int kZones = 5;

inline const char* ItemName(Item item) {
    switch (item) {
    case Item::None: return "none";
    case Item::Primary: return "primary";
    case Item::Secondary: return "secondary";
    case Item::Knife: return "knife";
    case Item::Gadget1: return "gadget1";
    case Item::Gadget2: return "gadget2";
    }
    return "?";
}

struct Zone {
    Item item = Item::None;
    V3 offset;
    float radius = 0.0f;
    bool offHand = false;  // the off hand may draw here too (while it's free)
};

struct Config {
    Zone zones[kZones] = {
        // (#131, the owner 2026-12-22: "make the grab zones much larger": the sling and the hip 14 cm -> 20, the knife 11 -> 15; the shoulders stay
        // 31, the face's own clearance. Zones that now reach each other, or the grenade's place, go to the nearer centre: Update, NearestZone.)
        {Item::Primary, kSling, 0.20f},
        {Item::Secondary, kHip, 0.20f},
        {Item::Knife, kKnife, 0.15f},
        {Item::Gadget1, kGadget1, 0.31f, true},
        {Item::Gadget2, kGadget2, 0.31f, true},
    };
    float yawSlack = 0.6f;  // the body turns when the head is this far (radians) off it
    // The grenade's place at the right chest (grenadehands takes there, its own reach): a hand nearer it than to a zone's centre, and within this,
    // draws nothing here (the grenade's). 0: none.
    float grenadeReach = 0.14f;
};

// The distance from p to the nearest zone's centre for a body at yaw (the grenade's take defers to a zone nearer the hand, #131).
inline float NearestZone(const V3& head, float yaw, bool leftHanded, const Size& size, const V3& p, const Config& c = {}) {
    float best = 1e9f;
    for (const Zone& z : c.zones) {
        const V3 at = BodyPoint(head, yaw, z.offset, leftHanded, size);
        const float dx = p.x - at.x, dy = p.y - at.y, dz = p.z - at.z;
        const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
        best = d < best ? d : best;
    }
    return best;
}

struct Frame {
    bool headValid = false;
    V3 head;  // between the eyes, levelled (LevelHead)
    float headYaw = 0.0f;  // radians: atan2(-forward.x, -forward.z), 0 looking along -z, + turned left
    bool handValid = false;
    V3 gunHand;  // the gun hand's grip point
    bool gunGrip = false;
    bool offHandValid = false;
    V3 offHand;
    bool offGrip = false;
    bool offBusy = false;  // the handguard, a magazine, a grenade, a menu
    bool leftHanded = false;
    Size size;
};

struct Result {
    Item draw = Item::None;     // a grip pressed in this zone this frame: draw it
    Item zone = Item::None;     // the gun hand's zone (claim its grip, a click)
    Item offZone = Item::None;  // the off hand's
    bool hasCentres = false;    // the zones' centres and radii in the room, Config order (for a log or rings)
    V3 centres[kZones];
    float radii[kZones] = {};
};

class Zones {
public:
    explicit Zones(const Config& config = {}) : config_(config) {}

    Result Update(const Frame& f) {
        Result r;
        const bool pressed = f.gunGrip && !lastGrip_;
        lastGrip_ = f.gunGrip;
        const bool offPressed = f.offGrip && !lastOffGrip_;
        lastOffGrip_ = f.offGrip;
        const bool gun = f.handValid, off = f.offHandValid && !f.offBusy;
        if (!f.headValid || (!gun && !off))
            return r;
        // The body follows the head's yaw only past the slack.
        if (!bodyKnown_) {
            bodyYaw_ = f.headYaw;
            bodyKnown_ = true;
        }
        const float apart = Wrap(f.headYaw - bodyYaw_);
        if (apart > config_.yawSlack)
            bodyYaw_ = Wrap(bodyYaw_ + apart - config_.yawSlack);
        else if (apart < -config_.yawSlack)
            bodyYaw_ = Wrap(bodyYaw_ + apart + config_.yawSlack);
        float best = 1e9f, offBest = 1e9f;
        r.hasCentres = true;
        for (int i = 0; i < kZones; ++i) {
            const Zone& zone = config_.zones[i];
            const V3 at = BodyPoint(f.head, bodyYaw_, zone.offset, f.leftHanded, f.size);
            const float radius = zone.radius * f.size.scale;  // in proportion, as the centres (the header: the mouth at 1.60 m)
            r.centres[i] = at;
            r.radii[i] = radius;
            if (gun) {
                const float d = Distance(f.gunHand, at);
                if (d < radius && d < best) {
                    best = d;
                    r.zone = zone.item;
                }
            }
            if (off && zone.offHand) {
                const float d = Distance(f.offHand, at);
                if (d < radius && d < offBest) {
                    offBest = d;
                    r.offZone = zone.item;
                }
            }
        }
        // (#131: the grenade's place nearer the hand than its zone's centre, within its reach: the grenade's, no draw here.)
        if (config_.grenadeReach > 0.0f) {
            const V3 g = BodyPoint(f.head, bodyYaw_, kGrenade, f.leftHanded, f.size);
            const float reach = config_.grenadeReach * f.size.scale;
            if (gun && r.zone != Item::None && Distance(f.gunHand, g) < reach && Distance(f.gunHand, g) < best)
                r.zone = Item::None;
            if (off && r.offZone != Item::None && Distance(f.offHand, g) < reach && Distance(f.offHand, g) < offBest)
                r.offZone = Item::None;
        }
        if (pressed && r.zone != Item::None)
            r.draw = r.zone;
        else if (offPressed && r.offZone != Item::None)
            r.draw = r.offZone;
        return r;
    }

    float BodyYaw() const { return bodyYaw_; }
    bool BodyKnown() const { return bodyKnown_; }
    void Reset() { *this = Zones(config_); }

private:
    static float Wrap(float a) {
        constexpr float kPi = 3.14159265f;
        while (a > kPi)
            a -= 2.0f * kPi;
        while (a < -kPi)
            a += 2.0f * kPi;
        return a;
    }
    static float Distance(const V3& a, const V3& b) {
        const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    Config config_;
    bool lastGrip_ = false, lastOffGrip_ = false, bodyKnown_ = false;
    float bodyYaw_ = 0.0f;
};

// What a grip at a place does (BF4-VR #49). Another weapon: the game switches to it. The weapon already in hand but hanging on the sling: it comes
// to the hand at once. The weapon already in the hand: nothing.
enum class Draw { Nothing, Switch, TakeIntoHand };
inline Draw DrawFor(bool alreadySelected, bool onSling) {
    if (!alreadySelected)
        return Draw::Switch;
    return onSling ? Draw::TakeIntoHand : Draw::Nothing;
}

}  // namespace bodyzones
