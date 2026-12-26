#pragma once
// The laser's dot's sums (laserdot.h, docs/research/laser-dot.md): header only, pure, no D3D; tools/laserdottest.cpp runs them as laserdot.cpp does.
//
// Matrices as skin.cpp keeps them: a bone or a placing is 12 floats, three rows rotation | translation (column vectors: its x axis is (m0 m4 m8), its y
// (m1 m5 m9), its z (m2 m6 m10), its origin (m3 m7 m11)); a view-projection is 16 floats, four rows (clip = vp . (p, 1); NDC y up).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "laserrows.h"

namespace laserdot {

inline float Dot3(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline float Length3(const float* a) {
    return std::sqrt(Dot3(a, a));
}
inline bool Finite(const float* a, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(a[i]))
            return false;
    return true;
}
inline void Cross3(const float* a, const float* b, float* out) {
    const float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
    out[0] = x, out[1] = y, out[2] = z;
}
inline bool Normalise3(float* a) {
    const float l = Length3(a);
    if (!(l > 1e-9f) || !std::isfinite(l))
        return false;
    a[0] /= l, a[1] /= l, a[2] /= l;
    return true;
}

// ---- The line ----
// The beam's line in a draw's space (the arms' space of its view): from E along D (unit); X and Y unit and square to D and to each other, the bone's own x
// and y made square (the dot's texture is laid on them).
struct Line {
    float E[3] = {0.0f, 0.0f, 0.0f};
    float D[3] = {0.0f, 0.0f, 1.0f};
    float X[3] = {1.0f, 0.0f, 0.0f};
    float Y[3] = {0.0f, 1.0f, 0.0f};
};

// The beam's drawn bone 0: E its origin, D its +z. False for a bone with no z (all on one point: a part hidden) or not finite.
inline bool LineFromBone(const float* b, Line& out) {
    if (!b || !Finite(b, 12))
        return false;
    float x[3] = {b[0], b[4], b[8]}, y[3] = {b[1], b[5], b[9]}, z[3] = {b[2], b[6], b[10]};
    if (!Normalise3(z))
        return false;
    // X: the bone's x less its share along D; with an x along D (a sheared bone), the y's.
    float along = Dot3(x, z);
    float X[3] = {x[0] - along * z[0], x[1] - along * z[1], x[2] - along * z[2]};
    if (!Normalise3(X)) {
        along = Dot3(y, z);
        float Yd[3] = {y[0] - along * z[0], y[1] - along * z[1], y[2] - along * z[2]};
        if (!Normalise3(Yd))
            return false;
        Cross3(Yd, z, X);  // (y x z = x)
    }
    float Y[3];
    Cross3(z, X, Y);  // (z x x = y)
    if (Dot3(Y, y) < 0.0f)
        Y[0] = -Y[0], Y[1] = -Y[1], Y[2] = -Y[2];
    out.E[0] = b[3], out.E[1] = b[7], out.E[2] = b[11];
    std::memcpy(out.D, z, sizeof(z));
    std::memcpy(out.X, X, sizeof(X));
    std::memcpy(out.Y, Y, sizeof(Y));
    return true;
}

// ---- Which draw is the beam ----
// How far ahead on the gun's frame a beam starts, metres: the table's emitters are 0.496 (the MP7's) to 0.866 (the 870's); the four the game was asked for
// (survey 1, 2026-12-16: the G36C's, the SG 553's, the UMP-45's, the P90's) start within 0.1 mm of theirs. The least was 0.3 till 2026-12-16, and the
// ACOG's chevron passed for the beam while the game had it zoomed: it's a draw 12/0 too, along the gun, and zoomed the ACOG is another model (its body
// 6705/12, not the one of skin.cpp's sights' table), so it isn't told as a sight's own draw; its bone is the ACOG's socket, 0.331 to 0.418 ahead on the
// eight held guns of the table (tools/laserdottest.cpp l1 has each; read there zoomed on the G36C and the SG 553). 0.45 is 3 cm past the furthest of those
// and 4.6 cm short of the nearest beam, whose start is its gun's own, fixed on it.
inline constexpr float kNearestStart = 0.45f, kFurthestStart = 1.2f;
inline bool IsBeamKey(unsigned count, unsigned start) {
    return count == laserrows::kBeamCount && start == laserrows::kBeamStart;
}

enum Verdict : int { kBeam = 0, kNotItsKey, kNotLaserGun, kSightsOwn, kNotFinite, kNotAlong, kNotAhead, kOffAxis, kOffEmitter, kVerdicts };
inline const char* VerdictName(int v) {
    static const char* const names[kVerdicts] = {"its beam",
                                                 "not draw 12/0",
                                                 "not a laser gun of the table",
                                                 "a sight's own draw",
                                                 "its bone not finite",
                                                 "not along the gun (more than 5 degrees off its frame's z)",
                                                 "its start not 0.45 to 1.2 m ahead on the gun's frame",
                                                 "its start more than 15 cm off the gun's axis",
                                                 "its start more than 3 cm off the gun's measured emitter"};
    return v >= 0 && v < kVerdicts ? names[v] : "?";
}

struct BeamCheck {
    int verdict = kNotItsKey;
    float degreesOff = 0.0f;  // its z against the frame's +z
    float ahead = 0.0f;       // its start along the frame's +z, metres
    float offAxis = 0.0f;     // ... across it
    float offTable = -1.0f;   // ... from the table's emitter (said), -1 no row
    float offMeasured = -1.0f;  // ... from the measured emitter (the rule after survey 1), -1 none measured
};

// The identification of the beam's draw (docs/research/laser-dot.md section 3): key 12/0, the gun's kind in the table, not a sight's own draw (the ACOG's
// chevron is 12/0 too), and rel0 (inverse(frame) . the game's bone 0: the beam's bone on the gun's frame) along the frame's +z within 5 degrees, its start
// 0.45 to 1.2 m ahead and within 0.15 m of the axis; with an emitter measured for the gun (survey 1), its start within 3 cm of it.
inline BeamCheck IsBeam(unsigned count, unsigned start, unsigned kind, bool sightOwn, const float* rel0, const float* measured) {
    BeamCheck c;
    if (!IsBeamKey(count, start)) {
        c.verdict = kNotItsKey;
        return c;
    }
    const laserrows::LaserRow* row = laserrows::RowOf(kind);
    if (!row) {
        c.verdict = kNotLaserGun;
        return c;
    }
    if (sightOwn) {
        c.verdict = kSightsOwn;
        return c;
    }
    if (!rel0 || !Finite(rel0, 12)) {
        c.verdict = kNotFinite;
        return c;
    }
    float z[3] = {rel0[2], rel0[6], rel0[10]};
    const float at[3] = {rel0[3], rel0[7], rel0[11]};
    c.ahead = at[2];
    c.offAxis = std::sqrt(at[0] * at[0] + at[1] * at[1]);
    float d[3] = {at[0] - row->emitter[0], at[1] - row->emitter[1], at[2] - row->emitter[2]};
    c.offTable = Length3(d);
    if (measured) {
        float m[3] = {at[0] - measured[0], at[1] - measured[1], at[2] - measured[2]};
        c.offMeasured = Length3(m);
    }
    if (!Normalise3(z)) {
        c.verdict = kNotFinite;
        return c;
    }
    c.degreesOff = std::acos(std::clamp(z[2], -1.0f, 1.0f)) * 57.2957795f;
    if (c.degreesOff > 5.0f)
        c.verdict = kNotAlong;
    else if (!(c.ahead >= kNearestStart && c.ahead <= kFurthestStart))
        c.verdict = kNotAhead;
    else if (c.offAxis > 0.15f)
        c.verdict = kOffAxis;
    else if (measured && c.offMeasured > 0.03f)
        c.verdict = kOffEmitter;
    else
        c.verdict = kBeam;
    return c;
}

// ---- The ray's answer and the cut ----
// Where the light must stop along this frame's line: the ray's hit (the world into this draw's space: its point and its normal), at most 400 ms old.
// The line meeting the hit's plane, where it crosses within 0.5 m + 0.1 . cut of the hit and isn't grazing (|D.N| >= 0.02): a sweep across a wall is
// exact although the ray is a frame or two old. Else the hit's own distance along the line. No hit, none back yet, too old: no cut (tFar the light's
// own 500 m, as the game's light, which casts no shadow).
struct Cut {
    bool have = false;      // a cut at all
    bool crossing = false;  // this frame's line meeting the hit's plane (else the hit's distance along it)
    float cut = 0.0f;       // metres along the line
    float margin = 0.0f;
    float tFar = laserrows::kRadius;  // min(cut + margin, 500)
};
inline constexpr float kMaxAgeMs = 400.0f;
inline Cut CutFromHit(const Line& l, const float* hit, const float* normal, float ageMs, float tanHalf) {
    Cut c;
    if (!hit || !normal || !(ageMs >= 0.0f && ageMs <= kMaxAgeMs) || !Finite(hit, 3) || !Finite(normal, 3))
        return c;
    const float toHit[3] = {hit[0] - l.E[0], hit[1] - l.E[1], hit[2] - l.E[2]};
    const float along = Dot3(toHit, l.D);
    float n[3] = {normal[0], normal[1], normal[2]};
    const bool haveNormal = Normalise3(n);
    const float dn = haveNormal ? Dot3(l.D, n) : 0.0f;
    float cut = along;
    if (haveNormal && std::fabs(dn) >= 0.02f) {
        const float crossing = Dot3(toHit, n) / dn;
        const float at[3] = {l.E[0] + crossing * l.D[0] - hit[0], l.E[1] + crossing * l.D[1] - hit[1], l.E[2] + crossing * l.D[2] - hit[2]};
        if (crossing >= 0.0f && Length3(at) <= 0.5f + 0.1f * crossing) {
            cut = crossing;
            c.crossing = true;
        }
    }
    cut = std::max(cut, 0.0f);
    c.have = true;
    c.cut = cut;
    c.margin = 0.1f + 0.05f * cut + cut * tanHalf / std::max(std::fabs(dn), 0.02f);
    c.tFar = std::min(cut + c.margin, laserrows::kRadius);
    return c;
}

// A chain of rays past what the light goes through or starts in: the player's own body (a character the player's physics is) and glass (a breakable).
// The next ray starts 2 cm past the hit; 3 links at most.
inline constexpr int kChainLinks = 3;
inline constexpr float kChainStep = 0.02f;
enum HitKind : int { kHitNothing, kHitKeep, kHitPass };
// what: ground::What (kCharacter 8, kBreakable 5); entity: the hit's; own: the player's (input::PlayerPhysics).
inline int Classify(bool hit, int what, uint32_t entity, uint32_t own) {
    if (!hit)
        return kHitNothing;
    if ((what == 8 && entity && entity == own) || what == 5)
        return kHitPass;
    return kHitKeep;
}
// What a ray's answer leads to, the chain so far `links` rays past the first: kept as the cut, nothing met (no cut), on past it from 2 cm beyond (a
// pass with links to spare), or the chain at its end (a pass after kChainLinks: no cut, as nothing met).
enum ChainNext : int { kChainKeep, kChainNothing, kChainOn, kChainEnd };
inline int ChainNextOf(int kind, int links) {
    if (kind == kHitKeep)
        return kChainKeep;
    if (kind != kHitPass)
        return kChainNothing;
    return links < kChainLinks ? kChainOn : kChainEnd;
}

// ---- A placing: the world (less origin) into a draw's space, skin.cpp's WorldPlacing ----
// Its inverse, a general affine one (in doubles); false if it can't be.
inline bool InvertPlacing(const float* m, double* out) {
    const double a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], i = m[10];
    const double A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
    const double det = a * A + b * B + c * C;
    if (!(std::fabs(det) > 1e-12) || !std::isfinite(det))
        return false;
    const double r[9] = {A / det, -(b * i - c * h) / det, (b * f - c * e) / det, B / det, (a * i - c * g) / det, -(a * f - c * d) / det,
                         C / det, -(a * h - b * g) / det, (a * e - b * d) / det};
    const double t[3] = {m[3], m[7], m[11]};
    for (int row = 0; row < 3; ++row) {
        out[row * 4] = r[row * 3], out[row * 4 + 1] = r[row * 3 + 1], out[row * 4 + 2] = r[row * 3 + 2];
        out[row * 4 + 3] = -(r[row * 3] * t[0] + r[row * 3 + 1] * t[1] + r[row * 3 + 2] * t[2]);
    }
    return true;
}
// A point of the draw into the world (with the placing's origin added: the game's own world, as ground.h takes it), and a direction (unit again).
// have false: the draw's space is the world less origin as it is (skin.cpp's DrawnToWorld without the draw's way from the world).
inline bool DrawnToWorld(const float* fromWorld, const float* origin, bool have, const float* drawn, const float* dir, float* world, float* worldDir) {
    double back[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    if (have && !InvertPlacing(fromWorld, back))
        return false;
    for (int r = 0; r < 3; ++r) {
        if (world)
            world[r] = static_cast<float>(back[r * 4] * drawn[0] + back[r * 4 + 1] * drawn[1] + back[r * 4 + 2] * drawn[2] + back[r * 4 + 3] + origin[r]);
        if (worldDir)
            worldDir[r] = static_cast<float>(back[r * 4] * dir[0] + back[r * 4 + 1] * dir[1] + back[r * 4 + 2] * dir[2]);
    }
    return !worldDir || Normalise3(worldDir);
}
// The world into the draw: a point (less origin, then the placing) and a normal (the placing's turn, unit again; a placing with no scale or shear: as the
// draws' are).
inline void WorldToDrawn(const float* fromWorld, const float* origin, bool have, const float* world, const float* normal, float* drawn, float* drawnNormal) {
    const float p[3] = {world[0] - origin[0], world[1] - origin[1], world[2] - origin[2]};
    for (int r = 0; r < 3; ++r) {
        const float* m = fromWorld + r * 4;
        drawn[r] = have ? m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3] : p[r];
        if (normal && drawnNormal)
            drawnNormal[r] = have ? m[0] * normal[0] + m[1] * normal[1] + m[2] * normal[2] : normal[r];
    }
    if (normal && drawnNormal)
        Normalise3(drawnNormal);
}

