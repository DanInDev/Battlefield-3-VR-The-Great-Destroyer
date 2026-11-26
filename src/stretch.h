#pragma once

// A hand's bones checked for a stretch at every stage that makes them (hands.cpp's Stretch* calls): the fitted tables and holds as they come in (fit),
// each blend onto them (blend), the left's tables flipped onto the right glove (mirror), the arms' solve (solver), the bones as handed to the draw
// (palette). Two things are looked for: a bone's move that isn't a turn at its own scale (scaled past what the gloves' own widening and slimming give, or
// turned inside out), and a finger's joint more than kJointMost off its rigid place, where the bones nearer the palm carry it (the skin between is then
// drawn as a long striped rod). The proof check of 2026-11-25: weapon.txt heldtest 4 on the Mk11 drew the left glove's fingers as rods with no line in
// the log, hands.cpp's NoteBad seeing only numbers that aren't finite, so nothing said which step made them. Measured only: nothing drawn is changed.
// Header only but for handpose.cpp's Pivot and RightToLeft, so tools/stretchtest.cpp runs it as hands.cpp does.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "armik.h"
#include "handpose.h"

namespace stretch {

// The stages, in the order a frame makes a hand.
enum class Stage : uint8_t { kFit = 0, kBlend = 1, kMirror = 2, kSolver = 3, kPalette = 4 };
constexpr int kStages = 5;
inline const char* StageName(Stage s) {
    switch (s) {
    case Stage::kFit: return "fit";
    case Stage::kBlend: return "blend";
    case Stage::kMirror: return "mirror";
    case Stage::kSolver: return "solver";
    case Stage::kPalette: return "palette";
    }
    return "?";
}

// What a check looks at: a whole hand's place (or a hold's: one matrix), or its bones (a table's 23, the right glove's 22, an arm's frames).
enum class Kind : uint8_t { kPlace = 0, kBones = 1 };
constexpr int kKinds = 2;

// How far a 3x4's turn part (rows: rotation | translation) stretches: the least and the most it scales any direction by (its singular values), and
// whether it turns the space inside out (its determinant not above 0: a mirror, or flattened). Not finite: none of this check's (NoteBad's).
struct Spread {
    float least = 1.0f, most = 1.0f;
    bool flipped = false;
    bool finite = true;
};

struct Limits {
    float least, most;
};
// A whole glove's place or a hold's: a turn. Its scale only from the M320's holds re-anchored on the glove's widened palm (1/1.15) and the like.
constexpr Limits kPlace{0.8f, 1.25f};
// A bone's move in the gloves' bind space: the palm widened up to 1.5 (grip.txt leftwidth), the fingers slimmed to 0.88 (handpose's own), the right
// glove's kept to half their width (freehands.txt rightwidth's least).
constexpr Limits kBone{0.45f, 1.75f};
// A solved forearm's frame: a turn with the cuff widened half as much as the palm (1.25 at 1.5).
constexpr Limits kFrame{0.8f, 1.35f};
// A finger's joint further than this off its rigid place (metres): a blend bone by bone between two hands a half turn apart. A blend of two tables bends a
// joint by its bone's length times 1 - cos of half the turn between them: every hand the mod has and their blends stay well under it (tools/stretchtest.cpp
// s3 measures them).
constexpr float kJointMost = 0.05f;

inline double Det3(const float* m) {
    return static_cast<double>(m[0]) * (static_cast<double>(m[5]) * m[10] - static_cast<double>(m[6]) * m[9]) -
           static_cast<double>(m[1]) * (static_cast<double>(m[4]) * m[10] - static_cast<double>(m[6]) * m[8]) +
           static_cast<double>(m[2]) * (static_cast<double>(m[4]) * m[9] - static_cast<double>(m[5]) * m[8]);
}

inline bool Finite3x4(const float* m) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]))
            return false;
    return true;
}

