#include "charges.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>

#include "ammo.h"
#include "camera.h"
#include "chargeposes.h"
#include "chargerows.h"
#include "chargerules.h"
#include "emptyhands.h"
#include "grenadedraw.h"
#include "grenades.h"
#include "ground.h"
#include "input.h"
#include "log.h"
#include "skin.h"
#include "slotkeys.h"
#include "sounds.h"
#include "togetherpolicy.h"
#include "tutorial_run.h"
#include "whackdown.h"
#include "whackrun.h"

// Claymores and C4 by hand in the game (charges.h). The rules are chargerules.h's; here the game: the slot with the charge, its count, the surface under it
// by the game's own cast (ground::Sweep), its own shot started at that place (its FiringFunctionData written for that one placing and put back, as
// grenades.cpp does for the M67: through ReadProcessMemory and WriteProcessMemory, and only while the place still holds what was last written), its Fire or
// its key pressed, and what's drawn meanwhile.

namespace {

using charge::Event;
using charge::Item;
using charge::Why;
namespace gd = grenade::data;

const char* const kHand[2] = {"left", "right"};
constexpr uint32_t kWorldFlags = 0xB5;  // ground.h's rays' own: the terrain, the buildings, crates, cars; never a soldier
constexpr ULONGLONG kAnswerMs = 250;    // a cast's answer counts this long
constexpr ULONGLONG kLostMs = 400;      // one not back by then is given up
constexpr float kViewMost = charge::kPlaceMost + 1.5f;  // s the hands stay on the gun through a placing by the charge's key, at most

// The charge a row of emptyhands.h's kGear is (by its blueprint's name), kNoItem another thing's (the mortar's) or none.
Item GearItem(int gear) { return gear >= 0 && gear < emptyhands::kGearCount ? charge::ItemOf(emptyhands::kGear[gear].blueprint) : charge::kNoItem; }

bool Read(uintptr_t at, void* out, size_t n) {
    SIZE_T got = 0;
    return at > 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(at), out, n, &got) && got == n;
}
bool Write(uintptr_t at, const void* in, size_t n) {
    SIZE_T put = 0;
    return at > 0x10000 && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(at), in, n, &put) && put == n;
}
uintptr_t ReadPointer(uintptr_t at) {
    uint32_t v = 0;
    return Read(at, &v, sizeof(v)) ? v : 0;
}

// ---- The words (weapon.txt's reader; taken at the next frame) ----
std::mutex g_wordMutex;
charge::Words g_reading, g_words;
std::string g_testReading, g_testAsked;
std::atomic<bool> g_any{charge::Words{}.Any()};
std::atomic<uint32_t> g_onBits{(charge::kClaymoreOnByDefault ? 1u : 0u) | (charge::kC4OnByDefault ? 2u : 0u)};  // bit i: the item's word on
charge::Words g_now;  // this frame's words

// ---- The game's charges ----
struct Slot {
    int slot = -1;
    int count = -1;
    uintptr_t firing = 0;  // its FiringFunctionData, its vtable checked; 0 not found
};
Slot g_slot[charge::kItems];
void FindCharges(const charge::Words& w) {
    for (Slot& s : g_slot)
        s = Slot{};
    for (int k = 0; k < slotkeys::kSlots; ++k) {
        if (!ammo::SlotCarried(k))
            continue;
        const Item item = charge::ItemOf(ammo::NameInSlot(k));
        if (item == charge::kNoItem || !w.on[item] || g_slot[item].slot >= 0)
            continue;
        Slot& s = g_slot[item];
        s.slot = k;
        const uintptr_t state = ammo::SlotFiringRead(k);
        int loaded = -1, spare = -1;
        if (state && Read(state + gd::kCountLoaded, &loaded, 4) && Read(state + gd::kCountSpare, &spare, 4) && loaded >= 0 && loaded < 100)
            s.count = loaded + (spare > 0 && spare < 100 ? spare : 0);
        const uintptr_t data = state ? ReadPointer(state + gd::kStateData) : 0;
        const uintptr_t firing = data ? ReadPointer(data + gd::kPrimaryFire) : 0;
        if (firing && ReadPointer(firing) == gd::kFiringVtable)
            s.firing = firing;
    }
}

// ---- The placing's data, written for one placing and put back ----
struct Written {
    bool on = false;
    uintptr_t firing = 0;
    uint8_t before[gd::kFiringBytes] = {};
    float start[3] = {}, speed[3] = {};
    int rewrites = 0;
    bool fromHand = false;  // ... its two camera bytes too (whackdown.h: with them on the game starts it at the eye)
};
Written g_written;
bool StillOurs(const Written& w) {
    float start[3], speed[3];
    return w.firing && ReadPointer(w.firing) == gd::kFiringVtable && Read(w.firing + gd::kStart, start, 12) && Read(w.firing + gd::kSpeed, speed, 12) &&
           std::memcmp(start, w.start, 12) == 0 && std::memcmp(speed, w.speed, 12) == 0;
}
// force: a write of ours just failed, the place read a moment ago as the charge's: its vtable alone looked at.
void PutBack(bool force = false) {
    Written& w = g_written;
    if (!w.on)
        return;
    w.on = false;
    if (force ? ReadPointer(w.firing) != gd::kFiringVtable : !StillOurs(w)) {
        Log("Charge: the game's data not put back: it isn't as the placing left it (a new life or a level's load freed it): nothing written");
        return;
    }
    bool ok = true;
    for (const auto& field : {std::pair<uint32_t, size_t>{gd::kStart, 12}, {gd::kDirection, 12}, {gd::kSpeed, 12}, {gd::kSpawnDelay, 4}, {gd::kHoldDelay, 4}})
        ok = Write(w.firing + field.first, w.before + field.first, field.second) && ok;
    if (w.fromHand)
        ok = Write(w.firing + gd::kToCamera, w.before + gd::kToCamera, 1) && Write(w.firing + gd::kVisualAtBone, w.before + gd::kVisualAtBone, 1) && ok;
    Log("Charge: the game's data put back%s (written again %d times while the head moved)", ok ? "" : ": a write failed", w.rewrites);
}

