// The player's arms as a scripted scene begins (src/scenestart.h, header only, as skin.cpp runs it with weapon.txt "scenestart 1"), without the game: the
// first person's draws of every picture told and placed the way skin.cpp does it (Sim below: PlayersOwn, DrawHeldPart, DrawDimaArms with dimaarms.h's own
// rows, the Marines' draws, the 30 frames a gun counts as in hand, the picture's word latched as it's handed over), over play, the origin's drop before a
// scene's camera, the camera, the scene's end. Each check prints PASS, FAIL or SKIP with its numbers; the exit code is the number failed.
//   s1  the word off by default, the numbers as skin.cpp has them (5 m, a second); s1b the origin's test as it was, play's eyes in their place, the scenes' out
//   s2  with the word at 0 a draw's the player's by the origin's test alone, whatever the eye does: every draw of a scene's start as before this file
//   s3  the fault, made here: Comrades' two scenes (the eye 5.463 m over the origin, 3.635 under it) whole in every picture with the word at 1, the gun in the
//       hands up to the camera's first, the scene's own arms from its second ("word0" on the command line: the same checks with it at 0, and they fail: one
//       bone of the arms drawn in places decimetres and metres apart in one picture); s3o the old way's tear of the same scene, for the record
//   s4  ... with the eye anywhere from 9 m under the origin to 13 over it: the old way torn in two bands of heights, the new one nowhere; s4b the Marines' arms
//   s5  the picture the arms are the scene's from: the camera's second with the eye out of play's place, its third with the eye in it, against the old
//       way's, by the gun's last picture
//   s6  never a mix: every place, 0 to 53 pictures from the drop to the camera, the gun's last picture 18 before the camera to 7 after: every picture's
//       arms all the mod's or all the game's, both eyes alike, and once the game's never the mod's again till the scene's over
//   s7  play as before, draw for draw and bit for bit: walking (whole metres), reloads, switches, knives, throws (no gun for 1 to 200 pictures); s7b the Marines'
//   s8  the gun raised after a scene whose eye is out of play's place to its last picture: a picture later at most, three with the origin back late; s8b after one
//       with the eye in it, bit for bit as before, and the scene itself but between the hand-over and the old way's let-go
//   s9  a ride and a death with the gun in hand as before, a picture without its gun too; a ride whose first pictures have no gun gets the hands back
//   s10 a scripted picture or two in play: as before with the gun in hand, back within three without it
//   s11 a switch in a ride gone on a second: as before
//   s12 a place where the eye is out of play's place with no scene: the hands whole all along, the game's never, learned from again after a second
//   s13 a scene's own things in its camera's first pictures no part of the gun (the old way throws them along with it); the gun's own parts always with it
//   s14 the step's rules one by one; s15 the eyes it goes by, over the end of the pictures' serials too; s18 the word's pictures, a test: whose start they're of
//   v1  the views the first person is drawn with (camera.h BodyLeft, viewturn.h Turn): a picture's cameras the same whoever's arms are in it
//   v2  every picture of a scene's start with each eye's views all turned with the head or none, the scene's own arms on the scene from the first picture without
//       one of the mod's; v2o the arms handed over alone: a picture with the depth pass's view left and the colour's turned; v3 v2 on a PC that builds a picture ahead
//   s16 s3's scenes with the arms as the game drew them (build\survey\ASVal_partial.bin, its reload the hands that leave the gun; SKIP without it), s16o, s17 (s4)
//   s19 the gun drawn for the first time in the launch 1 to 60 pictures before a scene's camera (the gas mask's, from its checkpoint: 41): drawn all the way as with
//       the origin in its place, learned from as ever (there's no hold on it yet to keep); drawn 110 before it, the hold known: not learned from
//   s20 a scene's tail (scenestart.h's Tail, weapon.txt "hoverout 1", off with no line): nothing of the player's drawn with the camera on and the eye back in play's
//       place after it was out, no hand of the mod's due and no quick-time event in the run; a ride, a fight, a prompt, a scene whose eye stays out as before;
//       a cut's picture or two missed the same scene, three a new one
//   s21 the word at 1 on the log of 2026-12-17's scenes: the archway's last 2244 pictures with nothing of the player's drawn, play's first picture his own; the railing's fist
//       fight and the opening ride as before
//   w1  skin.cpp: the origin's test word for word and the eye's behind the word; every new question false, and nothing noted, with the word off
//   w2  skin.cpp: where each is asked (the gun's draws, the bare arms', the chain, what's learned, the gun's parts)
//   w3  skin.cpp: the word read, on by "sceneends" with no line and with no file; its pictures
//   w4  xr_runtime.cpp: the picture's run told once a picture, after the hands are handed over and before the next one's draws
//   w5  xr_runtime.cpp, camera.cpp, viewturn.h, skin.cpp: the scene's arms told to the next picture's cameras and to the lock on their views
//   w6  skin.cpp: whose bone uploads are kept whole (MayBeOwn): all that either test of whose a draw is could take, over every eye and first bone there can be; every
//       use of a whole one asks whose it is, but the three that are named here
//   w7  skin.cpp: "hoverout" read, off with no line and with no file; its eye noted apart from scenestart's; the picture's word latched once a picture whatever
//       "scenestart" says; only the player's arms and body that would go as the game sent them left out, after every way of the mod's
// Usage: scenestarttest [word0] [<ASVal_partial.bin>]

#include "../src/asvalrows.h"
#include "../src/dimaarms.h"
#include "../src/sceneends.h"
#include "../src/scenestart.h"
#include "../src/viewturn.h"
#include "../src/weaponwords.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-4s SKIP  %s | %s\n", id, what, why);
    ++g_skipped;
}

// ---- Matrices (3x4, row-major, as the palettes have them) ----
struct Mat {
    float m[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
};
Mat operator*(const Mat& a, const Mat& b) {  // a after b
    Mat r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i * 4 + j] = a.m[i * 4] * b.m[j] + a.m[i * 4 + 1] * b.m[4 + j] + a.m[i * 4 + 2] * b.m[8 + j] + (j == 3 ? a.m[i * 4 + 3] : 0.0f);
    return r;
}
Mat Inverse(const Mat& a) {
    const float* m = a.m;
    const float c0 = m[5] * m[10] - m[6] * m[9], c1 = m[6] * m[8] - m[4] * m[10], c2 = m[4] * m[9] - m[5] * m[8];
    const float det = m[0] * c0 + m[1] * c1 + m[2] * c2;
    Mat r;
    const float n[9] = {c0, m[2] * m[9] - m[1] * m[10], m[1] * m[6] - m[2] * m[5], c1, m[0] * m[10] - m[2] * m[8], m[2] * m[4] - m[0] * m[6],
                        c2, m[1] * m[8] - m[0] * m[9],  m[0] * m[5] - m[1] * m[4]};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r.m[i * 4 + j] = n[i * 3 + j] / det;
        r.m[i * 4 + 3] = -(r.m[i * 4] * m[3] + r.m[i * 4 + 1] * m[7] + r.m[i * 4 + 2] * m[11]);
    }
    return r;
}
Mat Shift(float x, float y, float z) {
    Mat r;
    r.m[3] = x, r.m[7] = y, r.m[11] = z;
    return r;
}
// Turned about a slanted axis by that many degrees, then moved.
Mat Turned(float degrees, float ax, float ay, float az, float x, float y, float z) {
    const float l = std::sqrt(ax * ax + ay * ay + az * az), a = degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a), t = 1 - c;
    ax /= l, ay /= l, az /= l;
    Mat r;
    const float m[12] = {t * ax * ax + c,      t * ax * ay - s * az, t * ax * az + s * ay, x, t * ax * ay + s * az, t * ay * ay + c,
                         t * ay * az - s * ax, y,                    t * ax * az - s * ay, t * ay * az + s * ax, t * az * az + c, z};
    std::memcpy(r.m, m, sizeof(m));
    return r;
}
void Through(const Mat& a, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = a.m[i * 4] * p[0] + a.m[i * 4 + 1] * p[1] + a.m[i * 4 + 2] * p[2] + a.m[i * 4 + 3];
}

// ---- The first person as the game has it: every bone's palette entry and the gun's, about the eye ----
constexpr int kBones = dimaarms::kSkeletonBones;
struct Body {
    Mat bone[kBones];
    Mat gun;
};
// Poses in turn: play (the hands on the gun, a little sway), the hands leaving the gun as the scene begins, the scene's own under its camera.
struct Poses {
    std::vector<Body> play, leave, scene;
    Mat rest[kBones];        // each bone on the gun's frame, as play taught it (skin.cpp's rig)
    float point[kBones][3];  // a point riding each bone, at the gun in play: where two draws of one bone are measured against each other
    void Learn() {
        const Mat inverse = Inverse(play[0].gun);
        const float at[3] = {play[0].gun.m[3], play[0].gun.m[7], play[0].gun.m[11]};
        for (int b = 0; b < kBones; ++b) {
            rest[b] = inverse * play[0].bone[b];
            Through(Inverse(play[0].bone[b]), at, point[b]);
        }
    }
};
// A made pose: each bone's turn and place its own, the draws' first bones where the game's recording has them about the eye (build\survey\
// ASVal_partial.bin: the eye 2.446 m over the origin there).
Poses Made() {
    Body body;
    for (int b = 0; b < kBones; ++b) {
        const float u = static_cast<float>((b * 37) % 100) / 100.0f, v = static_cast<float>((b * 61) % 100) / 100.0f;
        body.bone[b] = Turned(static_cast<float>((b * 53) % 170), 0.3f + u, 0.2f + v, 0.7f - u, -0.9f + 1.7f * u, -1.05f + 1.6f * v, -0.6f + 1.2f * u * v);
    }
    const struct {
        int bone;
        float at[3];
    } firsts[] = {{6, {0.052f, -1.592f, 0.028f}},  {49, {0.916f, 0.307f, -0.521f}}, {55, {0.802f, 0.021f, 0.476f}}, {58, {-0.192f, 0.659f, 0.691f}},
                  {14, {-0.117f, -1.511f, 0.035f}}, {47, {0.41f, -1.053f, 0.12f}},   {18, {-0.05f, -1.45f, 0.06f}}};
    for (const auto& f : firsts)
        for (int i = 0; i < 3; ++i)
            body.bone[f.bone].m[i * 4 + 3] = f.at[i];
    body.gun = Turned(12.0f, 0.1f, 1.0f, 0.2f, 0.287f, -0.112f, 0.075f);
    const auto arm = [](int b) { return b >= 44; };  // (the arms' and hands' bones; the body's and the legs' below)
    Poses p;
    for (int i = 0; i < 8; ++i) {  // (swaying: the whole of it alike)
        const Mat sway = Turned(0.15f * static_cast<float>(i), 0.0f, 0.0f, 1.0f, 0.0008f * static_cast<float>(i), 0.0011f * static_cast<float>(i % 3), 0.0f);
        Body one;
        for (int b = 0; b < kBones; ++b)
            one.bone[b] = sway * body.bone[b];
        one.gun = sway * body.gun;
        p.play.push_back(one);
    }
    for (int i = 0; i < 64; ++i) {  // (the hands off the gun by 1.5 cm a picture, the gun lowered slower)
        const float t = static_cast<float>(i + 1);
        Body one = body;
        const Mat away = Turned(1.2f * t, 0.4f, 0.2f, 1.0f, -0.011f * t, 0.009f * t, 0.004f * t), low = Turned(-0.4f * t, 1.0f, 0.0f, 0.0f, 0.0f, -0.004f * t, 0.0f);
        for (int b = 0; b < kBones; ++b)
            if (arm(b))
                one.bone[b] = away * body.bone[b];
        one.gun = low * body.gun;
        p.leave.push_back(one);
    }
    for (int i = 0; i < 8; ++i) {
        const Mat there = Turned(35.0f + static_cast<float>(i), 0.3f, 1.0f, 0.1f, -0.22f, 0.14f, 0.18f);
        Body one = body;
        for (int b = 0; b < kBones; ++b)
            if (arm(b))
                one.bone[b] = there * body.bone[b];
        p.scene.push_back(one);
    }
    p.Learn();
    return p;
}
// The gun where the hands' controller has it, about the eye: 25 cm and 31 degrees from where the game holds it.
const Mat kHold = Turned(31.0f, 0.2f, 1.0f, 0.3f, 0.12f, -0.27f, 0.20f);

// ---- A picture of the game's ----
struct Shot {
    float eye[3] = {0.7f, 2.446f, 0.4f};  // its first-person views' eye in the arms' space
    int run = 0;                          // the scripted camera's pictures in a row, this one the last (0: not from one)
    bool gun = true;                      // the gun drawn in it
    const Body* body = nullptr;           // the game's pose
    bool prop = false;                    // something else of the first person's: a scene's own thing
};
// How its draws went: each eye's pass, each draw of the arms, the gun's own, a part of the gun's, the prop (kNot: not drawn).
enum Way : uint8_t { kNot, kGame, kMod, kAlong };  // as the game sends it; placed by the mod; moved along as a part of the gun
struct Drawn {
    Way arms[2][dimaarms::kDrawCount] = {}, gun[2] = {}, part[2] = {}, prop[2] = {};
    bool learns = false;   // the game's hands learned from in it
    bool sceneArms = false;
    float seam = 0.0f;     // the farthest apart two draws of one pass have one bone (m)
    float thrown = 0.0f;   // ... a part of the gun or a prop is from where the gun (a part) or the game (a prop) has it
    uint64_t sum = 0;      // every palette drawn, added up bit by bit
    bool AllArms(Way way) const {
        for (const auto& pass : arms)
            for (Way w : pass)
                if (w != kNot && w != way)
                    return false;
        return true;
    }
    bool Whole() const { return AllArms(kMod) || AllArms(kGame); }
    bool Same(const Drawn& o) const {
        return std::memcmp(arms, o.arms, sizeof(arms)) == 0 && std::memcmp(gun, o.gun, sizeof(gun)) == 0 && std::memcmp(part, o.part, sizeof(part)) == 0 &&
               std::memcmp(prop, o.prop, sizeof(prop)) == 0 && learns == o.learns && sum == o.sum;
    }
};

// ---- skin.cpp's way with a held gun and the arms, the questions asked in its order ----
constexpr uint32_t kGoneFrames = 30;          // (skin.cpp's)
constexpr uint32_t kNoPicture = 0x80000000u;  // (skin.cpp's)

// Which entry of which row each of Dima's draws' bones goes by, worked out once with dimaarms.h's own functions (Sim's checked runs ask those themselves in
// every draw and count any answer that isn't this one's).
struct Tables {
    unsigned rows[dimaarms::kDrawCount] = {};
    int own[dimaarms::kDrawCount][dimaarms::kRowCount][dimaarms::kPaletteBones];  // a row's entry's own one in the draw (-1: from the cache)
    int from[dimaarms::kDrawCount][dimaarms::kPaletteBones];                      // the bone a draw's entry is drawn by (-1: an entry no vertex uses)
    dimaarms::Source source[dimaarms::kDrawCount][dimaarms::kPaletteBones];       // ... and the row's entry it is
    Tables() {
        for (int d = 0; d < dimaarms::kDrawCount; ++d) {
            const dimaarms::Draw& draw = dimaarms::kDraws[d];
            rows[d] = dimaarms::RowsOf(draw);
            for (int r = 0; r < dimaarms::kRowCount; ++r)
                for (int k = 0; k < dimaarms::kMarineRows[r].count; ++k)
                    own[d][r][k] = dimaarms::OwnEntry(draw, dimaarms::kMarineRows[r].bones[k]);
            for (int k = 0; k < draw.boneCount; ++k) {
                const dimaarms::Source s = dimaarms::SourceOf(draw.bones[k]);
                from[d][k] = dimaarms::Empty(draw, k) || s.row < 0 ? -1 : dimaarms::kMarineRows[s.row].bones[s.entry];
                source[d][k] = s;
            }
        }
    }
};
const Tables kTables;