// The exact spread: the square roots of the eigenvalues of MᵀM (the symmetric 3x3's closed form).
inline Spread SpreadOf(const float* m) {
    Spread s;
    if (!Finite3x4(m)) {
        s.finite = false;
        return s;
    }
    double c[3][3];  // the columns
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
            c[j][i] = m[i * 4 + j];
    auto dot = [](const double* a, const double* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    const double a00 = dot(c[0], c[0]), a11 = dot(c[1], c[1]), a22 = dot(c[2], c[2]), a01 = dot(c[0], c[1]), a02 = dot(c[0], c[2]), a12 = dot(c[1], c[2]);
    const double det = Det3(m);
    s.flipped = !(det > 1e-12);
    double high = 0.0, low = 0.0;
    const double p1 = a01 * a01 + a02 * a02 + a12 * a12;
    if (p1 <= 1e-30) {
        high = std::fmax(a00, std::fmax(a11, a22));
        low = std::fmin(a00, std::fmin(a11, a22));
    } else {
        const double q = (a00 + a11 + a22) / 3.0;
        const double p2 = (a00 - q) * (a00 - q) + (a11 - q) * (a11 - q) + (a22 - q) * (a22 - q) + 2.0 * p1;
        const double p = std::sqrt(p2 / 6.0);
        const double b00 = (a00 - q) / p, b11 = (a11 - q) / p, b22 = (a22 - q) / p, b01 = a01 / p, b02 = a02 / p, b12 = a12 / p;
        double r = (b00 * (b11 * b22 - b12 * b12) - b01 * (b01 * b22 - b12 * b02) + b02 * (b01 * b12 - b11 * b02)) / 2.0;
        r = r < -1.0 ? -1.0 : r > 1.0 ? 1.0 : r;
        const double phi = std::acos(r) / 3.0;
        high = q + 2.0 * p * std::cos(phi);
        low = q + 2.0 * p * std::cos(phi + 2.0943951023931957);  // (2 pi / 3)
    }
    s.most = static_cast<float>(std::sqrt(high > 0.0 ? high : 0.0));
    s.least = static_cast<float>(std::sqrt(low > 0.0 ? low : 0.0));
    return s;
}

// Inside the limits by bounds alone (most bones and places, their scale near 1, never need the exact spread). With G = MᵀM, T its trace (the sum of the
// squares of the singular values), F its own squares' sum (their fourth powers') and D the determinant (their product): every square is within the root of
// F - 2T + 3 of 1 (that is the sum of (s^2 - 1)^2); and the least is at least 2D/T, the most at most the root of T - 2 (2D/T)^2. Either says inside.
// (The limits have 1 between them.)
inline bool QuickInside(const float* m, const Limits& l) {
    double c[3][3];
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
            c[j][i] = m[i * 4 + j];
    auto dot = [](const double* a, const double* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    const double g00 = dot(c[0], c[0]), g11 = dot(c[1], c[1]), g22 = dot(c[2], c[2]), g01 = dot(c[0], c[1]), g02 = dot(c[0], c[2]), g12 = dot(c[1], c[2]);
    const double t = g00 + g11 + g22, f = g00 * g00 + g11 * g11 + g22 * g22 + 2.0 * (g01 * g01 + g02 * g02 + g12 * g12);
    const double d = Det3(m);
    if (!(d > 0.0) || !(t > 0.0) || !std::isfinite(t) || !std::isfinite(f))
        return false;
    const double lo = static_cast<double>(l.least) * l.least, hi = static_cast<double>(l.most) * l.most;
    const double r2 = f - 2.0 * t + 3.0;
    if (r2 <= 0.0 || std::sqrt(r2) <= std::fmin(1.0 - lo, hi - 1.0))
        return true;
    const double least = 2.0 * d / t, most2 = t - 2.0 * least * least;
    return least >= l.least && most2 <= hi;
}

// How far past its limits a spread is (above 1: outside; 0 not finite, none of this check's).
inline float Score(const Spread& s, const Limits& l) {
    if (!s.finite)
        return 0.0f;
    if (s.flipped)
        return 99.0f;
    return std::fmax(s.most / l.most, l.least / std::fmax(s.least, 1e-6f));
}

// The left glove's bones as handpose.h has them (its twin tables give the left's from the right's): each bone's finger (0 the thumb ... 4 the little
// finger, -1 the wrist, the palm, the cuff and the forearm's own) and how many joints lie between it and the palm; the bone a joint nearer the palm that
// carries a finger bone's joint (the same finger's; a finger's first bone out its bone in the palm, the thumb's the palm itself, 1), -1 for the palm's
// own (moved as the palm).
constexpr int FingerOf(int bone) {
    return bone >= 0 && bone < handpose::kBones ? handpose::kRightFinger[handpose::kRightOfLeft[bone] - handpose::kRightFirst] : -1;
}
constexpr int DepthOf(int bone) {
    return bone >= 0 && bone < handpose::kBones ? handpose::kRightDepth[handpose::kRightOfLeft[bone] - handpose::kRightFirst] : 0;
}
constexpr int ParentOf(int bone) {
    const int f = FingerOf(bone), d = DepthOf(bone);
    if (f < 0 || d == 0)
        return -1;
    for (int c = 0; c < handpose::kBones; ++c)
        if (FingerOf(c) == f && DepthOf(c) == d - 1)
            return c;
    return 1;
}
static_assert(ParentOf(9) == 8 && ParentOf(19) == 9 && ParentOf(15) == 19, "the index finger's bones out from the palm: 8, 9, 19, 15");
static_assert(ParentOf(18) == 1 && ParentOf(17) == 18 && ParentOf(2) == 17, "the thumb's: the palm, 18, 17, 2");
static_assert(ParentOf(1) == -1 && ParentOf(0) == -1 && ParentOf(8) == -1 && ParentOf(5) == -1, "the palm's own bones carry no joint of their own");

// Each bone's joint, the point it turns about (handpose::Pivot: its finger's joint nearer the palm), made once.
struct PivotTable {
    float at[handpose::kBones][3];
};
inline const PivotTable& Pivots() {
    static const PivotTable table = [] {
        PivotTable p{};
        for (int b = 0; b < handpose::kBones; ++b)
            handpose::Pivot(b, p.at[b]);
        return p;
    }();
    return table;
}

inline void Apply(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}

inline void Compose(const float* a, const float* b, float* out) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        out[i * 4 + 3] += a[i * 4 + 3];
    }
}