// ---- The frame's state (the render thread's, the atomics any's) ----
charge::State g_state;
charge::Placer g_placer;
charge::Clack g_clack;
charge::FireGate g_gate;
bool g_haveWorld = false;
float g_roomToArms[12] = {};
int g_origin[3] = {};
std::atomic<int> g_holding{-1};
std::atomic<bool> g_tap{false}, g_alt{false}, g_owned{false}, g_watching{false};
std::atomic<bool> g_viewHold{false};  // a gun was up as the charge's key was pressed: the hands stay on it till it's drawn again (ViewHands)
ULONGLONG g_viewAt = 0;
std::atomic<bool> g_lastGone{false};  // the last one just put down with no gun up: the hands empty and the player's own till his gun is drawn (LastGone)
ULONGLONG g_lastGoneAt = 0;
constexpr ULONGLONG kLastGoneMost = 1500;  // ms (0.43 s in the owner's log)
int g_viewSlot = -1;                  // the charge's slot meanwhile, kept from the hands and the holsters
float g_lever = 0.0f;                 // the clacker's, 0-1 pressed
int g_emptyGear = -1;     // emptyhands' gear while empty hands are on for it ...
ULONGLONG g_emptyAt = 0;  // ... as last told
float g_share[2] = {};
int g_gripThing = 0;  // chargeposes.h Thing: whose fingers
Item g_placingItem = charge::kClaymore;
bool g_placingDrawn = false;
float g_placedPoint[3] = {}, g_placedNormal[3] = {}, g_placedFront[3] = {};
int g_putId = 0;                      // whackrun's, of the placing under way (0: the first way's)
whackdown::Detector g_whack;          // the charge in the hand against what's under it
struct HeldWas {                      // ... and where that hand had it the frame before (the room)
    int side = -1;
    float glove[12] = {}, velocity[3] = {};
} g_was;
ULONGLONG g_handsAt = 0;
const char* g_cantWhy = "";           // why the game can't be asked for one now (charge::Why::kCant)
// The one in the hand kept out of what it's pushed at, in the picture alone (whackdown.h KeepOut): the wall it's at, how far it's moved (the world).
struct KeptOut {
    bool now = false;                 // told this frame, HoldOut's to take
    whackdown::Plane wall;
    ULONGLONG wallAt = 0;             // its last answer taken, and when there was one
    float way[3] = {};                // the way the hand last went, a unit
    float out[3] = {}, ease[3] = {};  // the move; what's left of one whose wall has ended
} g_kept;

std::mutex g_drawMutex;
charges::Drawn g_drawn;

// The game's own right hand on its claymore, as drawn (NoteGameHold; under g_drawMutex).
struct GameHold {
    bool have = false;
    float hold[12] = {};
    float right[handpose::kRightBones][12] = {};
};
GameHold g_gameHold[charge::kItems];

bool Placing() { return g_placer.phase != charge::Placer::Phase::kIdle; }
bool EmptyWithCharge() { return GearItem(g_emptyGear) != charge::kNoItem && GetTickCount64() - g_emptyAt < 200; }

// ---- The surfaces: the game's casts from the charge, and from the eye to it ----
enum Ray { kDown, kBack, kEye, kWall, kRays };  // straight down; out of the C4's back; the eye's line to the charge's middle; the wall the claymore is held off
struct Cast {
    uint32_t serial = 0;
    ULONGLONG askedAt = 0, answeredAt = 0;
    float length = 0.0f, reach = 0.0f;  // of the cast asked: how long, how far the charge itself reaches along it
    bool hit = false;                   // the last answer
    float gap = 0.0f, along = 0.0f, point[3] = {}, normal[3] = {};
    int physics = -1, what = 0;
};
Cast g_cast[kRays];
void AskCast(Ray ray, const float* from, const float* along, float length, float reach) {
    Cast& c = g_cast[ray];
    if (c.serial)
        return;
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = from[i] + along[i] * length;
    if (!grenade::detail::Finite3(from) || !grenade::detail::Finite3(to))
        return;
    c.serial = ground::Sweep(from, to, kWorldFlags);
    c.askedAt = GetTickCount64();
    c.length = length, c.reach = reach;
}
void TakeCasts() {
    const ULONGLONG now = GetTickCount64();
    for (Cast& c : g_cast) {
        if (!c.serial)
            continue;
        ground::SweepHit h;
        const int back = ground::SweepBack(c.serial, h);
        if (back == 0 && now - c.askedAt < kLostMs)
            continue;
        c.serial = 0;
        if (back != 1)
            continue;
        c.answeredAt = now;
        c.hit = h.hit;
        c.along = h.hit ? h.along : 1.0f;
        c.gap = h.along * c.length - c.reach;
        std::memcpy(c.point, h.point, 12), std::memcpy(c.normal, h.normal, 12);
        c.physics = h.physics, c.what = h.what;
    }
}
bool Fresh(const Cast& c) { return c.answeredAt && GetTickCount64() - c.answeredAt <= kAnswerMs; }
void ForgetCasts() {
    for (Cast& c : g_cast)
        c.answeredAt = 0;
}
// The nearest of what they answered; point: where. whack: the claymore's second ray goes the hand's own way (the whack's alone: TouchNow).
charge::Surface SurfaceNow(float point[3], bool whack) {
    charge::Surface s;
    const Cast* best = nullptr;
    for (const Ray r : {kDown, kBack})
        if (Fresh(g_cast[r]) && !(whack && r == kBack)) {
            s.known = true;
            if (g_cast[r].hit && (!best || g_cast[r].gap < best->gap))
                best = &g_cast[r];
        }
    if (best) {
        s.hit = true, s.gap = best->gap;
        std::memcpy(s.normal, best->normal, 12), std::memcpy(point, best->point, 12);
    }
    s.blocked = Fresh(g_cast[kEye]) && g_cast[kEye].hit && g_cast[kEye].along < 0.95f;
    return s;
}

int SkinNow() { return skin::DimaArmsLately() ? chargerows::kDima : chargerows::kMarines; }
// The charge's (kNoItem: the clacker's) place on that hand's palm: the game's own (chargeposes.h), the claymore's fitted one, or the game's as drawn now.
void HoldOf(int side, Item item, float out[12]) {
    if (side == 1 && item != charge::kNoItem && g_now.hold == charge::Hold::kLive) {
        std::lock_guard lock(g_drawMutex);
        if (g_gameHold[item].have) {
            std::memcpy(out, g_gameHold[item].hold, 48);
            return;
        }
    }
    const int thing = item == charge::kNoItem ? chargeposes::kClacker : static_cast<int>(item);
    std::memcpy(out, item == charge::kClaymore && g_now.hold == charge::Hold::kFit ? chargerows::kHold[side] : chargeposes::kOn[thing][side][SkinNow()], 48);
}
// The charge in that hand in the world now.
bool BodyWorld(const charges::HandIn& h, int side, Item item, float out[12]) {
    if (!g_haveWorld)
        return false;
    float hold[12], room[12];
    HoldOf(side, item, hold);
    grenadedraw::Compose(h.glove, hold, room);
    grenadedraw::Compose(g_roomToArms, room, out);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += static_cast<float>(g_origin[i]);
    return grenadedraw::Finite(out, 12);
}

// The gun to go back to after the charge's key: the one up as it was pressed.
int GunSlot() {
    const int raw = ammo::GameSlotRaw();
    return raw == 0 || raw == 1 || raw == 5 ? raw : -1;
}

