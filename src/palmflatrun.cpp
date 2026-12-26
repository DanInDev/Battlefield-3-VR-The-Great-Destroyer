#include "palmflatrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>

#include "fingerfollow.h"
#include "glideease.h"
#include "glideride.h"
#include "glidewhole.h"
#include "ground.h"
#include "handglide.h"
#include "input.h"
#include "log.h"
#include "loosefollow.h"
#include "loosepushrun.h"
#include "loosethingsrun.h"
#include "handahead.h"
#include "palmflat.h"
#include "palmgaprun.h"
#include "palmonto.h"
#include "palmskinrun.h"
#include "palmslide.h"
#include "shapenearrun.h"
#include "skin.h"
#include "solid.h"
#include "solidrun.h"

namespace {

std::atomic<bool> g_any{palmflat::kOnByDefault}, g_log{false};
std::atomic<bool> g_gaps{palmgap::kOnByDefault};      // weapon.txt "palmgap": likewise, with the hand that slides (palmgap.h)
std::atomic<bool> g_slides{palmslide::kOnByDefault};  // weapon.txt "handslide": on without its line, with the flat hand alone (palmslide.h)

// The frame's own (hands::Update's thread alone).
palmflat::Hand g_hand[2];
palmflat::HandIn g_in[2];
float g_bones[2][handpose::kBones][12];
palmflat::HandOut g_out[2];
palmonto::State g_gap[2];
handahead::Last g_room;  // the way into the world, as last known
bool g_asks = false;  // its hands were stepped this frame: their rays not added yet

// weapon.txt "handglide 1/2" (handglide.h): one rule on the things' own faces, in the place of palmflat.h's and palmslide.h's for a hand whose surroundings are known so.
std::atomic<int> g_glide{handglide::kByDefault};
std::atomic<bool> g_glideLog{false};
glideride::State g_ride[2];
glidewhole::State g_whole[2];
glideease::State g_ease[2];
nearfaces::Near g_near[2];
bool g_glides[2] = {};

bool Glides(int way, int s, const palmflat::HandIn& p) {
    if (way == 0 || !p.open || !p.skin || loosepushrun::Holds(s)) {
        glideride::Forget(g_ride[s]), glidewhole::Forget(g_whole[s]);
        return false;
    }
    // Round the middle between the real palm and the drawn one.
    float real[3], drawn[3], middle[3];
    solid::Place(p.glove, p.skin->centre, real);
    real[1] += p.lift;
    const bool apart = way == 1 ? glideride::Drawn(g_ride[s], p.origin, drawn) : glidewhole::Drawn(g_whole[s], p.origin, drawn);
    float off = 0.0f;
    for (int i = 0; i < 3; ++i) {
        middle[i] = apart ? 0.5f * (real[i] + drawn[i]) : real[i];
        off += apart ? (real[i] - drawn[i]) * (real[i] - drawn[i]) : 0.0f;
    }
    const float radius = std::fmin(nearfaces::kLook + 0.5f * std::sqrt(off), 0.75f);
    if (p.haveShoulder)
        shapenearrun::His(s, p.shoulder, real, p.origin);
    if (!shapenearrun::Round(s, p.origin, middle, radius, g_near[s])) {
        glideride::Forget(g_ride[s]), glidewhole::Forget(g_whole[s]);
        return false;
    }
    if (shapenearrun::Anew(s))  // (a loose piece he was in himself is there again, his hand still in it)
        glideride::Forget(g_ride[s]), glidewhole::Forget(g_whole[s]);
    return way == 1 ? glideride::Step(g_ride[s], p, g_near[s], g_out[s]) : glidewhole::Step(g_whole[s], p, g_near[s], g_out[s]);
}

const char* KindText(ground::What what) {
    switch (what) {
        case ground::kTerrain: return "the ground";
        case ground::kStatic: return "the level";
        case ground::kGroup: return "the level's group";
        case ground::kBreakable: return "something that breaks";
        case ground::kMoving: return "a car or a door";
        default: return "something";
    }
}

struct Cost {
    double sum = 0.0, worst = 0.0, cast = 0.0;  // (cast: its rays, on the game's own thread)
    int frames = 0, near_ = 0, rays = 0;
    ULONGLONG from = 0;
};
Cost g_cost;

// The hand as palmflat has it, put onto what's drawn where the game's own shape there stands off that (palmonto.h).
void OntoDrawn(int s, const palmflat::Hand& h, const palmflat::HandIn& p, palmgap::Look& look) {
    palmonto::State& g = g_gap[s];
    palmonto::Look(h, p, look);
    static palmgaprun::Answer s_last[2];
    palmgaprun::Answer& a = s_last[s];
    if (palmgaprun::Take(s, a) && palmgap::Met(g.gap, a.look, a.sure, a.off))
        g.said = false;
    static ULONGLONG s_said[2] = {};
    if (const float by = palmonto::Put(g, h, p, look, g_out[s]); by >= palmgap::kLeast && !g.said && GetTickCount64() - s_said[s] >= 2000) {
        g.said = true;
        s_said[s] = GetTickCount64();
        const float off = g.gap.off;
        Log("Palm: under the %s hand what's drawn is %.1f cm %s the game's own shape of %s (material %d; the eyes say %.1f and %.1f cm, %d and %d places): it's being laid on that, %.1f cm so far", s == 0 ? "left" : "right",
            static_cast<double>(std::fabs(off) * 100.0f), off < 0.0f ? "behind" : "before", KindText(h.what), h.material, static_cast<double>(a.seen[0].off * 100.0f), static_cast<double>(a.seen[1].off * 100.0f),
            a.seen[0].flat, a.seen[1].flat, static_cast<double>(by * 100.0f));
    }
}

uint32_t MetThere(const palmflat::Hand& h, const palmflat::HandIn& p) {  // (what its rays met where it is: weapon.txt "loosegrab 1")
    const float place[3] = {p.ride.p[0] + static_cast<float>(p.origin[0]), p.ride.p[1] + static_cast<float>(p.origin[1]), p.ride.p[2] + static_cast<float>(p.origin[2])};
    return loosefollow::Met(h, place);
}

}  // namespace

