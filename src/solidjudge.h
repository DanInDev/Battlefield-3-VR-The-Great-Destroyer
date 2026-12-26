#pragma once
// A judge of the solid world that doesn't believe its rules (weapon.txt "solidjudge 0/1/2"; docs/research/solid-judge.md): in the picture as it was DRAWN, is the gun or a glove in
// something, does it hover over what it's pressed on, did it leap, does it hang back with the way free, does it tremble? By rays of its own, over what is solid and drawn.
// It changes nothing. Pure, header only: src/solidjudgerun.cpp gives it the hands and the game's rays, tools/solidjudgetest.cpp made-up ones.
//
// WHAT'S ASKED ABOUT is the drawn thing itself, not the few places the rules go by:
//   the gun     its own shape (gunshape.h's field, made of its mesh, what hangs under the barrel and all): a slice every two centimetres, the lowest, highest and outermost place of each;
//               what the field leaves out (the magazine, some stocks and sights) by the corners of its hull, `rough`: good to half a centimetre;
//   a glove     its skin as posed (palmskin.h), its bones, the wrist, the first ten centimetres of the forearm;
//   LINES       lie in it: from its middle out to those places, and along under it, over it and beside it from place to place.
//
// A LINE THAT GOES INTO SOMETHING has a stretch of it inside: from where it goes in to where it comes out, or to its end. How deep that is: over every way out near by, the furthest any of
// the stretch is behind that face, and the least of those. So a rifle whose whole length lies a centimetre under a crate's lid is a centimetre in, not the forty of its length, and one that
// has gone through a board is in it by the board's thickness (`through`), and `past` it by the rest.
//
// The game's rays meet no face from behind (from inside a thing they meet nothing of it), so a line all of whose length is inside meets nothing: one ray from his eye to the
// middle of each thing and one back tell that.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace solidjudge {

inline constexpr int kByDefault = 0;          // weapon.txt "solidjudge" without a line
inline constexpr int kThird = 3;              // "solidjudge 2": every so many-th picture, one of the three things in each
inline constexpr float kMicrosMost = 3000.0f, kMicrosPlay = 500.0f;  // its rays on the game's thread, a step (some 200 to 800 a picture of 5.6 to 8.9 us, read in the game); ... for "solidjudge 2"
inline constexpr int kStepsMost = 14;         // what one step has no time for goes on in the next (Again), so many of them at the most

// ---- What counts ----
inline constexpr float kIn = 0.0015f, kInRough = 0.006f;      // m: deeper than this it's in; ... a place known by half a centimetre only
inline constexpr float kHeldOut = 0.010f;                     // m: the hands have it deeper in than this: it's being held out
inline constexpr float kGapGun = 0.005f, kGapHand = 0.003f;   // m: more air than this then: a gap
inline constexpr float kLeap = 0.025f, kLeapBig = 0.040f;     // m in one picture, beyond what the hand, the head and the room did
inline constexpr float kLagOff = 0.010f, kLagFor = 0.10f;     // m, s: further from the hand than this for longer, the way free
inline constexpr float kShake = 0.005f, kShakeIn = 0.20f;     // m, s: turned back so far, three times in so long: a tremble
inline constexpr int kShakes = 3;
inline constexpr float kJustOff = 0.50f;                      // s: a hand on the gun, or so lately off it: what it leaps by is its going on and off
inline constexpr float kWordsRest = 0.50f;                    // s: no leaps right after weapon.txt was read again

enum Thing { kGun, kLeft, kRight, kThings };
inline const char* ThingText(int t) {
    static constexpr const char* k[] = {"the gun", "the left hand", "the right hand"};
    return t >= 0 && t < kThings ? k[t] : "?";
}
enum Part : uint8_t { kMuzzle, kFront, kUnderBarrel, kReceiver, kMagazine, kStock, kTop, kPalm, kThumb, kIndex, kMiddle, kRing, kLittle, kWristPart, kForearm, kFist, kParts };
inline const char* PartText(int p) {
    static constexpr const char* k[] = {"muzzle", "front end", "launcher or what hangs under the barrel", "receiver", "magazine", "stock", "top, the sights", "palm",
                                        "thumb", "index finger", "middle finger", "ring finger", "little finger", "wrist", "forearm", "fist on the gun"};
    return p >= 0 && p < kParts ? k[p] : "?";
}

inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }
inline float Apart(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return Length(d);
}
inline bool Fine(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!(std::fabs(v[i]) < 1e7f))
            return false;
    return true;
}
inline void Place(const float* m, const float* p, float* out) {
    const float r[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7], m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    std::memcpy(out, r, sizeof(r));
}
inline void Then(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
    std::memcpy(out, r, sizeof(r));
}

// ---- The world ----
struct Hit {
    bool hit = false;
    float point[3] = {}, normal[3] = {};  // (out of the face, against the ray)
    float along = 0.0f;
    uint32_t entity = 0;
    int part = -1, material = -1, prop = -1;  // (prop: one of solidprops.h's, that the game's physics doesn't know)
    uint8_t what = 0;
};
// The rays. Cast: false when it couldn't be (a fault, no time left); only faces met from outside are hits.
struct Caster {
    virtual bool Cast(const float* from, const float* to, Hit& out) = 0;
    // Something on that way that Cast goes through and the rules stop at all the same: a soldier, a body, a floor only the coarse shapes have.
    virtual bool Other(const float*, const float*, Hit& out) {
        out = Hit{};
        return true;
    }
    virtual ~Caster() = default;
};
// A picture's rays over more than one step: whoever asks begins again from the start each time, is told what's known already and goes on from there (the same questions in the same order, so
// whatever is made of the answers may be anything that goes by nothing else). over: one couldn't be cast, now or at all.
class Again : public Caster {
public:
    Again(Caster& game, std::vector<Hit>& had) : game_(game), had_(had) {}
    bool over = false;
    bool Cast(const float* from, const float* to, Hit& out) override { return Known(out) || Keep(!over && game_.Cast(from, to, out), out); }
    bool Other(const float* from, const float* to, Hit& out) override { return Known(out) || Keep(!over && game_.Other(from, to, out), out); }

private:
    bool Known(Hit& out) {
        if (next_ >= had_.size())
            return false;
        out = had_[next_++];
        return true;
    }
    bool Keep(bool cast, const Hit& out) {
        over = !cast;
        if (cast)
            had_.push_back(out), ++next_;
        return cast;
    }
    Caster& game_;
    std::vector<Hit>& had_;
    size_t next_ = 0;
};

// ---- What's judged ----
struct Line {
    float a[3], b[3];  // from inside it, or from nearer the hand, out to its surface
    uint8_t part, rough;
};
struct Spot {
    float at[3];
    uint8_t part, rough;
};
struct Shape {
    static constexpr int kLines = 80, kSpots = 520, kMore = 160, kTurn = 8;
    int lines = 0, spots = 0, more = 0;
    Line line[kLines];
    Line other[kMore];     // across it every which way, kTurn of them in each picture: what a corner between the lines above would slip past
    Spot spot[kSpots];
    float middle[3] = {};  // in the midst of it, by the hand
    void Add(const float* a, const float* b, int part, bool rough = false) {
        if (lines >= kLines || !Fine(a, 3) || !Fine(b, 3) || !(Apart(a, b) > 0.004f))
            return;
        Line& l = line[lines++];
        std::memcpy(l.a, a, sizeof(l.a)), std::memcpy(l.b, b, sizeof(l.b));
        l.part = static_cast<uint8_t>(part), l.rough = rough;
    }
    void Add(const float* at, int part, bool rough = false) {
        if (spots >= kSpots || !Fine(at, 3))
            return;
        Spot& s = spot[spots++];
        std::memcpy(s.at, at, sizeof(s.at));
        s.part = static_cast<uint8_t>(part), s.rough = rough;
    }
};

// The places a flat face meets first, whichever way it lies: of the spots the furthest each of 26 ways. A line to each, from `inside(spot, from)`.
template <class Inside>
void AddCorners(Shape& s, const Inside& inside, int most) {
    int had[26], n = 0;
    for (int round = 0; round < 2; ++round)  // (straight along the axes and across two of them first, the corners of all three after)
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
                for (int z = -1; z <= 1; ++z) {
                    const int axes = (x != 0) + (y != 0) + (z != 0);
                    if (!axes || (axes == 3) != (round == 1))
                        continue;
                    int best = -1;
                    float far_ = -FLT_MAX;
                    for (int k = 0; k < s.spots; ++k) {
                        const float* p = s.spot[k].at;
                        if (const float d = x * p[0] + y * p[1] + z * p[2]; !s.spot[k].rough && d > far_)
                            far_ = d, best = k;
                    }
                    bool new_ = best >= 0 && n < most;
                    for (int k = 0; k < n && new_; ++k)
                        new_ = Apart(s.spot[had[k]].at, s.spot[best].at) > 0.006f;
                    if (!new_)
                        continue;
                    had[n++] = best;
                    float from[3];
                    inside(s.spot[best], from);
                    s.Add(from, s.spot[best].at, s.spot[best].part);
                }
}

