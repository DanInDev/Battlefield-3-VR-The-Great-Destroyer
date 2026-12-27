// Ladders hand over hand, or with the stick, in the game (src/ladder.h has the rules and what the game's ladder is).

#include "ladder.h"

#include <windows.h>

#include <atomic>

#include "handpose.h"
#include "input.h"
#include "laddergrab.h"
#include "log.h"
#include "togetherpolicy.h"

namespace ladder {
namespace {

std::atomic<bool> g_on{kOnByDefault};
std::atomic<int> g_said{-1};
Read g_read;
Hands g_hands;
Climb g_climb;
Sling g_sling;
SlingOut g_slingNow;
bool g_drawAsked = false;  // the gun asked back last frame
float g_handClimb = 0.0f;  // the hands' wanted climb, this frame's
bool g_was = false;        // on a ladder last frame
Show g_show;               // whose hands are drawn on it
std::atomic<bool> g_own{false};  // ... for every thread, as HandsFrame left it (before the picture's draws)
bool g_stickNow = false;   // the stick gave the last throttle
// laddergrab.h's: a ladder taken from the floor, the foot, and the bars the hands are on.
laddergrab::Grab g_grab;
laddergrab::Foot g_foot;
laddergrab::Hold g_holdAt[2];
int g_place = -1;             // the ladder he's at or on, of laddergrab::kPlaces
bool g_atBars[2] = {};
bool g_going = false;         // he's being walked onto one
std::atomic<bool> g_stickOver{laddertop::kStickByDefault};  // weapon.txt "ladderstick"
laddertop::Over g_over;
bool g_byStickOver = false;   // his own stick takes him out over one from above: the look held down for that
bool g_lookDown = false;      // ... from above: the look written to the game held down (laddertop.h)
float g_goStick[2] = {}, g_ownStick[2] = {};  // the stick for that, and his own (x right, y ahead of his head)
bool g_stepOff = false;       // his feet are down and his hands are done with it
bool g_tookOne = false;       // a hand took a ladder in this frame
float g_signOff[3] = {};
constexpr ULONGLONG kStepFresh = 100;  // ms
ULONGLONG g_stepAt = 0;       // the hands' step last ran
bool g_signHere = false;
float g_stood[3] = {};        // where he stood by the ladder before he was on it (ladder space)
LARGE_INTEGER g_stickAt{};
// The ladder being climbed, for its last line.
struct Tale {
    ULONGLONG from = 0;
    float start = 0.0f, last = 0.0f, most = 0.0f;      // m up it
    float byStick = 0.0f, byHands = 0.0f;              // m climbed, either way, while each gave the throttle
    float fastest = 0.0f;                              // the biggest throttle the game took
    int source = 0;                                    // who gave the last throttle: 1 the stick, 2 the hands
    bool lookSaid = false;                             // the look kept up, said
} g_tale;
int g_lines = 0;
constexpr int kMostLines = 400;
bool g_missSaid[5] = {};

bool Line() {
    if (g_lines == kMostLines)
        Log("Ladder: more isn't logged (%d lines so far)", g_lines);
    return g_lines++ < kMostLines;
}

float Seconds(LARGE_INTEGER& last) {
    static LARGE_INTEGER frequency{};
    LARGE_INTEGER now;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    const float s = last.QuadPart ? static_cast<float>(static_cast<double>(now.QuadPart - last.QuadPart) / static_cast<double>(frequency.QuadPart)) : 0.0f;
    last = now;
    return s < 0.1f ? s : 0.1f;
}

}  // namespace

void SetOn(bool on) {
    g_on.store(on, std::memory_order_relaxed);
    if (g_said.exchange(on ? 1 : 0) == (on ? 1 : 0))
        return;
    if (on)
        Log("Ladder: hand over hand on (weapon.txt ladderhands 1): on a ladder an empty hand held out and squeezed takes a rung, pulled down it climbs up; the "
            "stick forward is up and back down whatever way the head looks; the gun let go of goes to its holster, back in its hand after");
    else
        Log("Ladder: as the game has it (weapon.txt ladderhands 0%s)", kOnByDefault ? "" : ", the default");
}

void SetStickOver(bool on) {
    if (g_stickOver.exchange(on, std::memory_order_relaxed) != on)
        Log("Ladder: the stick alone out over a ladder from the floor above: %s", on ? "the look given to the game held 20 degrees down for it, so it takes him (weapon.txt ladderstick 1)"
                                                                                      : "as the game has it (weapon.txt ladderstick 0, the default)");
}

bool On() {
    return g_on.load(std::memory_order_relaxed) && togetherpolicy::On(togetherpolicy::Feature::kLadders);
}

void Note(const Read& r) {
    const bool now = On() && r.ok && r.climbing;
    if (!r.ok && r.miss != Miss::kNoPhysics && r.miss != Miss::kNone && !g_missSaid[static_cast<int>(r.miss)]) {
        g_missSaid[static_cast<int>(r.miss)] = true;
        Log("Ladder: not read: %s (state %d); the stick as before meanwhile", MissName(r.miss), r.state);
    }
    if (now && !g_was) {
        g_hands = Hands{};
        g_hands.ahead = kOwed;
        g_climb = Climb{};
        g_foot = laddergrab::Foot{};
        g_stepOff = false;
        if (g_place = laddergrab::AtFoot(r.foot); g_place < 0 && Line())
            Log("Ladder: no ladder of the campaign's known at this foot: the hands climb it, but stay where the controllers are");
        g_handClimb = 0.0f;
        g_show = Show{};
        g_stickNow = false;
        g_tale = Tale{};
        g_tale.from = GetTickCount64();
        g_tale.start = g_tale.last = g_tale.most = r.up;
        if (Line())
            Log("Ladder: on: %.2f m high, %.2f m up it%s, phase %d, the look %.0f degrees, the foot at %.2f %.2f %.2f facing %.2f %.2f; just before it he stood %.2f off its line, %.2f beside", r.height, r.up,
                r.fromTop || r.phase == kOnFromTop ? " (from the top)" : "", r.phase, r.pitch * 57.29578f, r.foot[0], r.foot[1], r.foot[2], r.faces[0],
                r.faces[2], g_stood[2], g_stood[0]);
    } else if (!now && g_was) {
        for (Hold& h : g_hands.hold)
            h = Hold{};
        g_handClimb = 0.0f;
        g_show = Show{};
        g_own.store(false, std::memory_order_relaxed);
        if (Line())
            Log("Ladder: off after %.1f s (state %d%s): from %.2f to %.2f m up it, the highest %.2f; %.2f m by the stick, %.2f m by the hands (%d rungs, %.2f m "
                "pulled); the biggest throttle the game took %.2f",
                static_cast<double>(GetTickCount64() - g_tale.from) / 1000.0, r.state, On() ? "" : ", turned off", g_tale.start, g_tale.last, g_tale.most,
                g_tale.byStick, g_tale.byHands, g_hands.rungs, g_hands.pulled, g_tale.fastest);
    } else if (now) {
        if (g_read.phase == kStart && r.phase != kStart)
            g_tale.start = g_tale.last = g_tale.most = r.up;  // (the first tick's height is the ladder's before)
        const float step = std::fabs(r.up - g_tale.last);
        (g_tale.source == 2 ? g_tale.byHands : g_tale.byStick) += g_tale.source ? step : 0.0f;
        g_tale.last = r.up;
        g_tale.most = (std::max)(g_tale.most, r.up);
        g_tale.fastest = (std::max)(g_tale.fastest, std::fabs(r.throttle));
        if (r.phase != g_read.phase && Line())
            Log("Ladder: phase %d to %d at %.2f of %.2f m", g_read.phase, r.phase, r.up, r.height);
    }
    g_was = now;
    g_read = r;
}

bool Climbing() {
    return g_was;
}

bool HandsLive() {
    return g_was && g_read.phase <= kClimb && !input::QteFightHolds();
}

bool OwnHands() {
    return g_own.load(std::memory_order_relaxed);
}

bool Working() {
    return On() || g_was || g_sling.ours || g_slingNow.stows || g_slingNow.drawSide >= 0;
}

float LookPitch(float pitch) {
    if (g_lookDown && !g_was && On() && GetTickCount64() - g_stepAt <= kStepFresh)
        return laddertop::Look(pitch);
    const float held = HeldLook(g_was, pitch);
    if (held != pitch && std::isfinite(pitch) && !g_tale.lookSaid) {
        g_tale.lookSaid = true;
        if (Line())
            Log("Ladder: the look written to the game kept at %.0f degrees (aimed %.0f): below %.0f the game climbs the other way", held * 57.29578f,
                pitch * 57.29578f, kDownPitch * 57.29578f);
    }
    return held;
}

bool OnRung(int side) {
    return (side == 0 || side == 1) && ((g_was && g_hands.hold[side].on) || (On() && g_grab.side == side));
}

bool AtBars(int side) {
    return (side == 0 || side == 1) && ((On() && g_atBars[side]) || OnRung(side));
}

bool Approach(float x, float y, float& toX, float& toY) {
    g_ownStick[0] = x, g_ownStick[1] = y;
    if (!g_going || g_was || !On() || GetTickCount64() - g_stepAt > kStepFresh)
        return false;
    toX = g_goStick[0], toY = g_goStick[1];
    return true;
}

bool GloveNow(int side, int mesh, float world[12], float (*bones)[12]) {
    if (!g_was || g_place < 0 || !OwnHands() || !g_hands.hold[side].on || g_holdAt[side].spot.bar < 0)
        return false;
    const laddergrab::Place& p = laddergrab::kPlaces[g_place];
    const laddergrab::Spot& s = g_holdAt[side].spot;
    float on[12];
    laddergrab::GloveOn(s, side, mesh, on);
    for (int c = 0; c < 4; ++c) {
        const float v[3] = {on[c], on[4 + c], on[8 + c]};
        float w[3];
        laddergrab::ToWorld(p, v, w, c == 3);
        world[c] = w[0], world[4 + c] = w[1], world[8 + c] = w[2];
    }
    // (One hand's fingers on one bar: posed as it takes another.)
    static float s_bones[2][handpose::kBones][12];
    static int s_as[2] = {-1, -1};
    if (const int as = s.bar * 3 + mesh; as != s_as[side])
        s_as[side] = as, handpose::PoseJoints(laddergrips::Fingers(s.bar, side, mesh), 1.0f, s_bones[side], 1.0f);
    std::memcpy(bones, s_bones[side], sizeof(s_bones[side]));
    return true;
}

bool SignAt(float* off) {
    if (g_signHere && off)
        std::memcpy(off, g_signOff, sizeof(g_signOff));
    return g_signHere && On();
}

bool AtOne() {
    return On() && g_place >= 0;
}

bool HandTook() {
    return g_tookOne;
}

SlingOut SlingNow() {
    return g_slingNow;
}

void HandsFrame(const HandsIn& in, const GunIn& gun, const float* roomToArms, const int* origin) {
    g_slingNow = SlingOut{};
    g_stepAt = GetTickCount64();
    if (gun.newLife)
        g_sling = Sling{}, g_grab = laddergrab::Grab{};
    // A ladder within reach: a squeeze at it takes it (laddergrab.h).
    static const char* const kSide[2] = {"left", "right"};
    laddergrab::Out grab;
    g_atBars[0] = g_atBars[1] = g_going = g_lookDown = g_signHere = g_tookOne = false;
    if (On() && roomToArms && origin) {
        const auto world = [&](const float at[3], float w[3], bool point) {
            for (int i = 0; i < 3; ++i)
                w[i] = roomToArms[i * 4] * at[0] + roomToArms[i * 4 + 1] * at[1] + roomToArms[i * 4 + 2] * at[2] +
                       (point ? roomToArms[i * 4 + 3] + static_cast<float>(origin[i]) : 0.0f);
        };
        float eye[3];
        world(in.eye, eye, true);
        if (!g_was)
            g_place = laddergrab::Near(eye);
        laddergrab::In gi;
        gi.dt = in.dt;
        gi.climbing = g_was;
        gi.place = g_place;
        gi.ready = !g_was && in.still && g_read.ok && g_read.state == 0 && g_place >= 0 && !input::QteFightHolds();
        const float right[2] = {-in.look[1], in.look[0]};
        if (g_place >= 0) {
            const laddergrab::Place& p = laddergrab::kPlaces[g_place];
            laddergrab::ToLadder(p, eye, gi.eye);
            laddergrab::ToLadder(p, in.body, gi.body);
            // (Not told, or not his: the head's middle, and the way it looks.)
            if (!in.haveBody || !(std::hypot(gi.body[0] - gi.eye[0], gi.body[2] - gi.eye[2]) < 0.8f))
                std::memcpy(gi.body, gi.eye, sizeof(gi.body));
            // (His feet themselves, when read and under his eyes.)
            if (float feet[3]; g_read.haveAt) {
                laddergrab::ToLadder(p, g_read.at, feet);
                if (std::hypot(feet[0] - gi.body[0], feet[2] - gi.body[2]) < 0.4f && std::fabs(gi.eye[1] - 1.2f - feet[1]) < 1.2f)
                    std::memcpy(gi.body, feet, sizeof(gi.body)), gi.feet = true;
            }
            float faces[3] = {in.aim[0], 0.0f, in.aim[1]};
            if (const float look[3] = {in.look[0], 0.0f, in.look[1]}; !in.haveAim)
                world(look, faces, false);
            gi.out = faces[0] * p.faces[0] + faces[2] * p.faces[1];
            const float push[3] = {in.look[0] * g_ownStick[1] + right[0] * g_ownStick[0], 0.0f, in.look[1] * g_ownStick[1] + right[1] * g_ownStick[0]};
            float w[3], l[3];
            world(push, w, false), laddergrab::ToLadder(p, w, l, false);
            gi.stick[0] = l[0], gi.stick[1] = l[2];
        }
        for (int s = 0; s < 2; ++s) {
            const HandIn& h = in.hand[s];
            laddergrab::HandAt& a = gi.hand[s];
            a.tracked = h.tracked, a.read = h.read, a.free = h.free, a.openGun = h.openGun && gun.awake, a.holster = h.atHolster, a.atGun = h.atGun, a.atAmmo = h.atAmmo, a.fromGun = h.fromGun, a.squeeze = h.squeeze;
            gi.y[s] = h.at[1];
            if (g_place >= 0) {
                float w[3];
                world(h.at, w, true), laddergrab::ToLadder(laddergrab::kPlaces[g_place], w, a.at);
            }
        }
        const int side = g_grab.side;
        const float waited = g_grab.waited;
        grab = laddergrab::Step(g_grab, gi);
        const bool wants = g_stickOver.load(std::memory_order_relaxed) && gi.ready && !grab.down && !grab.push && gi.eye[1] > laddergrab::kPlaces[g_place].height + laddergrab::kFromAbove && laddertop::StickOut(gi.body, gi.stick, gi.out);
        const bool over = laddertop::StepOver(g_over, wants, std::hypot(gi.stick[0], gi.stick[1]) < 0.2f, input::FireButtonHeld(), in.dt);
        if (over && !g_byStickOver && Line())
            Log("Ladder: his stick takes him out over %s from the floor above (he stands %.2f off it, %.2f beside; the look the game has %.0f degrees): the look given to it held 20 degrees down, so it "
                "puts him on it", laddergrab::kKinds[laddergrab::kPlaces[g_place].kind].name, gi.body[2], gi.body[0], g_read.pitch * 57.29578f);
        g_byStickOver = over;
        g_lookDown = grab.down || over;
        g_atBars[0] = grab.close[0], g_atBars[1] = grab.close[1];
        if (g_going = grab.push; g_going) {
            const float l[3] = {grab.way[0], 0.0f, grab.way[1]};
            float w[3], room[2] = {};
            laddergrab::ToWorld(laddergrab::kPlaces[g_place], l, w, false);
            for (int i = 0; i < 3; ++i)  // (back into the room: the turn's transpose)
                room[0] += roomToArms[i * 4] * w[i], room[1] += roomToArms[i * 4 + 2] * w[i];
            g_goStick[0] = room[0] * right[0] + room[1] * right[1], g_goStick[1] = room[0] * in.look[0] + room[1] * in.look[1];
        }
        if (grab.no >= 0 && Line())
            Log("Ladder: the %s hand's squeeze at the ladder doesn't take it: %s", kSide[grab.no], grab.why);
        if (grab.took >= 0) {
            g_tookOne = true;
            input::Buzz(grab.took, 0.5f, 0.03f);
            const float* at = gi.hand[grab.took].at;
            if (Line())
                Log("Ladder: the %s hand takes %s from the %s (%.2f beside its middle, %.2f up it, %.2f off it; his eyes %.2f off it, %.2f up it, he stands %.2f "
                    "off it, %.0f degrees off the way out): walked onto it, no use key%s%s", kSide[grab.took], laddergrab::kKinds[laddergrab::kPlaces[g_place].kind].name, g_grab.above ? "floor above" : "ground", at[0], at[1],
                    at[2], gi.eye[2], gi.eye[1], gi.body[2], std::acos(std::clamp(gi.out, -1.0f, 1.0f)) * 57.29578f, g_grab.openGun ? "; the gun in it to its holster" : "",
                    g_grab.above ? "; the look given to the game held 20 degrees down till it has him (it takes nobody from above who looks less than 10 down)" : "");
        }
        if (grab.end == laddergrab::End::kOn) {
            if (Line())
                Log("Ladder: he's on it %.2f s after the %s hand's squeeze (he stood %.2f off it, %.2f beside, as last seen before it)%s", static_cast<double>(waited), kSide[side], g_stood[2], g_stood[0],
                    g_grab.holds ? ", that hand on it" : " (that hand open again: he stays there)");
            laddergrab::Begin(g_grab, g_hands, gi.y[side]);
        } else if (grab.end != laddergrab::End::kNone && Line()) {
            Log("Ladder: the %s hand's take given up after %.2f s: %s (his eyes %.2f beside, %.2f off, %.2f up it; he stands %.2f off it, %.2f up it; the look the game has %.0f degrees)", kSide[side],
                static_cast<double>(waited), laddergrab::EndName(grab.end), gi.eye[0], gi.eye[2], gi.eye[1], gi.body[2], gi.body[1], g_read.pitch * 57.29578f);
        }
        if (!g_was)
            std::memcpy(g_stood, gi.body, sizeof(g_stood));
        if (g_signHere = gi.ready && g_grab.side < 0 && gi.eye[2] > 0.0f && std::hypot(gi.eye[0], gi.eye[2]) < 1.6f && gi.eye[1] < laddergrab::kPlaces[g_place].height; g_signHere) {
            const laddergrab::Place& p = laddergrab::kPlaces[g_place];  // (at the height of his chest, on its middle)
            const float l[3] = {0.0f, gi.eye[1] - 0.25f, 0.06f};
            float w[3];
            laddergrab::ToWorld(p, l, w);
            for (int i = 0; i < 3; ++i)
                g_signOff[i] = roomToArms[i] * (w[0] - eye[0]) + roomToArms[4 + i] * (w[1] - eye[1]) + roomToArms[8 + i] * (w[2] - eye[2]);
        }
    } else {
        g_grab.side = -1;
    }
    if (!g_was && !g_sling.ours && g_grab.side < 0) {
        g_sling.stowedWas = gun.awake ? gun.stowed : g_sling.stowedWas;
        g_sling.onFor = 0.0f;
        NoteGrip(g_sling, gun.awake && gun.held, gun.trigger, gun.barrel);
        return;
    }
    // (A room point in the world's axes from the ladder's foot.)
    const auto fromFoot = [&](const float at[3], float w[3]) {
        for (int i = 0; i < 3; ++i)
            w[i] = roomToArms[i * 4] * at[0] + roomToArms[i * 4 + 1] * at[1] + roomToArms[i * 4 + 2] * at[2] + roomToArms[i * 4 + 3] +
                   static_cast<float>(origin[i]) - g_read.foot[i];
    };
    HandsOut o;
    if (g_was) {
        HandsIn hands = in;
        for (HandIn& h : hands.hand) {
            h.openGun = h.openGun && gun.awake;
            if (roomToArms && origin) {
                float hand[3], neck[3];
                fromFoot(h.at, hand), fromFoot(in.neck, neck);
                h.away = Away(hand, neck);
            }
        }
        o = StepHands(g_hands, hands, g_read);
        g_handClimb = o.climb;
        const bool ownWas = g_show.own;
        if (StepShow(g_show, HandsLive(), o.any, g_stickNow, in.dt) != ownWas && Line())
            Log("Ladder: the hands drawn at %.2f m are %s", g_read.up,
                g_show.own ? (o.any ? "his own (one holds the ladder)" : "his own (the stick at rest)")
                           : g_read.phase > kClimb ? "the game's (it moves him at the top itself)" : "the game's (the stick climbs)");
        g_own.store(g_show.own, std::memory_order_relaxed);
        // The bar each hand is on, and his feet on the ground.
        g_tookOne = g_tookOne || o.took >= 0;
        for (int s = 0; s < 2; ++s) {
            float w[3], l[3] = {};
            const bool on = g_hands.hold[s].on && g_place >= 0 && roomToArms && origin && HandsLive();
            if (on) {
                fromFoot(in.hand[s].at, w);
                for (int i = 0; i < 3; ++i)
                    w[i] += g_read.foot[i];
                laddergrab::ToLadder(laddergrab::kPlaces[g_place], w, l);
            }
            const int slips = g_holdAt[s].slips;
            if (laddergrab::StepHold(g_holdAt[s], on, on ? &laddergrab::kPlaces[g_place] : nullptr, l, g_holdAt[1 - s].spot, g_stickNow ? laddergrab::kSlipsStick : laddergrab::kSlips) && Line()) {
                const laddergrab::Spot& spot = g_holdAt[s].spot;
                Log("Ladder: the %s hand closes round %s at %.2f up it, %.0f cm from where the hand is%s", kSide[s],
                    spot.rail ? (spot.at[0] < 0.0f ? "the left rail" : "the right rail") : "a rung", spot.at[1], spot.apart * 100.0f,
                    g_holdAt[s].slips > slips && slips >= 0 && g_holdAt[s].slips ? " (its last hold out of reach)" : "");
            }
        }
        if (const bool offWas = g_stepOff; (g_stepOff = laddergrab::StepFoot(g_foot, g_read, g_hands, o.any, in.dt)) && !offWas && Line())
            Log("Ladder: his feet on the ground at %.2f m and %s: off it", g_read.up, o.any ? "the hand pushes on down" : "no hand on it");
    } else {
        g_holdAt[0] = g_holdAt[1] = laddergrab::Hold{};
    }
    if (o.let >= 0 && Line())
        Log("Ladder: the %s hand off its rung at %.2f m%s%s", kSide[o.let], g_read.up, o.letUnseen ? " (not seen)" : "",
            o.any ? "" : ": neither holds, he stays there");
    if (o.no >= 0 && Line())
        Log("Ladder: the %s hand's squeeze at %.2f m takes no rung: %s", kSide[o.no], g_read.up, NoName(o.why));
    if (o.took >= 0) {
        input::Buzz(o.took, 0.5f, 0.03f);
        const float* at = in.hand[o.took].at;
        const float dx = at[0] - in.neck[0], dz = at[2] - in.neck[2];
        char where[96] = "";
        if (roomToArms && origin) {  // (where on the ladder: ahead of its line by the way it faces, beside it, and up it)
            float w[3];
            fromFoot(at, w);
            sprintf_s(where, "; on the ladder %.2f m off its line, %.2f beside it, %.2f up it", w[0] * g_read.faces[0] + w[2] * g_read.faces[2],
                      w[0] * g_read.faces[2] - w[2] * g_read.faces[0], w[1]);
        }
        if (Line())
            Log("Ladder: the %s hand on a rung at %.2f m (%.2f m out from the neck, %.2f %s it%s)%s", kSide[o.took], g_read.up, std::sqrt(dx * dx + dz * dz),
                std::fabs(at[1] - in.neck[1]), at[1] > in.neck[1] ? "above" : "below", where, o.sling >= 0 ? ", the gun in it to its holster" : "");
    }
    SlingIn si;
    si.dt = in.dt;
    si.on = g_was || g_grab.side >= 0;
    si.awake = gun.awake;
    si.held = gun.held;
    si.stowed = gun.stowed;
    si.trigger = gun.trigger, si.barrel = gun.barrel;
    for (int s = 0; s < 2; ++s) {
        si.open[s] = in.hand[s].read && in.hand[s].squeeze < kArm;
        si.ready[s] = gun.ready[s];
    }
    si.asked = grab.took >= 0 && g_grab.openGun ? grab.took : o.sling;
    const bool oursWas = g_sling.ours;
    const bool drawWas = g_drawAsked;
    g_slingNow = StepSling(g_sling, si);
    if (!oursWas && g_sling.ours && Line())
        Log("Ladder: the gun is on its sling for the climb (back in the %s hand off the ladder)", kSide[g_sling.side]);
    g_drawAsked = g_slingNow.drawSide >= 0;
    if (g_drawAsked && !drawWas && Line())
        Log("Ladder: off it: the gun back in the %s hand", kSide[g_slingNow.drawSide]);
    else if (oursWas && !g_sling.ours && gun.stowed && Line())
        Log("Ladder: the gun not taken back by the %s hand within %.0f s of its opening (full, or not seen): it stays put away", kSide[g_sling.side], kBackMost);
}

bool Stick(float stickY, float& y) {
    const float dt = Seconds(g_stickAt);
    if (!g_was)
        return false;
    const ClimbOut o = StepClimb(g_climb, g_read, stickY, g_handClimb, dt);
    g_stickNow = o.stick;
    g_hands.mix.stick = o.mine;
    g_tale.source = o.stick ? 1 : o.y != 0.0f ? 2 : g_tale.source;
    if (o.turned && Line())
        Log("Ladder: the soldier went the other way for a throttle of %.2f (the look %.0f degrees, from the top %s): the throttle turned round from here",
            o.y, g_read.pitch * 57.29578f, g_read.fromTop ? "yes" : "no");
    y = g_stepOff && !o.stick && g_read.phase == kClimb ? -1.0f : o.y;  // (his feet down, his hands done with it: the game's own step off)
    return true;
}

}  // namespace ladder
