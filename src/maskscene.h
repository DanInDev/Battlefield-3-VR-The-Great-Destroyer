#pragma once
// The gas mask going on and coming off in a scripted scene (Comrades as Dima), weapon.txt "maskscene 0/1" (0 the default and with no line).
//
// What was seen (the owner, 2026-12-17; the films of 2026-12-16): putting it on, hardly any of it shows; taking it off, it comes off over one eye.
//
// Why. The game moves the mask straight before its OWN scripted camera, and that camera looks down and leans as he lifts it: 25 to 29 degrees down, 6 to
// 9 degrees rolled as it goes on. The headset's picture leaves the camera's pitch and roll out (viewturn.h MakeLevel: a horizon that tilts by itself is
// sickness), and all of the scene stands level round the player. Right for everything at arm's length; the mask, 10 cm from the eye, is then as far off the
// face as the camera was tilted: measured on the film, its ring 1.7 cm to the right and 5 cm low, 9.6 cm away, so low in the view and over one eye. And what
// comes within 6 cm of the eye, the mask's near edge, the fingers and the sleeve, is cut open there.
//
// What's drawn. The mask is a thing of the level's, no part of the arms: animations/characters/sp/sp_paris/gas_mask/gas_mask_model_mesh, skinned to a skeleton of
// its own (its straps swing), and for the ride parisrail/gasmask_mesh, the same mask rigid; one LOD each (kMasks: their draws, read from the game's files). Such a thing
// is drawn with the main view, as the jammer is; the arms that carry it are the player's, drawn with views of their own (viewturn.h's body lock).
//
// So, with the word at 1, while the mask is drawn near the face in a scripted picture:
//   The arms' views (Bring) and the main view of the mask's own draws (MoveView), and nothing else, are brought from the level picture's place to the game's own
//   camera's: the mask is where the game puts it, straight before the face, wherever the head looks, the game's own arms carrying it, at the game's own
//   distance. By how near it is to the game's eye (Step; the rigid one, whose place isn't in its bones, by the nearer palm): from kEnter in, wholly, till it's
//   past kLeave, and never for less than kHold: he waits for the prompt with it at 49 to 56 cm, and with one edge for both ways it went to and fro there eleven times in
//   two seconds (the game, 2026-12-21). Eased over kIn, and over kOut back; there at once only as the mask is first drawn at the face (it comes off: the
//   game takes its overlay away and draws the mesh there in one picture, a cut of its own).
//   The mask's depth pass is drawn by a view-projection alone (80 bytes): that one goes with it too (MoveWhole), else its shape stays behind in the depth. Its
//   shadow's passes stay: the shadow is cast where the game has the mask.
//   "maskscene 1 17 -5" moves it 17 mm more to the left of where it was and 5 up (the eye that many mm to the right and up), should a film show it off the middle.
//   The mask that goes ON, the rigid one, stands kFurther further out in front with the arms that carry it ("maskscene 1 <right> <up> <out>", mm): at the game's own
//   distance something of it, a strap or its canister, went by so near the right eye that it covered that eye alone for two filmed pictures just before the mask
//   stood straight (the game, 2026-12-21; the game has one camera, a hand's breadth from it, not two eyes 3 cm to each side). The one that comes off needs none.
//   And the arms and the mask are drawn without the near plane's cut (the state's depth clip off, as the held gun is; the world's near plane stays).
// The world's own picture isn't touched, nor the arms anywhere else.
// Whose mask: Vladimir takes his off in the same scene, 2.5 m away, the player's palm 37 cm from his own eye then: with every draw of the mesh taken for the player's
//   the arms were brought and Vladimir's mask was carried off his head (the game, 2026-12-22). One whose own bone is kReach or farther from the eye is another's:
//   nothing is noted of it and nothing of it moved. And so is a nearer one that hasn't been in the player's face in this scene (kAtFace): in the lift's fight the attacker's own mask
//   hung over his head for 1.3 s, changing from picture to picture and other in each eye (filmed 2026-12-22, builds 46 and 52). But no farther than kWorldMost: whether the player's own
//   gives its true place hasn't been seen, and one read from some other space's numbers would come out hundreds of metres off: then the palm decides, as it did before. (The one that
//   goes on is the rigid mesh, with no bone to ask: only the player has that.)
// The first picture coming off: the game draws the mesh with its middle in the face, before the arms are brought (they follow what the picture before had): over one
//   eye alone (filmed). That picture, and any with its middle within kTooNear of the eye, is left without it (LeaveOut).
// The scene over: all of it forgotten, by the picture's own count too (kIdle), so the next scene doesn't begin half way there.
//
// Not the mod's to change: the game draws the mask's mesh for about 0.4 s going on, takes it away some 10 cm from the eye and puts the overlay up in the next.
//
// Header only and pure: tools/scenefixtest.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace maskscene {

