// Fits a hand to a gun's part from the game's own hand on it, against the WHOLE gun: a turn bolt's knob (home and turned up), a magazine, a charging
// handle; either hand; then draws it from six sides. tools/magfit.cpp closes a hand on the part alone; here nothing of the hand may be deeper than the
// give in any part of the gun (the owner's rule of 2026-12-12: no finger in the mesh), the fingers named by "on" lie on the part, and the hand stays as
// near the game's own as that lets it (a cost for every millimetre and degree). The right hand is fitted as every right hand's table here is kept: the
// left hand that is its mirror image, on the gun mirrored across x = 0 (handmag::Gun::rightLever), with the right glove's own skin mirrored.
//
//   holdfit mesh=<folder> draw=<count@start> frame=<bone> part=<bone> rec=<recording> ms=<time> side=<left|right> name=<Name> out=<file.h> pic=<file.bmp>
//           [on=timrl: the fingers that should touch the part (t thumb, i index, m middle, r ring, l little); none: every finger stays as near the game's]
//           [free=1: the hand on the gun's frame as the recording has it, not with the part as it moved (a bolt's knob: the part's own move given by lift, back)]
//           [lift=<degrees about the bore> axis=<x,y> back=<mm>: the part moved so before the fit (a right side bolt turned up: positive up)]
//           [also=<count@start:own bone:the first draw's bone> ...: another draw of the gun, on its own palette]
//           [with=<folder> withdraw=<count@start> withat=<x,y,z>: a rigid mesh of its own on the gun (its scope), its middle there on the frame]
//           [leave=<bone,...>: bones of the first draw left out of the gun (a part that isn't there)]
//           [hold=<a table's file> at=<x,y,z> to=<x,y,z>: a left hand begun from another gun's fitted table, its handle's place there and here, in
//           place of rec=, ms=]
//           [shift=<x,y,z mm>] [turn=<x,y,z degrees>: the start moved, before the search]
//           [far=<mm>] [tilt=<degrees>]: how far the search may take the hand from its start (12, 12) [bend=<degrees>: a joint, 35] [give=<mm>: 1.3]
//           [tries=<n>: 12000] [seed=<n>] [span=<m across a picture: 0.26>] [asis=1: measured and drawn as the game has it, nothing moved]
//
// Prints each finger's deepest point in the gun and its nearest to the part, writes the table in src/magposes' form.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "../src/handpose.h"
#include "meshdump.h"

using namespace meshdump;

