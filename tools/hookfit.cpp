// The SCAR-H's charging handle hooked by the index finger (src/leverhook.h; the owner's two photos of 2026-12-09, over the top and from below;
// docs/research/scar-h.md section 13): each hand's two hooks fitted onto the knob, the photos' finger shapes posed joint by joint (handpose::PoseJoints,
// the glove's own width with the fingers whole) and placed with the knob's post in the index's crook, clear of the gun (its collision shape, build\guns\scarh.bin),
// its ACOG (Guillotine's kit always carries it: the dump 9273/12 at its socket), its magazine (the shape leaves it out: a box, scarhrows.h's) and the
// knob's own post over the handle's whole travel; the turns each follows (its box: every point of it every 5 degrees, at every centimetre of the
// travel, held and slid off the post's end at the let-go, clear); written as src/scarhhook.h. The right hand's are searched as the left glove on the
// gun mirrored across x = 0 and mirrored back (S m S, S t), each hand measured with its own glove's mesh as hands.cpp draws it (the left's table flipped
// onto the right glove, handpose::LeftToRight), stored as that glove's own hold. The crook is always on the index's palm side (every joint bends toward
// the palm; a nearly straight middle joint can't say which side by itself).
//   hookfit <dumps> --write <header>  fits the four and writes the header; a hook with no clear fit is withdrawn (its best miss said and drawn)
//   hookfit <dumps> --check            holds src/scarhhook.h (as built into this program) to the dumps, the gloves as drawn: the crook on the knob, the
//                                      tables the recorded joints', every point of every box clear over the travel and slid off at the let-go, the
//                                      joints in the photos' readings (a fallback named); SKIPPED, and said, without the dumps. Exit code: the failures.
//   hookfit <dumps> --pics <folder>   draws each hook from four sides (the shooter's eye, the gun's left, from above, from below in front of the knob)
//                                      at rest, drawn back half and all the way, at its roll's two edges and on the let-go's frame, the withdrawn hooks'
//                                      best misses, and the two left hands from below the design weighed (upright, and turned out off the handguard),
//                                      at rest and 14 cm back, as .bmp for tools/hookpics.ps1's sheets.
//   --threads N (2)                    the search's threads. The program runs at idle priority: the owner may be playing.
// Reads only <dumps> (the main checkout's build\: read, never written) and writes only the header and the pictures' folder named.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include "../src/gunshape.h"
#include "../src/handpose.h"
#include "../src/leverhook.h"
#include "../src/scarhhook.h"
#include "../src/scarhrows.h"
#include "meshdump.h"

using namespace meshdump;