// The claymore's new way (whackdown.h): never with a C4 carried too (no level has one).
bool WhackWay() { return whackrun::Now().on && g_slot[charge::kC4].slot < 0; }
// How far the claymore in the hand is moved in the picture so that it's in nothing (the floor or table under it, a wall it was pushed at), and the next look
// for its wall: square on from where it's drawn once there is one, else the way the hand goes. body: where the hand has it.
void KeepFromThings(const float body[12], const float velocity[3]) {
    KeptOut& k = g_kept;
    const charge::Kind& kind = charge::kKind[charge::kClaymore];
    const ULONGLONG now = GetTickCount64();
    const bool had = k.wall.have;
    const auto take = [&](const Cast& c) {
        k.wall.have = true, k.wallAt = now;
        std::memcpy(k.wall.point, c.point, 12), std::memcpy(k.wall.normal, c.normal, 12);
    };
    if (const Cast& c = g_cast[kWall]; Fresh(c) && c.answeredAt > k.wallAt) {
        if (c.hit && c.normal[1] < 0.95f)
            take(c);
        else if (had && c.reach == 0.0f)  // (asked square on: it has ended there)
            k.wall.have = false;
        k.wallAt = std::max(k.wallAt, c.answeredAt);
    }
    whackdown::Plane planes[3];
    for (int i = 0; i < 2; ++i) {
        const Cast& c = g_cast[i == 0 ? kDown : kBack];
        planes[i].have = Fresh(c) && c.hit;
        std::memcpy(planes[i].point, c.point, 12), std::memcpy(planes[i].normal, c.normal, 12);
    }
    if (!k.wall.have && planes[1].have && planes[1].normal[1] < 0.95f && whackdown::GapTo(kind, body, planes[1]) < 0.05f)
        take(g_cast[kBack]);
    if (k.wall.have && (whackdown::GapTo(kind, body, k.wall) > whackdown::kWallNear || now - k.wallAt > 500))
        k.wall.have = false;
    planes[2] = k.wall;
    float out[3];
    whackdown::KeepOut(kind, body, planes, 3, k.out, out);
    for (int i = 0; i < 3; ++i) {
        if (had && !k.wall.have)
            k.ease[i] = k.out[i] - out[i];
        k.ease[i] = std::fabs(k.ease[i]) > 0.001f ? k.ease[i] * 0.75f : 0.0f;
        k.out[i] = out[i] + k.ease[i];
    }
    k.now = true;
    const float speed = grenade::detail::Length(velocity);
    if (speed > 0.02f)
        for (int i = 0; i < 3; ++i)
            k.way[i] = velocity[i] / speed;
    float from[3];
    charge::Middle(kind, body, from);
    for (int i = 0; i < 3; ++i)
        from[i] += out[i];
    if (k.wall.have) {
        const float in[3] = {-k.wall.normal[0], -k.wall.normal[1], -k.wall.normal[2]};
        AskCast(kWall, from, in, whackdown::kWallAgain, 0.0f);
    } else if (grenade::detail::Length(k.way) > 0.5f) {
        const float reach = charge::ReachAlong(kind, body, k.way);
        AskCast(kWall, from, k.way, reach + whackdown::kWallAhead, reach);
    }
}

// The charge held against what the casts found, this frame; front: the way it faces.
whackdown::Touch TouchNow(const charges::HandsIn& in, float body[12], whackdown::Plane planes[2]) {
    const int side = g_state.side;
    const charges::HandIn& h = in.hand[side];
    charges::HandIn before = h;
    float was[12], middle[3], middleWas[3];
    const bool same = g_was.side == side;
    if (same)
        std::memcpy(before.glove, g_was.glove, 48);
    else
        g_whack = whackdown::Detector{}, g_was = HeldWas{};
    if (!h.tracked || !BodyWorld(h, side, g_state.item, body) || !BodyWorld(before, side, g_state.item, was)) {
        g_was.side = -1;
        return {};
    }
    g_was.side = side;
    std::memcpy(g_was.glove, h.glove, 48);
    if (!same || !(in.dt > 0.0f))
        return {};
    const charge::Kind& kind = charge::kKind[g_state.item];
    charge::Middle(kind, body, middle), charge::Middle(kind, was, middleWas);
    for (int i = 0; i < 3; ++i)
        g_was.velocity[i] += 0.5f * ((middle[i] - middleWas[i]) / in.dt - g_was.velocity[i]);
    for (int r = 0; r < 2; ++r) {
        const Cast& c = g_cast[r == 0 ? kDown : kBack];
        planes[r].known = Fresh(c), planes[r].have = planes[r].known && c.hit;
        std::memcpy(planes[r].point, c.point, 12), std::memcpy(planes[r].normal, c.normal, 12);
    }
    return whackdown::Step(g_whack, kind, body, was, in.dt, planes);
}

bool Aim(float eye[3], float& yaw, float& pitch) { return skin::GameShotEye(eye) && camera::GameWeaponAngles(yaw, pitch); }

// The charge's own key about to be pressed with a gun up: the hands stay on the gun (skin.cpp and hands.cpp by grenades::ThrowViewHands and BridgeSwitch, as
// through a grenade's throw by hand), and the game's switch is kept from them and the holsters, till the gun is back.
void HoldView(int slot) {
    if (GunSlot() < 0)
        return;
    g_viewHold = true, g_viewAt = GetTickCount64(), g_viewSlot = slot;
    ammo::HideGameSlot(slot, 300);  // (again each frame meanwhile: OnFrame)
}

// Why the game can't be asked for one now, null: it can.
const char* BusyWhy(Item item) {
    const bool up = ammo::GameSlotRaw() == g_slot[item].slot;
    const char* busy = grenades::ThrowUnderway() ? "the game's own grenade throw is under way" : input::M320ShotUnderway() ? "the grenade launcher's shot is under way" : input::GameReloadSince() < 2500 ? "the game's own reload is under way" : nullptr;
    if (!up && (ammo::SlotCarried(2) || ammo::SlotCarried(3)))
        busy = "its key would raise the gadget in slot 2 or 3 too";
    return busy;
}
// Why its shot can't be started at a place now, null: it can. (Asked before anything is shown of one put down: never a copy the game's own isn't to stand at.)
const char* SteerWhy(Item item) {
    const Slot& s = g_slot[item];
    float eye[3], yaw = 0.0f, pitch = 0.0f;
    uint8_t data[gd::kFiringBytes];
    if (s.slot < 0 || s.count <= 0)
        return "none carried";
    if (!Aim(eye, yaw, pitch))
        return "the game's eye or aim not known";
    if (!s.firing || !Read(s.firing, data, sizeof(data)))
        return "its data not found";
    if (!g_written.on && !charge::ShotSane(reinterpret_cast<const float*>(data + gd::kStart), reinterpret_cast<const float*>(data + gd::kDirection),
                                           reinterpret_cast<const float*>(data + gd::kSpeed)))
        return "its data isn't as a charge's";
    return nullptr;
}
// The claymore's shot from the hand (whackdown.h); the C4's stays the first way's.
bool FromHand(Item item) { return whackrun::Now().on && item == charge::kClaymore; }
// The game's shot for the place, from its eye and aim now.
charge::Launch LaunchNow(Item item, const float eye[3], float yaw, float pitch) {
    return FromHand(item) ? whackdown::Shot(whackrun::Now(), item, g_placedPoint, g_placedNormal, g_placedFront, eye, yaw, pitch)
                              : charge::MakeLaunch(g_placedPoint, g_placedNormal, eye, yaw, pitch);
}

