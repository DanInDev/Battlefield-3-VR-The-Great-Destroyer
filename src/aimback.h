#pragma once
// The aim and the view right again the instant a scene ends (weapon.txt "aimback 0/1", 1 the default and with no line). docs/research/aim-back.md.
//
// The look angles were found by search: every scene, load and new soldier lost them, and the search (a walk through memory, a nudge proved on the game's
// camera) had them back in 1.3 s at the middle of the 311 times in the logs of 2026-12, 4.3 s at the ninth of ten, 60 s at the worst. The game keeps them
// in one place that can be walked to from the player's soldier each frame, nothing searched and nothing nudged (bf3.exe's own code, read in both builds):
//   soldier +0x35C  its weapons component; +0xB8 of that the soldier again; +0xBC, +0xC0 its weapons (begin, end of the pointers); the one in hand by number,
//                   the word at +4 of what +0xD4 points to (+0xD8 with bit 4 of the byte at +0xD); +0x390 whose the look is: 0 the player's, 1 turned toward
//                   a transform of the game's, 2 set to it at each of the game's ticks (a scripted moment)
//   weapon  +0x144  its aiming simulation: +0 its data, +4 a word pointing at the soldier's pointer, +8 the look slot
//   slot    +0      the data's word at +0x10; +4 what it's attached to (the look relative to that while its word at +0x20 isn't 0: a vehicle); +0xC yaw, +0x18 pitch
// At each tick the held weapon's simulation reads its slot and every other weapon's is made a copy of it: the "row of slots" the search finds, all of them
// written as before. Every link is checked at each walk, so an address of a freed or another soldier's weapon is never written.
//
// Header only, no call of the game's: aim.cpp (the walk, each frame), xr_runtime.cpp (LookHold) and camera.cpp (SceneEnd) run it, tools/aimbacktest.cpp
// checks it.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace aimback {

// THE default, with no line in weapon.txt and with no weapon.txt. On since 2026-12-22: five of five scene ends in the running game had the aim back 16 to 47 ms
// after the scene (Comrades: the lobby's street doors, the archway), 1.2 and 2.4 s with the search; the owner's own play of 2026-12-17 1.3 s at the middle, 10 at the worst.
// "sceneends 0" puts it back with the rest (sceneends.h).
inline constexpr bool kOnByDefault = true;

constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kDeg = kTwoPi / 360.0f;
inline float Gap(float to, float from) {  // the shortest way, radians
    return std::remainder(to - from, kTwoPi);
}

// ---- weapon.txt ----
// 0 off, 1 on, 2 a test: the search as before, the walk only read beside it and compared (aim.cpp logs whether both give the same slot).
inline std::atomic<int> g_word{kOnByDefault ? 1 : 0};
inline bool On() {
    return g_word.load(std::memory_order_relaxed) == 1;
}
// The reader's one call at each read, before its lines are split (text null: no file): "aimback" alone 1, its line blanked so no other word sees it. Returns
// the word before.
inline int ReadWord(char* text) {
    const auto word = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
    int value = kOnByDefault ? 1 : 0;
    for (char* at = text; at && (at = std::strstr(at, "aimback")) != nullptr;) {
        if ((at != text && word(at[-1])) || word(at[7])) {
            at += 7;
            continue;
        }
        const char* p = at + 7;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p >= '0' && *p <= '2' && !word(p[1]))
            value = *p - '0';
        else if (*p == '\r' || *p == '\n' || !*p)
            value = 1;
        while (at != text && at[-1] != '\n')
            --at;
        for (; *at && *at != '\n'; ++at)
            *at = ' ';
    }
    return g_word.exchange(value);
}

// ---- The walk ----
constexpr uint32_t kComponent = 0x35C, kOwnerSoldier = 0xB8, kSwitchBits = 0xD, kForced = 0x390, kSim = 0x144;
constexpr int kMostWeapons = 24, kMostOthers = 8;

