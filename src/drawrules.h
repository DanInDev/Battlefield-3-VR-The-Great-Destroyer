#pragma once

// Drawing by hand in together mode (issue #57; the owner's layout of 2026-12-02, BF4-VR's): a grip pressed at a place on the body (bodyzones.h)
// draws what the together kit carries there, through the game's own switch by its key, checked against the slot the game then reports. Worked out on
// its own so tools/drawrulestest.cpp runs it without the game: no game calls, no logs, header only. togetherdraw.cpp calls it (from the start of
// hands::Update) in together mode only, with bf3vr.ini [together] holsters = 1 (default 0: nothing changes).
//
// Ported from BF4-VR (..\..\bf4-vr): src/weapon/weapon_swap.* (the draw is the slot's key; checked after 0.6 s against the game's slot; one retry;
// then "no switch"; the weapon already in hand skipped). The press-not-carry rule and draw_for are bodyzones.h's (#56).
//
// The together kit's slots as the client Lua tells them (gunslots.h, #30) and #28/#44's bench (docs/research/mp-loadouts.md): 0 the primary, 1 the
// sidearm, 2 the Engineer's launcher and the Recon's gadget 1, 4 the Assault's and the Support's gadget 1, 5 every gadget 2, 6 the grenade, 7 the
// knife. Keys (#44's bench, our server, the default keys): 1 slot 0, 2 slot 1, 3 gadget 1, 4 gadget 2; #41's bench: 5 the grenade (slot 6), 6 the knife
// (slot 7), 7 and 8 nothing. The grenade isn't drawn from a place: the off hand takes it (#54).

#include "bodyzones.h"
#include "gunslots.h"

namespace drawrules {

using bodyzones::Item;

// The slot an item is drawn from in this kit: -1 when the kit has nothing there.
inline int SlotFor(Item item, const gunslots::Slots& s) {
    const auto has = [&](int k) { return k >= 0 && k < gunslots::kSlots && s.name[k][0] != 0; };
    switch (item) {
    case Item::Primary: return has(0) ? 0 : -1;
    case Item::Secondary: return has(1) ? 1 : -1;
    case Item::Gadget1:  // the Engineer's and the Recon's in 2, the Assault's and the Support's in 4 (3 for a kit the bench hasn't seen); the lowest
                         // filled, as the game's key 3 goes to the first gadget slot it has (#44's bench: 2 for the Engineer, 4 for the Assault)
        for (int k = 2; k <= 4; ++k)
            if (has(k))
                return k;
        return -1;
    case Item::Gadget2: return has(5) ? 5 : -1;
    case Item::Knife: return has(7) ? 7 : -1;
    case Item::None: return -1;
    }
    return -1;
}

// The game's key for an item (the number key). Multiplayer's defaults as the bench found them (#41, 2026-12-03, US Support, each key read back on
// the server): 1 the primary, 2 the sidearm, 3 gadget 1, 4 gadget 2, 5 the M67 grenade held, 6 the knife (7, 8 nothing).
inline int KeyFor(Item item) {
    switch (item) {
    case Item::Primary: return 1;
    case Item::Secondary: return 2;
    case Item::Gadget1: return 3;
    case Item::Gadget2: return 4;
    case Item::Knife: return 6;
    default: return 0;
    }
}

// The grip as a press: past 0.6 it's held, under 0.4 let go (holster.h's draw: a squeeze crossing 0.6 from under 0.4).
inline bool GripHeld(bool was, float squeeze) { return was ? squeeze > 0.4f : squeeze >= 0.6f; }

// A gun let go of in together mode with holsters on: the primary goes to the sling, not to the floor (BF4-VR #38: where a let-go rifle hangs). The
// gun hanging there is drawn by #55's hosting (#61); hands.cpp makes the grasp put it away (kStowed) for this, #67.
inline bool ToSling(bool together, bool holstersOn, int slotInHand) { return together && holstersOn && slotInHand == 0; }
// The sidearm alike goes to the right hip (#95; BF4-VR #171: a released pistol goes to the hip). Gadgets, the knife and grenades keep their own ways.
inline bool ToHip(bool together, bool holstersOn, int slotInHand) { return together && holstersOn && slotInHand == 1; }
// Either: a let-go of this slot is put away at its place, never dropped.
inline bool PutAway(bool together, bool holstersOn, int slotInHand) {
    return ToSling(together, holstersOn, slotInHand) || ToHip(together, holstersOn, slotInHand);
}

inline constexpr unsigned long long kCheckMs = 600;   // the game's slot looked at this long after the key (BF4-VR: switches land within 0.25 s)
inline constexpr unsigned long long kGiveUpMs = 1200;  // after the one retry, given up

enum class Event {
    None,
    Press,          // press key now (the game's switch)
    Retry,          // the slot hadn't moved at kCheckMs: press key once more
    Switched,       // the game reports slot as in the hands
    TakeIntoHand,   // the item is the game's weapon already, hanging on the sling: into the hand at once, no key
    AlreadyInHand,  // the item is the game's weapon already, in the hand: nothing
    NoSwitch,       // given up, or nothing to draw: why says it
};

struct Out {
    Event event = Event::None;
    Item item = Item::None;
    int slot = -1;  // the slot asked for
    int key = 0;    // the key to press (Press, Retry)
    int stayed = -1;  // NoSwitch after a wait: the slot the game kept
    const char* why = "";
};

class Switcher {
public:
    // A grip pressed at a place (bodyzones' draw). slotsKnown: the client Lua told the slots lately (posebridge::GunSlots). onSling: the game's
    // weapon is hanging on the sling, not in a hand. A request while one waits replaces it.
    Out Request(Item item, bool slotsKnown, const gunslots::Slots& s, bool onSling, unsigned long long now) {
        waiting_ = false;
        Out o;
        o.item = item;
        if (item == Item::None)
            return o;
        if (!slotsKnown) {
            o.event = Event::NoSwitch;
            o.why = "the soldier's slots aren't told (no server mod asking lately)";
            return o;
        }
        o.slot = SlotFor(item, s);
        if (o.slot < 0) {
            o.event = Event::NoSwitch;
            o.why = "this kit carries nothing there";
            return o;
        }
        if (s.current == o.slot) {
            const bodyzones::Draw d = bodyzones::DrawFor(true, onSling);
            o.event = d == bodyzones::Draw::TakeIntoHand ? Event::TakeIntoHand : Event::AlreadyInHand;
            return o;
        }
        o.key = KeyFor(item);
        if (!o.key) {
            o.event = Event::NoSwitch;
            o.why = "no key known for it";
            return o;
        }
        waiting_ = true;
        retried_ = false;
        item_ = item, slot_ = o.slot, key_ = o.key, at_ = now;
        o.event = Event::Press;
        return o;
    }