namespace {

constexpr float kPi = 3.14159265f, kDeg = kPi / 180.0f;
// The knob (scarhrows.h): its post's axis from the receiver's side to its cap, its radius; its travel.
constexpr float kPostLo = 0.0114f, kPostHi = 0.0296f, kPostR = 0.0048f;
const float kKnobY = scarhrows::kKnob[1], kKnobZ = scarhrows::kKnob[2], kTravel = scarhrows::kHandleTravel;
// The crook's place along the knob's axis: from the post's middle out to 2.4 mm past its cap (the finger, 17 mm wide, still over its outer 6 mm).
constexpr float kCrookLo = 0.024f, kCrookHi = 0.032f;
// The seated magazine (scarhrows.h: x -0.0126 to 0.0128, y -0.1482 at its bottom's back to -0.0026 at the feed lips, z 0.4239 to 0.5035), a box: the
// collision shape leaves it out (it comes out).
constexpr float kMagLo[3] = {-0.0126f, -0.1482f, 0.4239f}, kMagHi[3] = {0.0128f, -0.0026f, 0.5035f};
// The kit's ACOG (scar-h.md: U_SCAR-H_Acog, always on the kit's SCAR-H): its mesh at its socket on the gun's root, unturned.
constexpr float kAcogSocket[3] = {0.0f, 0.075571f, 0.387195f};
// The left glove's points in its bind space (the right's: x negated): the hand's middle (handmag.cpp's kHandInGlove), the palm's way, the fingers' way,
// the wrist.
constexpr float kMiddle[3] = {0.5363f, 1.0976f, 0.2092f};
constexpr float kPalmDir[3] = {-0.639f, -0.748f, -0.179f};
constexpr float kAlongDir[3] = {0.437f, -0.544f, 0.716f};
constexpr float kWristBind[3] = {0.5089f, 1.1207f, 0.1609f};
// Clear: no deeper than 1.5 mm into anything (the collision shape's own tolerance); the index on the post: from 2.5 mm into it to 1.0 off it.
constexpr float kClear = -0.0015f, kOnLo = -0.0025f, kOnHi = 0.0010f;
// The box's step and caps (degrees): roll +-40, tilt and yaw +-20 about the fitted hold.
constexpr int kBoxStep = 5, kCapRoll = 40, kCapTurn = 20;
// The photos' readings (the owner's hand, 2026-12-09), the index's knuckle, middle and last joint: photo 1 (over the top) 5 to 25, 45 to 62, 38 to 62
// degrees; photo 2 (from below) -15 to 15, -5 to 20, 20 to 35.
constexpr float kPhotoRange[2][3][2] = {{{5, 25}, {45, 62}, {38, 62}}, {{-15, 15}, {-5, 20}, {20, 35}}};
// A look is had at 0.55 or more (over: the palm down and the fingers forward, the hand above the knob; from below: the fingers up and the palm back
// toward the knob, the hand 2 cm or more below it).
constexpr float kLook = 0.55f;

int g_side = 0;      // the hand searched (0 the left, 1 the right). Set only between threads.
bool g_acog = true;  // the kit's ACOG on the gun (Guillotine's); false: its irons (no optic)

// ---- the parts a hand clears, each a signed distance (m, negative inside), on the gun's frame ----

// A rigid part's voxel distance field (the ACOG, the irons), 1 mm.
struct Field {
    Solid solid;
    std::vector<float> distance;
    bool loaded = false;
    int inside = 0;  // voxels inside its surface (a closed mesh has thousands)
    float lo[3] = {}, hi[3] = {};
    float At(const float* p) const {
        if (!loaded)
            return 1.0f;
        int x, y, z;
        if (!solid.Cell(p, x, y, z))
            return 0.03f;  // (the grid reaches 3 cm round the part)
        return distance[solid.At(x, y, z)];
    }
};
Field g_acogField, g_ironsField;

float BoxGap(const float* p, const float* lo, const float* hi) {
    float out = 0.0f, in = -1e9f;
    for (int k = 0; k < 3; ++k) {
        const float d = std::max(lo[k] - p[k], p[k] - hi[k]);
        out += d > 0.0f ? d * d : 0.0f;
        in = std::max(in, d);
    }
    return in > 0.0f ? std::sqrt(out) : in;
}
float GunGap(const float* p) {
    float d;
    return gunshape::Distance(p, d) ? d : 0.05f;
}
float MagGap(const float* p) { return BoxGap(p, kMagLo, kMagHi); }
float SightGap(const float* p) { return g_acog ? g_acogField.At(p) : g_ironsField.At(p); }
float FixedGap(const float* p) { return std::min({GunGap(p), MagGap(p), SightGap(p)}); }
// The knob's post drawn back by back (a round post along x).
float PostGap(const float* p, float back) {
    const float x = p[0], z = p[2] + back;
    const float rho = std::sqrt((p[1] - kKnobY) * (p[1] - kKnobY) + (z - kKnobZ) * (z - kKnobZ));
    const float qx = rho - kPostR, qy = std::fabs(x - (kPostLo + kPostHi) * 0.5f) - (kPostHi - kPostLo) * 0.5f;
    const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
    return std::min(std::max(qx, qy), 0.0f) + std::sqrt(ox * ox + oy * oy);
}
// ... and its way home from back (the post swept along z from there to its rest): the let-go's spring.
float SweptGap(const float* p, float back) {
    const float x = p[0];
    const float z = std::clamp(p[2], kKnobZ - back, kKnobZ);
    const float rho = std::sqrt((p[1] - kKnobY) * (p[1] - kKnobY) + (p[2] - z) * (p[2] - z));
    const float qx = rho - kPostR, qy = std::fabs(x - (kPostLo + kPostHi) * 0.5f) - (kPostHi - kPostLo) * 0.5f;
    const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
    return std::min(std::max(qx, qy), 0.0f) + std::sqrt(ox * ox + oy * oy);
}

// ---- the gloves ----
struct GVert {
    float pos[3];
    int bone[4];
    float weight[4];
    int finger;  // -1 the palm, 0 the thumb ... 4 the little finger
    int bend;    // its main bone's joints from the palm (0 the palm's own)
};
std::vector<GVert> g_left, g_right;  // the gloves' draw's two hands (each vertex's weights all on its own hand's bones)
std::vector<int> g_leftTris, g_rightTris;

bool LoadGloves(const std::string& dir) {
    auto vb = ReadAll(dir + "\\mesh_13755_15051_vb0.bin"), ib = ReadAll(dir + "\\mesh_13755_15051_ib.bin");
    if (vb.size() < kGloveOffset || ib.size() < (kGloveFirst + kGloveCount) * 2u)
        return false;
    // Each left bone's joints from the palm (its right twin's, handpose.h's kRightDepth).
    int8_t depthLeft[handpose::kBones];
    for (int b = 0; b < handpose::kBones; ++b)
        depthLeft[b] = handpose::kRightDepth[handpose::kRightOfLeft[b] - handpose::kRightFirst];
    constexpr int kRightEnd = handpose::kRightFirst + handpose::kRightBones;
    std::vector<int> index(65536, -1), hand(65536, -2);
    for (int j = kGloveFirst; j + 2 < kGloveFirst + kGloveCount; j += 3) {
        int corner[3], side[3];
        for (int c = 0; c < 3; ++c) {
            uint16_t v;
            std::memcpy(&v, &ib[2 * (j + c)], 2);
            if (kGloveOffset + (static_cast<size_t>(v) + 1) * kStride > vb.size())
                return false;
            if (hand[v] == -2) {
                const uint8_t* o = &vb[kGloveOffset + static_cast<size_t>(v) * kStride];
                GVert x{};
                uint16_t h[3];
                std::memcpy(h, o, 6);
                for (int k = 0; k < 3; ++k)
                    x.pos[k] = Half(h[k]);
                int best = 0, lefts = 0, rights = 0, others = 0;
                for (int s = 0; s < 4; ++s) {
                    x.bone[s] = o[8 + s], x.weight[s] = o[12 + s] / 255.0f;
                    if (x.weight[s] > x.weight[best])
                        best = s;
                    if (x.weight[s] > 0.0f)
                        (x.bone[s] < handpose::kBones ? lefts : x.bone[s] < kRightEnd ? rights : others)++;
                }
                const int b = x.bone[best];
                const int which = lefts && !rights && !others ? 0 : rights && !lefts && !others ? 1 : -1;
                hand[v] = which;
                if (which == 0) {
                    x.finger = kFinger[b], x.bend = depthLeft[b];
                    index[v] = static_cast<int>(g_left.size());
                    g_left.push_back(x);
                } else if (which == 1) {
                    x.finger = handpose::kRightFinger[b - handpose::kRightFirst], x.bend = handpose::kRightDepth[b - handpose::kRightFirst];
                    index[v] = static_cast<int>(g_right.size());
                    g_right.push_back(x);
                }
            }
            corner[c] = index[v], side[c] = hand[v];
        }
        if (side[0] >= 0 && side[0] == side[1] && side[1] == side[2]) {
            std::vector<int>& tris = side[0] == 0 ? g_leftTris : g_rightTris;
            tris.insert(tris.end(), corner, corner + 3);
        }
    }
    return !g_left.empty() && !g_right.empty();
}

// A hand's vertices posed by its bones (bind space, xyz each).
void Skin(const std::vector<GVert>& verts, const float (*bones)[12], int first, int count, std::vector<float>& out) {
    out.assign(verts.size() * 3, 0.0f);
    for (size_t i = 0; i < verts.size(); ++i)
        for (int s = 0; s < 4; ++s) {
            const int b = verts[i].bone[s] - first;
            if (verts[i].weight[s] <= 0.0f || b < 0 || b >= count)
                continue;
            float p[3];
            Apply(bones[b], verts[i].pos, p);
            for (int k = 0; k < 3; ++k)
                out[i * 3 + k] += verts[i].weight[s] * p[k];
        }
}
void SkinLeft(const float (*table)[12], std::vector<float>& out) { Skin(g_left, table, 0, handpose::kBones, out); }
// The right glove by the left's table flipped onto it, as hands.cpp draws it.
void SkinRight(const float (*table)[12], std::vector<float>& out) {
    float right[handpose::kRightBones][12];
    handpose::LeftToRight(table, right);
    Skin(g_right, right, handpose::kRightFirst, handpose::kRightBones, out);
}

// ---- the rigid parts' meshes (32-byte vertices, half positions first: the ACOG, the irons) ----
bool LoadRigid(const std::string& dir, int count, int start, const float* offset, Mesh& out) {
    const std::string name = dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
    auto vb = ReadAll(name + "vb0.bin"), ib = ReadAll(name + "ib.bin");
    size_t vbOffset = 0, stride = 0;
    {
        std::ifstream text(name + "dump.txt");
        std::string word;
        while (text >> word)
            if (word == "vb") {
                int slot = -1;
                std::string strideWord, offsetWord;
                unsigned s = 0, o = 0;
                if (text >> slot >> strideWord >> s >> offsetWord >> o && slot == 0)
                    stride = s, vbOffset = o;
                break;
            }
    }
    if (vb.empty() || stride < 6 || vbOffset >= vb.size() || ib.size() < static_cast<size_t>(start + count) * 2)
        return false;
    const size_t n = (vb.size() - vbOffset) / stride;
    out.pos.assign(n * 3, 0.0f);
    out.part.assign(n, 0);
    out.tris.clear();
    for (size_t v = 0; v < n; ++v) {
        uint16_t h[3];
        std::memcpy(h, &vb[vbOffset + v * stride], 6);
        for (int k = 0; k < 3; ++k)
            out.pos[v * 3 + k] = Half(h[k]) + offset[k];
    }
    for (int i = start; i + 2 < start + count; i += 3) {
        uint16_t c[3];
        std::memcpy(c, &ib[2 * static_cast<size_t>(i)], 6);
        if (c[0] < n && c[1] < n && c[2] < n)
            out.tris.insert(out.tris.end(), {static_cast<int>(c[0]), static_cast<int>(c[1]), static_cast<int>(c[2])});
    }
    return !out.tris.empty();
}
void MakeField(const Mesh& mesh, Field& field) {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (size_t t = 0; t < mesh.tris.size(); ++t)
        for (int k = 0; k < 3; ++k) {
            lo[k] = std::min(lo[k], mesh.pos[mesh.tris[t] * 3 + k]);
            hi[k] = std::max(hi[k], mesh.pos[mesh.tris[t] * 3 + k]);
        }
    std::memcpy(field.lo, lo, sizeof(lo)), std::memcpy(field.hi, hi, sizeof(hi));
    float glo[3], ghi[3];
    for (int k = 0; k < 3; ++k)
        glo[k] = lo[k] - 0.03f, ghi[k] = hi[k] + 0.03f;
    field.solid.Build(mesh, glo, ghi, 0.001f, -1);
    field.distance = DistanceField(field.solid);
    field.inside = 0;
    for (int16_t d : field.solid.depth)
        field.inside += d >= 2;
    field.loaded = true;
}

// ---- the hooks' finger shapes ----
struct ShapeDef {
    int family;          // 0 photo 1's (over the top), 1 photo 2's (from below)
    float joints[4][3];  // index ... little: knuckle, middle, last
    float thumb[6];      // spread, out, roll, base, knuckle, last
};
struct Shape {
    ShapeDef def;
    float bones[handpose::kBones][12];
    std::vector<float> v, vr;  // the left glove posed, the right glove by the same table flipped (each its own bind space)
    float j[4][3];             // the index posed (left): knuckle, middle, last joint, tip
    float c[3], n[3], pull[3], third[3];  // the crook, the bend's normal, from the crook to the finger's middle bone, the third axis (left)
};
std::vector<Shape> g_shapes;
float g_joints[5][4][3];
float g_fingerR = 0.0085f;  // the index's mean thickness about its joints' line

float SegDist(const float* p, const float* a, const float* b) {
    const float ab[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, ap[3] = {p[0] - a[0], p[1] - a[1], p[2] - a[2]};
    const float t = std::clamp(Dot(ap, ab) / std::max(Dot(ab, ab), 1e-12f), 0.0f, 1.0f);
    const float d[3] = {p[0] - a[0] - ab[0] * t, p[1] - a[1] - ab[1] * t, p[2] - a[2] - ab[2] * t};
    return std::sqrt(Dot(d, d));
}
void PoseOf(const float (&joints)[4][3], const float (&thumb)[6], float bones[handpose::kBones][12]) {
    handpose::JointPose p;
    for (int f = 0; f < 4; ++f)
        for (int k = 0; k < 3; ++k)
            p.finger[f][k] = joints[f][k];
    p.thumbSpread = thumb[0], p.thumbOut = thumb[1], p.thumbRoll = thumb[2], p.thumbBase = thumb[3], p.thumbKnuckle = thumb[4], p.thumbLast = thumb[5];
    handpose::PoseJoints(p, 1.0f, bones, 1.0f);  // (the hand as drawn since 2026-12-09: the glove's own width, the fingers whole; leftlike.h)
}
void IndexOf(const float (*bones)[12], float j[4][3]) {
    Apply(bones[9], g_joints[1][0], j[0]);
    Apply(bones[19], g_joints[1][1], j[1]);
    Apply(bones[15], g_joints[1][2], j[2]);
    Apply(bones[15], g_joints[1][3], j[3]);
}
void Prepare(Shape& d) {
    PoseOf(d.def.joints, d.def.thumb, d.bones);
    SkinLeft(d.bones, d.v);
    SkinRight(d.bones, d.vr);
    IndexOf(d.bones, d.j);
    const float(&j)[4][3] = d.j;
    float e1[3] = {j[1][0] - j[0][0], j[1][1] - j[0][1], j[1][2] - j[0][2]}, e12[3] = {j[2][0] - j[1][0], j[2][1] - j[1][1], j[2][2] - j[1][2]};
    Cross(e1, e12, d.n);
    Normalize(d.n);
    Normalize(e1);
    float e2[3];
    Cross(d.n, e1, e2);
    // (The bend's inside is the palm's side: every joint bends toward the palm. A nearly straight middle joint, photo 2's 5 degrees, can't say which side
    // its bend is on, its joints' points a little off the bones' lines: the crook came out on the finger's back, the palm facing away from the knob. The
    // palm's own way in the bind space says it.)
    if (Dot(e2, kPalmDir) < 0.0f)
        for (int k = 0; k < 3; ++k)
            e2[k] = -e2[k], d.n[k] = -d.n[k];
    // The crook: in the bend's plane, the post's radius plus the finger's off each of its bones' lines, the middle bone's most nearly.
    const float r = kPostR + g_fingerR;
    float best = 1e9f;
    for (float u = -0.03f; u <= 0.05f; u += 0.0005f)
        for (float w = 0.0f; w <= 0.05f; w += 0.0005f) {
            const float q[3] = {j[1][0] + e1[0] * u + e2[0] * w, j[1][1] + e1[1] * u + e2[1] * w, j[1][2] + e1[2] * u + e2[2] * w};
            float dd[3];
            bool ok = true;
            for (int s = 0; s < 3 && ok; ++s) {
                dd[s] = SegDist(q, j[s], j[s + 1]);
                ok = dd[s] >= r - 0.0005f;
            }
            if (!ok)
                continue;
            const float score = std::fabs(dd[1] - r) * 4.0f + (dd[0] - r) + (dd[2] - r);
            if (score < best)
                best = score, std::memcpy(d.c, q, sizeof(q));
        }
    float cm[3];
    {
        const float ab[3] = {j[2][0] - j[1][0], j[2][1] - j[1][1], j[2][2] - j[1][2]}, ap[3] = {d.c[0] - j[1][0], d.c[1] - j[1][1], d.c[2] - j[1][2]};
        const float t = std::clamp(Dot(ap, ab) / Dot(ab, ab), 0.0f, 1.0f);
        for (int k = 0; k < 3; ++k)
            cm[k] = j[1][k] + ab[k] * t;
    }
    for (int k = 0; k < 3; ++k)
        d.pull[k] = cm[k] - d.c[k];
    const float pr = Dot(d.pull, d.n);
    for (int k = 0; k < 3; ++k)
        d.pull[k] -= pr * d.n[k];
    Normalize(d.pull);
    Cross(d.n, d.pull, d.third);
}

// ---- placements: a bind point p at m p + t on the gun's frame ----
struct Pose {
    float m[9], t[3];
};
void Rot(const float* axis, float deg, float* m) {
    const float c = std::cos(deg * kDeg), s = std::sin(deg * kDeg), t = 1 - c, x = axis[0], y = axis[1], z = axis[2];
    const float r[9] = {t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c};
    std::memcpy(m, r, sizeof(r));
}
void Rot3(const float* m, const float* v, float* o) {
    const float r[3] = {m[0] * v[0] + m[1] * v[1] + m[2] * v[2], m[3] * v[0] + m[4] * v[1] + m[5] * v[2], m[6] * v[0] + m[7] * v[1] + m[8] * v[2]};
    std::memcpy(o, r, sizeof(r));
}
// The left glove on the gun (mirrored with mirror -1): the bend's normal along the gun's x (s: either way), the crook's pull along (0, -sin tw, cos tw),
// turned tau about z and psi about y; the crook at (xc, the knob's y and z).
Pose Place(const Shape& d, float s, float tw, float tau, float psi, float xc, float mirror) {
    Pose p;
    const float yAxis[3] = {0, 1, 0}, zAxis[3] = {0, 0, 1};
    const float zt[3] = {0.0f, -std::sin(tw * kDeg), std::cos(tw * kDeg)};
    const float xs[3] = {s * mirror, 0.0f, 0.0f};
    float t3[3];
    Cross(xs, zt, t3);
    float m0[9];
    for (int r = 0; r < 3; ++r)
        for (int col = 0; col < 3; ++col)
            m0[r * 3 + col] = xs[r] * d.n[col] + zt[r] * d.pull[col] + t3[r] * d.third[col];
    float rz[9], ry[9], m1[9];
    Rot(zAxis, tau * mirror, rz);
    Rot(yAxis, psi * mirror, ry);
    leverhook::detail::Mul3(rz, m0, m1);
    leverhook::detail::Mul3(ry, m1, p.m);
    float rc[3];
    Rot3(p.m, d.c, rc);
    const float knob[3] = {xc * mirror, kKnobY, kKnobZ};
    for (int k = 0; k < 3; ++k)
        p.t[k] = knob[k] - rc[k];
    return p;
}
// The right hand's placement from the left glove's on the gun mirrored (Place with mirror -1): the right glove's own bind space (the left's mirrored) onto
// the gun as it is, S m S and S t (handpose::Mirror's elements).
Pose MirrorPose(const Pose& p) {
    Pose o = p;
    o.m[1] = -o.m[1], o.m[2] = -o.m[2], o.m[3] = -o.m[3], o.m[6] = -o.m[6];
    o.t[0] = -o.t[0];
    return o;
}
// A placement drawn back with the knob and slid along the gun's x (off the post's end, the knob on the gun's left).
Pose Moved(const Pose& p, float back, float slide) {
    Pose o = p;
    o.t[2] -= back;
    o.t[0] += slide;
    return o;
}

struct Gaps {
    float fixedIndex = 1, fixedRest = 1, fixedThumb = 1;  // to the gun, its optic, its magazine
    float postIndex = 1, postRest = 1, postThumb = 1;     // to the knob's post where it is (held) or on its way home (slid off)
    float Fixed() const { return std::min({fixedIndex, fixedRest, fixedThumb}); }
    float Worst() const { return std::min({fixedIndex, fixedRest, fixedThumb, postRest, postThumb}); }  // (the index meant to touch the post)
};
bool Clear(const Gaps& g) { return g.Worst() >= kClear && g.postIndex >= kOnLo; }
bool On(const Gaps& g) { return g.postIndex >= kOnLo && g.postIndex <= kOnHi; }
bool ClearSlid(const Gaps& g) { return g.Fixed() >= kClear && std::min({g.postIndex, g.postRest, g.postThumb}) >= 0.0f; }

// A hand's vertices (posed, bind space) placed by p, against the fixed parts and the post drawn back (held) or its way home (slid): the index's every
// vertex (its gap to the post is held to a 3.5 mm band), the rest's every stride'th.
Gaps Measure(const std::vector<float>& v, const std::vector<GVert>& verts, const Pose& p, float back, bool slid, int stride, float bail = -1.0f) {
    Gaps g;
    for (size_t i = 0; i < verts.size(); ++i) {
        const int f = verts[i].finger;
        if (f != 1 && i % stride)
            continue;
        float q[3];
        Rot3(p.m, &v[i * 3], q);
        q[0] += p.t[0], q[1] += p.t[1], q[2] += p.t[2];
        const float gf = FixedGap(q), gp = slid ? SweptGap(q, back) : PostGap(q, back);
        if (f == 1)
            g.fixedIndex = std::min(g.fixedIndex, gf), g.postIndex = std::min(g.postIndex, gp);
        else if (f == 0)
            g.fixedThumb = std::min(g.fixedThumb, gf), g.postThumb = std::min(g.postThumb, gp);
        else
            g.fixedRest = std::min(g.fixedRest, gf), g.postRest = std::min(g.postRest, gp);
        if (g.Worst() < bail)
            return g;
    }
    return g;
}
// What a hand's worst is against, at one place: the part (the gun, its magazine, its optic, the post) and the finger (-1 the palm, 0 the thumb ...).
struct Worst {
    float gap = 1.0f;
    const char* part = "";
    int finger = -2;
};
Worst WorstOf(const std::vector<float>& v, const std::vector<GVert>& verts, const Pose& p, float back, bool slid) {
    Worst w;
    for (size_t i = 0; i < verts.size(); ++i) {
        float q[3];
        Rot3(p.m, &v[i * 3], q);
        q[0] += p.t[0], q[1] += p.t[1], q[2] += p.t[2];
        const float gaps[4] = {GunGap(q), MagGap(q), SightGap(q), verts[i].finger == 1 && !slid ? 1.0f : slid ? SweptGap(q, back) : PostGap(q, back)};
        const char* const parts[4] = {"the gun", "its magazine", "its optic", slid ? "the post's way home" : "the post"};
        for (int k = 0; k < 4; ++k)
            if (gaps[k] < w.gap)
                w.gap = gaps[k], w.part = parts[k], w.finger = verts[i].finger;
    }
    return w;
}

// ---- the search: every shape, the bend's normal either way along x, its pull's twist tw, a tilt and yaw, the crook along the post (the left glove on the
// gun, or on the gun mirrored and then mirrored back onto the right glove's own); the index on the post, clear, with a look; then the travel every 2 cm,
// held and slid off ----
struct Cand {
    int shape = -1;
    float s = 0, tw = 0, tau = 0, psi = 0, xc = 0;
    Gaps rest;
    float travelWorst = 1.0f, travelAt = 0.0f;  // the worst gap over the travel at 2 cm (and where)
    bool travelClear = false;
    float middle[3] = {}, palm[3] = {}, along[3] = {}, wrist[3] = {};  // on the gun
    float look[2] = {-9.0f, -9.0f};  // how much it looks over the top, from below
    bool photoFacing = true;         // from below, the palm back toward the knob as photo 2's (else forward: a fallback, said)
};
std::vector<Cand> g_cands;
std::mutex g_candsMutex;

// A side's placement of a shape (on the gun, that side's own glove).
Pose PlaceSide(const Shape& d, const Cand& c, int side) {
    const Pose p = Place(d, c.s, c.tw, c.tau, c.psi, c.xc, side == 1 ? -1.0f : 1.0f);
    return side == 1 ? MirrorPose(p) : p;
}
void Describe(const Pose& p, int side, Cand& o) {
    const float sx = side == 1 ? -1.0f : 1.0f;
    const float middle[3] = {kMiddle[0] * sx, kMiddle[1], kMiddle[2]}, wrist[3] = {kWristBind[0] * sx, kWristBind[1], kWristBind[2]};
    const float palm[3] = {kPalmDir[0] * sx, kPalmDir[1], kPalmDir[2]}, along[3] = {kAlongDir[0] * sx, kAlongDir[1], kAlongDir[2]};
    Rot3(p.m, middle, o.middle);
    Rot3(p.m, wrist, o.wrist);
    for (int k = 0; k < 3; ++k)
        o.middle[k] += p.t[k], o.wrist[k] += p.t[k];
    Rot3(p.m, palm, o.palm);
    Rot3(p.m, along, o.along);
    o.look[0] = o.middle[1] > kKnobY ? -o.palm[1] * 0.6f + o.along[2] * 0.4f : -9.0f;
    // (From below either way along the gun the palm faces: photo 2's, back toward the knob, first; forward, a fallback, Choose's preference.)
    o.look[1] = o.middle[1] < kKnobY - 0.02f ? o.along[1] * 0.6f + std::fabs(o.palm[2]) * 0.4f : -9.0f;
    o.photoFacing = o.palm[2] <= 0.0f;
}

void SearchShape(int si) {
    const Shape& d = g_shapes[si];
    const int side = g_side;
    const std::vector<float>& v = side == 1 ? d.vr : d.v;
    const std::vector<GVert>& verts = side == 1 ? g_right : g_left;
    std::vector<Cand> found;
    for (float s : {1.0f, -1.0f})
        for (float tw = -90.0f; tw <= 90.01f; tw += 10.0f)
            for (float tau = -60.0f; tau <= 60.01f; tau += 10.0f)
                for (float psi = -50.0f; psi <= 50.01f; psi += 10.0f)
                    for (float xc = kCrookLo; xc <= kCrookHi + 0.0001f; xc += 0.002f) {
                        Cand o;
                        o.shape = si, o.s = s, o.tw = tw, o.tau = tau, o.psi = psi, o.xc = xc;
                        const Pose p = PlaceSide(d, o, side);
                        const Gaps quick = Measure(v, verts, p, 0.0f, false, 4, -0.004f);
                        if (quick.Worst() < -0.004f || quick.postIndex > kOnHi || quick.postIndex < kOnLo)
                            continue;
                        o.rest = Measure(v, verts, p, 0.0f, false, 1);
                        if (!On(o.rest) || !Clear(o.rest))
                            continue;
                        Describe(p, side, o);
                        if (o.look[0] < kLook && o.look[1] < kLook)
                            continue;
                        o.travelWorst = o.rest.Worst();
                        o.travelClear = true;
                        for (float b = 0.02f; b <= kTravel + 0.0201f; b += 0.02f) {
                            const float back = std::min(b, kTravel);
                            const Gaps g = Measure(v, verts, Moved(p, back, 0.0f), back, false, 3);
                            const Gaps gs = Measure(v, verts, Moved(p, back, leverhook::kLetOut), back, true, 3);
                            const float w = std::min(g.Worst(), gs.Fixed());
                            if (w < o.travelWorst)
                                o.travelWorst = w, o.travelAt = back;
                            o.travelClear = o.travelClear && Clear(g) && ClearSlid(gs);
                        }
                        found.push_back(o);
                    }
    std::lock_guard lock(g_candsMutex);
    g_cands.insert(g_cands.end(), found.begin(), found.end());
}

// ---- a candidate as the runtime holds it: this hand's own bind space onto the gun as it is (the right's S M S), its crook in that space ----
void ToGun(const Pose& p, int side, float* glove) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            glove[i * 4 + j] = p.m[i * 3 + j];
        glove[i * 4 + 3] = p.t[i];
    }
    if (side == 1) {  // S M S: elements 1, 2, 3, 4 and 8 negated (handpose::Mirror)
        float out[12];
        handpose::Mirror(glove, out);
        std::memcpy(glove, out, sizeof(out));
    }
}
leverhook::Hold HoldOf(const Cand& c, int side) {
    const Shape& d = g_shapes[c.shape];
    leverhook::Hold h{};
    h.present = true;
    const Pose p = Place(d, c.s, c.tw, c.tau, c.psi, c.xc, side == 1 ? -1.0f : 1.0f);
    float glove[12];
    ToGun(p, side, glove);
    leverhook::detail::Invert(glove, h.hold);
    const float sx = side == 1 ? -1.0f : 1.0f;
    for (int k = 0; k < 3; ++k)
        h.crook[k] = d.c[k] * (k == 0 ? sx : 1.0f);
    std::memcpy(h.fingers, d.bones, sizeof(h.fingers));
    for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 3; ++k)
            h.index[j][k] = d.j[j][k] * (k == 0 ? sx : 1.0f);
    std::memcpy(h.joints, d.def.joints, sizeof(h.joints));
    std::memcpy(h.thumb, d.def.thumb, sizeof(h.thumb));
    return h;
}
// A hold's glove (on the gun as it is) turned by angles about its crook, drawn back and slid along the gun's x: leverhook::Placed, then slid.
void HoldPose(const leverhook::Hold& h, const float* angles, float back, float slide, Pose& p) {
    float g[12];
    leverhook::Placed(h, angles, back, g);
    g[3] += slide;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            p.m[i * 3 + j] = g[i * 4 + j];
        p.t[i] = g[i * 4 + 3];
    }
}