namespace palmflatrun {

void ReadWords(const char* text) {
    const palmflat::Word w = palmflat::Read(text ? text : "");
    const bool was = g_any.exchange(w.on, std::memory_order_relaxed);
    g_log.store(w.log, std::memory_order_relaxed);
    const bool slides = palmslide::Read(text ? text : ""), slid = g_slides.exchange(slides, std::memory_order_relaxed);
    if (w.on && (slides != slid || !was))
        Log("Palm: it %s", slides ? "slides along what it touches, round every edge, and lets go only where the way back to the hand is free (weapon.txt handslide 0: as before)"
                                  : "is laid on one face at a time and lets go by depth (weapon.txt says \"handslide 0\")");
    const handglide::Word glide = handglide::Read(text ? text : "");
    g_glideLog.store(glide.log, std::memory_order_relaxed);
    if (const int before = g_glide.exchange(glide.way, std::memory_order_relaxed); before != glide.way)
        Log("Palm: a free hand %s (weapon.txt handglide %d)", glide.way ? "goes by one rule on the things' own faces, where those are known" : "goes by its rays", glide.way);
    shapenearrun::ReadWords(text ? text : "");
    const bool gaps = palmgap::ReadWord(text ? text : ""), gapped = g_gaps.exchange(gaps, std::memory_order_relaxed);
    if (w.on && slides && gaps != gapped)
        Log("Palm: a hand lies %s", gaps ? "on what's drawn, by the picture's own depth (weapon.txt palmgap 1)" : "on the game's own shapes (weapon.txt palmgap 0)");
    static bool s_said = false, s_kept = false;
    if (w.kept && !s_kept)
        Log("Palm: a free hand on a wall as tracked: weapon.txt says \"solidhands 0\", and \"palmflat\" goes with the hands' stops (take that line away for it)");
    else if (was != w.on || (w.on && !s_said)) {
        s_said = true;
        Log("Palm: a free hand on a wall, a floor, a desk, a car %s", w.on ? "lies flat on it, its fingers by what they touch (weapon.txt palmflat 1); it stops at walls with it" : "as tracked (palmflat off)");
    }
    s_kept = w.kept;
    if (!w.on || !slides || !gaps)
        palmgaprun::Want(nullptr);
}

bool Taken(const char* line) {
    return palmflat::Taken(line) || palmslide::Taken(line) || palmgap::Taken(line) || handglide::Taken(line) || shapenearrun::Taken(line);
}

bool On() {
    return g_any.load(std::memory_order_relaxed);
}

bool Slides() {
    return On() && g_slides.load(std::memory_order_relaxed);
}

void Answered(const ground::FanAnswer& a) {
    shapenearrun::Answered(a);    // ("shapenear 2": what they met against the shapes' own faces)
    loosethingsrun::Answered(a);  // (the small things the game moves: weapon.txt "loosegrab 1")
    for (int i = 0; i < a.n && i < ground::kFanMost; ++i)
        for (int side = 0; side < 2; ++side)
            if (ground::SweepHit moved; palmflat::Answer(g_hand[side], side, a.asked[i], loosethingsrun::Now(a.hit[i], a.at, moved), a.lost[i], a.at)) {
                g_cost.cast += a.lost[i] ? 0.0 : static_cast<double>(a.hit[i].micros);
                break;
            }
}

void Hands(const solid::World& w, const solid::FrameIn& f, float handMost, const solidrun::HandIn in[2], bool moved[2], const float move[2][3]) {
    g_asks = false;
    LARGE_INTEGER from, to, every;
    const bool log = g_log.load(std::memory_order_relaxed) || g_glideLog.load(std::memory_order_relaxed);
    if (log)
        QueryPerformanceCounter(&from);
    // (Not known for a picture, a wrong pair of one and a head: the last one's, for a moment. handahead.h)
    float toWorld[12] = {}, room[12] = {};
    int origin[3] = {};
    const bool have = Slides() ? handahead::Known(g_room, w.room, f.headPose, f.now, toWorld, room, origin) : w.room.have;
    if (!Slides() || w.room.have)
        std::memcpy(toWorld, w.toWorld, sizeof(toWorld)), std::memcpy(room, w.room.toWorld, sizeof(room)), std::memcpy(origin, w.room.origin, sizeof(origin));
    const bool open = f.shut == solid::Why::kHolds && have && solid::Fine(toWorld, 12);
    const int model = skin::BareArmsLately() ? 4 : skin::DimaArmsLately() ? 2 : 0;
    // (With him walking: where he'll be in this very picture. handahead.h)
    if (open && w.room.have && Slides())
        handahead::Ahead(w.room, f.headPose, w.toWorld, f.dt, toWorld);
    float back[12];  // the world less origin -> the head
    if (have) {
        const float at[3] = {toWorld[3], toWorld[7], toWorld[11]};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                back[i * 4 + j] = toWorld[j * 4 + i];
            back[i * 4 + 3] = -(toWorld[i] * at[0] + toWorld[4 + i] * at[1] + toWorld[8 + i] * at[2]);
        }
    }
    const loosethings::Known* const loose = loosethingsrun::Near(f.now);
    palmgap::Look looks[2];
    const bool gaps = Slides() && g_gaps.load(std::memory_order_relaxed);
    for (int s = 0; s < 2; ++s) {
        palmflat::Hand& h = g_hand[s];
        g_out[s].set = false;
        const solidrun::HandIn& q = in[s];
        palmflat::HandIn& p = g_in[s];
        p = palmflat::HandIn{};
        if (!(q.free || loosepushrun::Holds(s)) || !q.glove || !q.bones || !have) {
            // (In something's hands, or no hand of its own: what it takes hold of, it's at, at once.)
            palmflat::Forget(h);
            glideease::Forget(g_ease[s]);
            glideride::Forget(g_ride[s]), glidewhole::Forget(g_whole[s]), g_glides[s] = false;
            g_gap[s] = palmonto::State{};
            continue;
        }
        p.open = open;
        p.moving = w.room.moving;
        // (The floor he's on lifts what's drawn of this hand by so much, once this has said where it lies: solidrun.cpp gives that to hands.cpp.)
        p.lift = w.lift[1 + s];
        solid::Then(toWorld, q.glove, p.glove);
        std::memcpy(g_bones[s], q.bones, sizeof(g_bones[s]));
        p.bones = g_bones[s];
        for (int i = 0; i < 3; ++i)  // (a reload at a wall: from where it's drawn with the gun, as its rays are asked; that comes to it after, as the lift does)
            p.glove[i * 4 + 3] += w.carriedHand[s][i];
        solid::Turn(room, q.velocity, p.velocity);
        p.haveShoulder = q.haveShoulder;
        solid::Place(toWorld, q.shoulder, p.shoulder);
        if (moved[s])
            solid::Turn(toWorld, move[s], p.plain);
        p.skin = palmskinrun::Of(model + s);  // (null: its points aren't read yet)
        p.seen[0] = solid::Now(w, solid::kPalm0 + s, f.now);
        p.seen[1] = solid::Now(w, solid::kAhead0 + s, f.now);
        p.slides = Slides();
        if (p.slides)
            p.keep = solid::Now(w, solid::kKeep0 + s, f.now);
        p.deepMost = handMost;
        p.loose = loose;
        p.thumbLies = fingerfollow::ThumbStill();  // (weapon.txt "thumbstill": a thumb on its stick doesn't bend off the floor he crawls on)
        if (const solid::Floor& floor = w.floors[solid::kProbes + s]; floor.have && q.drawn) {
            // (Its height is under the palm as tracked: solid.h's StepUnder.)
            p.haveFloor = true;
            p.floorUp[0] = -floor.slope[0], p.floorUp[1] = 1.0f, p.floorUp[2] = -floor.slope[1];
            solid::Place(toWorld, q.palm, p.floorAt);
            p.floorAt[1] = floor.y - static_cast<float>(origin[1]);
        }
        p.dt = f.dt;
        p.now = f.now;
        std::memcpy(p.origin, origin, sizeof(p.origin));
        const bool latched = h.latched, blocked = h.slide.blocked;
        for (solid::Ray* r : {&p.seen[0], &p.seen[1], &p.keep})
            loosefollow::Seen(loose, p.origin, *r);
        loosefollow::Take(loose, h);  // (what it knows of a thing that moves goes with it: weapon.txt "loosegrab 1")
        const float going[3] = {p.velocity[0], p.velocity[1], p.velocity[2]};
        g_glides[s] = Glides(g_glide.load(std::memory_order_relaxed), s, p);
        if (g_glides[s])
            palmflat::Forget(h);
        else
            palmflat::Frame(h, p, g_out[s]);
        if (gaps && !g_glides[s])
            OntoDrawn(s, h, p, looks[s]);
        else
            g_gap[s] = palmonto::State{};
        if (g_glides[s] && p.loose)
            glidewhole::LiesOn(g_whole[s], p);  // (where, for the thing it pushes)
        if (!g_glides[s] || p.loose)
            loosepushrun::Hand(s, p, going, p.loose && p.ride.have && p.ride.what == ground::kMoving ? MetThere(h, p) : 0, g_out[s]);  // (it pushes a thing the game moves, or carries it and is drawn on it)
        if (g_glide.load(std::memory_order_relaxed))  // (from where the faces are known to where they aren't, and back: no hop)
            glideease::Over(g_ease[s], g_glides[s], p, g_out[s]);
        else
            glideease::Forget(g_ease[s]);
        static ULONGLONG s_saidGlide[2] = {};
        if (g_glideLog.load(std::memory_order_relaxed) && g_glides[s] && g_whole[s].c.touches && f.now - s_saidGlide[s] >= 1000) {
            char text[320];
            glidewhole::Say(g_whole[s], text, sizeof(text));
            s_saidGlide[s] = f.now;
            if (*text)
                Log("Palm: %s hand, by the faces: %s", s == 0 ? "left" : "right", text);
        }
        if (g_out[s].set) {
            float glove[12];
            g_out[s].glove[7] -= p.lift;  // (the lift comes to it after: hands.cpp's SolidLift)
            for (int i = 0; i < 3; ++i)
                g_out[s].glove[i * 4 + 3] -= w.carriedHand[s][i];
            solid::Then(back, g_out[s].glove, glove);
            std::memcpy(g_out[s].glove, glove, sizeof(glove));
            moved[s] = false;  // (drawn by Put, the solid world's own share in it)
        }
        static ULONGLONG s_landed[2] = {}, s_let[2] = {};
        const char* const which = s == 0 ? "left" : "right";
        if (g_out[s].landed) {
            input::Buzz(s, palmflat::Tap(g_out[s].landSpeed), 0.02f);
            if (f.now - s_landed[s] >= 1000) {
                s_landed[s] = f.now;
                if (g_glides[s])  // (the older rules know nothing of it then)
                    Log("Palm: the %s hand on %s (material %d) by its faces, came at %.2f m/s", which, KindText(static_cast<ground::What>(g_whole[s].c.what)), g_whole[s].c.material,
                        static_cast<double>(g_out[s].landSpeed));
                else
                    Log("Palm: the %s hand on %s (material %d): %s, %.0f degrees off facing it, %.1f cm in, came at %.2f m/s", which, KindText(h.what), h.material,
                        h.lay > 0.5f ? "laid flat" : h.gives ? "its fingers give way" : "rests on it", static_cast<double>(h.tilt), static_cast<double>(std::fmax(-h.height, 0.0f) * 100.0f),
                        static_cast<double>(g_out[s].landSpeed));
            }
        }
        // (Come onto something, or off it, a second and more after the last: where, how far in the real hand is, and why.)
        static ULONGLONG s_slid[2] = {};
        if (h.slide.blocked != blocked && f.now - s_slid[s] >= 1000) {
            s_slid[s] = f.now;
            if (h.slide.blocked)
                Log("Palm: the %s hand slides on %s (material %d), its way out (%.2f %.2f %.2f)", which, KindText(static_cast<ground::What>(p.ride.what)), p.ride.material, static_cast<double>(p.ride.n[0]),
                    static_cast<double>(p.ride.n[1]), static_cast<double>(p.ride.n[2]));
            else
                Log("Palm: the %s hand off it, %.1f cm from the real one: %s", which, static_cast<double>(solid::Length(p.slid) * 100.0f), h.slide.why);
        }
        if (h.latched && !latched && f.now - s_let[s] >= 1000) {
            s_let[s] = f.now;
            Log("Palm: the %s hand let go of: %.0f cm in %s", which, static_cast<double>(-h.height * 100.0f), KindText(h.what));
        }
    }
    palmgaprun::Want(looks);
    g_asks = true;
    if (!log)
        return;
    QueryPerformanceCounter(&to), QueryPerformanceFrequency(&every);
    const double micros = static_cast<double>(to.QuadPart - from.QuadPart) * 1e6 / static_cast<double>(every.QuadPart);
    g_cost.sum += micros, g_cost.worst = std::fmax(g_cost.worst, micros), ++g_cost.frames, g_cost.near_ += g_hand[0].have || g_hand[1].have;
    if (f.now - g_cost.from >= 1000) {
        for (int s = 0; s < 2; ++s) {
            const palmflat::Hand& h = g_hand[s];
            if (g_glides[s]) {
                char said[480];
                said[0] = 0;
                if (g_glide.load(std::memory_order_relaxed) == 1)
                    glideride::Say(g_ride[s], said, sizeof(said));
                else
                    glidewhole::Say(g_whole[s], said, sizeof(said));
                if (said[0])
                    Log("Glide: %s: %s; %d faces round it%s", s == 0 ? "left" : "right", said, g_near[s].count, g_near[s].whole ? "" : ", not all of them");
            }
            if (h.have || h.drawn)
                Log("Palm: %s: %s, %.1f cm off, %.0f degrees off facing it, laid %.2f (wrist %.2f), pressed %.2f, lifted %.1f cm, held out %.1f cm, drawn %.1f cm and %.0f degrees off, face (%.3f %.3f %.3f)%s%s",
                    s == 0 ? "left" : "right", h.why, static_cast<double>(h.height * 100.0f), static_cast<double>(h.tilt), static_cast<double>(h.flat), static_cast<double>(h.wrist),
                    static_cast<double>(h.press), static_cast<double>(g_in[s].lift * 100.0f), static_cast<double>(h.pushedBy * 100.0f), static_cast<double>(solid::Length(h.moved) * 100.0f), static_cast<double>(palmflat::Degrees(h.turned)),
                    static_cast<double>(h.n[0]), static_cast<double>(h.n[1]), static_cast<double>(h.n[2]), h.on ? ", on it" : "", h.gives ? ", fingers give way" : "");
        }
        if (g_cost.from)
            Log("Palm: %d frames, %d near something, %d rays: %.0f us a frame, %.0f at the most, and its rays %.0f us a frame on the game's thread", g_cost.frames, g_cost.near_, g_cost.rays, g_cost.sum / g_cost.frames, g_cost.worst,
                g_cost.cast / g_cost.frames);
        g_cost = Cost{};
        g_cost.from = f.now;
    }
}

