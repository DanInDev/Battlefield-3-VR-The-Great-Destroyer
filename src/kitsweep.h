#pragma once

// The kit swept at a life's start (the owner, 2026-12-21: "draw all of our elements in 3D when we spawn in"): every item the together kit hangs on the
// body (the sidearm at the hip, the knife on the left chest, the M67 on the right chest, the gadgets over the shoulders) shows there from the first
// spawn, not only once the player has drawn it.
//
// Why a sweep: the hangs are drawn from the game's own first-person draws of each item, kept while the game draws it (skin.cpp KeepItemDraw,
// gunhost.h), and the game draws an item's first-person mesh only while it is the game's weapon. BF4-VR keeps its knife and grenade the same way
// (src/stereo/extra_mesh.cpp: the item captured the first time it's out, its root hidden for that render). Making the draws from the game's data
// instead (the M67's "Layer 2", docs/research/grenade-hand.md) needs every item's shaders, layout, textures and material constants found in memory,
// none of it known yet. So at a life's start, while the primary is in the hands, the mod selects each item not kept yet by its own key for as long as
// it takes to keep its draws, hidden (skin::SetSweepHidden: drawn writing nothing, never seen where the game holds it), the primary held at the hand
// meanwhile (hands_hangs.inl), then gives the primary back. Kept draws stay through every later life (hands_hangs.inl's g_hangKnown): one sweep a
// run for each kit, and a life that has everything kept sweeps nothing.
//
// Off by default since 2026-12-27 (the owner: having to cycle through the equipment at a spawn "is problematic when you are in-game"): an item shows at its
// body place from the first time the player pulls it out. weapon.txt "kitsweep 1" brings the sweep back.
//
// The rule, engine-free (tools/kitsweeptest.cpp): Step once a frame with what the hands know; it says which key to press now, if any.

#include <algorithm>
#include <cstdint>

namespace kitsweep {

constexpr int kPlaces = 6;                              // skin.h's hang places: 0 the sling (the primary's, never swept), 1 the hip, 2-5 the items
constexpr unsigned long long kPrimaryWaitMs = 4000;     // the primary in the hands this long without its draws kept: swept anyway (nothing held)
constexpr unsigned long long kPlaceMs = 1500;           // an item not kept this long after its first key: left for its first real draw (3 s before
                                                        // #129: items are kept 0.5-0.7 s after their key, a sidearm never kept held the gun 3 s)
constexpr unsigned long long kRepressMs = 900;          // its key again when the game's slot hasn't come (a press between frames, #41's bench)
constexpr unsigned long long kBackMs = 1500;            // the primary's key again till its slot comes, given up after twice this

struct In {
    bool on = false;          // weapon.txt "kitsweep" on, the together holsters on, bf3 in front
    bool life = false;        // a soldier with its slots known
    int current = -1;         // the game's weapon slot now
    int primarySlot = 0;      // the slot given back at the end
    int slot[kPlaces] = {-1, -1, -1, -1, -1, -1};  // each place's slot in this kit (-1: nothing of it there)
    bool kept[kPlaces] = {};  // its draws kept and ready (or taken back from an earlier life)
    bool primaryKept = false; // the primary's draws kept (it can be held at the hand while away)
    unsigned long long pickAt = 0;  // the player's last pick (input::LastPickAt): a pick of their own stops the sweep where it is
    unsigned long long fireAt = 0;  // the trigger last pulled while the fire was held back (input::FireAskedAt): the primary given back at once
    unsigned long long now = 0;     // ms
};

enum class Phase { kIdle, kWaitPrimary, kItem, kBack, kDone };

struct Out {
    int key = 0;          // press this weapon key now (input::SelectKey), 0 none
    int place = -1;       // the place being kept now (its game draws hidden), -1 none
    bool sweeping = false;  // the primary held at the hand; the items' own VR-hand drawing off
    const char* said = nullptr;  // a line for the log, when something changed
    int donePlace = -1;   // the place said is of (kept, or not in time), -1: said is of the sweep
};

// The weapon key that draws a place's item: 2 the sidearm, 6 the knife, 5 the M67, 3 gadget 1 (slots 2-4), 4 gadget 2 (slot 5); 1 the primary.
inline int KeyOf(int place, int slot) {
    switch (place) {
    case 0: return 1;
    case 1: return 2;
    case 2: return 6;
    case 3: return 5;
    case 4: return 3;
    case 5: return 4;
    default: return slot == 0 ? 1 : 0;
    }
}

class Sweep {
public:
    Phase phase() const { return phase_; }
    int place() const { return place_; }

