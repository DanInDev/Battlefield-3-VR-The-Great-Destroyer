// Drawing by hand in together mode (src/drawrules.h, issue #57; BF4-VR's weapon_swap), without the game: a grip pressed at a place on the body
// draws what the together kit carries there by the game's key, checked against the slot the game then reports, one retry, then "no switch". The
// kits are the bench's slot lines (#28, #30, #44: docs/research/mp-loadouts.md). Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the slots: each US kit's place to slot (Assault's and Support's gadget 1 in slot 4, the Engineer's launcher and the Recon's gadget 1 in 2,
//      every gadget 2 in 5, the knife 7), an empty slot -1; the keys 1-4, the knife's none
//   2  a draw: the key pressed; the slot reached before 0.6 s: switched, no retry; not reached: one retry with the same key at 0.6 s, switched
//      after it; still not at 1.2 s: "no switch" with the slot the game kept
//   3  what needs no key: the weapon already in the hand (nothing), hanging on the sling (into the hand); a kit with nothing there, slots not
//      told, the knife (its key not known): "no switch" at once with why
//   4  a second draw while one waits replaces it; nothing waits after a result
//   5  the grip: held past 0.6, let go under 0.4; with bodyzones a squeeze at the sling draws the primary's key, a grip carried there doesn't
//   6  the sling's rule: the primary let go of in together mode with holsters on; never in the campaign, with holsters off, or another slot
//   7  the hover tick: one pulse into a place, none while held there or wobbling on its edge, again after 0.25 s out or at once for another
//      place; each hand its own
// Usage: drawrulestest

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/drawrules.h"

