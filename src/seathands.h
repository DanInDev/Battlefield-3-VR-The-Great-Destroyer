#pragma once
// The player's own two hands and arms on a first-person arm mesh of the game's that isn't the Marines' (a seat's: the jet's pilot, a tank's gunner): what
// every bone of such a draw's palette is, and the palette that puts it on hands solved from the tracked controllers. Pure and header only
// (tools/pilotarmstest.cpp runs it); no game calls, no Windows.
//
// Every first-person arm mesh of the game numbers one skeleton alike (docs/research/dima-arms.md section 3: a section's palette is a list of its bones),
// and a palette entry is the move from the bind space to where that bone's vertices are drawn. So a bone's number alone says how it is drawn, whichever
// mesh and draw it is in: a bone of a hand by that hand's glove and finger, a bone of a forearm or upper arm by the arm solved from the hand (armik.h), the
// body's folded away between the shoulders. PartOf is that rule: dimaarms.h's sources (which entry of which Marines' row draws the bone) with skin.cpp's
// roles and forearm maps of those rows (kArmDraws, kGlovesForearm, kBareForearm, kForearmLeft, kForearmRight, kSleevesForearm) put into one table.
//
// The hands (Hands) are in the head's space as hands.cpp makes them: x right, y up, z back, metres, from the middle between the eyes. A draw's own
// first-person view then says where that is in the draw's space (ToDraw): the hands are placed by the view the draw is drawn with, whatever that view's
// place and turn, so they are seen at the controllers however the game moves its own arms, its view or the space's origin about.
// A hand whose controller isn't seen is folded away with its arm (never a hand of the game's in its place); neither seen, nothing is drawn.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "dimaarms.h"

namespace seathands {

constexpr int kGloveBones = 23;  // the left glove's bones (handpose::kBones), 0-22; the right's 22 (handpose::kRightBones) are 23-44
constexpr int kRightFirst = 23;
constexpr int kForearmParts = 5;  // the elbow end, twist A, twist B, the upper arm, the collar (skin::HandTargets::forearm)

// The body's bones: the spine 6 and 8, the hips 7, the chest 9, the legs', the neck 80 and the head 81 (the pilot's collar: 1.55 m up, in the middle).
inline constexpr uint8_t kBodyBones[] = {6, 7, 8, 9, 14, 15, 16, 17, 18, 21, 29, 30, 31, 32, 33, 36, 80, 81};

// What a skeleton bone is drawn by.
enum class Kind : uint8_t {
    kBody,    // the body, the legs, a bone not known: folded away
    kHand,    // a bone of a hand: its glove's bone, or a part of the solved forearm it belongs to (part >= 0)
    kSleeve,  // a bone of the upper arm or the collar: the solved arm's part, else folded into the forearm
};
struct Part {
    Kind kind = Kind::kBody;
    int8_t side = -1;    // 0 the left, 1 the right
    int8_t glove = -1;   // kHand: the glove's bone (0-44) while the arm isn't solved, or with no part of it
    int8_t part = -1;    // the solved arm's part (0-4), -1 none
};

// The forearm parts among the gloves' own bones (skin.cpp's kGlovesForearm: the cuffs, the forearms' bones a glove weighs), by the glove's bone.
constexpr int8_t GloveForearm(int g) { return g == 0 ? 2 : g == 4 ? 1 : g == 5 ? 0 : g == 37 ? 2 : g == 44 ? 1 : -1; }

constexpr Part PartOf(int bone) {
    if (const int g = dimaarms::IndexIn(dimaarms::kMarineGloves, 45, bone); g >= 0)
        return {Kind::kHand, static_cast<int8_t>(g < kRightFirst ? 0 : 1), static_cast<int8_t>(g), GloveForearm(g)};
    switch (bone) {
    case 77:  // the left elbow's helper (the bare forearms' entry 3): with the glove's forearm bone
        return {Kind::kHand, 0, 5, 0};
    case 120:  // the right forearm's own bone and its elbow's helper (the bare forearms' entries 10 and 13)
    case 150:
        return {Kind::kHand, 1, 44, 0};
    case 45:
    case 46:
        return {Kind::kSleeve, 0, -1, 3};
    case 44:
        return {Kind::kSleeve, 0, -1, 4};
    case 118:
    case 119:
        return {Kind::kSleeve, 1, -1, 3};
    case 117:
        return {Kind::kSleeve, 1, -1, 4};
    default:  // (the hips, the spine, the chest, the neck, the head, the legs)
        return {};
    }
}

// The player's hands this frame (hands.cpp), in the head's space: 3x4 rows, rotation | translation, each a move from the gloves' bind space.
struct Hands {
    bool seen[2] = {};                       // each hand's controller seen (or a test's hand): else folded away with its arm
    float glove[2][12] = {};                 // each glove's place (hands.cpp's leftPose, rightGlovePose)
    float left[kGloveBones][12] = {};        // the left glove's bones bent (handpose::Pose), by its bone
    float right[45 - kRightFirst][12] = {};  // the right's (handpose::PoseRight), by its bone less 23
    bool arm[2] = {};                        // each arm solved from its hand (armik.h)
    float forearm[2][kForearmParts][12] = {};
    float fold[2][3] = {};                   // inside each solved forearm: where what isn't drawn of it folds
    float chest[3] = {};                     // between the shoulders: where the body folds
    bool haveChest = false;
};

inline bool Finite(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]))
            return false;
    return true;
}

