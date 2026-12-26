// What hangs on a belt fed gun's feed cover, offline (src/lidmounts.h, weapon.txt "lidrides"): the game's own places on the PKP's, the M249's and the M240's
// cover against the game's recordings of their reloads (build\survey) and the leaf's own mesh; SKIP without them.
//   d1  the table: every place once, one gun once, the bodies the guns' rows have; the word
//   d2  where the cover's bone stands in its bind (kCoverBind): each gun's own reload turns its cover about that very point, for all three
//   d3  the bridge M249's ACOG through its reload: every frame of its five draws on the table's place, to a hundredth of a millimetre; so it is with the
//       place measured in the game (m249rows::kSightMount)
//   d4  the M240's side rail (714/0, 714/714) through its reloads, colour and depth: on its place, turned a quarter, in every frame; before, it stayed
//   d5  none of a gun's own bones (body, belt, box, rounds, depth pass) nor the hands' ever on one
//   d6  the PKP's leaf: at rest on the cover's back end, under the sights' line's height; lifted by lidride::Turn at 0, 45, 90 degrees it keeps its place on
//       the cover, every one of its corners the same distance from the cover's; before, up to 40 cm off it
//   d7  what isn't there: a millimetre off, half a degree off, another gun's, not a number: never
//       and On by one look at each bone's turn: as every mount tried alone by OffOf, for 200,000 bones on, by and off each one's place
//   d9  nothing else of a gun goes with its cover: in the recordings no other small draw has the cover's bone always, in one slot; where one has it now and then it
//       is in the slot the body's or its depth pass's palette has it in: what their upload left there, beyond the draw's own bones
//   d8  skin.cpp's lines: the lift, the lens left out with the cover up, the words read
// "--pictures DIR [MESHES]": the three guns with the cover at 0, 45, 90 degrees and as before at 90, from three sides.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "../src/lidmounts.h"
#include "../src/lidride.h"
#include "../src/m249rows.h"
#include "../src/pkprows.h"
#include "buildfolder.h"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
char what[600];
void Check(bool ok, const char* text) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", text);
}
void Skip(const char* text) {
    ++g_skipped;
    std::printf("SKIP %s\n", text);
}
const std::string kBuild = buildfolder::With("guns\\m416.bin");

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
void Invert(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11]);
    std::memcpy(out, r, sizeof(r));
}
void Apply(const float* m, const float* p, float* o) {
    float r[3];
    for (int k = 0; k < 3; ++k)
        r[k] = m[k * 4] * p[0] + m[k * 4 + 1] * p[1] + m[k * 4 + 2] * p[2] + m[k * 4 + 3];
    std::memcpy(o, r, sizeof(r));
}
float Dist(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
float Half(uint16_t h) {
    const int s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const float v = e == 0 ? std::ldexp(m / 1024.0f, -14) : std::ldexp(1 + m / 1024.0f, e - 15);
    return s ? -v : v;
}
std::vector<uint8_t> ReadAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

// skin.cpp's own rows: the M240's (its hinge and its bones are in skin.cpp alone; d8 reads that they are still these).
constexpr float kM240Hinge[2] = {0.068f, 0.568f};
handmag::BeltGun M240Belt() {
    handmag::BeltGun b = m249rows::kBelt;
    b.lidHinge[0] = kM240Hinge[0], b.lidHinge[1] = kM240Hinge[1];
    b.lidOpen = 103.0f * 3.14159265f / 180.0f, b.carries = false, b.mount = nullptr;
    return b;
}
const handmag::BeltGun kM240 = M240Belt();
struct Rig {
    const char* name;
    unsigned body, start;
    int frame, cover;
    unsigned depth;  // its depth pass, and its frame's bone in that
    int depthFrame;
    const handmag::BeltGun* belt;
    const char* recordings[2];
};
const Rig kRigs[] = {
    {"PKP", pkprows::kBody, pkprows::kBodyStart, pkprows::kFrameBone, pkprows::kCoverBone, pkprows::kDepth, pkprows::kDepthFrame, &pkprows::kBelt, {"PKP_empty.bin", "PKP_partial.bin"}},
    {"M249", m249rows::kBody, m249rows::kBodyStart, m249rows::kFrameBone, m249rows::kCoverBone, m249rows::kDepth, m249rows::kDepthFrame, &m249rows::kBelt, {"M249_empty.bin", "M249ACOG_reload.bin"}},
    {"M240", 27588, 2364, 3, 5, 29952, 9, &kM240, {"M240_empty.bin", "M240_partial.bin"}},
};

// A recording's records: 8 ints (count, frame, eye, start, loaded, spare, ms, bones), then the bones. body: the last body's draw before this one.
bool Records(const std::string& path, const Rig& rig, const std::function<void(unsigned, unsigned, const float*, int, const float*, const float*)>& each) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f)
        return false;
    int head[8];
    std::vector<float> bones;
    float inverse[12], cover[12];
    bool have = false;
    while (fread(head, 4, 8, f) == 8 && head[7] > 0 && head[7] <= 4096) {
        bones.resize(static_cast<size_t>(head[7]) * 12);
        if (fread(bones.data(), 48, head[7], f) != static_cast<size_t>(head[7]))
            break;
        const unsigned count = static_cast<unsigned>(head[0]), start = static_cast<unsigned>(head[3]);
        if (count == rig.body && start == rig.start) {
            Invert(&bones[static_cast<size_t>(rig.frame) * 12], inverse);
            Compose(inverse, &bones[static_cast<size_t>(rig.cover) * 12], cover);
            have = true;
        } else if (count == rig.depth && start == rig.depth && have) {  // (each view's own frame, as skin.cpp has it; the cover as the body's draw last had it on it)
            Invert(&bones[static_cast<size_t>(rig.depthFrame) * 12], inverse);
        }
        if (have)
            each(count, start, bones.data(), head[7], inverse, cover);
    }
    fclose(f);
    return have;
}

