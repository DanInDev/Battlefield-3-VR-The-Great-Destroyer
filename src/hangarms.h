#pragma once
// Arms that hang in a scripted moment, doing nothing: left out (weapon.txt "scenearms 0/1/3"). docs/research/scene-ends.md, "The arms in a scene".
//
// The owner, 2026-12-22: "there's arms floating in like most of the levels"; 2026-12-17: "I could see my hand hover, mostly my right hand ... it's like it has
// another gun". In a scene the game goes on drawing his first-person arms where nothing of the scene's animates them. Three things say so, the first two read
// from the recordings (build\survey), neither ever seen while a scene has his hands do something:
//   at rest      no animation at all: every bone where the mesh was made, both hands out to the sides (a take of the AT4, 0.27 s with no gun up: 40 of its 1876
//                draws of the gloves, no other recording's)
//   a gun's hold the hands closed round a gun nobody draws: ten fingertips in their own palms, and the one palm on the other, as a gun's idle hold has them
//                (hangrests.inc, from each gun's own recording)
//   off the screen both arms wholly outside the flat game's picture, and not on their way into it: never meant to be seen. The owner's hand in the gas mask's
//                scene hangs so for 2.5 s, open, palm up, 44 degrees below the middle and 42 to the right, till his gun is drawn into it (three films of
//                2026-12-22); the headset shows it, the flat game's picture ends 27.5 below
// "hoverout" (scenestart.h's Tail) told them by where the camera is, and so took away the scene's own hands at the archway. Told by the hands here: the hands at
// the dying man's collar never come nearer than 13 times the limit to any gun's hold.
//
// Never where he does something: his gun drawn, another thing of his in the first person drawn, a key awaited, a fight, bones that can't be read. At rest all of him
// is left out, else his arms alone (Fold): his knees and his boots are the scene's. All of them or none, both eyes' and every pass of a picture alike, and drawn in the very picture his gun comes in if its draw is before his arms'. A pose that comes and
// goes is waited for longer each time, then barred to its camera's end; off the screen longer each time, half a second at most.
//
// Pure, header only: skin.cpp runs it by hangarmsrun.h, tools/hangarmstest.cpp on the recordings.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>

namespace hangarms {

enum class Mode : int { kOff = 0, kOn = 1, kWatch = 3 };  // 3: judged and said in the log, nothing left out
// What "scenearms" is with no line of its own ("sceneends 0" puts it off).
constexpr Mode kDefault = Mode::kOn;

// ---- The hands of a picture ----
// The first-person skeleton's bones that are asked for, alike in every arms' mesh (dimaarms.h's lists): the bone under each fingertip (thumb to little), and
// the palms. A bone's palette entry moves the bind pose to where it's drawn.
enum Part : int { kRightTips = 0, kLeftTips = 5, kRightPalm = 10, kLeftPalm = 11, kParts = 12 };
inline constexpr uint8_t kBones[kParts] = {147, 128, 133, 138, 143, 74, 55, 60, 65, 70, 122, 50};
// The fingertips and the palms' middles in the bind pose (metres).
inline constexpr float kBind[kParts][3] = {{-.4782f, 1.0904f, .3019f}, {-.5843f, 1.0392f, .3112f}, {-.5989f, 1.0254f, .3051f}, {-.6034f, 1.0196f, .2823f},
                                           {-.5997f, 1.0275f, .2463f}, {.4807f, 1.0905f, .3016f},  {.5855f, 1.0376f, .3128f},  {.6005f, 1.0244f, .3070f},
                                           {.6038f, 1.0165f, .2839f},  {.5992f, 1.0266f, .2476f},  {-.506f, 1.128f, .161f},    {.508f, 1.127f, .161f}};
struct Hands {
    bool have[kParts] = {};
    float m[kParts][12] = {};
    bool Whole() const { return std::all_of(std::begin(have), std::end(have), [](bool b) { return b; }); }
};
inline bool Rigid(const float* m) {
    for (int c = 0; c < 3; ++c)
        if (!(std::fabs(m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c] - 1.0f) < 0.02f))
            return false;  // (not a number, or folded onto a point)
    return true;
}
// A draw's palette into the picture's hands: its list of the skeleton's bones, in its order. (A bone is the same in every draw of a picture.)
inline void Take(Hands& h, const uint8_t* list, int count, const float* palette) {
    for (int i = 0; i < count; ++i)
        for (int k = 0; k < kParts; ++k)
            if (list[i] == kBones[k] && !h.have[k] && Rigid(palette + i * 12)) {
                h.have[k] = true;
                std::memcpy(h.m[k], palette + i * 12, sizeof(h.m[k]));
            }
}