// One turn of a hold (the gun as it is; the hand's own glove as drawn) at every centimetre of the travel, held and slid off at the let-go: clear,
// the index on the post. worst: the worst gap so far (m).
bool TurnClear(const leverhook::Hold& h, const std::vector<float>& v, const std::vector<GVert>& verts, const float* angles, int stride, float& worst) {
    for (int cm = 0; cm <= 15; ++cm) {
        const float back = std::min(cm * 0.01f, kTravel);
        Pose p, ps;
        HoldPose(h, angles, back, 0.0f, p);
        HoldPose(h, angles, back, leverhook::kLetOut, ps);
        const Gaps g = Measure(v, verts, p, back, false, stride), gs = Measure(v, verts, ps, back, true, stride);
        if (!Clear(g) || !On(g) || !ClearSlid(gs))
            return false;
        worst = std::min({worst, g.Worst(), gs.Fixed()});
    }
    return true;
}
// The box grown from the hold by 5 degree steps, a face at a time, every point of the new face clear (so every point of the box is), within the caps.
// False: the hold itself isn't clear.
bool GrowBox(leverhook::Hold& h, const std::vector<float>& v, const std::vector<GVert>& verts, int stride, float& worst) {
    const int capLo[3] = {-kCapRoll / kBoxStep, -kCapTurn / kBoxStep, -kCapTurn / kBoxStep};
    const int capHi[3] = {kCapRoll / kBoxStep, kCapTurn / kBoxStep, kCapTurn / kBoxStep};
    int lo[3] = {}, hi[3] = {};
    worst = 1.0f;
    h.box = leverhook::Box{};
    auto clear = [&](const int* at, float& w) {
        const float angles[3] = {static_cast<float>(at[0] * kBoxStep), static_cast<float>(at[1] * kBoxStep), static_cast<float>(at[2] * kBoxStep)};
        return TurnClear(h, v, verts, angles, stride, w);
    };
    const int zero[3] = {};
    if (!clear(zero, worst))
        return false;
    bool grew = true;
    while (grew) {
        grew = false;
        for (int k = 0; k < 3; ++k)
            for (int dir = 1; dir >= -1; dir -= 2) {
                const int at = dir > 0 ? hi[k] + 1 : lo[k] - 1;
                if (at > capHi[k] || at < capLo[k])
                    continue;
                const int a = (k + 1) % 3, b = (k + 2) % 3;
                bool ok = true;
                float w = worst;
                for (int i = lo[a]; i <= hi[a] && ok; ++i)
                    for (int j = lo[b]; j <= hi[b] && ok; ++j) {
                        int pt[3];
                        pt[k] = at, pt[a] = i, pt[b] = j;
                        ok = clear(pt, w);
                    }
                if (ok) {
                    (dir > 0 ? hi[k] : lo[k]) = at;
                    worst = w;
                    grew = true;
                }
            }
    }
    for (int k = 0; k < 3; ++k)
        h.box.lo[k] = static_cast<float>(lo[k] * kBoxStep), h.box.hi[k] = static_cast<float>(hi[k] * kBoxStep);
    return true;
}

