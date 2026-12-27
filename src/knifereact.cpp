#include "knifereact.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "ammo.h"
#include "camera.h"
#include "gamebuild.h"
#include "god.h"
#include "ground.h"
#include "knifebones.h"
#include "knifehit.h"
#include "knifestrike.h"
#include "log.h"
#include "poseread.h"
#include "weaponwords.h"

namespace {

// ---- The words ----
struct Words {
    bool all = false;         // "knifeswing 1"
    int body = -1, wall = -1, fast = -1, bones = -1;  // -1 no line: as `all`
    float push = -1.0f;
    bool early = false;       // "knifepush 1 early"
    float impulse = -1.0f;    // "knifeimpulse N" (-1 no line: knifehit.h kImpulseSwing with `all`, else the game's own)
    bool meleeKey = false;    // "knifetakedown 1"
    bool operator==(const Words&) const = default;
};
Words g_reading, g_words;  // (the one being read, and the last read whole; the frame's thread reads weapon.txt too: skin.cpp's OnFrame)
bool g_said = false;

bool Body() { return g_words.body >= 0 ? g_words.body != 0 : g_words.all; }
bool Wall() { return g_words.wall >= 0 ? g_words.wall != 0 : g_words.all; }
bool Fast() { return g_words.fast >= 0 ? g_words.fast != 0 : g_words.all; }
bool Bones() { return g_words.bones >= 0 ? g_words.bones != 0 : g_words.all; }
float PushScale() { return g_words.push >= 0.0f ? g_words.push : g_words.all ? 1.0f : 0.0f; }
float Impulse() { return g_words.impulse >= 0.0f ? g_words.impulse : g_words.all ? knifehit::kImpulseSwing : 1.0f; }
bool Any() { return Body() || Wall() || Fast() || PushScale() > 0.0f || Impulse() != 1.0f || g_words.meleeKey; }

// ---- The game's memory ----
constexpr gamebuild::Rva kServerEntities = 0x1EB8EE4;     // (god.cpp's and bodies.cpp's)
constexpr gamebuild::Rva kServerSoldierType = 0x1CE1268;
constexpr gamebuild::Rva kClientGameContext = 0x1F80B58;  // (god.cpp's: the client's players, for the men as they're drawn)
constexpr int kServerSlots = 256;
constexpr float kNear = 4.0f;  // m: the soldiers looked at, from the game's eye
constexpr int kMostNear = 12;

const auto g_read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };

bool WriteFloats(uint32_t at, const float* v, int n) {
    __try {
        for (int i = 0; i < n; ++i)
            reinterpret_cast<volatile float*>(static_cast<uintptr_t>(at))[i] = v[i];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
uint32_t Base() {
    static const uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    return base;
}
uint32_t SoldierVtable() { return Base() + static_cast<uint32_t>(kServerSoldierType); }
uint32_t PhysicsVtable() { return Base() + static_cast<uint32_t>(poseread::kPhysicsVtable); }

// Whether the game's code is as read (once, the build known by then).
const knifehit::Proof& Proven() {
    static knifehit::Proof s_proof;
    static bool s_done = false;
    if (!s_done && gamebuild::Known()) {
        s_done = true;
        s_proof = knifehit::Prove(g_read, SoldierVtable(), PhysicsVtable());
        Log("Knife hit: the game's own code for where a soldier is %s, his side %s, his physics' push %s", s_proof.place ? "as read" : "NOT as read (the "
            "blade against the bodies and the push off)", s_proof.team ? "as read" : "NOT as read (a push waits for the game's hit)",
            s_proof.push ? "as read" : "NOT as read (no push)");
    }
    return s_proof;
}

// The player's own soldier's side and how far feet are under a soldier's physics' place, by his own eye. False: he isn't known now.
knifehit::Feet g_feet;
int g_ownTeam = -1;
uint32_t g_ownSoldier = 0, g_ownPhysics = 0;
bool ReadOwn(const float* eye, uint64_t now) {
    g_ownSoldier = static_cast<uint32_t>(god::PlayerServerSoldier());
    knifehit::Man m;
    if (!g_ownSoldier || !knifehit::ReadSoldier(g_read, g_ownSoldier, SoldierVtable(), PhysicsVtable(), Proven().team, m)) {
        g_ownSoldier = g_ownPhysics = 0;
        g_ownTeam = -1;
        return false;
    }
    g_ownPhysics = m.physics;
    g_ownTeam = m.team;
    const bool was = g_feet.decided;
    knifehit::FeetLook(g_feet, now, eye[1] - m.at[1], m.pose, m.settled);
    if (g_feet.decided && !was)
        Log("Knife hit: a soldier's place is his %s (your eye %.2f m over your own, %s)", g_feet.share > 0.0f ? "middle" : "feet",
            static_cast<double>(eye[1] - m.at[1]), poseread::PoseName(m.pose));
    return true;
}

struct Near {
    knifehit::Man man[kMostNear];
    int count = 0;
};
// The living soldiers near the eye, never the player's own.
void ReadNear(const float* eye, uint64_t now, Near& out) {
    out.count = 0;
    if (!Proven().place || !ReadOwn(eye, now))
        return;
    uint32_t slots[kServerSlots] = {};
    if (!camera::SafeRead(Base() + static_cast<uint32_t>(kServerEntities), slots, sizeof(slots)))
        return;
    for (const uint32_t entity : slots) {
        knifehit::Man m;
        if (!entity || entity == g_ownSoldier || out.count == kMostNear ||
            !knifehit::ReadSoldier(g_read, entity, SoldierVtable(), PhysicsVtable(), Proven().team, m) || !m.live || m.health <= 0.0f || m.physics == g_ownPhysics)
            continue;
        const float d[3] = {m.at[0] - eye[0], m.at[1] - eye[1], m.at[2] - eye[2]};
        if (knifehit::Length(d) < kNear)
            out.man[out.count++] = m;
    }
}

// The vtable of the soldiers' bones' capsules (knifebones.h): 0 not found yet, or its code isn't as read (never looked for again).
uint32_t g_boneVtable = 0;
bool g_bonesOff = false;
uint32_t BoneVtable(uint32_t entity) {
    if (g_boneVtable || g_bonesOff)
        return g_boneVtable;
    uint32_t v = 0;
    if (!knifebones::Component(g_read, entity, 0, &v))
        return 0;
    if (knifebones::Prove(g_read, v))
        g_boneVtable = v;
    else
        g_bonesOff = true;
    Log("Knife hit: the soldiers' own bones (the capsules the game's server tests shots against) %s",
        g_boneVtable ? "found: the blade is tried against those" : "NOT as read: the blade is tried against one capsule a man");
    return g_boneVtable;
}
// The same man as the game draws him (knifebones.h Drawn), and the vtable of his bones' capsules there: 0 none now, or their code isn't as read.
uint32_t g_drawnVtable = 0;
bool g_drawnOff = false;
uint32_t DrawnVtable(const knifehit::Man& m, knifehit::Man& drawn) {
    uint32_t context = 0;
    if (g_drawnOff || !camera::SafeRead(Base() + static_cast<uint32_t>(kClientGameContext), &context, sizeof(context)) ||
        !knifebones::Drawn(g_read, m, context, Base() + static_cast<uint32_t>(poseread::kSoldierVtable), PhysicsVtable(), drawn))
        return 0;
    if (!g_drawnVtable) {
        uint32_t v = 0;
        if (!knifebones::Component(g_read, drawn.entity, 0, &v, knifebones::kDrawnType))
            return 0;
        g_drawnVtable = knifebones::Prove(g_read, v, true) ? v : 0;
        g_drawnOff = !g_drawnVtable;
        Log("Knife hit: the soldiers' bones as the game draws them %s", g_drawnVtable ? "found: the blade is tried against those first" :
            "NOT as read: the blade is tried against the server's, or a body posed by his stance");
    }
    return g_drawnVtable;
}
// A man's bones, as he's drawn, else the server's.
bool BonesOf(const knifehit::Man& m, knifebones::Parts& bones) {
    if (!Bones())
        return false;
    knifehit::Man drawn;
    const uint32_t v = DrawnVtable(m, drawn);
    return knifebones::Read(g_read, drawn, v, bones, true) || knifebones::Read(g_read, m, BoneVtable(m.entity), bones);
}
// The blade's sweep against a man: his bones, or the one capsule. parts: how many bones it was tried against (0: the one).
bool MeetsMan(const float* guardWas, const float* tipWas, const knifestrike::In& in, const knifehit::Man& m, const knifehit::Body& body, float* point, float* along,
              int* parts) {
    knifebones::Parts bones;
    *parts = BonesOf(m, bones) ? bones.count : 0;
    return *parts ? knifebones::Meets(guardWas, tipWas, in.guard, in.tip, bones, point, along)
                  : knifehit::Meets(guardWas, tipWas, in.guard, in.tip, body, point, along);
}

// ---- A soldier met, waiting for the cast that says no wall is between ----
struct Contact {
    uint32_t serial = 0;      // the cast's (0: none here)
    uint64_t at = 0;          // when it was asked
    bool noCast = false;      // it couldn't be cast: the game's own hit has the last word on walls
    float point[3] = {}, from[3] = {};
    uint32_t entity = 0;      // the server's soldier, or the client's physics when no server's was near it
    knifehit::Body body;
    bool hasBody = false;
    bool own = false;         // met by the body's own test (else the game's cast)
    int parts = 0;            // ... against this many bones of his (0: one capsule)
    uint32_t swing = 0;       // the swing it was met in
    bool again = false;       // a wall was before him in this swing already: a wall met meanwhile isn't kept waiting for his answer
    bool clear = false;       // the cast came back with nothing between: he's moved at once (else only once the game's hit took health of him)
};
constexpr int kContacts = 8;
constexpr uint64_t kHoldMs = 150;  // a wall met is struck this much later at most, a soldier's answer awaited
Contact g_contacts[kContacts];
int g_contactNext = 0;
uint32_t g_ownSerial = 0xF0000000u;  // (for a contact with no cast: never one of ground.cpp's, which count from 1)
Contact g_met;                       // the last soldier's contact answered (AimPoint, Struck)
uint32_t g_blade = 0;                 // the body's own test's contact asked last (its serial), and when: the next only once it's answered
uint64_t g_bladeAt = 0;
knifehit::Refused g_refused;         // the men a wall was before in this swing

Contact* Waiting(uint32_t serial) {
    for (Contact& c : g_contacts)
        if (c.serial && c.serial == serial)
            return &c;
    return nullptr;
}

// The blade of the frame before, for its sweep, and its middle's way over the last frames (the swing's, in the world).
struct Swept {
    bool have = false;
    uint64_t at = 0;
    float guard[3] = {}, tip[3] = {};
    float way[3] = {};
} g_was;

// The struck soldier's push, and what's said of it.
knifehit::Push g_push;
float g_pushAt[3] = {};
bool g_pushAtKnown = false;
float g_pushSpeed = 0.0f;
uint32_t g_givenSteps = 0;

// Two of the knife's own numbers changed for a strike, and given back: its shot's time, and its shot's impulse on what it hits.
struct Lent {
    uint32_t at = 0;  // (0: the game's own is there)
    float was = 0.0f, now = 0.0f;
    uint64_t till = 0;
};
Lent g_delay, g_impulse;
void Back(Lent& l) {
    if (!l.at)
        return;
    float now = 0.0f;
    if (camera::SafeRead(l.at, &now, sizeof(now)) && now == l.now)
        WriteFloats(l.at, &l.was, 1);
    l.at = 0;
}
void Lend(Lent& l, uint32_t at, float was, float now, uint64_t till) {
    if (WriteFloats(at, &now, 1))
        l.at = at, l.was = was, l.now = now, l.till = till;
}
// The knife's own primary fire's data, with the knife or the machete in the hand (0: not read).
uint32_t KnifeFire(int& slot, const char*& name) {
    slot = ammo::GameSlotRaw();
    name = slot >= 0 ? ammo::NameInSlot(slot) : "";
    const bool knife = std::strstr(name, "Knife") || std::strstr(name, "knife") || std::strstr(name, "Machete") || std::strstr(name, "machete");
    const uint32_t firing = knife ? static_cast<uint32_t>(ammo::SlotFiringRead(slot)) : 0;
    const uint32_t data = firing ? poseread::Word(g_read, firing + knifehit::kFiringDataAt) : 0;
    return data ? poseread::Word(g_read, data + knifehit::kPrimaryFireAt) : 0;
}
void DelayFast(uint64_t now) {
    if (g_delay.at) {
        g_delay.till = now + knifehit::kFastMs;
        return;
    }
    int slot = -1;
    const char* name = "";
    static bool s_said = false;
    const uint32_t fire = KnifeFire(slot, name);
    float delay = 0.0f;
    if (!fire || !camera::SafeRead(fire + knifehit::kDelayAt, &delay, sizeof(delay)) || !knifehit::DelayGames(delay)) {
        if (!s_said)
            Log("Knife hit: the knife's own shot's time not changed (slot %d \"%s\", its delay read %.3f s): its hit lands as the game has it", slot, name,
                static_cast<double>(delay));
        s_said = true;
        return;
    }
    Lend(g_delay, fire + knifehit::kDelayAt, delay, knifehit::kFastDelay, now + knifehit::kFastMs);
    if (g_delay.at && !s_said)
        Log("Knife hit: the knife's hit let go %.2f s after its press for a swing's strike or a stab's Fire (the game's own %.2f s again after each; "
            "weapon.txt knifefast)", static_cast<double>(knifehit::kFastDelay), static_cast<double>(delay));
    s_said = true;
}
// ("knifeimpulse N": a strike on a soldier hits with N times the shot's own impulse, along the shot.)
void ImpulseMore(uint64_t now) {
    if (Impulse() == 1.0f)
        return;
    if (g_impulse.at) {
        g_impulse.till = now + knifehit::kFastMs;
        return;
    }
    int slot = -1;
    const char* name = "";
    static bool s_said = false;
    const uint32_t fire = KnifeFire(slot, name), shot = fire ? poseread::Word(g_read, fire + knifehit::kProjectileAt) : 0;
    float impulse = 0.0f, damage = 0.0f;
    uint8_t instant = 0;
    const bool games = shot && camera::SafeRead(shot + knifehit::kImpulseAt, &impulse, sizeof(impulse)) &&
                       camera::SafeRead(shot + knifehit::kDamageAt, &damage, sizeof(damage)) && camera::SafeRead(shot + knifehit::kInstantAt, &instant, 1) &&
                       knifehit::ImpulseGames(impulse, damage, instant);
    if (games)
        Lend(g_impulse, shot + knifehit::kImpulseAt, impulse, impulse * Impulse(), now + knifehit::kFastMs);
    if (!s_said)
        Log("Knife hit: the knife's shot's impulse %s (slot %d \"%s\": %.1f, its damage %.0f; weapon.txt knifeimpulse %.1f)",
            g_impulse.at ? "that many times the game's own for a strike on a soldier, the game's own again after each" : "not changed: not as read", slot, name,
            static_cast<double>(impulse), static_cast<double>(damage), static_cast<double>(Impulse()));
    s_said = true;
}
bool g_meleeKey = false;  // the strike handed over now is one for the game's melee key ("knifetakedown 1")

}  // namespace

namespace knifereact {

bool WordSwing(int mode, bool promptsOnly) {
    g_reading.all = mode == 1 && !promptsOnly;
    return g_reading.all;
}

bool Word(const char* line) {
    float v = 1.0f;
    const char* at = nullptr;
    const auto word = [&](const char* name) {
        at = weaponwords::WordAt(line, name);
        if (!at)
            return false;
        v = 1.0f;
        sscanf_s(at + std::strlen(name), "%f", &v);
        v = std::isfinite(v) ? v : 1.0f;
        return true;
    };
    if (word("knifebody"))
        g_reading.body = v != 0.0f;
    else if (word("knifewall"))
        g_reading.wall = v != 0.0f;
    else if (word("knifefast"))
        g_reading.fast = v != 0.0f;
    else if (word("knifebones"))
        g_reading.bones = v != 0.0f;
    else if (word("knifepush"))
        g_reading.push = std::clamp(v, 0.0f, 3.0f), g_reading.early = weaponwords::WordAt(at, "early") != nullptr;
    else if (word("knifeimpulse"))
        g_reading.impulse = std::clamp(v, 0.0f, knifehit::kImpulseMost);
    else if (word("knifetakedown"))
        g_reading.meleeKey = v != 0.0f;
    else
        return false;
    return true;
}

bool WordsEnd(bool sawSwing) {
    const bool byDefault = !sawSwing && knifehit::kOnByDefault;
    if (byDefault)
        g_reading.all = true;
    const Words was = g_words;
    g_words = g_reading;
    g_reading = Words{};
    if (!(was == g_words) || (Any() && !g_said)) {
        g_said = true;
        Log("Knife hit: %s: the blade against the soldiers' own bodies %s%s, never through a wall %s, his body moved by the swing x%.2f%s, the game's hit as "
            "the blade lands %s, its impulse x%.1f, from behind %s (weapon.txt knifeswing 1, knifebody, knifebones, knifewall, knifepush, knifefast, "
            "knifeimpulse, knifetakedown)",
            g_words.all ? "the real swings on" : Any() ? "parts of the real swings on" : "off", Body() ? "on" : "off", Bones() ? " (bone by bone)" : "",
            Wall() ? "on" : "off", static_cast<double>(PushScale()), g_words.early ? " from the press" : "", Fast() ? "on" : "off",
            static_cast<double>(Impulse()), g_words.meleeKey ? "the game's melee key" : "the knife's own attack");
    }
    return byDefault;
}

void Always() {
    if (!g_delay.at && !g_impulse.at)
        return;
    const uint64_t now = GetTickCount64();
    for (Lent* l : {&g_delay, &g_impulse})
        if (l->at && now >= l->till)
            Back(*l);
}

float HitAfter() { return g_delay.at ? g_delay.now : knifehit::kDelay; }

bool MeleeKey() { return g_meleeKey && g_words.meleeKey; }

void Frame(knifestrike::State& s, const knifestrike::In& in) {
    const uint64_t now = in.nowMs;
    if (in.scene)
        Back(g_delay), Back(g_impulse);
    if (!g_push.on)
        return;
    knifehit::Man m;
    const bool known = knifehit::ReadSoldier(g_read, g_push.entity, SoldierVtable(), PhysicsVtable(), Proven().team, m);
    // (The aim at what was struck goes with him, so a soldier walking or pushed still takes the hit.)
    if (known) {
        if (g_pushAtKnown && s.aiming)
            for (int i = 0; i < 3; ++i) {
                const float d = m.at[i] - g_pushAt[i];
                if (std::fabs(d) < 0.5f)
                    s.aimAt[i] += d;
            }
        std::memcpy(g_pushAt, m.at, sizeof(g_pushAt));
        g_pushAtKnown = true;
    }
    const knifehit::PushOut o = knifehit::PushStep(g_push, now, known, m, in.scene);
    if (o.hurtNow)
        Log("Knife hit: the game's hit took %.0f of his health %llu ms after the press (%.0f left%s)", static_cast<double>(o.took),
            static_cast<unsigned long long>(o.hurtMs), static_cast<double>((std::max)(m.health, 0.0f)), o.died ? ": killed" : "");
    if (o.give && Proven().push) {
        float add[3] = {};
        const uint32_t at = g_push.physics + knifehit::kAddAt;
        // (One step's worth at a time: the last not taken yet, nothing more; the game's own there, his fall's or a blast's, left alone.)
        if (camera::SafeRead(at, add, sizeof(add)) && knifehit::Finite3(add) && knifehit::Length(add) < 0.01f && WriteFloats(at, o.velocity, 3))
            ++g_givenSteps;
    }
    if (o.end != knifehit::End::kNone)
        Log("Knife hit: the soldier struck at %.1f m/s moved %.2f m the way of the swing (of %.2f asked, %u steps given): %s", static_cast<double>(g_pushSpeed),
            static_cast<double>(g_push.moved), static_cast<double>(g_push.goes), g_givenSteps, knifehit::EndWord(o.end));
}

void Answer(knifestrike::State& s, int pending, knifestrike::Back& b, const knifestrike::In& in) {
    if (!Any() || pending < 0 || pending >= s.pendingCount)
        return;
    if (Contact* c = Waiting(b.serial)) {
        if (!c->noCast && b.status == 0)
            return;
        const bool wall = !c->noCast && b.status == 1 && knifehit::WallBefore(b.hit, b.along, c->from, c->point) &&
                          knifestrike::KindOf(b.hit, b.what, b.entity, 0) == knifestrike::Kind::kWorld;
        g_met = *c;
        g_met.clear = !c->noCast && b.status == 1 && !wall;
        c->serial = 0;
        b.status = 1;
        b.hit = true;
        b.material = -1;
        b.along = 0.0f;
        if (wall) {
            static uint64_t s_at = 0;
            if (!s_at || in.nowMs - s_at >= 1000) {
                s_at = in.nowMs;
                Log("Knife hit: a soldier the blade reached is behind a wall (%.2f m before him, from the game's eye): not struck",
                    static_cast<double>(knifestrike::Distance(b.point, g_met.point)));
            }
            knifehit::Refuse(g_refused, g_met.entity, g_met.swing);
            b.what = ground::kUnknown;  // (nothing to strike: the wall itself is the blade's own cast's to meet)
            g_met = Contact{};
            return;
        }
        std::memcpy(b.point, g_met.point, sizeof(b.point));
        b.what = ground::kCharacter;
        b.entity = g_met.entity;
        return;
    }
    // The world met by the blade's own cast (the wall behind him, when that cast doesn't see him) while a soldier met waits for his answer: after him.
    if (b.status == 1 && knifestrike::KindOf(b.hit, b.what, b.entity, 0) == knifestrike::Kind::kWorld)
        for (const Contact& c : g_contacts)
            if (c.serial && !c.again && in.nowMs >= c.at && in.nowMs - c.at < kHoldMs) {
                b.status = 0;
                return;
            }
    if (b.status != 1 || !b.hit || b.what != ground::kCharacter || b.entity == in.self || !in.self)
        return;
    // A soldier met by the game's own cast: which of the server's he is (the nearest to that client's place), then a wall between or not.
    Contact c;
    c.entity = b.entity;
    std::memcpy(c.point, b.point, sizeof(c.point));
    std::memcpy(c.from, in.eye, sizeof(c.from));
    knifehit::Man client;
    Near near_;
    if (Proven().place && knifehit::Finite3(in.eye) && knifehit::ReadPhysics(g_read, b.entity, PhysicsVtable(), client)) {
        ReadNear(in.eye, in.nowMs, near_);
        float best = 1.0f;
        int who = -1;
        for (int i = 0; i < near_.count; ++i) {
            const float d = knifestrike::Distance(near_.man[i].at, client.at);
            if (d < best)
                best = d, who = i, c.entity = near_.man[i].entity, c.body = knifehit::BodyOf(near_.man[i], g_feet.share), c.hasBody = true;
        }
        // The game's cast goes by his physics' round upright shape, whatever he does: men lying, kneeling and bent died of a blade 10 cm to a metre and more off them, three of
        // three (2026-12-22, 08:54 to 09:00). His bones there to be read, he's Blade's alone, which tries every picture of the swing against them.
        if (knifebones::Parts bones; who >= 0 && Body() && BonesOf(near_.man[who], bones)) {
            b.hit = false;
            return;
        }
    }
    c.serial = Wall() && knifehit::Finite3(in.eye) ? ground::Sweep(in.eye, c.point, knifestrike::kFlags | 0x20u) : 0;  // (0x20: not the characters)
    c.swing = s.pending[pending].swing;
    if (!c.serial) {
        g_met = c;
        b.entity = c.entity;  // (the server's soldier, as an answered contact's: Struck and AimPoint know him by it)
        return;
    }
    c.at = in.nowMs;
    c.again = knifehit::WasRefused(g_refused, c.entity, c.swing);
    g_contacts[g_contactNext++ % kContacts] = c;
    s.pending[pending].serial = c.serial;  // (its answer is this contact's, at the speed and in the swing its first cast was asked)
    s.pending[pending].at = in.nowMs;
    b.status = 0;
    b.hit = false;
}

bool AimPoint(const knifestrike::Back& b, int k, float* point) {
    return b.what == ground::kCharacter && g_met.hasBody && b.entity == g_met.entity && knifehit::AimPoint(g_met.body, g_met.point, k, point);
}

void Blade(knifestrike::State& s, const knifestrike::In& in) {
    if (!Any())
        return;
    const uint64_t now = in.nowMs;
    if (!in.placed || in.barred || !knifehit::Finite3(in.guard) || !knifehit::Finite3(in.tip)) {
        g_was.have = false;
        return;
    }
    const bool follows = g_was.have && now >= g_was.at && now - g_was.at <= knifestrike::kGapMostMs &&
                         knifestrike::Distance(in.tip, g_was.tip) <= knifestrike::JumpLimit(in.speed, in.angular, now - g_was.at, in.tipArm);
    // The swing's way: the blade's middle's step, over a few frames (a frame's own is noise at the end of a stab).
    if (follows)
        for (int i = 0; i < 3; ++i)
            g_was.way[i] = 0.5f * g_was.way[i] + 0.5f * (in.guard[i] + in.tip[i] - g_was.guard[i] - g_was.tip[i]);
    else
        g_was.way[0] = g_was.way[1] = g_was.way[2] = 0.0f;
    if (!g_feet.decided && in.self && knifehit::Finite3(in.eye) && Proven().place)
        ReadOwn(in.eye, now);  // (feet or middle: settled before the first swing, from the player standing still)
    // (One contact asked at a time, the next once it's answered: one that struck nothing, too soon after the last strike, outside the aim's limit, a
    // wall before him, doesn't end the swing.)
    const bool waits = g_blade && Waiting(g_blade) && now >= g_bladeAt && now - g_bladeAt <= knifestrike::kBackMostMs;
    if (Body() && s.armed && !waits && in.seen && !in.returns && in.speed >= in.on && in.self && knifehit::Finite3(in.eye) && Proven().place) {
        Near near_;
        ReadNear(in.eye, now, near_);
        Contact best;
        float bestAlong = 0.0f;
        for (int i = 0; i < near_.count; ++i) {
            Contact c;
            c.body = knifehit::BodyOf(near_.man[i], g_feet.share);
            float along = 0.0f;
            if (!MeetsMan(follows ? g_was.guard : nullptr, follows ? g_was.tip : nullptr, in, near_.man[i], c.body, c.point, &along, &c.parts))
                continue;
            c.entity = near_.man[i].entity;
            c.again = knifehit::WasRefused(g_refused, c.entity, s.swing);
            if (!best.entity || knifehit::Before(c.again, along, best.again, bestAlong))
                best = c, bestAlong = along;
        }
        if (best.entity) {
            best.hasBody = best.own = true;
            best.swing = s.swing;
            std::memcpy(best.from, in.eye, sizeof(best.from));
            best.serial = Wall() ? ground::Sweep(in.eye, best.point, knifestrike::kFlags | 0x20u) : 0;
            if (!best.serial) {
                best.noCast = true;
                best.serial = g_ownSerial++;
                if (g_ownSerial == 0)
                    g_ownSerial = 0xF0000000u;
            }
            best.at = g_bladeAt = now;
            g_blade = best.serial;
            g_contacts[g_contactNext++ % kContacts] = best;
            knifestrike::Asked(s, best.serial, in.speed, now);
        }
    }
    std::memcpy(g_was.guard, in.guard, sizeof(g_was.guard));
    std::memcpy(g_was.tip, in.tip, sizeof(g_was.tip));
    g_was.at = now;
    g_was.have = true;
}

void Struck(const knifestrike::Out& o, const knifestrike::In& in) {
    if (!Any())
        return;
    g_push.on = false;
    g_pushAtKnown = false;
    g_givenSteps = 0;
    g_meleeKey = false;
    if (o.kind != knifestrike::Kind::kSoldier) {
        if (Fast())
            DelayFast(in.nowMs);
        return;
    }
    knifehit::Man m;
    if (!Proven().place || !knifehit::ReadSoldier(g_read, o.entity, SoldierVtable(), PhysicsVtable(), Proven().team, m)) {
        Log("Knife hit: the soldier struck isn't one of the server's near it: the game's attack alone, nothing moved");
        Back(g_delay);  // (his facing not known: he may be struck from behind, and a takedown has the game's own time)
        return;
    }
    const float off = knifehit::FacingOff(m, in.eye);
    const bool takedown = knifehit::MayTakedown(off);
    if (Fast() && !takedown)
        DelayFast(in.nowMs);
    else
        Back(g_delay);  // (the takedown has the game's own time)
    if (!takedown)
        ImpulseMore(in.nowMs);
    else
        Back(g_impulse);
    g_meleeKey = takedown && off >= 0.0f && g_words.meleeKey;
    const bool enemy = m.team > 0 && g_ownTeam > 0 && m.team != g_ownTeam;
    float way[3];
    knifehit::PushWay(g_was.way, in.eye, m.at, way);
    const float scale = Proven().push ? PushScale() : 0.0f;
    knifehit::PushBegin(g_push, m, way, o.speed, scale, !g_words.early || takedown || !enemy || !g_met.clear);
    g_pushSpeed = o.speed;
    std::memcpy(g_pushAt, m.at, sizeof(g_pushAt));
    g_pushAtKnown = true;
    char facing[96] = "his facing not known (the game's own time kept, for its takedown)";
    if (off >= 0.0f)
        std::snprintf(facing, sizeof(facing), "%s: he faces %.0f degrees off you", takedown ? "from behind or his side" : "from his front", static_cast<double>(off));
    char met[64] = "game's cast";
    if (g_met.own && g_met.parts)
        std::snprintf(met, sizeof(met), "blade against his bones, %d of them", g_met.parts);
    else if (g_met.own)
        std::snprintf(met, sizeof(met), "blade against his body");
    Log("Knife hit: a soldier (%s, %s, health %.0f, side %d and yours %d, met by the %s), %s; %s%s", poseread::PoseName(m.pose),
        enemy ? "an enemy" : m.team > 0 && m.team == g_ownTeam ? "your own side's" : "his side not known", static_cast<double>(m.health), m.team, g_ownTeam,
        met, facing,
        scale <= 0.0f ? "not moved (knifepush 0, or the game's code not as read)"
        : g_push.waitHit ? "moved once the game's hit takes health of him" : "moved the way of the swing from the press",
        g_meleeKey ? "; the game's melee key pressed for it (weapon.txt knifetakedown 1)" : "");
}

void Pressed(bool pressed) {
    if (pressed) {
        knifehit::PushPressed(g_push, GetTickCount64());
        return;
    }
    g_push.on = g_meleeKey = false;
    Back(g_delay), Back(g_impulse);
}

int NearMen(const float* eye, uint64_t nowMs, knifehit::Man* out, int most, float* feetShare) {
    Near near_;
    ReadNear(eye, nowMs, near_);
    const int n = (std::min)(near_.count, most);
    for (int i = 0; i < n; ++i)
        out[i] = near_.man[i];
    *feetShare = g_feet.share;
    return n;
}
bool ReadMan(uint32_t entity, knifehit::Man& out) {
    return knifehit::ReadSoldier(g_read, entity, SoldierVtable(), PhysicsVtable(), Proven().team, out);
}
uint32_t ManBones(uint32_t entity) {
    return BoneVtable(entity);
}
bool OwnSide(uint32_t entity) {
    knifehit::Man m, own;
    return entity && ReadMan(entity, m) && m.team > 0 && ReadMan(static_cast<uint32_t>(god::PlayerServerSoldier()), own) && own.team == m.team;
}
bool FoeNear(float metres) {
    uint32_t slots[kServerSlots] = {};
    knifehit::Man m, own;
    if (!Proven().place || !Proven().team || !ReadMan(static_cast<uint32_t>(god::PlayerServerSoldier()), own) || own.team <= 0 ||
        !camera::SafeRead(Base() + static_cast<uint32_t>(kServerEntities), slots, sizeof(slots)))
        return false;
    for (const uint32_t entity : slots) {
        if (!entity || !ReadMan(entity, m) || !m.live || m.health <= 0.0f || m.team <= 0 || m.team == own.team)
            continue;
        const float d[3] = {m.at[0] - own.at[0], m.at[1] - own.at[1], m.at[2] - own.at[2]};
        if (std::fabs(d[1]) < 2.5f && knifehit::Length(d) < metres)
            return true;
    }
    return false;
}
int MenAbout(const float* at, float metres, knifehit::Man* out, int most, float* feetShare) {
    *feetShare = g_feet.share;
    const uint32_t own = static_cast<uint32_t>(god::PlayerServerSoldier());
    uint32_t slots[kServerSlots] = {};
    knifehit::Man m, me;
    if (!own || !Proven().place || !ReadMan(own, me) || !camera::SafeRead(Base() + static_cast<uint32_t>(kServerEntities), slots, sizeof(slots)))
        return 0;
    int n = 0;
    for (const uint32_t entity : slots) {
        if (n == most)
            break;
        if (!entity || entity == own || !ReadMan(entity, m) || !m.live || m.health <= 0.0f || m.physics == me.physics)
            continue;
        const float d[3] = {m.at[0] - at[0], m.at[1] - at[1], m.at[2] - at[2]};
        if (knifehit::Length(d) < metres)
            out[n++] = m;
    }
    return n;
}
uint32_t DrawnMan(const knifehit::Man& m, knifehit::Man& drawn) {
    return DrawnVtable(m, drawn);
}
void HitFast(uint64_t nowMs) {
    if (g_words.fast != 0)  // ("knifefast 0": the game's own time, for a stab's Fire too)
        DelayFast(nowMs);
}

}  // namespace knifereact