// ---- At rest ----
constexpr float kSameTurn = 0.01f, kSameMetres = 0.001f;
// A bone of the left arm's and one of the right's moved by one and the same matrix: nothing animates either.
inline bool AtRest(const float* left, const float* right) {
    if (!Rigid(left) || !Rigid(right))
        return false;
    for (int i = 0; i < 12; ++i)
        if (!(std::fabs(left[i] - right[i]) < (i % 4 == 3 ? kSameMetres : kSameTurn)))
            return false;
    return true;
}
// The entries of a draw's palette that move a left and a right bone; {-1, -1} for one without both. left, right: the first of each arm's in its list (no two arms
// share a bone).
struct Pair {
    int left = -1, right = -1;
};
inline Pair PairOf(const uint8_t* list, int count) {
    Pair p;
    for (int i = 0; i < count; ++i) {
        const int b = list[i];
        if (p.left < 0 && b >= 46 && b <= 74)
            p.left = i;
        if (p.right < 0 && b >= 119 && b <= 147)
            p.right = i;
    }
    return p;
}

// ---- A gun's hold ----
struct Shape {
    float tips[10][3] = {};  // each fingertip in its own palm's frame (the right's five, the left's)
    float palm[3] = {};      // the left palm's middle in the right palm's frame
    float turn[9] = {};      // ... and its turn there, by rows
};
struct Rest {
    const char* name;
    Shape s;
};
inline void Moved(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
inline void Into(const float* m, const float* q, float* out) {
    const float d[3] = {q[0] - m[3], q[1] - m[7], q[2] - m[11]};
    for (int c = 0; c < 3; ++c)
        out[c] = m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2];
}
inline Shape ShapeOf(const Hands& h) {
    Shape s;
    const float *right = h.m[kRightPalm], *left = h.m[kLeftPalm];
    float q[3];
    for (int k = 0; k < 10; ++k) {
        Moved(h.m[k], kBind[k], q);
        Into(k < kLeftTips ? right : left, q, s.tips[k]);
    }
    Moved(left, kBind[kLeftPalm], q);
    Into(right, q, s.palm);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            s.turn[i * 3 + j] = right[i] * left[j] + right[4 + i] * left[4 + j] + right[8 + i] * left[8 + j];
    return s;
}
// How far off a hold is, in limits: under 1 the same. A fingertip 12 mm, the palm 25 mm, its turn 8 degrees.
constexpr float kTipReach = 0.012f, kPalmReach = 0.025f, kTurnReach = 8.0f;
inline float Apart(const Shape& a, const Shape& b) {
    float most = 0.0f;
    for (int k = 0; k < 10; ++k) {
        const float d[3] = {a.tips[k][0] - b.tips[k][0], a.tips[k][1] - b.tips[k][1], a.tips[k][2] - b.tips[k][2]};
        most = std::max(most, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / kTipReach);
    }
    const float p[3] = {a.palm[0] - b.palm[0], a.palm[1] - b.palm[1], a.palm[2] - b.palm[2]};
    most = std::max(most, std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]) / kPalmReach);
    float trace = 0.0f;
    for (int i = 0; i < 9; ++i)
        trace += a.turn[i] * b.turn[i];
    const float turn = std::acos(std::clamp((trace - 1.0f) / 2.0f, -1.0f, 1.0f)) * 57.2957795f;
    return std::max(most, turn / kTurnReach);
}

#include "hangrests.inc"  // (kRests: each gun's own hold as it's carried, tools/hangrests.py from its recording)