class Sim {
public:
    // fresh: the gun drawn for the first time in the launch. Where the game's hands hold it isn't known till its raise is over (kSettles pictures): till then
    // the arms go by the picture before's (skin.cpp's g_rigNow, RigHoldKnown), and by the gun's own move before there's any.
    Sim(const Poses& poses, bool word, bool dima, uint32_t serial = 1000, bool checked = false, bool fresh = false)
        : poses_(poses), word_(word), dima_(dima), checked_(checked), fresh_(fresh), serial_(serial), from_(serial) {
        std::fill(std::begin(seen_), std::end(seen_), 0u);
        std::fill(std::begin(noted_), std::end(noted_), 0u);
    }

    Drawn Picture(const Shot& s) {
        Drawn d;
        const Mat eye = Shift(s.eye[0], s.eye[1], s.eye[2]);
        for (int b = 0; b < kBones; ++b)
            now_[b] = At(s.body->bone[b], s.eye);
        gunNow_ = At(s.body->gun, s.eye);
        placed_ = eye * kHold;  // (the gun where the hand has it)
        gunHere_ = s.gun;
        for (int b = 0; b < kBones; ++b)
            rig_[b] = placed_ * poses_.rest[b];  // (each bone where play taught it on the gun)
        for (int pass = 0; pass < 2; ++pass) {
            const float at[3] = {s.eye[0] + (pass ? 0.032f : -0.032f), s.eye[1], s.eye[2]};
            if (word_ && scenestart::NoteEye(eyes_, at, serial_) == scenestart::Where::kOut)  // (NoteFirstPersonView, NoteSceneEye)
                eyeFrame_ = serial_;
            ++pass_;
            const int depthFirst[] = {5, 6}, colour[] = {1, 0, 3, 2, 4}, marineDepth[] = {4, 1}, marineColour[] = {0, 2, 3, 5};
            // (The body's and the hands' depth passes, then the gun's and its parts', then the colour: the order of every recorded picture.)
            for (int i : {0, 1})
                Arms(dima_ ? depthFirst[i] : marineDepth[i], pass, d);
            if (s.gun) {
                d.gun[pass] = Gun(d);
                d.part[pass] = Part(gunNow_, d, true);
            }
            if (dima_)
                for (int which : colour)
                    Arms(which, pass, d);
            else
                for (int which : marineColour)
                    Arms(which, pass, d);
            if (s.gun)
                Gun(d);
            if (s.prop)
                d.prop[pass] = Part(now_[58], d, false);
        }
        d.sceneArms = SceneHasArms();
        Present(s.run);
        return d;
    }
    int sooner = -1;    // the pictures before the old way's let-go as skin.cpp's line tells them, when the scene was given the arms
    int otherwise = 0;  // in a checked run: answers of dimaarms.h's own functions that weren't this one's
    static constexpr int kSettles = 65;
    // Where the last pass drew a bone of the arms' (the point riding it, in the arms' space); null: not in it.
    const float* Place(int bone) const { return seen_[bone] == pass_ ? place_[bone] : nullptr; }

private:
    static Mat At(Mat m, const float* eye) {
        m.m[3] += eye[0], m.m[7] += eye[1], m.m[11] += eye[2];
        return m;
    }
    bool Lately() const { return haveHeld_ && serial_ - heldFrame_ <= kGoneFrames; }  // (DrawnLately)
    bool SceneEyeOut() const { return serial_ - eyeFrame_ <= 1u; }
    bool SceneHasArms() const { return word_ && armsFor_ == serial_ + 1u; }
    bool SceneComing() const { return word_ && SceneEyeOut() && outRun_ <= scenestart::kStillMost; }
    bool PlayersOwn(const float* first) const {
        return (std::fabs(first[3]) < 5.0f && std::fabs(first[7]) < 5.0f && std::fabs(first[11]) < 5.0f) ||
               (word_ && SceneEyeOut() && !SceneHasArms() && scenestart::ByEye(eyes_, first, serial_));
    }
    void NoteSceneGun() {
        if (word_ && scenestart::ByOrigin(gunNow_.m))
            gunFrame_ = serial_;
    }
    bool ScenePart() const {
        if (!word_ || !(SceneEyeOut() || (sceneRun_ > 0 && sceneRun_ <= scenestart::kYoung)))
            return true;
        return heldFrame_ == serial_;
    }
    static void Add(Drawn& d, const Mat& m) {
        for (float v : m.m) {
            uint32_t bits;
            std::memcpy(&bits, &v, sizeof(bits));
            d.sum = (d.sum ^ bits) * 16777619u;
        }
    }
    // The game's hold on the gun known: its hands' own places on it kept, or its raise over (RigHoldKnown).
    bool HoldKnown() const { return !fresh_ || (haveHeld_ && held_ >= kSettles); }
    // Where a row's entry is drawn on the gun (PlaceOnRig): by what's known of it, else by the picture before's, else the game's own moved with the gun.
    Mat OnGun(int row, int entry, int bone, bool own) const {
        return !fresh_ ? rig_[bone] : haveRel_[row][entry] ? placed_ * rel_[row][entry] : placed_ * gunInverse_ * (own ? now_[bone] : last_[bone]);
    }
    static float Apart(const Mat& a, const Mat& b) {
        return std::sqrt((a.m[3] - b.m[3]) * (a.m[3] - b.m[3]) + (a.m[7] - b.m[7]) * (a.m[7] - b.m[7]) + (a.m[11] - b.m[11]) * (a.m[11] - b.m[11]));
    }
    // The gun's own draw (DrawHeldPart with its body's or its depth pass's key; NoteSceneHeldGun with the scene's the arms).
    Way Gun(Drawn& d) {
        if (SceneHasArms()) {
            NoteSceneGun();
            Add(d, gunNow_);
            return kGame;
        }
        if (!PlayersOwn(gunNow_.m)) {
            Add(d, gunNow_);
            return kGame;
        }
        haveHeld_ = true;
        heldFrame_ = serial_;
        NoteSceneGun();
        gunInverse_ = Inverse(gunNow_);
        Add(d, placed_);
        return kMod;
    }
    // Any other draw of the first person (DrawHeldPart): along with the gun while it's in hand, by its frame as last drawn.
    Way Part(const Mat& now, Drawn& d, bool ofGun) {
        if (SceneHasArms() || !PlayersOwn(now.m) || !Lately() || !ScenePart()) {
            Add(d, now);
            return kGame;
        }
        const Mat along = placed_ * gunInverse_ * now;
        Add(d, along);
        d.thrown = std::max(d.thrown, Apart(along, ofGun ? placed_ : now));
        return kAlong;
    }
    // One draw of the arms: Dima's by the Marines' rows it needs (DrawDimaArms), else as a part of the gun (DrawHeldPart); a Marines' one by its own (DrawLauncherRig),
    // else as the game sends it.
    void Arms(int which, int pass, Drawn& d) {
        const uint8_t* bones = dima_ ? dimaarms::kDraws[which].bones : dimaarms::kMarineRows[which].bones;
        const int count = dima_ ? dimaarms::kDraws[which].boneCount : dimaarms::kMarineRows[which].count;
        Way way = kGame;
        const bool own = !SceneHasArms() && PlayersOwn(now_[bones[0]].m);
        if (own && dima_) {
            for (int k = 0; k < count; ++k)  // (dimaarms::Note)
                if (kTables.from[which][k] >= 0)
                    noted_[bones[k]] = serial_, last_[bones[k]] = now_[bones[k]];
            bool rows = true;
            for (int r = 0; r < dimaarms::kRowCount && rows; ++r) {
                if (!(kTables.rows[which] >> r & 1u))
                    continue;
                bool fresh = true;
                const Mat* first = nullptr;
                for (int k = 0; k < dimaarms::kMarineRows[r].count && rows; ++k) {  // (dimaarms::RowPalette)
                    const int bone = dimaarms::kMarineRows[r].bones[k];
                    const bool ownEntry = kTables.own[which][r][k] >= 0;
                    rows = ownEntry || noted_[bone] != 0;
                    fresh = fresh && (ownEntry || noted_[bone] == serial_);
                    first = k == 0 ? ownEntry ? &now_[bone] : &last_[bone] : first;
                }
                rows = rows && Row(*first, fresh, d, r);
            }
            way = rows ? kMod : Lately() && ScenePart() ? kAlong : kGame;
            if (checked_)
                Check(which, way);
        } else if (own) {
            way = Row(now_[bones[0]], true, d, which) ? kMod : kGame;
        }
        d.arms[pass][which] = way;
        for (int k = 0; k < count; ++k) {
            if (dima_ && kTables.from[which][k] < 0)
                continue;
            // (A bone of Dima's is drawn by its row's entry: his body's by the spine's, as the Marines' chest is.)
            const int bone = bones[k];
            const auto onGun = [&] {
                if (!dima_)
                    return OnGun(which, k, bone, true);
                const dimaarms::Source s = kTables.source[which][k];
                return OnGun(s.row, s.entry, kTables.from[which][k], kTables.own[which][s.row][s.entry] >= 0);
            };
            const Mat at = way == kMod ? onGun() : way == kAlong ? placed_ * gunInverse_ * now_[bone] : now_[bone];
            Add(d, at);
            if (dima_ && way == kMod && kTables.from[which][k] != bone)
                continue;
            float p[3];
            Through(at, poses_.point[bone], p);
            if (seen_[bone] != pass_) {
                seen_[bone] = pass_;
                std::memcpy(place_[bone], p, sizeof(p));
                continue;
            }
            const float* q = place_[bone];
            d.seam = std::max(d.seam, std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])));
        }
    }
    // A Marines' row with a held gun in hand (DrawLauncherRig, PlaceOnRig): placed if the gun was in hand as the picture began and its first bone is the player's.
    bool Row(const Mat& first, bool fresh, Drawn& d, int row) {
        if (!rigThisFrame_ || !Lately() || !PlayersOwn(first.m))
            return false;
        const bool learn = fresh && !(SceneComing() && HoldKnown());
        d.learns = d.learns || learn;
        if (fresh_ && learn && gunHere_) {  // (counted from the picture's end: TakeFrameOfRig)
            const Mat inverse = Inverse(gunNow_);
            for (int k = 0; k < dimaarms::kMarineRows[row].count; ++k)
                next_[row][k] = inverse * now_[dimaarms::kMarineRows[row].bones[k]], haveNext_[row][k] = true;
        }
        return true;
    }
    // The same draw asked of dimaarms.h itself, palettes and all.
    void Check(int which, Way way) {
        const dimaarms::Draw& draw = dimaarms::kDraws[which];
        std::vector<float> palette(dimaarms::kPaletteBones * 12, 0.0f), out[dimaarms::kRowCount];
        for (int k = 0; k < draw.boneCount; ++k)
            std::memcpy(&palette[k * 12], now_[draw.bones[k]].m, 12 * sizeof(float));
        dimaarms::Note(cache_, draw, palette.data(), serial_);
        const float* rowOut[dimaarms::kRowCount] = {};
        bool all = true;
        Drawn none;
        for (int r = 0; r < dimaarms::kRowCount && all; ++r) {
            if (!(dimaarms::RowsOf(draw) >> r & 1u))
                continue;
            out[r].assign(dimaarms::kPaletteBones * 12, 0.0f);
            bool fresh = false;
            all = dimaarms::RowPalette(cache_, r, draw, palette.data(), out[r].data(), serial_, &fresh);
            Mat first;
            std::memcpy(first.m, out[r].data(), sizeof(first.m));
            all = all && Row(first, fresh, none, r);
            for (int k = 0; k < dimaarms::kMarineRows[r].count; ++k)
                std::memcpy(&out[r][k * 12], rig_[dimaarms::kMarineRows[r].bones[k]].m, 12 * sizeof(float));
            rowOut[r] = out[r].data();
        }
        all = all && dimaarms::FromRows(draw, rowOut, palette.data());
        otherwise += all != (way == kMod);
        for (int k = 0; all && k < draw.boneCount; ++k)
            if (kTables.from[which][k] >= 0)
                otherwise += std::memcmp(&palette[k * 12], rig_[kTables.from[which][k]].m, 12 * sizeof(float)) != 0;
    }
    // The picture handed over: skin::Update, then xr_runtime.cpp's count of the scripted camera's pictures to skin::NoteScriptedRun.
    void Present(int run) {
        ++serial_;
        rigThisFrame_ = Lately();
        held_ += haveHeld_;
        for (int r = 0; fresh_ && r < dimaarms::kRowCount; ++r)
            for (int k = 0; k < dimaarms::kPaletteBones; ++k)
                if (haveNext_[r][k])
                    rel_[r][k] = next_[r][k], haveRel_[r][k] = true, haveNext_[r][k] = false;
        if (!word_)
            return;
        scenestart::Picture p;
        p.run = run;
        p.eyeOut = scenestart::OutNow(eyes_);
        p.gun = gunFrame_ != kNoPicture && static_cast<int32_t>(gunFrame_ - from_) >= 0;
        p.hands = Lately();
        from_ = serial_;
        if (scenestart::Step(state_, p) == scenestart::Event::kTaken)
            sooner = std::max(gunFrame_ == kNoPicture ? 0 : static_cast<int32_t>(gunFrame_ + kGoneFrames + 1u - serial_), 0);
        outRun_ = p.eyeOut ? outRun_ + 1 : 0;
        sceneRun_ = run;
        armsFor_ = state_.arms ? serial_ + 1u : 0u;
    }

    const Poses& poses_;
    const bool word_, dima_, checked_, fresh_;
    uint32_t serial_, from_;
    Mat now_[kBones], rig_[kBones], last_[kBones], gunNow_, placed_, gunInverse_;
    uint32_t noted_[kBones], seen_[kBones], pass_ = 0;
    float place_[kBones][3] = {};
    bool haveHeld_ = false, rigThisFrame_ = false, gunHere_ = false;
    uint32_t heldFrame_ = 0;
    int held_ = 0;  // pictures since the gun's first draw
    Mat rel_[dimaarms::kRowCount][dimaarms::kPaletteBones], next_[dimaarms::kRowCount][dimaarms::kPaletteBones];
    bool haveRel_[dimaarms::kRowCount][dimaarms::kPaletteBones] = {}, haveNext_[dimaarms::kRowCount][dimaarms::kPaletteBones] = {};
    dimaarms::Cache cache_;
    scenestart::Eyes eyes_;
    scenestart::State state_;
    uint32_t eyeFrame_ = kNoPicture, gunFrame_ = kNoPicture, armsFor_ = 0;
    int outRun_ = 0, sceneRun_ = 0;
};