// ---- The view ----
// A 4x4's inverse in doubles (rows); false if it has none.
inline bool Invert4(const float* m, float* out) {
    double a[4][8];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 8; ++c)
            a[r][c] = c < 4 ? static_cast<double>(m[r * 4 + c]) : (c - 4 == r ? 1.0 : 0.0);
    for (int col = 0; col < 4; ++col) {
        int pivot = col;
        for (int r = col + 1; r < 4; ++r)
            if (std::fabs(a[r][col]) > std::fabs(a[pivot][col]))
                pivot = r;
        if (!(std::fabs(a[pivot][col]) > 1e-15))
            return false;
        if (pivot != col)
            for (int c = 0; c < 8; ++c)
                std::swap(a[pivot][c], a[col][c]);
        const double p = a[col][col];
        for (int c = 0; c < 8; ++c)
            a[col][c] /= p;
        for (int r = 0; r < 4; ++r) {
            if (r == col)
                continue;
            const double f = a[r][col];
            if (f != 0.0)
                for (int c = 0; c < 8; ++c)
                    a[r][c] -= f * a[col][c];
        }
    }
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = static_cast<float>(a[r][c + 4]);
    return Finite(out, 16);
}
// clip = vp . (p, 1)
inline void Clip(const float* vp, const float* p, float* clip) {
    for (int r = 0; r < 4; ++r)
        clip[r] = vp[r * 4] * p[0] + vp[r * 4 + 1] * p[1] + vp[r * 4 + 2] * p[2] + vp[r * 4 + 3];
}
// A point of the draw's space in pixels of a picture W x H (its top left 0 0); false behind the eye.
inline bool ToPixel(const float* vp, float W, float H, const float* p, float* px) {
    float c[4];
    Clip(vp, p, c);
    if (!(c[3] > 1e-4f))
        return false;
    px[0] = (c[0] / c[3] * 0.5f + 0.5f) * W;
    px[1] = (0.5f - c[1] / c[3] * 0.5f) * H;
    return true;
}
// A point on the ray through NDC (x, y): the view-projection's inverse at depth 0.5 (between the near plane and the far, so in front of the eye); the
// ray from the eye through it is the pixel's (the shader's step 4).
inline bool Unproject(const float* invVp, float ndcX, float ndcY, float* p) {
    const float v[4] = {ndcX, ndcY, 0.5f, 1.0f};
    float o[4];
    for (int r = 0; r < 4; ++r)
        o[r] = invVp[r * 4] * v[0] + invVp[r * 4 + 1] * v[1] + invVp[r * 4 + 2] * v[2] + invVp[r * 4 + 3] * v[3];
    if (!(std::fabs(o[3]) > 1e-12f))
        return false;
    p[0] = o[0] / o[3], p[1] = o[1] / o[3], p[2] = o[2] / o[3];
    return Finite(p, 3);
}