const char* const kHand[2] = {"left", "right"};
const char* const kKind[2] = {"over the top", "from below"};

struct Result {
    leverhook::Hold h;  // present false: withdrawn (then, with shape >= 0, its best miss's, for the record and the pictures)
    int shape = -1;
    Cand cand;
};

// One hand's one hook among the candidates (after its search): photo 1's shape first over the top, photo 2's from below (the other photo's a fallback);
// then the look (to 0.05); then, among the leading dozen, the box grown with every third vertex, scored by its gap, its size and the crook nearer the
// post's middle; the best whose box grows again with every vertex.
Result Choose(int side, int kind, int threads) {
    std::vector<const Cand*> list;
    for (const Cand& o : g_cands)
        if (o.look[kind] >= kLook && o.travelClear)
            list.push_back(&o);
    // (Over the top with no placement of photo 1's shape clear, photo 2's most bent middle joint first: the nearest to photo 1's hook.)
    auto pref = [&](const Cand* c) {
        const ShapeDef& d = g_shapes[c->shape].def;
        return (d.family == kind ? 4 : 0) + (c->photoFacing ? 2 : 0) + (kind == 0 && d.joints[0][1] >= 20.0f ? 1 : 0);
    };
    auto bucket = [&](const Cand* c) { return static_cast<int>(std::floor(c->look[kind] / 0.05f)); };
    std::stable_sort(list.begin(), list.end(), [&](const Cand* a, const Cand* b) {
        if (pref(a) != pref(b))
            return pref(a) > pref(b);
        if (bucket(a) != bucket(b))
            return bucket(a) > bucket(b);
        return a->travelWorst > b->travelWorst;
    });
    Result r;
    // (Three dozen at a time, till one is clear with every vertex: the first dozens alone were tried before, and 774 clear placements by every third
    // vertex gave the left hand over the top none, 2026-12-21.)
    for (size_t start = 0; start < list.size() && !r.h.present;) {
        std::vector<const Cand*> top;
        while (start < list.size() && top.size() < 36 && pref(list[start]) == pref(top.empty() ? list[start] : top[0]))
            top.push_back(list[start++]);
        struct Trial {
            leverhook::Hold h;
            bool ok = false;
            float score = -1e9f;
        };
        std::vector<Trial> trials(top.size());
        for (size_t i = 0; i < top.size(); ++i)
            trials[i].h = HoldOf(*top[i], side);
        {
            std::atomic<size_t> next{0};
            std::vector<std::thread> pool;
            for (int t = 0; t < threads; ++t)
                pool.emplace_back([&] {
                    for (size_t i = next++; i < top.size(); i = next++) {
                        const Cand& c = *top[i];
                        const Shape& d = g_shapes[c.shape];
                        float worst = 1.0f;
                        trials[i].ok = GrowBox(trials[i].h, side == 0 ? d.v : d.vr, side == 0 ? g_left : g_right, 3, worst);
                        const leverhook::Box& b = trials[i].h.box;
                        if (trials[i].ok)
                            trials[i].score = bucket(&c) * 2.0f + std::min(worst * 1000.0f, 4.0f) + (b.hi[0] - b.lo[0]) / 10.0f +
                                              ((b.hi[1] - b.lo[1]) + (b.hi[2] - b.lo[2])) / 20.0f + (kCrookHi - c.xc) * 500.0f;
                    }
                });
            for (std::thread& t : pool)
                t.join();
        }
        std::vector<size_t> order(top.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return trials[a].score > trials[b].score; });
        for (size_t i : order) {
            if (!trials[i].ok)
                continue;
            const Cand& c = *top[i];
            const Shape& d = g_shapes[c.shape];
            leverhook::Hold h = trials[i].h;
            float worst = 1.0f;
            if (!GrowBox(h, side == 0 ? d.v : d.vr, side == 0 ? g_left : g_right, 1, worst))
                continue;
            h.present = true;
            h.clearance = std::round(worst * 10000.0f) / 10.0f;
            r.h = h, r.shape = c.shape, r.cand = c;
            break;
        }
    }
    if (r.h.present)
        return r;
    // Withdrawn: its best miss with the look (the most clear over the travel), for the record and the pictures.
    const Cand* miss = nullptr;
    for (const Cand& o : g_cands)
        if (o.look[kind] >= kLook && (!miss || pref(&o) > pref(miss) || (pref(&o) == pref(miss) && o.travelWorst > miss->travelWorst)))
            miss = &o;
    if (miss) {
        r.h = HoldOf(*miss, side);
        r.h.present = false;
        r.shape = miss->shape, r.cand = *miss;
    }
    return r;
}