// ---- A scene, picture by picture ----
struct SceneOf {
    float out[3] = {0.745f, 5.463f, 0.915f};  // the eye from the origin's drop to the scene's end
    int lead = 17;                            // pictures from the drop to the camera's first
    int gunLast = -1;                         // the gun's last picture, from the camera's first (-1: the one before it)
    int length = 40;                          // the camera's pictures
    int gunBack = 0;                          // pictures from the camera's last to the gun's next (0: the first one after it)
    int play = 4, after = 0;                  // pictures of play before the drop and after the camera
    int eyeBack = 0;                          // the eye back in its place so many pictures after the camera's last
    int First() const { return play + lead; }
    int Last() const { return play + lead + length - 1; }
    SceneOf& At(const float* eye) {
        std::memcpy(out, eye, sizeof(out));
        return *this;
    }
};
std::vector<Shot> Shots(const Poses& poses, const SceneOf& s) {
    std::vector<Shot> shots;
    const int first = s.First(), last = s.Last();
    for (int n = 0; n <= last + s.after; ++n) {
        Shot shot;
        if (n >= s.play && n <= last + s.eyeBack)
            std::memcpy(shot.eye, s.out, sizeof(shot.eye));
        shot.run = n >= first && n <= last ? n - first + 1 : 0;
        shot.gun = n <= first + s.gunLast || n > last + s.gunBack;
        const int away = n - first + 22;  // (the hands begin to leave the gun 22 pictures before the camera, the origin with them or not)
        shot.body = n > last || away < 0 ? &poses.play[static_cast<size_t>(n) % poses.play.size()]
                    : n < first          ? &poses.leave[std::min<size_t>(static_cast<size_t>(away), poses.leave.size() - 1)]
                                         : &poses.scene[static_cast<size_t>(n) % poses.scene.size()];
        shots.push_back(shot);
    }
    return shots;
}
std::vector<Drawn> Run(const Poses& poses, const std::vector<Shot>& shots, bool word, bool dima, uint32_t serial = 1000) {
    Sim sim(poses, word, dima, serial);
    std::vector<Drawn> out;
    out.reserve(shots.size());
    for (const Shot& s : shots)
        out.push_back(sim.Picture(s));
    return out;
}
bool g_word = true;  // what the tear's own checks (s3, s16, s19) are run with: "word0" on the command line, the old way, and they fail
struct Told {
    int torn = 0, firstTorn = -1, lastTorn = -1;  // pictures from the drop to the camera's last whose arms are a mix of ways
    float seam = 0.0f;                            // the worst
    int handed = -1;                              // the first picture from the camera's first on whose arms are all the game's (from the camera's first, 0 it)
    bool back = false;                            // ... and the mod's again before the camera's last
};
bool Torn(const Drawn& d) {
    return !d.Whole() || d.seam > 1e-4f;
}
Told Tell(const SceneOf& s, const std::vector<Drawn>& drawn) {
    Told t;
    for (int n = s.play; n <= s.Last(); ++n) {
        const Drawn& d = drawn[static_cast<size_t>(n)];
        if (Torn(d)) {
            ++t.torn;
            t.firstTorn = t.torn == 1 ? n - s.First() : t.firstTorn;
            t.lastTorn = n - s.First();
            t.seam = std::max(t.seam, d.seam);
        }
        if (n < s.First())
            continue;
        if (t.handed < 0 && d.AllArms(kGame))
            t.handed = n - s.First();
        else if (t.handed >= 0 && !d.AllArms(kGame))
            t.back = true;
    }
    return t;
}

// The eye's places when a scene's camera came that were out of play's (every log to 2026-12-16, 33 of 524 such cameras: these, some several times).
constexpr float kPlaces[][3] = {{0.745f, 5.463f, 0.915f}, {1.241f, -3.635f, 0.992f}, {0.434f, -3.630f, 0.328f}, {0.386f, -3.698f, 0.748f},
                                {0.524f, 4.175f, 0.440f}, {0.741f, 4.319f, 0.223f},  {0.701f, 4.330f, 0.548f},  {-0.490f, 4.425f, 0.918f},
                                {0.204f, 5.497f, 8.107f}, {0.823f, 6.554f, 0.759f},  {0.588f, 7.422f, 1.000f},  {0.734f, 8.117f, 0.037f},
                                {0.348f, 9.925f, 0.743f}, {12.264f, 1.886f, 6.285f}, {0.590f, 1.983f, 11.467f}, {-2.698f, 1.652f, 0.356f}};
constexpr float kRailing[3] = {0.745f, 5.463f, 0.915f}, kMask[3] = {1.241f, -3.635f, 0.992f}, kInPlace[3] = {0.7f, 1.8f, 0.4f};

void Rules(const Poses& made) {
    // (With no line of its own it's "sceneends" that puts it on, itself on with no line: the wiring's row reads skin.cpp for it.)
    const bool noLine = scenestart::kOnByDefault || sceneends::Default(sceneends::Words{}, sceneends::kSceneStart);
    Report("s1", "the word on with no line; the first bone's reach 5 m, the eye's the same; a second's stillness, a camera young for a second",
           noLine && scenestart::kReach == 5.0f && scenestart::kStillMost == 72 && scenestart::kYoung == 72 && scenestart::kMissedOut == 1 &&
               scenestart::kMissedIn == 2 && scenestart::kGunBack == 2 && scenestart::kCalm == 3,
           "on by default %d, reach %.1f m, still %d pictures at most, young %d", noLine, scenestart::kReach, scenestart::kStillMost,
           scenestart::kYoung);
    {
        // The origin's test itself, as skin.cpp had it, over its limits and what isn't a number; and play's place and beyond.
        int wrong = 0, asked = 0;
        const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
        const float values[] = {0.0f, 4.9999f, 5.0f, 5.0001f, -4.9999f, -5.0f, -5.0001f, 300.0f, nan, inf, -inf};
        for (float x : values)
            for (float y : values)
                for (float z : values) {
                    const Mat m = Shift(x, y, z);
                    ++asked;
                    wrong += scenestart::ByOrigin(m.m) != (std::fabs(x) < 5.0f && std::fabs(y) < 5.0f && std::fabs(z) < 5.0f);
                }
        int places = 0;
        for (float x = -0.45f; x <= 1.62f; x += 0.09f)
            for (float y = 0.2f; y <= 2.76f; y += 0.08f)
                for (float z = -0.45f; z <= 1.62f; z += 0.09f) {
                    const float eye[3] = {x, y, z};
                    places += scenestart::WhereIs(eye) != scenestart::Where::kPlay;
                }
        int out = 0;
        for (const auto& eye : kPlaces)
            out += scenestart::WhereIs(eye) == scenestart::Where::kOut;
        const float no[][3] = {{nan, 1, 1}, {1, inf, 1}, {1, 1, 31.0f}, {-200.0f, 30.0f, 400.0f}};
        int none = 0;
        for (const auto& eye : no)
            none += scenestart::WhereIs(eye) == scenestart::Where::kNone;
        Report("s1b", "the origin's test as it was, over its limits and NaN; every eye of play's in its place, every one of a scene's out of it, one in the "
                      "world neither",
               wrong == 0 && places == 0 && out == static_cast<int>(std::size(kPlaces)) && none == 4,
               "%d of %d answers other; %d of play's eyes out; %d of %d scenes' eyes out; %d of 4 none", wrong, asked, places, out,
               static_cast<int>(std::size(kPlaces)), none);
    }
    {
        // The word at 0: each draw of Dima's told again here from the first bones alone, as skin.cpp did before (the draw's own, and its rows' as this draw
        // or the last one drawn the player's had them), the gun's by its own, the 30 pictures after it.
        int differ = 0, draws = 0;
        for (const auto& place : kPlaces) {
            const SceneOf s = SceneOf{}.At(place);
            const std::vector<Shot> shots = Shots(made, s);
            const std::vector<Drawn> drawn = Run(made, shots, false, true);
            std::map<int, Mat> noted;  // a bone as last drawn the player's
            int last = -1000;          // the gun's last picture
            const auto within = [](const Mat& m) { return std::fabs(m.m[3]) < 5.0f && std::fabs(m.m[7]) < 5.0f && std::fabs(m.m[11]) < 5.0f; };
            for (int n = 0; n < static_cast<int>(shots.size()); ++n) {
                const Shot& shot = shots[static_cast<size_t>(n)];
                const Mat origin = Shift(shot.eye[0], shot.eye[1], shot.eye[2]);
                const bool rig = n - last <= 30;  // (in hand as the picture began)
                for (int pass = 0; pass < 2; ++pass)
                    for (int which : {5, 6, -1, 1, 0, 3, 2, 4}) {  // (-1: the gun's own, after the depth passes)
                        if (which < 0) {
                            last = shot.gun && within(origin * shot.body->gun) ? n : last;
                            continue;
                        }
                        const dimaarms::Draw& draw = dimaarms::kDraws[which];
                        const bool lately = n - last <= 30;
                        Way expect = kGame;
                        if (within(origin * shot.body->bone[draw.bones[0]])) {
                            for (int k = 0; k < draw.boneCount; ++k)
                                if (!dimaarms::Empty(draw, k))
                                    noted[draw.bones[k]] = origin * shot.body->bone[draw.bones[k]];
                            bool rows = rig && lately;
                            for (int r = 0; r < dimaarms::kRowCount; ++r)
                                if (dimaarms::RowsOf(draw) >> r & 1u) {
                                    const dimaarms::Row& row = dimaarms::kMarineRows[r];
                                    for (int k = 0; k < row.count; ++k)
                                        rows = rows && noted.count(row.bones[k]) != 0;
                                    rows = rows && within(noted[row.bones[0]]);
                                }
                            expect = rows ? kMod : lately ? kAlong : kGame;
                        }
                        ++draws;
                        differ += drawn[static_cast<size_t>(n)].arms[pass][which] != expect;
                    }
                differ += drawn[static_cast<size_t>(n)].sceneArms;
            }
        }
        Report("s2", "the word at 0: every draw of every scene's start told by the origin's test and the 30 frames alone, as before this file", differ == 0,
               "%d of %d draws otherwise", differ, draws);
    }
}

// The gun drawn for the first time in the launch just before a scene's camera (a checkpoint loaded with the scene next: the gas mask's came 41 pictures after
// it): the game's raise of it goes on through the origin's drop, and where its hands hold it isn't known yet.
void FirstRaise(const Poses& poses) {
    constexpr int kFirst = 130, kLead = 17, kLength = 30, kRaise = 43;  // the camera's first picture; the drop before it; the camera's; the raise's
    int scenes = 0, pictures = 0, mixed = 0, mixedStill = 0, ways = 0, placed = 0, handed = 0, learned = 0, followed = 0, known = 0;
    float apart = 0.0f;
    for (bool dima : {true, false})
        for (const float* place : {kRailing, kMask})
            for (int up = 1; up <= 110; up += up < 60 ? 1 : 50) {  // (pictures from the gun's first draw to the camera's; the last, 110, the hold known since)
                const bool knows = up > 60;
                Sim sim(poses, g_word, dima, 1000, false, true), still(poses, false, dima, 1000, false, true);  // (still: the origin never goes, the word at 0)
                float rest[kBones][3] = {};
                int gone = 0;
                for (int n = 0; n < kFirst + kLength; ++n) {
                    Shot s;
                    const int since = n - (kFirst - up), drop = n - (kFirst - kLead);
                    s.run = n >= kFirst ? n - kFirst + 1 : 0;
                    s.gun = since >= 0 && n < kFirst;
                    s.body = n >= kFirst             ? &poses.scene[static_cast<size_t>(n) % poses.scene.size()]
                             : knows && drop >= 0    ? &poses.leave[static_cast<size_t>(drop)]
                             : since < kRaise        ? &poses.leave[static_cast<size_t>(kRaise - 1 - std::max(since, 0))]
                                                     : &poses.play[static_cast<size_t>(n) % poses.play.size()];
                    const Drawn b = still.Picture(s);
                    Shot low = s;
                    if (drop >= 0)
                        std::memcpy(low.eye, place, sizeof(low.eye));
                    const Drawn a = sim.Picture(low);
                    if (n == kFirst + 1)
                        handed += a.AllArms(kGame);
                    if (since < 0 || n > kFirst)
                        continue;
                    ++pictures;
                    mixed += Torn(a), mixedStill += Torn(b);
                    ways += std::memcmp(a.arms, b.arms, sizeof(a.arms)) != 0;
                    if (drop >= 0)
                        (knows ? known : learned) += a.learns;
                    float off = 0.0f;
                    for (int bone = 0; bone < kBones; ++bone) {
                        const float *p = sim.Place(bone), *q = still.Place(bone);
                        if (!p || !q)
                            continue;
                        float at[3], of[3];
                        for (int i = 0; i < 3; ++i)
                            at[i] = p[i] - low.eye[i], of[i] = knows && drop >= 0 ? rest[bone][i] : q[i] - s.eye[i];
                        off = std::max(off, std::sqrt((at[0] - of[0]) * (at[0] - of[0]) + (at[1] - of[1]) * (at[1] - of[1]) + (at[2] - of[2]) * (at[2] - of[2])));
                        if (drop < 0)
                            std::memcpy(rest[bone], at, sizeof(at));
                    }
                    apart = std::max(apart, off);
                    placed += off > 0.002f;
                    gone += off > 0.002f;
                }
                ++scenes;
                followed += gone > 0;
            }
    char title[320];
    std::snprintf(title, sizeof(title), "the gun's first raise in the launch as a scene begins, the word at %d: every picture up to its camera's as with the origin in its place, the "
                                        "game's hands learned from till their hold on it is known, then not", g_word);
    Report("s19", title, ways == 0 && placed == 0 && mixed == mixedStill && handed == scenes && learned > 0 && known == 0,
           "%d scenes, %d pictures from the gun's first draw to the camera's first: %d drawn another way, %d with a bone elsewhere (%.3f m at most, in %d scenes); %d a mix against "
           "%d with the origin in its place (a raise's first two); %d learned from in the drop, %d with the hold known; the arms the scene's from its camera's 2nd in %d",
           scenes, pictures, ways, placed, apart, followed, mixed, mixedStill, learned, known, handed);
}

// How a picture's draws of Dima's arms went, for a check's line.
std::string Ways(const Drawn& d) {
    const char* const names[] = {"plastic", "gloves", "fingers", "legs", "sleeves", "body depth", "hands' depth"};
    std::string by[4];
    for (int i = 0; i < dimaarms::kDrawCount; ++i)
        by[d.arms[1][i]] += std::string(by[d.arms[1][i]].empty() ? "" : ", ") + names[i];
    std::string all;
    const char* const whose[] = {"", "the game's: ", "the mod's: ", "thrown along with the gun: "};
    for (int w = kGame; w <= kAlong; ++w)
        if (!by[w].empty())
            all += std::string(all.empty() ? "" : "; ") + whose[w] + by[w];
    return all;
}