    // Every frame: what the waiting draw comes to.
    Out Step(bool slotsKnown, const gunslots::Slots& s, unsigned long long now) {
        Out o;
        if (!waiting_)
            return o;
        o.item = item_, o.slot = slot_;
        if (slotsKnown && s.current == slot_) {
            waiting_ = false;
            o.event = Event::Switched;
            return o;
        }
        const unsigned long long waited = now - at_;
        if (!retried_ && waited >= kCheckMs) {
            retried_ = true;
            o.event = Event::Retry;
            o.key = key_;
            return o;
        }
        if (retried_ && waited >= kGiveUpMs) {
            waiting_ = false;
            o.event = Event::NoSwitch;
            o.stayed = slotsKnown ? s.current : -1;
            o.why = slotsKnown ? "the game's slot didn't move (a sprint, a vehicle, a reload, an empty gadget?)" : "the slots stopped being told";
            return o;
        }
        return o;
    }

    bool Waiting() const { return waiting_; }
    void Reset() { waiting_ = false; }

private:
    bool waiting_ = false, retried_ = false;
    Item item_ = Item::None;
    int slot_ = -1, key_ = 0;
    unsigned long long at_ = 0;
};

// The hover tick (the owner, 2026-12-04: "the controller vibration is super important, also for knowing when your hand is over a grab zone
// on your body"; then "perhaps tune up the buzz on hovering a holster"): a pulse in a hand each time it comes into a body place, none while it
// stays or as it leaves. A hand wobbling on a place's edge ticks once: the same place ticks again only after the hand was out of every place
// kHoverRearm seconds; another place ticks at once. Twice the campaign holsters' tick (holster.h kTickAmp 0.25), as long as a pulse may be felt
// over Steam Link (input.h kBuzzMinDefault 50 ms).
inline constexpr float kHoverAmp = 0.6f, kHoverSeconds = 0.05f, kHoverRearm = 0.25f;

class HoverTick {
public:
    // zone: the hand's place this frame (-1 none); now in seconds. True: pulse that hand now.
    bool Update(int side, int zone, float now) {
        if (side < 0 || side > 1)
            return false;
        Hand& h = hand_[side];
        if (zone < 0) {
            if (h.in >= 0)
                h.leftAt = now;
            h.in = -1;
            return false;
        }
        const bool entered = zone != h.in;
        h.in = zone;
        if (!entered || (zone == h.ticked && now - h.leftAt < kHoverRearm))
            return false;
        h.ticked = zone;
        return true;
    }
    void Reset() { hand_[0] = hand_[1] = Hand{}; }

private:
    struct Hand {
        int in = -1, ticked = -1;
        float leftAt = -1e9f;
    };
    Hand hand_[2];
};

inline const char* EventName(Event e) {
    switch (e) {
    case Event::None: return "none";
    case Event::Press: return "press";
    case Event::Retry: return "retry";
    case Event::Switched: return "switched";
    case Event::TakeIntoHand: return "into the hand";
    case Event::AlreadyInHand: return "already in the hand";
    case Event::NoSwitch: return "no switch";
    }
    return "?";
}

}  // namespace drawrules
