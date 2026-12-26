#pragma once
// Dima's own body left out of a scripted picture while he lies on it and the camera looks into it from behind (Comrades' ending: dimaarms.h's arms1p_rus_mesh),
// weapon.txt "dimabody".
//
// What was wrong (2026-12-16 in the game, build\survey\ending_1216). Thrown down by the platform's blast, from 07:14:34.4 to the fade-out: cords, a little box,
// a strap, pouches and a pale panel with seams hang before both eyes. Drawn again without the game from his real mesh, the matrices recorded in those seconds
// and the eyes measured on the pictures themselves (docs/research/dima-arms.md 10), each is found: the pouches, the cords, the box and the strap are his
// chest's gear (6759 indices from 0, all of it on the spine's bone, 6), the pale panel is his left sleeve's open end (3882 from 27372: dimasleeve.h), the boot
// at the left edge his legs' draw (6039 from 21333).
// The gear is a shell: his front alone, open at the back. He lies on it, his chest facing the ground (52 to 70 degrees below level), and the game's camera stands
// at his neck 14 to 25 cm BEHIND the shell's middle, over it: it looks into it. Back faces aren't drawn, so the shell itself is gone, and what stands out of it
// with a face of its own hangs in the air; the trousers are open at the waist, and are looked into from above. The flat game's picture ends above most of it, the
// headset's goes on to 50 degrees down.
//
// What is done with "dimabody 1": in a scripted picture where he lies on his chest and the game's own camera stands behind it, at his neck (Out), his gear's and
// his legs' draws are left out, and their triangles out of the body's depth pass, so nothing is left dark in the air (KeptOf). His gloves, fingers and sleeves stay
// as the game has them, the sleeves' ends closed (dimasleeve.h, "dimasleeve" on or not): the arms alone, as the mod shows him in play. Not a matrix is changed.
// It goes by the GAME's camera, not the player's head: leaning or turning never brings the body back or takes it. One word for a whole picture, its depth and its
// colour, both eyes (Step).
// And his arms go with it where no hand of his is before that camera, as in the whole of that ending (StepArms): then nothing of him is drawn.
// The raised arm just after the flash has his chest facing ahead and the camera before it; the throw turns him face down under the camera: all as it was till the
// camera stands 4 cm behind his chest's middle. That is at 14:34.3, once, and with the head level nothing of his body is in either eye's picture then: the front
// of his chest has just left it at the bottom, and the pieces aren't in yet (they come a hundredth of a second later, and stay till the fade-out).
//
// Never in play (no scripted camera), and never in a fist fight's run (Step's fight: input::QteFightLive, its prompt up or one within the last 6 s). The platform's
// fight is the one other scene of Comrades' known to have him down on the ground face down: played with the word on in the game before that was in
// (2026-12-16, build\survey\ending_body_1216), it left his body out there for 40 of 1,045 pictures, from 5 ms after the fight's E (his chest 67 degrees below
// level, the camera 5 cm behind its middle). Nothing of his gear or legs is in the film of it with the head level, nor in the one before it without the word; but
// that scene looks right as the game has it, so it stays the game's. In the ending no fight's prompt has been up for 30 s.
// Of the others there are films, but no recording of his bones: in the car's ride his own knees are in view, in Vladimir's death his own boot (he's on his back),
// and by the lift he leans back; there his chest faces ahead or up, and they stay. With the word on, the log says each scene's own numbers (skin.cpp LogDimaBody).
//
// Off by default ("dimabody 0", or no line): every draw as it was. Pure: no game, no Windows.

#include <cmath>
#include <cstdint>

#include "dimaarms.h"