void Tears(const Poses& poses, const char* id, const char* what) {
    const struct {
        const char* name;
        const float* eye;
        int lead;  // (the railing's let-go came 0.192 s after its camera: its origin's drop 17 pictures before it; the mask's 0.415 s)
    } scenes[] = {{"the railing", kRailing, 17}, {"the mask", kMask, 17}};
    for (const auto& scene : scenes) {
        SceneOf s = SceneOf{}.At(scene.eye);
        s.lead = scene.lead;
        const std::vector<Shot> shots = Shots(poses, s);
        Sim sim(poses, g_word, true, 1000, true);
        std::vector<Drawn> drawn;
        for (const Shot& shot : shots)
            drawn.push_back(sim.Picture(shot));
        const Told t = Tell(s, drawn), old = Tell(s, Run(poses, shots, false, true));
        int held = 0, learned = 0;  // from the drop to the camera's first: pictures with the mod's arms and gun whole; with the game's hands learned from
        for (int n = s.play; n <= s.First(); ++n) {
            const Drawn& d = drawn[static_cast<size_t>(n)];
            held += d.AllArms(kMod) && (!shots[static_cast<size_t>(n)].gun || d.gun[0] == kMod);
            learned += d.learns;
        }
        char title[256], where[96] = "";
        std::snprintf(title, sizeof(title), "%s, %s, the word at %d: no picture's arms torn from the origin's drop to the scene's end", what, scene.name, g_word);
        if (t.torn)
            std::snprintf(where, sizeof(where), " (%d to %d from the camera's first), one bone in places %.2f m apart", t.firstTorn, t.lastTorn, t.seam);
        Report(id, title,
               t.torn == 0 && t.seam == 0.0f && held == s.lead + 1 && learned == 0 && t.handed == 1 && !t.back && sim.otherwise == 0 &&
                   sim.sooner == old.handed - t.handed,
               "%d pictures torn%s; the gun and your own arms whole in %d of the %d up to its camera's first, %d of them learned from; the arms all the scene's "
               "from its camera's picture %d on; the picture before the camera: %s; %d answers not dimaarms.h's own",
               t.torn, where, held, s.lead + 1, learned, t.handed + 1, Ways(drawn[static_cast<size_t>(s.First() - 1)]).c_str(), sim.otherwise);
        // (What the word mends, whichever it's run with: the old way's own tear.)
        std::snprintf(title, sizeof(title), "%s, %s: the old way's tear is there to mend", what, scene.name);
        Report((std::string(id) + "o").c_str(), title, old.torn >= 20 && old.seam > 0.15f && old.handed > 5,
               "%d pictures torn (%d to %d from the camera's first), one bone in places %.2f m apart, the arms the scene's from the camera's picture %d (skin.cpp's "
               "line says %d pictures sooner with the word at 1)",
               old.torn, old.firstTorn, old.lastTorn, old.seam, old.handed + 1, sim.sooner);
    }
}

// The eye anywhere from 9 m under the origin to 13 over it: where the old way tears, and the new one.
void Heights(const Poses& poses, const char* id, const char* what, bool dima, int step) {
    float low[2] = {99.0f, 99.0f}, high[2] = {-99.0f, -99.0f};  // (under, over)
    int torn = 0, back = 0, late = 0, heights = 0, missed = 0;
    for (int i = -900; i <= 1300; i += step) {
        const float eye[3] = {0.745f, static_cast<float>(i) / 100.0f, 0.915f};
        const SceneOf s = SceneOf{}.At(eye);
        const std::vector<Shot> shots = Shots(poses, s);
        const Told old = Tell(s, Run(poses, shots, false, dima)), now = Tell(s, Run(poses, shots, true, dima));
        ++heights;
        if (old.torn) {
            const int over = i > 0;
            low[over] = std::min(low[over], eye[1]), high[over] = std::max(high[over], eye[1]);
        } else if ((i >= 470 && i <= 650) || (i <= -350 && i >= -530)) {  // (where any pose's first bones part)
            ++missed;
        }
        torn += now.torn;
        back += now.back;
        late += now.handed != (scenestart::WhereIs(eye) == scenestart::Where::kOut ? 1 : 2);
    }
    Report(id, what,
           torn == 0 && back == 0 && late == 0 && missed == 0 && low[1] > 3.9f && high[1] < 6.8f && high[0] < -3.2f && low[0] > -6.1f,
           "%d heights: the old way torn from %.2f to %.2f m over the origin and %.2f to %.2f under it, all the way; the new one: %d pictures torn, %d hand-overs "
           "taken back, %d not in the camera's second picture (the eye out of play's place) or third (in it)",
           heights, low[1], high[1], -high[0], -low[0], torn, back, late);
}

void Sweeps(const Poses& made) {
    Heights(made, "s4", "Dima's arms, the eye anywhere: the old way torn in two bands of heights, the new one nowhere", true, 5);
    Heights(made, "s4b", "the Marines' arms (none of them moved along with a gun): alike", false, 5);
    {
        // The hand-over's picture, by the gun's last one.
        const struct {
            const float* eye;
            int gunLast, now;
        } rows[] = {{kRailing, -1, 1}, {kRailing, 2, 1}, {kMask, -1, 1}, {kMask, 0, 2}, {kInPlace, -1, 2}, {kInPlace, 0, 3}, {kInPlace, 2, 5}, {kInPlace, -24, 2}};
        bool right = true;
        std::string numbers;
        for (const auto& r : rows) {
            SceneOf s = SceneOf{}.At(r.eye);
            s.gunLast = r.gunLast;
            s.play = 30;
            const std::vector<Shot> shots = Shots(made, s);
            const Told now = Tell(s, Run(made, shots, true, true)), old = Tell(s, Run(made, shots, false, true));
            right = right && now.handed == r.now && !now.back && now.torn == 0 && old.handed > now.handed;
            char one[128];
            std::snprintf(one, sizeof(one), "%sthe eye at %.2f, the gun's last %+d: picture %d (the old way %d)", numbers.empty() ? "" : "; ", r.eye[1], r.gunLast,
                          now.handed + 1, old.handed + 1);
            numbers += one;
        }
        Report("s5", "the arms the scene's from its camera's second picture (the eye out of play's place), its third (in it), or as late as the game draws the gun",
               right, "%s", numbers.c_str());
    }
    {
        int scenes = 0, pictures = 0, torn = 0, back = 0, never = 0, eyes = 0;
        std::vector<std::vector<float>> places;
        for (const auto& p : kPlaces)
            places.push_back({p[0], p[1], p[2]});
        for (float y : {0.4f, 1.8f, 2.54f, 3.2f, 3.6f, 4.6f, 6.0f, -0.5f, -2.0f, -4.4f, -5.2f, -6.0f})
            places.push_back({0.4f, y, 0.6f});
        for (bool dima : {true, false})
            for (const auto& p : places)
                for (int lead : {0, 1, 2, 17, 53})
                    for (int gunLast : {-18, -7, -2, -1, 0, 1, 7}) {
                        SceneOf s = SceneOf{}.At(p.data());
                        s.lead = lead, s.gunLast = gunLast, s.play = 22;
                        const std::vector<Drawn> drawn = Run(made, Shots(made, s), true, dima);
                        const Told t = Tell(s, drawn);
                        ++scenes;
                        torn += t.torn, back += t.back, never += t.handed < 0;
                        for (size_t n = 2; n < drawn.size(); ++n, ++pictures)  // (from the second: the first picture's depth pass comes before any gun)
                            eyes += std::memcmp(drawn[n].arms[0], drawn[n].arms[1], sizeof(drawn[n].arms[0])) != 0;
                    }
        Report("s6", "never a mix: every place, every lead, every last picture of the gun: each picture's arms all the player's or all the scene's, both eyes "
                     "alike, and the scene's to its end",
               torn == 0 && back == 0 && never == 0 && eyes == 0,
               "%d scenes, %d pictures: %d torn, %d hand-overs taken back, %d never made, %d pictures with the eyes apart", scenes, pictures, torn, back, never, eyes);
    }
}

// A small steady stream of numbers (the same every run).
struct Dice {
    uint32_t s = 12345;
    int Roll(int n) {
        s = s * 1664525u + 1013904223u;
        return static_cast<int>((s >> 8) % static_cast<uint32_t>(n));
    }
};
// The same pictures with the word at 0 and at 1: how many went otherwise, and how many were the scene's.
struct Against {
    std::vector<Drawn> old, now;
    int differ = 0, taken = 0;
    Against(const Poses& poses, const std::vector<Shot>& shots, bool dima = true) : old(Run(poses, shots, false, dima)), now(Run(poses, shots, true, dima)) {
        for (size_t n = 0; n < shots.size(); ++n)
            differ += !old[n].Same(now[n]), taken += now[n].sceneArms;
    }
};

void AsBefore(const Poses& made) {
    {
        // Play: 15000 pictures of walking (the origin's whole metres), the gun away now and then (a switch, a knife, a throw), the hands off it (a reload).
        Dice dice;
        std::vector<Shot> shots;
        float eye[3] = {0.5f, 1.7f, 0.5f};
        int away = 0, off = 0, gone = 0, longest = 0, steps = 0;
        for (int n = 0; n < 15000; ++n) {
            for (int i = 0; i < 3; ++i) {
                eye[i] += static_cast<float>(dice.Roll(41) - 20) / 1000.0f;
                const float low = i == 1 ? 0.2f : -0.45f, high = i == 1 ? 2.75f : 1.61f;
                if (eye[i] > high || eye[i] < low || (i != 1 && dice.Roll(400) == 0)) {
                    eye[i] += eye[i] > 0.5f * (low + high) ? -1.0f : 1.0f;
                    ++steps;
                }
                eye[i] = std::min(std::max(eye[i], low), high);
            }
            if (!away && dice.Roll(300) == 0)
                away = 1 + dice.Roll(200);
            if (!off && dice.Roll(250) == 0)
                off = 1 + dice.Roll(60);
            Shot s;
            std::memcpy(s.eye, eye, sizeof(eye));
            s.gun = away == 0;
            s.body = off ? &made.leave[static_cast<size_t>(off)] : &made.play[static_cast<size_t>(n) % made.play.size()];
            s.prop = dice.Roll(50) == 0;
            gone += away > 0;
            longest = std::max(longest, away);
            away -= away > 0;
            off -= off > 0;
            shots.push_back(s);
        }
        for (bool dima : {true, false}) {
            const Against a(made, shots, dima);
            Report(dima ? "s7" : "s7b", dima ? "play draw for draw and bit for bit as before: walking, the gun away, the hands off it" : "... with the Marines' arms",
                   a.differ == 0 && a.taken == 0, "%d of %zu pictures otherwise, %d the scene's (%d whole-metre steps, %d pictures with no gun, up to %d in a row)",
                   a.differ, shots.size(), a.taken, steps, gone, longest);
        }
    }
    {
        // The gun raised after a scene, by when the game has it up again and the origin back at the soldier's feet.
        int scenes = 0, gunLater[2] = {}, armsLater[2] = {}, torn[2] = {}, tornOld[2] = {};  // (the eye back with the scene's end; a picture to three later)
        for (const auto& p : kPlaces)
            for (int gunBack : {0, 1, 2, 10, 40})
                for (int eyeBack : {0, 1, 2, 3}) {
                    SceneOf s = SceneOf{}.At(p);
                    s.gunBack = gunBack, s.eyeBack = eyeBack, s.after = 50;
                    const Against a(made, Shots(made, s));
                    const auto first = [&](const std::vector<Drawn>& d, bool arms) {
                        for (int n = s.Last() + 1; n < static_cast<int>(d.size()); ++n)
                            if (arms ? d[static_cast<size_t>(n)].AllArms(kMod) : d[static_cast<size_t>(n)].gun[0] == kMod)
                                return n - s.Last();
                        return 999;
                    };
                    ++scenes;
                    const int late = eyeBack > 0;
                    gunLater[late] = std::max(gunLater[late], first(a.now, false) - first(a.old, false));
                    armsLater[late] = std::max(armsLater[late], first(a.now, true) - first(a.old, true));
                    for (size_t n = static_cast<size_t>(s.Last() + 1); n < a.now.size(); ++n)
                        torn[late] += Torn(a.now[n]), tornOld[late] += Torn(a.old[n]);
                }
        Report("s8", "after a scene with the eye out to its last picture your own gun and arms one picture later than before at most; the origin back later still, three",
               gunLater[0] <= 1 && armsLater[0] <= 1 && gunLater[1] <= 3 && armsLater[1] <= 3 && torn[0] <= tornOld[0] && torn[1] <= tornOld[1],
               "%d scenes: the gun %d and the arms %d pictures later at most, %d and %d with the origin late; pictures after it whose arms are a mix (a raise's first is "
               "one): %d against the old way's %d, %d against %d with the origin late",
               scenes, gunLater[0], armsLater[0], gunLater[1], armsLater[1], torn[0], tornOld[0], torn[1], tornOld[1]);
        // ... and a scene with the eye in play's place, as nearly every level's: only the pictures from the hand-over to the old way's let-go otherwise.
        int outside = 0, inside = 0, pictures = 0;
        for (int gunBack : {0, 1, 2, 10, 40})
            for (int length : {5, 20, 33, 40, 71, 72, 73, 150}) {
                SceneOf s = SceneOf{}.At(kInPlace);
                s.gunBack = gunBack, s.length = length, s.after = 50;
                const Against a(made, Shots(made, s));
                for (int n = 0; n < static_cast<int>(a.now.size()); ++n, ++pictures) {
                    const bool differ = !a.old[static_cast<size_t>(n)].Same(a.now[static_cast<size_t>(n)]);
                    (n >= s.First() + 2 && n <= std::min(s.First() + 29, s.Last() + 3) ? inside : outside) += differ;
                }
            }
        Report("s8b", "a scene with the eye in play's place, 5 to 150 pictures long: nothing otherwise but between the hand-over and the old way's let-go (or three "
                      "pictures after a shorter camera), the raise after it bit for bit as before",
               outside == 0 && inside > 0, "%d of %d pictures otherwise outside it (%d inside)", outside, pictures, inside);
    }
    {
        // Rides and deaths: the camera scripted, the gun drawn all along; with pictures without it.
        const auto ride = [&](int missing, int from) {
            std::vector<Shot> shots;
            for (int n = 0; n < 400; ++n) {
                Shot s;
                s.eye[0] = 0.4f, s.eye[1] = 1.74f, s.eye[2] = 0.8f;
                s.run = n >= 40 && n < 340 ? n - 39 : 0;
                s.gun = !(n >= from && n < from + missing);
                s.body = &made.play[static_cast<size_t>(n) % made.play.size()];
                shots.push_back(s);
            }
            const Against a(made, shots);
            return std::pair<int, int>{a.differ, a.taken};
        };
        const auto whole = ride(0, 0), gap = ride(1, 60), start = ride(1, 40), late = ride(3, 40), longer = ride(20, 50), old = ride(20, 113);
        Report("s9", "a ride or a death with the gun in hand bit for bit as before, a picture without its gun too; one without it for longer in its first second "
                     "gets the hands back on the gun's second picture",
               whole.first == 0 && gap.first == 0 && start.first == 0 && late.second == 3 && late.first == 3 && longer.second == 20 && old.first == 0,
               "pictures otherwise: %d, with a picture's gap %d, at the start %d; three without the gun at the start: the scene's for %d pictures, then as before; "
               "twenty: %d; twenty after its first second: %d",
               whole.first, gap.first, start.first, late.second, longer.second, old.first);
    }
    {
        // A scripted picture or two in play (3 of 523 such cameras were that short).
        int held = 0, away = 0;
        for (int run : {1, 2})
            for (bool gun : {true, false}) {
                std::vector<Shot> shots;
                for (int n = 0; n < 120; ++n) {
                    Shot s;
                    s.eye[1] = 1.7f;
                    s.run = n >= 60 && n < 60 + run ? n - 59 : 0;
                    s.gun = gun || n < 58 || n >= 75;
                    s.body = &made.play[static_cast<size_t>(n) % made.play.size()];
                    shots.push_back(s);
                }
                (gun ? held : away) = std::max(gun ? held : away, Against(made, shots).differ);
            }
        Report("s10", "a scripted picture or two in play: as before with the gun in hand; in a switch's, the game's arms for three pictures at most",
               held == 0 && away <= 3, "%d pictures otherwise with the gun, %d at most without it", held, away);
    }
    {
        // A switch (24 pictures without a gun), a knife (90), in a ride gone on a second and more.
        int differ = 0, taken = 0;
        for (int from : {73, 74, 100, 200})
            for (int gone : {24, 90}) {
                std::vector<Shot> shots;
                for (int n = 0; n < 400; ++n) {
                    Shot s;
                    s.eye[1] = 1.74f;
                    s.run = n >= 40 ? n - 39 : 0;
                    s.gun = !(s.run >= from && s.run < from + gone);
                    s.body = &made.play[static_cast<size_t>(n) % made.play.size()];
                    shots.push_back(s);
                }
                const Against a(made, shots);
                differ += a.differ, taken += a.taken;
            }
        Report("s11", "a switch or a knife in a ride gone on a second: bit for bit as before", differ == 0 && taken == 0, "%d pictures otherwise, %d the scene's",
               differ, taken);
    }
    {
        // A place with the eye out of play's and no scene (the eye 4.4 m over the origin, 6 m, 3 m, back): 500 pictures of it.
        std::vector<Shot> shots;
        for (int n = 0; n < 700; ++n) {
            Shot s;
            s.eye[1] = n < 100 || n >= 600 ? 2.4f : n < 200 ? 4.4f : n < 500 ? 6.0f : 3.0f;
            s.body = &made.play[static_cast<size_t>(n) % made.play.size()];
            shots.push_back(s);
        }
        const Against a(made, shots);
        int tornOld = 0, torn = 0, games = 0, still = 0, thrown = 0, learnsLate = 0;
        for (size_t n = 2; n < shots.size(); ++n) {
            tornOld += Torn(a.old[n]);
            torn += Torn(a.now[n]);
            games += !a.now[n].AllArms(kMod) || a.now[n].gun[0] != kMod || a.now[n].part[0] != kAlong;
            thrown += a.now[n].thrown > 1e-4f;
            still += !a.now[n].learns;
            learnsLate += n > 100 + static_cast<size_t>(scenestart::kStillMost) + 2 && !a.now[n].learns;
        }
        Report("s12", "a place where the eye is out of play's with no scene: your own arms whole on the gun all along, the game's hands learned from again after a second",
               torn == 0 && games == 0 && thrown == 0 && a.taken == 0 && learnsLate == 0 && still >= scenestart::kStillMost,
               "%d pictures torn (the old way %d), %d not the player's, %d with nothing learned, %d of them later than that", torn, tornOld, games, still, learnsLate);
    }
    {
        // A scene's own thing in its camera's first pictures (a mask, a knife: the first person's stencil), and the gun's parts through the drop.
        float old = 0.0f, parts = 0.0f;
        int apart = 0, along[2] = {}, first[2] = {};  // (the eye in play's place, out of it: a thing moved along; ... in the camera's first picture)
        for (const float* place : {kRailing, kMask, kInPlace}) {
            const int out = place != kInPlace;
            const SceneOf s = SceneOf{}.At(place);
            std::vector<Shot> shots = Shots(made, s);
            for (int n = s.First(); n <= s.Last(); ++n)
                shots[static_cast<size_t>(n)].prop = true;
            const Against a(made, shots);
            for (int n = s.play; n <= s.Last(); ++n) {
                const Drawn &was = a.old[static_cast<size_t>(n)], &is = a.now[static_cast<size_t>(n)];
                if (n >= s.First()) {
                    old = std::max(old, was.thrown);
                    (n == s.First() ? first[out] : along[out]) += is.prop[0] == kAlong || is.prop[1] == kAlong;
                } else {
                    parts = std::max(parts, is.thrown);
                    apart += is.part[0] != kAlong || is.part[1] != kAlong;
                }
            }
        }
        Report("s13", "a scene's own things not moved along with the gun (the old way throws them), but in its camera's first picture with the eye in play's place, where "
                      "nothing tells it yet; the gun's own parts on it all through the drop",
               old > 0.2f && along[0] == 0 && along[1] == 0 && first[1] == 0 && first[0] <= 1 && parts < 1e-4f && apart == 0,
               "thrown %.2f m by the old way; now %d pictures with one along (%d in a camera's first); the gun's parts %.4f m off it, %d pictures without it", old,
               along[0] + along[1], first[0] + first[1], parts, apart);
    }
}