// ---- The gun's ----
struct GunFrom {
    float lo[3], hi[3];                      // where to look for it (its space: x left, y up, z to the muzzle)
    float grip[3];                           // the trigger hand's place on it
    float bore = 0.045f;                     // the barrel's height
    float tip = 0.7f;                        // the muzzle's z
    const float (*hull)[3] = nullptr;        // its corners, what the field hasn't got too
    int hullPoints = 0;
};
inline int GunPart(const GunFrom& g, float y, float z, int way) {  // way: 0 down, 1 up, 2 and 3 to the sides
    if (z > g.tip - 0.06f)
        return kMuzzle;
    if (z < g.grip[2] - 0.12f)
        return kStock;
    if (z > g.grip[2] + 0.10f && y < g.bore - 0.055f)
        return kUnderBarrel;
    if (way == 1 && y > g.bore + 0.045f)
        return kTop;
    return z > g.grip[2] + 0.22f ? kFront : kReceiver;
}
// field(p, d): the distance to its surface, negative inside; false off its grid. True: there is such a shape.
template <class Field>
bool MakeGun(const GunFrom& g, const Field& field, Shape& out) {
    out = Shape{};
    constexpr float kStep = 0.006f, kSlice = 0.01f;
    constexpr int kSlices = 180;
    struct Slice {
        bool have = false;
        float z = 0.0f, end[4][3] = {}, core[3] = {};  // the lowest, the highest, the one to each side; the deepest inside
        float corner[4][3] = {};                       // the furthest down and to each side, up and to each side
    };
    static thread_local Slice s_slice[kSlices];
    const auto at = [&](const float* p) {
        float d = 1.0f;
        return field(p, d) ? d : 1.0f;
    };
    // On to the surface from a place inside it.
    const auto outTo = [&](float* p, int axis, float sign) {
        for (int k = 0; k < 24; ++k) {
            const float d = at(p);
            if (!(d < -0.0001f))
                break;
            p[axis] += sign * std::fmax(-d * 0.9f, 0.0002f);
        }
    };
    int n = 0, first = -1, last = -1;
    for (float z = g.lo[2]; z <= g.hi[2] && n < kSlices; z += kSlice, ++n) {
        Slice& s = s_slice[n];
        s = Slice{};
        s.z = z;
        float deepest = 0.0f;
        for (float y = g.lo[1]; y <= g.hi[1]; y += kStep)
            for (float x = g.lo[0]; x <= g.hi[0]; x += kStep) {
                const float p[3] = {x, y, z}, d = at(p);
                if (!(d < -0.0003f))
                    continue;
                const float ends[4] = {-y, y, x, -x};
                for (int k = 0; k < 4; ++k)
                    if (const float was[4] = {-s.end[0][1], s.end[1][1], s.end[2][0], -s.end[3][0]}; !s.have || ends[k] > was[k])
                        std::memcpy(s.end[k], p, sizeof(p));
                for (int k = 0; k < 4; ++k) {
                    const float sx = k & 1 ? 1.0f : -1.0f, sy = k & 2 ? 1.0f : -1.0f;
                    if (!s.have || sx * x + sy * y > sx * s.corner[k][0] + sy * s.corner[k][1])
                        std::memcpy(s.corner[k], p, sizeof(p));
                }
                if (!s.have || d < deepest)
                    deepest = d, std::memcpy(s.core, p, sizeof(p));
                s.have = true;
            }
        if (!s.have)
            continue;
        outTo(s.end[0], 1, -1.0f), outTo(s.end[1], 1, 1.0f), outTo(s.end[2], 0, 1.0f), outTo(s.end[3], 0, -1.0f);
        for (int k = 0; k < 4; ++k) {  // (on to the surface each way by itself, from a little further in; where that's round, back onto it)
            const float sx = k & 1 ? 1.0f : -1.0f, sy = k & 2 ? 1.0f : -1.0f;
            float a[3] = {s.corner[k][0], s.corner[k][1] - sy * 0.004f, z}, b[3] = {s.corner[k][0] - sx * 0.004f, s.corner[k][1], z};
            if (at(a) < 0.0f && at(b) < 0.0f) {
                outTo(a, 0, sx), outTo(b, 1, sy);
                float p[3] = {a[0], b[1], z};
                for (int n_ = 0; n_ < 20 && at(p) > 0.0003f; ++n_)
                    p[0] -= sx * 0.0005f, p[1] -= sy * 0.0005f;
                std::memcpy(s.corner[k], p, sizeof(p));
            }
        }
        first = first < 0 ? n : first, last = n;
    }
    // A line kept to what's inside: from its outer end back as far as it goes without leaving the gun.
    const auto keep = [&](const float* a, const float* b, float* from) {
        const float len = Apart(a, b);
        const int steps = std::max(1, static_cast<int>(len / 0.004f));
        std::memcpy(from, b, 3 * sizeof(float));
        for (int k = 1; k <= steps; ++k) {
            float p[3];
            for (int i = 0; i < 3; ++i)
                p[i] = b[i] + (a[i] - b[i]) * static_cast<float>(k) / static_cast<float>(steps);
            if (at(p) > 0.0012f)
                break;
            std::memcpy(from, p, sizeof(p));
        }
    };
    std::memcpy(out.middle, g.grip, sizeof(out.middle));
    // What its hull has and the field hasn't (first: there's only room for so many lines).
    int extra = 0;
    for (int i = 0; i < g.hullPoints && g.hull && extra < (first < 0 ? 40 : 22); ++i) {
        const float* h = g.hull[i];
        float d = 0.0f;
        if (!Fine(h, 3) || (first >= 0 && field(h, d) && d < 0.004f))
            continue;
        const bool low = h[1] < g.bore - 0.13f && h[2] > g.grip[2] + 0.03f, back = h[2] < g.grip[2] - 0.12f;
        float in[3] = {0.0f, g.bore, h[2]}, from[3];
        if (back)
            in[1] = h[1], in[2] = h[2] + 0.08f;
        const float len = Apart(in, h), by = std::fmin(1.0f, 0.06f / std::fmax(len, 1e-4f));
        for (int k = 0; k < 3; ++k)
            from[k] = h[k] + (in[k] - h[k]) * by;
        const int part = low ? kMagazine : back ? kStock : GunPart(g, h[1], h[2], h[1] > g.bore ? 1 : 0);
        out.Add(from, h, part, true), out.Add(h, part, true);
        // (Two of its corners in a line along it: what lies between them, a launcher's tube.)
        for (int j = 0; j < i; ++j)
            if (const float* o = g.hull[j]; std::fabs(o[0] - h[0]) < 0.004f && std::fabs(o[1] - h[1]) < 0.012f && h[1] < g.bore - 0.05f && std::fabs(o[2] - h[2]) > 0.05f && std::fabs(o[2] - h[2]) < 0.35f &&
                                      !((first >= 0 && field(o, d) && d < 0.004f))) {
                const bool on = std::fabs(o[2] - g.grip[2]) < std::fabs(h[2] - g.grip[2]);
                out.Add(on ? o : h, on ? h : o, part, true);
                float mid[3];
                for (int k = 1; k < 4; ++k) {
                    for (int c = 0; c < 3; ++c)
                        mid[c] = o[c] + (h[c] - o[c]) * 0.25f * static_cast<float>(k);
                    out.Add(mid, part, true);
                }
            }
        ++extra;
    }
    if (first >= 0) {
        float nearest = FLT_MAX;
        for (int k = first; k <= last; ++k)
            if (s_slice[k].have && std::fabs(s_slice[k].z - g.grip[2]) < nearest)
                nearest = std::fabs(s_slice[k].z - g.grip[2]), std::memcpy(out.middle, s_slice[k].core, sizeof(out.middle));
        // Its places: each slice's four corners, and at its ends those of the end itself.
        for (int k = first; k <= last; ++k)
            for (int c = 0; c < 4 && s_slice[k].have; ++c) {
                float p[3];
                std::memcpy(p, s_slice[k].corner[c], sizeof(p));
                const bool front = k == last || !s_slice[k + 1].have || (c & 2 ? 1.0f : -1.0f) * (p[1] - s_slice[k + 1].corner[c][1]) > 0.006f;
                const bool behind = k == first || !s_slice[k - 1].have || (c & 2 ? 1.0f : -1.0f) * (p[1] - s_slice[k - 1].corner[c][1]) > 0.006f;
                if (front != behind) {  // (what ends between two slices ends where the field says)
                    float in[3] = {p[0] - (c & 1 ? 0.001f : -0.001f), p[1] - (c & 2 ? 0.001f : -0.001f), p[2]};
                    outTo(in, 2, front ? 1.0f : -1.0f);
                    p[2] = in[2];
                }
                out.Add(p, GunPart(g, p[1], p[2], c & 2 ? 1 : 0));
            }
        AddCorners(out, [&](const Spot& s, float* from) {
            const int k = std::clamp(static_cast<int>((s.at[2] - g.lo[2]) / kSlice + 0.5f), first, last);
            float core[3];
            std::memcpy(core, s_slice[k].have ? s_slice[k].core : s.at, sizeof(core));
            const float len = Apart(core, s.at), by = std::fmin(1.0f, 0.06f / std::fmax(len, 1e-4f));
            for (int i = 0; i < 3; ++i)
                core[i] = s.at[i] + (core[i] - s.at[i]) * by;
            keep(core, s.at, from);
        }, 20);
        // Its two ends, along it.
        for (const int k : {last, first}) {
            const Slice& s = s_slice[k];
            const float sign = k == last ? 1.0f : -1.0f;
            float tip[3], back[3], from[3];
            std::memcpy(tip, s.core, sizeof(tip)), outTo(tip, 2, sign);
            std::memcpy(back, tip, sizeof(back)), back[2] -= sign * 0.10f;
            keep(back, tip, from);
            out.Add(from, tip, GunPart(g, tip[1], tip[2], 1));
            out.Add(tip, GunPart(g, tip[1], tip[2], 1));
        }
        // What stands out under it and over it: its front and its back (a launcher's, a magazine's, a sight's).
        for (int k = first; k < last && out.lines < 32; ++k) {
            const Slice &p = s_slice[k], &q = s_slice[k + 1];
            if (!p.have || !q.have)
                continue;
            for (int way = 0; way < 2; ++way) {
                const float up = way ? 1.0f : -1.0f, step = up * (q.end[way][1] - p.end[way][1]);
                if (std::fabs(step) < 0.015f)
                    continue;
                const Slice& s = step > 0.0f ? q : p;
                const float sign = step > 0.0f ? -1.0f : 1.0f;
                for (const float in : {0.006f}) {  // (by its edge, and in the midst of what stands out)
                    float tip[3], back[3], from[3];
                    std::memcpy(tip, s.end[way], sizeof(tip));
                    tip[1] -= up * (in < 0.1f ? in : std::fabs(step) * in);
                    if (!(at(tip) < 0.0f))
                        continue;
                    outTo(tip, 2, sign);
                    std::memcpy(back, tip, sizeof(back)), back[2] -= sign * 0.05f;
                    keep(back, tip, from);
                    out.Add(from, tip, GunPart(g, tip[1], tip[2], way));
                    out.Add(tip, GunPart(g, tip[1], tip[2], way));
                }
            }
        }
        // Along it, from slice to slice as far as a straight line stays inside, the end nearer the hand first.
        static constexpr int kAlongMost[4] = {6, 4, 3, 3};
        for (int way = 0; way < 4; ++way) {
            int made = 0;
            for (int i = first; i < last && made < kAlongMost[way];) {
                int best = i;
                for (int j = i + 1; s_slice[i].have && j <= last && s_slice[j].have; ++j) {
                    float from[3];
                    const float *a = s_slice[j].end[way], *b = s_slice[i].end[way];
                    keep(a, b, from);
                    if (Apart(from, a) > 0.002f)
                        break;
                    best = j;
                }
                if (best > i + 2) {
                    const bool on = std::fabs(s_slice[i].z - g.grip[2]) < std::fabs(s_slice[best].z - g.grip[2]);
                    const float *a = s_slice[on ? i : best].end[way], *b = s_slice[on ? best : i].end[way];
                    out.Add(a, b, GunPart(g, b[1], 0.5f * (a[2] + b[2]), way)), ++made;
                }
                i = best > i ? best : i + 1;
            }
        }
        // From its middle out, every so many slices.
        const int slices = last - first + 1;
        static constexpr int kOut[4] = {8, 4, 4, 4};
        for (int way = 0; way < 4; ++way)
            for (int k = 0; k < kOut[way]; ++k) {
                const Slice& s = s_slice[first + std::min(slices - 1, (2 * k + 1) * slices / (2 * kOut[way]))];
                float from[3];
                if (!s.have)
                    continue;
                float core[3];
                const float inward = way == 0 || way == 3 ? 1.0f : -1.0f;
                std::memcpy(core, s.end[way], sizeof(core)), core[way < 2 ? 1 : 0] += inward * 0.06f;
                keep(core, s.end[way], from);
                out.Add(from, s.end[way], GunPart(g, s.end[way][1], s.z, way));
            }
    }
    // Through its skin a few millimetres under it, every which way, from where that comes out to where it comes out again (always the same ones for the same gun).
    uint32_t dice = 12345;
    const auto any = [&](float lo, float hi) {
        dice = dice * 1664525u + 1013904223u;
        return lo + (hi - lo) * static_cast<float>(dice >> 8) / 16777216.0f;
    };
    for (int k = 0; k < 60000 && out.more < Shape::kMore && first >= 0; ++k) {
        const Slice& sl = s_slice[std::min(static_cast<int>(any(static_cast<float>(first), static_cast<float>(last + 1))), last)];
        const float p[3] = {any(sl.end[3][0], sl.end[2][0]), any(sl.end[0][1], sl.end[1][1]), sl.z};
        if (!sl.have)
            continue;
        if (const float d = at(p); !(d < -0.001f) || d < -0.006f)
            continue;
        // (Along its skin there, so it stays that far under it for a good way.)
        float way[3] = {any(-1.0f, 1.0f), any(-1.0f, 1.0f), any(-1.0f, 1.0f)}, end[2][3], out_[3];
        for (int i = 0; i < 3; ++i) {
            float q[3] = {p[0], p[1], p[2]};
            q[i] += 0.0005f;
            const float more = at(q);
            q[i] -= 0.001f;
            out_[i] = more - at(q);
        }
        if (const float n_ = Dot(out_, out_); n_ > 0.0f) {
            const float by = Dot(way, out_) / n_;
            for (int i = 0; i < 3; ++i)
                way[i] -= out_[i] * by;
        }
        const float len = Length(way);
        if (len < 0.2f)
            continue;
        for (int e = 0; e < 2; ++e) {
            std::memcpy(end[e], p, sizeof(p));
            for (int n_ = 0; n_ < 60; ++n_) {
                float q[3];
                for (int i = 0; i < 3; ++i)
                    q[i] = end[e][i] + (e ? -0.002f : 0.002f) * way[i] / len;
                if (at(q) > 0.0f)
                    break;
                std::memcpy(end[e], q, sizeof(q));
            }
        }
        if (Apart(end[0], end[1]) < 0.03f)
            continue;
        const int on = Apart(end[0], g.grip) < Apart(end[1], g.grip) ? 0 : 1;  // (the end nearer the hand first, as all of them)
        Line& l = out.other[out.more++];
        std::memcpy(l.a, end[on], sizeof(l.a)), std::memcpy(l.b, end[1 - on], sizeof(l.b)), l.part = static_cast<uint8_t>(GunPart(g, p[1], p[2], p[1] > g.bore ? 1 : 0)), l.rough = false;
    }
    return out.lines > 0;
}