bool InRange(const float (&joints)[4][3], int family) {
    const float(*range)[2] = kPhotoRange[family];
    for (int k = 0; k < 3; ++k)
        if (joints[0][k] < range[k][0] || joints[0][k] > range[k][1])
            return false;
    return true;
}

void PrintFit(const Result& r, int side, int kind) {
    if (r.shape < 0) {
        std::printf("  the %s hand %s: nothing near (no placement with the index on the knob and the look)\n", kHand[side], kKind[kind]);
        return;
    }
    const Shape& d = g_shapes[r.shape];
    const Cand& c = r.cand;
    std::printf("  the %s hand %s%s: photo %d's shape, index %.0f/%.0f/%.0f, the others %.0f/%.0f/%.0f, the thumb's last %.0f | s %+.0f tw %+.0f tilt %+.0f yaw %+.0f "
                "x %.3f\n"
                "    at rest: the index to the gun %+.1f mm, on the post %+.1f; the rest %+.1f, the thumb %+.1f; over the travel and its let-go the worst %+.1f mm at %.0f cm\n"
                "    middle (%+.3f %+.3f %+.3f), palm (%+.2f %+.2f %+.2f), fingers (%+.2f %+.2f %+.2f), wrist (%+.3f %+.3f %+.3f); looks over %.2f, from below %.2f\n",
                kHand[side], kKind[kind], r.h.present ? "" : " (WITHDRAWN: its best miss)", d.def.family + 1, d.def.joints[0][0], d.def.joints[0][1], d.def.joints[0][2],
                d.def.joints[1][0], d.def.joints[1][1], d.def.joints[1][2], d.def.thumb[5], c.s, c.tw, c.tau, c.psi, c.xc, c.rest.fixedIndex * 1000.0f, c.rest.postIndex * 1000.0f,
                c.rest.fixedRest * 1000.0f, c.rest.fixedThumb * 1000.0f, c.travelWorst * 1000.0f, c.travelAt * 100.0f, c.middle[0], c.middle[1], c.middle[2], c.palm[0],
                c.palm[1], c.palm[2], c.along[0], c.along[1], c.along[2], c.wrist[0], c.wrist[1], c.wrist[2], c.look[0], c.look[1]);
    if (r.h.present)
        std::printf("    its box: roll %+.0f..%+.0f, tilt %+.0f..%+.0f, yaw %+.0f..%+.0f degrees; clear by %+.1f mm at every point of it, the travel and the let-go\n",
                    r.h.box.lo[0], r.h.box.hi[0], r.h.box.lo[1], r.h.box.hi[1], r.h.box.lo[2], r.h.box.hi[2], r.h.clearance);
}

// Where a hold (unturned) is worst over the travel, held and slid off at the let-go: each centimetre whose worst is under half a millimetre, its part and
// finger (for the record: why a hook is withdrawn, or what it nearly touches).
void Explain(const Result& r, int side) {
    if (r.shape < 0)
        return;
    static const char* const kFingerName[6] = {"the palm", "the thumb", "the index", "the middle finger", "the ring finger", "the little finger"};
    std::vector<float> v;
    if (side == 0)
        SkinLeft(r.h.fingers, v);
    else
        SkinRight(r.h.fingers, v);
    const std::vector<GVert>& verts = side == 0 ? g_left : g_right;
    const float zero[3] = {};
    std::printf("    unturned, by the cm drawn back (held | slid off), where under +0.5 mm:");
    int said = 0;
    for (int cm = 0; cm <= 15; ++cm) {
        const float back = std::min(cm * 0.01f, kTravel);
        Pose p, ps;
        HoldPose(r.h, zero, back, 0.0f, p);
        HoldPose(r.h, zero, back, leverhook::kLetOut, ps);
        const Worst a = WorstOf(v, verts, p, back, false), b = WorstOf(v, verts, ps, back, true);
        if (a.gap >= 0.0005f && b.gap >= 0.0005f)
            continue;
        std::printf("%s %d: %+.1f %s, %s | %+.1f %s, %s", said++ % 2 ? "" : "\n     ", cm, a.gap * 1000.0f, a.part, kFingerName[std::clamp(a.finger + 1, 0, 5)],
                    b.gap * 1000.0f, b.part, kFingerName[std::clamp(b.finger + 1, 0, 5)]);
    }
    std::printf("%s\n", said ? "" : " none");
}