// out = a b: first b, then a (3x4 rows).
inline void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
    std::memcpy(out, r, sizeof(r));
}
inline void At(const float* m, const float* p, float* out) {
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
    std::memcpy(out, r, sizeof(r));
}
// All of a bone's vertices on one point: their triangles have no area.
inline void Collapse(float* bone, const float* point) {
    std::memset(bone, 0, 12 * sizeof(float));
    bone[3] = point[0], bone[7] = point[1], bone[11] = point[2];
}

// The middle of each forearm in the bind pose (skin.cpp's kForearmMiddle): where an arm not solved folds, carried by the glove's forearm bone.
inline constexpr float kForearmMiddle[2][3] = {{0.440f, 1.215f, 0.061f}, {-0.440f, 1.215f, 0.061f}};

// A glove's bone (0-44) where the hand has it.
inline void GloveBone(const Hands& h, int side, int g, float* out) {
    const float* bent = side == 0 ? h.left[g >= 0 && g < kGloveBones ? g : 0] : h.right[g >= kRightFirst && g < 45 ? g - kRightFirst : 37 - kRightFirst];
    Compose(h.glove[side], bent, out);
}

// Where what isn't drawn goes: each side's fold, and the body's (skin.cpp's DrawArms: fold, mid). A hand not seen folds where the body does.
struct Folds {
    float side[2][3] = {};
    float body[3] = {};
};
inline Folds FoldsOf(const Hands& h) {
    Folds f;
    for (int s = 0; s < 2; ++s) {
        if (!h.seen[s])
            continue;
        if (h.arm[s]) {
            std::memcpy(f.side[s], h.fold[s], sizeof(f.side[s]));
        } else {
            float forearm[12];
            GloveBone(h, s, s == 0 ? 5 : 44, forearm);
            At(forearm, kForearmMiddle[s], f.side[s]);
        }
    }
    if (h.haveChest && ((h.seen[0] && h.arm[0]) || (h.seen[1] && h.arm[1])))
        std::memcpy(f.body, h.chest, sizeof(f.body));
    else
        for (int i = 0; i < 3; ++i)
            f.body[i] = h.seen[0] && h.seen[1] ? (f.side[0][i] + f.side[1][i]) / 2 : h.seen[0] ? f.side[0][i] : f.side[1][i];
    for (int s = 0; s < 2; ++s)
        if (!h.seen[s])
            std::memcpy(f.side[s], f.body, sizeof(f.side[s]));
    return f;
}