// ---- A glove's ----
// Its places in the gloves' bind space, posed: joints (each finger's from the palm out, then its tip), pads (the skin's, each its finger's or the palm's -1), the wrist and a place on toward the elbow.
struct GloveFrom {
    bool haveFingers = false;
    float joint[5][4][3] = {};
    const float (*skin)[3] = nullptr;
    const int8_t* finger = nullptr;
    int skins = 0;
    float down[3] = {}, palm[3] = {};         // out of the palm; its face's middle
    float wrist[3] = {}, elbowWay[3] = {};    // (elbowWay: unit, from the wrist up the forearm)
};
inline void MakeGlove(const GloveFrom& g, Shape& out) {
    out.lines = out.spots = 0;
    for (int i = 0; i < 3; ++i)
        out.middle[i] = g.haveFingers ? g.palm[i] - g.down[i] * 0.018f : g.wrist[i];
    if (g.haveFingers) {
        for (int f = 0; f < 5; ++f) {
            const int part = kThumb + f;
            out.Add(g.joint[f][0], g.joint[f][1], part), out.Add(g.joint[f][1], g.joint[f][2], part), out.Add(g.joint[f][2], g.joint[f][3], part);
            if (f)
                out.Add(out.middle, g.joint[f][0], kPalm);
        }
        out.Add(g.wrist, out.middle, kPalm);
        // Out to the skin: where a flat face meets it first, whichever way it lies, the palm's middle, and each finger's pads.
        for (int k = 0; k < g.skins; ++k)
            out.Add(g.skin[k], g.finger[k] < 0 ? kPalm : kThumb + g.finger[k]);
        const auto bone = [&](const float* p, int part, float* from) {
            if (part == kPalm) {
                const float off = (p[0] - g.palm[0]) * g.down[0] + (p[1] - g.palm[1]) * g.down[1] + (p[2] - g.palm[2]) * g.down[2] + 0.018f;
                for (int i = 0; i < 3; ++i)
                    from[i] = p[i] - g.down[i] * off, from[i] += (out.middle[i] - from[i]) * 0.25f;
                return;
            }
            float least = FLT_MAX;
            for (int j = 0; j < 3; ++j)
                for (const float t : {0.1f, 0.5f, 0.9f}) {
                    float q[3];
                    for (int i = 0; i < 3; ++i)
                        q[i] = g.joint[part - kThumb][j][i] + (g.joint[part - kThumb][j + 1][i] - g.joint[part - kThumb][j][i]) * t;
                    if (const float d = Apart(q, p); d < least)
                        least = d, std::memcpy(from, q, sizeof(q));
                }
        };
        AddCorners(out, [&](const Spot& s, float* from) { bone(s.at, s.part, from); }, 16);
        float from[3];
        for (int i = 0; i < 3; ++i)
            from[i] = g.palm[i] - g.down[i] * 0.018f;
        out.Add(from, g.palm, kPalm);
        for (int f = 0; f < 5; ++f) {
            int best = -1;
            float most = -FLT_MAX;
            for (int k = 0; k < g.skins; ++k)
                if (g.finger[k] == f && Apart(g.skin[k], g.joint[f][3]) < 0.022f)
                    if (const float d = Dot(g.skin[k], g.down); d > most)
                        most = d, best = k;
            if (best >= 0)
                bone(g.skin[best], kThumb + f, from), out.Add(from, g.skin[best], kThumb + f);
        }
    }
    // The wrist and the forearm's first ten centimetres: a round of 2.5 cm, by half a centimetre.
    if (Length(g.elbowWay) > 0.5f) {
        float side[3] = {g.elbowWay[1], -g.elbowWay[0], 0.0f};
        if (Length(side) < 0.2f)
            side[0] = 0.0f, side[1] = g.elbowWay[2], side[2] = -g.elbowWay[1];
        const float n = Length(side);
        float up[3];
        for (float& s : side)
            s /= n;
        up[0] = g.elbowWay[1] * side[2] - g.elbowWay[2] * side[1], up[1] = g.elbowWay[2] * side[0] - g.elbowWay[0] * side[2], up[2] = g.elbowWay[0] * side[1] - g.elbowWay[1] * side[0];
        float end[3];
        for (int i = 0; i < 3; ++i)
            end[i] = g.wrist[i] + g.elbowWay[i] * 0.10f;
        out.Add(end, g.wrist, kForearm, true);
        for (int k = 0; k < 4; ++k) {
            float at[3], from[3];
            const float* w = k < 2 ? side : up;
            const float sign = k & 1 ? -0.025f : 0.025f;
            for (int i = 0; i < 3; ++i)
                from[i] = g.wrist[i] + g.elbowWay[i] * (k < 2 ? 0.02f : 0.06f), at[i] = from[i] + w[i] * sign;
            out.Add(from, at, k < 2 ? kWristPart : kForearm, true), out.Add(at, k < 2 ? kWristPart : kForearm, true);
        }
    }
}