constexpr bool kOnByDefault = true;  // (seen in the game on 2026-12-22: the mask whole before both eyes, the hands on it; "maskscene 0" as before)

// The mask's draws (index count, first index; its base vertex is whatever the game gives it), and the entry of the draw's palette its body rides on (-1: rigid).
struct Mask {
    uint32_t count, start;
    int entry;
    const char* what;
};
inline constexpr Mask kMasks[] = {
    {1422, 0, 0, "its glass"},
    {12018, 1422, 3, "the mask"},
    {12018, 13440, 3, "its depth pass"},
    {14688, 0, -1, "the ride's mask"},
    {1908, 14688, -1, "its glass"},
    {14688, 16596, -1, "its depth pass"},
};
constexpr int kMaskDraws = static_cast<int>(sizeof(kMasks) / sizeof(kMasks[0]));
// Which of them say by themselves that a mask is there: its body, and the depth pass of the one that comes off. Its glass (1422 from 0, 1908 from 14688) and the depth pass of the
// one that goes on (14688 from 16596) are other things' too: each was drawn alone in scenes with no mask about and swung the arms with the head all the same (the game, 2026-12-22:
// Comrades' metro fight for two thirds of it, its two dying scenes on the parking deck). With the mask there its body is drawn in the same picture, every picture.
inline bool SaysMask(const Mask& m) { return &m == &kMasks[1] || &m == &kMasks[2] || &m == &kMasks[3]; }
inline const Mask* MaskOf(uint32_t count, uint32_t start) {
    for (const Mask& m : kMasks)
        if (m.count == count && m.start == start)
            return &m;
    return nullptr;
}
inline bool IsMask(uint32_t count, uint32_t start) { return MaskOf(count, start) != nullptr; }
// Its middle where the mesh is made (m: x to the wearer's left, y up, z ahead; from -0.105 -0.052 -0.108 to 0.139 0.232 0.191, the filter on the left).
constexpr float kMiddle[3] = {0.0f, 0.10f, 0.04f};