// ---- meshes ----
struct Mesh {
    bool read = false;
    std::vector<float> at;       // three for each corner, three corners a triangle, its own space
    std::vector<uint8_t> bone;   // each corner's first bone
    std::vector<float> palette;  // the dump's
};
Mesh LoadMesh(const std::string& dir, unsigned count, unsigned start) {
    Mesh m;
    const std::string name = dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
    const auto vb = ReadAll(name + "vb0.bin"), ib = ReadAll(name + "ib.bin"), bones = ReadAll(name + "bones.bin");
    std::ifstream text(name + "dump.txt");
    std::string w;
    unsigned stride = 0, offset = 0;
    while (text >> w)
        if (w == "vb") {
            std::string a, b, c;
            text >> a >> b >> stride >> c >> offset;
            break;
        }
    if (vb.empty() || !stride || ib.size() < static_cast<size_t>(start + count) * 2)
        return m;
    for (unsigned i = start; i < start + count; ++i) {
        uint16_t v, h[3];
        std::memcpy(&v, &ib[2 * static_cast<size_t>(i)], 2);
        const size_t o = offset + static_cast<size_t>(v) * stride;
        if (o + stride > vb.size())
            return m;
        std::memcpy(h, &vb[o], 6);
        for (const uint16_t c : h)
            m.at.push_back(Half(c));
        int bone = 0, most = -1;
        for (int s = 0; s < 4 && stride == 48; ++s)
            if (vb[o + 12 + s] > most)
                most = vb[o + 12 + s], bone = vb[o + 8 + s];
        m.bone.push_back(static_cast<uint8_t>(bone));
    }
    m.palette.resize(bones.size() / 4);
    if (!bones.empty())
        std::memcpy(m.palette.data(), bones.data(), bones.size());
    m.read = true;
    return m;
}