enum class Why : uint8_t {
    kFound,
    kNoSoldier,
    kNoWeapons,   // no weapons component, or not this soldier's (a vehicle, a soldier being made or taken down)
    kNoneInHand,  // no weapon in hand yet, or its place in the list empty
    kNoAim,       // the weapon in hand has no aiming of its own
    kNotOurs,     // a link that doesn't point back
    kNotSet,      // both angles exactly 0: a soldier just made
    kAttached,    // on a vehicle: the look is relative to it, found as before
    kNoAngles,    // no angles there
};
inline const char* Say(Why w) {
    static const char* const kSay[] = {"found", "no soldier", "no weapons of this soldier's", "no weapon in hand", "the weapon in hand has no aiming of its own",
                                       "a link of the weapon's aiming isn't this soldier's", "its angles not set yet", "on a vehicle: the look relative to it",
                                       "no angles there"};
    return kSay[static_cast<int>(w)];
}

struct Place {
    Why why = Why::kNoSoldier;
    uintptr_t weapon = 0;  // in hand
    uintptr_t yaw = 0;     // where its slot's yaw lies, the pitch 0xC on
    float atYaw = 0.0f, atPitch = 0.0f;
    uint32_t forced = 0;  // 0 the player's, 1 or 2 the game's
    uintptr_t on = 0;     // kAttached: what the look is relative to
    int number = -1;      // the weapon in hand's place in the list
    int others = 0;       // the other weapons' slots' yaws, and their places in the list
    uintptr_t other[kMostOthers] = {};
    int otherNumber[kMostOthers] = {};
    // Whose slot at is: the place in the list, -1 none of these.
    int NumberOf(uintptr_t at) const {
        if (at && at == yaw)
            return number;
        for (int n = 0; n < others; ++n)
            if (other[n] == at)
                return otherNumber[n];
        return -1;
    }
};

// One weapon's slot: read(address, out, bytes) false where nothing can be read.
template <class Read>
Why SlotOf(uintptr_t weapon, uintptr_t soldier, uintptr_t& at, float& yaw, float& pitch, Read&& read, uintptr_t* on = nullptr) {
    uint32_t sim = 0, s[3] = {}, owner = 0, data = 0, slot[7] = {};
    if (!read(weapon + kSim, &sim, 4) || !sim)
        return Why::kNoAim;
    if (!read(sim, s, sizeof(s)) || !s[0] || !s[1] || !s[2] || !read(s[1], &owner, 4) || owner != soldier || !read(s[0] + 0x10, &data, 4) ||
        !read(s[2], slot, sizeof(slot)) || slot[0] != data)
        return Why::kNotOurs;
    uint32_t attached = 0;
    if (slot[1] && !read(slot[1] + 0x20, &attached, 4))
        return Why::kAttached;
    std::memcpy(&yaw, &slot[3], 4);
    std::memcpy(&pitch, &slot[6], 4);
    // (The game keeps the yaw within a turn, the pitch within a quarter.)
    if (!std::isfinite(yaw) || !std::isfinite(pitch) || std::fabs(yaw) > 2.0f * kTwoPi || std::fabs(pitch) > 1.6f)
        return attached ? Why::kAttached : Why::kNoAngles;
    at = s[2] + 0xC;
    if (attached && on)
        *on = slot[1];
    return attached ? Why::kAttached : Why::kFound;
}