void Steps() {
    using scenestart::Event;
    using scenestart::Picture;
    using scenestart::State;
    struct Try {
        const char* what;
        std::vector<Picture> pictures;
        std::vector<Event> events;
        bool arms;
    };
    const Picture play{0, true, false, true}, bare{0, false, false, false};
    const auto scene = [](int run, bool gun, bool out, bool hands) { return Picture{run, gun, out, hands}; };
    const Try tries[] = {
        {"play", {play, play, play}, {Event::kNone, Event::kNone, Event::kNone}, false},
        {"the eye out, the gun gone", {play, scene(1, false, true, true)}, {Event::kNone, Event::kTaken}, true},
        {"the eye out, the gun still drawn", {play, scene(1, true, true, true)}, {Event::kNone, Event::kNone}, false},
        {"the eye out with no camera", {Picture{0, false, true, true}, Picture{0, false, true, true}}, {Event::kNone, Event::kNone}, false},
        {"the eye in, one without the gun", {play, scene(1, false, false, true)}, {Event::kNone, Event::kNone}, false},
        {"the eye in, two", {play, scene(1, false, false, true), scene(2, false, false, true)}, {Event::kNone, Event::kNone, Event::kTaken}, true},
        {"the eye in, one, the gun, one", {scene(1, false, false, true), scene(2, true, false, true), scene(3, false, false, true)},
         {Event::kNone, Event::kNone, Event::kNone}, false},
        {"no hand of the mod's to hold back", {scene(1, false, false, false), scene(2, false, false, false)}, {Event::kNone, Event::kNone}, false},
        {"... but the eye out", {scene(1, false, true, false)}, {Event::kTaken}, true},
        {"an old camera", {scene(72, true, false, true), scene(73, false, false, true), scene(74, false, false, true)}, {Event::kNone, Event::kNone, Event::kNone}, false},
        {"a camera a second old", {scene(70, true, false, true), scene(71, false, false, true), scene(72, false, false, true)},
         {Event::kNone, Event::kNone, Event::kTaken}, true},
        {"a ride after all", {scene(1, false, false, true), scene(2, false, false, true), scene(3, true, false, true), scene(4, true, false, true)},
         {Event::kNone, Event::kTaken, Event::kNone, Event::kGun}, false},
        {"the gun under the scene's origin", {scene(1, false, true, true), scene(2, true, true, true), scene(3, true, true, true)},
         {Event::kTaken, Event::kNone, Event::kNone}, true},
        {"the 30 frames gone by", {scene(1, false, false, true), scene(2, false, false, true), scene(3, false, false, false), scene(4, false, false, false)},
         {Event::kNone, Event::kTaken, Event::kOver, Event::kNone}, false},
        {"a cut's picture missed", {scene(1, false, true, true), Picture{0, false, true, true}, scene(1, false, true, true)},
         {Event::kTaken, Event::kNone, Event::kNone}, true},
        {"over, the eye still out", {scene(1, false, true, true), Picture{0, false, true, true}, Picture{0, false, true, true}, Picture{0, false, true, true}},
         {Event::kTaken, Event::kNone, Event::kNone, Event::kOver}, false},
        {"over, the gun up", {scene(1, false, true, true), play}, {Event::kTaken, Event::kOver}, false},
        {"over, no gun, no hands", {scene(1, false, true, true), bare}, {Event::kTaken, Event::kOver}, false},
    };
    int wrong = 0;
    std::string which;
    for (const Try& t : tries) {
        State s;
        bool right = t.pictures.size() == t.events.size();
        for (size_t i = 0; right && i < t.pictures.size(); ++i)
            right = scenestart::Step(s, t.pictures[i]) == t.events[i];
        right = right && s.arms == t.arms;
        if (!right) {
            ++wrong;
            which += std::string(which.empty() ? "" : "; ") + t.what;
        }
    }
    Report("s14", "the step's rules one by one", wrong == 0, "%d of %zu otherwise%s%s", wrong, std::size(tries), which.empty() ? "" : ": ", which.c_str());
    {
        // The eyes kept: the last two pictures' out of play's place, each picture's last view's; asked of this picture and the one before, over the serial's end.
        int wrongEyes = 0;
        for (uint32_t from : {5u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0u}) {
            scenestart::Eyes e;
            const float in[3] = {0.5f, 1.8f, 0.5f}, a[3] = {0.5f, 5.4f, 0.5f}, b[3] = {0.5f, -3.6f, 0.5f}, world[3] = {-250.0f, 3.0f, 80.0f};
            const Mat high = Shift(0.5f, 6.2f, 0.5f), low = Shift(0.5f, -5.3f, 0.5f);
            scenestart::NoteEye(e, in, from);
            wrongEyes += scenestart::OutNow(e) || scenestart::ByEye(e, high.m, from);
            scenestart::NoteEye(e, a, from + 1), scenestart::NoteEye(e, a, from + 1), scenestart::NoteEye(e, world, from + 1);
            wrongEyes += !scenestart::OutNow(e) || !scenestart::ByEye(e, high.m, from + 1) || scenestart::ByEye(e, low.m, from + 1);
            scenestart::NoteEye(e, b, from + 2);
            wrongEyes += !scenestart::ByEye(e, high.m, from + 2) || !scenestart::ByEye(e, low.m, from + 2);   // (the one before's eye too)
            wrongEyes += scenestart::ByEye(e, high.m, from + 3) || !scenestart::ByEye(e, low.m, from + 3);    // (not the one before that)
            wrongEyes += scenestart::ByEye(e, low.m, from + 4);
            scenestart::NoteEye(e, in, from + 3);
            wrongEyes += scenestart::OutNow(e);
        }
        Report("s15", "the eyes of this picture and the one before, the last seen out or in, over the end of the pictures' serials too", wrongEyes == 0, "%d otherwise",
               wrongEyes);
    }
    {
        // The word's pictures: the line read (asked) and read again anywhere, a scene's start by the eye or by the camera, one with no hand of the mod's.
        const Picture eye{0, true, true, true}, cut{1, false, false, true}, in{2, false, false, true}, empty{1, false, false, false}, later{2, false, false, false};
        struct Shoot {
            const char* what;
            std::vector<std::pair<bool, Picture>> pictures;  // (asked for as it's handed over)
            int begins;                                      // the picture it begins with (-1: none)
        };
        const Shoot shoots[] = {
            {"by the eye", {{true, play}, {true, eye}, {false, eye}, {false, cut}}, 1},
            {"by the camera", {{true, play}, {true, play}, {true, cut}, {false, in}}, 2},
            {"not asked for", {{false, play}, {false, eye}, {false, cut}}, -1},
            {"asked for in the middle of one", {{false, play}, {false, eye}, {true, eye}, {true, cut}, {true, in}}, -1},
            {"... the next one's", {{false, cut}, {true, in}, {true, play}, {true, cut}}, 3},
            {"asked for again in it", {{true, play}, {true, cut}, {true, in}, {true, in}, {true, play}, {true, play}}, 1},
            {"no hand of the mod's", {{true, bare}, {true, empty}, {true, later}, {true, play}, {true, cut}}, 4},
            {"taken back, asked for in a scene", {{true, play}, {false, play}, {true, cut}}, -1},
        };
        int wrongFilm = 0;
        std::string whichFilm;
        for (const Shoot& t : shoots) {
            scenestart::Film f;
            int began = -1, times = 0;
            for (size_t i = 0; i < t.pictures.size(); ++i)
                if (scenestart::FilmBegins(f, t.pictures[i].first, t.pictures[i].second)) {
                    began = began < 0 ? static_cast<int>(i) : began;
                    ++times;
                }
            if (began != t.begins || times != (t.begins >= 0)) {
                ++wrongFilm;
                whichFilm += std::string(whichFilm.empty() ? "" : "; ") + t.what;
            }
        }
        Report("s18", "the word's pictures begin with a scene's first picture alone, once, whenever the line is read, and wait for one with hands of the mod's drawn",
               wrongFilm == 0, "%d of %zu otherwise%s%s", wrongFilm, std::size(shoots), whichFilm.empty() ? "" : ": ", whichFilm.c_str());
    }
}

// ---- A scene's tail: no arm hovering (scenestart.h's Tail, weapon.txt "hoverout") ----
void Tails() {
    using scenestart::TailPicture;
    // A picture as it's handed over: the scripted camera's run, its eye out of play's place, seen in it, hands of the mod's due, a quick-time event.
    const auto at = [](int run, bool out, bool play, bool hands = false, bool qte = false) { return TailPicture{run, out, play, hands, qte}; };
    struct Try {
        const char* what;
        std::vector<TailPicture> pictures;
        std::vector<bool> left;  // after each: the picture to come's arms left out
    };
    const Try tries[] = {
        {"play", {at(0, false, true), at(0, false, true)}, {false, false}},
        {"a scene's own arms, the eye out to its camera's end", {at(1, true, false), at(2, true, false), at(0, true, false), at(0, false, true), at(0, false, true)},
         {false, false, false, false, false}},
        {"the eye back in play's place under the camera (Comrades' gas mask, the fight watched)",
         {at(1, true, false), at(2, true, false), at(3, false, true), at(4, false, true), at(0, false, true)}, {false, false, true, true, false}},
        {"a ride: the eye in play's place all along", {at(1, false, true), at(2, false, true), at(300, false, true)}, {false, false, false}},
        {"a fist fight's triggers live from the camera's first picture (the railing)", {at(1, true, false, false, true), at(2, false, true), at(3, false, true)},
         {false, false, false}},
        {"a quick-time event in the tail: the scene's arms to the run's end", {at(1, true, false), at(2, false, true), at(3, false, true, false, true), at(4, false, true)},
         {false, true, false, false}},
        {"a gun drawn or hands of the mod's due in the tail", {at(1, true, false), at(2, false, true, true), at(3, false, true), at(4, false, true, true)},
         {false, false, true, false}},
        {"the eye out again, and back", {at(1, true, false), at(2, false, true), at(3, true, false), at(4, false, true)}, {false, true, false, true}},
        {"the eye not seen", {at(1, true, false), at(2, false, false)}, {false, false}},
        {"a cut's picture or two missed", {at(1, true, false), at(2, false, true), at(0, false, true), at(0, false, true), at(1, false, true)},
         {false, true, false, false, true}},
        {"the camera gone, a new one in play's place", {at(1, true, false), at(0, false, true), at(0, false, true), at(0, false, true), at(1, false, true), at(2, false, true)},
         {false, false, false, false, false, false}},
        {"the eye out with no scripted camera", {at(0, true, false), at(0, false, true), at(1, false, true)}, {false, false, false}},
    };
    int wrong = 0;
    std::string which;
    for (const Try& t : tries) {
        scenestart::Tail s;
        bool right = t.pictures.size() == t.left.size();
        for (size_t i = 0; right && i < t.pictures.size(); ++i)
            right = scenestart::TailStep(s, t.pictures[i]) == t.left[i] && s.out == t.left[i];
        if (!right) {
            ++wrong;
            which += std::string(which.empty() ? "" : "; ") + t.what;
        }
    }
    Report("s20", "a scene's tail (\"hoverout 1\", off with no line): nothing of the player's drawn with the camera on and the eye back in play's place after it was out, "
                  "no hand of the mod's due and no quick-time event in the run; a ride, a fight, a scene whose eye stays out as before",
           !scenestart::kHoverOutByDefault && wrong == 0, "on by default %d; %d of %zu otherwise%s%s", scenestart::kHoverOutByDefault, wrong, std::size(tries),
           which.empty() ? "" : ": ", which.c_str());
    {
        // Comrades' archway as the log of 2026-12-17 has it (08:58:47 to 08:59:42 at 72 a second, 3920 pictures with Dima): the scene's own arms with the eye
        // out for 1676 pictures, its last 2244 with the eye back, nothing due; then play. The railing's fist fight just after (its triggers live from before its
        // camera, 1556 pictures): 110 out, 1446 back. A ride like the opening one (its eye in play's place all along): 7200 pictures, a gun for the last.
        const auto run = [&](int out, int back, bool qte, bool gunLast, int& left, bool& play) {
            scenestart::Tail s;
            left = 0;
            int picture = 0;
            for (int i = 0; i < out; ++i)
                left += scenestart::TailStep(s, at(++picture, true, false, false, qte));
            for (int i = 0; i < back; ++i)
                left += scenestart::TailStep(s, at(++picture, false, true, gunLast && i + 1 == back, qte));
            play = !scenestart::TailStep(s, at(0, false, true, true, false));
        };
        int mask = 0, fight = 0, ride = 0;
        bool maskPlay = false, fightPlay = false, ridePlay = false;
        run(1676, 2244, false, false, mask, maskPlay);
        run(110, 1446, true, false, fight, fightPlay);
        run(0, 7200, false, true, ride, ridePlay);
        Report("s21", "\"hoverout 1\" on the log's scenes: the archway's last 2244 pictures with nothing of the player's drawn, play's first picture his own; the railing's fight and the "
                      "opening ride as before",
               mask == 2244 && maskPlay && fight == 0 && fightPlay && ride == 0 && ridePlay, "the archway %d of 2244 left out (play %d), the fight %d, the ride %d", mask,
               maskPlay, fight, ride);
    }
}