struct Near {
    float score = 999.0f;
    int rest = -1;
};
inline Near Nearest(const Shape& s) {
    Near n;
    for (int i = 0; i < static_cast<int>(std::size(kRests)); ++i)
        if (const float a = Apart(s, kRests[i].s); a < n.score)
            n.score = a, n.rest = i;
    return n;
}

// ---- Off the flat game's screen ----
// The game's own camera in the arms' space as it made it (no head's turn, neither eye's): where it stands, its right, up and back.
struct Camera {
    bool known = false;
    double eye[3] = {};
    float rows[9] = {};
};
constexpr float kScreenUp = 0.5206f, kScreenSide = 0.9255f;  // tan of half of its 55 degrees, 16 to 9
// How far off that picture the arm nearest to it is, in half pictures: under 1 a part of it shows, 999 all behind the camera. Each fingertip and palm, and the
// forearm from its palm to its elbow (kElbowBind by the forearm's bone, where a draw had it).
constexpr uint8_t kForearms[2] = {120, 48};  // right, left
constexpr float kElbowBind[2][3] = {{-.3728f, 1.2601f, -.0125f}, {.3728f, 1.2601f, -.0125f}};
struct Forearms {
    bool have[2] = {};
    float m[2][12] = {};
};
inline void Take(Forearms& f, const uint8_t* list, int count, const float* palette) {
    for (int i = 0; i < count; ++i)
        for (int k = 0; k < 2; ++k)
            if (list[i] == kForearms[k] && !f.have[k] && Rigid(palette + i * 12)) {
                f.have[k] = true;
                std::memcpy(f.m[k], palette + i * 12, sizeof(f.m[k]));
            }
}
// ---- Under a sign before his eyes (a quick-time event's: gripicon_run.cpp) ----
// Each finger from its tip to its palm by thirds, the palm, the forearm by thirds, from the eyes as they stand (eye: in the arms' space, whose axes are the
// world's); round: how thick he is there (a fist's knuckles are that far before the line from a tip to the palm).
constexpr int kJoints = 2 * (1 + 5 * 3 + 3);
struct Joints {
    int count = 0;
    float at[kJoints][3] = {}, round[kJoints] = {};
};
inline Joints JointsOf(const Hands& h, const Forearms& f, const double* eye) {
    Joints j;
    const auto add = [&](const float* a, const float* b, float share, float round) {
        float* at = j.at[j.count];
        for (int i = 0; i < 3; ++i)
            at[i] = static_cast<float>(a[i] + (b[i] - a[i]) * share - eye[i]);
        if (std::isfinite(at[0]) && std::isfinite(at[1]) && std::isfinite(at[2]))
            j.round[j.count++] = round;
    };
    for (int s = 0; s < 2; ++s) {
        const int p = s ? kLeftPalm : kRightPalm, tips = s ? kLeftTips : kRightTips;
        if (!h.have[p])
            continue;
        float palm[3], q[3];
        Moved(h.m[p], kBind[p], palm);
        add(palm, palm, 0.0f, 0.045f);
        for (int k = tips; k < tips + 5; ++k) {
            if (!h.have[k])
                continue;
            Moved(h.m[k], kBind[k], q);
            add(q, palm, 0.0f, 0.02f), add(q, palm, 1.0f / 3.0f, 0.03f), add(q, palm, 2.0f / 3.0f, 0.04f);
        }
        if (f.have[s]) {
            Moved(f.m[s], kElbowBind[s], q);
            for (int k = 1; k <= 3; ++k)
                add(palm, q, static_cast<float>(k) / 3.0f, 0.05f);
        }
    }
    return j;
}
// A view's right, up and back turned in its own frame (camera::BodyTurn's turn, as viewturn.h TurnPerView does it).
inline void Turned(const float* turn, const float* rows, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            out[3 * r + c] = turn[3 * r] * rows[c] + turn[3 * r + 1] * rows[3 + c] + turn[3 * r + 2] * rows[6 + c];
}
// How far along the look the nearest of them begins that shows within box (left, bottom, right, top, as tangents off the look); 0 none does. rows: the eyes'
// right, up and back.
inline float Under(const Joints& j, const float* rows, const float (&box)[4]) {
    float least = 0.0f;
    for (int k = 0; k < j.count; ++k) {
        const auto on = [&](int r) { return rows[r * 3] * j.at[k][0] + rows[r * 3 + 1] * j.at[k][1] + rows[r * 3 + 2] * j.at[k][2]; };
        const float x = on(0), y = on(1), z = -on(2), round = j.round[k];
        if (!(z > 0.05f) || x < box[0] * z - round || x > box[2] * z + round || y < box[1] * z - round || y > box[3] * z + round)
            continue;
        const float front = std::max(z - round, 0.01f);
        if (least == 0.0f || front < least)
            least = front;
    }
    return least;
}