template <class Read>
Place Walk(uintptr_t soldier, Read&& read) {
    Place p;
    if (!soldier)
        return p;
    p.why = Why::kNoWeapons;
    uint32_t component = 0, c[9] = {};  // (+0xB8 to +0xDB)
    uint8_t bits = 0;
    if (!read(soldier + kComponent, &component, 4) || !component || !read(component + kOwnerSoldier, c, sizeof(c)) || c[0] != soldier ||
        !read(component + kSwitchBits, &bits, 1) || !read(component + kForced, &p.forced, 4))
        return p;
    p.why = Why::kNoneInHand;
    const uint32_t begin = c[1], end = c[2], which = (bits & 4) ? c[8] : c[7];
    uint32_t number = 0, weapons[kMostWeapons] = {};
    if (!begin || end <= begin || ((end - begin) & 3) || end - begin > sizeof(weapons) || !which || !read(which + 4, &number, 4))
        return p;
    const uint32_t count = (end - begin) / 4;
    if (number >= count || !read(begin, weapons, end - begin) || !weapons[number])
        return p;
    p.weapon = weapons[number];
    p.number = static_cast<int>(number);
    p.why = SlotOf(p.weapon, soldier, p.yaw, p.atYaw, p.atPitch, read, &p.on);
    const Why kind = p.why;
    if (kind != Why::kFound && !p.yaw)  // (kAttached with its slot: the others' like it too, for Ride)
        return p;
    if (kind == Why::kFound && p.atYaw == 0.0f && p.atPitch == 0.0f)
        p.why = Why::kNotSet;
    for (uint32_t k = 0; k < count && p.others < kMostOthers; ++k) {
        uintptr_t at = 0;
        float yaw = 0.0f, pitch = 0.0f;
        if (k == number || !weapons[k] || SlotOf(weapons[k], soldier, at, yaw, pitch, read) != kind || !at || at == p.yaw)
            continue;
        bool known = false;
        for (int n = 0; n < p.others; ++n)
            known = known || p.other[n] == at;
        if (!known) {
            p.otherNumber[p.others] = static_cast<int>(k);
            p.other[p.others++] = at;
        }
    }
    return p;
}

// What the walk costs, for the log: said once each kSaidOf walks have been timed, the first time and then an hour of play apart.
struct Cost {
    static constexpr uint32_t kSaidOf = 1000;
    static constexpr uint64_t kSaidEvery = 3600000;
    uint32_t count = 0;
    double sum = 0.0, most = 0.0;  // microseconds
    uint64_t saidAt = 0;
    bool Note(double us, uint64_t now) {  // true: say sum / count and most now, then Said
        if (saidAt && now - saidAt < kSaidEvery)
            return false;
        ++count;
        sum += us;
        most = us > most ? us : most;
        return count >= kSaidOf;
    }
    void Said(uint64_t now) {
        *this = Cost{};
        saidAt = now ? now : 1;
    }
};

// ---- Each frame of play: whether the walk's slot is the look ----
constexpr uint64_t kYoung = 1500;       // ms a soldier is new: the game may still set where he faces (a load)
constexpr uint64_t kYoungCamera = 300;  // ms a new soldier's slot waits for the game's camera to agree with it
constexpr uint64_t kOffMost = 2000, kOffMostAt4 = 4000;  // ms the game's camera may stay off the look written before the walk isn't believed
constexpr float kOff = 0.35f;                            // ... by this much (radians; the camera is a tick behind a turning hand)
constexpr uint64_t kWaitMost = 3000;    // ms of play with no weapon in hand yet (a load, a scene that gives him one) before the search is asked, as before
constexpr uint64_t kSwitch = 400;       // ms after another weapon came into his hands: a jump of the look then to what its slot had is the slot's, not a scene's turn ...
constexpr float kSwitchSame = 0.02f;    // ... within this of it (radians: Follow::SwitchJump)
constexpr uint64_t kQuiet = 150;        // ms (four or five of the game's ticks) the look left alone after a scripted turn the game held it in: then the head aims (1.5 s before)
constexpr uint64_t kHeldBefore = 500;   // ms before a scripted turn is noticed the game's hold of the look (+0x390) still counts as that turn's