constexpr float kEnter = 0.45f, kLeave = 0.62f;  // metres from the game's eye to the mask's middle, or to the nearer palm
constexpr float kNear = 0.25f;                   // at the face
constexpr float kPicture = 1.0f / 72.0f;         // seconds
constexpr float kHold = 22 * kPicture;           // seconds brought at the least (0.3)
constexpr float kIn = 15 * kPicture, kOut = 15 * kPicture;  // ... from none to whole, and back (0.2): by the clock, so as quick on a PC that draws 30 a second
constexpr float kLongest = 0.05f;                // ... one picture counts for at the most
constexpr int kGone = 3;                      // the mask not drawn for this many pictures: gone
constexpr float kReach = 1.5f;                // a palm farther than this from the eye isn't his, nor a mask
constexpr float kOthers = 10.0f;              // another man's is nearer than this
// Farther than this isn't a place of the level's at all (another space's numbers): the palm's word then. Between the two it is somewhere, and nobody's here: in Comrades' dying scenes on the
// deck masks 75, 85 and 92 m off had the rule begin three times by the palm alone, the arms after the game's camera for up to a second (2026-12-22, build 50), and one 30 m off in the
// corridor before the lift, his palms near his eye with the gun in them.
constexpr float kWorldMost = 200.0f;
// The player's own comes off his face: the game first draws it there (some 0.1 m from its eye). Everybody else's is on a head, and no head comes this near: the lift's attacker's (it is his
// in that fight, the level's own data: corridorsluice's SP_Paris_Gas_Mask_Fight_gasmask) 0.32 m at the nearest, in both films alike.
constexpr float kAtFace = 0.30f;
// And the only place where it does: Comrades' street doors (heat_barricadefight; the level's own data takes the player's mask off nowhere else), 60 m from the lift. Anywhere else a mask with
// bones is somebody else's, whatever one draw's numbers say: in the lift's fight the attacker's read 0.32 m and more in the world, but one draw 0.25 m in the arms' space, and the rule
// began after all, his straps in the air over his head for single pictures (build 54, 2026-12-22 11:59:18). The one that goes on has no bones and is asked nothing of this.
inline constexpr float kComesOff[][3] = {{-234.0f, 5.6f, 7.0f}};
constexpr float kComesOffReach = 20.0f;
inline bool ComesOff(const float* eye) {
    for (const auto& at : kComesOff) {
        const float x = eye[0] - at[0], y = eye[1] - at[1], z = eye[2] - at[2];
        if (x * x + y * y + z * z < kComesOffReach * kComesOffReach)
            return true;
    }
    return false;
}
constexpr float kTooNear = 0.10f;             // its middle nearer than this: in the face, not before it
constexpr float kFurther = 0.06f;             // the one that goes on: so much further out in front than the game has it
constexpr uint32_t kIdle = 30;                // no step for so many pictures: another scene

// How much of the way to the game's own camera, by how far along the 0.2 s it is: no jerk at either end.
inline float Eased(float along) { return along <= 0.0f ? 0.0f : along >= 1.0f ? 1.0f : along * along * (3.0f - 2.0f * along); }

// How far a point of a mesh (where it's made, on its bone's matrix, 3x4) is from the game's own eye, in the space of both.
inline float Away(const float* bone, const float* middle, const double* eye) {
    double away = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double d = static_cast<double>(bone[4 * i]) * middle[0] + static_cast<double>(bone[4 * i + 1]) * middle[1] + static_cast<double>(bone[4 * i + 2]) * middle[2] +
                         bone[4 * i + 3] - eye[i];
        away += d * d;
    }
    return static_cast<float>(std::sqrt(away));
}

struct State {
    bool any = false;           // the mask drawn in this scene so far
    bool atFace = false;        // one of its draws has read nearer than kAtFace in this scene: the player's own comes off
    uint32_t first = 0;         // the picture it was first drawn in, since it was last gone
    uint32_t seen = 0;          // the picture it was last drawn in
    bool place = false;         // how far it is known
    uint32_t placed = 0;        // ... from this picture
    bool own = false;           // ... by the mask's own bone (else by the nearer palm)
    float away = 0.0f;
    uint32_t stepped = 0;       // the picture last stepped
    bool started = false;       // ... any
    bool rigid = false;         // the mask last drawn is the one that goes on
    bool brought = false;       // at the face, or on its way there
    float held = 0.0f;          // ... for so many seconds
    float along = 0.0f;         // how far along the way (0 to 1)
    float weight = 0.0f;        // ... eased: now
    float nearest = 1e9f;       // for the log
    uint32_t pictures = 0;      // ... with some of it
    // ... and each of the mask's own draws (kMasks): brought along by its main view, by its view-projection alone, left with another view (a shadow's), left with
    // no view known; and those whose own place was known.
    struct Tally {
        uint32_t main = 0, whole = 0, other = 0, none = 0, placed = 0, out = 0;
    } draws[kMaskDraws];
};