namespace {

using bodyzones::Item;
using drawrules::Event;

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

// A kit as the client Lua tells it (gunslots.h's line).
gunslots::Slots Kit(const char* line) {
    gunslots::Slots s;
    if (!gunslots::Parse(line, s))
        printf("  (the line didn't parse: %s)\n", line);
    return s;
}

// The bench's US kits (#44), the rifle in the hands.
const char* kAssault = "0/Weapons/M16A4/M16A4|Weapons/M1911/M1911|||Weapons/Gadgets/Medicbag/MedicBag|Weapons/Gadgets/Defibrillator/Defibrillator|M67|Knife";
const char* kEngineer = "0/Weapons/M4A1/M4A1|Weapons/M1911/M1911|Weapons/SMAW/SMAW|||Weapons/Gadgets/Repairtool/Repairtool|M67|Knife";
const char* kSupport = "0/Weapons/M249/M249|Weapons/M1911/M1911|||Weapons/Gadgets/Ammobag/Ammobag|Weapons/Gadgets/C4/C4|M67|Knife";
const char* kRecon = "0/Weapons/SV98/SV98|Weapons/Glock18/Glock18|Weapons/Gadgets/T-UGS/T-UGS|||Weapons/Gadgets/RadioBeacon/Radio_Beacon|M67|Knife";

gunslots::Slots With(gunslots::Slots s, int current) {
    s.current = current;
    return s;
}

void Slots() {
    printf("1  the slots\n");
    const gunslots::Slots a = Kit(kAssault), e = Kit(kEngineer), s = Kit(kSupport), r = Kit(kRecon);
    Check(drawrules::SlotFor(Item::Primary, a) == 0 && drawrules::SlotFor(Item::Secondary, a) == 1, "Assault: the primary slot 0, the sidearm 1");
    Check(drawrules::SlotFor(Item::Gadget1, a) == 4 && drawrules::SlotFor(Item::Gadget2, a) == 5, "Assault: gadget 1 the medic bag (4), gadget 2 the defibrillator (5)");
    Check(drawrules::SlotFor(Item::Gadget1, s) == 4 && drawrules::SlotFor(Item::Gadget2, s) == 5, "Support: gadget 1 the ammo box (4), gadget 2 the C4 (5)");
    Check(drawrules::SlotFor(Item::Gadget1, e) == 2 && drawrules::SlotFor(Item::Gadget2, e) == 5, "Engineer: gadget 1 the SMAW (2), gadget 2 the repair tool (5)");
    Check(drawrules::SlotFor(Item::Gadget1, r) == 2 && drawrules::SlotFor(Item::Gadget2, r) == 5, "Recon: gadget 1 the T-UGS (2), gadget 2 the radio beacon (5)");
    Check(drawrules::SlotFor(Item::Knife, a) == 7 && drawrules::SlotFor(Item::None, a) == -1, "the knife 7; no place, no slot");
    const gunslots::Slots both = Kit("0/Weapons/M4A1/M4A1|Weapons/M1911/M1911|Weapons/SMAW/SMAW||Weapons/Gadgets/Medicbag/MedicBag|");
    Check(drawrules::SlotFor(Item::Gadget1, both) == 2, "a kit with gadgets in 2 and 4: gadget 1 the lowest (2)");
    const gunslots::Slots bare = Kit("0/Weapons/M16A4/M16A4");
    Check(drawrules::SlotFor(Item::Secondary, bare) == -1 && drawrules::SlotFor(Item::Gadget1, bare) == -1 && drawrules::SlotFor(Item::Knife, bare) == -1,
          "a kit with the rifle alone: every other place -1");
    Check(drawrules::KeyFor(Item::Primary) == 1 && drawrules::KeyFor(Item::Secondary) == 2 && drawrules::KeyFor(Item::Gadget1) == 3 &&
              drawrules::KeyFor(Item::Gadget2) == 4,
          "the keys: 1 the primary, 2 the sidearm, 3 gadget 1, 4 gadget 2 (#44's bench)");
    Check(drawrules::KeyFor(Item::Knife) == 6 && drawrules::KeyFor(Item::None) == 0, "the knife: key 6 (#41's bench: 5 the grenade, 6 the knife); no place, no key");
}

void Draw() {
    printf("2  a draw\n");
    const gunslots::Slots rifle = Kit(kAssault), pistol = With(rifle, 1);
    drawrules::Switcher sw;
    drawrules::Out o = sw.Request(Item::Secondary, true, rifle, false, 1000);
    Check(o.event == Event::Press && o.key == 2 && o.slot == 1 && sw.Waiting(), "the pistol from the hip: key 2 pressed, slot 1 waited for");
    o = sw.Step(true, rifle, 1300);
    Check(o.event == Event::None, "0.3 s on, the rifle still in the hands: nothing yet");
    o = sw.Step(true, pistol, 1400);
    Check(o.event == Event::Switched && o.slot == 1 && !sw.Waiting(), "slot 1 reported at 0.4 s: switched, no retry");

    sw.Request(Item::Gadget2, true, rifle, false, 5000);
    o = sw.Step(true, rifle, 5599);
    Check(o.event == Event::None, "gadget 2, 0.599 s and the slot not moved: no retry yet");
    o = sw.Step(true, rifle, 5600);
    Check(o.event == Event::Retry && o.key == 4, "at 0.6 s: one retry with the same key (4)");
    o = sw.Step(true, rifle, 5700);
    Check(o.event == Event::None, "  and only one");
    o = sw.Step(true, With(rifle, 5), 5800);
    Check(o.event == Event::Switched && o.slot == 5, "slot 5 reported after the retry: switched");

    sw.Request(Item::Gadget1, true, rifle, false, 9000);
    sw.Step(true, rifle, 9600);
    o = sw.Step(true, rifle, 10199);
    Check(o.event == Event::None, "gadget 1 not reached, 1.199 s: still waiting");
    o = sw.Step(true, rifle, 10200);
    Check(o.event == Event::NoSwitch && o.stayed == 0 && o.slot == 4 && o.why[0] && !sw.Waiting(), "at 1.2 s: no switch, the game kept slot %d (%s)",
          o.stayed, o.why);
    o = sw.Request(Item::Primary, true, pistol, false, 15000);
    Check(o.event == Event::Press && o.key == 1, "the rifle from the sling with the pistol out: key 1");
    o = sw.Step(true, rifle, 15250);
    Check(o.event == Event::Switched && o.slot == 0, "slot 0 reported at 0.25 s: switched");
    sw.Request(Item::Primary, true, pistol, false, 20000);
    sw.Step(true, pistol, 20600);
    o = sw.Step(false, gunslots::Slots{}, 21200);
    Check(o.event == Event::NoSwitch && o.stayed == -1, "the slots stopped being told meanwhile: no switch (%s)", o.why);
}

void NoKey() {
    printf("3  what needs no key\n");
    const gunslots::Slots rifle = Kit(kAssault);
    drawrules::Switcher sw;
    drawrules::Out o = sw.Request(Item::Primary, true, rifle, false, 0);
    Check(o.event == Event::AlreadyInHand && !sw.Waiting() && o.key == 0, "the rifle at the sling while it's in the hand: nothing, no key");
    o = sw.Request(Item::Primary, true, rifle, true, 0);
    Check(o.event == Event::TakeIntoHand && o.key == 0, "the rifle hanging on the sling, still the game's weapon: into the hand, no key");
    const gunslots::Slots bare = Kit("0/Weapons/M16A4/M16A4");
    o = sw.Request(Item::Gadget2, true, bare, false, 0);
    Check(o.event == Event::NoSwitch && o.key == 0 && !sw.Waiting(), "a kit with nothing at the shoulder: no switch at once (%s)", o.why);
    o = sw.Request(Item::Secondary, false, gunslots::Slots{}, false, 0);
    Check(o.event == Event::NoSwitch && o.key == 0, "slots not told: no switch (%s)", o.why);
    o = sw.Request(Item::Knife, true, rifle, false, 0);
    Check(o.event == Event::Press && o.key == 6 && o.slot == 7, "the knife at the left chest: key 6 pressed for slot 7");
    sw.Step(true, With(rifle, 7), 100);  // (its slot reported: nothing waits after)
    o = sw.Request(Item::None, true, rifle, false, 0);
    Check(o.event == Event::None, "no place: nothing");
}

void Replace() {
    printf("4  one draw at a time\n");
    const gunslots::Slots rifle = Kit(kAssault);
    drawrules::Switcher sw;
    drawrules::Out o = sw.Request(Item::Secondary, true, rifle, false, 0);
    o = sw.Request(Item::Gadget2, true, rifle, false, 300);
    Check(o.event == Event::Press && o.key == 4, "a second draw while the first waits: its own key");
    o = sw.Step(true, With(rifle, 1), 400);
    Check(o.event == Event::None, "  the first's slot reported: not taken for the second");
    o = sw.Step(true, rifle, 900);
    Check(o.event == Event::Retry && o.key == 4, "  the second's retry at its own 0.6 s");
    sw.Step(true, With(rifle, 5), 950);
    Check(!sw.Waiting() && sw.Step(true, rifle, 5000).event == Event::None, "after a result nothing waits");
    // A draw that needs no key, made while one waits, ends the wait too: the slot reported after it isn't taken for the first.
    // (Before #41 the knife was that draw; it has key 6 now, so a kit without one stands in: a place the kit carries nothing at.)
    const gunslots::Slots noKnife = Kit("0/Weapons/M16A4/M16A4|Weapons/M1911/M1911");
    sw.Request(Item::Secondary, true, noKnife, false, 6000);
    o = sw.Request(Item::Knife, true, noKnife, false, 6100);
    Check(o.event == Event::NoSwitch && !sw.Waiting(), "the left chest of a kit with no knife while the pistol's draw waits: no switch, nothing waits");
    Check(sw.Step(true, With(noKnife, 1), 6200).event == Event::None, "  the pistol's slot reported then: nothing");
    sw.Request(Item::Secondary, true, rifle, false, 6300);
    o = sw.Request(Item::Knife, true, rifle, false, 6400);
    Check(o.event == Event::Press && o.key == 6 && sw.Waiting(), "the knife while the pistol's draw waits: its own key 6, waiting for slot 7");
    Check(sw.Step(true, With(rifle, 1), 6500).event == Event::None, "  the pistol's slot reported then: not taken for the knife");
    Check(sw.Step(true, With(rifle, 7), 6600).event == Event::Switched, "  the knife's slot: switched");
    sw.Request(Item::Gadget2, true, rifle, false, 7000);
    o = sw.Request(Item::Primary, true, rifle, false, 7100);
    Check(o.event == Event::AlreadyInHand && !sw.Waiting() && sw.Step(true, rifle, 7700).event == Event::None,
          "the rifle in hand grabbed while gadget 2 waits: nothing waits, no retry at 0.6 s");
}

void Grip() {
    printf("5  the grip\n");
    Check(!drawrules::GripHeld(false, 0.59f) && drawrules::GripHeld(false, 0.6f), "pressed at 0.6");
    Check(drawrules::GripHeld(true, 0.41f) && !drawrules::GripHeld(true, 0.4f), "let go under 0.4 (between, it stays as it was)");
    // The places and the grip together: the gun hand let go at the aim, squeezed at the sling; then carried there squeezed.
    bodyzones::Zones z;
    bodyzones::Frame f;
    f.headValid = f.handValid = true;
    drawrules::Switcher sw;
    const gunslots::Slots pistol = With(Kit(kAssault), 1);
    bool held = false;
    const float squeezes[] = {0.1f, 0.3f, 0.65f, 0.8f};
    drawrules::Out o;
    for (float q : squeezes) {
        f.gunHand = bodyzones::kSling;
        held = drawrules::GripHeld(held, q);
        f.gunGrip = held;
        const bodyzones::Result r = z.Update(f);
        if (r.draw != Item::None)
            o = sw.Request(r.draw, true, pistol, false, 0);
    }
    Check(o.event == Event::Press && o.key == 1, "the pistol out, a squeeze at the sling: key 1");
    bodyzones::Zones c;
    held = false;
    o = {};
    sw.Reset();
    for (int i = 0; i < 4; ++i) {
        f.gunHand = i < 2 ? bodyzones::V3{0.15f, -0.25f, -0.35f} : bodyzones::kSling;
        held = drawrules::GripHeld(held, 0.9f);
        f.gunGrip = held;
        const bodyzones::Result r = c.Update(f);
        if (r.draw != Item::None)
            o = sw.Request(r.draw, true, pistol, false, 0);
    }
    Check(o.event == Event::None, "squeezed at the aim and carried to the sling: no key");
}

void Sling() {
    printf("6  the sling\n");
    Check(drawrules::ToSling(true, true, 0), "the primary let go of on a server with holsters on: to the sling");
    Check(!drawrules::ToSling(false, true, 0), "the campaign: as before (its own holsters)");
    Check(!drawrules::ToSling(true, false, 0), "holsters off: as before");
    Check(!drawrules::ToSling(true, true, 1) && !drawrules::ToSling(true, true, -1), "the pistol, or nothing known in the hand: not to the sling");
    Check(drawrules::ToHip(true, true, 1) && !drawrules::ToHip(true, true, 0), "the pistol let go of on a server with holsters on: to the hip (#95)");
    Check(!drawrules::ToHip(false, true, 1) && !drawrules::ToHip(true, false, 1), "the pistol: the campaign, or holsters off: as before");
    Check(drawrules::PutAway(true, true, 0) && drawrules::PutAway(true, true, 1), "put away: the primary and the sidearm");
    Check(!drawrules::PutAway(true, true, 2) && !drawrules::PutAway(true, true, 3) && !drawrules::PutAway(true, true, -1),
          "not put away: gadgets, grenades, nothing known (their own ways)");
    {
        // A squeeze at the hip with the pistol put away there (still the game's weapon): into the hand, no key.
        drawrules::Switcher hip;
        const gunslots::Slots kit = Kit("1/Weapons/M16A4/M16A4|Weapons/M9/M9");
        const drawrules::Out h = hip.Request(Item::Secondary, true, kit, true, 0);
        Check(h.event == Event::TakeIntoHand && h.key == 0, "the pistol put away at the hip, still the game's weapon: into the hand, no key");
    }
}

void Hover() {
    printf("7  the hover tick\n");
    drawrules::HoverTick t;
    const float dt = 1.0f / 90.0f;
    float now = 0.0f;
    int ticks = 0;
    // Into the sling (0) and held there a second: one tick.
    for (int i = 0; i < 90; ++i, now += dt)
        ticks += t.Update(1, 0, now);
    Check(ticks == 1, "into a place and held there 1 s: one tick (%d)", ticks);
    // Wobbling on its edge, in and out every other frame for a second: no more.
    ticks = 0;
    for (int i = 0; i < 90; ++i, now += dt)
        ticks += t.Update(1, i % 2 ? 0 : -1, now);
    Check(ticks == 0, "wobbling on the edge 1 s: no more ticks (%d)", ticks);
    // Out of every place 0.3 s, back in: a tick.
    for (int i = 0; i < 27; ++i, now += dt)
        t.Update(1, -1, now);
    Check(t.Update(1, 0, now), "out 0.3 s and back: a tick");
    // Straight on into another place (the hip, 1): a tick at once.
    now += dt;
    Check(t.Update(1, 1, now), "on into the next place: a tick at once");
    // The other hand is its own: it ticks for the same place.
    Check(t.Update(0, 1, now), "the other hand at the same place: its own tick");
    Check(!t.Update(1, -1, now + dt) && !t.Update(2, 0, now), "leaving never ticks; no third hand");
}

}  // namespace

int main() {
    Slots();
    Draw();
    NoKey();
    Replace();
    Grip();
    Sling();
    Hover();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