// The placing begun: the game's shot started at that place (steered), else its own way (said); one put down already (put) never its own way: false.
// front, put: whackdown.h's (null, 0: the first way's).
bool BeginPlacing(int side, Item item, const float* point, const float* normal, const float* front = nullptr, int put = 0) {
    const Slot& s = g_slot[item];
    const char* name = charge::kKind[item].name;
    const bool up = ammo::GameSlotRaw() == s.slot;
    if (s.slot < 0 || s.count <= 0) {
        Log("Charge: %s not placed: none carried", name);
        return false;
    }
    if (const char* busy = BusyWhy(item)) {
        Log("Charge: %s not placed: %s", name, busy);
        return false;
    }
    float eye[3] = {}, yaw = 0.0f, pitch = 0.0f;
    const bool aimed = Aim(eye, yaw, pitch);
    std::memcpy(g_placedPoint, point, 12), std::memcpy(g_placedNormal, normal, 12);
    const float ahead[3] = {-std::sin(yaw), 0.0f, std::cos(yaw)};
    std::memcpy(g_placedFront, front ? front : ahead, 12);
    g_putId = put;
    const charge::Launch l = aimed ? LaunchNow(item, eye, yaw, pitch) : charge::Launch{};
    Written& w = g_written;
    w = Written{};
    const char* why = !aimed ? "the game's eye or aim not known" : !l.ok ? l.why : nullptr;
    float keep = 0.6f;
    if (!why) {
        if (!s.firing || !Read(s.firing, w.before, sizeof(w.before)))
            why = "its data not found";
        else if (!charge::ShotSane(reinterpret_cast<const float*>(w.before + gd::kStart), reinterpret_cast<const float*>(w.before + gd::kDirection),
                                   reinterpret_cast<const float*>(w.before + gd::kSpeed)))
            why = "its data isn't as a charge's";
    }
    if (!why) {
        const float zero = 0.0f;
        const uint8_t off = 0;
        w.fromHand = FromHand(item);
        w.firing = s.firing;
        w.on = true;
        std::memcpy(w.start, l.start, 12), std::memcpy(w.speed, l.speed, 12);
        if (Write(w.firing + gd::kStart, l.start, 12) && Write(w.firing + gd::kSpeed, l.speed, 12) && Write(w.firing + gd::kDirection, l.direction, 12) &&
            Write(w.firing + gd::kSpawnDelay, &zero, 4) && Write(w.firing + gd::kHoldDelay, &zero, 4) &&
            (!w.fromHand || (Write(w.firing + gd::kToCamera, &off, 1) && Write(w.firing + gd::kVisualAtBone, &off, 1)))) {
            keep = 0.15f;
        } else {
            why = "a write failed";
            PutBack(true);
        }
    }
    if (put && why) {
        Log("Charge: %s not placed: the game's shot can't be started at the hand: %s", name, why);
        g_putId = 0;
        return false;
    }
    charge::Begin(g_placer, s.count, up, GunSlot(), keep);
    g_placingItem = item;
    g_placingDrawn = !why;
    if (put)
        whackrun::Asked(put);
    if (!up)
        HoldView(s.slot);
    if (why)
        Log("Charge: %s from the %s hand: the game's own placing asked, not steered to the hand: %s", name, kHand[side], why);
    else
        Log("Charge: %s from the %s hand put at (%.2f %.2f %.2f), %.2f m from the game's eye, the surface's normal (%.2f %.2f %.2f): the game's own placing "
            "asked by %s (%d carried)",
            name, kHand[side], point[0], point[1], point[2], l.metres, normal[0], normal[1], normal[2], up ? "its Fire" : "its key (3)", s.count);
    return true;
}

// The next of those put down whose time it is, asked of the game once the one before it is through.
void StartNext() {
    const whackdown::Put* p = Placing() || g_clack.on ? nullptr : whackrun::Due();
    if (!p)
        return;
    const whackdown::Put next = *p;
    const char* busy = BusyWhy(charge::kClaymore);
    if (!busy)
        busy = SteerWhy(charge::kClaymore);
    if (busy && next.t < next.falls + whackdown::kAskMost)
        return;
    if (busy || !BeginPlacing(next.side, charge::kClaymore, next.point, next.normal, next.front, next.id)) {
        whackrun::Drop(next.id);
        charge::NotPlaced(g_state, charge::kClaymore);
        Log("Charge: the claymore %d not placed after all%s%s: the mod's copy gone, the claymore still carried", next.id, busy ? ": " : "", busy ? busy : "");
    }
}
// The claymore put down by the hand: there at once (whacked, or by the trigger), or falling from the hand (let go of higher up). False: refused.
bool PutDown(int side, const float body[12], const float point[3], const charge::Surface& s, const Cast& on, bool contact, bool pulled, float speed) {
    float front[3], eye[3], yaw = 0.0f, pitch = 0.0f;
    if (!whackdown::Heading(body, front)) {
        Aim(eye, yaw, pitch);
        front[0] = -std::sin(yaw), front[1] = 0.0f, front[2] = std::cos(yaw);
    }
    const float gap = contact || pulled ? 0.0f : s.gap;
    const int id = whackrun::Add(side, point, s.normal, front, body, gap, on.physics, on.what, contact ? speed : 0.5f);
    if (!id)
        return false;
    if (contact)
        Log("Charge: the claymore %d whacked down by the %s hand at %.1f m/s, %.0f mm from the surface: stands there at once", id, kHand[side], speed, s.gap * 1000.0f);
    else if (gap > whackdown::kFallsFrom)
        Log("Charge: the claymore %d let go of by the %s hand %.0f cm over the surface: falls %.2f s and stands", id, kHand[side], gap * 100.0f, whackdown::FallTime(gap));
    else
        Log("Charge: the claymore %d put down by the %s hand's %s: stands there at once", id, kHand[side], pulled ? "trigger" : "let-go");
    return true;
}