// ---- pictures: a z buffer, one light ----
struct Picture {
    int w, h;
    std::vector<uint8_t> rgb;
    std::vector<float> z;
    Picture(int a, int b) : w(a), h(b), rgb(static_cast<size_t>(a) * b * 3, 236), z(static_cast<size_t>(a) * b, 1e9f) {}
};
struct View {
    float yaw, pitch, middle[3], scale;  // from where it is looked at, degrees; pixels a metre
};
void Draw(Picture& p, int x0, int y0, int w, int h, const View& v, const std::vector<float>& at, const float* colour) {
    const float a = v.yaw * 0.0174533f, b = v.pitch * 0.0174533f;
    // toward: from the gun to the eye.
    const float toward[3] = {std::sin(a) * std::cos(b), std::sin(b), -std::cos(a) * std::cos(b)};
    float right[3] = {-toward[2], 0.0f, toward[0]};
    const float l = std::sqrt(right[0] * right[0] + right[2] * right[2]);
    right[0] /= -l, right[2] /= -l;  // (x to the gun's left: seen from behind, left is left)
    const float up[3] = {toward[1] * right[2] - toward[2] * right[1], toward[2] * right[0] - toward[0] * right[2], toward[0] * right[1] - toward[1] * right[0]};
    const float s = up[1] < 0.0f ? -1.0f : 1.0f;
    for (size_t t = 0; t + 9 <= at.size(); t += 9) {
        float q[3][3];
        for (int c = 0; c < 3; ++c) {
            const float d[3] = {at[t + c * 3] - v.middle[0], at[t + c * 3 + 1] - v.middle[1], at[t + c * 3 + 2] - v.middle[2]};
            q[c][0] = x0 + w * 0.5f - (d[0] * right[0] + d[1] * right[1] + d[2] * right[2]) * v.scale * -1.0f;
            q[c][1] = y0 + h * 0.5f - s * (d[0] * up[0] + d[1] * up[1] + d[2] * up[2]) * v.scale;
            q[c][2] = -(d[0] * toward[0] + d[1] * toward[1] + d[2] * toward[2]);
        }
        const float* A = &at[t];
        const float e1[3] = {A[3] - A[0], A[4] - A[1], A[5] - A[2]}, e2[3] = {A[6] - A[0], A[7] - A[1], A[8] - A[2]};
        float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
        const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (nl < 1e-12f)
            continue;
        const float light = 0.35f + 0.4f * std::fabs((n[0] * toward[0] + n[1] * toward[1] + n[2] * toward[2]) / nl) + 0.25f * std::fabs(n[1] / nl);
        const float area = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[2][0] - q[0][0]) * (q[1][1] - q[0][1]);
        if (std::fabs(area) < 1e-6f)
            continue;
        const int xa = (std::max)(x0, static_cast<int>((std::min)({q[0][0], q[1][0], q[2][0]}))), xb = (std::min)(x0 + w - 1, static_cast<int>((std::max)({q[0][0], q[1][0], q[2][0]})) + 1);
        const int ya = (std::max)(y0, static_cast<int>((std::min)({q[0][1], q[1][1], q[2][1]}))), yb = (std::min)(y0 + h - 1, static_cast<int>((std::max)({q[0][1], q[1][1], q[2][1]})) + 1);
        for (int y = ya; y <= yb; ++y)
            for (int x = xa; x <= xb; ++x) {
                const float fx = x + 0.5f, fy = y + 0.5f;
                const float k1 = ((fx - q[0][0]) * (q[2][1] - q[0][1]) - (q[2][0] - q[0][0]) * (fy - q[0][1])) / area;
                const float k2 = ((q[1][0] - q[0][0]) * (fy - q[0][1]) - (fx - q[0][0]) * (q[1][1] - q[0][1])) / area;
                if (k1 < 0.0f || k2 < 0.0f || k1 + k2 > 1.0f)
                    continue;
                const float depth = q[0][2] + k1 * (q[1][2] - q[0][2]) + k2 * (q[2][2] - q[0][2]);
                const size_t at_ = static_cast<size_t>(y) * p.w + x;
                if (depth >= p.z[at_])
                    continue;
                p.z[at_] = depth;
                for (int c = 0; c < 3; ++c)
                    p.rgb[at_ * 3 + c] = static_cast<uint8_t>((std::min)(255.0f, colour[c] * light));
            }
    }
}
bool SavePng(const std::string& path, const Picture& p) {
    std::vector<uint8_t> raw;
    for (int y = 0; y < p.h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), p.rgb.begin() + static_cast<size_t>(y) * p.w * 3, p.rgb.begin() + static_cast<size_t>(y + 1) * p.w * 3);
    }
    std::vector<uint8_t> z{0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (const uint8_t c : raw)
        a = (a + c) % 65521, b = (b + a) % 65521;
    for (size_t at = 0; at < raw.size(); at += 65535) {
        const uint16_t n = static_cast<uint16_t>((std::min)(raw.size() - at, static_cast<size_t>(65535)));
        z.push_back(at + n == raw.size() ? 1 : 0);
        for (const uint16_t v : {n, static_cast<uint16_t>(~n)})
            z.push_back(static_cast<uint8_t>(v)), z.push_back(static_cast<uint8_t>(v >> 8));
        z.insert(z.end(), raw.begin() + at, raw.begin() + at + n);
    }
    const uint32_t adler = b << 16 | a;
    for (int i = 3; i >= 0; --i)
        z.push_back(static_cast<uint8_t>(adler >> (8 * i)));
    std::ofstream f(path, std::ios::binary);
    const auto big = [](uint32_t v) { return std::vector<uint8_t>{static_cast<uint8_t>(v >> 24), static_cast<uint8_t>(v >> 16), static_cast<uint8_t>(v >> 8), static_cast<uint8_t>(v)}; };
    const auto chunk = [&](const char* type, const std::vector<uint8_t>& d) {
        std::vector<uint8_t> c(type, type + 4);
        c.insert(c.end(), d.begin(), d.end());
        uint32_t crc = 0xFFFFFFFFu;
        for (const uint8_t v : c) {
            crc ^= v;
            for (int k = 0; k < 8; ++k)
                crc = crc & 1 ? 0xEDB88320u ^ (crc >> 1) : crc >> 1;
        }
        const auto n = big(static_cast<uint32_t>(d.size())), e = big(~crc);
        f.write(reinterpret_cast<const char*>(n.data()), 4), f.write(reinterpret_cast<const char*>(c.data()), c.size()), f.write(reinterpret_cast<const char*>(e.data()), 4);
    };
    f.write("\x89PNG\r\n\x1a\n", 8);
    std::vector<uint8_t> h = big(static_cast<uint32_t>(p.w)), hh = big(static_cast<uint32_t>(p.h));
    h.insert(h.end(), hh.begin(), hh.end());
    for (const uint8_t v : {8, 2, 0, 0, 0})
        h.push_back(v);
    chunk("IHDR", h), chunk("IDAT", z), chunk("IEND", {});
    return static_cast<bool>(f);
}