namespace dimabody {

inline constexpr int kDefault = 1;  // weapon.txt "dimabody" with no line: left out where he lies on it (on since 2026-12-22; filmed on 2026-12-16, on in the owner's own play of the 17th)

// ---- What's drawn with his body left out ----
// dimaarms::DrawOf's numbers.
constexpr int kGear = 0, kLegs = 3, kDepth = 5;
static_assert(dimaarms::kDraws[kGear].start == 0 && dimaarms::kDraws[kLegs].start == 21333 && dimaarms::kDraws[kDepth].start == 31254);
// Runs of a draw's indices, counted from its first.
struct Run {
    uint32_t first, count;
};
struct Runs {
    Run run[3];
    int count;
    constexpr const Run* begin() const { return run; }
    constexpr const Run* end() const { return run + count; }
};
// What stays of one of his draws: nothing of the gear and the legs; of the body's depth pass the gloves', the fingers' and the sleeves' triangles, 3,132 of its
// 7,398 (each of them is one of the colour draws' by its three places, none of two: dimabodytest b1); the others whole.
constexpr Runs KeptOf(int draw) {
    if (draw == kGear || draw == kLegs)
        return {{}, 0};
    if (draw == kDepth)
        return {{{0, 453}, {1212, 8163}, {18132, 780}}, 3};
    return {{{0, dimaarms::kDraws[draw].count}}, 1};
}

// ---- Where the game's camera stands to his chest ----
// The spine's bone: the gear hangs on it alone. Its entry in a draw's palette (the gear's, the legs' and the body's depth pass's have it), -1 none.
constexpr int kSpine = 6;
constexpr int SpineEntry(int draw) {
    return draw >= 0 && draw < dimaarms::kDrawCount ? dimaarms::IndexIn(dimaarms::kDraws[draw].bones, dimaarms::kDraws[draw].boneCount, kSpine) : -1;
}

struct Place {
    float at[3] = {};   // the camera in the spine's own axes, where the mesh is made (m): x to his left, y up his back, z out of his chest, 0 the shell's middle
    float down = 0.0f;  // how much of the way out of his chest is down: 1 flat on his chest, 0 upright, -1 flat on his back
};
// spine: that bone's matrix in a palette (3x4 rows, from the mesh as it's made to the arms' space, whose y is the world's up). camera: in the same space.
// False: no bone only turned and moved (one folded on a point), or no number.
inline bool PlaceOf(const float* spine, const double* camera, Place& p) {
    for (int c = 0; c < 3; ++c) {
        const float n = spine[c] * spine[c] + spine[4 + c] * spine[4 + c] + spine[8 + c] * spine[8 + c];
        if (!(std::fabs(n - 1.0f) < 0.02f))  // (no number too)
            return false;
    }
    double d[3];
    for (int r = 0; r < 3; ++r)
        if (d[r] = camera[r] - spine[r * 4 + 3]; !std::isfinite(d[r]))
            return false;
    for (int c = 0; c < 3; ++c)
        p.at[c] = static_cast<float>(spine[c] * d[0] + spine[4 + c] * d[1] + spine[8 + c] * d[2]);
    p.down = -spine[6];
    return true;
}

// At his neck: the camera this near it (in the ending 15 to 26 cm).
constexpr float kNeck[3] = {0.0f, 1.65f, 0.0f};
constexpr float kNear = 0.45f, kNearStill = 0.60f;
// Behind his chest: left out from 4 cm behind the shell's middle, till 2 cm before it. Round his neck next to nothing is met of the shell's inside from 2 cm before
// its middle, about as much as of its outside from 4 cm behind it, more from 8 cm on (dimabodytest b3). In the ending the camera passes 4 cm while the body is
// out of both eyes' pictures (b9); at 8 cm two pictures would show the pieces first.
constexpr float kBehind = -0.04f, kBehindStill = 0.02f;
// On his chest: it faces 45 degrees or more below level (in the ending 52 to 70; in play 25 above it), till 30. On his back, sitting or leaning back never.
constexpr float kLying = 0.7071f, kLyingStill = 0.5f;

inline float FromNeck(const Place& p) {
    const float d[3] = {p.at[0] - kNeck[0], p.at[1] - kNeck[1], p.at[2] - kNeck[2]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}
// was: his body was left out of the picture before.
inline bool Out(bool was, const Place& p) {
    return was ? p.at[2] < kBehindStill && p.down > kLyingStill && FromNeck(p) < kNearStill
               : p.at[2] < kBehind && p.down > kLying && FromNeck(p) < kNear;
}

// ---- His arms, with his body left out ----
// What's left of him then is his arms, and in the ending no hand of his is before the camera any more: from the picture his body goes from till the black the left
// palm is 72 to 124 degrees from where the game's camera looks, the right one 116 or more (ending_own_allrec.bin; the headset's picture ends 50 degrees off). What was
// in it (2026-12-16 in the game, build\survey\ending_body_1216) was his left sleeve alone, its closed shoulder end at the picture's edge, 53 to 81 degrees off: a piece
// of cloth that's nobody's. So with his body left out and neither palm near the camera's way nothing of him is drawn at all, his depth passes neither; a hand before
// the camera brings both arms back. By the GAME's camera again: turning the head neither takes them nor brings them.
// The palms' middles where the mesh is made (m: x to his left, y up, z ahead) and the bone of the body's depth pass, the first of his draws, that carries each: the
// left's its own; the right's own two (122, 123) aren't in that draw, the index finger's root is, and has it within 4 mm in all 939 pictures till the black.
constexpr float kPalm[2][3] = {{0.508f, 1.127f, 0.161f}, {-0.506f, 1.128f, 0.161f}};
constexpr int kPalmBone[2] = {50, 125};
constexpr int PalmEntry(int draw, int hand) {
    return draw >= 0 && draw < dimaarms::kDrawCount ? dimaarms::IndexIn(dimaarms::kDraws[draw].bones, dimaarms::kDraws[draw].boneCount, kPalmBone[hand]) : -1;
}
// As cosines of the way to the nearer palm against the camera's: gone with both more than 70 degrees off it, back with one within 62.
constexpr float kHandGone = 0.342f, kHandBack = 0.469f;
// The nearer palm's. palms: those two bones' matrices (PlaceOf's kind), back: the way the camera doesn't look, one long, all in the arms' space. False: not known.
inline bool NearerPalm(const float* const* palms, const double* camera, const float* back, float& ahead) {
    if (!(std::fabs(back[0] * back[0] + back[1] * back[1] + back[2] * back[2] - 1.0f) < 0.02f))
        return false;
    float nearer = -1.0f;
    for (int h = 0; h < 2; ++h) {
        const float* m = palms[h];
        if (!m)
            return false;
        for (int c = 0; c < 3; ++c)
            if (!(std::fabs(m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c] - 1.0f) < 0.02f))
                return false;
        double far2 = 0.0, along = 0.0;
        for (int r = 0; r < 3; ++r) {
            const double d = static_cast<double>(m[r * 4]) * kPalm[h][0] + m[r * 4 + 1] * kPalm[h][1] + m[r * 4 + 2] * kPalm[h][2] + m[r * 4 + 3] - camera[r];
            far2 += d * d, along -= d * back[r];
        }
        if (!std::isfinite(far2))
            return false;
        nearer = std::fmax(nearer, far2 > 1e-6 ? static_cast<float>(along / std::sqrt(far2)) : 1.0f);
    }
    ahead = nearer;
    return true;
}

// ---- One word a picture ----
struct Watch {
    uint32_t frame = 0;  // the picture the word was last given for (the game's frames, from 1), 0 none yet
    uint32_t known = 0;  // the last one whose camera and spine were known, 0 none yet
    bool out = false;
    Place place;         // ... there
    // The scene so far, for the log: its pictures, those his body was left out of, how often that changed, and over those known the camera before his chest (m) and
    // how much his chest faced down, the least and the most.
    uint32_t pictures = 0, left = 0, changes = 0;
    uint32_t fight = 0;  // ... and those a fist fight's run kept it in, where it would have been left out
    float least = 1e9f, most = -1e9f, downLeast = 1e9f, downMost = -1e9f;
    // His arms' word, likewise (StepArms): given for, known in, left out; the nearer palm's cosine there and the most it came to with his body out, for the log.
    uint32_t armsFrame = 0, armsKnown = 0, armsLeft = 0, armsChanges = 0;
    bool arms = false;
    float hand = -1.0f, handMost = -1.0f;
};
constexpr uint32_t kHold = 3;  // the pictures the word stands for with the camera or the spine not known; then his body is drawn again

// The word for this draw's picture: given at his first draw of it (the body's depth pass, which has the spine) and the same for all the others, whatever comes
// between them. scripted: a scripted camera's picture. fight: a fist fight's run, where he stays as the game draws him. spine, camera: PlaceOf's, null where not
// known. changed: the word is another than the picture before's.
inline bool Step(Watch& w, uint32_t frame, bool scripted, bool fight, const float* spine, const double* camera, bool& changed) {
    changed = false;
    if (w.frame == frame)
        return w.out;
    w.frame = frame;
    const bool was = w.out;
    if (!scripted) {
        w.out = false;
    } else {
        const bool held = was && frame - w.known <= kHold;
        Place p;
        if (spine && camera && PlaceOf(spine, camera, p)) {
            const bool out = Out(held, p);
            w.out = out && !fight;
            w.fight += out && fight;
            w.known = frame;
            w.place = p;
            w.least = std::fmin(w.least, p.at[2]), w.most = std::fmax(w.most, p.at[2]);
            w.downLeast = std::fmin(w.downLeast, p.down), w.downMost = std::fmax(w.downMost, p.down);
        } else {
            w.out = held && !fight;
        }
        ++w.pictures;
        w.left += w.out;
    }
    changed = w.out != was;
    w.changes += changed;
    return w.out;
}
// His arms' word for this draw's picture, asked straight after Step and given at the same draw: true, nothing of him is drawn. Only ever with his body left out; held
// as its word is where the palms or the camera aren't known. palms, back: NearerPalm's, null where not known (palms: the two pointers, either may be null).
inline bool StepArms(Watch& w, uint32_t frame, const float* const* palms, const double* camera, const float* back, bool& changed) {
    changed = false;
    if (w.armsFrame == frame)
        return w.arms;
    w.armsFrame = frame;
    const bool was = w.arms, held = was && frame - w.armsKnown <= kHold;
    w.arms = false;
    if (w.out) {
        float ahead = 0.0f;
        if (palms && camera && back && NearerPalm(palms, camera, back, ahead)) {
            w.arms = ahead < (held ? kHandBack : kHandGone);
            w.armsKnown = frame;
            w.hand = ahead;
            w.handMost = std::fmax(w.handMost, ahead);
        } else {
            w.arms = held;
        }
        w.armsLeft += w.arms;
    }
    changed = w.arms != was;
    w.armsChanges += changed;
    return w.arms;
}

}  // namespace dimabody