void SayEvent(const charge::Result& r, const charge::Surface& s) {
    const char* name = r.item == charge::kNoItem ? "the charge" : charge::kKind[r.item].name;
    const int side = r.side == 1 ? 1 : 0;
    switch (r.event) {
    case Event::kTaken:
        Log("Charge: %s taken from the right chest with the %s hand (%d carried)", name, kHand[side], g_slot[r.item].count);
        sounds::Play("take");
        input::Buzz(side, 0.5f, 0.04f);
        break;
    case Event::kGiven:
        Log("Charge: %s in the %s hand (the game has it up; %d carried): its trigger, or letting go of its grip against the ground, puts it down", name,
            kHand[side], g_slot[r.item].count);
        break;
    case Event::kRefused:
        if (s.hit)
            Log("Charge: %s not put down by the %s hand: %s (%.0f cm from it, its normal's y %.2f)", name, kHand[side], r.why == Why::kCant ? g_cantWhy : charge::WhyWords(r.why),
                s.gap * 100.0f, s.normal[1]);
        else
            Log("Charge: %s not put down by the %s hand: %s", name, kHand[side], charge::WhyWords(r.why));
        input::Buzz(side, 0.2f, 0.02f);
        break;
    case Event::kPutBack:
        Log("Charge: %s back in the right chest from the %s hand, nothing placed: %s", name, kHand[side], charge::WhyWords(r.why));
        if (r.why != Why::kNoneLeft && r.why != Why::kScene)
            sounds::Play("stow");
        break;
    case Event::kClacker:
        Log("Charge: the clacker in the %s hand (%d of the C4 out there): its trigger presses the lever", kHand[side], g_state.out[charge::kC4]);
        input::Buzz(side, 0.3f, 0.03f);
        break;
    case Event::kClackerBack:
        Log("Charge: the clacker back in the right chest from the %s hand", kHand[side]);
        break;
    default: break;
    }
}

void Latch() {
    charges::Drawn d;
    const int side = g_state.side;
    if (side >= 0 && g_state.item != charge::kNoItem) {
        d.any = true, d.item = g_state.item, d.hand = side;
        HoldOf(side, g_state.item, d.hold);
    } else if (side >= 0 && g_state.clacker) {
        d.any = d.clacker = true, d.item = charge::kC4, d.hand = side;
        HoldOf(side, charge::kNoItem, d.hold);
        for (int p = 0; p < chargeposes::kParts; ++p)
            charge::PartWay(chargeposes::kPart[0][p], chargeposes::kPart[1][p], g_lever, d.part[p]);
    }
    float yaw = 0.0f, pitch = 0.0f, eye[3];
    if (Placing() && !g_putId && g_placingDrawn && Aim(eye, yaw, pitch) && charge::Standing(g_placingItem, g_placedPoint, g_placedNormal, yaw, d.world[0])) {
        d.any = true, d.placed = 1;
        d.item = g_placingItem;
        for (int i = 0; i < 3; ++i)
            d.origin[0][i] = static_cast<int>(std::floor(d.world[0][i * 4 + 3])), d.world[0][i * 4 + 3] -= static_cast<float>(d.origin[0][i]);
    } else if (!d.any || d.item == charge::kClaymore) {
        d.placed = whackrun::Copies(d.world, d.origin);
        if (d.placed)
            d.any = true, d.item = charge::kClaymore;
    }
    std::lock_guard lock(g_drawMutex);
    g_drawn = d;
}

// weapon.txt "chargetest <words>" (a film with nobody in the headset, the stand-in on): "take <left|right> [c4]" the charge into that hand and held
// whatever the controllers say; "place" its trigger; "back" let go of in the air. Each once a read with its line in it.
void RunTest(const std::string& words, charge::Frame& f) {
    if (!input::StandInOn()) {
        Log("Charge: \"chargetest %s\" refused: only with the stand-in on (weapon.txt \"standin 1\")", words.c_str());
        return;
    }
    if (_strnicmp(words.c_str(), "take", 4) == 0) {
        const int side = words.find("left") != std::string::npos ? 0 : 1;
        const Item item = words.find("c4") != std::string::npos ? charge::kC4 : charge::kClaymore;
        if (f.count[item] <= 0 || f.placing) {
            Log("Charge: \"chargetest %s\": %s", words.c_str(),
                f.placing ? "the last one is still being placed" : "none carried, its word off or its hold not fitted");
            return;
        }
        charge::Empty(g_state);
        g_state.side = side, g_state.item = item, g_state.test = true;
        Log("Charge: a test's: %s held in the %s hand", charge::kKind[item].name, kHand[side]);
    } else if (_strnicmp(words.c_str(), "place", 5) == 0 && g_state.side >= 0) {
        charge::Hand& h = f.hand[g_state.side];
        h.read = true, h.trigger = 1.0f;
        g_state.pullArmed[g_state.side] = true;
        g_state.test = true;
    } else if (_strnicmp(words.c_str(), "back", 4) == 0 && g_state.side >= 0) {
        Log("Charge: a test's: back in the right chest");
        charge::Empty(g_state);
        g_state.offered = f.gameHas;
    } else {
        Log("Charge: \"chargetest %s\" not understood, or nothing held: chargetest take <left|right> [c4] | place | back", words.c_str());
    }
}

}  // namespace