// ---- How deep ----
struct Cut {
    float depth = 0.0f;       // m (0: in nothing)
    float past = 0.0f;        // m: its end so far behind the face it went in by
    uint8_t part = 0, rough = 0, through = 0;
    Hit face;                 // the face it's nearest out by
    float at[3] = {};         // its deepest place (the world)
    bool Counts() const { return depth > (rough ? kInRough : kIn); }
};

namespace detail {
struct Stretch {
    float s1[3], s2[3];  // inside from here to here
    Hit in;
    float depth, past;
    Hit face;
    uint8_t part, rough, through;
};
inline float Behind(const Hit& f, const float* p) {
    return (f.point[0] - p[0]) * f.normal[0] + (f.point[1] - p[1]) * f.normal[1] + (f.point[2] - p[2]) * f.normal[2];
}
inline float Behind(const Hit& f, const Stretch& s) { return std::fmax(Behind(f, s.s1), Behind(f, s.s2)); }
inline void Between(const float* a, const float* b, float t, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = a[i] + (b[i] - a[i]) * t;
}
}  // namespace detail

// The deepest any of it is in anything, as it stands at pose (its space -> the world). eye: a place in the open (null: not asked whether all of it is inside). false: a ray couldn't be cast, what
// was found till then is in out. half: a line that began inside something and comes out of it meets nothing on its way out, so each is asked from one end in this
// picture and from the other in the next (0, 1: which), from both (2), or only on its way out (-1); and as soon as anything has been met all of them from both.
inline bool CutOf(const Shape& shape, const float* pose, const float* eye, Caster& world, Cut& out, uint32_t skip = 0, int half = -1, uint32_t turn_ = 0, int* held = nullptr) {
    using namespace detail;
    constexpr int kMost = 24;
    Stretch found[kMost];
    int n = 0;
    bool whole = true;
    float normals[8][3];
    int ways = 0;
    const auto way = [&](const float* w) {
        for (int k = 0; k < ways; ++k)
            if (Dot(normals[k], w) > 0.97f)
                return;
        if (ways < 8)
            std::memcpy(normals[ways++], w, 3 * sizeof(float));
    };
    out = Cut{};
    // (in, back: what the line met on its way out, and from its other end.)
    const auto look = [&](const float* A, const float* B, int part, bool rough, const Hit& in, const Hit& back) {
        if (n + 1 >= kMost)
            return true;
        way(in.normal);
        float s2[3];
        bool through = false;
        std::memcpy(s2, B, sizeof(s2));
        if (Apart(in.point, B) > 0.0005f) {
            // (Met at the very same place from both sides: a sheet, and what's behind it is inside.)
            if (back.hit && Apart(back.point, A) > Apart(in.point, A) + 0.0005f)
                std::memcpy(s2, back.point, sizeof(s2)), through = true, way(back.normal);
        }
        const auto add = [&](const Hit& f, const float* to, bool thru, const Hit* last) {
            Stretch& s = found[n++];
            std::memcpy(s.s1, f.point, sizeof(s.s1)), std::memcpy(s.s2, to, sizeof(s.s2));
            s.in = s.face = f;
            s.depth = Behind(f, s), s.past = std::fmax(Behind(f, B), 0.0f);
            s.part = static_cast<uint8_t>(part), s.rough = rough, s.through = thru;
            if (last && Behind(*last, s) < s.depth)
                s.depth = Behind(*last, s), s.face = *last;
        };
        // Two things with air between them, one after the other: where the first ends, where the next begins.
        if (Apart(in.point, s2) > 0.05f) {
            float m[3];
            Between(in.point, s2, 0.5f, m);
            Hit end, next;
            if (!world.Cast(m, A, end))
                return false;
            if (end.hit && Apart(end.point, A) > Apart(in.point, A) + 0.0005f) {
                way(end.normal);
                add(in, end.point, true, &end);
                if (!world.Cast(m, B, next))
                    return false;
                if (next.hit)
                    way(next.normal), add(next, s2, through, through ? &back : nullptr);
                return true;
            }
        }
        add(in, s2, through, through ? &back : nullptr);
        return true;
    };
    // This picture's of those across it (turn_: the how manieth picture it is), and the one that met something last (held).
    Line list[Shape::kLines + Shape::kTurn + 1];
    int which[Shape::kTurn + 1], lines = shape.lines;
    std::memcpy(list, shape.line, sizeof(Line) * static_cast<size_t>(lines));
    if (held && *held >= 0 && *held < shape.more)
        which[lines - shape.lines] = *held, list[lines++] = shape.other[*held];
    for (int k = 0; k < Shape::kTurn && k < shape.more; ++k) {
        const int o = static_cast<int>((turn_ * Shape::kTurn + static_cast<uint32_t>(k)) % static_cast<uint32_t>(shape.more));
        which[lines - shape.lines] = o, list[lines++] = shape.other[o];
    }
    if (held)
        *held = -1;
    // Each asked from one of its ends, the other the next time (half; a few of its own from both): with nothing met that's all.
    struct Ends {
        float a[3], b[3];
        Hit out, back;
        bool asked = false, askedBack = false;
    };
    static thread_local Ends s_of[Shape::kLines + Shape::kTurn + 1];
    bool met = false;
    for (int k = 0; k < lines && whole; ++k) {
        const Line& l = list[k];
        Ends& e = s_of[k];
        e.asked = e.askedBack = false, e.out = e.back = Hit{};
        if (skip >> l.part & 1)
            continue;
        Place(pose, l.a, e.a), Place(pose, l.b, e.b);
        const bool both = half == 2 || (half >= 0 && k >= shape.lines), back = !both && half >= 0 && (k & 1) != half;
        if (!back)
            whole = world.Cast(e.a, e.b, e.out), e.asked = true;
        if (whole && (both || back))
            whole = world.Cast(e.b, e.a, e.back), e.askedBack = true;
        met |= e.out.hit || e.back.hit;
        if (held && k >= shape.lines && *held < 0 && (e.out.hit || e.back.hit))
            *held = which[k - shape.lines];
    }
    // Something of it's in something: all of them from both, and what each is in.
    for (int k = 0; k < lines && whole && met && n < kMost; ++k) {
        const Line& l = list[k];
        Ends& e = s_of[k];
        if (skip >> l.part & 1)
            continue;
        if (!e.asked)
            whole = world.Cast(e.a, e.b, e.out);
        if (whole && !e.askedBack)
            whole = world.Cast(e.b, e.a, e.back);
        if (!whole)
            break;
        if (e.out.hit) {
            whole = look(e.a, e.b, l.part, l.rough, e.out, e.back);
        } else if (e.back.hit) {  // (it began inside and came out)
            Stretch& s = found[n++];
            std::memcpy(s.s1, e.a, sizeof(s.s1)), std::memcpy(s.s2, e.back.point, sizeof(s.s2));
            s.in = s.face = e.back, s.depth = s.past = Behind(e.back, e.a), s.part = l.part, s.rough = l.rough, s.through = 0;
            way(e.back.normal);
        }
    }
    // All of it in something: from the eye to its middle and back.
    if (eye && whole) {
        float m[3];
        Place(pose, shape.middle, m);
        Hit in, back;
        whole = Apart(eye, m) < 0.05f || (world.Cast(eye, m, in) && (!in.hit || world.Cast(m, eye, back)));
        if (whole && in.hit && !(back.hit && Apart(back.point, eye) > Apart(in.point, eye) + 0.0005f) && n < kMost) {
            Stretch& s = found[n++];
            std::memcpy(s.s1, m, sizeof(m)), std::memcpy(s.s2, m, sizeof(m));
            s.in = s.face = in, s.depth = s.past = Behind(in, m), s.part = shape.lines ? shape.line[0].part : 0, s.rough = s.through = 0;
            way(in.normal);
        }
    }
    if (!n)
        return whole;
    // The ways out: every face met so far, straight up, and across the thing itself.
    const float up[3] = {0.0f, 1.0f, 0.0f}, x[3] = {pose[0], pose[4], pose[8]}, xBack[3] = {-pose[0], -pose[4], -pose[8]}, y[3] = {pose[1], pose[5], pose[9]};
    way(up), way(x), way(xBack), way(y);
    // The deepest first, each looked at from outside along every way: what's left is the deepest when no other could be deeper.
    std::sort(found, found + n, [](const Stretch& a, const Stretch& b) { return a.depth > b.depth; });
    bool done[kMost] = {};
    int best = -1;
    for (int turn = 0; turn < 12 && whole; ++turn) {
        int k = -1;
        for (int i = 0; i < n; ++i)
            if (!done[i] && (k < 0 || found[i].depth > found[k].depth))
                k = i;
        if (k < 0 || (best >= 0 && found[k].depth <= found[best].depth + 0.0005f))
            break;
        done[k] = true;
        Stretch& s = found[k];
        for (int w = 0; w < ways && whole && s.depth > 0.001f; ++w)
            for (const float t : {0.5f, 0.98f}) {
                if (t > 0.9f && Apart(s.s1, s.s2) < 0.03f)
                    continue;
                float q[3], from[3];
                Between(s.s1, s.s2, t, q);
                const float reach = std::fmin(s.depth + 0.02f, 1.0f);
                for (int i = 0; i < 3; ++i)
                    from[i] = q[i] + normals[w][i] * reach;
                Hit f;
                if (!(whole = world.Cast(from, q, f)))
                    break;
                if (f.hit)
                    if (const float d = std::fmax(Behind(f, s), 0.0f); d < s.depth)
                        s.depth = d, s.face = f;
            }
        if (best < 0 || s.depth > found[best].depth)
            best = k;
    }
    // (Those not looked at have only their first, coarse number: they never count for more than the deepest that was. None was, the time up: the least of them.)
    if (best < 0) {
        best = 0;
        for (int k = 1; k < n; ++k)
            if (found[k].depth > (found[k].rough ? kInRough : kIn) && found[k].depth < found[best].depth)
                best = k;
    }
    const Stretch& s = found[best];
    float past = s.past;
    for (int k = 0; k < shape.spots && s.through; ++k) {  // (the furthest any of it by there has gone past that face)
        float p[3];
        Place(pose, shape.spot[k].at, p);
        const float d = Behind(s.in, p), apart = Apart(p, s.in.point);
        if (d > past && apart * apart - d * d < 0.08f * 0.08f)
            past = d;
    }
    out.depth = std::fmax(s.depth, 0.0f), out.past = past, out.part = s.part, out.rough = s.rough, out.through = s.through, out.face = s.face;
    std::memcpy(out.at, Behind(s.face, s.s1) > Behind(s.face, s.s2) ? s.s1 : s.s2, sizeof(out.at));
    // The deepest place of all near by behind that very face, seen there by a ray of its own.
    if (whole && !s.through && s.depth > 0.0f) {
        int deepest = -1;
        float most = s.depth + 0.0003f, place[3];
        for (int k = 0; k < shape.spots; ++k) {
            float p[3];
            Place(pose, shape.spot[k].at, p);
            const float d = Behind(s.face, p);
            if (!(skip >> shape.spot[k].part & 1) && d > most && d < s.depth + 0.03f && Apart(p, out.at) < 0.08f)
                most = d, deepest = k, std::memcpy(place, p, sizeof(p));
        }
        if (deepest >= 0) {
            float from[3];
            for (int i = 0; i < 3; ++i)
                from[i] = place[i] + s.face.normal[i] * (most + 0.01f);
            Hit f;
            whole = world.Cast(from, place, f);
            if (whole && f.hit && Dot(f.normal, s.face.normal) > 0.98f && std::fabs(Behind(f, place) - most) < 0.002f)
                out.depth = Behind(f, place), out.face = f, out.part = shape.spot[deepest].part, out.rough = shape.spot[deepest].rough, std::memcpy(out.at, place, sizeof(place));
        }
    }
    return whole;
}