// Every corner of a mesh on the gun's frame: its bones turned by turn where moved says so.
std::vector<float> Posed(const Mesh& m, const std::vector<float>& onFrame, const float* turn, const std::function<bool(int)>& moved) {
    std::vector<float> out;
    for (size_t i = 0; i < m.bone.size(); ++i) {
        float p[3];
        Apply(&onFrame[static_cast<size_t>(m.bone[i]) * 12], &m.at[i * 3], p);
        if (moved(m.bone[i]))
            Apply(turn, p, p);
        out.insert(out.end(), p, p + 3);
    }
    return out;
}
std::vector<float> OnFrame(const Mesh& m, int frame) {
    std::vector<float> on(m.palette.size());
    float inverse[12];
    Invert(&m.palette[static_cast<size_t>(frame) * 12], inverse);
    for (size_t b = 0; b * 12 + 12 <= on.size(); ++b)
        Compose(inverse, &m.palette[b * 12], &on[b * 12]);
    return on;
}

int Pictures(const std::string& dir, const std::string& meshes) {
    struct Part {
        const char* folder;
        unsigned count, start;
        int mount;
        float colour[3];
    };
    struct Gun {
        const Rig* rig;
        unsigned belt;
        int beltBones;
        std::vector<int> also;
        std::vector<Part> parts;
        const lidmounts::Mount* mounts;
    };
    const std::vector<Gun> guns = {
        {&kRigs[0], 2310, 5, {pkprows::kCoverAlso[0], pkprows::kCoverAlso[1], pkprows::kCoverAlso[2]}, {{"pecheneg_ironsight_1p_mesh", 3666, 0, 0, {240.0f, 150.0f, 60.0f}}}, lidmounts::kPkpMounts},
        {&kRigs[1], 2808, 0, {}, {{"", 9273, 12, 0, {240.0f, 150.0f, 60.0f}}}, lidmounts::kM249Mounts},
        {&kRigs[2], 2304, 0, {}, {{"siderail_1p_mesh", 714, 0, 17, {240.0f, 150.0f, 60.0f}}}, lidmounts::kM240Mounts},
    };
    int failed = 0;
    for (const Gun& g : guns) {
        const Mesh body = LoadMesh(kBuild, g.rig->body, g.rig->start);
        if (!body.read || body.palette.size() < 12) {
            std::printf("no mesh of the %s's body in %s\n", g.rig->name, kBuild.c_str());
            ++failed;
            continue;
        }
        const std::vector<float> on = OnFrame(body, g.rig->frame);
        const float* const lid = &on[static_cast<size_t>(g.rig->cover) * 12];
        const int w = 560, h = 470;
        // (From behind and the left, behind and the right, and the left side.)
        const View views[3] = {{35.0f, 25.0f, {0.0f, 0.18f, 0.48f}, 850.0f}, {-35.0f, 25.0f, {0.0f, 0.18f, 0.48f}, 850.0f}, {90.0f, 5.0f, {0.0f, 0.18f, 0.48f}, 850.0f}};
        Picture p(w * 4, h * 3);
        for (int c = 0; c < 4; ++c) {
            const float degrees = c == 0 ? 0.0f : c == 1 ? 45.0f : 90.0f;
            const bool before = c == 3;
            float turn[12];
            lidride::Turn(*g.rig->belt, degrees * 0.0174532925f, turn);
            const auto bodyAt = Posed(body, on, turn, [&](int b) { return b == g.rig->cover || std::find(g.also.begin(), g.also.end(), b) != g.also.end(); });
            for (int r = 0; r < 3; ++r) {
                const float grey[3] = {150.0f, 155.0f, 162.0f};
                const View& v = views[r];
                Draw(p, c * w, r * h, w, h, v, bodyAt, grey);
                for (const Part& part : g.parts) {
                    const Mesh m = LoadMesh(*part.folder ? meshes + "\\" + part.folder : kBuild, part.count, part.start);
                    if (!m.read) {
                        std::printf("no mesh %u/%u for the %s\n", part.count, part.start, g.rig->name);
                        ++failed;
                        continue;
                    }
                    float bone[12];
                    lidmounts::PlaceOf(g.mounts[part.mount], lid, bone);
                    const bool rides = !before && lidmounts::On(g.rig->body, lid, bone);
                    std::vector<float> all;
                    for (size_t i = 0; i < m.bone.size(); ++i) {
                        float q[3];
                        Apply(bone, &m.at[i * 3], q);
                        if (rides)
                            Apply(turn, q, q);
                        all.insert(all.end(), q, q + 3);
                    }
                    Draw(p, c * w, r * h, w, h, v, all, part.colour);
                }
            }
        }
        const std::string path = dir + "\\" + g.rig->name + "_lid.png";
        const bool ok = SavePng(path, p);
        std::printf("%s %s\n", ok ? "wrote" : "couldn't write", path.c_str());
        failed += !ok;
    }
    return failed;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2 && std::strcmp(argv[1], "--pictures") == 0)
        return Pictures(argv[2], argc > 3 ? argv[3] : kBuild + "\\gamemesh");
    using lidmounts::Gun;
    using lidmounts::Mount;

    // ---- d1 ----
    {
        bool twice = false, bodies = true;
        int count = 0;
        for (const Gun& g : lidmounts::kGuns) {
            for (int i = 0; i < g.count; ++i, ++count)
                for (int j = 0; j < i; ++j)
                    twice |= Dist(g.mounts[i].at, g.mounts[j].at) == 0.0f && g.mounts[i].turned == g.mounts[j].turned;
        }
        for (const Rig& r : kRigs)
            bodies &= lidmounts::GunOf(r.body) && std::strcmp(lidmounts::GunOf(r.body)->name, r.name) == 0;
        std::snprintf(what, sizeof(what), "d1 %d places on three guns' covers, none twice, the guns by their own bodies; no other gun has any", count);
        Check(!twice && bodies && std::size(lidmounts::kGuns) == 3 && !lidmounts::GunOf(0) && !lidmounts::GunOf(8874), what);
        bool on = false;
        const bool a = lidmounts::Line("lidrides 1\r", on) && on, b = lidmounts::Line("  lidrides 0", on) && !on, c = lidmounts::Line("lidrides", on) && on;
        Check(a && b && c && !lidmounts::Line("mylidrides 0", on) && !lidmounts::Line("lid 0", on) && lidmounts::kOnByDefault, "d1 the word: lidrides 1, lidrides 0, bare it's 1; no other word's; on by default");
    }

    // ---- d2 to d5, by the recordings ----
    const std::string survey = kBuild + "\\survey\\";
    for (const Rig& rig : kRigs) {
        for (const char* file : rig.recordings) {
            long bodies = 0, turned = 0;
            float pivotMost = 0.0f, openMost = 0.0f;
            const float pivot[3] = {0.0f, rig.belt->lidHinge[0], rig.belt->lidHinge[1]};
            struct Seen {
                unsigned count, start;
                long records = 0, on = 0, resting = 0, restingOn = 0;  // (resting: with the game's own cover shut, as it is while the hand lifts it)
                float off = 0.0f;
            };
            std::vector<Seen> seen = {{9273, 12}, {108, 9486}, {72, 9285}, {129, 9357}, {12, 0}, {714, 0}, {714, 714}};
            long own = 0, ownOn = 0;
            float coverWas[12] = {};
            const bool read = Records(survey + file, rig, [&](unsigned count, unsigned start, const float* bones, int n, const float* inverse, const float* cover) {
                if (count == rig.body && start == rig.start) {
                    ++bodies;
                    float at[3];
                    Apply(cover, lidmounts::kCoverBind, at);
                    pivotMost = (std::max)(pivotMost, Dist(at, pivot));
                    const float angle = std::atan2(cover[9], cover[5]);
                    turned += std::fabs(angle) > 0.05f;
                    openMost = (std::max)(openMost, std::fabs(angle));
                    std::memcpy(coverWas, cover, sizeof(coverWas));
                }
                float on[12];
                for (Seen& s : seen)
                    if (s.count == count && s.start == start) {
                        Compose(inverse, bones, on);
                        ++s.records;
                        const bool resting = std::fabs(std::atan2(cover[9], cover[5])) < 0.0005f;
                        s.resting += resting;
                        if (const Mount* m = lidmounts::On(rig.body, cover, on))
                            ++s.on, s.restingOn += resting, s.off = (std::max)(s.off, lidmounts::OffOf(*m, cover, on));
                    }
                // The gun's own draws by their bodies' and belts' counts; the hands' and arms' by theirs.
                static constexpr unsigned kOwn[][2] = {{23298, 2310}, {2310, 0}, {24291, 2808}, {2808, 0}, {987, 27099}, {27588, 2364}, {2304, 0}, {60, 2304}, {13755, 15051}, {8529, 0}, {4506, 8529}, {2016, 13035}};
                for (const auto& o : kOwn)
                    if (count == o[0] && start == o[1])
                        for (int b = 0; b < n; ++b) {
                            Compose(inverse, bones + b * 12, on);
                            ++own;
                            ownOn += lidmounts::On(rig.body, cover, on) != nullptr;
                        }
            });
            if (!read) {
                std::snprintf(what, sizeof(what), "d2 no recording %s", file);
                Skip(what);
                continue;
            }
            std::snprintf(what, sizeof(what), "d2 %s: the %s's cover opened %.1f degrees; in all %ld frames (%ld with it up) the bind's point stays on its hinge, %.2f mm off at most", file, rig.name,
                          openMost * 57.29578f, bodies, turned, pivotMost * 1000.0f);
            Check(bodies > 500 && turned > 100 && pivotMost < 0.0012f, what);
            std::snprintf(what, sizeof(what), "d5 %s: of %ld bones of the gun's own draws and the hands' none is on a mount (%ld)", file, own, ownOn);
            Check(own > 5000 && ownOn == 0, what);
            const bool acog = std::strstr(file, "ACOG") != nullptr;
            const bool m240 = rig.body == 27588;
            for (const Seen& s : seen) {
                if (!s.records || (s.count == 714) != m240 || (!acog && !m240))
                    continue;
                std::snprintf(what, sizeof(what), "%s %s: draw %u/%u on the cover's mount in %ld of its %ld records (%ld of %ld with the game's own cover shut), %.4f mm off at most", m240 ? "d4 the M240's side rail," : "d3 the M249's ACOG,", file,
                              s.count, s.start, s.on, s.records, s.restingOn, s.resting, s.off * 1000.0f);
                // (A depth pass before the body's colour draw of its picture is held to the cover of the picture before: as the game's own reload swings it, a
                // few are off by what it turned since, the first record with it shut among them.)
                Check(s.start == 714 ? s.resting > 1000 && s.restingOn + 1 >= s.resting && s.on * 100 >= s.records * 98 : s.on == s.records && s.off < 0.0001f, what);
            }
        }
    }
    {
        const float* m = m249rows::kSightMount;
        const float say[3] = {lidmounts::kCoverBind[0] + lidmounts::kM249Mounts[0].at[0], lidmounts::kCoverBind[1] + lidmounts::kM249Mounts[0].at[1], lidmounts::kCoverBind[2] + lidmounts::kM249Mounts[0].at[2]};
        std::snprintf(what, sizeof(what), "d3 the place measured in the game for it (%.5f %.5f %.5f) and the files' (%.5f %.5f %.5f): %.3f mm apart", m[0], m[1], m[2], say[0], say[1], say[2], Dist(m, say) * 1000.0f);
        Check(Dist(m, say) < 0.0001f, what);
    }

    // ---- d6: the PKP's leaf ----
    {
        const float rest[12] = {1, 0, 0, 0, 0, 1, 0, -0.07554f, 0, 0, 1, 0.42469f};  // (its cover at rest on the frame, by its recordings)
        float leaf[12];
        lidmounts::PlaceOf(lidmounts::kPkpMounts[0], rest, leaf);
        const float up = pkprows::kSights[1] + (pkprows::kSights[2] - leaf[11]) * std::tan(pkprows::kUp * 0.0174532925f);
        std::snprintf(what, sizeof(what), "d6 the leaf's bone at rest at (%.4f %.4f %.4f) on the gun: on the cover's back half, its bar's top (1.4 cm over it) at y %.4f by the sights' line's %.4f", leaf[3], leaf[7], leaf[11],
                      leaf[7] + 0.014f, up);
        Check(leaf[11] > 0.35f && leaf[11] < 0.46f && std::fabs(leaf[7] + 0.014f - up) < 0.003f, what);
        float cornersMost = 0.0f, before = 0.0f;
        bool taken = true;
        for (const float degrees : {0.0f, 45.0f, 90.0f, 93.0f}) {
            float turn[12], lid[12], moved[12];
            lidride::Turn(pkprows::kBelt, degrees * 0.0174532925f, turn);
            Compose(turn, rest, lid);
            taken &= lidmounts::On(pkprows::kBody, rest, leaf) == &lidmounts::kPkpMounts[0];
            Compose(turn, leaf, moved);
            float inLid[12], inLidRest[12], inv[12];
            Invert(lid, inv), Compose(inv, moved, inLid);
            Invert(rest, inv), Compose(inv, leaf, inLidRest);
            for (const float x : {-0.0261f, 0.0261f})
                for (const float y : {-0.014f, 0.014f})
                    for (const float z : {-0.0526f, 0.0527f}) {
                        const float p[3] = {x, y, z};
                        float a[3], b[3], c[3], d[3];
                        Apply(inLid, p, a), Apply(inLidRest, p, b);
                        cornersMost = (std::max)(cornersMost, Dist(a, b));
                        Apply(moved, p, c), Apply(leaf, p, d);
                        before = (std::max)(before, Dist(c, d));
                    }
            float on[12];
            std::memcpy(on, moved, sizeof(on));
            taken &= lidmounts::On(pkprows::kBody, lid, on) == &lidmounts::kPkpMounts[0];
        }
        std::snprintf(what, sizeof(what), "d6 at 0, 45, 90 and 93 degrees it stays on the cover, its corners %.4f mm off their places at most (before: up to %.0f cm from there)", cornersMost * 1000.0f, before * 100.0f);
        Check(taken && cornersMost < 0.00005f && before > 0.2f, what);
        Check(lidmounts::Leaf(pkprows::kBody, 3666, 0) && lidmounts::Leaf(pkprows::kBody, 3666, 3666) && !lidmounts::Leaf(24291, 3666, 0) && !lidmounts::Leaf(pkprows::kBody, 3666, 12),
              "d6 its draws: 3666/0 and its depth pass 3666/3666, on the PKP alone");

        // ---- d7 ----
        float off[12];
        std::memcpy(off, leaf, sizeof(off));
        off[7] += 0.001f;
        bool none = !lidmounts::On(pkprows::kBody, rest, off);
        std::memcpy(off, leaf, sizeof(off));
        const float c = std::cos(0.0087f), s = std::sin(0.0087f);
        off[5] = c, off[6] = -s, off[9] = s, off[10] = c;
        none &= !lidmounts::On(pkprows::kBody, rest, off);
        std::memcpy(off, leaf, sizeof(off));
        off[3] = std::numeric_limits<float>::quiet_NaN();
        none &= !lidmounts::On(pkprows::kBody, rest, off);
        off[3] = leaf[3], off[0] = std::numeric_limits<float>::quiet_NaN();
        none &= !lidmounts::On(pkprows::kBody, rest, off);
        none &= !lidmounts::On(m249rows::kBody, rest, leaf) && !lidmounts::On(8874, rest, leaf) && !lidmounts::On(pkprows::kBody, rest, rest);
        const float zero[12] = {};
        none &= !lidmounts::On(pkprows::kBody, rest, zero);
        Check(none, "d7 a millimetre off, half a degree off, not a number, another gun's, the cover's own bone, a squashed bone: none");
    }

    {
        unsigned seed = 1;
        const auto r = [&] { return static_cast<float>((seed = seed * 1664525u + 1013904223u) >> 8) / 16777216.0f * 2.0f - 1.0f; };
        long asked = 0, on = 0, other = 0;
        for (int i = 0; i < 200000; ++i) {
            const lidmounts::Gun& g = lidmounts::kGuns[i % 3];
            const Mount& m = g.mounts[(i / 3) % g.count];
            const float a = r() * 3.0f, b = r() * 0.4f, ca = std::cos(a), sa = std::sin(a), cb = std::cos(b), sb = std::sin(b);
            const float x[12] = {1, 0, 0, r(), 0, ca, -sa, r(), 0, sa, ca, r()}, y[12] = {cb, 0, sb, 0, 0, 1, 0, 0, -sb, 0, cb, 0};
            float lid[12], bone[12];
            Compose(x, y, lid);
            lidmounts::PlaceOf(m, lid, bone);
            const float place = i % 4 ? 0.0004f : 0.004f, turn = i % 5 ? 0.0008f : 0.003f;
            for (int k = 0; k < 12; ++k)
                bone[k] += r() * (k % 4 == 3 ? place : turn);
            const Mount* one = nullptr;
            bool edge = false;  // (within a thousandth of a millimetre of the limit the two sums may round apart)
            for (int k = 0; k < g.count; ++k) {
                const float off = lidmounts::OffOf(g.mounts[k], lid, bone);
                edge |= std::fabs(off - lidmounts::kSamePlace) < 1e-6f;
                if (!one && off <= lidmounts::kSamePlace)
                    one = &g.mounts[k];
            }
            if (edge)
                continue;
            ++asked, on += one != nullptr, other += lidmounts::On(g.body, lid, bone) != one;
        }
        std::snprintf(what, sizeof(what), "d7 one look at each bone's turn: of %ld bones by the places (%ld on one) %ld otherwise than each mount tried alone", asked, on, other);
        Check(asked > 190000 && on > 50000 && asked - on > 20000 && !other, what);
        // (What it costs, said only: a draw's 60 bones all turned as the cover and none on a mount, the dearest there is.)
        float bones[60][12];
        for (float (&b)[12] : bones)
            for (int k = 0; k < 12; ++k)
                b[k] = k % 5 ? r() : 1.0f;
        const float lid[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        for (float (&b)[12] : bones)
            b[1] = b[2] = b[4] = b[6] = b[8] = b[9] = 0.0f;
        for (const lidmounts::Gun& g : lidmounts::kGuns) {
            long found = 0;
            const auto from = std::chrono::steady_clock::now();
            for (int i = 0; i < 6000; ++i)
                found += lidmounts::On(g.body, lid, bones[i % 60]) != nullptr;
            const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / 100.0;
            std::printf("     d7 the %s: %.1f us for a draw's 60 bones at the dearest (%ld found)\n", g.name, us, found);
        }
    }

    // ---- d9: what else has the cover's bone ----
    for (const Rig& rig : {kRigs[0], kRigs[2]}) {
        const int depthCover = rig.body == 27588 ? 10 : -1;  // (its bone in the depth pass's palette; -1: found below)
        for (const char* file : rig.recordings) {
            struct Draw {
                unsigned count, start;
                long records = 0, with = 0, slot[64] = {};
            };
            std::vector<Draw> draws;
            const bool read = Records(survey + file, rig, [&](unsigned count, unsigned start, const float* bones, int n, const float* inverse, const float* cover) {
                Draw* d = nullptr;
                for (Draw& e : draws)
                    if (e.count == count && e.start == start)
                        d = &e;
                if (!d)
                    draws.push_back({count, start}), d = &draws.back();
                ++d->records;
                bool has = false;
                for (int b = 0; b < n && b < 64; ++b) {
                    float on[12];
                    Compose(inverse, bones + b * 12, on);
                    if (lidride::Rides(cover, on))
                        ++d->slot[b], has = true;
                }
                d->with += has;
            });
            if (!read) {
                std::snprintf(what, sizeof(what), "d9 no recording %s", file);
                Skip(what);
                continue;
            }
            int inDepth = depthCover;
            for (const Draw& d : draws)
                if (inDepth < 0 && d.count == rig.depth && d.start == rig.depth)
                    for (int b = 0; b < 64; ++b)
                        inDepth = d.slot[b] > (inDepth < 0 ? d.records / 2 : d.slot[inDepth]) ? b : inDepth;
            int others = 0, always = 0;
            long elsewhere = 0;
            for (const Draw& d : draws) {
                if ((d.count == rig.body && d.start == rig.start) || (d.count == rig.depth && d.start == rig.depth) || !d.with)
                    continue;
                ++others;
                long most = 0;
                for (int b = 0; b < 64; ++b) {
                    most = (std::max)(most, d.slot[b]);
                    if (b != rig.cover && b != inDepth)
                        elsewhere += d.slot[b];
                }
                always += d.records >= 20 && most * 2 >= d.records;
            }
            std::snprintf(what, sizeof(what), "d9 %s: %d other draws have the %s's cover's bone at times, %d of them in half their records or more; %ld times in another slot than the body's %d and its depth pass's %d", file, others,
                          rig.name, always, elsewhere, rig.cover, inDepth);
            Check(!always && !elsewhere, what);
        }
    }

    // ---- d8: skin.cpp's lines ----
    {
        std::ifstream f("src\\skin.cpp", std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        if (text.empty()) {
            Skip("d8 src\\skin.cpp isn't here (not run from the project's folder)");
        } else {
            const auto has = [&](const char* s) { return text.find(s) != std::string::npos; };
            Check(has("beltguns::OnLid(kind.bodyIndices, count, start, g_heldLidOnFrame, on, k == 0))") && has("if (mag->lid >= 0 && mag->gun->belt && (mag->gun->belt->carries || beltguns::LidRides(kind.bodyIndices))) {") &&
                      has("(mag->gun->belt->carries || beltguns::LidRides(kind.bodyIndices)) &&\r\n                             (t.heldLid > 0.0f"),
                  "d8 skin.cpp lifts what is on a mount with the cover, and looks through no sight with it up");
            Check(has("    beltguns::ReadWords(text);") && has("        beltguns::ReadWords(nullptr);"), "d8 skin.cpp reads the word, and its default without a weapon.txt");
            Check(has("constexpr handmag::BeltGun kM240Belt{{0.068f, 0.568f}, 103.0f") && has("constexpr HeldMagBones kM240Bones{&kM240Mag, 4, -1, 60, 2304, 0, {5, -1}, -1, 2,"), "d8 the M240's hinge and bones as this test has them");
        }
    }

    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
