#include "leverfeelrun.h"

#include <windows.h>

#include <openxr/openxr.h>

#include <cstdio>
#include <cstring>

#include "gearsounds.h"
#include "gunbodies.h"
#include "handlesound.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "weaponwords.h"

namespace {

struct Words {
    int buzz = leverfeel::kBuzzOnByDefault ? 1 : 0;
    float strength = 1.0f;
    int rack = leverfeel::kRackLiveByDefault ? 1 : 0;
};
Words g_read, g_words;
bool g_said = false;

struct Followed {
    leverfeel::Lever lever;
    const char* shape = nullptr;
    float kg = 0.0f;
};
Followed g_parts[static_cast<int>(leverrun::Part::kParts)];
leverfeel::Queue g_queue;

const char* const kHand[2] = {"left", "right"};

// Its weight empty: the lying gun's body's (gunbodies.h); the M416 and the M9 aren't in that table.
float KgOf(const char* shape) {
    if (!shape)
        return 0.0f;
    if (!std::strcmp(shape, "m416"))
        return 3.1f;
    if (!std::strcmp(shape, "m9"))
        return 0.95f;
    const gunbodies::Body* body = gunbodies::For(shape);
    return body ? body->spec->massEmpty : 0.0f;
}

leverfeel::Pulse Ask(int side, leverfeel::Feel feel, float share) {
    leverfeel::Pulse p;
    if (side != 0 && side != 1)
        return p;
    p = leverfeel::PulseOf(feel, share, g_words.strength);
    g_queue.Add(side, p);
    return p;
}

// "the left hand 0.70 for 25 ms, the right 0.35 for 20 ms"
void Say(char* out, size_t size, int a, const leverfeel::Pulse& pa, int b, const leverfeel::Pulse& pb) {
    int used = 0;
    if (a >= 0 && pa.amplitude > 0.0f)
        used = sprintf_s(out, size, "the %s hand %.2f for %.0f ms", kHand[a], pa.amplitude, pa.seconds * 1000.0f);
    if (b >= 0 && pb.amplitude > 0.0f)
        sprintf_s(out + used, size - used, "%sthe %s%s %.2f for %.0f ms", used ? ", " : "", kHand[b], used ? "" : " hand", pb.amplitude, pb.seconds * 1000.0f);
}

}  // namespace

namespace leverrun {

void BeginWords() {
    g_read = Words{};
}

bool WeaponLine(const char* line) {
    if (const char* at = weaponwords::WordAt(line, "leverbuzz")) {
        g_read.buzz = 1;
        sscanf_s(at + 9, "%d %f", &g_read.buzz, &g_read.strength);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "racklive")) {
        g_read.rack = 1;
        sscanf_s(at + 8, "%d", &g_read.rack);
        return true;
    }
    return false;
}

void EndWords() {
    if (!std::isfinite(g_read.strength))
        g_read.strength = 1.0f;
    g_read.strength = std::fmin(std::fmax(g_read.strength, 0.1f), leverfeel::kStrengthMost);
    const bool buzz = g_read.buzz != g_words.buzz || g_read.strength != g_words.strength, rack = g_read.rack != g_words.rack;
    g_words = g_read;
    leverfeel::g_rackLive.store(g_words.rack != 0, std::memory_order_relaxed);
    handlesound::g_on.store(g_words.buzz != 0, std::memory_order_relaxed);
    if (!g_said || buzz)
        Log("Levers: %s", g_words.buzz ? "a handle's stop, its let-go and its slam are felt in the hands, and the trigger on an empty gun (leverbuzz 1)"
                                       : "nothing of a handle or an empty trigger is felt, but the shotguns' own as before (leverbuzz 0)");
    if (g_words.buzz && g_words.strength != 1.0f && (!g_said || buzz))
        Log("Levers: at %.2f of their strength", g_words.strength);
    if (!g_said || rack)
        Log("Levers: %s", g_words.rack ? "a loaded gun's handle drawn to its end throws the chambered round out, and a gun keeps the one in its chamber as its magazine goes (racklive 1)"
                                       : "a loaded gun's handle throws nothing out, and nothing fires with the magazine out (racklive 0)");
    g_said = true;
}

bool On() {
    return g_words.buzz != 0;
}