// The mask drawn in this picture (the caller's lock).
inline void Seen(State& s, uint32_t picture) {
    if (!s.any || picture - s.seen > static_cast<uint32_t>(kGone))
        s.first = picture;
    s.any = true;
    s.seen = picture;
}
// How far a palm is in this picture: the nearest of the picture's, where the mask's own place isn't known.
inline void Palm(State& s, float away, uint32_t picture) {
    if (!(away < kReach) || (s.own && picture - s.placed <= 1u))
        return;
    s.away = s.place && !s.own && s.placed == picture ? std::fmin(s.away, away) : away;
    s.place = true;
    s.own = false;
    s.placed = picture;
}
// A mask so far from the eye by its own bone: the player's own?
inline bool His(const State& s, float away) { return away < kReach && (s.atFace || away <= kAtFace); }
// How far the mask itself is. False: not taken, not the player's.
inline bool Own(State& s, float away, uint32_t picture) {
    if (!His(s, away))
        return false;
    s.away = away;
    s.place = s.own = s.atFace = true;
    s.placed = picture;
    return true;
}

// A draw of the mask that shows it in the face instead of before it: left out. Only where its own bone says so in this very picture.
inline bool LeaveOut(const State& s, uint32_t picture) {
    if (!s.own || s.placed != picture)
        return false;
    return s.away < kTooNear || (s.away <= kNear && !(s.weight > 0.0f) && picture - s.first <= 1u);
}

enum class Change { kNone, kStarted, kOver };

// A new picture, before its views: the weight it's drawn with, from the mask as the picture before it had it. scripted: the picture is a scripted
// camera's (not: all of it at once, play's arms are the mod's). seconds: since the last one.
inline Change Step(State& s, uint32_t picture, bool scripted, float seconds = kPicture) {
    if (s.started && s.stepped == picture)
        return Change::kNone;
    if (s.started && picture - s.stepped > kIdle)
        s = State{};
    const float passed = !s.started ? kPicture : seconds > 0.0f ? std::fmin(seconds, kLongest) : 0.0f;
    const bool was = s.along > 0.0f;
    if (!scripted)
        s = State{};
    s.stepped = picture;
    s.started = true;
    if (!scripted)
        return was ? Change::kOver : Change::kNone;
    const bool here = s.any && picture - s.seen <= static_cast<uint32_t>(kGone) && s.place && picture - s.placed <= static_cast<uint32_t>(kGone);
    if (here)
        s.nearest = std::fmin(s.nearest, s.away);
    if (!s.brought && here && s.away <= kEnter) {
        s.brought = true;
        s.held = 0.0f;
        if (s.away <= kNear && picture - s.first <= 2u)  // (the game's own cut: never a slide of the mask over one eye)
            s.along = 1.0f;
    } else if (s.brought && (s.held += passed) > kHold - 1e-4f && !(here && s.away < kLeave)) {
        s.brought = false;
    }
    s.along = s.brought ? std::fmin(1.0f, s.along + passed / kIn) : std::fmax(0.0f, s.along - passed / kOut);
    if (s.along < 1e-4f)
        s.along = 0.0f;
    s.weight = Eased(s.along);
    if (!(s.along > 0.0f))
        return was ? Change::kOver : Change::kNone;
    ++s.pictures;
    return was ? Change::kNone : Change::kStarted;
}