// The view-projection's scale across: its x row less what it has along the eye's forward (an off-centre window's share), 1 / tan of the half angle.
inline float FocalX(const float* vp) {
    float f[3] = {vp[12], vp[13], vp[14]};
    if (!Normalise3(f))
        return 0.0f;
    const float r[3] = {vp[0], vp[1], vp[2]};
    const float a = Dot3(r, f);
    const float o[3] = {r[0] - a * f[0], r[1] - a * f[1], r[2] - a * f[2]};
    return Length3(o);
}

// How wide the dot is in a picture W pixels across, t metres along the line, as the shader draws it: its footprint 2h, h = max(t . tanHalf, minHalfPx of
// a pixel's angle at P's distance from the eye), as the picture shows it there, the wider of its two ways. 0: behind the eye.
inline float PixelSize(const float* vp, float W, float H, const Line& l, float t, float tanHalf, const float* eye, float minHalfPx = 0.75f) {
    const float P[3] = {l.E[0] + t * l.D[0], l.E[1] + t * l.D[1], l.E[2] + t * l.D[2]};
    float at[2];
    if (!ToPixel(vp, W, H, P, at))
        return 0.0f;
    const float fx = FocalX(vp);
    if (!(fx > 1e-6f))
        return 0.0f;
    const float toP[3] = {P[0] - eye[0], P[1] - eye[1], P[2] - eye[2]};
    const float h = std::max(t * tanHalf, minHalfPx * (2.0f / (W * fx)) * Length3(toP));
    float widest = 0.0f;
    for (const float* axis : {l.X, l.Y}) {
        const float Q[3] = {P[0] + h * axis[0], P[1] + h * axis[1], P[2] + h * axis[2]};
        float q[2];
        if (!ToPixel(vp, W, H, Q, q))
            return 0.0f;
        widest = std::max(widest, 2.0f * std::sqrt((q[0] - at[0]) * (q[0] - at[0]) + (q[1] - at[1]) * (q[1] - at[1])));
    }
    return widest;
}