// ---- How far off ----
// It's held out of a face the hands have it deep in (CutOf at `wanted` said so): how far it could still go toward them before anything stopped it, out of that thing's face (m). -1: not told.
// deepAt: where it's deepest as the hands have it: its places round there are asked first (what goes first that way may be beside the thing: a grip, a stock, by a table's edge).
inline float GapOf(const Shape& shape, const float* drawn, const float* wanted, Caster& world, Hit& face, uint32_t skip = 0, const float* deepAt = nullptr) {
    constexpr int kMost = 14;
    // Its places that go first that way, not all of one corner.
    float a[3], b[3], way[3];
    Place(drawn, shape.middle, a), Place(wanted, shape.middle, b);
    for (int i = 0; i < 3; ++i)
        way[i] = b[i] - a[i];
    const float went = Length(way);
    if (!(went > 0.002f))
        return -1.0f;
    static thread_local float s_at[Shape::kSpots][3];
    static thread_local bool s_out[Shape::kSpots];
    for (int k = 0; k < shape.spots; ++k)
        Place(drawn, shape.spot[k].at, s_at[k]), s_out[k] = skip >> shape.spot[k].part & 1;
    float least = -1.0f;
    const auto look = [&](int k) {
        float q[3], from[3], to[3];
        Place(wanted, shape.spot[k].at, q);
        const float* p = s_at[k];
        const float len = Apart(p, q);
        if (!(len > 0.002f))
            return true;
        for (int c = 0; c < 3; ++c) {
            const float w = (q[c] - p[c]) / len;
            from[c] = p[c] - w * 0.01f, to[c] = q[c] + w * 0.01f;  // (from a centimetre before it: in the thing already is no gap)
        }
        Hit f;
        if (!world.Cast(from, to, f))
            return false;
        const float gap = f.hit ? std::fmax(-detail::Behind(f, p), 0.0f) : FLT_MAX;
        if (f.hit && (least < 0.0f || gap < least))
            least = gap, face = f;
        return true;
    };
    for (int turn = 0; turn < kMost; ++turn) {
        int best = -1;
        float far_ = -FLT_MAX;
        for (int k = 0; k < shape.spots; ++k) {
            if (s_out[k])
                continue;
            float d = Dot(s_at[k], way);
            if (deepAt && turn < 4) {
                float q[3];
                Place(wanted, shape.spot[k].at, q);
                d = -Apart(q, deepAt);
            }
            if (d > far_)
                far_ = d, best = k;
        }
        if (best < 0)
            break;
        for (int k = 0; k < shape.spots; ++k)
            s_out[k] = s_out[k] || Apart(s_at[k], s_at[best]) < 0.03f;
        if (!look(best))
            return least;
    }
    // (Then the nearest of all to the face that was, by a ray of its own.)
    for (int turn = 0; turn < 2 && least > 0.001f; ++turn) {
        int best = -1;
        float off = least - 0.0005f;
        for (int k = 0; k < shape.spots; ++k)
            if (const float d = -detail::Behind(face, s_at[k]); !(skip >> shape.spot[k].part & 1) && d >= 0.0f && d < off && Apart(s_at[k], face.point) < 0.25f)
                off = d, best = k;
        if (best < 0 || !look(best))
            break;
    }
    return least;
}