// A turn (camera::BodyTurn::turn: three rows, a rotation in the camera's own frame) brought the part w of the way back to none, about its own axis. Left as it is
// if it's no rotation.
inline void Ease(float* turn, float w) {
    if (!(w > 0.0f))
        return;
    if (w >= 1.0f) {
        for (int i = 0; i < 9; ++i)
            turn[i] = i % 4 == 0 ? 1.0f : 0.0f;
        return;
    }
    // Its quaternion, and that one's part.
    const float* m = turn;
    float q[4];  // x y z w
    const float trace = m[0] + m[4] + m[8];
    if (!std::isfinite(trace))
        return;
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q[3] = 0.25f * s, q[0] = (m[7] - m[5]) / s, q[1] = (m[2] - m[6]) / s, q[2] = (m[3] - m[1]) / s;
    } else {
        const int i = m[0] > m[4] && m[0] > m[8] ? 0 : m[4] > m[8] ? 1 : 2, j = (i + 1) % 3, k = (i + 2) % 3;
        const float s = std::sqrt(std::fmax(0.0f, 1.0f + m[4 * i] - m[4 * j] - m[4 * k])) * 2.0f;
        if (!(s > 1e-3f))
            return;
        q[i] = 0.25f * s;
        q[3] = (m[3 * k + j] - m[3 * j + k]) / s;
        q[j] = (m[3 * j + i] + m[3 * i + j]) / s;
        q[k] = (m[3 * k + i] + m[3 * i + k]) / s;
    }
    if (q[3] < 0.0f)
        for (float& v : q)
            v = -v;
    const float across = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
    if (!(across > 1e-6f))
        return;  // (none already)
    const float half = std::atan2(across, q[3]) * (1.0f - w);
    const float k = std::sin(half) / across, c = std::cos(half);
    const float x = q[0] * k, y = q[1] * k, z = q[2] * k;
    const float out[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * c),     2 * (x * z + y * c),     2 * (x * y + z * c),    1 - 2 * (x * x + z * z),
                          2 * (y * z - x * c),     2 * (x * z - y * c), 2 * (y * z + x * c), 1 - 2 * (x * x + y * y)};
    std::copy(out, out + 9, turn);
}

// A view build's turn and move for the arms' views (camera::BodyTurn's turn, before, move) with that weight: turned and carried by the head by so much less.
// off: the eye that far to the right, up and back of the game's own (metres; three of them). The rows it's told by (before, after) are the caller's to leave.
inline void Bring(float* turn, float* move, const float* before, float weight, const float* off) {
    if (!(weight > 0.0f))
        return;
    Ease(turn, weight);
    for (int i = 0; i < 3; ++i) {
        const float right = turn[0] * before[i] + turn[1] * before[3 + i] + turn[2] * before[6 + i];
        const float up = turn[3] * before[i] + turn[4] * before[3 + i] + turn[5] * before[6 + i];
        const float back = turn[6] * before[i] + turn[7] * before[3 + i] + turn[8] * before[6 + i];
        move[i] = move[i] * (1.0f - weight) + (right * off[0] + up * off[1] + back * off[2]) * weight;
    }
}

// The move of the world, as one eye's picture shows it, that brings the mask to its place with that weight: a point x to R x + t; and the eye's new place.
struct Carry {
    double R[9], t[3], at[3], eye[3];
};
// For the eye at eye (in the world), whose rows are the build's after (within off a number): turn, before, after, move and place are camera::BodyTurn's, the build's as
// the view builder left it. The eye keeps its distance from the middle of the two. False: not that build's main view.
inline bool CarryOf(const float* rows, const double* eye, float alike, const float* turn, const float* before, const float* after, const float* move, const float* place,
                    float weight, const float* off, Carry& c) {
    for (int i = 0; i < 9; ++i)
        if (!(std::fabs(rows[i] - after[i]) < alike))
            return false;
    double along = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double from = eye[i] - (static_cast<double>(place[i]) + move[i]);
        if (!(std::fabs(from) < 0.5))  // (another view with the same rows, somewhere else)
            return false;
        along += from * after[i];
    }
    float eased[9], carried[3];
    std::copy(turn, turn + 9, eased);
    std::copy(move, move + 3, carried);
    Bring(eased, carried, before, weight, off);
    double to[9];
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 3; ++i)
            to[3 * r + i] = static_cast<double>(eased[3 * r]) * before[i] + static_cast<double>(eased[3 * r + 1]) * before[3 + i] + static_cast<double>(eased[3 * r + 2]) * before[6 + i];
    for (int i = 0; i < 3; ++i)
        c.at[i] = static_cast<double>(place[i]) + carried[i] + to[i] * along;
    // A point of the world to where the level view shows it as the new one would: turned by R about the new eye, that eye on the old.
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            c.R[3 * i + j] = after[i] * to[j] + after[3 + i] * to[3 + j] + after[6 + i] * to[6 + j];
    for (int i = 0; i < 3; ++i) {
        c.eye[i] = eye[i];
        c.t[i] = eye[i] - (c.R[3 * i] * c.at[0] + c.R[3 * i + 1] * c.at[1] + c.R[3 * i + 2] * c.at[2]);
    }
    return true;
}
// A matrix's rows after that move (moved: for points of the world; else for points less the eye).
inline void Put(float* m, int rows, bool moved, const Carry& c) {
    for (int r = 0; r < rows; ++r) {
        const double a[3] = {m[4 * r], m[4 * r + 1], m[4 * r + 2]};
        for (int j = 0; j < 3; ++j)
            m[4 * r + j] = static_cast<float>(a[0] * c.R[j] + a[1] * c.R[3 + j] + a[2] * c.R[6 + j]);
        if (moved)
            m[4 * r + 3] = static_cast<float>(m[4 * r + 3] + a[0] * c.t[0] + a[1] * c.t[1] + a[2] * c.t[2]);
    }
}