// ---- The scene's own arms' views: turned with the head from the first picture they're in, all of a picture's alike ----
// The game draws the first person with views of its own, and in a scripted picture skin.cpp's LockBody turns them where they're uploaded, by the turn
// camera.cpp noted as the picture's cameras were built (viewturn.h). Here a scene's start goes through those three's way of it with viewturn.h's own functions:
// each picture's view build, then each eye's uploads, one of the first person's before the main view's (its depth pass) and three after it.
constexpr int kUploads = 10;  // body, main, body, body, body; the second eye's alike
bool MainView(int upload) {
    return upload % 5 == 1;
}
void Head(float yaw, float pitch, float roll, float* q) {  // (degrees)
    const float half = 3.14159265f / 360.0f;
    const float y[4] = {0.0f, std::sin(yaw * half), 0.0f, std::cos(yaw * half)}, p[4] = {std::sin(pitch * half), 0.0f, 0.0f, std::cos(pitch * half)},
                r[4] = {0.0f, 0.0f, std::sin(roll * half), std::cos(roll * half)};
    float yp[4];
    viewturn::QuatMul(y, p, yp);
    viewturn::QuatMul(yp, r, q);
}
// A camera's right, up, back and place, as the game's rows have them; a scripted one's w lanes as the railing's came.
void CameraAt(float yaw, float pitch, float roll, const float* place, bool scripted, float* m) {
    const float a = yaw * 3.14159265f / 180.0f, s = std::sin(a), c = std::cos(a);
    const float rows[16] = {-c, 0, -s, 0, 0, 1, 0, 0, s, 0, -c, 0, place[0], place[1], place[2], 1};
    std::memcpy(m, rows, sizeof(rows));
    float q[4];
    Head(0.0f, pitch, roll, q);
    viewturn::TurnLocal(m, q);
    if (scripted)
        m[3] = -0.998f, m[7] = 0.998f, m[11] = -0.068f;
}
// 352 bytes of a view's constants, as the railing's came (its field of view 55 degrees).
void Upload352(const float* rows, const double* eye, float* f) {
    std::fill(f, f + viewturn::kPerViewBytes / 4, 0.0f);
    float *view = f + viewturn::kViewAt, *p = f + viewturn::kProjectionAt;
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            view[4 * r + i] = rows[3 * r + i];
        view[4 * r + 3] = static_cast<float>(-(rows[3 * r] * eye[0] + rows[3 * r + 1] * eye[1] + rows[3 * r + 2] * eye[2]));
        f[viewturn::kEyeAt + r] = static_cast<float>(eye[r]);
    }
    view[15] = 1.0f;
    p[0] = p[5] = 1.92098f, p[10] = -1.0f, p[11] = -0.06f, p[14] = -1.0f;
    viewturn::Mul4(p, view, f + viewturn::kViewProjectionAt);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            f[viewturn::kFromEyeAt + 4 * r + c] = p[4 * r] * view[c] + p[4 * r + 1] * view[4 + c] + p[4 * r + 2] * view[8 + c];
        f[viewturn::kFromEyeAt + 4 * r + 3] = p[4 * r + 3];
    }
}
float DegreesApart(const float* a, const float* b) {  // two cameras' rows (nine numbers)
    float trace = 0.0f;
    for (int i = 0; i < 9; ++i)
        trace += a[i] * b[i];
    return std::acos(std::min(std::max((trace - 1.0f) / 2.0f, -1.0f), 1.0f)) * 180.0f / 3.14159265f;
}
struct ViewsCase {
    bool word = true;      // the word's part of it in (ViewTurn::sceneArms, BodyPick::byRows, a picture's views all or none); else the arms handed over alone
    bool hands = true;     // a gun in hand up to the camera, the mod's hands on it
    int guess = 0;         // the age the last run's main view named (-1: the session's first run)
    int behind = 0;        // the view builds so many ahead of the picture drawn (0: every picture measured; 1: a slower PC)
    int made = 0;          // ... with one ahead, the next one made before this upload of the picture's
    bool eyeOut = true;    // the eye out of play's place
    bool look = true;      // the look still written as the camera comes (xr_runtime.cpp lets it go at its third picture)
    float head[3] = {}, scene[3] = {}, turning = 0.0f;  // yaw, pitch, roll (degrees); the scene's camera's turn a picture
};
struct ViewsTold {
    int mixed = 0;               // pictures with one eye's views some turned and some not
    int pictures = 0, off = 0;   // pictures with no arm of the mod's, the scene's own in them; ... all of their views off the scene
    int from = -1, on = -1;      // the first of them, and the first on the scene (the camera's first picture: 0)
    float apart = 0.0f;          // the farthest one eye's views were from each other (degrees)
};
ViewsTold SceneViews(const ViewsCase& c) {
    struct Build {
        bool valid = false, scripted = false;
        camera::BodyTurn turn;
    };
    constexpr int kFirst = 6, kPictures = 20;
    const float place[3] = {-243.1f, 3.4f, 80.7f};
    const double eye[3] = {0.745, c.eyeOut ? 5.463 : 1.8, 0.915};
    std::vector<Build> builds;
    camera::ViewTurn published{};
    viewturn::Level level;
    const auto publish = [&](int picture, bool look, bool sceneArms) {
        published = camera::ViewTurn{};
        Head(c.head[0] + 0.1f * static_cast<float>(picture), c.head[1], c.head[2], published.head);
        published.haveLook = look;
        published.sceneArms = c.word && sceneArms;
        published.lookSign = -1.0f;
    };
    const auto build = [&]() {  // (views.cpp's MakeEyes: camera.cpp's TurnToHead and NoteBodyTurn)
        const int n = static_cast<int>(builds.size());
        Build b;
        float m[16], body[16], was[16];
        b.scripted = n >= kFirst;
        if (b.scripted)
            CameraAt(c.scene[0] + c.turning * static_cast<float>(n - kFirst), c.scene[1], c.scene[2], place, true, m);
        else
            CameraAt(c.scene[0], c.scene[1], 0.0f, place, false, m);
        std::memcpy(was, m, sizeof(m));
        std::memcpy(body, m, sizeof(m));
        viewturn::Turn(m, published, b.scripted, 1, false, level, body, b.scripted ? c.head[0] * 3.14159265f / 180.0f : 0.0f);
        b.valid = b.scripted && !published.BodyLeft() && viewturn::OwnFrameTurn(was, m, b.turn.turn);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i) {
                b.turn.before[3 * r + i] = was[4 * r + i];
                b.turn.after[3 * r + i] = m[4 * r + i];
            }
        std::memcpy(b.turn.place, place, sizeof(place));
        builds.push_back(b);
    };
    ViewsTold told;
    scenestart::State state;
    int run = 0, lastNamed = c.guess;
    publish(0, c.look, false);
    for (int k = 0; k < c.behind; ++k)
        build();
    for (int n = 0; n < kPictures; ++n) {
        if (!c.behind)
            build();
        // skin.cpp's LockBody over the picture's uploads.
        camera::BodyTurn latched[4];
        int count = -1;  // (latched at the picture's first upload it looks at: BeginBodyFrame)
        viewturn::BodyPick pick;
        bool left = false;  // (a first-person view come before any build to turn it by: g_sceneViewsLeft)
        float drawn[2][4][9];
        for (int u = 0; u < kUploads; ++u) {
            if (c.behind && u == c.made)
                build();
            const Build& of = builds[static_cast<size_t>(n)];
            float f[viewturn::kPerViewBytes / 4];
            if (MainView(u)) {
                const float side = u < 5 ? -0.032f : 0.032f;
                const double at[3] = {place[0] + side * of.turn.after[0], place[1] + side * of.turn.after[1], place[2] + side * of.turn.after[2]};
                Upload352(of.turn.after, at, f);
            } else {
                Upload352(of.turn.before, eye, f);
            }
            const bool wanted = builds.back().valid;  // (camera::BodyTurnWanted)
            if (wanted && !(c.word && left)) {
                if (count < 0) {
                    count = 0;
                    for (size_t k = builds.size(); k-- > 0 && count < 4 && builds[k].valid;)
                        latched[count++] = builds[k].turn;
                    pick.guess = lastNamed;
                    pick.byRows = c.word;
                }
                viewturn::BodyView v;
                viewturn::PerViewFault fault;
                const bool named = pick.named;
                if (viewturn::LockBodyPerView(f, latched, count, pick, v, fault) == viewturn::kMainView && !named && pick.named)
                    lastNamed = pick.use;
            }
            if (MainView(u))
                continue;
            left = left || !wanted;
            const int in = u % 5 == 0 ? 0 : u % 5 - 1;
            for (int r = 0; r < 3; ++r)
                for (int i = 0; i < 3; ++i)
                    drawn[u / 5][in][3 * r + i] = f[viewturn::kViewAt + 4 * r + i];
        }
        float apart = 0.0f, off = 0.0f;
        for (const auto& pass : drawn)
            for (const auto& view : pass) {
                apart = std::max(apart, DegreesApart(view, pass[0]));
                off = std::max(off, DegreesApart(view, builds[static_cast<size_t>(n)].turn.after));
            }
        told.mixed += apart > 2.0f;
        told.apart = std::max(told.apart, apart);
        if (n > kFirst && (state.arms || !c.hands)) {
            ++told.pictures;
            told.from = told.from < 0 ? n - kFirst : told.from;
            told.off += apart <= 2.0f && off > 2.0f;
            told.on = told.on < 0 && off <= 2.0f ? n - kFirst : told.on;
        }
        // The picture handed over (xr_runtime.cpp): the cameras built since the last one counted, the step, the next build's turn.
        run = builds.back().scripted ? run + 1 : 0;
        scenestart::Picture p;
        p.run = run, p.gun = c.hands && n < kFirst, p.eyeOut = c.eyeOut && n >= kFirst - 3, p.hands = c.hands;
        scenestart::Step(state, p);
        publish(n + 1, c.look && run < 3, state.arms || (run > 0 && !p.hands));
    }
    return told;
}

void Views() {
    Dice dice;
    const auto some = [&](float low, float high) { return low + (high - low) * static_cast<float>(dice.Roll(10001)) / 10000.0f; };
    {
        // The turn itself, with and without the word's say: the body's camera left with the look written; with no arm of the mod's, as once the look is let go.
        int turns = 0, other = 0, scenes = 0, otherScene = 0;
        for (int i = 0; i < 4000; ++i) {
            const float place[3] = {some(-400, 400), some(-5, 30), some(-400, 400)};
            const bool scripted = i % 4 != 0;
            float made[16], body[16];
            CameraAt(some(-180, 180), some(-60, 60), some(-20, 20), place, scripted, made);
            CameraAt(some(-180, 180), some(-60, 60), some(-20, 20), place, scripted, body);
            camera::ViewTurn t{};
            Head(some(-80, 80), some(-50, 50), some(-15, 15), t.head);
            t.haveLook = true, t.lookYaw = some(-3, 3), t.currentYaw = some(-1, 1), t.lookSign = -1.0f;
            const auto turn = [&](bool look, bool sceneArms, float* m, float* b) {
                std::memcpy(m, made, sizeof(made)), std::memcpy(b, body, sizeof(body));
                t.haveLook = look, t.sceneArms = sceneArms;
                viewturn::Level level;
                viewturn::Turn(m, t, scripted, 1, false, level, b, 0.3f);
            };
            float mainLook[16], bodyLook[16], mainScene[16], bodyScene[16], mainGone[16], bodyGone[16];
            turn(true, false, mainLook, bodyLook);
            turn(true, true, mainScene, bodyScene);
            ++turns;
            other += std::memcmp(bodyLook, body, sizeof(body)) != 0 || std::memcmp(mainLook, mainScene, sizeof(mainLook)) != 0;
            if (scripted) {
                turn(false, false, mainGone, bodyGone);
                ++scenes;
                otherScene += std::memcmp(mainScene, mainGone, sizeof(mainGone)) != 0 || std::memcmp(bodyScene, bodyGone, sizeof(bodyGone)) != 0;
            } else {
                otherScene += std::memcmp(bodyScene, body, sizeof(body)) != 0;  // (the player's kind of camera: never)
            }
        }
        Report("v1", "a picture's cameras the same whoever's arms are in it; the body's own left with the look written, and with no arm of the mod's turned as once the look is "
                     "let go",
               other == 0 && otherScene == 0 && !camera::ViewTurn{}.sceneArms && !viewturn::BodyPick{}.byRows,
               "%d of %d turns otherwise; %d of %d scenes' with their own arms", other, turns, otherScene, scenes);
    }
    {
        struct Sum {
            int scenes = 0, pictures = 0, mixed = 0, off = 0, lateOn = 0, from[4] = {};
            float apart = 0.0f;
        } now[2], alone[2];  // (by the builds ahead of the picture drawn)
        for (int i = 0; i < 6000; ++i) {
            ViewsCase c;
            c.behind = i % 4 == 3;
            c.hands = dice.Roll(4) != 0;
            c.guess = dice.Roll(3) - 1;
            c.made = dice.Roll(kUploads);
            c.eyeOut = dice.Roll(2) != 0;
            c.look = dice.Roll(5) != 0;
            c.turning = dice.Roll(2) ? some(-1.5f, 1.5f) : 0.0f;
            c.head[0] = some(-70, 70), c.head[1] = (dice.Roll(2) ? 1.0f : -1.0f) * some(8, 40), c.head[2] = some(-10, 10);
            c.scene[0] = some(-180, 180), c.scene[1] = some(-5, 5), c.scene[2] = dice.Roll(4) ? some(-3, 3) : 0.0f;  // (no roll: a scene from the player's own view)
            for (bool word : {true, false}) {
                c.word = word;
                const ViewsTold t = SceneViews(c);
                Sum& s = (word ? now : alone)[c.behind];
                ++s.scenes;
                s.pictures += t.pictures, s.mixed += t.mixed, s.off += t.off;
                s.apart = std::max(s.apart, t.apart);
                s.lateOn = std::max(s.lateOn, t.on < 0 ? 99 : t.on - t.from);
                ++s.from[std::min(std::max(t.from, 0), 3)];
            }
        }
        Report("v2", "every picture of a scene's start with each eye's views all turned with the head or none; the scene's own arms on the scene from the first picture without an "
                     "arm of the mod's",
               now[0].mixed == 0 && now[0].off == 0 && now[0].lateOn == 0 && now[0].from[1] > 0 && now[0].from[2] > 0 && now[0].from[0] + now[0].from[3] == 0,
               "%d scenes' starts (%d with no arm of the mod's from its camera's 2nd picture, %d from its 3rd), %d such pictures: %d with one eye's views turned and not, %d off "
               "the scene; the arms handed over alone: %d with one eye's views up to %.0f degrees apart, %d off the scene",
               now[0].scenes, now[0].from[1], now[0].from[2], now[0].pictures, now[0].mixed, now[0].off, alone[0].mixed, alone[0].apart, alone[0].off);
        Report("v2o", "... without it there's a picture of a depth pass beside its colour's in every scene to mend", alone[0].mixed >= alone[0].scenes && alone[0].off > 0,
               "%d pictures in %d scenes' starts", alone[0].mixed, alone[0].scenes);
        Report("v3", "... with the view builds one ahead of the picture drawn (a slower PC), one made anywhere in a picture: never a mix, on the scene a picture later at most",
               now[1].mixed == 0 && now[1].lateOn <= 1 && alone[1].mixed > 0,
               "%d scenes' starts, %d pictures: %d with one eye's views turned and not (%d without it), %d off the scene, on it %d later at most", now[1].scenes,
               now[1].pictures, now[1].mixed, alone[1].mixed, now[1].off, now[1].lateOn);
    }
}

