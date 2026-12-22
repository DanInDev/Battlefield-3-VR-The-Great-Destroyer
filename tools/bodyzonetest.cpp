// The body's places for together mode (src/bodyzones.h, issue #56; the owner's layout of 2026-12-02, BF4-VR's), without the game: the sling, the
// right hip, the left chest, the shoulders and the right chest's grenade place, in a body frame that follows the head's yaw lazily, fitted to the
// player's size, from the eyes levelled about the neck. BF4-VR's tests/reload_test.cpp (test_holsters, test_level_head, test_slot_model_point)
// carried over. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the places: each zone's centre picks its item; the aiming position, the cheek, the mouth, the face, the support hand on the handguard and
//      the off hand's pouches pick nothing; the gadget zones big (31 cm) round the shoulders
//   2  the sling and the hip 30 cm apart: a reach within 8 cm of either always gets that one
//   3  the grip: a press in a zone draws, a grip carried in does not; the zone is reported while the hand is there; no head, no zones
//   4  the body's yaw: a head turned 0.5 rad leaves the zones, 1.0 rad turns the body to 0.4 and the zones with it; the centres reported
//   5  the neck: looking down 70 degrees drops the eyes 12.5 cm by this neck model, the levelled eyes stay where they were, and the hip zone with them
//   6  the body's size: a 1.60 m and a 1.95 m player (every place and its radius in proportion; the mouth, the cheek and the face outside the
//      shoulders' zones at both, where BF4-VR's fixed radii took the mouth below 1.62 m; a hand at the reference body's hip misses on the small
//      one); chest depth and hip drop set by hand move only their places
//   7  left-handed: every place mirrored
//   8  the off hand: the gadgets only, and only while it is free; never the sling, the knife or the grenade place
//   9  the grenade's place on the right chest: turned with the body, clear of the knife and the shoulders
//  10  a grip at the weapon in hand (on the sling or not), and the items drawn ahead of their places (on the chest, not in it)
// Usage: bodyzonetest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <utility>

#include "../src/bodyzones.h"