// ---- the header ----
void WriteFloats(FILE* f, const float* v, int n) {
    std::fputc('{', f);
    for (int i = 0; i < n; ++i)
        std::fprintf(f, "%s%.7ff", i ? ", " : "", v[i] == 0.0f ? 0.0 : static_cast<double>(v[i]));
    std::fputc('}', f);
}
bool WriteHeader(const char* path, const Result (&res)[2][2], float indexRadius) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "w") || !f)
        return false;
    char date[32];
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &now);
    std::strftime(date, sizeof(date), "%Y-%m-%d", &tm);
    std::fprintf(f, "#pragma once\n");
    std::fprintf(f, "// WRITTEN BY tools/hookfit.cpp (%s, from the main checkout's dumps: build\\guns\\scarh.bin, the gloves' mesh_13755_15051, the ACOG's\n"
                    "// mesh_9273_12): never edited by hand. \"hookfit <dumps> --write src\\scarhhook.h\" writes it again, \"hookfit <dumps> --check\" holds it to\n"
                    "// the dumps (the gloves as drawn), \"hookfit <dumps> --pics <folder>\" draws it. The SCAR-H's charging handle hooked by the index finger\n"
                    "// (src/leverhook.h; the owner's two photos of 2026-12-09; docs/research/scar-h.md section 13): each hand's hook over the top (photo 1: the back\n"
                    "// of the hand up, the index hooked down in front of the knob) and from below (photo 2: a fist, the index raised, its end curled over the\n"
                    "// knob's front, the palm toward it), clear of the gun's collision shape, the kit's ACOG at its socket, the seated magazine (a box) and the\n"
                    "// knob's post, at every point of its box every 5 degrees, at every centimetre of the %.1f cm travel and slid %.1f cm off the post at the\n"
                    "// let-go. Clear: no deeper than 1.5 mm into anything; the index on the post, from 2.5 mm into it to 1.0 off it. The tables are the left\n"
                    "// glove's layout (hands.cpp flips them onto the right glove); each hold is its own hand's (the right's placed as the left glove on the gun\n"
                    "// mirrored, then mirrored back into the right glove's own bind space; every hand measured with its own glove's mesh as drawn).\n",
                 date, kTravel * 100.0f, leverhook::kLetOut * 100.0f);
    std::fprintf(f, "\n#include \"leverhook.h\"\n\nnamespace scarhhook {\n\n");
    for (int side = 0; side < 2; ++side)
        for (int kind = 0; kind < 2; ++kind) {
            const Result& r = res[side][kind];
            if (!r.h.present) {
                std::fprintf(f, "// The %s hand %s: WITHDRAWN, no clear fit", kHand[side], kKind[kind]);
                if (r.shape >= 0)
                    std::fprintf(f, " (its best miss with the look %.1f mm into the gun, its ACOG, its magazine or the post at %.0f cm of the travel)",
                                 -r.cand.travelWorst * 1000.0f, r.cand.travelAt * 100.0f);
                std::fprintf(f, ".\n");
                continue;
            }
            const Shape& d = g_shapes[r.shape];
            const float(*range)[2] = kPhotoRange[d.def.family];
            const bool own = d.def.family == kind;
            std::fprintf(f, "// The %s hand %s: photo %d's shape%s (its index read %.0f to %.0f, %.0f to %.0f and %.0f to %.0f degrees; fitted %.0f/%.0f/%.0f), the\n"
                            "// hand's middle at (%.3f %.3f %.3f) on the gun, the palm (%.2f %.2f %.2f), the fingers (%.2f %.2f %.2f); its box roll %.0f..%.0f, tilt\n"
                            "// %.0f..%.0f, yaw %.0f..%.0f; clear by %.1f mm.\n",
                         kHand[side], kKind[kind], d.def.family + 1, own ? "" : " (A FALLBACK: the other photo's)", range[0][0], range[0][1], range[1][0], range[1][1],
                         range[2][0], range[2][1], d.def.joints[0][0], d.def.joints[0][1], d.def.joints[0][2], r.cand.middle[0], r.cand.middle[1], r.cand.middle[2],
                         r.cand.palm[0], r.cand.palm[1], r.cand.palm[2], r.cand.along[0], r.cand.along[1], r.cand.along[2], r.h.box.lo[0], r.h.box.hi[0], r.h.box.lo[1],
                         r.h.box.hi[1], r.h.box.lo[2], r.h.box.hi[2], r.h.clearance);
        }
    std::fprintf(f, "inline constexpr leverhook::Hooks kHooks{\n    {{%.4ff, %.4ff, %.4ff}, {%.4ff, %.4ff, %.4ff}},  // the post: its axis from the receiver's side to its cap\n",
                 kPostLo, kKnobY, kKnobZ, kPostHi, kKnobY, kKnobZ);
    std::fprintf(f, "    %.4ff,  // its radius\n    %.4ff,  // the index finger's thickness about its joints' line, its mesh's farthest\n    {\n", kPostR, indexRadius);
    for (int side = 0; side < 2; ++side) {
        std::fprintf(f, "        {\n            // the %s hand\n", kHand[side]);
        for (int kind = 0; kind < 2; ++kind) {
            const leverhook::Hold& h = res[side][kind].h;
            std::fprintf(f, "            // %s\n", kKind[kind]);
            if (!h.present) {
                std::fprintf(f, "            leverhook::Hold{},\n");
                continue;
            }
            std::fprintf(f, "            leverhook::Hold{true,\n                            ");
            WriteFloats(f, h.hold, 12);
            std::fprintf(f, ",\n                            {");
            for (int b = 0; b < handpose::kBones; ++b) {
                if (b)
                    std::fprintf(f, ",\n                             ");
                WriteFloats(f, h.fingers[b], 12);
            }
            std::fprintf(f, "},\n                            ");
            WriteFloats(f, h.crook, 3);
            std::fprintf(f, ",\n                            {");
            for (int j = 0; j < 4; ++j) {
                if (j)
                    std::fprintf(f, ", ");
                WriteFloats(f, h.index[j], 3);
            }
            std::fprintf(f, "},\n                            {");
            WriteFloats(f, h.box.lo, 3);
            std::fprintf(f, ", ");
            WriteFloats(f, h.box.hi, 3);
            std::fprintf(f, "},\n                            %.1ff,\n                            {", h.clearance);
            for (int fi = 0; fi < 4; ++fi) {
                if (fi)
                    std::fprintf(f, ", ");
                WriteFloats(f, h.joints[fi], 3);
            }
            std::fprintf(f, "},\n                            ");
            WriteFloats(f, h.thumb, 6);
            std::fprintf(f, "},\n");
        }
        std::fprintf(f, "        },\n");
    }
    std::fprintf(f, "    }};\n\n}  // namespace scarhhook\n");
    std::fclose(f);
    return true;
}

