#pragma once
// The player's arms as a scripted scene begins (weapon.txt "scenestart 0/1", 1 the default and with no line; skin.cpp, told each picture's camera by
// xr_runtime.cpp): one whole pair of arms in every picture from play into the scene, the player's own with the gun in them till the scene's camera, the
// scene's own from that camera's second or third picture on. With the word at 0 nothing here is asked: every picture as before.
//
// What was seen (Comrades as Dima, 2026-12-16, the gas mask put on and the fist fight at the railing, both eyes alike): as the scene begins the arms'
// mesh tears for about 0.3 s, black shards of sleeve from over the head to the middle of the view, the hand still at the gun; then the mod lets go and
// the scene's own arms look right.
//
// Why. The game draws the first person in a space of its own (the arms' space): the world less whole metres near the soldier's feet. In play the eye is
// 0.2 to 2.75 m over that origin and at most 1.6 m beside it, a whole metre more or less as he walks. A scene of Comrades' takes the origin's height to
// the world's own 0 some 0.2 to 0.3 s BEFORE its camera comes: the eye is then 5.463 m over the origin (the railing), 3.635 under it (the mask, the gas,
// the doors), 4.3 to 9.9 over it in others. skin.cpp tells the player's own draws from another soldier's by their first bone within 5 m of the ORIGIN
// (PlayersOwn), each draw on its own, and one pair of arms' first bones lie from 1.6 m under the eye to 0.7 m over it: with the eye 4.3 to 6.6 m over the
// origin, or 3.4 to 5.7 m under it, some of them pass and some don't. One refused (the gun, the gloves, the hands' depth pass) was drawn as the game sent
// it; one of Dima's whose rows were refused went on as a part of the gun (DrawHeldPart), moved by the gun's last frame kept from before the drop, whole
// metres off: the shards. After the camera came, the hands went on for the 30 frames a gun counts as in hand after its last draw.
//
// So, with the word at 1:
//   Whose a draw is (ByEye): while the first-person views' eye is out of play's place (kPlayLow, kPlayHigh), a draw whose first bone is within the same
//     5 m of that EYE is the player's own too. The gun, every draw of his arms and every row they're drawn by are then his alike, and the mod's hands
//     hold the gun whole through those 0.3 s as they did before them (each draw's place comes from the view it's drawn with, whatever its origin).
//   Meanwhile the game's hands are the scene's already: nothing is learned from them (kStillMost), so the player's don't follow them off the gun; but a gun
//     drawn for the first time in the launch, its raise not over (a checkpoint loaded with the scene next), goes on being learned as ever: there's no hold
//     on it yet to keep. And only the gun's own draw of this very picture takes anything else along as a part of the gun.
//   The scene's camera (Step): its first picture is told only as it's handed over, so the mod's arms are in it, whole, the gun gone from them. From the
//     next one (the eye out of play's place, where such a camera was a scene's 33 times of 33), or the one after (the eye in it: the gun's own draw gone
//     from two of the camera's pictures in a row), every draw of the arms and the gun is drawn as the game sends it: no hand of the mod's, no part, no
//     fold, till play or the gun is back. Never while the game draws the gun in that camera's pictures: a ride, a death (9 of the 109 such cameras that
//     came with a gun in hand, in the logs to the morning of 2026-12-16), where the hands stay as before.
//   Where the scene's arms are: on the scene from the first picture they're in. The game draws them with views of its own, which the body lock turns with
//     the head as they're uploaded (viewturn.h), but not while the look is still written, a scene's first two or three pictures; and in the first it did
//     turn, the first eye's first view (the depth pass's) was left and the rest turned (529 of the 531 such cameras logged). Nothing of it was seen with
//     the arms the mod's; the scene's own would have been off the scene for two pictures, and behind their own depth, black, for one. So a picture's
//     cameras are told when no arm of the mod's is in it (camera::ViewTurn::sceneArms), and the lock turns a picture's views all or none, each by the
//     build whose rows it has (viewturn::BodyPick::byRows, skin.cpp's SceneViewsLeft).
//
// In play (the eye in its place, no scripted camera) every answer here is the one before: nothing taken, nothing held, the same draws the player's.
//
// Header only and pure: tools/scenestarttest.cpp runs it picture by picture, and reads skin.cpp's and xr_runtime.cpp's wiring of it.