constexpr int kPoints = kParts + 6;  // (three on each forearm)
struct Points {
    bool whole = false;
    float at[kPoints][3] = {};  // right, up, ahead of the camera
};
inline Points PointsOf(const Hands& h, const Forearms& f, const Camera& c) {
    Points p;
    if (!h.Whole() || !c.known)
        return p;
    float q[kPoints][3];
    for (int k = 0; k < kParts; ++k)
        Moved(h.m[k], kBind[k], q[k]);
    for (int s = 0; s < 2; ++s) {
        const float* palm = q[s ? kLeftPalm : kRightPalm];
        float elbow[3] = {palm[0], palm[1], palm[2]};
        if (f.have[s])
            Moved(f.m[s], kElbowBind[s], elbow);
        for (int k = 0; k < 3; ++k)
            for (int i = 0; i < 3; ++i)
                q[kParts + s * 3 + k][i] = palm[i] + (elbow[i] - palm[i]) * static_cast<float>(k + 1) / 3.0f;
    }
    p.whole = true;
    for (int k = 0; k < kPoints; ++k) {
        const float d[3] = {static_cast<float>(q[k][0] - c.eye[0]), static_cast<float>(q[k][1] - c.eye[1]), static_cast<float>(q[k][2] - c.eye[2])};
        for (int r = 0; r < 3; ++r)
            p.at[k][r] = (r == 2 ? -1.0f : 1.0f) * (c.rows[r * 3] * d[0] + c.rows[r * 3 + 1] * d[1] + c.rows[r * 3 + 2] * d[2]);
        p.whole = p.whole && std::isfinite(p.at[k][0]) && std::isfinite(p.at[k][1]) && std::isfinite(p.at[k][2]);
    }
    return p;
}
inline float OffOf(const float* at) {
    return at[2] <= 0.01f ? 999.0f : std::max(std::fabs(at[0]) / (at[2] * kScreenSide), std::fabs(at[1]) / (at[2] * kScreenUp));
}
// Now, and where they'd be kAhead pictures on, moving as since the last picture (null: not known): a hand that comes up is drawn before it's in the picture.
constexpr float kAhead = 7.0f;
inline float OffScreen(const Points& now, const Points* last) {
    if (!now.whole)
        return 0.0f;
    float least = 999.0f;
    for (int k = 0; k < kPoints; ++k) {
        least = std::min(least, OffOf(now.at[k]));
        if (last && last->whole)
            for (const float t : {kAhead * 0.5f, kAhead}) {
                float at[3];
                for (int i = 0; i < 3; ++i)
                    at[i] = now.at[k][i] + (now.at[k][i] - last->at[k][i]) * t;
                least = std::min(least, OffOf(at));
            }
    }
    return least;
}