// Whether it touches anything that way: so much further toward the hands (turned as it's drawn) and it's in something. What the few places GapOf asks have no word of: a gun that lies on one thing
// and is pressed at another behind it hovers over neither. (world's over: nothing told.)
inline bool Touches(const Shape& shape, const float* drawn, const float* wanted, float by, Caster& world, uint32_t skip) {
    float a[3], b[3], on[12];
    Place(drawn, shape.middle, a), Place(wanted, shape.middle, b);
    const float len = Apart(a, b);
    std::memcpy(on, drawn, sizeof(on));
    for (int i = 0; i < 3 && len > 0.001f; ++i)
        on[i * 4 + 3] += (b[i] - a[i]) / len * std::fmin(by, len);
    const int across = std::min(shape.more, 32);
    for (int k = 0; k < shape.lines + across; ++k) {
        const Line& l = k < shape.lines ? shape.line[k] : shape.other[(k - shape.lines) * (shape.more / across)];
        if (skip >> l.part & 1)
            continue;
        Hit f;
        Place(on, l.a, a), Place(on, l.b, b);
        if (!world.Cast(a, b, f))
            return false;
        if (f.hit && detail::Behind(f, b) > 0.0008f)
            return true;
    }
    return false;
}

// The way from where it's drawn to where the hands have it: nothing in it.
inline bool WayFree(const Shape& shape, const float* drawn, const float* wanted, Caster& world) {
    const int step = std::max(1, shape.spots / 9);
    for (int k = step / 2; k < shape.spots; k += step) {
        float p[3], q[3];
        Place(drawn, shape.spot[k].at, p), Place(wanted, shape.spot[k].at, q);
        Hit f, g;
        if (Apart(p, q) > 0.004f && (!world.Cast(p, q, f) || f.hit || !world.Cast(q, p, g) || g.hit))
            return false;
    }
    return shape.spots > 0;
}

// Something its rays go through all the same stands in that way, and the rules hold it off that: no hanging back, no air.
inline bool HeldByOther(const Shape& shape, const float* drawn, const float* wanted, Caster& world) {
    // (The five that go first that way, not all of one corner, then some of all of it.)
    int ask[14], asks = 0;
    float from[3], to[3], way[3];
    Place(drawn, shape.middle, from), Place(wanted, shape.middle, to);
    for (int i = 0; i < 3; ++i)
        way[i] = to[i] - from[i];
    for (; asks < 5; ++asks) {
        int best = -1;
        float far_ = -FLT_MAX;
        for (int k = 0; k < shape.spots; ++k) {
            float p[3];
            Place(drawn, shape.spot[k].at, p);
            bool new_ = Dot(p, way) > far_;
            for (int j = 0; j < asks && new_; ++j)
                new_ = Apart(shape.spot[ask[j]].at, shape.spot[k].at) > 0.03f;
            if (new_)
                far_ = Dot(p, way), best = k;
        }
        if (best < 0)
            break;
        ask[asks] = best;
    }
    const int step = std::max(1, shape.spots / 9);
    for (int k = step / 2; k < shape.spots && asks < 14; k += step)
        ask[asks++] = k;
    for (int n = 0; n < asks; ++n) {
        const int k = ask[n];
        float p[3], q[3];
        Place(drawn, shape.spot[k].at, p), Place(wanted, shape.spot[k].at, q);
        const float len = Apart(p, q);
        if (!(len > 0.002f))
            continue;
        for (int i = 0; i < 3; ++i) {  // (from 3 cm before it: the rules keep a few off a man)
            const float w = (q[i] - p[i]) / len;
            p[i] -= w * 0.03f, q[i] += w * 0.03f;
        }
        Hit f;
        if (!world.Other(p, q, f))
            return false;
        if (f.hit)
            return true;
    }
    return false;
}

// ---- One picture ----
struct Job {
    uint32_t serial = 0;
    int begins = 0;                       // which of the three is looked at first (another each time: when the time's up it's never always the same one that isn't)
    uint32_t turn[kThings] = {};          // of each how many times it's been looked at: which of its changing lines, from which end
    int held[kThings] = {-1, -1, -1};     // ... the line across it that met something the last time
    uint32_t self = 0;                    // the player's own body, that no ray stops at
    float eye[3] = {};
    struct One {
        bool have = false;
        uint32_t skip = 0;                      // parts left out (a bit each): a magazine that's in the hand, not in the gun
        Shape shape;
        float drawn[12] = {}, wanted[12] = {};  // its space -> the world
        float off = 0.0f;                       // m: how far the two are apart
    } of[kThings];
};
struct Found {
    uint32_t serial = 0;
    bool done = false;                    // every ray of it was cast
    int rays = 0, steps = 1;
    float micros = 0.0f, most = 0.0f;     // (most: in one step)
    int held[kThings] = {-1, -1, -1};
    struct One {
        bool judged = false;              // its cuts, to the end
        bool asked = false, other = false;  // whether it hovers or hangs back was looked at too; held by what only the rules know
        Cut cut, deep;                    // as drawn; as the hands have it (only when it's held off them)
        float gap = -1.0f;
        Hit gapFace;
        bool free = false;                // the way back into the hands
    } of[kThings];
};
inline void Look(const Job& job, Again& world, Found& out) {
    out = Found{};
    out.serial = job.serial;
    std::memcpy(out.held, job.held, sizeof(out.held));
    // (What's drawn first, all three; then what's held out.)
    for (int n = 0, t = job.begins; n < kThings && !world.over; ++n, t = (t + 1) % kThings)
        if (const Job::One& q = job.of[t]; q.have)
            out.of[t].judged = CutOf(q.shape, q.drawn, job.eye, world, out.of[t].cut, q.skip, static_cast<int>(job.turn[t] & 1), job.turn[t], &out.held[t]);
    for (int n = 0, t = job.begins; n < kThings && !world.over; ++n, t = (t + 1) % kThings) {
        const Job::One& q = job.of[t];
        Found::One& o = out.of[t];
        if (!q.have)
            continue;
        if (q.off > 0.004f && !CutOf(q.shape, q.wanted, job.eye, world, o.deep, q.skip)) {
            o.deep = Cut{};
            break;
        }
        if (o.deep.depth > kHeldOut) {
            o.gap = GapOf(q.shape, q.drawn, q.wanted, world, o.gapFace, q.skip, o.deep.at);
            if (const float most = t == kGun ? kGapGun : kGapHand; o.gap > most && !world.over) {
                if (o.cut.depth > 0.0008f || Touches(q.shape, q.drawn, q.wanted, most + 0.002f, world, q.skip))
                    o.gap = 0.0f;
                else if (!world.over)
                    o.other = HeldByOther(q.shape, q.drawn, q.wanted, world);
            }
        } else if (q.off > kLagOff && !(o.deep.depth > 0.0005f)) {
            o.free = WayFree(q.shape, q.drawn, q.wanted, world);
            if (o.free && !world.over)
                o.other = HeldByOther(q.shape, q.drawn, q.wanted, world);
        }
        if (o.other)
            o.free = false, o.gap = -1.0f;
        if (world.over)
            o.free = false, o.gap = -1.0f;
        else
            o.asked = true;
    }
    out.done = !world.over;
}