namespace {

constexpr float kDegree = 3.14159265f / 180.0f;
constexpr int kB = handpose::kBones;
constexpr int8_t kDepth[kB] = {0, 0, 3, 3, 0, 0, 0, 1, 0, 1, 3, 1, 0, 1, 0, 3, 2, 2, 1, 2, 2, 2, 3};

void Compose(const float* a, const float* b, float* out) {
    float o[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            o[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        o[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, o, sizeof(o));
}
void Invert(const float* m, float* out) {
    float o[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        o[i * 4 + 3] = -(o[i * 4] * m[3] + o[i * 4 + 1] * m[7] + o[i * 4 + 2] * m[11]);
    std::memcpy(out, o, sizeof(o));
}
void Rotation(const float* degrees, float* r) {  // about x, then y, then z
    const float a = degrees[0] * kDegree, b = degrees[1] * kDegree, c = degrees[2] * kDegree;
    const float cx = std::cos(a), sx = std::sin(a), cy = std::cos(b), sy = std::sin(b), cz = std::cos(c), sz = std::sin(c);
    const float m[9] = {cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx, sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx, -sy, cy * sx, cy * cx};
    std::memcpy(r, m, sizeof(m));
}

struct Field {
    Solid solid;
    std::vector<float> distance;
    void Make(const Mesh& mesh, const float* lo, const float* hi) {
        solid.Build(mesh, lo, hi, 0.001f, -1000);
        distance = DistanceField(solid);
    }
    // Metres to the surface, negative inside; between the cells' middles, so a millimetre's cell isn't a millimetre's error.
    float At(const float* p) const {
        float f[3];
        int c[3];
        for (int k = 0; k < 3; ++k) {
            const float at = (p[k] - solid.origin[k]) / solid.cell - 0.5f;
            c[k] = static_cast<int>(std::floor(at));
            f[k] = at - static_cast<float>(c[k]);
            if (c[k] < 0 || c[k] + 1 >= solid.n[k])
                return 0.05f;
        }
        float sum = 0.0f;
        for (int n = 0; n < 8; ++n) {
            const int x = n & 1, y = (n >> 1) & 1, z = (n >> 2) & 1;
            sum += distance[solid.At(c[0] + x, c[1] + y, c[2] + z)] * (x ? f[0] : 1 - f[0]) * (y ? f[1] : 1 - f[1]) * (z ? f[2] : 1 - f[2]);
        }
        return sum;
    }
};

std::vector<GloveVertex> g_glove;
std::vector<int> g_tris;
struct Sample {
    int v[3];
    int n;
    int part;     // 0 the palm, 1 the thumb ... 5 the little finger; -1 the cuff
    int segment;  // 0 the palm's part of it, 1 to 3
};
std::vector<Sample> g_samples;

// The right glove's own skin as the left's mirror image: its triangles in the same buffer, its bones by their twins.
bool LoadRight(const std::string& dir) {
    auto vb = ReadAll(dir + "\\mesh_13755_15051_vb0.bin"), ib = ReadAll(dir + "\\mesh_13755_15051_ib.bin");
    if (vb.size() < kGloveOffset || ib.size() < (kGloveFirst + kGloveCount) * 2u)
        return false;
    std::vector<int> index(65536, -1);
    for (int j = kGloveFirst; j + 2 < kGloveFirst + kGloveCount; j += 3) {
        int corner[3];
        bool right = true;
        for (int c = 0; c < 3; ++c) {
            uint16_t v;
            std::memcpy(&v, &ib[2 * (j + c)], 2);
            const uint8_t* o = &vb[kGloveOffset + v * kStride];
            if (index[v] < 0) {
                GloveVertex x{};
                uint16_t h[3];
                std::memcpy(h, o, 6);
                for (int k = 0; k < 3; ++k)
                    x.pos[k] = Half(h[k]) * (k == 0 ? -1.0f : 1.0f);
                int best = 0;
                bool twins = true;
                for (int s = 0; s < 4; ++s) {
                    const int bone = o[8 + s];
                    x.weight[s] = o[12 + s] / 255.0f;
                    if (x.weight[s] > 0 && (bone < handpose::kRightFirst || bone >= handpose::kRightFirst + handpose::kRightBones))
                        twins = false;
                    x.bone[s] = twins && x.weight[s] > 0 ? handpose::kLeftOfRight[bone - handpose::kRightFirst] : 0;
                    if (x.weight[s] > x.weight[best])
                        best = s;
                }
                x.finger = twins ? kFinger[x.bone[best]] : -2;
                index[v] = static_cast<int>(g_glove.size());
                g_glove.push_back(x);
            }
            right = right && g_glove[index[v]].finger != -2;
            corner[c] = index[v];
        }
        if (right) {  // (mirrored: wound the other way)
            const int turned[3] = {corner[0], corner[2], corner[1]};
            g_tris.insert(g_tris.end(), turned, turned + 3);
        }
    }
    return !g_tris.empty();
}

int BoneOf(const GloveVertex& v) {
    int best = 0;
    for (int s = 1; s < 4; ++s)
        if (v.weight[s] > v.weight[best])
            best = s;
    return v.bone[best];
}

void Samples() {
    std::vector<uint8_t> seen(g_glove.size(), 0);
    auto partOf = [](const GloveVertex& v) {
        const int b = BoneOf(v);
        return v.finger < -1 ? -2 : v.finger == -1 ? (b == 0 || b == 4 || b == 5 ? -1 : 0) : v.finger + 1;
    };
    for (size_t t = 0; t + 2 < g_tris.size(); t += 3) {
        const int* c = &g_tris[t];
        for (int k = 0; k < 3; ++k)
            if (!seen[c[k]]) {
                seen[c[k]] = 1;
                const int p = partOf(g_glove[c[k]]);
                if (p >= -1)
                    g_samples.push_back({{c[k], c[k], c[k]}, 1, p, kDepth[BoneOf(g_glove[c[k]])]});
            }
        const int p = partOf(g_glove[c[0]]);
        if (p >= -1)
            g_samples.push_back({{c[0], c[1], c[2]}, 3, p, kDepth[BoneOf(g_glove[c[0]])]});
    }
}

void Posed(const float (*bones)[12], const float* toGun, std::vector<float>& out) {
    float onGun[kB][12];
    for (int b = 0; b < kB; ++b)
        Compose(toGun, bones[b], onGun[b]);
    out.assign(g_glove.size() * 3, 0.0f);
    for (size_t i = 0; i < g_glove.size(); ++i) {
        const GloveVertex& v = g_glove[i];
        if (v.finger < -1)
            continue;
        for (int s = 0; s < 4; ++s) {
            if (v.weight[s] <= 0.0f)
                continue;
            float p[3];
            Apply(onGun[v.bone[s]], v.pos, p);
            for (int k = 0; k < 3; ++k)
                out[i * 3 + k] += v.weight[s] * p[k];
        }
    }
}

struct Measured {
    float deep[6];    // each part's deepest in the whole gun, m (negative in): 0 the palm
    float tipOn[6];   // its nearest to the part, its two outer joints
    float cuff;
};
Measured Measure(const std::vector<float>& at, const Field& gun, const Field& part) {
    Measured m;
    for (int i = 0; i < 6; ++i)
        m.deep[i] = m.tipOn[i] = 0.05f;
    m.cuff = 0.05f;
    for (const Sample& s : g_samples) {
        float p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = s.n == 1 ? at[s.v[0] * 3 + k] : (at[s.v[0] * 3 + k] + at[s.v[1] * 3 + k] + at[s.v[2] * 3 + k]) / 3.0f;
        const float d = gun.At(p);
        if (s.part < 0) {
            m.cuff = std::min(m.cuff, d);
            continue;
        }
        m.deep[s.part] = std::min(m.deep[s.part], d);
        if (s.part == 0 || s.segment >= 2)
            m.tipOn[s.part] = std::min(m.tipOn[s.part], part.At(p));
    }
    return m;
}

const char* Value(int argc, char** argv, const char* key, const char* otherwise = nullptr) {
    const size_t n = std::strlen(key);
    for (int i = 1; i < argc; ++i)
        if (!std::strncmp(argv[i], key, n) && argv[i][n] == '=')
            return argv[i] + n + 1;
    return otherwise;
}
float Number(int argc, char** argv, const char* key, float otherwise) {
    const char* v = Value(argc, argv, key);
    return v ? static_cast<float>(std::atof(v)) : otherwise;
}
void Three(const char* text, float* out) {
    if (text)
        sscanf_s(text, "%f,%f,%f", &out[0], &out[1], &out[2]);
}

constexpr float kMiddle[3] = {0.5363f, 1.0976f, 0.2092f};  // the hand's middle in the gloves' bind space (handmag.cpp's kHandInGlove)

struct Try {
    float move[3] = {}, turn[3] = {};   // the hand from its start: m, degrees about its middle
    float bend[5][3] = {};              // each joint further, degrees
};
void Apply(const Try& t, const float* startToGun, const float (*startBones)[12], float* toGun, float (*bones)[12]) {
    float r[9], middle[3];
    Rotation(t.turn, r);
    meshdump::Apply(startToGun, kMiddle, middle);
    float about[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            about[i * 4 + j] = r[i * 3 + j];
        about[i * 4 + 3] = middle[i] + t.move[i] - (r[i * 3] * middle[0] + r[i * 3 + 1] * middle[1] + r[i * 3 + 2] * middle[2]);
    }
    Compose(about, startToGun, toGun);
    std::memcpy(bones, startBones, sizeof(float) * 12 * kB);
    for (int f = 0; f < 5; ++f)
        handpose::BendFingerJoints(bones, f, t.bend[f]);
}

}  // namespace

int main(int argc, char** argv) {
    const char *mesh = Value(argc, argv, "mesh"), *drawText = Value(argc, argv, "draw"), *rec = Value(argc, argv, "rec"), *table = Value(argc, argv, "hold"), *name = Value(argc, argv, "name", "Hold");
    if (!mesh || !drawText || (!rec && !table)) {
        std::printf("holdfit: mesh=, draw=, rec= are needed (the head of tools/holdfit.cpp has them all)\n");
        return 1;
    }
    const std::string dir = mesh;
    int count = 0, start = 0;
    ParseDraw(drawText, count, start);
    const int frame = static_cast<int>(Number(argc, argv, "frame", 0)), part = static_cast<int>(Number(argc, argv, "part", 0));
    const int ms = static_cast<int>(Number(argc, argv, "ms", 0));
    const bool right = !std::strcmp(Value(argc, argv, "side", "left"), "right");
    const bool freeHand = Number(argc, argv, "free", 0) != 0, asIs = Number(argc, argv, "asis", 0) != 0;
    std::vector<int> leave;
    if (const char* l = Value(argc, argv, "leave"))
        for (const char* p = l; *p;) {
            leave.push_back(std::atoi(p));
            p = std::strchr(p, ',');
            if (!p)
                break;
            ++p;
        }
    Mesh gun, only;
    if (!LoadDraw(dir, count, frame, leave, gun, -1, 0, start) || !LoadDraw(dir, count, frame, {}, only, part, 0, start)) {
        std::printf("the gun's draw %d@%d isn't in %s\n", count, start, dir.c_str());
        return 1;
    }
    for (int i = 1; i < argc; ++i)
        if (!std::strncmp(argv[i], "also=", 5)) {
            int c = 0, s = 0, own = 0, first = 0;
            if (sscanf_s(argv[i] + 5, "%d@%d:%d:%d", &c, &s, &own, &first) != 4 || !AddDraw(dir, c, s, own, count, start, frame, first, gun))
                std::printf("(%s: not read, left out)\n", argv[i]);
        }
    if (const char* with = Value(argc, argv, "with")) {
        int c = 0, s = 0;
        unsigned stride = 0, offset = 0;
        float place[3] = {};
        Three(Value(argc, argv, "withat"), place);
        const char* text = Value(argc, argv, "withdraw", "");
        const bool named = sscanf_s(text, "%d@%d", &c, &s) == 2;
        const std::string base = std::string(with) + "\\mesh_" + std::to_string(c) + "_" + std::to_string(s) + "_";
        const auto dump = ReadAll(base + "dump.txt"), vb = ReadAll(base + "vb0.bin"), ib = ReadAll(base + "ib.bin");
        const std::string said(dump.begin(), dump.end());
        const size_t line = said.find("vb 0 stride ");
        if (!named || line == std::string::npos || sscanf_s(said.c_str() + line, "vb 0 stride %u offset %u", &stride, &offset) != 2 || stride < 8 ||
            ib.size() < static_cast<size_t>(s + c) * 2) {
            std::printf("with=%s: %s isn't there\n", with, text);
            return 1;
        }
        const int first = static_cast<int>(gun.part.size());
        for (size_t v = offset; v + stride <= vb.size(); v += stride) {
            uint16_t h[3];
            std::memcpy(h, &vb[v], 6);
            for (int k = 0; k < 3; ++k)
                gun.pos.push_back(Half(h[k]) + place[k]);
            gun.part.push_back(-1);
        }
        for (int i = 0; i + 2 < c; i += 3) {
            uint16_t v[3];
            std::memcpy(v, &ib[static_cast<size_t>(s + i) * 2], 6);
            for (int k = 0; k < 3; ++k)
                gun.tris.push_back(first + v[k]);
        }
    }
    // The part moved: turned up about the bore, drawn back.
    const float lift = Number(argc, argv, "lift", 0.0f) * kDegree, back = Number(argc, argv, "back", 0.0f) / 1000.0f;
    float axis[3] = {};
    Three(Value(argc, argv, "axis"), axis);
    {
        float knobSide = 0.0f;
        for (int v : only.tris)
            knobSide += only.pos[v * 3] - axis[0];
        const float a = knobSide < 0.0f ? -lift : lift, c = std::cos(a), s = std::sin(a);
        const auto move = [&](Mesh& m, bool all) {
            for (size_t v = 0; v < m.part.size(); ++v)
                if (all || m.part[v] == part) {
                    float* p = &m.pos[v * 3];
                    const float x = p[0] - axis[0], y = p[1] - axis[1];
                    p[0] = axis[0] + c * x - s * y, p[1] = axis[1] + s * x + c * y, p[2] -= back;
                }
        };
        if (lift != 0.0f || back != 0.0f)
            move(gun, false), move(only, false);
    }
    if (right)
        for (Mesh* m : {&gun, &only})
            for (size_t v = 0; v < m->pos.size(); v += 3)
                m->pos[v] = -m->pos[v];
    // The recording's moment: the frame, the part, the gloves.
    float startToGun[12], startBones[kB][12];
    if (table) {
        const auto text = ReadAll(table);
        std::vector<float> n;
        bool comment = false;
        for (size_t i = 0; i < text.size(); ++i) {
            const char c = static_cast<char>(text[i]);
            comment = comment ? c != '\n' : c == '/' && i + 1 < text.size() && text[i + 1] == '/';
            if (comment || !((c >= '0' && c <= '9') || c == '-') || (i && (std::isalnum(text[i - 1]) || text[i - 1] == '_')))
                continue;
            char* end = nullptr;
            const float v = std::strtof(reinterpret_cast<const char*>(&text[i]), &end);
            if (std::memchr(&text[i], '.', end - reinterpret_cast<const char*>(&text[i])))
                n.push_back(v);
            i = static_cast<size_t>(end - reinterpret_cast<const char*>(text.data()));
        }
        if (n.size() != 12 + 12 * kB) {
            std::printf("%s: %zu numbers, not a hold and its fingers\n", table, n.size());
            return 1;
        }
        float from[3] = {}, to[3] = {};
        Three(Value(argc, argv, "at"), from), Three(Value(argc, argv, "to"), to);
        Invert(n.data(), startToGun);
        for (int k = 0; k < 3; ++k)
            startToGun[k * 4 + 3] += to[k] - from[k];
        std::memcpy(startBones, n.data() + 12, sizeof(startBones));
        if (handpose::OffRigid(startBones[1]) > 0.05f)
            handpose::SkinTable(startBones, startBones);  // (one fitted on the old, widened glove)
        for (int b = 0; b < kB; ++b) {  // (each bone a turn again, about its own joint: a table blended from two)
            float pivot[3], was[3], is[3];
            handpose::Pivot(b, pivot);
            Apply(startBones[b], pivot, was);
            for (int c = 0; c < 3; ++c) {
                for (int before = 0; before < c; ++before) {
                    float on = 0.0f;
                    for (int r = 0; r < 3; ++r)
                        on += startBones[b][r * 4 + c] * startBones[b][r * 4 + before];
                    for (int r = 0; r < 3; ++r)
                        startBones[b][r * 4 + c] -= on * startBones[b][r * 4 + before];
                }
                float length = 0.0f;
                for (int r = 0; r < 3; ++r)
                    length += startBones[b][r * 4 + c] * startBones[b][r * 4 + c];
                for (int r = 0; r < 3; ++r)
                    startBones[b][r * 4 + c] /= std::sqrt(length);
            }
            Apply(startBones[b], pivot, is);
            for (int r = 0; r < 3; ++r)
                startBones[b][r * 4 + 3] += was[r] - is[r];
        }
    } else {
        auto bytes = ReadAll(rec);
        auto rest = ReadAll(dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_bones.bin");
        std::vector<float> body, glove;
        int bodyMs = 0, best = 1 << 30, bestGlove = 1 << 30;
        for (size_t o = 0; o + 32 <= bytes.size();) {
            int head[8];
            std::memcpy(head, &bytes[o], 32);
            o += 32;
            const size_t size = static_cast<size_t>(head[7]) * 48;
            if (head[7] <= 0 || head[7] > 64 || o + size > bytes.size())
                break;
            const auto take = [&](std::vector<float>& to) {
                to.resize(size / 4);
                std::memcpy(to.data(), &bytes[o], size);
            };
            if (head[0] == count && head[3] == start && std::abs(head[6] - ms) < best)
                best = std::abs(head[6] - ms), bodyMs = head[6], take(body);
            if (head[0] == 13755 && head[3] == 15051 && std::abs(head[6] - ms) < bestGlove)
                bestGlove = std::abs(head[6] - ms), take(glove);
            o += size;
        }
        if (body.empty() || glove.empty()) {
            std::printf("no frame of the gun with the gloves near %d ms in %s\n", ms, rec);
            return 1;
        }
        float frameInverse[12], seat[12], seatInverse[12], magPose[12], own[12];
        Invert(&body[frame * 12], frameInverse);
        const float* r = reinterpret_cast<const float*>(rest.data());
        float restFrame[12];
        Invert(r + frame * 12, restFrame);
        Compose(restFrame, r + part * 12, seat);
        Invert(seat, seatInverse);
        Compose(frameInverse, &body[part * 12], own);
        Compose(own, seatInverse, magPose);  // (the part from its seat, on the frame)
        float toPart[12];
        Invert(magPose, toPart);
        std::printf("%s: %d ms; the part %.1f %.1f %.1f mm from its seat\n", rec, bodyMs, magPose[3] * 1000.0f, magPose[7] * 1000.0f, magPose[11] * 1000.0f);
        float bones[kB][12];
        if (right) {
            float rightBones[handpose::kRightBones][12];
            for (int b = 0; b < handpose::kRightBones; ++b) {
                Compose(frameInverse, &glove[(handpose::kRightFirst + b) * 12], rightBones[b]);
                if (!freeHand)
                    Compose(toPart, rightBones[b], rightBones[b]);
            }
            handpose::RightToLeft(rightBones, bones);
        } else {
            for (int b = 0; b < kB; ++b) {
                Compose(frameInverse, &glove[b * 12], bones[b]);
                if (!freeHand)
                    Compose(toPart, bones[b], bones[b]);
            }
        }
        std::memcpy(startToGun, bones[1], sizeof(startToGun));
        float palmInverse[12];
        Invert(bones[1], palmInverse);
        for (int b = 0; b < kB; ++b)
            Compose(palmInverse, bones[b], startBones[b]);
    }
    if (!(right ? LoadRight(dir) : LoadGlove(dir, g_glove, g_tris))) {
        std::printf("the gloves' mesh isn't in %s\n", dir.c_str());
        return 1;
    }
    Samples();
    {
        float shift[3] = {}, turn[3] = {};
        Three(Value(argc, argv, "shift"), shift);
        Three(Value(argc, argv, "turn"), turn);
        Try t;
        for (int k = 0; k < 3; ++k)
            t.move[k] = shift[k] / 1000.0f * (right && k == 0 ? -1.0f : 1.0f), t.turn[k] = turn[k] * (right && k != 0 ? -1.0f : 1.0f);
        float toGun[12], bones[kB][12];
        Apply(t, startToGun, startBones, toGun, bones);
        std::memcpy(startToGun, toGun, sizeof(toGun));
    }
    float middle[3];
    Apply(startToGun, kMiddle, middle);
    std::printf("the hand's middle at (%.1f %.1f %.1f) mm%s\n", middle[0] * 1000.0f, middle[1] * 1000.0f, middle[2] * 1000.0f, right ? " on the mirrored gun" : "");
    Field gunField, partField;
    float lo[3], hi[3];
    for (int k = 0; k < 3; ++k)
        lo[k] = middle[k] - 0.125f, hi[k] = middle[k] + 0.125f;
    // (The whole gun in the box's way: the flood reaches its inside only through open ends, as in magfit's.)
    gunField.Make(gun, lo, hi);
    partField.Make(only, lo, hi);
    const char* on = Value(argc, argv, "on", "");
    bool touch[6] = {};
    for (const char* c = on; *c; ++c)
        for (int i = 0; i < 5; ++i)
            if (*c == "timrl"[i])
                touch[i + 1] = true;
    const float give = Number(argc, argv, "give", 1.3f) / 1000.0f, far = Number(argc, argv, "far", 12.0f) / 1000.0f, tilt = Number(argc, argv, "tilt", 12.0f),
                bendMost = Number(argc, argv, "bend", 35.0f);
    std::vector<float> at;
    const auto say = [&](const char* when, const Measured& m) {
        std::printf("%s: deepest in the gun, mm (negative in): palm %.1f, thumb %.1f, index %.1f, middle %.1f, ring %.1f, little %.1f, cuff %.1f\n", when, m.deep[0] * 1000, m.deep[1] * 1000,
                    m.deep[2] * 1000, m.deep[3] * 1000, m.deep[4] * 1000, m.deep[5] * 1000, m.cuff * 1000);
        std::printf("    nearest to the part: palm %.1f, thumb %.1f, index %.1f, middle %.1f, ring %.1f, little %.1f\n", m.tipOn[0] * 1000, m.tipOn[1] * 1000, m.tipOn[2] * 1000, m.tipOn[3] * 1000,
                    m.tipOn[4] * 1000, m.tipOn[5] * 1000);
    };
    const auto costOf = [&](const Try& t) {
        float toGun[12], bones[kB][12];
        Apply(t, startToGun, startBones, toGun, bones);
        Posed(bones, toGun, at);
        const Measured m = Measure(at, gunField, partField);
        float cost = 0.0f;
        for (int i = 0; i < 6; ++i) {
            const float in = std::max(-m.deep[i] - give, 0.0f) * 1000.0f;
            cost += in * in * 4.0f + in * 6.0f;
            if (touch[i]) {
                const float air = std::max(m.tipOn[i] - 0.0003f, 0.0f) * 1000.0f;
                cost += std::min(air * air * 0.25f + air * 0.6f, 40.0f);
            }
        }
        const float cuff = std::max(-m.cuff - 0.004f, 0.0f) * 1000.0f;
        cost += cuff * 2.0f;
        for (int k = 0; k < 3; ++k)
            cost += std::pow(t.move[k] * 1000.0f / 8.0f, 2.0f) + std::pow(t.turn[k] / 10.0f, 2.0f);
        for (int f = 0; f < 5; ++f)
            for (int j = 0; j < 3; ++j)
                cost += std::pow(t.bend[f][j] / 16.0f, 2.0f) * (f == 0 ? 1.5f : 1.0f);
        return cost;
    };
    Try best;
    {
        float toGun[12], bones[kB][12];
        Apply(best, startToGun, startBones, toGun, bones);
        Posed(bones, toGun, at);
        say("as the game has it", Measure(at, gunField, partField));
    }
    if (!asIs) {
        const int tries = static_cast<int>(Number(argc, argv, "tries", 12000.0f));
        std::mt19937 random(static_cast<unsigned>(Number(argc, argv, "seed", 1.0f)));
        std::normal_distribution<float> bell(0.0f, 1.0f);
        std::uniform_int_distribution<int> which(0, 20);
        float bestCost = costOf(best);
        float scale = 1.0f;
        for (int n = 0; n < tries; ++n) {
            scale = 1.0f - 0.92f * static_cast<float>(n) / static_cast<float>(tries);
            Try t = best;
            const int changes = 1 + (n % 3);
            for (int c = 0; c < changes; ++c) {
                const int w = which(random);
                if (w < 3)
                    t.move[w] = std::clamp(t.move[w] + bell(random) * 0.004f * scale, -far, far);
                else if (w < 6)
                    t.turn[w - 3] = std::clamp(t.turn[w - 3] + bell(random) * 5.0f * scale, -tilt, tilt);
                else
                    t.bend[(w - 6) / 3][(w - 6) % 3] = std::clamp(t.bend[(w - 6) / 3][(w - 6) % 3] + bell(random) * 14.0f * scale, -bendMost, bendMost);
            }
            const float cost = costOf(t);
            if (cost < bestCost)
                bestCost = cost, best = t;
        }
        std::printf("moved (%.1f %.1f %.1f) mm, turned (%.1f %.1f %.1f) degrees; bent", best.move[0] * 1000, best.move[1] * 1000, best.move[2] * 1000, best.turn[0], best.turn[1], best.turn[2]);
        for (int f = 0; f < 5; ++f)
            std::printf(" %c %.0f %.0f %.0f;", "timrl"[f], best.bend[f][0], best.bend[f][1], best.bend[f][2]);
        std::printf(" cost %.2f\n", bestCost);
    }
    float toGun[12], bones[kB][12], hold[12];
    Apply(best, startToGun, startBones, toGun, bones);
    Posed(bones, toGun, at);
    const Measured m = Measure(at, gunField, partField);
    say(asIs ? "as it is" : "fitted", m);
    Invert(toGun, hold);
    if (const char* out = Value(argc, argv, "out")) {
        FILE* f = nullptr;
        if (fopen_s(&f, out, "w") || !f) {
            std::printf("can't write %s\n", out);
            return 1;
        }
        std::fprintf(f, "// Fitted by tools\\holdfit.cpp on the whole gun (%s hand). In the gun at the most, mm (negative in): palm %.1f, thumb %.1f, index %.1f, middle %.1f, ring %.1f, little %.1f; "
                        "to the part: palm %.1f, thumb %.1f, index %.1f, middle %.1f, ring %.1f, little %.1f.\n", right ? "right" : "left",
                     m.deep[0] * 1000, m.deep[1] * 1000, m.deep[2] * 1000, m.deep[3] * 1000, m.deep[4] * 1000, m.deep[5] * 1000, m.tipOn[0] * 1000, m.tipOn[1] * 1000, m.tipOn[2] * 1000, m.tipOn[3] * 1000,
                     m.tipOn[4] * 1000, m.tipOn[5] * 1000);
        std::fprintf(f, "inline constexpr float k%sHold[12] = {", name);
        for (int k = 0; k < 12; ++k)
            std::fprintf(f, "%.5ff%s", hold[k], k == 11 ? "};\n" : ", ");
        std::fprintf(f, "inline constexpr float k%sFingers[handpose::kBones][12] = {\n", name);
        for (int b = 0; b < kB; ++b) {
            std::fprintf(f, "    {");
            for (int k = 0; k < 12; ++k)
                std::fprintf(f, "%.5ff%s", bones[b][k], k == 11 ? "},\n" : ", ");
        }
        std::fprintf(f, "};\n");
        fclose(f);
    }
    if (const char* pic = Value(argc, argv, "pic")) {
        // Six sides, the gun as it is (a right hand's mirrored back): from its left, its right, the muzzle, behind over the shoulder, above, below.
        constexpr int kAcross = 3, kDown = 2;
        Image img(kTile * kAcross, kTile * kDown);
        const float flip = right ? -1.0f : 1.0f;
        const auto drawn = [&](const float* p, float* o) { o[0] = p[0] * flip, o[1] = p[1], o[2] = p[2]; };
        const View views[6] = {MakeView(-1, 0, 0, 0, 1, 0), MakeView(1, 0, 0, 0, 1, 0), MakeView(0, 0, -1, 0, 1, 0), MakeView(0.25f, -0.6f, 0.75f, 0, 1, 0), MakeView(0, -1, 0, 0, 0, 1), MakeView(0.1f, 1, 0.1f, 0, 0, 1)};
        const float scale = kTile / Number(argc, argv, "span", 0.26f);
        float mid[3], handMid[3];
        Apply(toGun, kMiddle, handMid);
        drawn(handMid, mid);
        constexpr float kGun[3] = {0.28f, 0.3f, 0.36f}, kPart[3] = {0.55f, 0.55f, 0.62f};
        constexpr float kColour[6][3] = {{0.6f, 0.5f, 0.4f}, {0.9f, 0.25f, 0.2f}, {0.95f, 0.55f, 0.15f}, {0.9f, 0.85f, 0.2f}, {0.3f, 0.8f, 0.3f}, {0.3f, 0.5f, 0.95f}};
        const auto drawMesh = [&](const float* pos, const std::vector<int>& tris, auto colour) {
            for (size_t t = 0; t + 2 < tris.size(); t += 3) {
                float c[3][3];
                for (int k = 0; k < 3; ++k)
                    drawn(pos + tris[t + k] * 3, c[k]);
                for (int v = 0; v < 6; ++v)
                    DrawTriangle(img, (v % kAcross) * kTile, (v / kAcross) * kTile, views[v], mid, scale, c[0], c[1], c[2], colour(tris[t]));
            }
        };
        drawMesh(gun.pos.data(), gun.tris, [&](int v) { return gun.part[v] == part ? kPart : kGun; });
        drawMesh(at.data(), g_tris, [&](int v) { return kColour[std::clamp(g_glove[v].finger + 1, 0, 5)]; });
        img.Save(pic);
    }
    for (int i = 0; i < 6; ++i)
        if (m.deep[i] < -0.0015f)
            return 2;
    return 0;
}