bool ByFaces(int side) { return g_glides[side]; }

int Ask(ground::Segment* ask, int count) {
    if (!g_asks)
        return count;
    g_asks = false;
    const int before = count;
    const int room = ground::kFanMost;
    // What's left of the fan between the two (palmflat.h's Rays).
    static unsigned s_turn = 0;
    ++s_turn;
    const bool at[2] = {g_hand[0].have, g_hand[1].have};
    for (int k = 0; k < 2; ++k) {
        const int s = static_cast<int>((s_turn + static_cast<unsigned>(k)) & 1u);
        if (g_glides[s])
            continue;  // (its faces are known without rays)
        count = palmflat::Ask(g_hand[s], g_in[s], s, ask, count, room, palmflat::Rays(g_hand[s], g_in[s], at[1 - s]));
    }
    g_cost.rays += count - before;
    return count;
}

void Put(skin::HandTargets& t, const float* palm) {
    for (int s = 0; s < 2; ++s) {
        if (!g_out[s].set)
            continue;
        g_out[s].set = false;
        if (s == 0) {
            std::memcpy(t.leftPose, g_out[0].glove, sizeof(t.leftPose));
            std::memcpy(t.leftFingers, g_out[0].bones, sizeof(t.leftFingers));
            solid::Place(t.leftPose, palm, t.leftWrist);
        } else {
            std::memcpy(t.rightGlovePose, g_out[1].glove, sizeof(t.rightGlovePose));
            for (int i = 0; i < 12; i += 4)
                t.rightGlovePose[i] = -t.rightGlovePose[i];
            handpose::LeftToRight(g_out[1].bones, t.rightFingers);
        }
    }
}

bool Drawn(int side, const float*& glove, const float (*&bones)[12], float normal[3], bool& at) {
    const palmflat::HandOut& o = g_out[side];
    at = o.set && g_hand[side].have;
    std::memcpy(normal, g_hand[side].n, 3 * sizeof(float));
    if (o.set)  // (not drawn by these rules: as it was given. What's in o then is where the hand was the last time it was.)
        glove = o.glove, bones = o.bones;
    return o.set;
}

void Further(int side, const float by[3]) {
    for (int i = 0; i < 3; ++i)
        g_out[side].glove[i * 4 + 3] += by[i];
}

}  // namespace palmflatrun