struct Now {
    uint64_t now = 0;
    uintptr_t soldier = 0;
    unsigned serial = 0;  // god::SoldierSerial
    bool lookedLast = false;
    bool haveCamera = false;  // the game's weapon camera, fresh
    float cameraYaw = 0.0f, cameraPitch = 0.0f;
    bool wrote = false;  // a look written last frame, no scripted moment, no hand-over: the camera should be on it
    float wroteYaw = 0.0f, wrotePitch = 0.0f;
    bool at4 = false;
};
enum class Go : uint8_t {
    kSearch,  // as before
    kWait,    // nothing written yet, no search asked for
    kTake,    // the walk's slot is the look
};
struct Follow {
    bool taken = false;      // last frame's look was the walk's
    bool first = false;      // ... from this frame on
    bool newFacing = false;  // a new soldier while the look went on (a load): where the game faces him, not where the picture was
    bool disbelieved = false;  // the game's camera never followed: the search has it till the next scene or soldier
    bool disbelievedNow = false;
    uint32_t forced = 0;
    uint64_t forcedAt = 0;  // the game's hold last seen
    bool turnHeld = false;  // ... seen in this scripted turn
    uintptr_t soldier = 0;
    unsigned serial = 0;
    uint64_t bornAt = 0, offSince = 0, waitSince = 0, sceneAt = 0;
    bool born = false;
    uintptr_t weapon = 0;  // in hand at the last frame taken, and when it last came there from another
    uint64_t switchedAt = 0;
    float switchedYaw = 0.0f;      // ... and the look its slot had then

    // Every frame of a scene or a seat.
    void Scene(uint64_t now) {
        taken = first = disbelieved = false;
        offSince = waitSince = 0;
        sceneAt = now;
    }
    // A scripted turn noticed (aim.cpp's g_scripted), before or after the hold is read.
    void TurnBegins(uint64_t now) {
        turnHeld = forced != 0 || (forcedAt && now - forcedAt < kHeldBefore);
    }
    bool Young(uint64_t now) const {
        return born && now - bornAt < kYoung;
    }
    bool Switched(uint64_t now) const {
        return taken && !forced && switchedAt && now - switchedAt < kSwitch;
    }
    // The look at yaw, not where it was written: the change of weapons' own within kSwitch of it, back at what the new slot had then (a tick of the game's may put it
    // there again). Any other is the game's own turn, a scene's begun just then among them.
    bool SwitchJump(float yaw, uint64_t now) const {
        return Switched(now) && std::fabs(Gap(yaw, switchedYaw)) <= kSwitchSame;
    }
    Go Step(const Place& place, const Now& n) {
        first = newFacing = disbelievedNow = false;
        // (Both angles exactly 0 is a soldier just made. One a while in the world with the game's camera there too does look that way: a script's, a level look north.)
        Place p = place;
        if (p.why == Why::kNotSet && soldier == n.soldier && !Young(n.now) && n.haveCamera && std::fabs(Gap(n.cameraYaw, 0.0f)) < 0.2f && std::fabs(n.cameraPitch) < 0.2f)
            p.why = Why::kFound;
        // Another soldier. (His serial is counted a moment after his pointer changes: not a second one.)
        if (n.soldier != soldier || (n.serial != serial && !(born && n.now - bornAt < 2000))) {
            newBorn = had && n.lookedLast;
            born = true;
            bornAt = n.now;
            taken = disbelieved = false;
            offSince = waitSince = 0;
        }
        soldier = n.soldier;
        serial = n.serial;
        had = had || soldier != 0;
        forced = p.why == Why::kFound ? p.forced : 0;
        if (forced)
            forcedAt = n.now, turnHeld = true;
        if (disbelieved)
            return Go::kSearch;
        if (p.why != Why::kFound) {
            taken = false;
            offSince = 0;
            // Nothing in his hands yet: a moment more is all it takes, and a search meanwhile finds nothing.
            if (p.why != Why::kNoneInHand && p.why != Why::kNotSet)
                return Go::kSearch;
            if (!waitSince)
                waitSince = n.now;
            return n.now - waitSince < kWaitMost ? Go::kWait : Go::kSearch;
        }
        waitSince = 0;
        // A soldier just made: his slot once the game's camera has been built from it (kYoungCamera at most).
        if (!taken && Young(n.now) && n.now - bornAt < kYoungCamera &&
            !(n.haveCamera && std::fabs(Gap(n.cameraYaw, p.atYaw)) < 0.2f && std::fabs(n.cameraPitch - p.atPitch) < 0.2f))
            return Go::kWait;
        // The game's camera goes where the look is written: if it never does, the walk is wrong here.
        const bool off = taken && n.wrote && n.haveCamera && !forced &&
                         (std::fabs(Gap(n.cameraYaw, n.wroteYaw)) > kOff || std::fabs(n.cameraPitch - n.wrotePitch) > kOff);
        if (!off)
            offSince = 0;
        else if (!offSince)
            offSince = n.now;
        else if (n.now - offSince >= (n.at4 ? kOffMostAt4 : kOffMost)) {
            taken = false;
            offSince = 0;
            disbelieved = disbelievedNow = true;
            return Go::kSearch;
        }
        if (taken && weapon && p.weapon != weapon)
            switchedAt = n.now, switchedYaw = p.atYaw;
        weapon = p.weapon;
        if (!taken) {
            first = taken = true;
            switchedAt = 0;
            newFacing = newBorn && n.now - bornAt < kYoungCamera + 200;  // (later the mouse has steered it: from the picture)
            newBorn = false;
        }
        return Go::kTake;
    }

