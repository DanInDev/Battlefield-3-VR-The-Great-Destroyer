#pragma once
// What a fresh pull of the trigger of the hand on the grenade launcher's grip does (input.cpp's UpdateM320Shot, from its idle), on its own so
// tools/m320test.cpp runs it without the game. Its order keeps every approved path: the release first, then the empty launcher (the game's reload),
// then the shot; a hand on the rifle's pistol grip whose trigger fires the rifle fires the grenade with no new test at all. New: the rifle held by the
// launcher's grip alone, by either hand (nobody on its pistol grip), fires its grenade too, while that hand is seen and the rifle drawn on it.
#include <cstdint>

namespace m320pull {

enum class Do : uint8_t { kNone, kRelease, kFire, kDry, kGameReload, kEmpty, kNoPistolGrip, kNotSeen };

struct In {
    bool fresh = false;       // a fresh pull of the trigger of the hand on its grip (or weapon.txt m320shot's)
    int onGrip = -1;          // hands::M320HeldBy(): 0 left, 1 right, -1 none
    bool carried = false;     // ammo::M320Carried()
    bool byHand = false, fireReady = true;  // m320::ByHand(), m320::FireReady()
    int loaded = 0, spare = 0;              // ammo::M320Loaded(), ammo::M320Spare()
    int fireHand = -1;        // hands::FireHand(): whose trigger fires the rifle, -1 none
    int gripHand = -1;        // hands::GripHand(): the hand on the rifle's pistol grip, -1 none (only the words)
    int seen = -1;            // hands::M320GripSeen(): the hand on its grip, placed, the rifle drawn on the hands, last frame
    bool alone = false;       // freehands.txt "m320alone" (its default as launchers.h's switch): the launcher's grip alone fires it
    bool dry = false;         // freehands.txt "m320dry 1": a shot gives only the kick, never the game's grenade
};
struct Out {
    Do act = Do::kNone;
    bool byGripAlone = false;  // nobody on the rifle's pistol grip: the lines say so
};

inline Out Decide(const In& in) {
    Out o;
    if (!in.fresh || in.onGrip < 0 || in.onGrip > 1 || !in.carried)
        return o;
    o.byGripAlone = in.gripHand < 0;
    if (in.byHand && !in.fireReady)
        o.act = Do::kRelease;
    else if (in.loaded < 1)
        o.act = in.spare >= 1 ? Do::kGameReload : Do::kEmpty;
    else if (in.fireHand < 0 && !in.alone)
        o.act = Do::kNoPistolGrip;
    else if (in.fireHand < 0 && in.seen != in.onGrip)
        o.act = Do::kNotSeen;  // that hand not placed, or the gun drawn nowhere: a tracking loss never fires, dry or not
    else
        o.act = in.dry ? Do::kDry : Do::kFire;
    return o;
}

}  // namespace m320pull