// The strip the dot can be in, projected: [tNear, tFar] of the line clipped to w > 0.05 and to the picture (with a margin of halfPx), widened by halfPx
// pixels each side and at each end; its 4 corners in NDC (x y), in a triangle strip's order. Seen end-on: a square round the nearer end. False: none
// of it in front of the eye or in the picture.
inline bool Strip(const float* vp, const Line& l, float tNear, float tFar, float halfPx, float W, float H, float (&corners)[4][2]) {
    if (!(tFar > tNear) || !(W > 0.0f) || !(H > 0.0f))
        return false;
    const float A[3] = {l.E[0] + tNear * l.D[0], l.E[1] + tNear * l.D[1], l.E[2] + tNear * l.D[2]};
    const float B[3] = {l.E[0] + tFar * l.D[0], l.E[1] + tFar * l.D[1], l.E[2] + tFar * l.D[2]};
    float a[4], b[4];
    Clip(vp, A, a);
    Clip(vp, B, b);
    // Liang-Barsky in clip space: w - 0.05 >= 0, k w -+ x >= 0, k w -+ y >= 0 (k: the picture and the half-width's margin).
    const float kx = 1.0f + 2.0f * (halfPx + 2.0f) / W, ky = 1.0f + 2.0f * (halfPx + 2.0f) / H;
    const float pa[5] = {a[3] - 0.05f, kx * a[3] - a[0], kx * a[3] + a[0], ky * a[3] - a[1], ky * a[3] + a[1]};
    const float pb[5] = {b[3] - 0.05f, kx * b[3] - b[0], kx * b[3] + b[0], ky * b[3] - b[1], ky * b[3] + b[1]};
    float s0 = 0.0f, s1 = 1.0f;
    for (int i = 0; i < 5; ++i) {
        const float p = pa[i], q = pb[i] - pa[i];
        if (q == 0.0f) {
            if (p < 0.0f)
                return false;
        } else if (q > 0.0f) {
            s0 = std::max(s0, -p / q);
        } else {
            s1 = std::min(s1, -p / q);
        }
        if (s0 > s1)
            return false;
    }
    float c0[4], c1[4];
    for (int i = 0; i < 4; ++i)
        c0[i] = a[i] + s0 * (b[i] - a[i]), c1[i] = a[i] + s1 * (b[i] - a[i]);
    if (!(c0[3] > 0.0f) || !(c1[3] > 0.0f))
        return false;
    const float n0[2] = {c0[0] / c0[3], c0[1] / c0[3]}, n1[2] = {c1[0] / c1[3], c1[1] / c1[3]};
    // In pixels (y up, as NDC: only lengths and turns matter here).
    const float dx = (n1[0] - n0[0]) * 0.5f * W, dy = (n1[1] - n0[1]) * 0.5f * H;
    const float length = std::sqrt(dx * dx + dy * dy);
    const float sx = 2.0f / W, sy = 2.0f / H;  // a pixel in NDC
    if (!(length > 0.5f)) {
        const float cx = n0[0], cy = n0[1];
        const float hx = (halfPx + 0.5f * length) * sx, hy = (halfPx + 0.5f * length) * sy;
        const float square[4][2] = {{cx - hx, cy - hy}, {cx - hx, cy + hy}, {cx + hx, cy - hy}, {cx + hx, cy + hy}};
        std::memcpy(corners, square, sizeof(square));
    } else {
        const float ux = dx / length, uy = dy / length;  // along, in pixels
        const float nx = -uy, ny = ux;                   // across
        const float e0[2] = {n0[0] - ux * halfPx * sx, n0[1] - uy * halfPx * sy}, e1[2] = {n1[0] + ux * halfPx * sx, n1[1] + uy * halfPx * sy};
        const float ox = nx * halfPx * sx, oy = ny * halfPx * sy;
        const float strip[4][2] = {{e0[0] - ox, e0[1] - oy}, {e0[0] + ox, e0[1] + oy}, {e1[0] - ox, e1[1] - oy}, {e1[0] + ox, e1[1] + oy}};
        std::memcpy(corners, strip, sizeof(strip));
    }
    return Finite(&corners[0][0], 8);
}