namespace charges {

void Hands(const HandsIn& in, HandsOut& out) {
    out = HandsOut{};
    g_handsAt = GetTickCount64();
    if (!g_now.Any() && g_state.side < 0) {
        g_share[0] = g_share[1] = 0.0f;
        return;
    }
    g_haveWorld = in.world;
    if (in.world) {
        std::memcpy(g_roomToArms, in.roomToArms, sizeof(g_roomToArms));
        std::memcpy(g_origin, in.origin, sizeof(g_origin));
    }
    charge::Frame f;
    f.dt = in.dt;
    f.awake = in.awake || EmptyWithCharge();
    f.frozen = in.frozen;
    for (int k = 0; k < 2; ++k) {
        const HandIn& h = in.hand[k];
        charge::Hand& d = f.hand[k];
        d.tracked = h.tracked, d.read = h.read, d.own = h.own, d.empty = h.empty;
        for (int i = 0; i < 3; ++i)
            d.at[i] = h.grip[i * 4 + 3];
        d.squeeze = h.squeeze, d.trigger = h.trigger;
    }
    f.body = in.body, f.yaw = in.yaw;
    std::memcpy(f.neck, in.neck, sizeof(f.neck));
    for (int i = 0; i < charge::kItems; ++i)
        f.count[i] = chargerows::kFitted[i] ? g_slot[i].count : -1;
    f.whack = WhackWay();
    if (f.whack && f.count[charge::kClaymore] > 0)
        f.count[charge::kClaymore] = std::max(f.count[charge::kClaymore] - whackrun::Pending(), 0);  // (those down already that the game still counts)
    if (EmptyWithCharge())
        f.gameHas = GearItem(g_emptyGear);
    f.placing = (Placing() && (!f.whack || g_placer.byKey)) || g_clack.on || g_viewHold;
    TakeCasts();
    float point[3] = {}, whackBody[12] = {};
    f.surface = SurfaceNow(point, f.whack);
    const Cast* on = &g_cast[kDown];
    whackdown::Touch touch;
    const bool whacks = f.whack && g_state.side >= 0 && g_state.item == charge::kClaymore;
    if (f.whack && g_state.side < 0 && whackrun::Any())
        for (int k = 0; k < 2; ++k) {
            float body[12];
            f.clear[k] = !in.hand[k].tracked || !BodyWorld(in.hand[k], k, charge::kClaymore, body) || whackrun::ClearFor(body);
        }
    if (whacks) {
        const char* why = Placing() || whackrun::Pending() > 0 ? nullptr : BusyWhy(charge::kClaymore);  // (busy with the one before it: it waits its turn)
        g_cantWhy = why ? why : SteerWhy(charge::kClaymore);
        f.cant = g_cantWhy != nullptr;
    }
    if (whacks) {
        whackdown::Plane planes[2];
        touch = TouchNow(in, whackBody, planes);
        if (touch.met && touch.steep) {
            Log("Charge: the claymore in the %s hand met something too steep for it at %.1f m/s (its normal's y %.2f): it stays in the hand", kHand[g_state.side], touch.speed, planes[touch.plane].normal[1]);
            input::Buzz(g_state.side, 0.2f, 0.02f);
        } else if (touch.met) {
            f.contact = true;
            f.surface.known = f.surface.hit = true, f.surface.gap = touch.gap;
            std::memcpy(f.surface.normal, planes[touch.plane].normal, 12), std::memcpy(point, planes[touch.plane].point, 12);
            on = touch.plane == 0 ? &g_cast[kDown] : &g_cast[kBack];
        }
    } else {
        g_was.side = -1;
    }
    std::string test;
    {
        std::lock_guard lock(g_wordMutex);
        test.swap(g_testAsked);
    }
    if (!test.empty())
        RunTest(test, f);
    const int heldBefore = g_state.side;
    const charge::Result r = charge::Update(g_now, f, g_state);
    tutorialrun::NoteCharges(f.count[charge::kClaymore], f.count[charge::kC4], g_state.side >= 0 ? static_cast<int>(g_state.item) : -1, g_state.side >= 0);
    for (int k = 0; k < 2; ++k)
        out.busy[k] = r.busy[k], out.atChest[k] = r.atChest[k];
    g_lever = g_state.clacker ? r.lever : 0.0f;
    SayEvent(r, f.surface);
    if (r.event == Event::kPlace) {
        input::Buzz(r.side, 0.7f, 0.06f);
        const bool put = whacks && (g_was.side == r.side || BodyWorld(in.hand[r.side], r.side, r.item, whackBody));
        if (put ? !PutDown(r.side, whackBody, point, f.surface, *on, f.contact, f.hand[r.side].trigger > charge::kPull, touch.speed)
                : Placing() || !BeginPlacing(r.side, r.item, point, f.surface.normal)) {
            charge::NotPlaced(g_state, r.item);
            sounds::Play("stow");
        }
    } else if (r.event == Event::kClack) {
        const Slot& s = g_slot[charge::kC4];
        if (r.why != Why::kNone || s.slot < 0) {
            Log("Charge: the clacker squeezed in the %s hand: %s", kHand[r.side], charge::WhyWords(Why::kNothingOut));
        } else {
            g_clack = charge::Clack{};
            g_clack.on = true;
            g_clack.byKey = ammo::GameSlotRaw() != s.slot;
            g_clack.backSlot = GunSlot();
            if (g_clack.byKey)
                HoldView(s.slot);
            Log("Charge: the clacker squeezed in the %s hand: the C4's other fire asked of the game", kHand[r.side]);
            input::Buzz(r.side, 0.7f, 0.06f);
        }
    }
    g_holding = g_state.side;
    if (!(whacks && whackrun::Now().solid && g_state.side == heldBefore && g_was.side == g_state.side))
        g_kept = KeptOut{};
    // The next casts, for the charge held.
    if (g_state.side >= 0 && g_state.item != charge::kNoItem) {
        if (g_state.side != heldBefore)
            ForgetCasts();
        const HandIn& h = in.hand[g_state.side];
        float body[12], middle[3];
        if ((h.tracked || g_state.test) && BodyWorld(h, g_state.side, g_state.item, body)) {
            const charge::Kind& kind = charge::kKind[g_state.item];
            charge::Middle(kind, body, middle);
            if (whacks && whackrun::Now().solid && g_was.side == g_state.side) {
                KeepFromThings(body, g_was.velocity);
                for (int i = 0; i < 3; ++i)  // (all of them from where it's drawn: from inside a wall or a table none answers)
                    middle[i] += g_kept.out[i];
            }
            const float down[3] = {0.0f, -1.0f, 0.0f};
            const float reach = charge::ReachAlong(kind, body, down);
            float from[3] = {middle[0], middle[1], middle[2]};
            if (whacks && g_was.side == g_state.side) {  // (asked where the hand will be as the answer's used)
                const float* v = g_was.velocity;
                const float level[3] = {v[0], 0.0f, v[2]}, speed = grenade::detail::Length(v);
                float lead[3];
                whackdown::Lead(level, in.dt, lead);
                from[0] += lead[0], from[2] += lead[2];
                if (speed > whackdown::kWhackSpeed) {
                    const float way[3] = {v[0] / speed, v[1] / speed, v[2] / speed};
                    const float reach2 = charge::ReachAlong(kind, body, way);
                    AskCast(kBack, middle, way, reach2 + 0.4f, reach2);
                }
            }
            AskCast(kDown, from, down, reach + kind.drop + 0.1f, reach);
            if (g_state.item == charge::kC4) {
                const float back[3] = {body[2], body[6], body[10]};  // (its mesh's +z: chargerules.h Standing)
                const float reach2 = charge::ReachAlong(kind, body, back);
                AskCast(kBack, middle, back, reach2 + kind.drop + 0.1f, reach2);
            }
            float eye[3], to[3];
            if (skin::GameShotEye(eye)) {
                for (int i = 0; i < 3; ++i)
                    to[i] = middle[i] - eye[i];
                const float length = grenade::detail::Length(to);
                if (length > 0.05f && length < 5.0f) {
                    for (float& v : to)
                        v /= length;
                    AskCast(kEye, eye, to, length, 0.0f);
                }
            }
        }
    }
    for (int k = 0; k < 2; ++k)
        g_share[k] = charge::EaseShare(g_share[k], g_state.side == k, false);
    StartNext();
    Latch();
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kChargesByHand))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    {
        std::lock_guard lock(g_wordMutex);
        g_now = g_words;
    }
    if (g_lastGone) {
        const int gunAgo = skin::GunDrawnFramesAgo();
        g_lastGone = !(gunAgo >= 0 && gunAgo <= 2) && GetTickCount64() - g_lastGoneAt < kLastGoneMost;
    }
    if (!g_now.Any() && !Placing() && !g_clack.on && g_state.side < 0 && !g_viewHold && !whackrun::Any()) {
        whackrun::Frame(0.0f, 0, -1);  // (its words taken)
        g_owned = g_tap = g_alt = g_watching = false;
        for (float& share : g_share)  // (the word gone off with one in the hand: nothing eases it any more)
            share = charge::EaseShare(share, false, true);
        return;
    }
    static LARGE_INTEGER s_frequency{}, s_last{};
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    const float dt = s_last.QuadPart ? std::fmin(static_cast<float>(now.QuadPart - s_last.QuadPart) / static_cast<float>(s_frequency.QuadPart), 0.1f) : 0.0f;
    s_last = now;
    charge::Words find = g_now;
    if (Placing())
        find.on[g_placingItem] = true;  // (its word gone off meanwhile: seen through all the same)
    if (whackrun::Any())
        find.on[charge::kClaymore] = true;
    FindCharges(find);
    {
        const Slot& s = g_slot[charge::kClaymore];
        whackrun::Frame(dt, s.firing && whackrun::Any() ? static_cast<uint32_t>(ReadPointer(s.firing + gd::kProjectile)) : 0, s.slot >= 0 ? s.count : -1);
    }
    if (g_state.side >= 0 && GetTickCount64() - g_handsAt > 500) {
        charge::Empty(g_state);  // (no hands' frame for half a second: a menu, a load)
        g_holding = -1;
        Latch();
    }
    const int raw = ammo::GameSlotRaw();
    bool up = false;
    for (int i = 0; i < charge::kItems; ++i)
        up = up || (g_slot[i].slot >= 0 && g_slot[i].slot == raw && chargerows::kFitted[i]);
    g_watching = up;
    g_tap = false;
    // The placing under way.
    if (Placing()) {
        const Slot& s = g_slot[g_placingItem];
        charge::PlacerIn in;
        in.dt = dt, in.slot = raw, in.itemSlot = s.slot;
        in.count = s.slot >= 0 ? s.count : g_placer.countAtStart == 1 && raw >= 0 ? 0 : -1;  // (its last one placed, the game may take the slot away)
        // Its start kept at the place while the head moves, from the key or the Fire till its count goes down: it's out then.
        float eye[3], yaw = 0.0f, pitch = 0.0f;
        if (g_written.on && g_placer.phase != charge::Placer::Phase::kKeep && Aim(eye, yaw, pitch)) {
            const charge::Launch l = LaunchNow(g_placingItem, eye, yaw, pitch);
            if (l.ok && StillOurs(g_written) && Write(g_written.firing + gd::kStart, l.start, 12) && Write(g_written.firing + gd::kSpeed, l.speed, 12) &&
                Write(g_written.firing + gd::kDirection, l.direction, 12)) {
                std::memcpy(g_written.start, l.start, 12), std::memcpy(g_written.speed, l.speed, 12);
                ++g_written.rewrites;
            }
        }
        const charge::PlacerOut o = charge::Step(g_placer, in);
        g_tap = o.fire;
        if (o.selectItem && !input::ChargeKey(s.slot))
            g_placer.t = charge::kPlaceMost;  // (not pressed: given up at the next frame)
        if (o.placedNow)
            whackrun::Out(g_putId);
        if (o.placedNow && g_putId && in.count == 0 && !g_placer.byKey)
            g_lastGone = true, g_lastGoneAt = GetTickCount64();
        if (o.placedNow)
            Log("Charge: %s placed by the game %.2f s after it was asked (%d left)%s", charge::kKind[g_placingItem].name, g_placer.t, in.count,
                g_placer.raised ? "; its key had only raised it, its Fire placed it" : g_placer.byKey ? "; its key alone placed it" : "");
        if (o.selectBack && input::ChargeKey(g_placer.backSlot))
            Log("Charge: the gun's key after it (slot %d)", g_placer.backSlot);
        if (o.over)
            PutBack();
        if (o.failed) {
            charge::NotPlaced(g_state, g_placingItem);
            whackrun::Drop(g_putId);
            Log("Charge: %s not placed: the game placed none of it in %.0f s: back in the right chest", charge::kKind[g_placingItem].name,
                static_cast<double>(charge::kPlaceMost));
        }
        Latch();
    }
    static bool s_copies = false;
    if (const bool any = whackrun::Any(); any || s_copies) {
        s_copies = any;
        StartNext();
        Latch();
    }
    g_alt = false;
    if (g_clack.on) {
        const int slot = g_slot[charge::kC4].slot;
        const charge::ClackOut o = charge::Step(g_clack, dt, slot >= 0 && raw == slot);
        g_alt = o.alt;
        if (o.selectItem)
            input::ChargeKey(slot);
        if (o.selectBack)
            input::ChargeKey(g_clack.backSlot);
    }
    // The hands on the gun till it's drawn again (HoldView).
    if (g_viewHold) {
        const int gunAgo = skin::GunDrawnFramesAgo();
        const float since = static_cast<float>(GetTickCount64() - g_viewAt) * 0.001f;
        g_viewHold = grenade::ViewHeld(true, Placing() || g_clack.on, gunAgo >= 0 && gunAgo <= 2, since, kViewMost);
        if (g_viewHold)
            ammo::HideGameSlot(g_viewSlot, 300);
        else
            Log("Charge: the gun %s %.2f s after the charge's key", gunAgo >= 0 && gunAgo <= 2 ? "drawn again" : "not back", static_cast<double>(since));
    }
    // (The Fire is the placing's alone while the charge is the game's weapon in the player's hands, its key's switch back to the gun included.)
    g_owned = Placing() || g_clack.on || (up && (EmptyWithCharge() || g_viewHold));
}