// ---- From picture to picture ----
// Turned back and forth: how often it changed its way by more than kShake.
struct Turns {
    static constexpr int kKept = 8;
    bool have = false, going = false;
    float end[3] = {}, way[3] = {};
    double at[kKept] = {};
    int next = 0;
    void Step(double now, const float* p) {
        if (!have) {
            *this = Turns{};
            have = true;
            std::memcpy(end, p, sizeof(end));
            return;
        }
        float d[3] = {p[0] - end[0], p[1] - end[1], p[2] - end[2]};
        const float len = Length(d);
        if (!going) {
            if (len > kShake) {
                going = true;
                for (int i = 0; i < 3; ++i)
                    way[i] = d[i] / len, end[i] = p[i];
            }
            return;
        }
        const float on = Dot(d, way);
        if (on >= 0.0f) {
            std::memcpy(end, p, sizeof(end));
            if (on > 0.0005f)
                for (int i = 0; i < 3; ++i)
                    way[i] = 0.7f * way[i] + 0.3f * d[i] / len;
            if (const float n = Length(way); n > 0.1f)
                for (float& w : way)
                    w /= n;
        } else if (-on > kShake) {
            at[next] = now, next = (next + 1) % kKept;
            for (int i = 0; i < 3; ++i)
                way[i] = d[i] / len, end[i] = p[i];
        }
    }
    int Within(double now, double seconds) const {
        int n = 0;
        for (const double t : at)
            n += t > 0.0 && now - t <= seconds;
        return n;
    }
};
struct Track {
    bool have = false;
    int refs = 0;
    float drawn[2][3] = {}, wanted[2][3] = {};
    float slow[3] = {}, going[3] = {};  // where the hands have it and how that goes, smoothed over 0.06 s: what the turning back and forth is seen against, however he walks and turns
    double at = 0.0;
    Turns turns, own;
};
struct Moved {
    float step = 0.0f;    // m: how far the drawn one went this picture, at the end that went furthest
    float leap = 0.0f;    // ... beyond what the hands, the head and the room did
    float off = 0.0f;     // m: from the hands
    int turns = 0;        // changes of way within kShakeIn, his own hand's taken off
};
// drawn, wanted: two places of it each (its hand's, its far end's), the world. now, dt: seconds.
inline Moved Follow(Track& t, const float (*drawn)[3], const float (*wanted)[3], int refs, double now) {
    Moved m;
    for (int k = 0; k < refs; ++k)
        m.off = std::fmax(m.off, Apart(drawn[k], wanted[k]));
    if (t.have && t.refs == refs) {
        for (int k = 0; k < refs; ++k) {
            // (Kept where it was, gone all the way with the hand, slid along any face between: all of that lies in the round over the hand's own step.)
            const float own = Apart(wanted[k], t.wanted[k]);
            float off[3];
            for (int i = 0; i < 3; ++i)
                off[i] = (drawn[k][i] - t.drawn[k][i]) - 0.5f * (wanted[k][i] - t.wanted[k][i]);
            m.step = std::fmax(m.step, Apart(drawn[k], t.drawn[k]));
            m.leap = std::fmax(m.leap, Length(off) - 0.5f * own);
        }
    } else {
        t = Track{};
    }
    const float dt = t.have ? std::fmax(static_cast<float>(now - t.at), 1e-4f) : 1.0f, keep = t.have ? std::exp(-dt / 0.06f) : 0.0f;
    float a[3], b[3];
    for (int i = 0; i < 3; ++i) {
        const float ahead = t.have ? t.slow[i] + t.going[i] * dt : wanted[0][i], miss = wanted[0][i] - ahead;
        t.slow[i] = ahead + (1.0f - keep * keep) * miss, t.going[i] += (1.0f - keep) * (1.0f - keep) / dt * miss;
        a[i] = drawn[0][i] - t.slow[i], b[i] = wanted[0][i] - t.slow[i];
    }
    t.at = now;
    t.turns.Step(now, a), t.own.Step(now, b);
    m.turns = std::max(0, t.turns.Within(now, kShakeIn) - t.own.Within(now, kShakeIn + 0.1));
    t.have = true, t.refs = refs;
    for (int k = 0; k < refs; ++k)
        std::memcpy(t.drawn[k], drawn[k], sizeof(t.drawn[k])), std::memcpy(t.wanted[k], wanted[k], sizeof(t.wanted[k]));
    return m;
}

// ---- What it says ----
enum Kind { kSank, kGapped, kLeapt, kLagged, kShook, kOnOff, kKinds };
inline const char* KindText(int k) {
    static constexpr const char* t[] = {"in", "gap", "leap", "lag", "tremble", "on/off"};  // (on/off: a hand's leap as it goes on the gun or off it: told apart, no fault)
    return k >= 0 && k < kKinds ? t[k] : "?";
}
// One fault of one picture.
struct Fault {
    int kind = kSank, thing = kGun, part = 0;
    bool unsure = false;     // (in: the time was up before its depth was known)
    float much = 0.0f;       // m (a tremble: how often)
    float seconds = 0.0f;    // (a lag: how long already)
    uint16_t name = 0;       // the thing it's at (0: not known)
    float at[3] = {};
    double when = 0.0;       // the time of day, seconds
};
// The faults of a picture from what was found and how it moved. most: kThings * kKinds.
// onGun: a hand that's on the gun (or was half a second ago) goes where the gun goes: only its own cuts are its own.
inline int FaultsOf(const Found& f, const Moved (&m)[kThings], const float (&freeFor)[kThings], const bool (&have)[kThings], const bool (&onGun)[kThings], const float (&at)[kThings][3], Fault* out) {
    int n = 0;
    for (int t = 0; t < kThings; ++t) {
        if (!have[t])
            continue;
        const auto add = [&](int kind, float much, const float* where, int part) -> Fault& {
            Fault& q = out[n++];
            q = Fault{};
            q.kind = kind, q.thing = t, q.much = much, q.part = part;
            std::memcpy(q.at, where, sizeof(q.at));
            return q;
        };
        const Found::One& o = f.of[t];
        if (o.cut.Counts())
            add(kSank, o.cut.depth, o.cut.at, o.cut.part).unsure = !o.judged;
        if (onGun[t]) {
            if (m[t].leap > kLeap && !(have[kGun] && m[kGun].leap > kLeap))
                add(kOnOff, m[t].leap, at[t], 0);
            continue;
        }
        if (o.gap > (t == kGun ? kGapGun : kGapHand))
            add(kGapped, o.gap, o.gapFace.point, o.deep.part);
        if (m[t].leap > kLeap)
            add(kLeapt, m[t].leap, at[t], 0);
        if (freeFor[t] > kLagFor)
            add(kLagged, m[t].off, at[t], 0).seconds = freeFor[t];
        if (m[t].turns >= kShakes)
            add(kShook, static_cast<float>(m[t].turns), at[t], 0);
    }
    return n;
}
inline void Clock(double seconds, char (&out)[16]) {
    const long long ms = static_cast<long long>(seconds * 1000.0 + 0.5) % 86400000;
    std::snprintf(out, sizeof(out), "%02d:%02d:%02d.%03d", static_cast<int>(ms / 3600000), static_cast<int>(ms / 60000 % 60), static_cast<int>(ms / 1000 % 60), static_cast<int>(ms % 1000));
}

// The line: at most one a second, only when something was found, the worst of each kind of each thing.
class Talk {
public:
    void Take(const Fault& f) {
        if (f.kind == kOnOff)
            return;  // (in the summary and the file)
        One& o = of_[f.thing][f.kind];
        if (!o.pictures++ || f.much > o.worst.much)
            o.worst = f;
        any_ = true;
    }
    // name(index): the thing's.
    template <class Name>
    bool Say(double now, const Name& name, char* line, size_t size) {
        if (!any_ || (said_ > 0.0 && now >= said_ && now - said_ < 1.0))
            return false;
        said_ = now, any_ = false;
        size_t n = 0;
        const auto add = [&](const char* format, auto... args) {
            if (n + 1 < size) {
                const int w = std::snprintf(line + n, size - n, format, args...);
                n = w > 0 ? std::min(size - 1, n + static_cast<size_t>(w)) : n;
            }
        };
        bool first = true;
        for (int k = 0; k < kKinds; ++k)
            for (int t = 0; t < kThings; ++t) {
                One& o = of_[t][k];
                if (!o.pictures)
                    continue;
                add("%s%s ", first ? "Judge: " : "; ", ThingText(t));
                first = false;
                const Fault& w = o.worst;
                const double mm = static_cast<double>(w.much * 1000.0f);
                char clock[16];
                Clock(w.when, clock);
                if (k == kSank)
                    add("%.0f mm%s in '%s' (%s) for %d pictures, at %.2f %.2f %.2f, %s", mm, w.unsure ? " or so" : "", name(w.name), PartText(w.part), o.pictures, static_cast<double>(w.at[0]),
                        static_cast<double>(w.at[1]), static_cast<double>(w.at[2]), clock);
                else if (k == kGapped)
                    add("%.0f mm off '%s' it's pressed on for %d pictures, at %.2f %.2f %.2f, %s", mm, name(w.name), o.pictures, static_cast<double>(w.at[0]), static_cast<double>(w.at[1]),
                        static_cast<double>(w.at[2]), clock);
                else if (k == kLeapt)
                    add("leaps %.1f cm%s at %s", mm / 10.0, o.pictures > 1 ? ", the most of several," : "", clock);
                else if (k == kLagged)
                    add("%.1f cm behind the hand with the way free for %.2f s, till %s", mm / 10.0, static_cast<double>(w.seconds), clock);
                else
                    add("trembles, %.0f turns in 0.2 s, %s", static_cast<double>(w.much), clock);
                o = One{};
            }
        return !first;
    }

private:
    struct One {
        int pictures = 0;
        Fault worst;
    };
    One of_[kThings][kKinds];
    bool any_ = false;
    double said_ = 0.0;
};