    Out Step(const In& in) {
        Out o;
        if (!in.life) {
            if (phase_ != Phase::kIdle)
                o.said = "no soldier: the next life sweeps again";
            phase_ = Phase::kIdle;
            return o;
        }
        if (!in.on) {
            if (phase_ == Phase::kItem || phase_ == Phase::kBack || phase_ == Phase::kWaitPrimary)
                o.said = "stopped: kitsweep off, the holsters off or bf3 not in front";
            if (phase_ != Phase::kIdle)
                phase_ = Phase::kDone;  // (this life is left as it is; the next sweeps again)
            return o;
        }
        if (phase_ == Phase::kIdle) {
            phase_ = Phase::kWaitPrimary;
            since_ = in.now;
            pickAt_ = in.pickAt;
            fireAt_ = in.fireAt;
            std::fill_n(tried_, kPlaces, false);
        }
        if (phase_ == Phase::kDone)
            return o;
        // (A pick of the player's own: they chose what's in the hands. Left where it is; what's kept stays kept.)
        if (in.pickAt != pickAt_) {
            phase_ = Phase::kDone;
            o.said = "stopped: the player picked a weapon";
            return o;
        }
        if (phase_ == Phase::kWaitPrimary) {
            if (in.current != in.primarySlot || (!in.primaryKept && in.now - since_ < kPrimaryWaitMs))
                return o;
            if (NextPlace(in) < 0) {
                phase_ = Phase::kDone;
                o.said = "nothing to keep: every item of the kit is kept already";
                return o;
            }
            Begin(in, o);
            return o;
        }
        o.sweeping = true;
        // (The trigger pulled mid-sweep: the player wants to shoot. The primary back now; what's not kept waits for its first draw or the next life.)
        if (phase_ == Phase::kItem && in.fireAt != fireAt_) {
            phase_ = Phase::kBack;
            since_ = pressedAt_ = in.now;
            place_ = -1;
            o.key = KeyOf(0, in.primarySlot);
            o.said = "the trigger pulled: the primary given back";
            return o;
        }
        if (phase_ == Phase::kItem) {
            const bool kept = in.kept[place_];
            const bool late = in.now - since_ >= kPlaceMs;
            if (kept || late) {
                tried_[place_] = true;
                o.donePlace = place_;
                o.said = kept ? "kept" : "not kept in time: left for its first draw";
                if (NextPlace(in) >= 0) {
                    Begin(in, o);
                    return o;
                }
                phase_ = Phase::kBack;
                since_ = pressedAt_ = in.now;
                place_ = -1;
                o.key = KeyOf(0, in.primarySlot);
                return o;
            }
            o.place = place_;
            if (in.current != in.slot[place_] && in.now - pressedAt_ >= kRepressMs) {
                pressedAt_ = in.now;
                o.key = KeyOf(place_, in.slot[place_]);
            }
            return o;
        }
        // kBack: the primary's key till its slot comes.
        if (in.current == in.primarySlot || in.now - since_ >= 2 * kBackMs) {
            phase_ = Phase::kDone;
            o.sweeping = false;
            o.said = in.current == in.primarySlot ? "done: the primary back in the hands" : "done: the primary's slot never came back";
            return o;
        }
        if (in.now - pressedAt_ >= kBackMs) {
            pressedAt_ = in.now;
            o.key = KeyOf(0, in.primarySlot);
        }
        return o;
    }

private:
    int NextPlace(const In& in) const {
        for (int p = 1; p < kPlaces; ++p)
            if (!tried_[p] && in.slot[p] >= 0 && !in.kept[p])
                return p;
        return -1;
    }
    void Begin(const In& in, Out& o) {
        place_ = NextPlace(in);
        phase_ = Phase::kItem;
        since_ = pressedAt_ = in.now;
        o.sweeping = true;
        o.place = place_;
        o.key = KeyOf(place_, in.slot[place_]);
        if (!o.said)
            o.said = "keeping";
    }

    Phase phase_ = Phase::kIdle;
    int place_ = -1;
    bool tried_[kPlaces] = {};
    unsigned long long since_ = 0, pressedAt_ = 0, pickAt_ = 0, fireAt_ = 0;
};

}  // namespace kitsweep
