#pragma once
// Claymores and C4 held and placed by hand: the rules (docs/research/charges.md). Pure, no game call: src/charges.cpp drives it in the game,
// tools/chargetest.cpp runs it as charges.cpp does.
//
// The way, for either: a charge is taken from the right chest (holster.h's egg there, the left chest's mirror: the grenades are on the left) by a fresh
// squeeze of an empty hand, and stays in the hand that took it as long as its grip is held. Its trigger puts it on the surface under it (the floor may be
// further down: the player is seated), and so does letting go of it against a surface; let go of in the air it is back in the chest, nothing placed. The
// placing is the game's own (its weapon's shot, started at that place: Launch), so the mission counts it. With C4 placed the clacker is in the hand that
// placed the last one, its lever by that hand's trigger; let go of, it's back in the chest, where a squeeze takes it out again once no C4 is left.
// While the game itself has the charge up (Night Shift's mall gives the claymore and selects it) it comes into a hand by itself (the right, else the
// left), held without a squeeze till the grip has first been squeezed.
//
// The claymore on by default (weapon.txt "heldclaymore 0": the game's own arms and placing), the C4 off ("heldc4 1"). A claymore whacked down, the next
// one in the hand at once and one let go of higher up falling: whackdown.h ("whackdown 0": as before it).

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "ammozone.h"
#include "grasp.h"
#include "grenade.h"
#include "grenadedraw.h"
#include "holster.h"
#include "knifeprompt.h"

