// Drawing by hand on a server (issue #57): togetherdraw.h says what it is. The rules are drawrules.h's and bodyzones.h's (tools/drawrulestest,
// tools/bodyzonetest); this file only feeds them the head, the controllers and the told slots, presses the keys and says what happened.

#include "togetherdraw.h"

#include <atomic>
#include <cmath>

#include "bodyzones.h"
#include "cockpit.h"
#include "config.h"
#include "drawrules.h"
#include "gunslots.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "mountseat.h"
#include "posebridge.h"
#include "togetherpolicy.h"

#include <windows.h>

namespace togetherdraw {
namespace {

bodyzones::Zones g_zones;
drawrules::Switcher g_switcher;
bool g_held[2] = {};     // each hand's grip as a press (drawrules::GripHeld)
cockpit::OwnGrip g_cabinGrip[2];  // (cockpit.h: closed in a vehicle's cockpit, not yet opened)
bool g_claimed[2] = {};  // each hand's last press began at a place (ClaimsGrip)
drawrules::HoverTick g_hover;  // a pulse as a hand comes into a place (the owner, 2026-12-04)
bool g_hoverSaid = false;
bool g_said = false;

// The bench (weapon.txt "drawtest N", nobody in the headset): a made-up head and gun hand at place N, the grip pressed there once.
std::atomic<int> g_benchPlace{0};
int g_benchRan = 0;                  // the place the bench last made up (the render thread's)
unsigned long long g_benchAt = 0;    // when it began
unsigned long long g_updatedAt = 0;  // the real frame loop's last Update (a headset session: the bench stands aside)

const char* PlaceName(bodyzones::Item item) {
    switch (item) {
    case bodyzones::Item::Primary: return "the primary (sling)";
    case bodyzones::Item::Secondary: return "the sidearm (right hip)";
    case bodyzones::Item::Knife: return "the knife (left chest)";
    case bodyzones::Item::Gadget1: return "gadget 1 (right shoulder)";
    case bodyzones::Item::Gadget2: return "gadget 2 (left shoulder)";
    default: return "nothing";
    }
}

void Say(const drawrules::Out& o, const gunslots::Slots& s) {
    if (o.event == drawrules::Event::None)
        return;
    const char* name = o.slot >= 0 && o.slot < gunslots::kSlots && s.name[o.slot][0] ? s.name[o.slot] : "";
    switch (o.event) {
    case drawrules::Event::Press:
    case drawrules::Event::Retry:
        Log("Together draw: %s: key %d %s for slot %d %s", PlaceName(o.item), o.key, o.event == drawrules::Event::Retry ? "again (the slot hadn't moved)" : "held",
            o.slot, name);
        break;
    case drawrules::Event::NoSwitch:
        if (o.stayed >= 0)
            Log("Together draw: %s: no switch, the game kept slot %d (%s)", PlaceName(o.item), o.stayed, o.why);
        else
            Log("Together draw: %s: no switch (%s)", PlaceName(o.item), o.why);
        break;
    default:
        Log("Together draw: %s: %s (slot %d %s)", PlaceName(o.item), drawrules::EventName(o.event), o.slot, name);
        break;
    }
}

// A key the game's switch is asked by (Press, Retry); a key not sent ends the wait as no switch.
void PressFor(const drawrules::Out& o, const gunslots::Slots& s) {
    if ((o.event == drawrules::Event::Press || o.event == drawrules::Event::Retry) && !input::SelectKey(o.key)) {
        g_switcher.Reset();
        drawrules::Out no = o;
        no.event = drawrules::Event::NoSwitch;
        no.why = "the key wasn't sent (bf3 not in front, or the grenade launcher's shot under way)";
        Say(no, s);
        hands::DrawAtHand(-1);
        return;
    }
    Say(o, s);
    // (#131: the sling's or the hip's gun in the right hand from the press on, as the game switches)
    if (o.event == drawrules::Event::Press)
        hands::DrawAtHand(o.item == bodyzones::Item::Primary || o.item == bodyzones::Item::Secondary ? o.slot : -1);
    else if (o.event == drawrules::Event::NoSwitch)
        hands::DrawAtHand(-1);
}

}  // namespace

bool On() {
    return togetherpolicy::Current() == togetherpolicy::Mode::kTogether && config::Get().togetherHolsters;
}

bool ClaimsGrip(int side) {
    return On() && (side == 0 || side == 1) && g_claimed[side];
}

// (The zones' last Update, for BodyYaw: a stale yaw is none.)
static unsigned long long g_zonesAt = 0;

bool BodyYaw(float& yaw) {
    if (!On() || !g_zonesAt || !g_zones.BodyKnown() || GetTickCount64() - g_zonesAt > 500)
        return false;
    yaw = g_zones.BodyYaw();
    return true;
}

bool CockpitGrip(int side) {
    return g_cabinGrip[side].own;
}

void Update(const XrPosef& head) {
    if (!On())
        return;
    if (!g_said) {
        g_said = true;
        Log("Together draw: on ([together] holsters 1): a grip pressed at the sling, the right hip, the left chest or a shoulder draws what the kit "
            "carries there by its key (1-4, the knife 6)");
    }
    const unsigned long long now = GetTickCount64();
    g_updatedAt = now;
    gunslots::Slots slots;
    const bool known = posebridge::GunSlots(slots);
    // The waiting draw first: the slot the game reports now. A gun goes into the hand that drew it there (a right-handed body's: the right).
    const drawrules::Out stepped = g_switcher.Step(known, slots, now);
    PressFor(stepped, slots);
    if (stepped.event == drawrules::Event::Switched && (stepped.item == bodyzones::Item::Primary || stepped.item == bodyzones::Item::Secondary))
        hands::SlingDrawOnArrival(1);

    bodyzones::Frame f;
    const bodyzones::Q4 q{head.orientation.x, head.orientation.y, head.orientation.z, head.orientation.w};
    const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    f.headValid = std::isfinite(len) && len > 0.5f;
    if (f.headValid) {
        const bodyzones::Q4 unit{q.x / len, q.y / len, q.z / len, q.w / len};
        f.head = bodyzones::LevelHead({head.position.x, head.position.y, head.position.z}, unit);
        const bodyzones::V3 forward = bodyzones::Rotate(unit, {0.0f, 0.0f, -1.0f});
        f.headYaw = std::atan2(-forward.x, -forward.z);
    }
    // A right-handed body, whichever hand holds the gun's grip a moment: the places never swap sides (bodyzones' leftHanded is the player's, a
    // setting this fork doesn't have yet). The right hand draws from every place, the left from the shoulders.
    constexpr int gun = 1, off = 0;
    XrPosef p{};
    bool pressed[2];
    const bool rides = !cockpit::OwnHands(mountseat::Cockpit());
    for (int side = 0; side < 2; ++side) {
        const bool was = g_held[side];
        g_held[side] = drawrules::GripHeld(was, input::Squeeze(side));
        g_cabinGrip[side].Step(rides, g_held[side]);
        // (#54: a grip a grenade holds is the grenade's: the pin's open-and-close of the gun hand never draws or puts away at a place)
        pressed[side] = g_held[side] && !was && !hands::GrenadeHolds(side);
    }
    // (In a vehicle's cockpit the hands are on its controls: no place on the body is there, drawn from or felt.)
    if (rides) {
        g_claimed[0] = g_claimed[1] = false;
        return;
    }
    f.handValid = input::HandPose(gun, p);
    f.gunHand = {p.position.x, p.position.y, p.position.z};
    f.gunGrip = f.handValid && g_held[gun] && !g_cabinGrip[gun].own && !hands::GrenadeHolds(gun);
    f.offHandValid = input::HandPose(off, p);
    f.offHand = {p.position.x, p.position.y, p.position.z};
    f.offGrip = f.offHandValid && g_held[off] && !g_cabinGrip[off].own && !hands::GrenadeHolds(off);
    f.offBusy = hands::HoldsSomething(off);
    f.leftHanded = false;
    f.size = bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f});
    const bodyzones::Result r = g_zones.Update(f);
    // Stamped only when Update reached the yaw: it returns before it with no hand valid (bodyzones.h), and then the
    // sling falls back to its own FollowYaw instead of a yaw that no longer follows the head (#55 review 2).
    if (f.headValid && (f.handValid || (f.offHandValid && !f.offBusy)))
        g_zonesAt = GetTickCount64();
    // The grip claimed by a press at a place (BF4-VR holsters' claim): the use key's tap on its let-go skips it (hands.cpp). A press elsewhere frees it.
    // A hand coming into a place feels it (drawrules HoverTick): the gun hand at every place, the off hand at the shoulders it may draw from.
    static const unsigned long long since = now;  // (seconds from the first Update: a float of the PC's uptime loses its milliseconds)
    const float seconds = static_cast<float>(now - since) / 1000.0f;
    const int zone[2] = {r.offZone == bodyzones::Item::None ? -1 : static_cast<int>(r.offZone),
                         r.zone == bodyzones::Item::None ? -1 : static_cast<int>(r.zone)};
    for (int side = 0; side < 2; ++side) {
        if (g_hover.Update(side, zone[side], seconds)) {
            input::Buzz(side, drawrules::kHoverAmp, drawrules::kHoverSeconds);
            if (!g_hoverSaid) {
                g_hoverSaid = true;
                Log("Together draw: the %s hand came into %s: a pulse (said once; each place it comes into pulses)", side ? "right" : "left",
                    PlaceName(side ? r.zone : r.offZone));
            }
        }
    }
    if (pressed[gun])
        g_claimed[gun] = r.zone != bodyzones::Item::None;
    if (pressed[off])
        g_claimed[off] = r.offZone != bodyzones::Item::None;
    if (r.draw == bodyzones::Item::None)
        return;
    if (r.draw == bodyzones::Item::Primary || r.draw == bodyzones::Item::Secondary)
        hands::GunAsked();
    // The primary or sidearm let go of hangs at the sling or the hip as the game's weapon still (#67, #95, hands.cpp): a grab there takes it into the gun hand, no key.
    const drawrules::Out o = g_switcher.Request(r.draw, known, slots, hands::GunStowed(), now);
    if (o.event != drawrules::Event::Press)
        hands::DrawAtHand(-1);  // (#131: the draw before replaced, no switch for this one)
    if (o.event == drawrules::Event::TakeIntoHand)
        hands::SlingDraw(gun);
    PressFor(o, slots);
}