// ---- The constants of the draw (352 bytes, the pixel and vertex shaders' b0: laserdotdraw.cpp's HLSL has the same layout) ----
struct Constants {
    float invVp[16];      // c0-c3: the draw's view-projection's inverse (rows: row_major in the HLSL)
    float eye[4];         // c4: O (the eye in the draw's space), the near plane n
    float forward[4];     // c5: F (unit, ahead), the depth's scale k: z = n / (k - d)
    float lineE[4];       // c6: E, tNear
    float lineD[4];       // c7: D, tFar
    float lineX[4];       // c8: X, tan of the half angle (x the size word)
    float lineY[4];       // c9: Y, the floor's half footprint in pixels (0.75)
    float colour[4];      // c10: red x brightness, the texture's shape (1) or the round one (0)
    float picture[4];     // c11: 2 / W, 2 / H, a pixel's angle (2 / (W x the x focal)), the nearest world depth (0.25 m: nearer is first person)
    float extra[4];       // c12: the first-person stencil bit (0: not used), the lit floor (0.25), the viewport's left and top
    float corners[8];     // c13-c14: the strip's four corners in NDC (x y each)
    float spare[28];      // c15-c21
};
static_assert(sizeof(Constants) == 352, "the dot's constants are 352 bytes");

struct Look {
    float brightness = laserrows::kDefaultBrightness;
    float size = laserrows::kDefaultSize;
    bool texture = false;     // the LaserProjection copy is bound (t2)
    uint8_t stencilBit = laserrows::kFirstPersonStencilBit;
    float nearPlane = 0.06f;  // depth3d::DepthModel's
    float depthScale = 1.00001f;
    float nearest = 0.25f;
    float tNear = 0.05f;
    float minHalfPx = 0.75f;
    float extraPx = 3.0f;     // the strip's half width past the dot's widest
};

