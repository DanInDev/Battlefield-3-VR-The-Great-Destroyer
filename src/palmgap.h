#pragma once
// A hand on what's DRAWN, not on the shape the game's rays meet (docs/research/palm-slide.md). The game's own shapes for its physics are coarser than what it
// draws: a wall's stands off it by up to a few centimetres, so a palm on the shape hangs before the wall, or the drawn wall stands before the shape and the palm
// is in it. The rays can't tell; the picture's own depth can. Round a hand at a face, on that face beside its fingers and past their tips, each eye's depth is
// read where those places are in its picture (palmgaprun.cpp): how far what's drawn there is off the face, by a plane through them. Both eyes must say the same,
// for a few pictures on end, else nothing is done. Then the hand goes that far further in (never past the real one), or out.
//
// weapon.txt "palmgap 0/1": on without its line, with a hand that slides alone ("palmflat 1", "handslide").

#include <algorithm>
#include <cmath>
#include <cstring>

namespace palmgap {

constexpr bool kOnByDefault = true;
constexpr int kPoints = 36;             // places round one hand
constexpr float kInMost = 0.032f;       // what's drawn is so far behind the shape at the most
constexpr float kOutMost = 0.012f;      // ... before it (less than a hand is thick: the back of a hand is never taken for the wall)
constexpr float kLeast = 0.002f;        // less than this is none
constexpr float kFlat = 0.0025f;        // the places on what's drawn lie so close to one plane
constexpr float kAgree = 0.002f;        // the two eyes', and one picture's and the next's
constexpr float kSlope = 0.12f;         // ... and that plane is so far turned from the face at the most
constexpr int kSteady = 4;              // pictures on end
constexpr float kSpeed = 0.06f;         // m/s: how fast the hand is let further in or put out
constexpr float kBack = 0.30f;          // ... and out of a face it has just come to
constexpr float kWith = 0.25f;          // ... and so much of the hand's own way
constexpr float kAcross = 0.30f;        // the same as long as it's the same face, so far from there (m)

// A face a hand is at: the palm's middle on it (the world), its way out, the fingers' way along it.
struct Look {
    bool want = false;
    double p[3] = {};
    float n[3] = {}, along[3] = {}, across[3] = {};
};
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// The look for a hand whose fingers go along `fingers`. False: they stand on end.
inline bool Make(Look& l, const double* palm, const float* n, const float* at, const int* origin, const float* fingers) {
    l = Look{};
    float off = 0.0f;
    for (int i = 0; i < 3; ++i)
        off += static_cast<float>(palm[i] - origin[i] - at[i]) * n[i];
    const float d = Dot(fingers, n);
    float length = 0.0f;
    for (int i = 0; i < 3; ++i) {
        l.n[i] = n[i];
        l.p[i] = palm[i] - static_cast<double>(n[i] * off);
        l.along[i] = fingers[i] - n[i] * d;
        length += l.along[i] * l.along[i];
    }
    length = std::sqrt(length);
    if (!(length > 0.3f) || !std::isfinite(off))
        return false;
    for (float& a : l.along)
        a /= length;
    l.across[0] = n[1] * l.along[2] - n[2] * l.along[1];
    l.across[1] = n[2] * l.along[0] - n[0] * l.along[2];
    l.across[2] = n[0] * l.along[1] - n[1] * l.along[0];
    l.want = true;
    return true;
}

// The places, metres along the fingers and across them from the palm's middle: beside the hand, and past its fingers' tips.
inline void PlaceOf(int k, float& along, float& across) {
    constexpr float kSide[6] = {-0.115f, -0.095f, -0.075f, 0.075f, 0.095f, 0.115f};
    if (k < 30)
        along = -0.03f + 0.03f * static_cast<float>(k / 6), across = kSide[k % 6];
    else
        along = k < 33 ? 0.155f : 0.175f, across = -0.03f + 0.03f * static_cast<float>((k - 30) % 3);
}

// An eye's camera as its picture was drawn (gripicon.h's Camera, for the one eye).
struct Camera {
    float rows[9] = {};   // right, up, back
    double eye[3] = {};
    float high = 1.0f, wide = 1.0f;  // the tangents of half its angles
    float off[2] = {};    // its window moved, shares of it
    float nearPlane = 0.06f, farPlane = 1000.0f;
};
// The pixel a place of the world is in. False: outside the picture, or behind.
inline bool Pixel(const Camera& c, const double* at, int width, int height, int out[2]) {
    float v[3];
    for (int i = 0; i < 3; ++i)
        v[i] = static_cast<float>(at[i] - c.eye[i]);
    const float z = -Dot(v, c.rows + 6);
    if (!(z > 0.08f))
        return false;
    const float x = Dot(v, c.rows) / (c.wide * z) - 2.0f * c.off[0], y = Dot(v, c.rows + 3) / (c.high * z) - 2.0f * c.off[1];
    if (!(x > -0.99f && x < 0.99f && y > -0.99f && y < 0.99f))
        return false;
    out[0] = static_cast<int>((0.5f + 0.5f * x) * static_cast<float>(width));
    out[1] = static_cast<int>((0.5f - 0.5f * y) * static_cast<float>(height));
    return true;
}
// ... and where what's drawn in that pixel is, by its depth. False: nothing drawn there (the sky).
inline bool Drawn(const Camera& c, const int* pixel, int width, int height, float depth, double out[3]) {
    const float k = c.farPlane / (c.farPlane - c.nearPlane), under = k - depth;
    if (!(under > 1e-6f))
        return false;
    const float z = c.nearPlane * k / under;
    if (!(z > 0.05f && z < 5.0f))
        return false;
    const float x = 2.0f * (static_cast<float>(pixel[0]) + 0.5f) / static_cast<float>(width) - 1.0f;
    const float y = 1.0f - 2.0f * (static_cast<float>(pixel[1]) + 0.5f) / static_cast<float>(height);
    const float right = (x + 2.0f * c.off[0]) * c.wide * z, up = (y + 2.0f * c.off[1]) * c.high * z;
    for (int i = 0; i < 3; ++i)
        out[i] = c.eye[i] + static_cast<double>(c.rows[i] * right + c.rows[3 + i] * up - c.rows[6 + i] * z);
    return true;
}
// Whether this eye sees the face at all, not along it.
inline bool Sees(const Camera& c, const Look& l) {
    float v[3], long2 = 0.0f;
    for (int i = 0; i < 3; ++i) {
        v[i] = static_cast<float>(c.eye[i] - l.p[i]);
        long2 += v[i] * v[i];
    }
    return Dot(v, l.n) > 0.2f * std::sqrt(long2) && long2 < 4.0f;
}

// One eye's answer: how far what's drawn is off the face under the palm (+ out), by a plane through the places. False: too few, or no plane.
struct Seen {
    int asked = 0, met = 0, flat = 0;
    float off = 0.0f, slope = 0.0f;
};
struct Read {  // one place's
    bool have = false;   // asked, drawn, not the player's own hands or gun
    int pixel[2] = {};
    float depth = 0.0f;
};
inline bool Judge(const Camera& c, const Look& l, const Read* reads, int width, int height, Seen& s) {
    s = Seen{};
    float h[kPoints], u[kPoints], v[kPoints], sorted[kPoints];
    for (int k = 0; k < kPoints; ++k) {
        double at[3];
        if (!reads[k].have || !Drawn(c, reads[k].pixel, width, height, reads[k].depth, at))
            continue;
        ++s.asked;
        float d[3];
        for (int i = 0; i < 3; ++i)
            d[i] = static_cast<float>(at[i] - l.p[i]);
        const float off = Dot(d, l.n);
        if (!(off > -1.5f * kInMost && off < 1.5f * kInMost))
            continue;
        h[s.met] = off, u[s.met] = Dot(d, l.along), v[s.met] = Dot(d, l.across);
        ++s.met;
    }
    if (s.met < 8 || 2 * s.met < s.asked)
        return false;
    std::copy(h, h + s.met, sorted);
    std::nth_element(sorted, sorted + s.met / 2, sorted + s.met);
    const float middle = sorted[s.met / 2];
    float a = middle, b = 0.0f, e = 0.0f;
    for (int turn = 0; turn < 2; ++turn) {
        // The plane h = a + b u + e v through those near the one before.
        double m[3][4] = {};
        int n = 0;
        for (int k = 0; k < s.met; ++k) {
            if (std::fabs(h[k] - a - b * u[k] - e * v[k]) > (turn ? 0.004f : 0.010f))
                continue;
            const double row[3] = {1.0, u[k], v[k]};
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j)
                    m[i][j] += row[i] * row[j];
                m[i][3] += row[i] * h[k];
            }
            ++n;
        }
        if (n < 8)
            return false;
        m[1][1] += 1e-5 * n, m[2][2] += 1e-5 * n;  // (all of them on one side of the hand: as good as no slope that way)
        for (int i = 0; i < 3; ++i) {
            if (!(std::fabs(m[i][i]) > 1e-9))
                return false;
            for (int r = 0; r < 3; ++r)
                if (r != i) {
                    const double f = m[r][i] / m[i][i];
                    for (int j = i; j < 4; ++j)
                        m[r][j] -= f * m[i][j];
                }
        }
        a = static_cast<float>(m[0][3] / m[0][0]), b = static_cast<float>(m[1][3] / m[1][1]), e = static_cast<float>(m[2][3] / m[2][2]);
    }
    for (int k = 0; k < s.met; ++k)
        s.flat += std::fabs(h[k] - a - b * u[k] - e * v[k]) < kFlat;
    s.off = a, s.slope = std::sqrt(b * b + e * e);
    return s.flat >= 8 && 10 * s.flat >= 7 * s.met && s.slope < kSlope && a > -kInMost && a < kOutMost;
}