// ---- the check: the header as built in, against the dumps, the gloves as drawn ----
int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
int CheckAll() {
    char what[900];
    for (int side = 0; side < 2; ++side)
        for (int kind = 0; kind < 2; ++kind) {
            const leverhook::Hold& h = scarhhook::kHooks.hand[side][kind];
            const std::string name = std::string("the ") + kHand[side] + " hand " + kKind[kind];
            if (!h.present) {
                std::printf("INFO %s: withdrawn (no clear fit: src/scarhhook.h says why); a squeeze there gets the other hook or the fist as before\n", name.c_str());
                continue;
            }
            // The crook on the knob's axis, over the post.
            float pivot[3];
            leverhook::Pivot(h, pivot);
            const float off = std::sqrt((pivot[1] - kKnobY) * (pivot[1] - kKnobY) + (pivot[2] - kKnobZ) * (pivot[2] - kKnobZ));
            std::snprintf(what, sizeof(what), "%s: its crook on the knob's axis (%.3f mm off it) at x %.4f (the post %.4f to its cap %.4f; the crook kept within %.4f)",
                          name.c_str(), off * 1000.0f, pivot[0], kPostLo, kPostHi, kCrookHi);
            Check(off < 0.0001f && pivot[0] >= kPostLo && pivot[0] <= kCrookHi + 0.0001f, what);
            // The table is the recorded joints' (PoseJoints), and they are the photo's reading (or the other photo's: a fallback, named).
            float bones[handpose::kBones][12];
            PoseOf(h.joints, h.thumb, bones);
            float worstTable = 0.0f;
            for (int b = 0; b < handpose::kBones; ++b)
                for (int i = 0; i < 12; ++i)
                    worstTable = std::max(worstTable, std::fabs(bones[b][i] - h.fingers[b][i]));
            std::snprintf(what, sizeof(what), "%s: its fingers' table is PoseJoints of its joints (index %.0f/%.0f/%.0f; %.2g off at most)", name.c_str(), h.joints[0][0],
                          h.joints[0][1], h.joints[0][2], worstTable);
            Check(worstTable < 1e-5f, what);
            const bool own = InRange(h.joints, kind), other = InRange(h.joints, 1 - kind);
            const float(*range)[2] = kPhotoRange[kind];
            std::snprintf(what, sizeof(what), "%s: its index %.0f/%.0f/%.0f in photo %d's reading (%.0f..%.0f, %.0f..%.0f, %.0f..%.0f)%s", name.c_str(), h.joints[0][0],
                          h.joints[0][1], h.joints[0][2], kind + 1, range[0][0], range[0][1], range[1][0], range[1][1], range[2][0], range[2][1],
                          own ? "" : other ? ": NOT, the other photo's (a fallback, named)" : ": NEITHER photo's");
            Check(own || other, what);
            // Its index points as posed.
            float j[4][3];
            IndexOf(h.fingers, j);
            float worstIndex = 0.0f;
            const float sx = side == 1 ? -1.0f : 1.0f;
            for (int a = 0; a < 4; ++a)
                for (int k = 0; k < 3; ++k)
                    worstIndex = std::max(worstIndex, std::fabs(j[a][k] * (k == 0 ? sx : 1.0f) - h.index[a][k]));
            std::snprintf(what, sizeof(what), "%s: its index's joints and tip are the table's (%.2g m off at most)", name.c_str(), worstIndex);
            Check(worstIndex < 1e-5f, what);
            // The glove as drawn (the left's mesh by the table; the right's own mesh by the table flipped onto it), every point of the box every 5 degrees,
            // every centimetre of the travel, held and slid off.
            std::vector<float> v;
            if (side == 0)
                SkinLeft(h.fingers, v);
            else
                SkinRight(h.fingers, v);
            const std::vector<GVert>& verts = side == 0 ? g_left : g_right;
            float worst = 1.0f, worstOn = 1.0f, mostOn = -1.0f, worstSlid = 1.0f, worstBoth = 1.0f;
            int points = 0, bad = 0;
            std::string where;
            for (float r = h.box.lo[0]; r <= h.box.hi[0] + 0.01f; r += kBoxStep)
                for (float t = h.box.lo[1]; t <= h.box.hi[1] + 0.01f; t += kBoxStep)
                    for (float y = h.box.lo[2]; y <= h.box.hi[2] + 0.01f; y += kBoxStep)
                        for (int cm = 0; cm <= 15; ++cm) {
                            const float back = std::min(cm * 0.01f, kTravel), angles[3] = {r, t, y};
                            Pose p, ps;
                            HoldPose(h, angles, back, 0.0f, p);
                            HoldPose(h, angles, back, leverhook::kLetOut, ps);
                            const Gaps g = Measure(v, verts, p, back, false, 1), gs = Measure(v, verts, ps, back, true, 1);
                            ++points;
                            worst = std::min(worst, g.Worst());
                            worstOn = std::min(worstOn, g.postIndex), mostOn = std::max(mostOn, g.postIndex);
                            worstSlid = std::min({worstSlid, gs.Fixed(), gs.postIndex, gs.postRest, gs.postThumb});
                            worstBoth = std::min({worstBoth, g.Worst(), gs.Fixed()});
                            if (!Clear(g) || !On(g) || !ClearSlid(gs)) {
                                if (!bad) {
                                    char at[200];
                                    std::snprintf(at, sizeof(at), " (the first at roll %+.0f tilt %+.0f yaw %+.0f, %d cm back: %+.1f mm, the index on the post %+.1f, slid %+.1f)",
                                                  r, t, y, cm, g.Worst() * 1000.0f, g.postIndex * 1000.0f, std::min(gs.Fixed(), gs.postIndex) * 1000.0f);
                                    where = at;
                                }
                                ++bad;
                            }
                        }
            std::snprintf(what, sizeof(what),
                          "%s, the %s glove as drawn: every point of its box (roll %+.0f..%+.0f, tilt %+.0f..%+.0f, yaw %+.0f..%+.0f) every 5 degrees at every cm of the "
                          "travel, %d poses: %d not clear; the worst %+.1f mm into the gun, its ACOG, its magazine or the post, the index on the post %+.1f to %+.1f mm, "
                          "slid off at the let-go %+.1f mm clear of the gun and the post's way home%s",
                          name.c_str(), kHand[side], h.box.lo[0], h.box.hi[0], h.box.lo[1], h.box.hi[1], h.box.lo[2], h.box.hi[2], points, bad, worst * 1000.0f,
                          worstOn * 1000.0f, mostOn * 1000.0f, worstSlid * 1000.0f, where.c_str());
            Check(bad == 0, what);
            std::snprintf(what, sizeof(what), "%s: the header's clearance %.1f mm is what's measured (%.1f)", name.c_str(), h.clearance, worstBoth * 1000.0f);
            Check(std::fabs(worstBoth * 1000.0f - h.clearance) < 0.15f, what);
        }
    // A SCAR-H with its irons and no optic (none in the campaign's kits: Kaffarov's has an RX01, not run): said, not held to.
    if (g_ironsField.loaded) {
        g_acog = false;
        for (int side = 0; side < 2; ++side)
            for (int kind = 0; kind < 2; ++kind) {
                const leverhook::Hold& h = scarhhook::kHooks.hand[side][kind];
                if (!h.present)
                    continue;
                std::vector<float> v;
                if (side == 0)
                    SkinLeft(h.fingers, v);
                else
                    SkinRight(h.fingers, v);
                float worst = 1.0f;
                const float zero[3] = {};
                for (int cm = 0; cm <= 15; ++cm) {
                    const float back = std::min(cm * 0.01f, kTravel);
                    Pose p;
                    HoldPose(h, zero, back, 0.0f, p);
                    worst = std::min(worst, Measure(v, side == 0 ? g_left : g_right, p, back, false, 1).Worst());
                }
                std::printf("INFO the %s hand %s on a SCAR-H with its irons and no optic: the worst %+.1f mm over the travel, unturned\n", kHand[side], kKind[kind],
                            worst * 1000.0f);
            }
        g_acog = true;
    }
    std::printf("hookfit --check: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}

// ---- the pictures ----
Mesh g_gun, g_acogMesh;
constexpr float kGunColour[4][3] = {{0.40f, 0.40f, 0.42f}, {0.42f, 0.45f, 0.55f}, {0.75f, 0.30f, 0.25f}, {0.45f, 0.45f, 0.47f}};  // trigger, magazine, slide, frame
constexpr float kAcogColour[3] = {0.30f, 0.32f, 0.36f};
constexpr float kFingerColour[6][3] = {{0.62f, 0.52f, 0.42f}, {0.55f, 0.45f, 0.38f}, {1.0f, 0.55f, 0.10f}, {0.62f, 0.52f, 0.42f}, {0.58f, 0.49f, 0.40f}, {0.55f, 0.46f, 0.38f}};
constexpr float kInside[3] = {1.0f, 0.1f, 0.9f};

// One state of a hand on the gun drawn from four sides into an 800 x 800 picture: the gun (its slide drawn back), its ACOG, the hand (its index orange;
// any of its triangles with a corner more than 1.5 mm inside the gun, its ACOG or its magazine magenta).
void DrawState(const char* path, const std::vector<float>& v, int side, const float* glove, float back) {
    Image img(2 * kTile, 2 * kTile);
    const View views[4] = {MakeView(0, 0, 1, 0, 1, 0), MakeView(-1, 0, 0, 0, 1, 0), MakeView(0, -1, 0, 0, 0, 1), MakeView(-0.45f, 0.5f, -0.75f, 0, 1, 0)};
    const float centre[3] = {0.035f, kKnobY - 0.005f, kKnobZ - back - 0.02f};
    const float scale = kTile / 0.24f;
    const std::vector<GVert>& verts = side == 0 ? g_left : g_right;
    const std::vector<int>& tris = side == 0 ? g_leftTris : g_rightTris;
    std::vector<float> on(verts.size() * 3);
    std::vector<uint8_t> in(verts.size(), 0);
    for (size_t i = 0; i < verts.size(); ++i) {
        Apply(glove, &v[i * 3], &on[i * 3]);
        in[i] = FixedGap(&on[i * 3]) < kClear;
    }
    for (int view = 0; view < 4; ++view) {
        const int tx = (view % 2) * kTile, ty = (view / 2) * kTile;
        for (size_t t = 0; t + 2 < g_gun.tris.size(); t += 3) {
            float p[3][3];
            const int part = g_gun.part[g_gun.tris[t]];
            for (int c = 0; c < 3; ++c) {
                std::memcpy(p[c], &g_gun.pos[g_gun.tris[t + c] * 3], sizeof(p[c]));
                if (part == scarhrows::kSlideBone)
                    p[c][2] -= back;
            }
            DrawTriangle(img, tx, ty, views[view], centre, scale, p[0], p[1], p[2], kGunColour[std::clamp(part, 0, 3)]);
        }
        for (size_t t = 0; t + 2 < g_acogMesh.tris.size(); t += 3)
            DrawTriangle(img, tx, ty, views[view], centre, scale, &g_acogMesh.pos[g_acogMesh.tris[t] * 3], &g_acogMesh.pos[g_acogMesh.tris[t + 1] * 3],
                         &g_acogMesh.pos[g_acogMesh.tris[t + 2] * 3], kAcogColour);
        for (size_t t = 0; t + 2 < tris.size(); t += 3) {
            const int a = tris[t], b = tris[t + 1], c = tris[t + 2];
            const bool inside = in[a] || in[b] || in[c];
            DrawTriangle(img, tx, ty, views[view], centre, scale, &on[a * 3], &on[b * 3], &on[c * 3], inside ? kInside : kFingerColour[std::clamp(verts[a].finger + 1, 0, 5)]);
        }
    }
    img.Save(path);
}
void DrawHold(const std::string& folder, const std::string& name, int side, const leverhook::Hold& h) {
    std::vector<float> v;
    if (side == 0)
        SkinLeft(h.fingers, v);
    else
        SkinRight(h.fingers, v);
    struct State {
        const char* tag;
        float angles[3];
        float back, slide;
        bool box;  // needs a box (a fitted hook's)
    };
    const State states[6] = {{"rest", {0, 0, 0}, 0.0f, 0.0f, false},
                             {"back7", {0, 0, 0}, kTravel * 0.5f, 0.0f, false},
                             {"back14", {0, 0, 0}, kTravel, 0.0f, false},
                             {"rolllo", {h.box.lo[0], 0, 0}, 0.0f, 0.0f, true},
                             {"rollhi", {h.box.hi[0], 0, 0}, 0.0f, 0.0f, true},
                             {"letgo", {0, 0, 0}, kTravel * 0.5f, leverhook::kLetOut, false}};
    for (const State& s : states) {
        if (s.box && !h.present)
            continue;
        float g[12];
        leverhook::Placed(h, s.angles, s.back, g);
        g[3] += s.slide;
        DrawState((folder + "\\" + name + "_" + s.tag + ".bmp").c_str(), v, side, g, s.back);
    }
}

}  // namespace

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 3) {
        std::fprintf(stderr, "usage: hookfit <dumps> (--write <header> | --check | --pics <folder>) [--threads N]\n");
        return 1;
    }
    const std::string dumps = argv[1];
    const char* write = nullptr;
    const char* pics = nullptr;
    bool check = false;
    int threads = 2;
    for (int i = 2; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--write") && i + 1 < argc)
            write = argv[++i];
        else if (!std::strcmp(argv[i], "--pics") && i + 1 < argc)
            pics = argv[++i];
        else if (!std::strcmp(argv[i], "--check"))
            check = true;
        else if (!std::strcmp(argv[i], "--threads") && i + 1 < argc)
            threads = std::clamp(std::atoi(argv[++i]), 1, 8);
    }
    // The dumps: the gun's shape, the gloves, the ACOG (and the irons, for the record).
    const std::wstring shapePath(dumps.begin(), dumps.end());
    const bool haveShape = gunshape::Load((shapePath + L"\\guns\\scarh.bin").c_str());
    const bool haveGloves = haveShape && LoadGloves(dumps);
    Mesh irons;
    const float noOffset[3] = {};
    const bool haveAcog = haveGloves && LoadRigid(dumps, 9273, 12, kAcogSocket, g_acogMesh);
    const bool haveIrons = haveAcog && LoadRigid(dumps + "\\gamemesh\\scar_h_sight_1p_mesh", static_cast<int>(scarhrows::kIronsCount),
                                                 static_cast<int>(scarhrows::kIronsStart), noOffset, irons);
    if (!haveShape || !haveGloves || !haveAcog) {
        std::printf("SKIPPED: hookfit needs %s in %s (the main checkout's build\\: guns\\scarh.bin, mesh_13755_15051_*, mesh_9273_12_*); nothing checked, "
                    "NOTHING PASSED\n",
                    !haveShape ? "the SCAR-H's shape" : !haveGloves ? "the gloves' dump" : "the ACOG's dump", dumps.c_str());
        return check ? 0 : 1;
    }
    MakeField(g_acogMesh, g_acogField);
    if (haveIrons)
        MakeField(irons, g_ironsField);
    std::printf("the dumps in %s: the gloves %zu and %zu vertices (left, right), %zu and %zu triangles; the ACOG %zu triangles, x %.4f to %.4f, y %.4f to %.4f, "
                "z %.4f to %.4f, %d voxels inside it%s; the irons %s\n",
                dumps.c_str(), g_left.size(), g_right.size(), g_leftTris.size() / 3, g_rightTris.size() / 3, g_acogMesh.tris.size() / 3, g_acogField.lo[0], g_acogField.hi[0],
                g_acogField.lo[1], g_acogField.hi[1], g_acogField.lo[2], g_acogField.hi[2], g_acogField.inside,
                g_acogField.inside < 1000 ? " (NOT closed: its surface alone)" : " (closed)", haveIrons ? "loaded" : "not found");
    handpose::Joints(g_joints);
    {
        // The index's mean thickness about its joints' line, the hand open (the crook's distance from its bones: the post's radius and this).
        const float open[4][3] = {}, thumb[6] = {};
        float bones[handpose::kBones][12], j[4][3];
        PoseOf(open, thumb, bones);
        std::vector<float> v;
        SkinLeft(bones, v);
        IndexOf(bones, j);
        double sum = 0.0;
        int count = 0;
        for (size_t i = 0; i < g_left.size(); ++i)
            if (g_left[i].finger == 1 && g_left[i].bend > 0) {
                float d = 1e9f;
                for (int s = 0; s < 3; ++s)
                    d = std::min(d, SegDist(&v[i * 3], j[s], j[s + 1]));
                if (d < 0.02f)
                    sum += d, ++count;
            }
        g_fingerR = count ? static_cast<float>(sum / count) : 0.0085f;
    }
    if (check)
        return CheckAll();

    // The shapes: photo 1's (the index hooked deep, the other three curled as the fist, the thumb tucked along the middle finger) and photo 2's (the index
    // raised, its end curled; the fist's three; the thumb across the middle finger), joint by joint within the photos' readings.
    for (float k : {5.0f, 15.0f, 25.0f})
        for (float mm : {45.0f, 55.0f, 62.0f})
            for (float e : {40.0f, 50.0f, 62.0f})
                g_shapes.push_back({ShapeDef{0, {{k, mm, e}, {90, 102, 62}, {92, 104, 62}, {94, 104, 62}}, {0, 21, 28, 18, 40, 31}}});
    for (float k : {-15.0f, -5.0f, 0.0f, 5.0f, 15.0f})
        for (float mm : {-5.0f, 5.0f, 20.0f})
            for (float e : {20.0f, 28.0f, 35.0f})
                g_shapes.push_back({ShapeDef{1, {{k, mm, e}, {90, 102, 62}, {92, 104, 62}, {94, 104, 62}}, {0, 21, 28, 18, 40, 15}}});
    for (Shape& s : g_shapes)
        Prepare(s);
    std::printf("%zu finger shapes (photo 1's 27, photo 2's 45); the index's mean thickness %.1f mm; %d threads at idle priority\n", g_shapes.size(), g_fingerR * 1000.0f,
                threads);

    Result res[2][2];
    Result upright;  // the left hand from below held upright (the fingers straight up), for the owner's pick
    Result turnedOut;  // ... turned out off the handguard as the design's probe had it (no magazine in it), for the owner's pick
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_cands.clear();
        const ULONGLONG t0 = GetTickCount64();
        {
            std::vector<std::thread> pool;
            std::atomic<int> next{0};
            for (int t = 0; t < threads; ++t)
                pool.emplace_back([&] {
                    for (int si = next++; si < static_cast<int>(g_shapes.size()); si = next++)
                        SearchShape(si);
                });
            for (std::thread& t : pool)
                t.join();
        }
        // (The threads finish in any order: the same order every run, so the same hold.)
        std::sort(g_cands.begin(), g_cands.end(), [](const Cand& a, const Cand& b) {
            return std::tie(a.shape, a.s, a.tw, a.tau, a.psi, a.xc) < std::tie(b.shape, b.s, b.tw, b.tau, b.psi, b.xc);
        });
        size_t travelClear = 0, looks[2] = {};
        for (const Cand& c : g_cands) {
            travelClear += c.travelClear;
            for (int kind = 0; kind < 2; ++kind)
                looks[kind] += c.travelClear && c.look[kind] >= kLook;
        }
        std::printf("\nthe %s hand: %zu placements with the index on the knob, clear at rest, with a look; %zu clear over the travel and its let-go (%zu over the "
                    "top, %zu from below) (%.0f s)\n",
                    kHand[side], g_cands.size(), travelClear, looks[0], looks[1], (GetTickCount64() - t0) / 1000.0);
        for (int kind = 0; kind < 2; ++kind) {
            const ULONGLONG t1 = GetTickCount64();
            res[side][kind] = Choose(side, kind, threads);
            PrintFit(res[side][kind], side, kind);
            Explain(res[side][kind], side);
            std::printf("    (%.0f s)\n", (GetTickCount64() - t1) / 1000.0);
        }
        if (side == 0) {
            const Cand* best = nullptr;
            for (const Cand& c : g_cands)
                if (g_shapes[c.shape].def.family == 1 && c.look[1] >= kLook && c.along[1] > 0.85f && (!best || c.travelWorst > best->travelWorst))
                    best = &c;
            if (best) {
                upright.h = HoldOf(*best, 0);
                upright.h.present = false;
                upright.shape = best->shape, upright.cand = *best;
                std::printf("  the left hand from below held upright (the fingers straight up), for the owner's pick:\n");
                PrintFit(upright, 0, 1);
                Explain(upright, 0);
            }
            // The design's turned-out hand from below (its probe: the palm back and out (0.50 -0.14 -0.86), the fingers up, in and back (-0.56 0.70
            // -0.44), clear without the magazine): photo 2's placement nearest it, as it measures with the magazine and the optic.
            const float kOutPalm[3] = {0.50f, -0.14f, -0.86f}, kOutAlong[3] = {-0.56f, 0.70f, -0.44f};
            const Cand* out = nullptr;
            auto like = [&](const Cand& c) { return Dot(c.palm, kOutPalm) + Dot(c.along, kOutAlong); };
            for (const Cand& c : g_cands)
                if (g_shapes[c.shape].def.family == 1 && c.look[1] >= kLook && (!out || like(c) > like(*out) + 1e-4f ||
                                                                               (like(c) > like(*out) - 1e-4f && c.travelWorst > out->travelWorst)))
                    out = &c;
            if (out) {
                turnedOut.h = HoldOf(*out, 0);
                turnedOut.h.present = false;
                turnedOut.shape = out->shape, turnedOut.cand = *out;
                std::printf("  the left hand from below turned out off the handguard (the design's probe), for the owner's pick:\n");
                PrintFit(turnedOut, 0, 1);
                Explain(turnedOut, 0);
            }
        }
    }
    // The index's thickness about its joints' line in the fitted hooks: the farthest of its mesh (for the tests' sweeps).
    float indexRadius = 0.0f;
    for (int side = 0; side < 2; ++side)
        for (int kind = 0; kind < 2; ++kind) {
            if (!res[side][kind].h.present)
                continue;
            const Shape& d = g_shapes[res[side][kind].shape];
            for (size_t i = 0; i < g_left.size(); ++i)
                if (g_left[i].finger == 1 && g_left[i].bend > 0) {
                    float dd = 1e9f;
                    for (int s = 0; s < 3; ++s)
                        dd = std::min(dd, SegDist(&d.v[i * 3], d.j[s], d.j[s + 1]));
                    indexRadius = std::max(indexRadius, dd);
                }
        }
    std::printf("\nthe index's thickness about its joints' line, its mesh's farthest: %.1f mm\n", indexRadius * 1000.0f);
    int status = 0;
    if (write) {
        if (WriteHeader(write, res, indexRadius))
            std::printf("written: %s\n", write);
        else
            status = 1, std::printf("NOT written: %s\n", write);
    }
    if (pics) {
        CreateDirectoryA(pics, nullptr);
        if (!LoadDraw(dumps, static_cast<int>(scarhrows::kBody), scarhrows::kFrameBone, {}, g_gun, -1, 0, static_cast<int>(scarhrows::kBodyStart)))
            std::printf("no gun mesh (mesh_15030_0_*): the pictures have the hand and the ACOG alone\n");
        // The knob as the dump has it (its slide bone's vertices out on the post), against the rows.
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (size_t v = 0; v < g_gun.part.size(); ++v)
            if (g_gun.part[v] == scarhrows::kSlideBone && g_gun.pos[v * 3] > 0.011f && std::fabs(g_gun.pos[v * 3 + 1] - kKnobY) < 0.008f)
                for (int k = 0; k < 3; ++k)
                    lo[k] = std::min(lo[k], g_gun.pos[v * 3 + k]), hi[k] = std::max(hi[k], g_gun.pos[v * 3 + k]);
        std::printf("the knob in the dump: x %.4f to %.4f, y %.4f to %.4f, z %.4f to %.4f (the rows: x %.4f to %.4f, y 0.0534 to 0.0630, z 0.5504 to 0.5599)\n", lo[0],
                    hi[0], lo[1], hi[1], lo[2], hi[2], kPostLo, kPostHi);
        const char* const tag[2][2] = {{"left_over", "left_under"}, {"right_over", "right_under"}};
        for (int side = 0; side < 2; ++side)
            for (int kind = 0; kind < 2; ++kind) {
                Result r = res[side][kind];
                if (scarhhook::kHooks.hand[side][kind].present)
                    r.h = scarhhook::kHooks.hand[side][kind];  // (the header's own: what the mod draws)
                else if (r.shape < 0)
                    continue;
                DrawHold(pics, std::string(tag[side][kind]) + (r.h.present ? "" : "_miss"), side, r.h);
            }
        // The two left hands from below the design weighed, for the owner's pick: at rest and drawn back where they meet the magazine (14 cm).
        for (const Result* r : {&upright, &turnedOut}) {
            if (r->shape < 0)
                continue;
            std::vector<float> v;
            SkinLeft(r->h.fingers, v);
            const float zero[3] = {};
            for (float back : {0.0f, kTravel}) {
                float g[12];
                leverhook::Placed(r->h, zero, back, g);
                DrawState((std::string(pics) + (r == &upright ? "\\left_under_upright_" : "\\left_under_turnedout_") + (back > 0.0f ? "back14" : "rest") + ".bmp").c_str(),
                          v, 0, g, back);
            }
        }
        std::printf("pictures in %s\n", pics);
    }
    return status;
}