// ---- His arms alone gone ----
// At rest nothing of him is posed: all of him is left out. Else his arms alone: his knees in a car and his boots are the scene's. An arm's bones (its upper arm on; its
// collar stays the chest's) go onto the shoulder it hangs from, in every draw that has them alike, colour and depth.
// (The upper arm's first bones are 45 and 118, the collars 44 and 117: armlevels.h PartOf. Taken for the collars, 45 and 118 had stayed as the scene has them, and with them the
// upper half of both sleeves, hollow, up to 24 cm out from the shoulder: Fear No Evil's last scene, 2026-12-23.)
constexpr int SideOf(int bone) {  // 0 the left arm's, 1 the right's, -1 none's
    return bone >= 45 && bone <= 77 ? 0 : bone >= 118 && bone <= 150 ? 1 : -1;
}
constexpr uint8_t kCollars[2] = {44, 117};
constexpr float kShoulderBind[2][3] = {{.1641f, 1.4745f, -.0396f}, {-.1641f, 1.4745f, -.0396f}};
enum class Folded { kNone, kSome, kAll };  // no arm's bone in it: as the game sends it; to be drawn so; nothing but arms: not at all
inline Folded Fold(const uint8_t* list, int count, float* palette) {
    float to[2][3] = {};
    bool have[2] = {};
    int arms = 0;
    for (int i = 0; i < count; ++i) {
        const int side = SideOf(list[i]);
        arms += side >= 0;
        for (int s = 0; s < 2; ++s)
            if (list[i] == kCollars[s])
                Moved(palette + i * 12, kShoulderBind[s], to[s]), have[s] = true;
    }
    if (!arms || arms == count)
        return arms ? Folded::kAll : Folded::kNone;
    for (int i = 0; i < count; ++i) {
        const int s = SideOf(list[i]);
        if (s < 0)
            continue;
        if (!have[s])  // (no collar in this draw: where its first bone has the shoulder)
            Moved(palette + i * 12, kShoulderBind[s], to[s]), have[s] = true;
        float* m = palette + i * 12;
        for (int r = 0; r < 3; ++r)
            m[r * 4] = m[r * 4 + 1] = m[r * 4 + 2] = 0.0f, m[r * 4 + 3] = to[s][r];
    }
    return Folded::kSome;
}

// ---- Picture by picture ----
struct Picture {
    int run = 0;         // so many pictures in a row from a scripted camera, this one with them (0: play)
    bool arms = false;   // his arms drawn in it
    bool atRest = false;
    float score = 999.0f;  // the nearest gun's hold (999: not read)
    float off = 0.0f;      // how far off the flat game's screen (0: not read)
    bool gun = false;    // his gun drawn in it
    bool thing = false;  // another thing of his in the first person
    bool key = false, fight = false;  // a quick-time event's key awaited, a fight's run
    bool busy = false;   // off the screen, but at work there (scenehold.h)
};
constexpr float kIn = 1.0f, kOut = 2.0f;
constexpr int kYoung = 36, kYoungHeld = 24;  // a camera's first pictures: the hands may still be putting his gun away, or about to be moved
constexpr int kWayIn[] = {3, 12, 36};        // pictures in the pose before they're left out: longer after each time they came back
constexpr float kOffIn = 1.2f, kOffOut = 1.1f;    // off the screen: past its edge by this much, till within that
constexpr int kOffWay[] = {6, 12, 24, 36};        // ... pictures there, likewise, the last for good
struct State {
    bool out = false;  // the next picture's arms left out
    int held = 0;      // pictures in the pose in a row
    int back = 0;      // times they came back in this camera's run
    bool posed = false;            // out by the pose, not by the screen alone
    int offHeld = 0, offBack = 0;  // the same off the screen
};
inline bool Guarded(const Picture& p) {
    return p.gun || p.thing || p.key || p.fight;
}
// Once a picture, before the next one's draws.
inline void Step(State& s, const Picture& p) {
    if (p.run <= 0) {
        s = State{};
        return;
    }
    // (Left out, his arms aren't drawn, but their draws come all the same and are read.)
    const bool may = !Guarded(p) && p.arms, pose = may && (p.atRest || p.score < (s.posed ? kOut : kIn)), off = may && !p.busy && p.off > (s.out && !s.posed ? kOffOut : kOffIn);
    const auto way = [&p](int in) { return p.run <= kYoung ? std::max(in, kYoungHeld) : in; };
    s.back += s.posed && !pose;
    s.offBack += s.out && !s.posed && !off && !pose;
    s.held = pose ? std::min(s.held + 1, 1000) : 0;
    s.offHeld = off ? std::min(s.offHeld + 1, 1000) : 0;
    s.posed = pose && (s.posed || s.held >= way(s.back < static_cast<int>(std::size(kWayIn)) ? kWayIn[s.back] : 1 << 30));
    s.out = s.posed || (off && ((s.out && s.offHeld > 0) || s.offHeld >= way(kOffWay[std::min(s.offBack, static_cast<int>(std::size(kOffWay)) - 1)])));
}

}  // namespace hangarms