bool HoldOut(const float fromHead[12], float lift[3][3], bool have) {
    if (!have)
        std::memset(lift, 0, 3 * sizeof(lift[0]));
    if (!g_haveWorld || !fromHead || GetTickCount64() - g_handsAt > 100)
        return false;
    const float* a = g_roomToArms;
    // (The head in the world: its place the point the room's way into it takes to 0, its look its -z.)
    if (whackrun::Any()) {
        float room[3], roomLook[3], eye[3], look[3];
        for (int i = 0; i < 3; ++i)
            room[i] = -(fromHead[i] * fromHead[3] + fromHead[4 + i] * fromHead[7] + fromHead[8 + i] * fromHead[11]), roomLook[i] = -fromHead[8 + i];
        for (int i = 0; i < 3; ++i) {
            eye[i] = a[i * 4] * room[0] + a[i * 4 + 1] * room[1] + a[i * 4 + 2] * room[2] + a[i * 4 + 3] + static_cast<float>(g_origin[i]);
            look[i] = a[i * 4] * roomLook[0] + a[i * 4 + 1] * roomLook[1] + a[i * 4 + 2] * roomLook[2];
        }
        if (grenade::detail::Finite3(eye) && grenade::detail::Finite3(look))
            whackrun::NoteLook(eye, look);
    }
    KeptOut& k = g_kept;
    const float length = grenade::detail::Length(k.out);
    if (!k.now || g_state.side < 0 || !(length > 1e-5f))
        return false;
    k.now = false;
    float room[3], head[3], along = 0.0f;
    for (int i = 0; i < 3; ++i)
        room[i] = a[i] * k.out[0] + a[4 + i] * k.out[1] + a[8 + i] * k.out[2];
    for (int i = 0; i < 3; ++i)
        head[i] = fromHead[i * 4] * room[0] + fromHead[i * 4 + 1] * room[1] + fromHead[i * 4 + 2] * room[2];
    float* to = lift[1 + g_state.side];
    for (int i = 0; i < 3; ++i)
        along += to[i] * head[i] / length;
    // (The hand itself is held off by the solid world: what that moves it this way already counts.)
    const float more = std::fmin(std::fmax(length - along, 0.0f), length) / length;
    if (!(more > 0.0f) || !grenade::detail::Finite3(head))
        return false;
    for (int i = 0; i < 3; ++i)
        to[i] += head[i] * more;
    return true;
}