// ---- The recorded arms ----
bool SlurpBinary(const std::string& path, std::vector<char>& out, size_t most) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    out.resize(most);
    f.read(out.data(), static_cast<std::streamsize>(most));
    out.resize(static_cast<size_t>(f.gcount()));
    return !out.empty();
}
bool SlurpFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::stringstream s;
    s << f.rdbuf();
    out.clear();
    for (char c : s.str())
        if (c != '\r')
            out += c;
    return true;
}
// The folder above this program's (the project's or the worktree's own, its build folder beside its sources).
std::string Above() {
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return {};
    std::string dir(self, n);
    size_t at = dir.find_last_of("\\/");
    if (at == std::string::npos)
        return {};
    dir.resize(at);
    at = dir.find_last_of("\\/");
    return at == std::string::npos ? std::string() : dir.substr(0, at + 1);
}
bool SlurpSource(const char* relative, std::string& out) {
    const std::string above = Above();
    return (!above.empty() && SlurpFile(above + relative, out)) || SlurpFile(relative, out);
}

// The recording (weapon.txt "allrec": each draw's header of eight numbers, index count, picture, eye, start, ..., bones, then its palette): the first
// picture with every one of Dima's draws and the gun's the arms at rest on the gun, the reload's as the hands that leave it. Its eye is 2.446 m over the
// origin (the first bones against the railing's, the traces of 2026-12-16).
bool Recorded(const std::string& path, Poses& out) {
    std::vector<char> data;
    if (!SlurpBinary(path, data, 64u * 1024u * 1024u))
        return false;
    const float eye[3] = {0.7f, 2.446f, 0.4f};
    const Mat toEye = Shift(-eye[0], -eye[1], -eye[2]);
    std::map<int, std::pair<Body, unsigned>> pictures;  // by the picture: its bones, and which draws were in it
    size_t at = 0;
    while (at + 32 <= data.size()) {
        int32_t h[8];
        std::memcpy(h, data.data() + at, sizeof(h));
        at += 32;
        if (h[7] < 0 || h[7] > 64 || at + static_cast<size_t>(h[7]) * 48 > data.size())
            break;
        const auto* palette = reinterpret_cast<const float*>(data.data() + at);
        at += static_cast<size_t>(h[7]) * 48;
        auto& [body, have] = pictures[h[1]];
        if (const int d = dimaarms::DrawOf(static_cast<uint32_t>(h[0]), static_cast<uint32_t>(h[3]), 0); d >= 0 && h[7] >= dimaarms::kDraws[d].boneCount) {
            for (int k = 0; k < dimaarms::kDraws[d].boneCount; ++k)
                if (!dimaarms::Empty(dimaarms::kDraws[d], k)) {
                    Mat m;
                    std::memcpy(m.m, palette + k * 12, sizeof(m.m));
                    body.bone[dimaarms::kDraws[d].bones[k]] = toEye * m;
                }
            have |= 1u << d;
        } else if (static_cast<unsigned>(h[0]) == asvalrows::kDepth && static_cast<unsigned>(h[3]) == asvalrows::kDepth && h[7] > asvalrows::kFrameBone) {
            Mat m;
            std::memcpy(m.m, palette, sizeof(m.m));  // (its first bone: what it's told by)
            body.gun = toEye * m;
            have |= 1u << 16;
        }
    }
    constexpr unsigned kAll = 0x1007Fu;
    std::vector<const Body*> whole;
    for (const auto& [picture, one] : pictures)
        if (one.second == kAll)
            whole.push_back(&one.first);
    if (whole.size() < 400)
        return false;
    for (size_t i = 0; i < 8; ++i)
        out.play.push_back(*whole[10 + i]);
    // The picture whose left palm is farthest from where it rested: the reload at its widest; the 64 up to it, then the 8 at it.
    size_t widest = 64;
    float most = 0.0f;
    for (size_t i = 64; i + 8 < whole.size(); ++i) {
        const Mat rest = whole[10]->bone[50], now = whole[i]->bone[50];
        const float apart = std::sqrt((now.m[3] - rest.m[3]) * (now.m[3] - rest.m[3]) + (now.m[7] - rest.m[7]) * (now.m[7] - rest.m[7]) +
                                      (now.m[11] - rest.m[11]) * (now.m[11] - rest.m[11]));
        if (apart > most)
            most = apart, widest = i;
    }
    for (size_t i = widest - 63; i <= widest; ++i)
        out.leave.push_back(*whole[i]);
    for (size_t i = widest; i < widest + 8; ++i)
        out.scene.push_back(*whole[i]);
    out.Learn();
    return true;
}
void FromRecording(const std::string& given) {
    Poses poses;
    const std::string above = Above();
    const std::string places[] = {given, above + "build\\survey\\ASVal_partial.bin", above + "..\\..\\..\\build\\survey\\ASVal_partial.bin"};
    bool found = false;
    for (const std::string& p : places)
        if (!p.empty() && !found) {
            poses = Poses{};
            found = Recorded(p, poses);
        }
    if (!found) {
        Skip("s16", "the scenes with the arms as the game drew them", "no build\\survey\\ASVal_partial.bin here");
        return;
    }
    Tears(poses, "s16", "the recorded arms");
    Heights(poses, "s17", "the recorded arms, the eye anywhere: the old way torn in the two bands, the new one nowhere", true, 10);
}