  private:
    bool newBorn = false, had = false;
};

// ---- On something that moves (a train's roof, a ride with his own gun in his hands) ----
// The look there is relative to it: found as before, by the search, its turn told by the game's camera (aim.cpp's g_yawOffset). But the slot is the one walked to
// all the same: handed to what checks a found look once for each soldier, scene and thing he's on, the camera's pitch the slot's own, instead of a search first
// (2.1 s at the middle on foot). Not followed by the camera, it's let go within a second as any found one, and searched for.
struct Ride {
    static constexpr float kPitch = 0.12f;  // radians: as near as a found look must stay
    uintptr_t soldier = 0, on = 0;
    uint64_t since = 0;
    // held: a look is held already, or a search under way. take: this slot is the look from the next frame on (nothing written in this one: kWait).
    Go Step(const Place& p, bool held, const Now& n, bool& take) {
        take = false;
        if (p.why != Why::kAttached || !p.yaw || held || (n.soldier == soldier && p.on == on)) {
            since = 0;
            return Go::kSearch;
        }
        if (!since)
            since = n.now ? n.now : 1;
        take = n.haveCamera && std::fabs(n.cameraPitch - p.atPitch) < kPitch;
        if (!take && n.now - since < kYoungCamera)
            return Go::kWait;  // (the camera of the first pictures after a scene is a tick behind)
        soldier = n.soldier, on = p.on, since = 0;
        return take ? Go::kWait : Go::kSearch;
    }
    void Scene() { *this = Ride{}; }
};

// How long the game must have left the look alone for a scripted moment to be over: kQuiet where the walk saw the game hold the look in it and let it go
// (+0x390 not 0, then 0). The time before (1.5 s) without the walk, while the game still holds it, in a turn made without that hold (nothing then tells a
// pause between two of its moves from its end: such turns ran for seconds, 2026-12-03 01:39:02) and while a fist fight runs (made of turns with moments
// between them: the head must not have the look there, nor the bare hands come up).
inline uint64_t Quiet(const Follow& f, uint64_t before, bool fight = false) {
    return f.taken && f.turnHeld && !f.forced && !fight ? kQuiet : before;
}

// ---- The picture's body held where no look is written (xr_runtime.cpp) ----
// Outside a scene, a seat and a scripted moment, a frame that writes no look (mouse aim without a fresh weapon camera, a slot not there yet) left its picture to
// the game's camera with the last yaw taken out: turned off its place by whatever that camera did since ("1 of the last second's 46 pictures turned from the
// game camera's own yaw, not the aim's (2 hand-overs)", the alley before Vladimir's death), and the look went on from there. Held instead: the body as it was
// with the stick's turn. kHoldMost at most, and never past a new soldier (a load: his own facing).
constexpr uint64_t kHoldMost = 1000;
struct LookHold {
    uint64_t since = 0;
    uintptr_t soldier = 0;
    bool Step(bool play, bool look, bool wasLook, bool haveBody, uintptr_t who, uint64_t now) {
        if (look || !play || !haveBody || !(wasLook || since)) {
            since = 0;
            soldier = look ? who : 0;
            return false;
        }
        if (!since)
            since = now ? now : 1;
        return who == soldier && who && now - since < kHoldMost;
    }
};