namespace charge {

constexpr bool kClaymoreOnByDefault = true, kC4OnByDefault = false;

enum Item : int { kNoItem = -1, kClaymore = 0, kC4 = 1, kItems = 2 };

// What each is in the game. The claymore: docs/research/weapons-catalog.md and kniferows.h (its first-person mesh read and drawn). The C4 is in the game's
// files (the co-op's and the multiplayer's; weapons/gadgets/c4/c4_1p_mesh: the block 7239 from 0, its clacker 8070 from 7239, both in the depth pass's
// 15309 from 15309: its bone 0 the block, 1 to 10 the clacker's ten in the colour draw's order), but no kit of the campaign's has it: its slot is never
// filled there, and its word then does nothing.
constexpr unsigned kClackerCount = 8070, kClackerStart = 7239;
struct Kind {
    const char* blueprint;
    const char* name;
    unsigned colourCount, colourStart, depthCount, depthStart;  // its first-person draws; 0: not known (nothing kept, nothing of ours drawn)
    float lo[3], hi[3];                                         // its mesh's box (m; the claymore: y up, its front +z)
    float steepest;                                             // the least of the surface's normal's y it stays on (the claymore: 45 degrees); -1 any
    float drop;                                                 // m: the trigger puts it down on a surface this far under it at most
};
inline constexpr Kind kKind[kItems] = {
    {"Weapons/Gadgets/Claymore/Claymore", "the claymore", 8124, 0, 8124, 8124, {-0.1080f, -0.1154f, -0.0603f}, {0.1080f, 0.0807f, 0.0736f}, 0.7071f, 1.7f},
    {"Weapons/Gadgets/C4/C4", "the C4", 7239, 0, 15309, 15309, {-0.0822f, -0.1932f, 0.0621f}, {0.1069f, 0.0182f, 0.1429f}, -1.0f, 0.25f},
};
inline Item ItemOf(const char* blueprint) {
    for (int i = 0; i < kItems; ++i)
        if (knifeprompt::SameName(blueprint, kKind[i].blueprint))
            return static_cast<Item>(i);
    return kNoItem;
}
// The charge a draw is of (its colour or its depth pass; the clacker's the C4's), kNoItem none.
constexpr Item DrawOf(unsigned count, unsigned start, int base) {
    if (base == 0 && count == kClackerCount && start == kClackerStart)
        return kC4;
    for (int i = 0; i < kItems; ++i)
        if (base == 0 && count && ((count == kKind[i].colourCount && start == kKind[i].colourStart) || (count == kKind[i].depthCount && start == kKind[i].depthStart)))
            return static_cast<Item>(i);
    return kNoItem;
}

// ---- weapon.txt ----

// The hand on what it holds: the game's own out of its files (chargeposes.h), the claymore's fitted one before it (chargerows.h), or the game's own right
// hand as it's drawn now, read live (to compare the first with).
enum class Hold : uint8_t { kGame, kFit, kLive };
struct Words {
    bool on[kItems] = {kClaymoreOnByDefault, kC4OnByDefault};
    Hold hold = Hold::kGame;
    bool Any() const { return on[kClaymore] || on[kC4]; }
};
// A word at the line's start with its rest after it, null for another word.
inline const char* RestOf(const char* line, const char* word) {
    while (*line == ' ' || *line == '\t')
        ++line;
    const size_t n = std::strlen(word);
    if (_strnicmp(line, word, n) != 0 || (line[n] != 0 && line[n] != ' ' && line[n] != '\t' && line[n] != '\r' && line[n] != '\n'))
        return nullptr;
    line += n;
    while (*line == ' ' || *line == '\t')
        ++line;
    return line;
}
// One line of weapon.txt: whether it was one of these. Anything but its values leaves the word as it was.
inline bool ReadLine(const char* line, Words& w) {
    const auto flag = [&](const char* word, bool& to) {
        const char* rest = RestOf(line, word);
        if (!rest)
            return false;
        if (rest[0] == '0' || rest[0] == '1')
            to = rest[0] == '1';
        return true;
    };
    if (flag("heldclaymore", w.on[kClaymore]) || flag("heldc4", w.on[kC4]))
        return true;
    if (const char* rest = RestOf(line, "chargehold")) {
        if (_strnicmp(rest, "game", 4) == 0)
            w.hold = Hold::kGame;
        else if (_strnicmp(rest, "fit", 3) == 0)
            w.hold = Hold::kFit;
        else if (_strnicmp(rest, "live", 4) == 0)
            w.hold = Hold::kLive;
        return true;
    }
    return false;
}

// ---- The hands ----

constexpr float kTake = 0.6f, kArm = 0.3f, kLetGo = 0.35f;  // the grip's: taken past, fresh again under, let go of under
constexpr float kPull = 0.6f, kPullArm = 0.3f;              // the trigger's
constexpr int kOpenFrames = 2;                              // frames under kLetGo before it counts (one bad read never lets go)
constexpr float kChestMore = 0.03f;                         // m the right chest's egg is grown by, as the grenades'
constexpr float kTouch = 0.06f;                             // m: let go of this near a surface it's put there
constexpr float kUnseenMost = 1.5f;                         // s the hand may be unseen before the charge is back in the chest
constexpr float kNextAfter = 0.7f;                          // s after one was placed the next comes into the hand (the game's own charge up)
constexpr float kNextSoon = 0.05f;                          // ... with Frame::whack: the hand empty in the picture it's put down in, and till it's Frame::clear

// The right chest takes that point (from the neck point, the body's axes): inside its egg, and nearer it than the belly's zone (the magazines').
inline bool AtChest(const float fromNeck[3], float* size = nullptr) {
    const float mirrored[3] = {-fromNeck[0], fromNeck[1], fromNeck[2]};
    const float chest = holster::Size(holster::kLeftChestEgg, mirrored, kChestMore);
    if (size)
        *size = chest;
    return chest <= 1.0f && chest < ammozone::Size(fromNeck);
}

// Whether a hand is empty: no other thing's (taken: its squeeze another's, on a front grip, a prompt's use) and no gun in it. The gun counts only while
// free hands are awake: asleep (a charge the game's weapon, no gun drawn) grasp.h clears its state every frame, and a clear state says "held by the
// right" whatever that hand really has.
inline bool HandEmpty(bool freeHands, const grasp::State& g, int side, bool taken) {
    using grasp::Holder;
    if (taken || g.pendingSide == side)
        return false;
    return !freeHands || !(((g.holder == Holder::kHeld || g.holder == Holder::kGlide) && g.trigger == side) ||
                           ((g.holder == Holder::kBarrel || g.holder == Holder::kGlide) && g.barrel == side));
}

struct Hand {
    bool tracked = false;  // its place seen now
    bool read = false;     // its grip and trigger read this frame
    bool own = false;      // its own controller, or a test's hand
    bool empty = false;    // nothing in it and its squeeze no one else's
    float at[3] = {};      // its grip point, the room
    float squeeze = 0.0f, trigger = 0.0f;
};
// The surface for the charge in the hand, as the game's casts answered (charges.cpp).
struct Surface {
    bool known = false;     // answered lately
    bool hit = false;       // a surface found
    float gap = 0.0f;       // m between the charge as it's held and that surface (- into it)
    float normal[3] = {0.0f, 1.0f, 0.0f};
    bool blocked = false;   // something stands between the eye and the charge (a wall the hand is through)
};
struct Frame {
    float dt = 0.0f;
    bool awake = false;     // the player's own hands drawn: free hands, or empty hands with the charge the game's weapon
    bool frozen = false;    // a scripted moment
    Hand hand[2];
    bool body = false;
    float neck[3] = {}, yaw = 0.0f;
    int count[kItems] = {-1, -1};  // carried (loaded and spare), -1 the slot holds none or its word is off
    Item gameHas = kNoItem;        // the charge that is the game's weapon now, its own draws seen (so it can be drawn)
    bool placing = false;          // the game's placing under way
    Surface surface;               // of the charge held
    bool whack = false;            // whackdown.h's way (the claymore): put down by the hand's own whack, let go of higher up it falls, the next at once
    bool contact = false;          // ... the charge held meets the surface this frame, whacked
    bool cant = false;             // ... the game can't be asked for it now, or its shot can't be started there (charges.cpp says which): it stays in the hand
    bool clear[2] = {true, true};  // ... the next one in that hand would be clear of those put down and their surface
};

enum class Event : uint8_t { kNone, kTaken, kGiven, kPlace, kRefused, kPutBack, kClacker, kClack, kClackerBack };
enum class Why : uint8_t { kNone, kInAir, kTooFar, kTooSteep, kBlocked, kNoAnswer, kUnseen, kScene, kNoneLeft, kPlacing, kNothingOut, kStowed, kCant };
inline const char* WhyWords(Why w) {
    switch (w) {
    case Why::kInAir: return "let go of with no surface against it";
    case Why::kTooFar: return "no surface near enough under it";
    case Why::kTooSteep: return "the surface is too steep for it (45 degrees at most)";
    case Why::kBlocked: return "something stands between your eye and it";
    case Why::kNoAnswer: return "the game's own cast hasn't answered for a surface yet";
    case Why::kUnseen: return "its hand not seen";
    case Why::kScene: return "a scripted moment";
    case Why::kNoneLeft: return "none left";
    case Why::kPlacing: return "the last one is still being placed";
    case Why::kNothingOut: return "no C4 out there";
    case Why::kStowed: return "let go of at the chest";
    case Why::kCant: return "the game can't place one now";
    default: return "";
    }
}

struct State {
    int side = -1;            // the hand with a charge or the clacker, -1 none
    Item item = kNoItem;      // the charge held; kNoItem with clacker the clacker
    bool clacker = false;
    bool given = false;       // came by itself: held without a squeeze till its first
    bool test = false;        // a test's (weapon.txt "chargetest"): held whatever the controllers say
    bool gripArmed[2] = {}, pullArmed[2] = {};
    int openFrames = 0;
    float unseenFor = 0.0f;
    int out[kItems] = {};     // placed since the last clack (the C4's: what the clacker is for)
    int placedBy = -1;        // the hand that placed the last one
    bool clackerNext = false; // the clacker into that hand once the placing is through
    float sincePlaced = 1e9f; // s since a placing was through
    Item offered = kNoItem;   // the game's charge already offered since it came up (put back by the player: not given again)
    int countWas[kItems] = {-1, -1};
    bool wasPlacing = false;
    bool soon = false;        // the last one put down with the game's own up (Frame::whack): the next after kNextSoon
};
struct Result {
    Event event = Event::kNone;
    Why why = Why::kNone;
    int side = -1;
    Item item = kNoItem;
    bool busy[2] = {}, atChest[2] = {}, triggerTaken[2] = {};
    float lever = 0.0f;  // the clacker's, 0-1 pressed
};

// Whether a charge of kind k may be put on that surface from where it's held: at most reach away.
inline Why Fits(Item k, const Surface& s, float reach) {
    if (!s.known)
        return Why::kNoAnswer;
    if (!s.hit || s.gap > reach)
        return Why::kTooFar;
    if (s.normal[1] < kKind[k].steepest)
        return Why::kTooSteep;
    return s.blocked ? Why::kBlocked : Why::kNone;
}

// The game placed none after all: not counted as out there, no clacker for it.
inline void NotPlaced(State& st, Item item) {
    if (item != kNoItem && st.out[item] > 0)
        --st.out[item];
    if (item == kC4)
        st.clackerNext = false;
}
inline void Empty(State& st) {
    st.side = -1, st.item = kNoItem, st.clacker = st.given = st.test = false;
    st.openFrames = 0, st.unseenFor = 0.0f;
}

inline Result Update(const Words& w, const Frame& f, State& st) {
    Result r;
    bool freshGrip[2] = {}, freshPull[2] = {};
    for (int h = 0; h < 2; ++h) {
        const Hand& a = f.hand[h];
        if (!a.read)
            continue;
        if (a.squeeze < kArm)
            st.gripArmed[h] = true;
        else if (a.squeeze > kTake && st.gripArmed[h])
            freshGrip[h] = true, st.gripArmed[h] = false;
        if (a.trigger < kPullArm)
            st.pullArmed[h] = true;
        else if (a.trigger > kPull && st.pullArmed[h])
            freshPull[h] = true, st.pullArmed[h] = false;
    }
    st.sincePlaced = std::fmin(st.sincePlaced + f.dt, 1e9f);
    if (st.wasPlacing && !f.placing)
        st.sincePlaced = 0.0f, st.soon = false;
    st.wasPlacing = f.placing;
    if (f.gameHas != st.offered && st.offered != kNoItem)
        st.offered = kNoItem;  // (another weapon up: offered afresh when it comes up again)
    const auto say = [&](Event e, int side, Item item, Why why = Why::kNone) { r.event = e, r.side = side, r.item = item, r.why = why; };
    const auto carried = [&](Item k) { return k != kNoItem && w.on[k] && f.count[k] > 0; };

    // What's held.
    if (st.side >= 0) {
        const int side = st.side;
        const Hand& a = f.hand[side];
        const Item item = st.item;
        r.busy[side] = r.triggerTaken[side] = true;
        const bool asleep = !f.awake || f.frozen;
        st.unseenFor = a.tracked ? 0.0f : st.unseenFor + f.dt;
        const Event back = st.clacker ? Event::kClackerBack : Event::kPutBack;
        if (!st.clacker && (!w.on[item] || f.count[item] == 0)) {
            Empty(st);
            say(back, side, item, Why::kNoneLeft);
        } else if (st.clacker && !w.on[kC4]) {
            Empty(st);
            say(back, side, kC4);
        } else if (!st.test && asleep) {
            Empty(st);
            say(back, side, item, Why::kScene);
        } else if (!st.test && st.unseenFor > kUnseenMost) {
            Empty(st);
            say(back, side, item, Why::kUnseen);
        } else {
            if (st.given && a.read && a.squeeze > kTake && (!f.whack || freshGrip[side]))  // (whacked down with the grip held: the next is held till it's squeezed anew)
                st.given = false;
            st.openFrames = !st.test && !st.given && a.read && a.tracked && a.squeeze < kLetGo ? st.openFrames + 1 : 0;
            const bool letGo = st.openFrames >= kOpenFrames;
            if (st.clacker) {
                r.lever = a.read ? std::fmin(std::fmax(a.trigger / kPull, 0.0f), 1.0f) : 0.0f;
                if (freshPull[side]) {
                    say(Event::kClack, side, kC4, st.out[kC4] > 0 ? Why::kNone : Why::kNothingOut);
                    st.out[kC4] = 0;
                } else if (letGo) {
                    Empty(st);
                    say(Event::kClackerBack, side, kC4);
                }
            } else if (freshPull[side] || letGo || (f.whack && f.contact)) {
                float p[3];
                const bool stowed = f.whack && letGo && !f.contact && f.body && grenade::FromNeck(a.at, f.neck, f.yaw, p) && AtChest(p);
                Why why = f.placing ? Why::kPlacing : stowed ? Why::kStowed : Fits(item, f.surface, freshPull[side] || f.whack ? kKind[item].drop : kTouch);
                if (why == Why::kNone && f.whack && f.cant)
                    why = Why::kCant;
                if (why == Why::kNone) {
                    Empty(st);
                    if (f.whack)
                        st.sincePlaced = 0.0f, st.soon = true;
                    st.placedBy = side;
                    ++st.out[item];
                    st.clackerNext = item == kC4;
                    say(Event::kPlace, side, item);
                } else if (letGo && f.whack && (why == Why::kTooSteep || why == Why::kCant)) {
                    st.given = true, st.openFrames = 0;  // (a slope or a wall, or the game busy: it stays in the hand)
                    say(Event::kRefused, side, item, why);
                } else if (letGo) {
                    Empty(st);
                    say(Event::kPutBack, side, item, why == Why::kTooFar ? Why::kInAir : why);
                } else {
                    say(Event::kRefused, side, item, why);
                }
            }
        }
        return r;
    }

    // Nothing held.
    if (!w.Any() || !f.awake || f.frozen)
        return r;
    if (f.placing)
        return r;
    if (st.clackerNext) {
        st.clackerNext = false;
        const int h = st.placedBy;
        if (h >= 0 && w.on[kC4] && st.out[kC4] > 0 && f.hand[h].tracked && f.hand[h].empty) {
            st.side = h, st.item = kNoItem, st.clacker = true, st.given = true;
            r.busy[h] = r.triggerTaken[h] = true;
            say(Event::kClacker, h, kC4);
            return r;
        }
    }
    const Item first = carried(f.gameHas) ? f.gameHas : carried(kClaymore) ? kClaymore : carried(kC4) ? kC4 : kNoItem;
    const bool clack = first == kNoItem && w.on[kC4] && st.out[kC4] > 0;
    if (first != kNoItem || clack) {
        for (int h = 0; h < 2; ++h) {
            const Hand& a = f.hand[h];
            float p[3];
            r.atChest[h] = f.body && a.tracked && a.read && a.own && a.empty && grenade::FromNeck(a.at, f.neck, f.yaw, p) && AtChest(p);
        }
        for (int h = 0; h < 2; ++h) {
            if (!r.atChest[h] || !freshGrip[h])
                continue;
            st.side = h, st.item = first, st.clacker = clack, st.given = false;
            r.busy[h] = r.triggerTaken[h] = true;
            say(clack ? Event::kClacker : Event::kTaken, h, clack ? kC4 : first);
            return r;
        }
    }
    // The game's own charge up: into a hand by itself, once as it comes up and once after each one placed; never just after a placing (one asked by its key
    // leaves it up for a moment till the gun is back).
    if (carried(f.gameHas) && st.sincePlaced >= (f.whack && st.soon ? kNextSoon : kNextAfter) && (st.offered != f.gameHas || (st.placedBy >= 0 && st.sincePlaced < 1e8f))) {
        const int first2 = st.placedBy >= 0 ? st.placedBy : 1;
        for (int h : {first2, 1 - first2})
            if (f.hand[h].tracked && f.hand[h].empty) {
                if (f.whack && !f.clear[h])
                    return r;  // (that hand still at the one just put down: not in it, nor in the floor)
                st.side = h, st.item = f.gameHas, st.clacker = false, st.given = true;
                st.offered = f.gameHas;
                st.placedBy = -1;
                r.busy[h] = r.triggerTaken[h] = true;
                say(Event::kGiven, h, f.gameHas);
                return r;
            }
    }
    return r;
}

// ---- Where it goes: the surface under the charge as it's held, and the charge standing on it ----

// How far the box reaches from its middle along a direction (unit), as the body's turned: a rigid 3x4 place.
inline float ReachAlong(const Kind& k, const float body[12], const float along[3]) {
    float reach = 0.0f;
    for (int c = 0; c < 3; ++c) {
        const float axis = body[c] * along[0] + body[4 + c] * along[1] + body[8 + c] * along[2];
        reach += std::fabs(axis) * 0.5f * (k.hi[c] - k.lo[c]);
    }
    return reach;
}
inline void Middle(const Kind& k, const float body[12], float out[3]) {
    const float m[3] = {0.5f * (k.lo[0] + k.hi[0]), 0.5f * (k.lo[1] + k.hi[1]), 0.5f * (k.lo[2] + k.hi[2])};
    for (int i = 0; i < 3; ++i)
        out[i] = body[i * 4] * m[0] + body[i * 4 + 1] * m[1] + body[i * 4 + 2] * m[2] + body[i * 4 + 3];
}
// The charge standing at point on a surface with that normal, its front along the game's aim (yaw, camera::GameWeaponAngles: the game's own placing faces
// it away from the player): a rigid place in the world.
inline bool Standing(Item item, const float point[3], const float normal[3], float yaw, float out[12]) {
    namespace gd = grenade::detail;
    const float length = gd::Length(normal);
    if (!(length > 0.5f) || !std::isfinite(length) || !std::isfinite(yaw) || !gd::Finite3(point))
        return false;
    const float up[3] = {normal[0] / length, normal[1] / length, normal[2] / length};
    const float ahead[3] = {-std::sin(yaw), 0.0f, std::cos(yaw)};
    float front[3];
    const float along = gd::Dot(ahead, up);
    for (int i = 0; i < 3; ++i)
        front[i] = ahead[i] - along * up[i];
    float l = gd::Length(front);
    if (l < 0.1f) {  // (a wall square ahead: its top upwards)
        const float sky[3] = {0.0f, 1.0f, 0.0f};
        for (int i = 0; i < 3; ++i)
            front[i] = sky[i] - up[1] * up[i];
        l = gd::Length(front);
        if (l < 0.1f)
            return false;
    }
    for (float& v : front)
        v /= l;
    // The claymore stands on its legs (its mesh's y up, z its front); the C4 lies on its back (its receiver and wires are its mesh's -z side: its z into
    // the surface, y its front).
    const float* y = item == kClaymore ? up : front;
    const float into[3] = {-up[0], -up[1], -up[2]};
    const float* z = item == kClaymore ? front : into;
    const float x[3] = {y[1] * z[2] - y[2] * z[1], y[2] * z[0] - y[0] * z[2], y[0] * z[1] - y[1] * z[0]};
    const float rest = item == kClaymore ? -kKind[item].lo[1] : kKind[item].hi[2];
    for (int i = 0; i < 3; ++i)
        out[i * 4] = x[i], out[i * 4 + 1] = y[i], out[i * 4 + 2] = z[i], out[i * 4 + 3] = point[i] + up[i] * rest;
    return true;
}

// The game's own shot started at that place: from lift off the surface, into it at push, in the game's shot frame (grenade.h ShotBasis).
constexpr float kLift = 0.05f, kPush = 1.5f;     // m off the surface, m/s into it
constexpr float kFarthest = 2.6f;                // m from the game's eye at most
struct Launch {
    bool ok = false;
    const char* why = "";
    float start[3] = {}, speed[3] = {}, world[3] = {};
    float direction[3] = {0.0f, 0.0f, 1.0f};  // (whackdown.h's own way down; the first way: along the game's aim)
    float metres = 0.0f;
};
inline Launch MakeLaunch(const float point[3], const float normal[3], const float eye[3], float yaw, float pitch) {
    namespace gd = grenade::detail;
    Launch l;
    grenade::Basis b;
    if (!gd::Finite3(point) || !gd::Finite3(normal) || !gd::Finite3(eye) || !grenade::ShotBasis(yaw, pitch, b)) {
        l.why = "the game's eye or aim not known";
        return l;
    }
    float off[3], v[3];
    for (int i = 0; i < 3; ++i) {
        l.world[i] = point[i] + normal[i] * kLift;
        off[i] = l.world[i] - eye[i];
        v[i] = -normal[i] * kPush;
    }
    l.metres = gd::Length(off);
    if (l.metres > kFarthest) {
        l.why = "too far from the game's eye";
        return l;
    }
    grenade::ToShot(b, off, l.start), grenade::ToShot(b, v, l.speed);
    l.ok = true;
    return l;
}
// The game's data looks like the charge's shot (its first launch data: the claymore's 2 m/s down and 1 ahead): slow, its direction about unit.
inline bool ShotSane(const float start[3], const float direction[3], const float speed[3]) {
    namespace gd = grenade::detail;
    const float v = gd::Length(speed), d = gd::Length(direction);
    return gd::Finite3(start) && gd::Length(start) < 3.0f && v > 0.2f && v < 15.0f && d > 0.9f && d < 1.1f;
}

// ---- The game's placing, asked of it ----

constexpr float kTap = 0.12f;       // s the Fire is held
constexpr float kAgain = 0.6f;      // s between two taps (the game may still be raising it)
constexpr float kPlaceMost = 3.0f;  // s given up after
constexpr float kUpFor = 0.6f;      // s the charge has been the game's weapon after its key with nothing placed: it was raised, not placed: the Fire then
constexpr float kBackAfter = 0.5f;  // s after it's placed with the charge still up: the gun's key
struct PlacerIn {
    float dt = 0.0f;
    int count = -1;      // carried now, -1 not read
    int slot = -1;       // the game's weapon's slot
    int itemSlot = -1;   // the charge's
};
struct Placer {
    enum class Phase : uint8_t { kIdle, kKey, kFire, kKeep } phase = Phase::kIdle;
    bool byKey = false;    // begun with a gun up: the charge's own key
    bool raised = false;   // ... which only raised it: its Fire pressed after
    int countAtStart = -1, backSlot = -1;
    float t = 0.0f, up = 0.0f, sinceTap = 0.0f, keep = 0.0f, keepFor = 0.0f, placedAt = -1.0f;
    bool backAsked = false;
};
struct PlacerOut {
    bool fire = false;       // the game's Fire down
    bool selectItem = false; // the charge's key, once
    bool selectBack = false; // the gun's key, once
    bool placedNow = false;  // its count down
    bool over = false;       // through (the data put back, our copy gone)
    bool failed = false;     // ... with nothing placed
};
// keepFor: s the written data and our copy stay after the count went down (the game's own delays, as they were).
inline void Begin(Placer& p, int count, bool itemUp, int backSlot, float keepFor) {
    p = Placer{};
    p.phase = itemUp ? Placer::Phase::kFire : Placer::Phase::kKey;
    p.byKey = !itemUp;
    p.countAtStart = count, p.backSlot = backSlot, p.keepFor = keepFor;
}
inline PlacerOut Step(Placer& p, const PlacerIn& in) {
    PlacerOut o;
    if (p.phase == Placer::Phase::kIdle)
        return o;
    const bool first = p.t == 0.0f;
    p.t += in.dt > 0.0f ? in.dt : 1e-4f;
    const bool up = in.slot >= 0 && in.slot == in.itemSlot;
    if (p.phase != Placer::Phase::kKeep && in.count >= 0 && in.count < p.countAtStart) {
        p.phase = Placer::Phase::kKeep;
        p.placedAt = p.t;
        o.placedNow = true;
        return o;
    }
    switch (p.phase) {
    case Placer::Phase::kKey:
        o.selectItem = first;
        p.up = up ? p.up + in.dt : 0.0f;
        if (p.up >= kUpFor)
            p.phase = Placer::Phase::kFire, p.raised = true, p.sinceTap = 0.0f;
        break;
    case Placer::Phase::kFire:
        o.fire = up && p.sinceTap < kTap;  // (only while the charge is the game's weapon: never the gun's trigger)
        p.sinceTap += in.dt;
        if (p.sinceTap >= kAgain)
            p.sinceTap = 0.0f;
        break;
    case Placer::Phase::kKeep:
        p.keep += in.dt;
        if (p.byKey && !p.backAsked && up && p.keep >= kBackAfter && p.backSlot >= 0)
            o.selectBack = p.backAsked = true;
        if (p.keep >= p.keepFor && (!p.byKey || !up || p.backAsked || p.keep >= kBackAfter + 0.3f))
            o.over = true;
        break;
    default: break;
    }
    if (p.phase != Placer::Phase::kKeep && p.t >= kPlaceMost) {
        o.over = o.failed = true;
        o.fire = false;
        o.selectBack = p.byKey && up && p.backSlot >= 0;
    }
    if (o.over)
        p.phase = Placer::Phase::kIdle;
    return o;
}

// The clacker's squeeze: the C4 up (its key, unless it is), its other fire tapped (the game's zoom button: with the C4 up it sets it off), the gun back.
struct Clack {
    bool on = false, byKey = false, backAsked = false;
    int backSlot = -1;
    float t = 0.0f, up = 0.0f;
};
struct ClackOut {
    bool alt = false, selectItem = false, selectBack = false, over = false;
};
constexpr float kUpBefore = 0.4f, kClackMost = 3.0f;  // s the C4 is up before its other fire; given up after
inline ClackOut Step(Clack& c, float dt, bool up) {
    ClackOut o;
    if (!c.on)
        return o;
    const float before = c.byKey ? kUpBefore : 0.0f;
    o.selectItem = c.t == 0.0f && c.byKey;
    c.t += dt > 0.0f ? dt : 1e-4f;
    c.up = up ? c.up + dt : 0.0f;
    o.alt = up && c.up >= before && c.up < before + kTap + dt;
    if (up && c.up >= before + kTap + kBackAfter)
        o.selectBack = c.byKey && c.backSlot >= 0, o.over = true;
    if (c.t >= kClackMost)
        o.over = true;
    if (o.over)
        c.on = false;
    return o;
}

// How much of the charge's fingers a hand has (0-1): whole while it's held, off over a few frames after; idle (its words off, nothing held): none, at once
// (nothing eases it any more then: the hands as with no word).
inline float EaseShare(float share, bool held, bool idle) {
    return idle ? 0.0f : held ? 1.0f : share < 0.02f ? 0.0f : share * 0.7f;
}

// A part turned share (0-1) of the way from rest to in, about the line it turns about there (the clacker's lever: 18 degrees about its pin; both rigid, no
// place along that line). share 0 gives rest, 1 gives in.
inline void PartWay(const float rest[12], const float in[12], float share, float out[12]) {
    float d[12], back[12];
    std::memcpy(out, share >= 1.0f ? in : rest, 48);
    if (share <= 0.0f || share >= 1.0f || !grenadedraw::Invert(rest, back))
        return;
    grenadedraw::Compose(in, back, d);
    float axis[3] = {d[9] - d[6], d[2] - d[8], d[4] - d[1]};
    const float s2 = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]), angle = std::atan2(s2, d[0] + d[5] + d[10] - 1.0f);
    if (s2 < 1e-4f || angle > 3.0f) {  // (no turn: along a line)
        for (int i = 0; i < 3; ++i)
            out[i * 4 + 3] = rest[i * 4 + 3] + (in[i * 4 + 3] - rest[i * 4 + 3]) * share;
        return;
    }
    for (float& v : axis)
        v /= s2;
    // The point it turns about: half the move, and across it by the half angle's cotangent.
    const float t[3] = {d[3], d[7], d[11]}, c = 1.0f / std::tan(angle * 0.5f);
    const float x[3] = {axis[1] * t[2] - axis[2] * t[1], axis[2] * t[0] - axis[0] * t[2], axis[0] * t[1] - axis[1] * t[0]};
    float turn[12], pin[3];
    const float a = angle * share, sn = std::sin(a), cs = std::cos(a);
    for (int i = 0; i < 3; ++i)
        pin[i] = 0.5f * (t[i] + c * x[i]);
    const float skew[9] = {0, -axis[2], axis[1], axis[2], 0, -axis[0], -axis[1], axis[0], 0};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            turn[i * 4 + j] = (i == j ? cs : 0.0f) + (1.0f - cs) * axis[i] * axis[j] + sn * skew[i * 3 + j];
        turn[i * 4 + 3] = pin[i] - turn[i * 4] * pin[0] - turn[i * 4 + 1] * pin[1] - turn[i * 4 + 2] * pin[2];
    }
    grenadedraw::Compose(turn, rest, out);
}

// The game's Fire while the charge is the game's weapon in the player's own hands: only ours (the placing's tap); the trigger's own pull never places one
// from the eye. As the charge stops being up, a trigger still pulled fires nothing till it has been let go.
struct FireGate {
    bool heldOff = false;
};
inline bool FireNow(FireGate& g, bool owned, bool tap, bool down) {
    if (owned) {
        g.heldOff = down;
        return tap;
    }
    if (!down)
        g.heldOff = false;
    return tap || (down && !g.heldOff);
}

}  // namespace charge
