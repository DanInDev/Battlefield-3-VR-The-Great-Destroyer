// Drawing by hand on a server (issue #57): togetherdraw.h says what it is. The rules are drawrules.h's and bodyzones.h's (tools/drawrulestest,
// tools/bodyzonetest); this file only feeds them the head, the controllers and the told slots, presses the keys and says what happened.

#include "togetherdraw.h"

#include <cmath>

#include "bodyzones.h"
#include "config.h"
#include "drawrules.h"
#include "gunslots.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "posebridge.h"
#include "togetherpolicy.h"

#include <windows.h>

namespace togetherdraw {
namespace {

bodyzones::Zones g_zones;
drawrules::Switcher g_switcher;
bool g_held[2] = {};     // each hand's grip as a press (drawrules::GripHeld)
bool g_claimed[2] = {};  // each hand's last press began at a place (ClaimsGrip)
bool g_said = false;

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
        return;
    }
    Say(o, s);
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

void Update(const XrPosef& head) {
    if (!On())
        return;
    if (!g_said) {
        g_said = true;
        Log("Together draw: on ([together] holsters 1): a grip pressed at the sling, the right hip, the left chest or a shoulder draws what the kit "
            "carries there by its key (keys 1-4; the knife's not known yet)");
    }
    const unsigned long long now = GetTickCount64();
    gunslots::Slots slots;
    const bool known = posebridge::GunSlots(slots);
    // The waiting draw first: the slot the game reports now.
    PressFor(g_switcher.Step(known, slots, now), slots);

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
    for (int side = 0; side < 2; ++side) {
        const bool was = g_held[side];
        g_held[side] = drawrules::GripHeld(was, input::Squeeze(side));
        pressed[side] = g_held[side] && !was;
    }
    f.handValid = input::HandPose(gun, p);
    f.gunHand = {p.position.x, p.position.y, p.position.z};
    f.gunGrip = f.handValid && g_held[gun];
    f.offHandValid = input::HandPose(off, p);
    f.offHand = {p.position.x, p.position.y, p.position.z};
    f.offGrip = f.offHandValid && g_held[off];
    f.offBusy = hands::HoldsSomething(off);
    f.leftHanded = false;
    f.size = bodyzones::SizeFor({config::Get().togetherHeight, 0.0f, 0.0f});
    const bodyzones::Result r = g_zones.Update(f);
    // Stamped only when Update reached the yaw: it returns before it with no hand valid (bodyzones.h), and then the
    // sling falls back to its own FollowYaw instead of a yaw that no longer follows the head (#55 review 2).
    if (f.headValid && (f.handValid || (f.offHandValid && !f.offBusy)))
        g_zonesAt = GetTickCount64();
    // The grip claimed by a press at a place (BF4-VR holsters' claim): the use key's tap on its let-go skips it (hands.cpp). A press elsewhere frees it.
    if (pressed[gun])
        g_claimed[gun] = r.zone != bodyzones::Item::None;
    if (pressed[off])
        g_claimed[off] = r.offZone != bodyzones::Item::None;
    if (r.draw == bodyzones::Item::None)
        return;
    // Nothing hangs on the sling or the hip yet: a weapon let go of stays the game's current one, so its own place answers "already in the hand".
    PressFor(g_switcher.Request(r.draw, known, slots, false, now), slots);
}

}  // namespace togetherdraw