namespace {

using bodyzones::Item;
using bodyzones::V3;

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

bool Close(float a, float b, float tolerance = 1e-4f) { return std::fabs(a - b) <= tolerance; }
float Gap(V3 a, V3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

bodyzones::Frame Base() {
    bodyzones::Frame f;
    f.headValid = f.handValid = true;
    return f;
}

// The gun hand at hand with its grip let go, pressed, let go: what the press drew.
Item DrawAt(bodyzones::Zones& z, bodyzones::Frame f, V3 hand) {
    f.gunHand = hand;
    f.gunGrip = false;
    z.Update(f);
    f.gunGrip = true;
    const Item drawn = z.Update(f).draw;
    f.gunGrip = false;
    z.Update(f);
    return drawn;
}

// The same with the off hand alone.
Item OffDrawAt(bodyzones::Zones& z, bodyzones::Frame f, V3 hand, bool busy) {
    f.handValid = false;
    f.offHandValid = true;
    f.offHand = hand;
    f.offBusy = busy;
    f.offGrip = false;
    z.Update(f);
    f.offGrip = true;
    const Item drawn = z.Update(f).draw;
    f.offGrip = false;
    z.Update(f);
    return drawn;
}

int Index(Item item) { return static_cast<int>(item) - static_cast<int>(Item::Primary); }

void Places() {
    printf("1  the places\n");
    bodyzones::Zones z;
    const bodyzones::Frame f = Base();
    Check(DrawAt(z, f, bodyzones::kSling) == Item::Primary, "at the sling (belly, right): the primary");
    Check(DrawAt(z, f, {0.12f, -0.47f, -0.15f}) == Item::Primary, "a little off the sling: the primary");
    Check(DrawAt(z, f, {0.24f, -0.72f, 0.02f}) == Item::Secondary, "the right hip: the secondary");
    Check(DrawAt(z, f, {-0.10f, -0.27f, -0.10f}) == Item::Knife, "high on the left chest: the knife");
    Check(DrawAt(z, f, {0.2f, 0.05f, 0.15f}) == Item::Gadget1, "over the right shoulder: gadget 1");
    Check(DrawAt(z, f, {-0.2f, 0.05f, 0.15f}) == Item::Gadget2, "over the left shoulder: gadget 2");
    Check(DrawAt(z, f, {0.20f, 0.33f, 0.15f}) == Item::Gadget1 && DrawAt(z, f, {0.45f, 0.05f, 0.30f}) == Item::Gadget1 &&
              DrawAt(z, f, {-0.48f, 0.05f, 0.15f}) == Item::Gadget2,
          "the shoulders are big: 28 cm above, far out and back still the gadgets");
    Check(DrawAt(z, f, {-0.22f, -0.72f, 0.02f}) == Item::None, "the left hip: nothing (the magazines' side)");
    // (#131: the larger sling reaches up toward the grenade's place at the right chest; the nearer of the two has the hand)
    Check(DrawAt(z, f, {0.10f, -0.65f, -0.12f}) == Item::Primary, "15 cm under the sling's centre: still the primary (20 cm now)");
    Check(DrawAt(z, f, {0.10f, -0.42f, -0.12f}) == Item::Primary, "between the sling and the grenade, nearer the sling: the primary");
    Check(DrawAt(z, f, {0.105f, -0.36f, -0.11f}) == Item::None, "between them, nearer the grenade's place: nothing drawn (the grenade's)");
    Check(DrawAt(z, f, bodyzones::kGrenade) == Item::None, "the grenade's place on the right chest: no holster (the off hand's pouch)");
    Check(DrawAt(z, f, {0.15f, -0.25f, -0.35f}) == Item::None, "the aiming position: nothing");
    Check(DrawAt(z, f, {0.08f, -0.12f, -0.12f}) == Item::None, "the gun hand at the cheek (aiming): nothing");
    Check(DrawAt(z, f, {0.0f, -0.08f, -0.08f}) == Item::None && DrawAt(z, f, {0.0f, 0.0f, -0.15f}) == Item::None,
          "at the mouth, in front of the face: nothing");
    Check(DrawAt(z, f, {0.05f, -0.40f, -0.45f}) == Item::None && DrawAt(z, f, {0.02f, -0.30f, -0.40f}) == Item::None,
          "where the hands hold a rifle at the low ready and shouldered: nothing");
    bodyzones::Frame support = f;
    support.handValid = false;
    support.offHandValid = true;
    support.offHand = {-0.05f, -0.30f, -0.50f};
    support.offGrip = false;
    z.Update(support);
    support.offGrip = true;
    const bodyzones::Result held = z.Update(support);
    Check(held.draw == Item::None && held.offZone == Item::None, "the support hand squeezing the handguard: nothing");
}

void SlingAndHip() {
    printf("2  the sling and the hip\n");
    bodyzones::Zones z;
    const bodyzones::Frame f = Base();
    const V3 hip = bodyzones::kHip, sling = bodyzones::kSling;
    Check(Close(Gap(hip, sling), 0.30f, 0.02f), "30 cm apart (%.3f m)", Gap(hip, sling));
    const V3 around[] = {{0.0f, 0.0f, 0.0f}, {0.08f, 0.0f, 0.0f}, {0.0f, -0.08f, 0.0f}, {0.0f, 0.0f, 0.08f}, {0.0f, 0.0f, -0.08f},
                         {-0.05f, 0.05f, 0.0f}, {0.0f, 0.08f, 0.0f}};
    bool pistol = true, rifle = true;
    for (const V3& d : around) {
        pistol &= DrawAt(z, f, {hip.x + d.x, hip.y + d.y, hip.z + d.z}) == Item::Secondary;
        rifle &= DrawAt(z, f, {sling.x - d.x, sling.y - d.y, sling.z - d.z}) == Item::Primary;
    }
    Check(pistol, "within 8 cm of the hip, every way: always the pistol");
    Check(rifle, "within 8 cm of the sling, every way: always the rifle");
}

void Grip() {
    printf("3  the grip\n");
    bodyzones::Zones z;
    bodyzones::Frame f = Base();
    f.gunHand = {0.15f, -0.25f, -0.35f};
    f.gunGrip = true;
    z.Update(f);
    f.gunHand = bodyzones::kSling;
    const bodyzones::Result carried = z.Update(f);
    Check(carried.draw == Item::None, "a grip held from the aim into the sling: no draw");
    Check(carried.zone == Item::Primary, "the zone is reported while the hand is there (claim the grip, a click)");
    f.gunGrip = false;
    z.Update(f);
    f.gunGrip = true;
    Check(z.Update(f).draw == Item::Primary, "let go and pressed again there: the primary");
    bodyzones::Frame blind = Base();
    blind.headValid = false;
    bodyzones::Zones b;
    Check(DrawAt(b, blind, bodyzones::kSling) == Item::None && !b.Update(blind).hasCentres, "no head tracking: no zones");
}

void Yaw() {
    printf("4  the body's yaw\n");
    bodyzones::Zones z;
    bodyzones::Frame f = Base();
    f.gunHand = {5.0f, 5.0f, 5.0f};
    z.Update(f);
    f.headYaw = 0.5f;
    const bodyzones::Result small = z.Update(f);
    Check(Close(z.BodyYaw(), 0.0f, 1e-5f), "the head turned 0.5 rad: the body stays (%.3f)", z.BodyYaw());
    Check(small.hasCentres && Close(small.centres[Index(Item::Secondary)].x, bodyzones::kHip.x) &&
              Close(small.centres[Index(Item::Secondary)].z, bodyzones::kHip.z),
          "  and the hip zone with it");
    f.headYaw = 1.0f;
    z.Update(f);
    Check(Close(z.BodyYaw(), 0.4f, 1e-4f), "the head turned 1.0 rad: the body follows to the slack (%.3f, 0.4)", z.BodyYaw());
    for (int i = 0; i <= 20; ++i) {
        f.headYaw = 1.0f + 0.5707963f * static_cast<float>(i) / 20.0f;
        z.Update(f);
    }
    Check(Close(z.BodyYaw(), 1.5707963f - 0.6f, 1e-4f), "turned on to 90 degrees: the body 0.6 rad behind (%.3f)", z.BodyYaw());
    const float b = z.BodyYaw();
    const V3 shoulder{0.2f * std::cos(b) + 0.15f * std::sin(b), 0.05f, -0.2f * std::sin(b) + 0.15f * std::cos(b)};
    Check(DrawAt(z, f, shoulder) == Item::Gadget1, "the zones turn with the body: gadget 1 right and back of it");
    const bodyzones::Result rings = z.Update(f);
    Check(rings.hasCentres && Close(rings.centres[Index(Item::Gadget1)].x, shoulder.x) && Close(rings.centres[Index(Item::Gadget1)].z, shoulder.z) &&
              Close(rings.radii[Index(Item::Gadget1)], 0.31f, 1e-6f) && Close(rings.radii[Index(Item::Primary)], 0.20f, 1e-6f),
          "the centres and radii reported are the zones' (gadget 1 31 cm, the sling 20 cm since #131)");
    f.headYaw = -3.0f;  // across the wrap: turned 3.0 rad right is 2.65 rad from 0.97 the short way round
    for (int i = 0; i < 3; ++i)
        z.Update(f);
    const float off = std::fabs(std::remainder(f.headYaw - z.BodyYaw(), 6.2831853f));
    Check(Close(off, 0.6f, 1e-3f), "a turn across +-pi: the body 0.6 rad from the head the short way (%.3f)", off);
}

// The eyes for a neck at neck, turned yaw, pitched pitch and rolled roll (degrees), with that rotation.
V3 EyesFor(V3 neck, float yawDeg, float pitchDeg, float rollDeg, bodyzones::Q4& q) {
    const float y = 0.5f * yawDeg * 0.017453293f, p = 0.5f * pitchDeg * 0.017453293f, r = 0.5f * rollDeg * 0.017453293f;
    const bodyzones::Q4 qy{0.0f, std::sin(y), 0.0f, std::cos(y)}, qp{std::sin(p), 0.0f, 0.0f, std::cos(p)}, qr{0.0f, 0.0f, std::sin(r), std::cos(r)};
    const auto mul = [](bodyzones::Q4 a, bodyzones::Q4 b) {
        return bodyzones::Q4{a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                             a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    };
    q = mul(mul(qy, qp), qr);
    const V3 v = bodyzones::Rotate(q, {0.0f, bodyzones::kEyeAboveNeck, -bodyzones::kEyeAheadOfNeck});
    return {neck.x + v.x, neck.y + v.y, neck.z + v.z};
}

void Neck() {
    printf("5  the neck\n");
    const V3 neck{0.3f, 1.5f, -0.2f};
    bodyzones::Q4 levelQ, downQ, sideQ;
    const V3 level = EyesFor(neck, 0.0f, 0.0f, 0.0f, levelQ), down = EyesFor(neck, 0.0f, -70.0f, 0.0f, downQ);
    Check(level.y - down.y > 0.09f, "looking down 70 degrees drops the eyes %.1f cm (the problem)", (level.y - down.y) * 100.0f);
    const V3 a = bodyzones::LevelHead(level, levelQ), b = bodyzones::LevelHead(down, downQ);
    Check(Close(a.x, level.x, 1e-3f) && Close(a.y, level.y, 1e-3f) && Close(a.z, level.z, 1e-3f), "level: the eyes themselves");
    Check(Close(b.x, level.x, 1e-3f) && Close(b.y, level.y, 1e-3f) && Close(b.z, level.z, 1e-3f), "looking down 70 degrees: where the eyes are when level");
    const V3 tilted = EyesFor(neck, 90.0f, -45.0f, 20.0f, sideQ);
    const V3 c = bodyzones::LevelHead(tilted, sideQ);
    Check(Close(c.y, level.y, 1e-3f) && Close(c.x, neck.x - bodyzones::kEyeAheadOfNeck, 1e-3f) && Close(c.z, neck.z, 1e-3f),
          "turned 90 degrees left, down and rolled: level, ahead of the neck to the left");
    // The hip zone from the levelled eyes: where it was with the head up.
    bodyzones::Zones up, looking;
    bodyzones::Frame f = Base();
    f.gunHand = {5.0f, 5.0f, 5.0f};
    f.head = a;
    const V3 hipUp = up.Update(f).centres[Index(Item::Secondary)];
    f.head = b;
    const V3 hipDown = looking.Update(f).centres[Index(Item::Secondary)];
    Check(Gap(hipUp, hipDown) < 1e-3f, "looking down 70 degrees at the hip: the hip zone where it was (%.1f mm)", Gap(hipUp, hipDown) * 1000.0f);
}

void Size() {
    printf("6  the body's size\n");
    const bodyzones::Size small = bodyzones::SizeFor({1.60f}), tall = bodyzones::SizeFor({1.95f});
    const V3 head{0.0f, 0.0f, 0.0f};
    for (const auto& [size, name] : {std::pair{small, "1.60 m"}, std::pair{tall, "1.95 m"}}) {
        const float s = size.scale;
        bodyzones::Zones z;
        bodyzones::Frame f = Base();
        f.size = size;
        f.gunHand = {5.0f, 5.0f, 5.0f};
        const bodyzones::Result r = z.Update(f);
        const V3 knife = r.centres[Index(Item::Knife)], hip = r.centres[Index(Item::Secondary)], sling = r.centres[Index(Item::Primary)];
        Check(Close(knife.y, s * -0.27f) && Close(knife.x, s * -0.10f) && Close(knife.z, s * -0.10f), "%s: the knife in proportion (%.3f m down)", name,
              -knife.y);
        Check(Close(hip.y, s * -0.75f) && Close(hip.x, s * 0.22f), "%s: the hip in proportion (%.3f m down)", name, -hip.y);
        Check(DrawAt(z, f, sling) == Item::Primary && DrawAt(z, f, hip) == Item::Secondary && DrawAt(z, f, knife) == Item::Knife,
              "%s: each place's own centre draws its item", name);
        const V3 grenade = bodyzones::BodyPoint(head, 0.0f, bodyzones::kGrenade, false, size);
        Check(Close(grenade.y, s * bodyzones::kGrenade.y) && Close(grenade.x, s * bodyzones::kGrenade.x), "%s: the grenade's place in proportion", name);
        Check(Close(r.radii[Index(Item::Gadget1)], 0.31f * s) && Close(r.radii[Index(Item::Primary)], 0.20f * s),
              "%s: the radii in proportion (gadget 1 %.3f m, the sling %.3f m)", name, r.radii[Index(Item::Gadget1)], r.radii[Index(Item::Primary)]);
        // The mouth, the cheek (aiming) and the face, as the reference body has them and in proportion to this one: never a gadget (BF4-VR's
        // fixed 31 cm took the mouth inside below 1.62 m: 0.307 m from gadget 1's centre at 1.60 m).
        const V3 faces[] = {{0.0f, -0.08f, -0.08f}, {0.08f, -0.12f, -0.12f}, {0.0f, 0.0f, -0.15f}};
        bool clear = true;
        float nearest = 1e9f;
        for (const V3& p : faces)
            for (const float k : {1.0f, s}) {
                const V3 at{p.x * k, p.y * k, p.z * k};
                clear &= DrawAt(z, f, at) == Item::None;
                nearest = std::fmin(nearest, std::fmin(Gap(at, r.centres[Index(Item::Gadget1)]) - r.radii[Index(Item::Gadget1)],
                                                       Gap(at, r.centres[Index(Item::Gadget2)]) - r.radii[Index(Item::Gadget2)]));
            }
        Check(clear && nearest > 0.0f, "%s: the mouth, the cheek and the face draw no gadget (the nearest %.1f cm outside a shoulder's zone)", name,
              nearest * 100.0f);
    }
    bodyzones::Zones z;
    bodyzones::Frame f = Base();
    f.size = small;
    Check(DrawAt(z, f, {0.22f, -0.75f - 0.20f, 0.0f}) == Item::None, "1.60 m: 20 cm under the reference body's hip is below this player's: nothing");
    const bodyzones::Size custom = bodyzones::SizeFor({0.0f, 0.15f, 0.85f});
    bodyzones::Zones c;
    f.size = custom;
    f.gunHand = {5.0f, 5.0f, 5.0f};
    const bodyzones::Result moved = c.Update(f);
    Check(Close(moved.centres[Index(Item::Secondary)].y, -0.85f), "hips set to 0.85 m below the eyes: the hip zone there");
    Check(Close(moved.centres[Index(Item::Knife)].z, 1.5f * -0.10f) && Close(moved.centres[Index(Item::Knife)].y, -0.27f),
          "a chest set to 0.15 m: the knife 50 %% further forward, as high");
    Check(Close(moved.centres[Index(Item::Gadget1)].y, 0.05f) && Close(moved.centres[Index(Item::Gadget1)].z, 0.15f), "  the shoulders as they were");
    const bodyzones::Size wild = bodyzones::SizeFor({3.0f, 9.0f, -1.0f});
    Check(Close(wild.scale, 1.0f) && Close(wild.chestDepth, bodyzones::kReferenceChestDepth) && Close(wild.hipDrop, bodyzones::kReferenceHipDrop),
          "a height or a measure out of reason: the reference body");
}

void LeftHanded() {
    printf("7  left-handed\n");
    bodyzones::Zones z;
    bodyzones::Frame f = Base();
    f.leftHanded = true;
    const V3 s = bodyzones::kSling;
    Check(DrawAt(z, f, {-s.x, s.y, s.z}) == Item::Primary, "the sling on the left");
    Check(DrawAt(z, f, {-0.22f, -0.75f, 0.0f}) == Item::Secondary, "the pistol on the left hip");
    Check(DrawAt(z, f, {0.10f, -0.27f, -0.10f}) == Item::Knife, "the knife on the right chest");
    Check(DrawAt(z, f, {-0.2f, 0.05f, 0.15f}) == Item::Gadget1 && DrawAt(z, f, {0.2f, 0.05f, 0.15f}) == Item::Gadget2,
          "gadget 1 over the left shoulder, gadget 2 over the right");
    Check(DrawAt(z, f, s) == Item::None, "the right-hander's sling: nothing");
    const V3 g = bodyzones::BodyPoint({}, 0.0f, bodyzones::kGrenade, true);
    Check(Close(g.x, -bodyzones::kGrenade.x), "the grenades on the left chest");
}

void OffHand() {
    printf("8  the off hand\n");
    bodyzones::Zones z;
    const bodyzones::Frame f = Base();
    Check(OffDrawAt(z, f, {-0.2f, 0.05f, 0.15f}, false) == Item::Gadget2, "over its own shoulder: gadget 2");
    Check(OffDrawAt(z, f, {0.2f, 0.05f, 0.15f}, false) == Item::Gadget1, "across to the gun-side shoulder: gadget 1");
    Check(OffDrawAt(z, f, {-0.2f, 0.05f, 0.15f}, true) == Item::None, "busy (the handguard, a magazine, a grenade): nothing");
    Check(OffDrawAt(z, f, bodyzones::kSling, false) == Item::None, "the sling is the gun hand's");
    Check(OffDrawAt(z, f, {-0.10f, -0.27f, -0.10f}, false) == Item::None, "the knife is the gun hand's (a cross draw)");
    const V3 g = bodyzones::kGrenade;
    Check(OffDrawAt(z, f, g, false) == Item::None && OffDrawAt(z, f, {g.x, g.y + 0.06f, g.z}, false) == Item::None,
          "at the grenade's place (and 6 cm above it): no gadget");
}

void Grenade() {
    printf("9  the grenade's place\n");
    const V3 head{0.1f, 1.6f, -0.2f};
    const V3 g = bodyzones::kGrenade;
    Check(g.x > 0.05f && g.y < -0.2f && g.y > -0.35f && g.z < 0.0f, "high on the right chest, in front (%.2f %.2f %.2f)", g.x, g.y, g.z);
    const V3 p = bodyzones::BodyPoint(head, 1.5707963f, g, false);
    Check(Close(p.x, head.x + g.z, 1e-5f) && Close(p.z, head.z - g.x, 1e-5f) && Close(p.y, head.y + g.y, 1e-5f), "the body turned left 90 degrees: turned with it");
    Check(Gap(g, {-0.10f, -0.27f, -0.10f}) > 0.11f + 0.08f, "clear of the knife's zone by more than a hand (%.2f m apart)", Gap(g, {-0.10f, -0.27f, -0.10f}));
    Check(Gap(g, {0.2f, 0.05f, 0.15f}) > 0.31f, "outside the gun-side shoulder's zone (%.2f m from its centre)", Gap(g, {0.2f, 0.05f, 0.15f}));
}

void HandAndModels() {
    printf("10 the weapon in hand, the items on the chest\n");
    Check(bodyzones::DrawFor(false, false) == bodyzones::Draw::Switch && bodyzones::DrawFor(false, true) == bodyzones::Draw::Switch,
          "another weapon: the game switches to it");
    Check(bodyzones::DrawFor(true, true) == bodyzones::Draw::TakeIntoHand, "the weapon in hand hanging on the sling: into the hand");
    Check(bodyzones::DrawFor(true, false) == bodyzones::Draw::Nothing, "the weapon already in the hand: nothing");
    const V3 point{0.1f, -0.3f, -0.1f};
    const V3 ahead = bodyzones::SlotModelPoint(point, 0.0f, 0.08f);
    Check(Close(ahead.x, 0.1f) && Close(ahead.y, -0.3f) && Close(ahead.z, -0.18f), "facing -z: drawn 8 cm ahead");
    const V3 left = bodyzones::SlotModelPoint(point, 1.5707963f, 0.08f);
    Check(Close(left.x, 0.02f) && Close(left.z, -0.1f), "turned left 90 degrees: ahead is -x");
    const V3 same = bodyzones::SlotModelPoint(point, 0.7f, 0.0f);
    Check(Close(same.x, point.x) && Close(same.y, point.y) && Close(same.z, point.z), "0 ahead: the place itself");
}

}  // namespace

int main() {
    Places();
    SlingAndHip();
    Grip();
    Yaw();
    Neck();
    Size();
    LeftHanded();
    OffHand();
    Grenade();
    HandAndModels();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