// The constants for one eye's draw: vp the draw's own view-projection (as the GPU used it), viewToArms its eye's place and axes (right, up, back
// columns, the eye the fourth), the line and its far end, the picture W x H at (left, top). False: no inverse, no forward, or none of the strip in the
// picture.
inline bool MakeConstants(const float* vp, const float* viewToArms, const Line& l, float tFar, float W, float H, float left, float top, const Look& look,
                          Constants& out) {
    std::memset(&out, 0, sizeof(out));
    if (!vp || !viewToArms || !Finite(vp, 16) || !Finite(viewToArms, 12) || !(W > 0.0f) || !(H > 0.0f))
        return false;
    if (!Invert4(vp, out.invVp))
        return false;
    const float O[3] = {viewToArms[3], viewToArms[7], viewToArms[11]};
    float F[3] = {-viewToArms[2], -viewToArms[6], -viewToArms[10]};
    if (!Normalise3(F))
        return false;
    // Signed so the ray through the picture's middle goes ahead.
    float middle[3];
    if (!Unproject(out.invVp, 0.0f, 0.0f, middle))
        return false;
    const float ray[3] = {middle[0] - O[0], middle[1] - O[1], middle[2] - O[2]};
    if (Dot3(F, ray) < 0.0f)
        F[0] = -F[0], F[1] = -F[1], F[2] = -F[2];
    const float tanHalf = laserrows::kTanHalf * std::max(look.size, 0.05f);
    const float fx = FocalX(vp);
    if (!(fx > 1e-4f))
        return false;
    const float pixelAngle = 2.0f / (W * fx);
    out.eye[0] = O[0], out.eye[1] = O[1], out.eye[2] = O[2], out.eye[3] = look.nearPlane;
    out.forward[0] = F[0], out.forward[1] = F[1], out.forward[2] = F[2], out.forward[3] = look.depthScale;
    std::memcpy(out.lineE, l.E, 12), out.lineE[3] = look.tNear;
    std::memcpy(out.lineD, l.D, 12), out.lineD[3] = tFar;
    std::memcpy(out.lineX, l.X, 12), out.lineX[3] = tanHalf;
    std::memcpy(out.lineY, l.Y, 12), out.lineY[3] = look.minHalfPx;
    out.colour[0] = laserrows::kColour[0] * look.brightness, out.colour[1] = laserrows::kColour[1] * look.brightness;
    out.colour[2] = laserrows::kColour[2] * look.brightness, out.colour[3] = look.texture ? 1.0f : 0.0f;
    out.picture[0] = 2.0f / W, out.picture[1] = 2.0f / H, out.picture[2] = pixelAngle, out.picture[3] = look.nearest;
    out.extra[0] = static_cast<float>(look.stencilBit), out.extra[1] = 0.25f, out.extra[2] = left, out.extra[3] = top;
    // The strip: the dot's widest along it (at its far end, or 500 m) in pixels, and some.
    float widest = 0.0f;
    for (float t : {look.tNear, std::min(tFar, 2.0f), std::min(tFar, 20.0f), tFar})
        widest = std::max(widest, PixelSize(vp, W, H, l, t, tanHalf, O, look.minHalfPx));
    const float halfPx = 0.5f * widest + look.extraPx;
    float corners[4][2];
    if (!Strip(vp, l, look.tNear, tFar, halfPx, W, H, corners))
        return false;
    std::memcpy(out.corners, corners, sizeof(corners));
    return Finite(&out.invVp[0], static_cast<int>(sizeof(out) / sizeof(float)));
}