inline float Apart(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

// The worst one a check found.
struct Finding {
    bool bad = false;
    bool joint = false;    // a joint off its place (else a stretch)
    int bone = -1;         // the bone (the left glove's 0-22, the right glove's 23-44; -1 the place itself, or an arm's frame)
    int parent = -1;       // a joint's: the bone that carries it
    int frame = -1;        // an arm's: 0-2 the forearm's frames (its elbow end, twist A, twist B), 3 the upper arm
    Spread spread;         // a stretch's
    Limits limits{1, 1};   // ... against these
    float off = 0.0f;      // a joint's (metres): off its rigid place, where the bones nearer the palm carry it (their own offs added along the finger)
    float step = 0.0f;     // ... the most of it at one joint on its way out from the palm: stepBone's, off where stepParent carries it
    int stepBone = -1, stepParent = -1;
    float score = 0.0f;    // how far past its limit (above 1: outside)
};

inline void Worse(Finding& worst, const Finding& f) {
    if (f.bad && f.score > worst.score)
        worst = f;
}

inline Finding StretchOf(const float* m, const Limits& l) {
    Finding f;
    if (!Finite3x4(m) || QuickInside(m, l))
        return f;
    const Spread s = SpreadOf(m);
    const float score = Score(s, l);
    if (score > 1.0f) {
        f.bad = true;
        f.spread = s;
        f.limits = l;
        f.score = score;
    }
    return f;
}

// A whole hand's place, or a hold's: a turn (within l).
inline Finding CheckPlace(const float* place, const Limits& l = kPlace) {
    return StretchOf(place, l);
}

// A table in the left glove's layout (each bone from the gloves' bind space; place: what it's drawn with, composed onto each bone, or null for the bind
// space's own): each bone within l, and each finger's joint within kJointMost of its rigid place. Its rigid place: where the bones nearer the palm carry
// it, the palm's own as drawn, each bone out from it at its parent's joint as the parent's turn has it; so a finger's joints each a little off, all the
// same way, add up along it (a rod twice the finger's length is drawn by such a finger). The worst found.
inline Finding CheckTable(const float* place, const float (*bones)[12], const Limits& l = kBone) {
    Finding worst;
    float composed[handpose::kBones][12];
    const float (*m)[12] = bones;
    if (place) {
        for (int b = 0; b < handpose::kBones; ++b)
            Compose(place, bones[b], composed[b]);
        m = composed;
    }
    bool finite[handpose::kBones];
    for (int b = 0; b < handpose::kBones; ++b) {
        finite[b] = Finite3x4(m[b]);
        if (!finite[b])
            continue;
        Finding f = StretchOf(m[b], l);
        f.bone = b;
        Worse(worst, f);
    }
    // Out from the palm a joint at a time: each bone's off its rigid place, its own step off its parent's carry added to its parent's off.
    const PivotTable& pivots = Pivots();
    float off[handpose::kBones][3] = {}, stepLength[handpose::kBones] = {};
    bool known[handpose::kBones] = {};
    for (int b = 0; b < handpose::kBones; ++b)
        known[b] = ParentOf(b) < 0 && finite[b];
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    for (int depth = 1; depth <= 3; ++depth)
        for (int b = 0; b < handpose::kBones; ++b) {
            const int p = ParentOf(b);
            if (DepthOf(b) != depth || p < 0 || !finite[b] || !known[p])
                continue;
            float at[3], carried[3];
            Apply(m[b], pivots.at[b], at);
            Apply(m[p], pivots.at[b], carried);
            const float step[3] = {at[0] - carried[0], at[1] - carried[1], at[2] - carried[2]};
            for (int i = 0; i < 3; ++i)
                off[b][i] = off[p][i] + step[i];
            stepLength[b] = Apart(step, zero);
            known[b] = true;
            const float total = Apart(off[b], zero);
            if (!(total > kJointMost))
                continue;
            Finding f;
            f.bad = f.joint = true;
            f.bone = b;
            f.parent = p;
            f.off = total;
            f.score = total / kJointMost;
            for (int c = b; c >= 0 && ParentOf(c) >= 0; c = ParentOf(c))  // (where most of it is, out from the palm)
                if (stepLength[c] > f.step)
                    f.step = stepLength[c], f.stepBone = c, f.stepParent = ParentOf(c);
            Worse(worst, f);
        }
    return worst;
}

// The right glove's table (22 bones, [bone - 23]; place: its own pose, or null), checked in the left's layout (each bone mirrored onto its twin: a mirror
// keeps every length and scale), the bones found given back as the right glove's own (23-44).
inline Finding CheckRight(const float* place, const float (*right)[12], const Limits& l = kBone) {
    float composed[handpose::kRightBones][12], left[handpose::kBones][12];
    const float (*m)[12] = right;
    if (place) {
        for (int r = 0; r < handpose::kRightBones; ++r)
            Compose(place, right[r], composed[r]);
        m = composed;
    }
    handpose::RightToLeft(m, left);
    Finding f = CheckTable(nullptr, left, l);
    if (f.bad) {
        auto right = [](int bone) { return bone >= 0 ? static_cast<int>(handpose::kRightOfLeft[bone]) : -1; };
        f.bone = right(f.bone);
        f.parent = right(f.parent);
        f.stepBone = right(f.stepBone);
        f.stepParent = right(f.stepParent);
    }
    return f;
}

// A solved arm as hands.cpp hands it on (HandTargets::forearm[side]: the elbow end, twist A, twist B, then the upper arm; the collar, its 5th, is drawn in
// on purpose and isn't looked at) against the hand it was solved from (armik::Solve's rigid placement of it): the forearm's frames within kFrame (the cuff
// widened as the glove's), the upper arm a turn (kPlace); each forearm frame carrying the wrist joint to the hand's, the upper arm the elbow joint to the
// elbow end's (armik::Solve's own: the solve never stretches, so a joint off is the frames' handing on).
inline Finding CheckArm(const float (*forearm)[12], const float* hand, bool right) {
    Finding worst;
    const float sx = right ? -1.0f : 1.0f;
    const float wrist[3] = {armik::kWrist[0] * sx, armik::kWrist[1], armik::kWrist[2]}, elbow[3] = {armik::kElbow[0] * sx, armik::kElbow[1], armik::kElbow[2]};
    for (int k = 0; k < 4; ++k) {
        Finding f = StretchOf(forearm[k], k < 3 ? kFrame : kPlace);
        f.frame = k;
        Worse(worst, f);
    }
    float handWrist[3];
    const bool handFinite = hand && Finite3x4(hand);
    if (handFinite)
        Apply(hand, wrist, handWrist);
    for (int k = 0; k < 4; ++k) {
        if (!Finite3x4(forearm[k]) || (k < 3 && !handFinite) || (k == 3 && !Finite3x4(forearm[0])))
            continue;
        float at[3], to[3];
        if (k < 3) {
            Apply(forearm[k], wrist, at);
            std::memcpy(to, handWrist, sizeof(to));
        } else {
            Apply(forearm[3], elbow, at);
            Apply(forearm[0], elbow, to);
        }
        const float off = Apart(at, to);
        if (!(off > kJointMost))
            continue;
        Finding f;
        f.bad = f.joint = true;
        f.frame = k;
        f.off = off;
        f.score = off / kJointMost;
        Worse(worst, f);
    }
    return worst;
}

// ---- A frame's findings and the line (hands.cpp, at the end of each Update) ----
// Each stage's first finding this frame, by hand and kind (a place, the bones), with the step that found it and when in the frame (its order among the
// frame's findings); the line once a second at most, the frames with any since the last line counted into it.
struct Seen {
    bool have = false;
    const char* what = nullptr;
    Finding f;
    int order = 0;
};
struct Frame {
    Seen at[2][kStages][kKinds];
    bool any = false;
    int notes = 0;
};
inline void Note(Frame& fr, int hand, Stage stage, Kind kind, const char* what, const Finding& f) {
    if (!f.bad || hand < 0 || hand > 1)
        return;
    Seen& s = fr.at[hand][static_cast<int>(stage)][static_cast<int>(kind)];
    if (s.have)
        return;  // (the stage's first this frame: what came before it made the rest)
    s.have = true;
    s.what = what;
    s.f = f;
    s.order = ++fr.notes;
    fr.any = true;
}
// The stage that made it: the stage of that hand's first finding this frame, as the frame went (-1 none). (Not the lowest stage: a fit checked after a
// blend, the fingers posed after the place was blended, carries the blend's place along.)
inline int FirstStage(const Frame& fr, int hand) {
    int first = -1, order = 0;
    for (int s = 0; s < kStages; ++s)
        for (int k = 0; k < kKinds; ++k) {
            const Seen& seen = fr.at[hand][s][k];
            if (seen.have && (first < 0 || seen.order < order))
                first = s, order = seen.order;
        }
    return first;
}
struct Say {
    unsigned long long saidAt = 0;
    bool said = false;
    int frames = 0;  // frames with a finding since the last line
};
// At a frame's end: whether to say this frame's findings now (once a second at most); framesSince: the frames with any since the last line, this one in.
inline bool StepSay(Say& s, const Frame& fr, unsigned long long nowMs, int& framesSince) {
    framesSince = 0;
    if (!fr.any)
        return false;
    ++s.frames;
    if (s.said && nowMs >= s.saidAt && nowMs - s.saidAt < 1000)
        return false;
    framesSince = s.frames;
    s.frames = 0;
    s.saidAt = nowMs;
    s.said = true;
    return true;
}

// A bone in words: "bone 9 (the index finger's, 1 joint out)", "bone 1 (the palm)"; the right glove's (23-44) by its twin's words.
inline int BoneWords(int bone, char* out, size_t size) {
    int left = bone;
    if (bone >= handpose::kRightFirst && bone < handpose::kRightFirst + handpose::kRightBones)
        left = handpose::kLeftOfRight[bone - handpose::kRightFirst];
    static const char* const kFinger[5] = {"the thumb", "the index finger", "the middle finger", "the ring finger", "the little finger"};
    const int f = FingerOf(left), d = DepthOf(left);
    if (left < 0 || left >= handpose::kBones)
        return std::snprintf(out, size, "bone %d", bone);
    if (f < 0)
        return std::snprintf(out, size, "bone %d (%s)", bone, left == 1 ? "the palm" : left == 0 ? "the wrist" : left == 4 ? "the cuff" : "the forearm's own");
    if (d == 0)
        return std::snprintf(out, size, "bone %d (%s's, in the palm)", bone, kFinger[f]);
    return std::snprintf(out, size, "bone %d (%s's, %d joint%s out)", bone, kFinger[f], d, d == 1 ? "" : "s");
}

// A finding in words.
inline int FindingWords(const Finding& f, char* out, size_t size) {
    char bone[96], parent[96];
    static const char* const kFrame[4] = {"its forearm's elbow end", "its forearm's twist bone A", "its forearm's twist bone B", "its upper arm"};
    const char* frame = f.frame >= 0 && f.frame < 4 ? kFrame[f.frame] : nullptr;
    if (f.joint) {
        if (frame)
            return std::snprintf(out, size, "%s's %s joint %.1f cm from %s", frame, f.frame < 3 ? "wrist" : "elbow", f.off * 100.0f,
                                 f.frame < 3 ? "the hand's it was solved from" : "the elbow end's");
        BoneWords(f.bone, bone, sizeof(bone));
        BoneWords(f.stepParent, parent, sizeof(parent));
        if (f.stepBone == f.bone || f.stepBone < 0)
            return std::snprintf(out, size, "%s's joint %.1f cm off where the bones nearer the palm carry it (%.1f cm of it at its joint with %s)", bone,
                                 f.off * 100.0f, f.step * 100.0f, parent);
        char at[96];
        BoneWords(f.stepBone, at, sizeof(at));
        return std::snprintf(out, size, "%s's joint %.1f cm off where the bones nearer the palm carry it (%.1f cm of it at %s's joint with %s)", bone,
                             f.off * 100.0f, f.step * 100.0f, at, parent);
    }
    const char* how = f.spread.flipped ? ", turned inside out" : "";
    if (frame)
        return std::snprintf(out, size, "%s scaled %.2f to %.2f%s (%.2f to %.2f allowed)", frame, f.spread.least, f.spread.most, how, f.limits.least,
                             f.limits.most);
    if (f.bone < 0)
        return std::snprintf(out, size, "its place scaled %.2f to %.2f%s, not a turn (%.2f to %.2f allowed)", f.spread.least, f.spread.most, how,
                             f.limits.least, f.limits.most);
    BoneWords(f.bone, bone, sizeof(bone));
    return std::snprintf(out, size, "%s scaled %.2f to %.2f%s (%.2f to %.2f allowed)", bone, f.spread.least, f.spread.most, how, f.limits.least, f.limits.most);
}

// The line: each hand with a finding, the stage that made it, then each stage's first finding (place and bones) with the step that found it, in the
// frame's order.
inline int LineText(const Frame& fr, const char* gun, int framesSince, char* out, size_t size) {
    size_t used = 0;
    auto add = [&](const char* fmt, auto... args) {
        if (used >= size)
            return;
        const int n = std::snprintf(out + used, size - used, fmt, args...);
        if (n > 0)
            used = used + static_cast<size_t>(n) < size ? used + static_cast<size_t>(n) : size - 1;
    };
    add("Hands: a stretched hand (a check only: nothing drawn is changed)");
    for (int hand = 0; hand < 2; ++hand) {
        const int first = FirstStage(fr, hand);
        if (first < 0)
            continue;
        add("; the %s hand, %s in hand: made by the %s stage", hand == 0 ? "left" : "right", gun && gun[0] ? gun : "no gun", StageName(static_cast<Stage>(first)));
        for (int after = 0;;) {  // (the next one in the frame's order)
            int stage = -1, kind = -1, order = 0;
            for (int s = 0; s < kStages; ++s)
                for (int k = 0; k < kKinds; ++k) {
                    const Seen& seen = fr.at[hand][s][k];
                    if (seen.have && seen.order > after && (stage < 0 || seen.order < order))
                        stage = s, kind = k, order = seen.order;
                }
            if (stage < 0)
                break;
            const Seen& seen = fr.at[hand][stage][kind];
            char words[256];
            FindingWords(seen.f, words, sizeof(words));
            add(" | %s, %s: %s", StageName(static_cast<Stage>(stage)), seen.what ? seen.what : "?", words);
            after = order;
        }
    }
    add("; %d frame%s with one since the last line", framesSince, framesSince == 1 ? "" : "s");
    return static_cast<int>(used);
}

}  // namespace stretch