#include <cmath>
#include <cstdint>

namespace scenestart {

// What weapon.txt without a "scenestart" line gives by itself: off. "sceneends" (sceneends.h, on by default) puts it on where it has no line of its own (filmed in
// the game on 2026-12-16; on in the owner's own play of 2026-12-17).
constexpr bool kOnByDefault = false;

// ---- Whose a draw is ----
// Its first palette bone's place (a 3x4 row-major matrix: entries 3, 7 and 11) within this of a point on every axis (metres): the origin's test is
// skin.cpp's PlayersOwn's, as ever (its kFirstPersonReach).
constexpr float kReach = 5.0f;
inline bool ByOrigin(const float* bone) {
    return std::fabs(bone[3]) < kReach && std::fabs(bone[7]) < kReach && std::fabs(bone[11]) < kReach;
}

// Where the first-person views' eye is in the arms' space. Play's place: the soldier's eye over the whole metres near his feet (227 measured, 2026-11-12
// to 2026-12-16: 0.40 to 2.54 up, -0.45 to 1.61 to the sides; 0.2 to 2.75 up in all that's known), with most of a metre of room and more: an eye in it
// has every first bone of his within 5 m of the origin (they lie from 1.7 m under the eye to 1.0 over it, a whole reload through, and less to its
// sides). An eye farther than kFarthest from the origin isn't that space's at all (a view in the world): never taken for anything.
constexpr float kPlayLow[3] = {-1.5f, -1.5f, -1.5f}, kPlayHigh[3] = {2.5f, 3.5f, 2.5f};
constexpr float kFarthest = 30.0f;
enum class Where { kNone, kPlay, kOut };
inline Where WhereIs(const float* eye) {
    bool in = true;
    for (int i = 0; i < 3; ++i) {
        if (!(std::fabs(eye[i]) <= kFarthest))
            return Where::kNone;  // (not a number either)
        in = in && eye[i] >= kPlayLow[i] && eye[i] <= kPlayHigh[i];
    }
    return in ? Where::kPlay : Where::kOut;
}

// The eye as the first-person views' uploads gave it (skin.cpp's NoteFirstPersonView), by the picture being drawn then: the last two pictures with one out
// of play's place (the newest first, each its last such view's), and the last one with one in it. Pictures are serials that may wrap.
struct Eyes {
    struct One {
        bool have = false;
        uint32_t picture = 0;
        float at[3] = {};
    };
    One out[2], play;
};
inline Where NoteEye(Eyes& e, const float* eye, uint32_t picture) {
    const Where where = WhereIs(eye);
    if (where == Where::kNone)
        return where;
    if (where == Where::kOut && !(e.out[0].have && e.out[0].picture == picture))
        e.out[1] = e.out[0];
    Eyes::One& one = where == Where::kOut ? e.out[0] : e.play;
    one.have = true;
    one.picture = picture;
    for (int i = 0; i < 3; ++i)
        one.at[i] = eye[i];
    return where;
}
// Noted in this picture or the one before (a draw's bones and its view's upload are one picture's, but a row of Dima's may be made with bones of the one
// before: dimaarms.h).
inline bool Lately(const Eyes::One& one, uint32_t picture) {
    return one.have && picture - one.picture <= 1u;
}
// A draw's first bone near one of those eyes out of play's place: the player's own though it's far from the origin. (Another soldier's are in the world,
// hundreds of metres off.)
inline bool ByEye(const Eyes& e, const float* bone, uint32_t picture) {
    for (const Eyes::One& one : e.out)
        if (Lately(one, picture) && std::fabs(bone[3] - one.at[0]) < kReach && std::fabs(bone[7] - one.at[1]) < kReach &&
            std::fabs(bone[11] - one.at[2]) < kReach)
            return true;
    return false;
}
// The eye out of play's place as last seen: no view in it since, nor in the same picture.
inline bool OutNow(const Eyes& e) {
    return e.out[0].have && (!e.play.have || static_cast<int32_t>(e.out[0].picture - e.play.picture) > 0);
}

// With the eye out of play's place and no scene yet, nothing is learned from the game's hands for this many pictures at most (a second at 72 a second; the
// 0.2 to 0.3 s before a scene's camera are 15 to 22): somewhere the eye is always out, the hands are learned after it as ever.
constexpr int kStillMost = 72;

// ---- The scene's camera ----
// Each picture handed over, as it ended.
struct Picture {
    int run = 0;          // how many pictures in a row now were drawn from a scripted camera, this one with them (xr_runtime.cpp; 0: not this one)
    bool gun = false;     // the gun's own draw in it (the body's, any pass), the player's by the origin's test: what says a gun is in hand without this
    bool eyeOut = false;  // its views' eye out of play's place (OutNow)
    bool hands = false;   // the mod would draw hands in the next one without this: a gun drawn in the 30 before it, or empty hands, a knife, a throw
};
constexpr int kMissedOut = 1;  // the eye out of play's place: a scene's camera, its first picture without the gun's own draw is enough
constexpr int kMissedIn = 2;   // the eye in it: this many in a row (the game draws a gun in hand in every picture: none missing in 73,000 recorded) ...
constexpr int kYoung = 72;     // ... of a camera no older than this (pictures): in a ride gone on with the gun in hand, a switch or a knife is play's
constexpr int kCalm = 3;       // the scene over: this many pictures in a row from no scripted camera (a scene's own cut may miss one or two)
constexpr int kGunBack = 2;    // a ride after all: the gun's own draw in this many of its pictures in a row, the eye in play's place

struct State {
    bool arms = false;  // the scene has the arms: every draw of them and the gun in the picture to come is the game's, both eyes' and every pass
    int missed = 0;     // the camera's pictures in a row without the gun's own draw
    int back = 0;       // ... with it, the scene's the arms, the eye in play's place
    int calm = 0;       // pictures in a row from no scripted camera, the scene's the arms
};
enum class Event {
    kNone,
    kTaken,  // the scene has the arms from the next picture on
    kGun,    // the mod's again: the game draws the gun in the scene's camera, a ride
    kOver,   // the mod's again: the scene over, or nothing of the mod's left to hold back (its 30 frames gone by, the eye in play's place)
};

// Once a picture, as it's handed over and before the next one's draws: after it State::arms is the next picture's word, the same for every draw of it.
inline Event Step(State& s, const Picture& p) {
    const bool hold = p.eyeOut || p.hands;  // (with neither the next picture is the game's without this, and the old way finds the next gun as ever)
    if (p.run <= 0) {
        s.missed = s.back = 0;
        if (!s.arms || (hold && !(p.gun && !p.eyeOut) && ++s.calm < kCalm))
            return Event::kNone;
        s = State{};
        return Event::kOver;
    }
    s.calm = 0;
    s.missed = p.gun ? 0 : s.missed < kYoung ? s.missed + 1 : s.missed;
    if (!s.arms) {
        if (!hold || !(p.eyeOut ? s.missed >= kMissedOut : s.missed >= kMissedIn && p.run <= kYoung))
            return Event::kNone;
        s.arms = true;
        s.back = 0;
        return Event::kTaken;
    }
    s.back = p.gun && !p.eyeOut ? s.back + 1 : 0;
    if (s.back >= kGunBack) {
        s = State{};
        return Event::kGun;
    }
    if (!hold) {
        s.arms = false;  // (its count of pictures without the gun goes on: the camera is as old as it is)
        return Event::kOver;
    }
    return Event::kNone;
}

// ---- The word's pictures (a test: "scenestart 1 16 2", or 0 16 2) ----
// Asked for as the line is read, and the line may be read again at any moment (whoever drives the game writes the file over and over), so they go by a
// scene's start alone: the first picture with the eye out of play's place or from a scripted camera straight after one of play's, hands of the mod's drawn.
// Asked for in the middle of a scene they wait for the next one; a scene with no hand of the mod's in it (a mission's first) leaves them asked for.
struct Film {
    bool play = false;  // asked for, and the last picture was play's
};
inline bool FilmBegins(Film& f, bool asked, const Picture& p) {
    const bool scene = p.eyeOut || p.run > 0, begins = asked && f.play && scene && p.hands;
    f.play = asked && !scene;
    return begins;
}

// ---- A scene's tail: no arm hovering (weapon.txt "hoverout 0/1", 0 the default and with no line; skin.cpp's HoverOutDraw, told each picture's camera by
// xr_runtime.cpp; asked whatever "scenestart" says) ----
// What was seen (Comrades as Dima, 2026-12-17: Vladimir stops him on the way out of the stock exchange, the gas mask comes off, he watches the police and
// the enemies fight): "I could see my hand hover, mostly my right hand ... it's like it has another gun". The log, 08:58:47 to 08:59:42: one scripted
// camera for 54 s; its own arms (the mask taken off) drawn with the eye out of play's place for 23 s; then, the eye back in play's place under the same
// camera for its last 31 s, no gun drawn, no hand of the mod's due (free hands asleep, bare and empty hands off in a scripted moment), no quick-time
// event: every one of his draws went as the game sent it (6,600 to 6,900 every 10 s, none placed), the right hand shaped round the gun the game wasn't
// drawing, seen through the scene's views, which the body lock turns with the head: before the eyes wherever he looked.
// Why. A scene's own arms are drawn with the eye out of play's place (every scene's camera in that log whose eye went out kept it out till the camera's end,
// but this one and the railing's fist fight); back in play's place under the scene's camera, what the game draws is play's arms again, posed for the gun it
// hides while the camera lasts.
// So, with the word at 1 (TailStep, once a picture as it's handed over): in a scripted camera's run whose eye has been out of play's place, each picture
// with the eye back in it, seen there, no hand of the mod's due (SceneHandsDue: no gun of the hands' drawn in the 30 pictures before, no empty hands,
// knife, bare arms or throw) and no quick-time event in the run so far (input::QteAnyLive: a fight's arms and a prompt's are the scene's own, kept to the
// run's end): nothing of the player's first person is drawn in the picture to come (his arms' and body's draws, Dima's seven and the Marines' six, left
// out where they'd go as the game sent them). The eye out again, a gun or a hand due, the camera gone: drawn as before. A ride (the eye in play's place
// all along: never out), a fight or a prompt, a scene whose arms stay out of play's place to its camera's end: every picture as before. With the word at
// 0 nothing here is asked: as before.
// OFF by default since 2026-12-22: seen in the running game it takes a scene's OWN hands away. The log above isn't the gas mask's scene but Vladimir's death at the
// archway (54.47 s long, three plays of the owner's the same to 0.03 s), whose camera goes in and out of play's place (a box of 4 x 5 x 4 m) four times: his hand at
// the dying man's collar was gone (S: army\looks\k2leftflick), his arm in the clasp from one picture to the next. In the gas mask's scene it never acted once.
// Told by the hands themselves instead: hangarms.h.
constexpr bool kHoverOutByDefault = false;
struct TailPicture {
    int run = 0;             // as Picture::run
    bool eyeOut = false;     // as Picture::eyeOut
    bool eyePlay = false;    // its views' eye seen in play's place, the newest (out of it not since): this picture's or the one before's
    bool hands = false;      // as Picture::hands
    bool quickTime = false;  // a quick-time trigger live, a key awaited, a fight's prompt or run, or the fights not read
};
struct Tail {
    bool wasOut = false;  // the eye out of play's place in this scripted camera's run
    bool barred = false;  // a quick-time event in it: none of its pictures left out
    int calm = 0;         // pictures in a row from no scripted camera (a scene's own cut may miss one or two: kCalm)
    bool out = false;     // the picture to come: nothing of the player's drawn
};
// Once a picture, as it's handed over and before the next one's draws: Tail::out is the next picture's word, the same for every draw of it.
inline bool TailStep(Tail& t, const TailPicture& p) {
    if (p.run <= 0) {
        if (++t.calm >= kCalm)
            t = Tail{};
        t.out = false;
        return false;
    }
    t.calm = 0;
    t.wasOut = t.wasOut || p.eyeOut;
    t.barred = t.barred || p.quickTime;
    t.out = t.wasOut && !t.barred && !p.eyeOut && p.eyePlay && !p.hands;
    return t.out;
}

}  // namespace scenestart