// ---- The pixel shader's sums on the CPU (the WARP test checks the draw against these) ----
// What the shader adds at a pixel whose depth is d and stencil s: 0 where it adds nothing.
inline float ShadeAt(const Constants& k, float pixelX, float pixelY, float d, unsigned s, float litCos = 1.0f) {
    if (d >= 1.0f)
        return 0.0f;
    const unsigned bit = static_cast<unsigned>(k.extra[0]);
    if (bit && (s & bit))
        return 0.0f;
    const float z = k.eye[3] / (k.forward[3] - d);
    if (z < k.picture[3])
        return 0.0f;
    const float ndcX = (pixelX - k.extra[2]) * k.picture[0] - 1.0f, ndcY = 1.0f - (pixelY - k.extra[3]) * k.picture[1];
    float p[3];
    if (!Unproject(k.invVp, ndcX, ndcY, p))
        return 0.0f;
    float ray[3] = {p[0] - k.eye[0], p[1] - k.eye[1], p[2] - k.eye[2]};
    if (!Normalise3(ray))
        return 0.0f;
    const float along = Dot3(ray, k.forward);
    if (!(along > 1e-4f))
        return 0.0f;
    const float P[3] = {k.eye[0] + ray[0] * z / along, k.eye[1] + ray[1] * z / along, k.eye[2] + ray[2] * z / along};
    const float toP[3] = {P[0] - k.lineE[0], P[1] - k.lineE[1], P[2] - k.lineE[2]};
    const float t = Dot3(toP, k.lineD);
    if (t < k.lineE[3] || t > k.lineD[3])
        return 0.0f;
    const float q[3] = {toP[0] - t * k.lineD[0], toP[1] - t * k.lineD[1], toP[2] - t * k.lineD[2]};
    const float fromEye[3] = {P[0] - k.eye[0], P[1] - k.eye[1], P[2] - k.eye[2]};
    const float h = std::max(t * k.lineX[3], k.lineY[3] * k.picture[2] * Length3(fromEye));
    const float u = Dot3(q, k.lineX) / h, v = Dot3(q, k.lineY) / h;
    if (std::fabs(u) > 1.0f || std::fabs(v) > 1.0f)
        return 0.0f;
    const float shape = std::exp(-4.5f * (u * u + v * v));
    const float lit = std::max(litCos, k.extra[1]);
    const float r = t * k.lineX[3] / h;
    return k.colour[0] * shape * lit * r * r;
}

// ---- Hiding the game's dot (H2: the game's light's draw skipped) ----
struct HideInputs {
    int mode = 0;              // the word: 1 the mod's dot and the game's hidden; 0 off, 2 both shown
    bool armed = false;        // a held laser gun's body drawn this frame or the last
    uint64_t ps = 0;           // this draw's pixel shader (shaders::ChecksumOf)
    uint64_t lightPs = 0;      // the light draw's, as learned (0 not known)
    bool texture = false;      // it binds the LaserProjection texture (the flashlight's is another)
    bool placeKnown = false;   // its constants marked this frame hold a place where the light's is kept
    float placeOff = 1e9f;     // ... metres from the held gun's own light's place
};
enum HideVerdict : int { kHide = 0, kKeepMode, kKeepNotArmed, kKeepNotLearned, kKeepOtherShader, kKeepOtherTexture, kKeepNoPlace, kKeepFar, kHideVerdicts };
inline int HideDecision(const HideInputs& in) {
    if (in.mode != 1)
        return kKeepMode;
    if (!in.armed)
        return kKeepNotArmed;
    if (!in.lightPs)
        return kKeepNotLearned;
    if (in.ps != in.lightPs)
        return kKeepOtherShader;
    if (!in.texture)
        return kKeepOtherTexture;
    if (!in.placeKnown)
        return kKeepNoPlace;
    if (!(in.placeOff <= laserrows::kLightNear))
        return kKeepFar;
    return kHide;
}