// The places, for the summary and for the reader's table: one for each kind, thing and half metre.
struct PlaceOf {
    int kind = 0, thing = 0, part = 0;
    uint16_t name = 0;
    int cell[3] = {};
    int pictures = 0;
    float worst = 0.0f, at[3] = {};
    double first = 0.0, when = 0.0, last = 0.0;
};
// What of a thing was looked at in a picture.
struct Seen {
    bool have = false, judged = false, asked = false, other = false;
};
struct Sum {
    static constexpr int kPlaces = 512;
    struct One {
        int have = 0, judged = 0, clean = 0, asked = 0, other = 0;  // pictures: there; its cuts looked at to the end; ... and nothing wrong with it; whether it hovers or hangs back; held by what only the rules know
    } of[kThings];
    PlaceOf place[kPlaces];
    int places = 0, lost = 0;
    int pictures = 0, kinds[kKinds] = {}, big = 0;  // (big: the leaps over kLeapBig)
    double seconds = 0.0;
    void Picture(const Fault* f, int n, double dt, const Seen (&s)[kThings]) {
        ++pictures, seconds += dt;
        for (int t = 0; t < kThings; ++t) {
            bool wrong = false;
            for (int i = 0; i < n; ++i)
                wrong = wrong || (f[i].thing == t && f[i].kind != kOnOff);
            One& o = of[t];
            o.have += s[t].have, o.judged += s[t].judged, o.clean += s[t].judged && !wrong, o.asked += s[t].asked, o.other += s[t].other;
        }
        for (int i = 0; i < n; ++i) {
            const Fault& q = f[i];
            ++kinds[q.kind], big += q.kind == kLeapt && q.much > kLeapBig;
            int cell[3];
            for (int c = 0; c < 3; ++c)
                cell[c] = static_cast<int>(std::floor(q.at[c] * 2.0f));
            int k = 0;
            while (k < places && !(place[k].kind == q.kind && place[k].thing == q.thing && place[k].name == q.name && std::equal(cell, cell + 3, place[k].cell)))
                ++k;
            if (k == places) {
                if (places == kPlaces) {
                    ++lost;
                    continue;
                }
                PlaceOf& p = place[places++];
                p = PlaceOf{};
                p.kind = q.kind, p.thing = q.thing, p.name = q.name, p.first = q.when;
                std::copy(cell, cell + 3, p.cell);
            }
            PlaceOf& p = place[k];
            ++p.pictures, p.last = q.when;
            if (q.much > p.worst)
                p.worst = q.much, p.when = q.when, p.part = q.part, std::copy(q.at, q.at + 3, p.at);
        }
    }
    // How bad a place is: how much of it there was, times how long.
    static float Weight(const PlaceOf& p) { return (p.kind == kShook ? 0.01f : p.worst) * (4.0f + static_cast<float>(std::min(p.pictures, 200))); }
    void Sort() { std::sort(place, place + places, [](const PlaceOf& a, const PlaceOf& b) { return (a.kind == kOnOff) != (b.kind == kOnOff) ? b.kind == kOnOff : Weight(a) > Weight(b); }); }
    // Each thing's own share of clean ones, of those looked at alone: what nobody looked at is neither clean nor not.
    void Shares(char* out, size_t size) const {
        size_t n = 0;
        out[0] = 0;
        for (int t = 0; t < kThings; ++t)
            if (const One& o = of[t]; o.have && n + 1 < size) {
                const int w = o.judged ? std::snprintf(out + n, size - n, "%s%s looked at in %d of %d pictures, %.2f%% of those clean (hovering or hanging back asked in %d%s)", n ? "; " : "", ThingText(t), o.judged, o.have,
                                                       100.0 * o.clean / o.judged, o.asked, o.other ? (", a soldier or a coarse floor holds it in " + std::to_string(o.other)).c_str() : "")
                                       : std::snprintf(out + n, size - n, "%s%s NOT looked at in any of %d pictures", n ? "; " : "", ThingText(t), o.have);
                n = w > 0 ? std::min(size - 1, n + static_cast<size_t>(w)) : n;
            }
    }
};

// ---- The file ----
// build\solidjudge\<date>_<time>.bin: a FileHead, then chunks, each a tag and a size: 'N' a name (its number, then its letters), 'P' a picture's Record. tools/judgeread.cpp reads them.
inline constexpr uint32_t kMagic = 0x4A444A31;  // "1JDJ"
inline constexpr uint32_t kFileMost = 200u * 1024u * 1024u;
#pragma pack(push, 4)
struct FileHead {
    uint32_t magic = kMagic, record = 0;  // (record: sizeof(Record), another's isn't read)
    int32_t level = 1;
    char build[52] = {};
};
struct Chunk {
    uint16_t tag = 0, name = 0;
    uint32_t size = 0;
};
struct RecordOf {
    uint8_t have = 0, judged = 0, part = 0, through = 0;     // have: 1, and 2 a hand on the gun or just off it; judged: kCuts and on
    uint8_t rough = 0, pressedPart = 0, turns = 0, free = 0;
    uint16_t name = 0, pressed = 0;                          // what it's in; what holds it off the hands
    float drawn[12] = {}, wanted[12] = {};                   // its space -> the head's
    float depth = 0.0f, past = 0.0f, deep = 0.0f, gap = -1.0f;  // m: as drawn; as the hands have it; the air left (-1 not asked)
    float at[3] = {}, normal[3] = {};                        // the world
    float step = 0.0f, leap = 0.0f, off = 0.0f, freeFor = 0.0f;
};
struct Record {
    double when = 0.0;                    // the time of day, seconds (the log's clock)
    uint32_t serial = 0;                  // hands::Update's count
    float dt = 0.0f;
    float world[12] = {}, room[12] = {};  // the head -> the world, less origin; the head -> the room
    float origin[3] = {};
    float micros = 0.0f;                  // its rays' time
    int32_t rays = 0;
    uint32_t faults = 0;                  // which kinds: a bit each, eight a thing
    RecordOf of[kThings];
};
#pragma pack(pop)
enum : uint8_t { kCuts = 1, kAsked = 2, kByOther = 4 };  // RecordOf::judged: its cuts, to the end; whether it hovers or hangs back; held by what only the rules know
inline void SeenOf(const Record& r, Seen (&s)[kThings]) {
    for (int t = 0; t < kThings; ++t)
        if (const RecordOf& q = r.of[t]; (s[t] = Seen{}, q.have & 1))
            s[t] = {true, (q.judged & kCuts) != 0, (q.judged & kAsked) != 0, (q.judged & kByOther) != 0};
}
// A record's faults again, for the reader.
inline int FaultsOf(const Record& r, Fault* out) {
    Found f;
    Moved m[kThings];
    float freeFor[kThings], at[kThings][3];
    bool have[kThings], onGun[kThings];
    uint16_t names[kThings][2];
    for (int t = 0; t < kThings; ++t) {
        const RecordOf& q = r.of[t];
        have[t] = q.have & 1, onGun[t] = (q.have & 2) != 0, freeFor[t] = q.freeFor;
        f.of[t].judged = q.judged & kCuts;
        f.of[t].cut.depth = q.depth, f.of[t].cut.part = q.part, f.of[t].cut.rough = q.rough, f.of[t].gap = q.gap, f.of[t].deep.part = q.pressedPart;
        std::memcpy(f.of[t].cut.at, q.at, sizeof(q.at)), std::memcpy(f.of[t].gapFace.point, q.at, sizeof(q.at));
        m[t].step = q.step, m[t].leap = q.leap, m[t].off = q.off, m[t].turns = q.turns;
        float w[12];
        Then(r.world, q.drawn, w);
        for (int i = 0; i < 3; ++i)
            at[t][i] = w[i * 4 + 3] + r.origin[i];
        names[t][0] = q.name, names[t][1] = q.pressed;
    }
    const int n = FaultsOf(f, m, freeFor, have, onGun, at, out);
    for (int i = 0; i < n; ++i)
        out[i].name = out[i].kind == kSank ? names[out[i].thing][0] : names[out[i].thing][1], out[i].when = r.when;
    return n;
}

// ---- The word ----
struct Word {
    int level = kByDefault;
};
// Its line taken out of the text (null: no file).
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* p = line;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!std::strncmp(p, "solidjudge", 10) && (!p[10] || std::strchr(" \t\r\n", p[10]))) {
            p += 10;
            while (*p == ' ' || *p == '\t')
                ++p;
            w.level = *p >= '0' && *p <= '2' ? *p - '0' : 1;
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace solidjudge