// ---- The first pictures of the player's camera after a scene's (camera.cpp's TurnToHead) ----
// Whether a scene is over is known a picture late, so its first picture from the player's camera takes the scene's straight ahead out of a camera that may
// face elsewhere (the soldier's own facing, the game still turning him): the view jumped by the difference and the look went on from there. Held: that picture
// and any after it with no look shown at the scene's last body. A cut (the camera somewhere else, or turned past kCutTurn) shows the game's own facing.
constexpr float kCutTurn = 60.0f * kDeg, kCutMove = 1.5f;  // metres
constexpr uint64_t kSceneFresh = 250;                      // ms since the last picture
constexpr uint64_t kStallMost = 1000;                      // ... with it no more than kStallBuilds builds back: the game stalled there (streaming), nothing shown between
constexpr uint32_t kStallBuilds = 3;
inline bool Fresh(uint32_t builds, uint64_t ms) {
    return ms <= kSceneFresh || (builds <= kStallBuilds && ms <= kStallMost);
}
constexpr uint64_t kSceneHeldMost = 500;                   // ms so held, the camera's own turns meanwhile not shown
struct SceneEnd {
    bool have = false, held = false;  // a scene's picture last; the pictures held since
    float body = 0.0f, place[3] = {};
    uint32_t build = 0;
    uint64_t at = 0;
    // What was decided at this end, for the log: 0 nothing, 1 held, 2 a cut, 3 the scene's last picture too old, 4 in a vehicle's seat. turn, move: how far the
    // camera came back from the scene's; gap: ms after its last picture.
    int said = 0;
    float turn = 0.0f, move = 0.0f;
    uint64_t gap = 0;

    // A scripted camera as shown: its body (its level yaw and the yaw taken out).
    void Scripted(uint32_t thisBuild, float shownBody, const float* where, uint64_t now) {
        have = std::isfinite(shownBody);
        held = false;
        body = shownBody;
        std::memcpy(place, where, sizeof(place));
        build = thisBuild;
        at = now;
    }
    // The player's camera about to be turned: the yaw to take out of it (controllerYaw, as published, unless held). seat: in a vehicle's seat, never held (no look
    // may be written there to take the view on from it: the picture then kept what was held for good, the vehicle's forward off the player's).
    float Player(uint32_t thisBuild, float cameraYaw, const float* where, float controllerYaw, bool haveLook, uint64_t now, bool seat = false) {
        said = 0;
        if (haveLook) {
            have = held = false;
            return controllerYaw;
        }
        if (have && thisBuild != build) {
            have = false;
            const float d[3] = {where[0] - place[0], where[1] - place[1], where[2] - place[2]};
            move = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            turn = Gap(cameraYaw + controllerYaw, body);
            gap = now - at;
            held = !seat && Fresh(thisBuild - build, gap) && move <= kCutMove && std::fabs(turn) <= kCutTurn;
            said = held ? 1 : seat ? 4 : Fresh(thisBuild - build, gap) ? 2 : 3;
            at = now;
        }
        if (held && (seat || now - at > kSceneHeldMost))
            held = false;
        return held ? Gap(body, cameraYaw) : controllerYaw;
    }
};