// ---- When the dot is drawn (docs/research/laser-dot.md section 7) ----
struct GateInputs {
    int mode = 0;             // 1 or 2 draw
    bool hideReady = false;   // with mode 1: H2's constants known or H1's write in place
    bool beam = false;        // this eye drew a held laser gun's identified beam this frame
    bool inHand = false;      // a lying gun shows no dot (phase 1)
    bool view = false;        // ViewOfDraw knew the draw's view
    int eye = -1;             // 0 or 1
    bool scope = false;       // in a scope's own picture (scopeview::Drawing)
    bool drawnAlready = false;  // this eye's dot drawn this frame already
};
enum Gate : int { kGateDraw = 0, kGateOff, kGateHideNotReady, kGateNoBeam, kGateLying, kGateScope, kGateNoView, kGateNoEye, kGateTwice, kGates };
inline const char* GateName(int g) {
    static const char* const names[kGates] = {"drawn",
                                              "off",
                                              "the game's dot isn't hidden yet (the \"Lights:\" lines say whether its light was seen; or laserdothide 1)",
                                              "no beam drawn",
                                              "the gun lies (no hand on it)",
                                              "in a scope's own picture",
                                              "the draw's view isn't known (ViewOfDraw)",
                                              "the draw's eye isn't known",
                                              "drawn in this eye this frame already"};
    return g >= 0 && g < kGates ? names[g] : "?";
}
inline int GateOf(const GateInputs& in) {
    if (in.mode != 1 && in.mode != 2)
        return kGateOff;
    if (in.mode == 1 && !in.hideReady)
        return kGateHideNotReady;
    if (!in.beam)
        return kGateNoBeam;
    if (!in.inHand)
        return kGateLying;
    if (in.scope)
        return kGateScope;
    if (!in.view)
        return kGateNoView;
    if (in.eye != 0 && in.eye != 1)
        return kGateNoEye;
    if (in.drawnAlready)
        return kGateTwice;
    return kGateDraw;
}

// Whether a draw's view can be used at all (MakeConstants false though it can: the beam points out of the picture, and no dot is right).
inline bool ViewFit(const float* vp, const float* viewToArms) {
    float inverse[16];
    return vp && viewToArms && Finite(vp, 16) && Finite(viewToArms, 12) && Invert4(vp, inverse) && FocalX(vp) > 1e-4f;
}

// One of the two dots always there: the game's laser light is dark only while the mod's own dot comes out. A second of beams drawn in neither picture and
// the game's is left to it for a while, longer each time, then a few beams tried again; afresh with a dot drawn, or a beam after a second without one
// (another gun, a load, a menu).
struct OneDot {
    static constexpr int kMost = 144, kTry = 24;  // beams, both eyes' (2 s of one eye's, 1 s of two)
    static constexpr uint64_t kWaitMs = 3000, kGoneMs = 1000;
    int undrawn = 0, waits = 0;
    bool off = false;
    uint64_t since = 0, beamAt = 0;
    static uint64_t WaitOf(int waits) { return kWaitMs << std::clamp(waits - 1, 0, 4); }
    void Beam(uint64_t now) {
        if (beamAt && now - beamAt > kGoneMs)
            *this = OneDot{};
        beamAt = now;
    }
    void Undrawn() { ++undrawn; }
    void Drawn() { undrawn = waits = 0, off = false; }
    bool May(uint64_t now) {
        if (off && now - since >= WaitOf(waits))
            off = false, undrawn = kMost - kTry;
        if (!off && undrawn >= kMost)
            off = true, since = now, ++waits;
        return !off;
    }
};

// A dot parked at the beam (drawn into a picture that isn't the eye's: anchor A) for the eye's sky (anchor B): drawn only there, in the same eye and
// frame; a mismatched frame is never drawn (counted).
struct Park {
    bool have = false;
    int eye = -1;
    uint32_t frame = 0;
};
inline bool ParkDue(const Park& p, int eye, uint32_t frame) {
    return p.have && p.eye == eye && p.frame == frame;
}

// Said once each: a bit per reason.
inline bool FirstTime(uint32_t& said, int reason) {
    const uint32_t bit = 1u << (reason & 31);
    if (said & bit)
        return false;
    said |= bit;
    return true;
}

}  // namespace laserdot