void SetBench(int place) {
    const int was = g_benchPlace.exchange(place);
    if (was != place)
        Log("Together draw (bench): %s", place >= 1 && place <= bodyzones::kZones ? "a made-up gun hand to its place, the grip pressed there once (drawtest)"
                                                                                  : "off (drawtest 0)");
}

void Bench() {
    const int place = g_benchPlace.load();
    if (!On())
        return;
    const unsigned long long now = GetTickCount64();
    // A headset session's own frame loop feeds the zones: the bench never drives them over it.
    if (g_updatedAt && now - g_updatedAt < 500)
        return;
    // Nothing without a "drawtest" line, but the wait of the bench's own last draw (3 s: its retry and give-up are within 1.2 s): a draw a headset
    // session left waiting isn't carried on from here (the verifier of 0913801).
    if (place == 0 && g_benchRan == 0 && now - g_benchAt >= 3000)
        return;
    gunslots::Slots slots;
    const bool known = posebridge::GunSlots(slots);
    // The waiting draw goes on to its end (switched, retried, given up) whatever the bench line says now.
    PressFor(g_switcher.Step(known, slots, now), slots);
    if (place != g_benchRan) {
        g_benchRan = place;
        g_benchAt = now;
        g_zones.Reset();  // the body's yaw from the made-up head, not from a session before
    }
    if (place < 1 || place > bodyzones::kZones)
        return;
    // The head 1.6 m up looking along -z, level; the gun hand at the place's centre (the zones' own BodyPoint, sized as the player's height says).
    // 0-0.3 s the hand there, open; 0.3-0.6 s the grip held (the press: the draw); then the hand gone (its tracking lost), so it draws once.
    const unsigned long long t = now - g_benchAt;
    bodyzones::Frame f;
    f.headValid = true;
    f.head = bodyzones::LevelHead({0.0f, 1.6f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f});
    f.headYaw = 0.0f;
    f.size = bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f});
    const bodyzones::Zone& zone = bodyzones::Config{}.zones[place - 1];
    f.handValid = t < 600;
    f.gunHand = bodyzones::BodyPoint(f.head, 0.0f, zone.offset, false, f.size);
    f.gunGrip = f.handValid && t >= 300;
    const bool pressed = f.gunGrip && !g_held[1];
    g_held[1] = f.gunGrip;
    const bodyzones::Result r = g_zones.Update(f);
    if (pressed)
        Log("Together draw (bench): the grip pressed at (%.2f, %.2f, %.2f), %s's place; the zones say %s", f.gunHand.x, f.gunHand.y, f.gunHand.z,
            bodyzones::ItemName(zone.item), bodyzones::ItemName(r.zone));
    if (r.draw != bodyzones::Item::None) {
        const drawrules::Out o = g_switcher.Request(r.draw, known, slots, hands::GunStowed(), now);
        if (o.event != drawrules::Event::Press)
            hands::DrawAtHand(-1);  // (#131: as above)
        if (o.event == drawrules::Event::TakeIntoHand)
            hands::SlingDraw(1);
        PressFor(o, slots);
    }
}

}  // namespace togetherdraw