// ---- The game taking the look over (camera.cpp's TurnToHead) ----
// As a scripted moment begins the picture goes over from the yaw written to the game's camera, which was off it by then (the game had been turning him for a few
// ticks): it moved by that at once (Comrades, 2026-12-22 00:15:11.757, "aimback 1": 129.69 to 140.04 in one picture, the camera's own turn 3.3 of it). Gone over
// to instead: the camera's own turns show at once (but one toward the view), what it was off goes in over kEaseTime, on into a scene that begins meanwhile. A cut shows as the game makes it.
// A scene whose first picture comes straight from play goes over the same way (item 84: Vladimir's death, the view 27 degrees left in one picture, then back right as
// the scene's camera, begun where the gun points, turns to its own way in 0.45 s): over kEaseScene, longer than that turn, or the view would swing out and back.
// And one that comes a moment after a scripted turn: its straight ahead is where the HEAD faces, the turn's pictures had the HAND's yaw taken out, 25 degrees apart
// with the gun that far off the look (such a turn 0.00 to 0.15 s before 13 of the 67 scenes in the logs of 2026-12-17). Gone over from what was shown, whatever was going on.
constexpr uint64_t kEaseTime = 400, kEaseScene = 600, kEaseRest = 100;  // ms; the rest with nothing left of it, for the turn published to have caught up
constexpr uint64_t kEasePicture = 100;  // ms of it one picture counts at most: a stall in it doesn't end it in one step
struct TakeOver {
    bool look = false, easing = false;  // the last picture with the look written; one going over
    bool scene = false;                 // the last build's a scripted camera's
    float body = 0.0f, camera = 0.0f, place[3] = {}, target = 0.0f, off = 0.0f, now = 0.0f;  // radians; now: what's left in this build's pictures
    uint32_t build = 0;
    uint64_t at = 0, since = 0, time = kEaseTime;
    bool began = false;  // this build's first (for the log)
    uint64_t late = 0;   // ... not gone over to, the last picture too old: its age (for the log)

    // The build's cameras about to be turned (each eye's; the first of a build decides): the yaw to take out of one, taken: what it'd be without this.
    float Step(uint32_t thisBuild, float cameraYaw, const float* where, float taken, bool haveLook, bool scripted, uint64_t ms) {
        began = false;
        late = 0;
        if (haveLook) {
            easing = scene = false;
            return taken;
        }
        if (thisBuild != build) {
            const float d[3] = {where[0] - place[0], where[1] - place[1], where[2] - place[2]};
            const bool fresh = Fresh(thisBuild - build, ms - at), starts = look || (scripted && !scene);
            const bool cut = !fresh || std::fabs(Gap(cameraYaw, camera)) > kCutTurn ||
                             d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > kCutMove * kCutMove;
            if (easing && ms - at > kEasePicture)
                since += ms - at - kEasePicture;
            if (starts && !cut) {
                off = Gap(body, camera + taken);  // (the camera's turn since the last picture is its own)
                target = taken, since = ms, time = scripted ? kEaseScene : kEaseTime;
                began = easing = std::fabs(off) <= kCutTurn;
            } else if (cut || ms - since > time + kEaseRest) {
                easing = false;
                late = starts && at && !fresh ? ms - at : 0;
            }
            // The camera's own turn toward where the picture still stands is taken off what is left of the way to it: shown at once on top of the ease it swung the
            // picture out and back (the gun 25 degrees left of the look, the owner's side, 2026-12-22 02:02:46: 8.9 degrees right, then 12.0 left). Away from it, at once.
            if (const float own = Gap(cameraYaw, camera); easing && own * off > 0.0f)
                off = std::fabs(own) < std::fabs(off) ? off - own : 0.0f;
            look = false;
            scene = scripted;
            const float t = easing ? static_cast<float>(ms - since) / time : 1.0f;
            now = t < 1.0f ? off * (1.0f - t * t * (3.0f - 2.0f * t)) : 0.0f;
        }
        if (scripted)
            target = taken;  // (the scene's straight ahead: what the player's camera comes back with)
        return easing ? target + now : taken;
    }
    // A camera turned: what it showed.
    void Shown(uint32_t thisBuild, float shownBody, float cameraYaw, const float* where, bool haveLook, uint64_t ms) {
        look = haveLook && std::isfinite(shownBody);
        body = shownBody, camera = cameraYaw, build = thisBuild, at = ms;
        std::memcpy(place, where, sizeof(place));
    }
};
// The pictures shown now held so: xr_runtime.cpp then keeps the yaw really taken out, so nothing moves when the hold ends.
inline std::atomic<bool> g_sceneHeld{false};

}  // namespace aimback