// ---- The wiring, read from the sources ----
bool Has(const std::string& text, const char* what) {
    return text.find(what) != std::string::npos;
}
int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}
bool Before(const std::string& text, const char* a, const char* b) {
    const size_t x = text.find(a), y = text.find(b);
    return x != std::string::npos && y != std::string::npos && x < y;
}
std::string BodyOf(const std::string& code, const char* head) {
    const size_t at = code.find(head);
    if (at == std::string::npos)
        return {};
    const size_t end = code.find("\n}\n", at);
    return end == std::string::npos ? std::string() : code.substr(at, end - at);
}
void Wiring() {
    std::string skin, runtime, header;
    if (!SlurpSource("src\\skin.cpp", skin) || !SlurpSource("src\\xr_runtime.cpp", runtime) || !SlurpSource("src\\skin.h", header)) {
        Skip("w1", "the wiring", "the sources not found beside the build folder nor in the working folder");
        return;
    }
    {
        const std::string own = BodyOf(skin, "bool PlayersOwn(const std::vector<uint8_t>& bones) {");
        const bool old = Has(own, "    return (std::fabs(first[3]) < kFirstPersonReach && std::fabs(first[7]) < kFirstPersonReach &&\n"
                                  "            std::fabs(first[11]) < kFirstPersonReach) ||\n"
                                  "           (g_sceneStart.load(std::memory_order_relaxed) && OwnByTheEye(first)) || OwnByTheSeat(first);") &&
                         Has(skin, "constexpr float kFirstPersonReach = 5.0f;") && Has(skin, "constexpr uint32_t kGoneFrames = 30;");
        const bool off = Has(skin, "std::atomic<bool> g_sceneStart{scenestart::kOnByDefault};") &&
                         Has(BodyOf(skin, "bool SceneHasArms() {"), "return g_sceneStart.load(std::memory_order_relaxed) &&") &&
                         Has(BodyOf(skin, "bool SceneComing() {"), "return g_sceneStart.load(std::memory_order_relaxed) &&") &&
                         Has(BodyOf(skin, "void NoteSceneGun("), "if (g_sceneStart.load(std::memory_order_relaxed) &&") &&
                         Has(BodyOf(skin, "bool ScenePart() {"), "if (!g_sceneStart.load(std::memory_order_relaxed) ||") &&
                         Has(BodyOf(skin, "bool ScenePart() {"), "        return true;\n");
        const bool eye = Has(skin, "        if (g_sceneStart.load(std::memory_order_relaxed) || g_sceneFilm.load(std::memory_order_relaxed) > 0)\n"
                                   "            NoteSceneEye(eyeArms);") &&
                         Count(skin, "NoteSceneEye(") == 2;
        const std::string told = BodyOf(skin, "void NoteScriptedRun(int run) {");
        const bool step = Has(told, "    if (!on && !film && !s_filmIn) {\n        s_film = scenestart::Film{};\n        return;") &&
                          Has(told, "    if (!on)\n        return;") &&
                          Before(told, "    if (!on)\n        return;", "scenestart::Step(s_state, picture)") &&
                          Has(told, "g_sceneArmsFor.store(s_state.arms ? next + 1u : 0u, std::memory_order_relaxed);") && Count(skin, "g_sceneArmsFor.store(") == 2;
        const std::string byEye = BodyOf(skin, "bool OwnByTheEye(const float* first) {");
        const bool asked = Has(byEye, "    if (!SceneEyeOut() || SceneHasArms())\n        return false;") && Has(byEye, "scenestart::ByEye(g_sceneEyes, first,");
        Report("w1", "skin.cpp: the origin's test word for word, the eye's asked only of what it refuses with the word on; every other question answered as before and "
                     "nothing noted with it off",
               old && off && eye && step && asked, "the old test %d, each behind the word %d, the eye's note %d, the picture's step %d, the eye's test %d", old, off, eye,
               step, asked);
    }
    {
        const std::string gun = BodyOf(skin, "bool DrawGun(int which,"), launcher = BodyOf(skin, "bool DrawLauncher(int which,"),
                          held = BodyOf(skin, "bool DrawHeldPart(int which,"), arms = BodyOf(skin, "bool DrawArms(int which,"),
                          rig = BodyOf(skin, "bool PlaceOnRig(const skin::HandTargets& t, const ArmDraw& draw, float* bones, ULONGLONG now, bool learn, const float* "
                                             "forearmsDraw, RigPlaced* placedOut) {"),
                          chain = BodyOf(skin, "void DrawIndexed(int which,");
        const bool guns = Before(gun, "!PlayersOwn(u.bytes))\n        return false;\n    NoteSceneGun(u.bytes);\n    if (SceneHasArms())\n        return false;",
                                 "g_rifleDrawn = GetTickCount64();") &&
                          Before(launcher, "    if (rootsTogether)\n        NoteSceneGun(u.bytes);\n    if (SceneHasArms())\n        return false;",
                                 "g_launcherAt = now;") &&
                          Before(held, "        NoteSceneGun(u.bytes);\n    } else if (!DrawnLately(g_heldAt, g_heldFrame)",
                                 "    } else if (!ScenePart()) {\n        return false;");
        bool bare = true;
        for (const char* head : {"bool DrawBareArms(int which,", "bool DrawBarePistol(int which,", "bool HideBareBody() {", "bool HideBareDepth(UINT count,", "bool DrawBareSleeves(int which,"})
            bare = bare && Has(BodyOf(skin, head), "    if (SceneHasArms())\n        return false;");
        // (A picture's first draws of him, his depth-only copies, before any arm of the picture is moved: left out by whether they're the mod's to move.)
        bare = bare && Has(BodyOf(skin, "void DrawIndexed(int which,"), "            if (HideBareBody() || HideBareDepth(count, start, base) || FlatAfterScene(ctx, key, dimaDraw))\n                return;") &&
               Has(BodyOf(skin, "bool HideBareDepth(UINT count,"), "GetTickCount64() - g_rifleDrawn.load() >= 1000") && Has(BodyOf(skin, "bool DrawBareArms(int which,"), "GetTickCount64() - g_rifleDrawn.load() < 1000)");
        const bool learned = Before(arms, "        if (t_noLearn) {", "        } else if (SceneComing() && g_holdSettled && draw.roles[0] != 'G') {") &&
                             Before(arms, "        } else if (SceneComing() && g_holdSettled && draw.roles[0] != 'G') {",
                                    "            LearnArms(draw, bones, gunInverse, false);") &&
                             Before(rig, "if (!learn || (SceneComing() && RigHoldKnown())) {", "LearnRig(draw, bones, inverse);") &&
                             Has(BodyOf(skin, "bool RigHoldKnown() {"), "    return g_rigFrozen || g_rigSettle.settled;") && Count(skin, "SceneComing()") == 3;
        const bool one = Before(chain, "        const bool sceneArms = SceneHasArms();\n        if (sceneArms)\n            NoteSceneHeldGun(ctx, count, start);",
                                "        size_t pass = WeaponPass(key);") &&
                         Before(chain, "        } else if (g_handsActive.load(std::memory_order_relaxed) && !sceneArms) {",
                                "            NoteKnifeDrawn(ctx, kd);") &&
                         Count(chain, "SceneHasArms()") == 1;
        Report("w2", "skin.cpp: the gun's own draws noted before they're let go and let go before their stamps, the bare arms, the pistol, the body and the sleeves, the "
                     "chain of the hands' draws all at once, nothing learned with a scene on its way and the hold known, the gun's parts asked",
               guns && bare && learned && one, "the guns %d, the bare arms %d, what's learned %d, the chain %d", guns, bare, learned, one);
    }
    {
        const size_t noFile = skin.find("if (!GetFileAttributesExW(path, GetFileExInfoStandard, &info)) {"), read = skin.find("if (CompareFileTime(&info.ftLastWriteTime");
        const std::string gone = noFile != std::string::npos && read != std::string::npos && read > noFile ? skin.substr(noFile, read - noFile) : std::string();
        const bool word = Has(skin, "weaponwords::WordAt(line, \"scenestart\")") &&
                          Has(skin, "            int on = 1, pictures = 0, every = 1, after = 0;\n"
                                    "            sscanf_s(st + 10, \"%d %d %d %d\", &on, &pictures, &every, &after);\n"
                                    "            SetSceneStart(on != 0);\n            FilmSceneStart(pictures, every, after);") &&
                          Has(skin, "    if (!sawSceneStart) {\n        SetSceneStart(scenestart::kOnByDefault || sceneendsrun::Default(sceneends::kSceneStart));\n        FilmSceneStart(0, 1, 0);\n    }") &&
                          Has(gone, "SetSceneStart(scenestart::kOnByDefault || sceneendsrun::Default(sceneends::kSceneStart));") && Has(gone, "FilmSceneStart(0, 1, 0);") &&
                          weaponwords::WordAt("scenestart 1 16 2", "scenestart") && !weaponwords::WordAt("scenesnap 0", "scenestart") &&
                          !std::strstr("scenestart 1", "scenesnap");
        const std::string told = BodyOf(skin, "void NoteScriptedRun(int run) {");
        const bool film = Has(BodyOf(skin, "void FilmSceneStart(int pictures, int every, int after) {"),
                              "    if (!pictures)\n        return;\n    depth3d::BurstArm(pictures, every);") &&
                          Before(told, "    if (scenestart::FilmBegins(s_film, film, picture)) {", "    if (s_filmIn > 0 && --s_filmIn == 0)\n        depth3d::BurstStart();") &&
                          Before(told, "        depth3d::BurstStart();", "    if (!on)\n        return;");
        Report("w3", "skin.cpp: \"scenestart\" read as a word of its own, its default with no line and with no file; its pictures armed as it's read, taken from the next scene's "
                     "start, whichever way it's drawn",
               word && film, "the word %d, its pictures %d", word, film);
    }
    {
        const bool told = Count(runtime, "skin::NoteScriptedRun(") == 1 &&
                          Before(runtime, "s_scriptedRun = scripted > 0 ? s_scriptedRun + 1 : 0;\n        skin::NoteScriptedRun(s_scriptedRun);",
                                 "        s_cutsceneRun = none || scripted > 0 ? s_cutsceneRun + 1 : 0;") &&
                          Before(runtime, "        hands::Update(head);", "skin::NoteScriptedRun(s_scriptedRun);") &&
                          Before(runtime, "skin::NoteScriptedRun(s_scriptedRun);", "depth3d::SaveIfAsked(g_device, back, L\"eye_both.bmp\");") &&
                          Has(header, "void NoteScriptedRun(int run);");
        Report("w4", "xr_runtime.cpp: the scripted camera's pictures counted and told once a picture, after the hands are handed over, before the picture's own copies",
               told, "%d", told);
    }
    {
        std::string cameras, turns, build;
        if (!SlurpSource("src\\camera.cpp", cameras) || !SlurpSource("src\\camera.h", build) || !SlurpSource("src\\viewturn.h", turns)) {
            Skip("w5", "the scene's arms' views", "src\\camera.cpp not found");
            return;
        }
        const std::string lock = BodyOf(skin, "void LockBody(uint8_t* data, UINT size) {"), frame = BodyOf(skin, "void BeginBodyFrame(BodyLatch& l) {"),
                          view = BodyOf(skin, "void NoteFirstPersonView(const float* m, UINT size, UINT offset) {");
        const std::string next = BodyOf(skin, "bool SceneArmsNext() {"), step = BodyOf(skin, "void NoteScriptedRun(int run) {");
        const bool told = Before(runtime, "skin::NoteScriptedRun(s_scriptedRun);", "            turn.sceneArms = !seatView.on && skin::SceneArmsNext();") &&
                          Before(runtime, "            turn.sceneArms = !seatView.on && skin::SceneArmsNext();", "            camera::SetViewTurn(&turn);") &&
                          Count(runtime, "sceneArms") == 1 && Has(next, "    return g_sceneStart.load(std::memory_order_relaxed) &&") &&
                          Before(step, "scenestart::Step(s_state, picture)", "g_sceneViewsFor.store(s_state.arms || (run > 0 && !picture.hands) ? next + 1u : 0u,");
        const bool turned = Has(build, "    bool sceneArms = false;") && Has(build, "bool BodyLeft() const { return haveLook && !sceneArms; }") &&
                            Has(cameras, "NoteBodyTurn(scripted && !view.turn.BodyLeft(), before, transform, bodyBefore, body);") &&
                            Has(turns, "const bool withBody = body && scripted && !turn.BodyLeft();") && Count(cameras, "sceneArms") == 0;
        const bool all = Has(frame, "    l.pick.byRows = g_sceneStart.load(std::memory_order_relaxed);") && Count(skin, ".byRows") == 1 &&
                         Has(lock, "!camera::BodyTurnWanted() || SceneViewsLeft())\n        return;") &&
                         Has(view, "        if (g_sceneStart.load(std::memory_order_relaxed) && !camera::BodyTurnWanted() && scenestart::WhereIs(eyeArms) != scenestart::Where::kNone)\n"
                                   "            g_sceneViewsLeft.store(") &&
                         Has(BodyOf(skin, "bool SceneViewsLeft() {"), "    return g_sceneStart.load(std::memory_order_relaxed) &&") &&
                         Has(turns, "    if (pick.byRows && v.picked < 0)\n        v.picked = OwnBuild(v, builds, count);") && Has(turns, "    bool byRows = false;") &&
                         Before(BodyOf(skin, "void HandleUpload(const PendingMap& p) {"), "LockBody(data, p.size);", "RescaleProjections(data, p.size, kSmall);");
        Report("w5", "the next picture's cameras told when no arm of the mod's is in it, the look written or not, never in a gun's seat; a picture's views turned all or none, "
                     "each by the build it was made in; each asked with the word on alone",
               told && turned && all, "told %d, turned %d, all or none %d", told, turned, all);
    }
    {
        // Every first bone by every eye NoteEye takes, and by the origin: in the cube kept whole (skin.cpp's kWholeWithin, made of the same two numbers).
        const float within = scenestart::kFarthest + scenestart::kReach;
        long taken = 0, outside = 0;
        for (float ex = -32.0f; ex <= 32.0f; ex += 2.0f)
            for (float ey = -32.0f; ey <= 32.0f; ey += 2.0f)
                for (float ez = -32.0f; ez <= 32.0f; ez += 2.0f) {
                    scenestart::Eyes eyes;
                    const float eye[3] = {ex, ey, ez};
                    scenestart::NoteEye(eyes, eye, 7);
                    for (int k = 0; k < 27; ++k) {
                        float bone[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
                        const int step[3] = {k % 3 - 1, k / 3 % 3 - 1, k / 9 - 1};
                        for (int i = 0; i < 3; ++i)
                            bone[i * 4 + 3] = eye[i] + static_cast<float>(step[i]) * 4.999f;
                        if (!scenestart::ByEye(eyes, bone, 7) && !scenestart::ByOrigin(bone))
                            continue;
                        ++taken;
                        outside += !(std::fabs(bone[3]) < within && std::fabs(bone[7]) < within && std::fabs(bone[11]) < within);
                    }
                }
        const std::string may = BodyOf(skin, "bool MayBeOwn(const uint8_t* bones) {"), upload = BodyOf(skin, "void HandleUpload(const PendingMap& p) {");
        const bool cube = Has(skin, "constexpr float kWholeWithin = scenestart::kFarthest + kFirstPersonReach;") &&
                          Has(may, "return std::fabs(first[3]) < kWholeWithin && std::fabs(first[7]) < kWholeWithin && std::fabs(first[11]) < kWholeWithin;") &&
                          Has(upload, "bool whole = ((g_handsActive.load(std::memory_order_relaxed) || roofrun::AtGun()) && (MayBeOwn(data) || effects::ReadsBlocks())) ||") &&
                          Has(upload, "t_upload.bytes.assign(data, data + (whole ? p.size : kGunPrefix));");
        // A line that asks whether the copy is whole asks whose it is, there or on the next line; but: the moved glove and gun of "handshift" (everyone's whole then),
        // his gun's depth pass in play's first pictures after a scene (by its key within the cube: FlatAfterScene), his own collars in a scene and a scene's held gun (the arms' space's draws, within the cube), and the pilot's arms in the jet's back seat (everyone's
        // whole there; told by her mesh's own draws, never by where her bones are: in flight they aren't by the eye), and a scene's injector (a thing of the world's, told by its mesh,
        // everyone's whole while it's about: StabDraw).
        int asked = 0, bare = 0, named = 0;
        std::string stray;
        std::istringstream lines(skin);
        std::string line, next;
        std::getline(lines, line);
        for (; std::getline(lines, next); line = next) {
            if (line.find("bytes.size()") == std::string::npos || line.find("kGloveUploadSize") == std::string::npos)
                continue;
            ++asked;
            if ((line + next).find("PlayersOwn(") != std::string::npos)
                continue;
            ++bare;
            const bool known = line.find("if (!u.resource || u.bytes.size() != kGloveUploadSize) {  // or only the gun's first bones") != std::string::npos ||
                               line.find("(FpBatchKind(key) && t_upload.resource && t_upload.bytes.size() == kGloveUploadSize && MayBeOwn(") != std::string::npos ||
                               line.find("const int slot = u.resource && u.bytes.size() == kGloveUploadSize ? BoundSlot(ctx, u.resource) : -1;") != std::string::npos ||
                               line.find("if (injector ? !t_upload.resource || t_upload.bytes.size() != kGloveUploadSize : !list.his || !list.bones)") != std::string::npos ||  // ("scenestab": a scene's injector, told by its own mesh)
                               (line.find("if (!u.resource || u.bytes.size() != kGloveUploadSize ||") != std::string::npos &&
                                next.find("std::none_of(std::begin(kHeldKinds), std::end(kHeldKinds)") != std::string::npos) ||
                               (line.find("const bool whole = u.resource && u.bytes.size() == kGloveUploadSize;") != std::string::npos &&
                                next.find("if (whole)") != std::string::npos);
            named += known;
            if (!known && stray.empty())
                stray = line.substr(0, 120);
        }
        Report("w6", "a bone upload kept whole wherever either test of whose it is could take it, others' only their first bones; every use of a whole one asks whose it is",
               cube && taken > 100000 && outside == 0 && asked > 20 && bare == 6 && named == 6,
               "the cube %.0f m, %ld first bones taken by a test, %ld of them outside it; %d places ask for a whole one, %d of them not whose (%d named here)%s%s; source %d", within,
               taken, outside, asked, bare, named, stray.empty() ? "" : ": ", stray.c_str(), cube);
    }
    {
        // weapon.txt "hoverout" (scenestart.h's Tail): off with no line and with no file; its eye noted on its own (scenestart's eyes, and whose a draw is by them,
        // as they were with that word off); the picture's word latched first thing once a picture, whatever "scenestart" says; a draw left out only where it
        // would go as the game sent it, after every way of the mod's and before Dima's body's own question, a gun the mod hosts after it as ever.
        const size_t noFile = skin.find("if (!GetFileAttributesExW(path, GetFileExInfoStandard, &info)) {"), read = skin.find("if (CompareFileTime(&info.ftLastWriteTime");
        const std::string gone = noFile != std::string::npos && read != std::string::npos && read > noFile ? skin.substr(noFile, read - noFile) : std::string();
        const bool word = Has(skin, "std::atomic<bool> g_hoverOut{scenestart::kHoverOutByDefault};") && Has(skin, "weaponwords::WordAt(line, \"hoverout\")") &&
                          Has(skin, "            sscanf_s(ho + 8, \"%d\", &on);\n            SetHoverOut(on != 0);") &&
                          Has(skin, "    if (!sawHoverOut)\n        SetHoverOut(scenestart::kHoverOutByDefault || !sceneendsrun::On());") &&
                          Has(gone, "SetHoverOut(scenestart::kHoverOutByDefault || !sceneendsrun::On());") &&
                          weaponwords::WordAt("hoverout 0", "hoverout") && !weaponwords::WordAt("hoverout 0", "scenestart") && !std::strstr("hoverout 0", "scenesnap");
        const std::string view = BodyOf(skin, "void NoteFirstPersonView(const float* m, UINT size, UINT offset) {"), told = BodyOf(skin, "void NoteScriptedRun(int run) {"),
                          step = BodyOf(skin, "static void StepHoverOut(int run) {"), left = BodyOf(skin, "bool HoverOutDraw(const DrawKey& key, int dimaDraw) {"),
                          chain = BodyOf(skin, "void DrawIndexed(int which,");
        const bool eye = Has(view, "        if (g_hoverOut.load(std::memory_order_relaxed))\n            NoteHoverEye(eyeArms);") && Count(skin, "NoteHoverEye(") == 2 &&
                         Has(step, "p.eyeOut = scenestart::OutNow(g_hoverEyes);") && !Has(step, "g_sceneEyes") && Count(skin, "scenestart::NoteEye(g_hoverEyes,") == 1;
        const bool latched = Before(told, "    StepHoverOut(run);", "    if (!on && !film && !s_filmIn) {") && Count(skin, "StepHoverOut(") == 2 &&
                             Has(step, "p.hands = SceneHandsDue();") && Has(step, "p.quickTime = input::QteAnyLive();") && Has(step, "scenestart::TailStep(s_tail, p);") &&
                             Has(step, "const bool on = g_hoverOut.load(std::memory_order_relaxed) && g_handsActive.load(std::memory_order_relaxed);") &&
                             Has(step, "g_hoverOutFor.store(s_tail.out ? next + 1u : 0u, std::memory_order_relaxed);") && Count(skin, "g_hoverOutFor.store(") == 1;
        const bool drawn = Before(chain, "else if (DrawHeldPart(which, ctx, count, start, base))", "        if (HoverOutDraw(key, dimaDraw)) {") &&
                           Before(chain, "if (overlay::Draw(ctx, count,", "        if (HoverOutDraw(key, dimaDraw)) {") &&
                           Before(chain, "        if (HoverOutDraw(key, dimaDraw)) {\n            HostLying(which, ctx);  // (a gun the mod hosts after this pass's draw, as below)\n"
                                         "            return;\n        }\n", "        const DimaOut bodyOut = ") &&
                           Count(skin, "HoverOutDraw(") == 2 &&
                           Has(left, "g_hoverOutFor.load(std::memory_order_relaxed) != g_frameSerial.load(std::memory_order_relaxed) + 1u") &&
                           Has(left, "if (dimaDraw < 0 && std::none_of(std::begin(kArmDraws), std::end(kArmDraws), [&](const ArmDraw& d) { return d.key == key; }))") &&
                           Before(left, "std::none_of(std::begin(kArmDraws)",
                                  "    if (!t_upload.resource || t_upload.bytes.size() != kGloveUploadSize || !PlayersOwn(t_upload.bytes))\n        return false;\n"
                                  "    g_hoverOutLeft.fetch_add(1, std::memory_order_relaxed);");
        Report("w7", "skin.cpp: \"hoverout\" read as a word of its own, off with no line and with no file; its eye noted on its own; the picture's word latched once a picture "
                     "whatever \"scenestart\" says; only the player's arms and body that would go as the game sent them left out, after every way of the mod's",
               word && eye && latched && drawn, "the word %d, its eye %d, latched %d, the draws %d", word, eye, latched, drawn);
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::string recording;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "word0") == 0)
            g_word = false;
        else
            recording = argv[i];
    const Poses made = Made();
    Rules(made);
    Tears(made, "s3", "the made arms");
    Sweeps(made);
    FirstRaise(made);
    AsBefore(made);
    Steps();
    Tails();
    Views();
    FromRecording(recording);
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