leverfeel::LeverOut Lever(Part part, const char* name, const char* shape, const leverfeel::LeverIn& in) {
    Followed& f = g_parts[static_cast<int>(part)];
    if (!g_words.buzz && !g_words.rack) {
        f = Followed{};
        return {};
    }
    // (Another gun: followed afresh. A shape is a name of its table's, compared as text: the M416's and the pistol's are given here as they're written.)
    if (!shape || !f.shape || std::strcmp(shape, f.shape) != 0) {
        f = Followed{};
        f.shape = shape;
        f.kg = KgOf(shape);
    }
    const leverfeel::LeverOut o = leverfeel::Step(f.lever, in);
    if (!g_words.buzz || (!o.end && !o.letGo && !o.home) || (o.hand != 0 && o.hand != 1 && !o.home))
        return o;
    const float share = leverfeel::ShareOf(f.kg);
    // (The hand on the handle and the one holding the gun are always the two. Sent home with no hand on it since: the hand holding the gun.)
    const int holder = hands::FireHand();
    const int pulling = o.hand, gun = pulling >= 0 ? 1 - pulling : holder;
    using leverfeel::Feel;
    char felt[96] = "";
    if (o.end) {
        const leverfeel::Pulse a = Ask(pulling, Feel::kEndPull, share), b = Ask(gun, Feel::kEndGun, share);
        Say(felt, sizeof(felt), pulling, a, gun, b);
        Log("Levers: the %s's %s at its end, %.0f of %.0f mm back: %s", name, part == Part::kSlide ? "slide" : "handle", o.back * 1000.0f, in.travel * 1000.0f, felt);
    }
    if (o.letGo) {
        const leverfeel::Pulse a = Ask(pulling, Feel::kLetGo, share);
        Say(felt, sizeof(felt), pulling, a, -1, {});
        Log("Levers: the %s's %s let go of %.0f mm back: %s", name, part == Part::kSlide ? "slide" : "handle", o.back * 1000.0f, felt);
    }
    if (o.home) {
        const leverfeel::Pulse b = Ask(gun, o.ridden ? Feel::kRidden : o.stays ? Feel::kStaysGun : Feel::kHomeGun, share);
        Say(felt, sizeof(felt), -1, {}, gun, b);
        Log("Levers: the %s's %s home from %.0f mm%s: %s", name, part == Part::kSlide ? "slide" : "handle", o.back * 1000.0f,
            o.ridden ? ", eased there by the hand" : o.stays ? ", its bolt still caught back" : "", felt);
    }
    return o;
}

bool Struck(Hit what, const char* shape, int hand, int gunHand) {
    if (!g_words.buzz)
        return false;
    using leverfeel::Feel;
    struct Row {
        const char* said;
        Feel hand, gun;
        bool gunToo;
    };
    static constexpr Row kRows[] = {
        {"its bolt sent home", Feel::kPressed, Feel::kHomeGun, true},
        {"its latch", Feel::kPressed, Feel::kPressed, false},
        {"its lid at the top", Feel::kLidPull, Feel::kLidGun, false},
        {"its lid shut", Feel::kLidPull, Feel::kLidGun, true},
        {"its barrel at its stop", Feel::kPressed, Feel::kEndGun, true},
        {"its barrel shut", Feel::kPressed, Feel::kPumpHome, true},
        {"its fore-end at its end", Feel::kPumpPull, Feel::kPumpGun, true},
        {"its fore-end home", Feel::kPumpPull, Feel::kPumpHome, true},
    };
    const Row& r = kRows[static_cast<int>(what)];
    const float share = leverfeel::ShareOf(KgOf(shape));
    if (hand == gunHand)
        hand = -1;
    const leverfeel::Pulse a = Ask(hand, r.hand, share), b = r.gunToo ? Ask(gunHand, r.gun, share) : leverfeel::Pulse{};
    char felt[96] = "";
    Say(felt, sizeof(felt), hand, a, r.gunToo ? gunHand : -1, b);
    Log("Levers: the %s: %s: %s", shape ? shape : "gun", r.said, felt);
    return true;
}

bool Tap(const char* why, int hand) {
    if (!g_words.buzz)
        return false;
    const int side = hand == 0 || hand == 1 ? hand : hands::FireHand();
    const leverfeel::Pulse p = Ask(side, leverfeel::Feel::kTap, 1.0f);
    char felt[96] = "nobody's hand on it";
    Say(felt, sizeof(felt), side == 0 || side == 1 ? side : -1, p, -1, {});
    Log("Levers: the empty trigger's tap (%s): %s", why ? why : "", felt);
    return true;
}

void Frame() {
    if (!g_queue.Any())
        return;
    const leverfeel::Queue q = g_queue;
    g_queue = leverfeel::Queue{};
    const uint64_t now = GetTickCount64();
    leverfeel::Gate gate;
    gate.notInPlay = gearsounds::NotInPlay();
    for (int side = 0; side < 2; ++side) {
        if (!(q.want[side].amplitude > 0.0f))
            continue;
        XrPosef at;
        gate.awake[side] = input::HandPose(side, at) || input::StandingIn();
        gate.recoil[side] = leverfeel::RecoilRuns(side, now);
        const char* const why = leverfeel::LeftOut(gate, side);
        if (*why)
            Log("Levers: the %s hand's %.2f left out: %s", kHand[side], q.want[side].amplitude, why);
        else
            input::Buzz(side, q.want[side].amplitude, q.want[side].seconds);
    }
}

}  // namespace leverrun