// Where a mounted gun's draws of his arms fold what isn't drawn of him (his body, a hand not seen), in the draw's space: between the player's own shoulders,
// and with no arm of his solved, kNape: under his eyes and behind them, in the head's space. Never the eye itself: these draws aren't cut at the near plane
// (skin.cpp's NoNearCut), and a corner at the eye then lands anywhere in the picture, its triangles laid black over it (the films of 2026-12-23 07:30: half
// of all pictures at the roof gun, in one eye or both).
inline constexpr float kNape[3] = {0.0f, -0.28f, 0.12f};
inline void BodyFold(const Hands& h, const float* toDraw, float* out) {
    const bool solved = h.haveChest && ((h.seen[0] && h.arm[0]) || (h.seen[1] && h.arm[1])) && Finite(h.chest, 3);
    At(toDraw, solved ? h.chest : kNape, out);
}

// One bone where the hands have it, in the head's space.
inline void Place(const Hands& h, const Folds& f, const Part& p, float* out) {
    if (p.kind == Kind::kBody || p.side < 0) {
        Collapse(out, f.body);
        return;
    }
    const int s = p.side;
    if (!h.seen[s])
        Collapse(out, f.side[s]);
    else if (h.arm[s] && p.part >= 0 && p.part < kForearmParts)
        std::memcpy(out, h.forearm[s][p.part], 12 * sizeof(float));
    else if (p.kind == Kind::kHand)
        GloveBone(h, s, p.glove, out);
    else
        Collapse(out, f.side[s]);
}

// A view a first-person draw is drawn with (viewturn::ReadPerView): its camera's rows (right, up, back) and its eye in the draw's space. eyeAlong: the
// picture's eye from the middle of the head along the view's right (views::EyeOffset: the left's negative; 0 with one picture); off: the hands' own
// correction for the head pose the picture is drawn with (camera::HandsOffDrawn), or null. out: the head's space into the draw's (skin.cpp's ToArms).
// False with a number not finite.
inline bool ToDraw(const float* rows, const double* eye, float eyeAlong, const float* off, float* out) {
    float v[12];
    for (int i = 0; i < 3; ++i) {
        v[i * 4] = rows[i], v[i * 4 + 1] = rows[3 + i], v[i * 4 + 2] = rows[6 + i];
        v[i * 4 + 3] = static_cast<float>(eye[i] - static_cast<double>(rows[i]) * eyeAlong);
    }
    if (off)
        Compose(v, off, v);
    std::memcpy(out, v, sizeof(v));
    return Finite(out, 12);
}

// A draw's palette on the hands: every one of its bones' entries written (bones: the section's skeleton bones in the palette's order), in the draw's space.
// Nothing written, and false, with a hand's numbers not finite or more bones than a block holds.
inline bool Palette(const Hands& h, const float* toDraw, const uint8_t* bones, int count, float* palette) {
    if (count <= 0 || count > dimaarms::kPaletteBones || (!h.seen[0] && !h.seen[1]))
        return false;
    const Folds folds = FoldsOf(h);
    float made[dimaarms::kPaletteBones][12];
    for (int k = 0; k < count; ++k) {
        float bone[12];
        Place(h, folds, PartOf(bones[k]), bone);
        Compose(toDraw, bone, made[k]);
        if (!Finite(made[k], 12))
            return false;
    }
    std::memcpy(palette, made, static_cast<size_t>(count) * sizeof(made[0]));
    return true;
}

// How a draw's bones come out drawn, measured from its palette alone (the per-second line, the tests): each hand's palm (the vertices' middle of its root
// in the bind space: skin.cpp's kRightPalm, the left's its mirror) in the draw's view, from the picture's own eye (x right, y up, z back).
inline constexpr float kPalm[2][3] = {{0.505f, 1.129f, 0.150f}, {-0.505f, 1.129f, 0.150f}};

}  // namespace seathands