// What a hand knows of it.
struct State {
    bool have = false;        // known, for the face through p
    double p[3] = {};
    float n[3] = {};
    float off = 0.0f;         // what's drawn is so far off it (+ before it)
    float next = 0.0f;        // what the last pictures say, and how many on end
    double nextP[3] = {};
    float nextN[3] = {};
    int steady = 0;
    float by[3] = {};         // how far the hand is moved now, in or out: a way in the world, so that it goes on round an edge without a leap
};
inline bool SameFace(const double* p, const float* n, const double* q, const float* m) {
    float d[3], long2 = 0.0f;
    for (int i = 0; i < 3; ++i) {
        d[i] = static_cast<float>(q[i] - p[i]);
        long2 += d[i] * d[i];
    }
    return Dot(n, m) > 0.985f && std::fabs(Dot(d, n)) < 0.008f && long2 < kAcross * kAcross;
}
// A picture's answer. True: it's news.
inline bool Met(State& s, const Look& l, bool sure, float off) {
    if (!sure) {
        s.steady = 0;
        return false;
    }
    const bool same = s.steady > 0 && SameFace(s.nextP, s.nextN, l.p, l.n) && std::fabs(off - s.next) < kAgree;
    if (!same) {
        s.next = off, s.steady = 1;
        std::memcpy(s.nextP, l.p, sizeof(s.nextP)), std::memcpy(s.nextN, l.n, sizeof(s.nextN));
        return false;
    }
    if (++s.steady < kSteady)
        return false;
    const bool news = !s.have || !SameFace(s.p, s.n, l.p, l.n) || std::fabs(off - s.off) > kAgree;
    if (news)
        s.off = off;
    s.have = true;
    std::memcpy(s.p, l.p, sizeof(s.p)), std::memcpy(s.n, l.n, sizeof(s.n));
    s.steady = kSteady;
    return news;
}
// ... and by that, how far off the face what's drawn there is to be taken for: nothing where it isn't known.
inline float To(const State& s, const Look& l, bool held) {
    return l.want && s.have && SameFace(s.p, s.n, l.p, l.n) && std::fabs(s.off) >= kLeast && (s.off < 0.0f || held) ? s.off : 0.0f;
}
// How far the hand is moved now (s.by), one picture on: towards `to` along n, the way out of the face it's at (on false: at none). Never further in than least (none
// or less: the real hand). What's left of the way of a face it has gone from goes as it came, but for what of it is into this one: that's taken back at kBack.
// went: how far the real hand went (metres): one that goes on quickly has it come in as quickly.
inline void Move(State& s, const float* n, bool on, float to, float least, float dt, float went = 0.0f) {
    const float t = (std::max)(0.0f, (std::min)(dt, 0.05f)), quick = kBack * t, slow = (std::min)(kSpeed * t + kWith * went, quick);
    const float in = on ? Dot(s.by, n) : 0.0f;
    float beside[3];
    for (int i = 0; i < 3; ++i)
        beside[i] = s.by[i] - (on ? n[i] * in : 0.0f);
    const float l = std::sqrt(Dot(beside, beside)), left = l > slow ? 1.0f - slow / l : 0.0f;
    float now = in + (std::max)(-slow, (std::min)(in < 0.0f ? quick : slow, to - in));
    now = (std::max)(now, least);
    for (int i = 0; i < 3; ++i)
        s.by[i] = beside[i] * left + (on ? n[i] * now : 0.0f);
}

inline bool Taken(const char* line, bool* on = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "palmgap", 7) != 0 || (line[7] != 0 && line[7] != ' ' && line[7] != '\t' && line[7] != '\r' && line[7] != '\n'))
        return false;
    if (on) {
        *on = true;
        for (const char* c = line + 7; *c && *c != '\n'; ++c)
            if (*c == '0' || *c == '1') {
                *on = *c == '1';
                break;
            }
    }
    return true;
}
inline bool ReadWord(const char* text) {
    bool on = kOnByDefault;
    for (const char* line = text; line && *line;) {
        const char* end = std::strchr(line, '\n');
        Taken(line, &on);
        line = end ? end + 1 : nullptr;
    }
    return on;
}

}  // namespace palmgap