bool Any() { return g_any.load(std::memory_order_relaxed); }
bool Holding(int hand) { return hand >= 0 && g_holding.load(std::memory_order_relaxed) == hand; }
bool GearOff(int gear) {
    const Item item = GearItem(gear);
    return item != charge::kNoItem && (!(g_onBits.load(std::memory_order_relaxed) & (1u << item)) || !chargerows::kFitted[item]);
}
void NoteEmptyHands(int gear) {
    g_emptyGear = gear;
    g_emptyAt = GetTickCount64();
}

bool FireNow(bool down) {
    return charge::FireNow(g_gate, g_owned.load(std::memory_order_relaxed), g_tap.load(std::memory_order_relaxed), down);
}
bool Tap() { return g_tap.load(std::memory_order_relaxed); }
bool AltTap() { return g_alt.load(std::memory_order_relaxed); }

void DrawNow(Drawn& out) {
    std::lock_guard lock(g_drawMutex);
    out = g_drawn;
}
float GripShare(int side) { return side == 0 || side == 1 ? g_share[side] : 0.0f; }
bool GripTable(int side, bool lever, float (*table)[12], float& share) {
    share = GripShare(side) * (lever ? g_lever : 1.0f);
    if (share <= 0.001f)
        return false;
    if (g_state.side == side)
        g_gripThing = g_state.clacker ? chargeposes::kClacker : static_cast<int>(g_state.item);  // (kept for the few frames it eases off after)
    if (g_gripThing == chargeposes::kClaymore && g_now.hold == charge::Hold::kFit)
        handpose::PoseJoints(chargerows::kFingers[side][SkinNow()], 1.0f, table, 1.0f);
    else
        std::memcpy(table, lever ? chargeposes::kClackerIn[side][SkinNow()] : chargeposes::kFingers[g_gripThing][side][SkinNow()], sizeof(chargeposes::kClackerIn[0][0]));
    return true;
}
bool GameFingers(float (*right)[12]) {
    if (g_now.hold != charge::Hold::kLive || g_state.side != 1 || g_state.item == charge::kNoItem)
        return false;
    std::lock_guard lock(g_drawMutex);
    const GameHold& g = g_gameHold[g_state.item];
    if (!g.have)
        return false;
    std::memcpy(right, g.right, sizeof(g.right));
    return true;
}
bool LastGone() { return g_lastGone.load(std::memory_order_relaxed); }
bool ViewHands() { return g_viewHold.load(std::memory_order_relaxed); }
unsigned ViewMs() { return static_cast<unsigned>(kViewMost * 1000.0f); }
bool WatchingHold() { return g_watching.load(std::memory_order_relaxed); }
void NoteGameHold(int item, const float* palm, const float (*hand)[12], const float* body) {
    if (item < 0 || item >= charge::kItems)
        return;
    GameHold g;
    float back[12];
    if (!grenadedraw::Invert(palm, back))
        return;
    grenadedraw::Compose(back, body, g.hold);
    for (int b = 0; b < handpose::kRightBones; ++b)
        grenadedraw::Compose(back, hand[b], g.right[b]);
    if (!grenadedraw::Finite(g.hold, 12) || !grenadedraw::Finite(&g.right[0][0], 12 * handpose::kRightBones))
        return;
    g.have = true;
    static ULONGLONG s_saidAt = 0;
    const ULONGLONG now = GetTickCount64();
    {
        std::lock_guard lock(g_drawMutex);
        g_gameHold[item] = g;
        if (s_saidAt && now - s_saidAt < 10000)
            return;
        s_saidAt = now;
    }
    const float* h = g.hold;
    Log("Charge hold: the game's own right hand has %s on its palm at {%.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff}",
        charge::kKind[item].name, h[0], h[1], h[2], h[3], h[4], h[5], h[6], h[7], h[8], h[9], h[10], h[11]);
}

bool ReadWord(const char* line) {
    if (charge::ReadLine(line, g_reading) || whackrun::ReadWord(line))
        return true;
    const char* rest = charge::RestOf(line, "chargetest");
    if (!rest)
        return false;
    g_testReading = rest;
    if (const size_t end = g_testReading.find_first_of("\r\n"); end != std::string::npos)
        g_testReading.resize(end);
    return true;
}
void BeginWords() {
    g_reading = charge::Words{};
    whackrun::BeginWords();
    g_testReading.clear();
}
void EndWords() {
    whackrun::EndWords();
    std::lock_guard lock(g_wordMutex);
    const bool changed = g_reading.on[0] != g_words.on[0] || g_reading.on[1] != g_words.on[1] || g_reading.hold != g_words.hold;
    g_words = g_reading;
    g_testAsked = g_testReading;
    g_any = g_words.Any();
    g_onBits = (g_words.on[0] ? 1u : 0u) | (g_words.on[1] ? 2u : 0u);
    if (changed)
        Log("Charge: weapon.txt: heldclaymore %d, heldc4 %d, chargehold %s%s", g_words.on[0] ? 1 : 0, g_words.on[1] ? 1 : 0,
            g_words.hold == charge::Hold::kGame ? "game" : g_words.hold == charge::Hold::kLive ? "live" : "fit",
            g_words.on[1] ? " (C4 only with a kit that has it: none of the campaign's does)" : "");
}

}  // namespace charges