// The eye per-view constants are drawn from (f, 352 bytes), by their view.
inline void EyeOf(const float* f, double* eye) {
    const float* view = f + 12;
    for (int i = 0; i < 3; ++i)
        eye[i] = -(static_cast<double>(view[i]) * view[3] + static_cast<double>(view[4 + i]) * view[7] + static_cast<double>(view[8 + i]) * view[11]);
}

// The main view of one of the mask's own draws brought along the same way. f: its per-view constants (352 bytes, viewturn.h's places: the view at +48, the
// view-projection at +176, the one for points less the eye at +240, the eye at +320), an eye's, in the world, as they went to the graphics card. The same rigid move of
// the world goes into each of the three, so whatever the projection has (the eye's half of the picture, the near plane) stays as it is. False, nothing changed: not
// that build's main view.
inline bool MoveView(float* f, const float* turn, const float* before, const float* after, const float* move, const float* place, float weight, const float* off) {
    float* view = f + 12;
    float* eyeAt = f + 80;
    float side = 0.0f;  // (the view's z row points back as after's does, or ahead)
    for (int i = 0; i < 3; ++i)
        side += view[8 + i] * after[6 + i];
    const float s = side < 0.0f ? -1.0f : 1.0f;
    float rows[9];
    double eye[3];
    for (int i = 0; i < 3; ++i)
        rows[i] = view[i], rows[3 + i] = view[4 + i], rows[6 + i] = s * view[8 + i];
    EyeOf(f, eye);
    Carry c;
    if (!CarryOf(rows, eye, 2e-4f, turn, before, after, move, place, weight, off, c))  // (viewturn::kRowsAlike)
        return false;
    Put(view, 3, true, c);
    Put(f + 44, 4, true, c);
    Put(f + 60, 4, false, c);
    for (int i = 0; i < 3; ++i)
        eyeAt[i] = static_cast<float>(eyeAt[i] + (c.at[i] - c.eye[i]));
    return true;
}
// A view-projection alone (its depth pass's), the same way: vp its four rows, rows and eye as read from it (viewturn::ReadViewProjection), its eye better known
// from the same eye's own view where that's at hand, so both passes are moved by the same numbers.
inline bool MoveWhole(float* vp, const float* rows, const double* eye, const float* turn, const float* before, const float* after, const float* move, const float* place,
                      float weight, const float* off) {
    Carry c;
    if (!CarryOf(rows, eye, 1e-3f, turn, before, after, move, place, weight, off, c))
        return false;
    Put(vp, 4, true, c);
    return true;
}

}  // namespace maskscene
