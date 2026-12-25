#pragma once

// The launcher under a rifle by the hand on its grip, on a server (#78). A server's client has no firing state of the launcher's to write to, and the game's own
// switch between the two takes its time there, so unlike the campaign's (input.cpp's M320Shot: selected for the moment of a shot) the launcher is put in the
// hands as its grip is taken, and the rifle back as it's let go of:
//   - a hand on its grip: the launcher wanted (input.cpp's SelectLauncher presses the player's own key for it till it's there);
//   - that hand's trigger: the launcher fires once it's in the hands, a pull made a moment before it was there kept for it; not ready (fired, open): its release;
//   - the trigger of the hand on the rifle's pistol grip never fires the launcher: the rifle's wanted while it's pulled, and it fires as soon as it's back;
//   - let go of: the rifle wanted, a shot under way finished first. A key once pressed lands whatever the hand does since: till then the switch is under way, the
//     rifle's trigger waits, and the launcher is put back as it lands (without it a brush of the grip left the launcher selected under the rifle's trigger).
// A launcher selected with the buttons is left as it was, a hand on its grip or not: that hand's trigger fires it, and let go of it stays selected. Engine-free: tools/underbarreltest.cpp.
namespace launcherhand {

using Ms = unsigned long long;

inline constexpr Ms kPullKept = 1500;    // a pull waits this long for the launcher to come into the hands
inline constexpr Ms kFireMost = 600;     // the fire button held this long at most for its one round
inline constexpr Ms kSwitchMost = 1000;  // a press of the launcher's key may still land this long after (the bench: 0.3 s)
inline constexpr Ms kRifleKept = 700;    // the rifle stays this long after its own trigger's last let go (a burst of single shots isn't cut by switches)

enum class Want { kNone = 0, kLauncher = 1, kRifle = 2 };
enum class Event { kNone, kTaken, kLetGo, kRelease, kEmpty, kWaits, kFires, kFired, kDidnt, kNeverCame, kBack };

struct In {
    Ms now = 0;
    bool carried = false;     // a launcher under slot 0's rifle
    bool selected = false;    // it's the weapon in the hands; else ...
    bool rifle = false;       // ... the rifle is (neither: a gadget, the knife)
    bool onGrip = false;      // a hand on its grip
    bool gripPull = false;    // that hand's trigger freshly pulled
    bool rifleTrigger = false;  // the trigger of the hand on the rifle's pistol grip is pulled
    bool ready = true;        // shut, latched and loaded (m320::FireReady), or its loading isn't by hand
    bool byHand = true;       // its loading is by hand: a pull when it isn't ready is its release
    int loaded = 0;           // its rounds as told
    bool pressed = false;     // the launcher's key was pressed since the last call
};
struct Out {
    Want want = Want::kNone;
    bool fire = false;        // the game's fire button held for the launcher
    bool holdRifle = false;   // the rifle's trigger fires nothing now: the launcher's in the hands by the hand on its grip
    bool release = false;     // the barrel's release pushed
    bool fired = false;       // its round left this frame
    Event event = Event::kNone;
};

struct State {
    bool mine = false;        // the launcher is in the hands (or on its way, or on its way back) by the hand on its grip
    bool was = false;         // onGrip last frame
    bool ours = false;        // put in the hands by its grip, not the buttons: kept through a moment without the slots told, till the rifle's back
    Ms pulledAt = 0, firingAt = 0, rifleAt = 0;
    Ms pressedAt = 0;         // the launcher's key pressed, and the launcher not there yet
    int loadedAtShot = 0;
};

inline Out Step(State& s, const In& in) {
    Out o;
    if (!in.carried || (!in.selected && !in.rifle)) {  // none (a death, another kit), or something else taken in the hands
        const State was = s;
        s = State{};
        s.ours = was.ours;
        if (!in.carried)  // (untold for a moment: what was under way still is)
            s.mine = was.mine, s.pressedAt = was.pressedAt;
        return o;
    }
    if (in.pressed)
        s.pressedAt = in.now ? in.now : 1;
    if (in.selected || (s.pressedAt && in.now - s.pressedAt >= kSwitchMost))
        s.pressedAt = 0;
    const bool taken = in.onGrip && !s.was, letGo = !in.onGrip && s.was;
    s.was = in.onGrip;
    if (in.rifle && !in.onGrip && !s.mine)
        s.ours = false;
    if (taken && (in.rifle || s.ours)) {
        s.mine = s.ours = true;
        o.event = Event::kTaken;
    }
    if (letGo) {
        s.pulledAt = 0;
        if (s.mine)
            o.event = Event::kLetGo;
    }
    if (in.rifleTrigger && s.mine && !s.firingAt)
        s.rifleAt = in.now ? in.now : 1, s.pulledAt = 0;
    else if (s.rifleAt && in.now - s.rifleAt >= kRifleKept)
        s.rifleAt = 0;
    if (in.gripPull && in.onGrip && !s.firingAt && !s.pulledAt) {
        if (in.byHand && !in.ready) {
            o.release = true;
            o.event = Event::kRelease;
        } else if (in.loaded < 1) {
            o.event = Event::kEmpty;
        } else {
            s.pulledAt = in.now ? in.now : 1;
            s.rifleAt = 0;
            o.event = Event::kWaits;
        }
    }
    if (s.pulledAt && !s.firingAt) {
        if (in.selected) {
            s.firingAt = s.pulledAt = in.now ? in.now : 1;
            s.loadedAtShot = in.loaded;
            o.event = Event::kFires;
        } else if (in.now - s.pulledAt >= kPullKept) {
            s.pulledAt = 0;
            o.event = Event::kNeverCame;
        }
    }
    if (s.firingAt) {
        const bool fired = in.loaded < s.loadedAtShot;
        if (fired || !in.selected || in.now - s.firingAt >= kFireMost) {
            o.fired = fired;
            o.event = fired ? Event::kFired : Event::kDidnt;
            s.firingAt = s.pulledAt = 0;
        }
    }
    o.fire = s.firingAt != 0;
    if (s.mine) {
        const bool launcher = s.firingAt || (in.onGrip && !s.rifleAt);
        o.want = launcher ? Want::kLauncher : Want::kRifle;
        if (!in.onGrip && !s.firingAt && in.rifle && !s.pressedAt) {  // (back: nothing more asked)
            s.mine = false;
            s.rifleAt = 0;
            o.want = Want::kNone;
            o.event = Event::kBack;
        }
    }
    o.holdRifle = s.mine && (in.selected || s.pressedAt);
    return o;
}

inline const char* Words(Event e) {
    switch (e) {
    case Event::kTaken: return "a hand on its grip: put in the hands";
    case Event::kLetGo: return "its grip let go of: back to the rifle";
    case Event::kRelease: return "its trigger pulled, not ready to fire: the release pushed";
    case Event::kEmpty: return "its trigger pulled, empty";
    case Event::kWaits: return "its trigger pulled: fires as soon as it's in the hands";
    case Event::kFires: return "in the hands, the fire button pressed";
    case Event::kFired: return "fired";
    case Event::kDidnt: return "didn't fire";
    case Event::kNeverCame: return "never came into the hands: the pull dropped";
    case Event::kBack: return "the rifle back in the hands";
    default: return "";
    }
}

}  // namespace launcherhand
