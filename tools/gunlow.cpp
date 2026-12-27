// The lowest of every gun in the hands, attachments and all, along its whole length and width (src/gunlowdata.h, for src/guntops.h: what comes to lie on a top first). From the mesh dumps
// beside the DLL, as tools/gunbodyfit.cpp reads them (taken in whole, its main left out): each gun's own draw with its magazine, its bipod and the parts drawn apart; the M416's grenade
// launcher and the foregrip, meshes of their own, each apart (they're on the gun or they aren't).
// Usage: gunlow <build folder> <out gunlowdata.h>
// A slice every centimetre along the gun: how far it reaches to its right and its left there, how low it is within 6 mm of either, how low at the lowest and from where to where that goes (tenths of a millimetre).

#include <array>
#include <map>

#define main gunbodyfit_main
#include "gunbodyfit.cpp"
#undef main

#include "../src/foregrips.h"
#include "../src/gunbodies.h"

namespace {

constexpr float kSlice = 0.01f;
struct Slice {
    int z = 0;  // centimetres
    float x[4] = {}, y[3] = {1e9f, 1e9f, 1e9f};  // (its lowest place reaches from x[1] to x[2])
};

// Its triangles' points, no further apart than 2 mm.
std::vector<std::array<float, 3>> PointsOf(const Mesh& m) {
    std::vector<std::array<float, 3>> out;
    for (size_t t = 0; t + 2 < m.tris.size(); t += 3) {
        const float *a = &m.pos[m.tris[t] * 3], *b = &m.pos[m.tris[t + 1] * 3], *c = &m.pos[m.tris[t + 2] * 3];
        float longest = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float *p = k == 0 ? a : k == 1 ? b : c, *q = k == 0 ? b : k == 1 ? c : a;
            longest = std::max(longest, std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])));
        }
        const int n = std::min(static_cast<int>(longest / 0.002f) + 1, 400);
        for (int i = 0; i <= n; ++i)
            for (int j = 0; i + j <= n; ++j) {
                const float u = static_cast<float>(i) / static_cast<float>(n), v = static_cast<float>(j) / static_cast<float>(n);
                std::array<float, 3> p;
                for (int k = 0; k < 3; ++k)
                    p[k] = a[k] + (b[k] - a[k]) * u + (c[k] - a[k]) * v;
                if (std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]))
                    out.push_back(p);
            }
    }
    return out;
}

std::vector<Slice> SlicesOf(const Mesh& m) {
    std::map<int, std::vector<std::array<float, 3>>> by;
    for (const auto& p : PointsOf(m))
        by[static_cast<int>(std::floor(p[2] / kSlice))].push_back(p);
    std::vector<Slice> out;
    for (auto& [z, points] : by) {
        // (Its sides where it's low: what's within 9 cm of the lowest there, the receiver's knobs over a thin grip not taken for the grip's.)
        Slice s;
        s.z = z;
        for (const auto& p : points)
            s.y[1] = std::min(s.y[1], p[1]);
        s.x[0] = s.x[1] = 1e9f, s.x[3] = s.x[2] = -1e9f;
        for (const auto& p : points) {
            s.x[0] = std::min(s.x[0], p[0]), s.x[3] = std::max(s.x[3], p[0]);
            if (p[1] < s.y[1] + 0.004f)
                s.x[1] = std::min(s.x[1], p[0]), s.x[2] = std::max(s.x[2], p[0]);
        }
        for (const auto& p : points) {
            if (p[0] < s.x[0] + 0.006f)
                s.y[0] = std::min(s.y[0], p[1]);
            if (p[0] > s.x[3] - 0.006f)
                s.y[2] = std::min(s.y[2], p[1]);
        }
        out.push_back(s);
    }
    return out;
}

// A gun whose dump isn't here: its shape (guns\\<name>.bin: the metal, its magazine not in it) and the points of its body below that, joined where they're one thing (no further apart than 14 cm).
std::vector<Slice> OfShape(const std::string& dir, const char* name) {
    const std::vector<uint8_t> file = ReadAll(dir + "\\guns\\" + name + ".bin");
    int n[3] = {};
    float origin[3], cell = 0.0f;
    if (file.size() < 36)
        return {};
    std::memcpy(n, &file[8], 12), std::memcpy(origin, &file[20], 12), std::memcpy(&cell, &file[32], 4);
    if (file.size() < 36 + static_cast<size_t>(n[0]) * n[1] * n[2] * 2)
        return {};
    const auto at = [&](int x, int y, int z) {
        int16_t v;
        std::memcpy(&v, &file[36 + ((static_cast<size_t>(z) * n[1] + y) * n[0] + x) * 2], 2);
        return v;
    };
    std::map<int, std::vector<std::array<float, 2>>> lows;
    for (int z = 0; z < n[2]; ++z)
        for (int x = 0; x < n[0]; ++x)
            for (int y = 0; y < n[1]; ++y)
                if (at(x, y, z) <= 0) {
                    lows[static_cast<int>(std::floor((origin[2] + z * cell) / kSlice))].push_back({origin[0] + x * cell, origin[1] + y * cell});
                    break;
                }
    std::vector<std::array<float, 3>> under;
    if (const gunbodies::Body* const body = gunbodies::For(name))
        for (int i = 0; i < body->spec->hullPoints; ++i) {
            const float* h = body->spec->hull[i];
            const auto it = lows.find(static_cast<int>(std::floor(h[2] / kSlice)));
            float low = 1e9f;
            if (it != lows.end())
                for (const auto& p : it->second)
                    low = std::min(low, p[1]);
            if (h[1] < low - 0.01f && h[1] < -0.02f)
                under.push_back({h[0], h[1], h[2]});
        }
    for (const auto& a : under)
        for (const auto& b_ : under)
            if (b_[2] >= a[2] && b_[2] - a[2] < 0.14f)
                for (float z = a[2]; z <= b_[2] + 0.002f; z += 0.004f) {
                    const float t = b_[2] - a[2] > 0.001f ? std::min((z - a[2]) / (b_[2] - a[2]), 1.0f) : 0.0f;
                    lows[static_cast<int>(std::floor(z / kSlice))].push_back({a[0] + (b_[0] - a[0]) * t, a[1] + (b_[1] - a[1]) * t});
                }
    std::vector<Slice> out;
    for (const auto& [z, points] : lows) {
        Slice s;
        s.z = z, s.x[0] = s.x[1] = 1e9f, s.x[3] = s.x[2] = -1e9f;
        for (const auto& p : points)
            s.x[0] = std::min(s.x[0], p[0]), s.x[3] = std::max(s.x[3], p[0]), s.y[1] = std::min(s.y[1], p[1]);
        for (const auto& p : points)
            if (p[1] < s.y[1] + 0.004f)
                s.x[1] = std::min(s.x[1], p[0]), s.x[2] = std::max(s.x[2], p[0]);
        for (const auto& p : points) {
            if (p[0] < s.x[0] + 0.006f)
                s.y[0] = std::min(s.y[0], p[1]);
            if (p[0] > s.x[3] - 0.006f)
                s.y[2] = std::min(s.y[2], p[1]);
        }
        out.push_back(s);
    }
    return out;
}

void Box(const char* what, const Mesh& m) {
    std::map<int, std::array<float, 6>> by;
    for (const int i : m.tris) {
        auto& b = by.try_emplace(m.bone[i], std::array<float, 6>{1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f}).first->second;
        for (int k = 0; k < 3; ++k)
            b[k] = std::min(b[k], m.pos[i * 3 + k]), b[3 + k] = std::max(b[3 + k], m.pos[i * 3 + k]);
    }
    std::printf("%s\n", what);
    for (const auto& [bone, b] : by)
        std::printf("   bone %d: %.3f %.3f %.3f .. %.3f %.3f %.3f\n", bone, b[0], b[1], b[2], b[3], b[4], b[5]);
}

std::vector<float> Placed(std::initializer_list<std::array<float, 3>> at) {
    std::vector<float> p;
    for (const auto& a : at)
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                p.push_back(j == 3 ? a[i] : i == j ? 1.0f : 0.0f);
    return p;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("gunlow <build folder> <out gunlowdata.h>\n");
        return 1;
    }
    const std::string dir = argv[1];
    std::vector<std::pair<std::string, std::vector<Slice>>> all;
    int failed = 0;
    const auto add = [&](const std::string& name, const Mesh& m) {
        Box(name.c_str(), m);
        all.push_back({name, SlicesOf(m)});
    };
    {
        meshdump::Mesh gun;
        if (meshdump::LoadGun(dir, gun)) {
            Mesh m;
            m.pos = gun.pos, m.bone.assign(gun.part.begin(), gun.part.end()), m.tris.assign(gun.tris.begin(), gun.tris.end());
            add("m416", m);
            // (Its stock, a mesh of its own that isn't dumped: by its body's own points, gunbody.h: its butt from 4.5 cm up to 7.5 down, falling away before it to its tube.)
            std::vector<Slice> stock;
            for (int z = -23; z < -2; ++z) {
                Slice s;
                const float low = z < -20 ? -0.075f : z < -10 ? -0.075f + 0.095f * static_cast<float>(z + 20) / 10.0f : 0.020f;
                s.z = z;
                for (int k = 0; k < 3; ++k)
                    s.y[k] = low;
                s.x[0] = s.x[1] = -0.012f, s.x[2] = s.x[3] = 0.012f;
                stock.push_back(s);
            }
            std::vector<Slice>& its = all.back().second;
            its.insert(its.begin(), stock.begin(), stock.end());
        } else {
            ++failed, std::printf("the M416's dump isn't there\n");
        }
    }
    for (const Gun& g : kGuns) {
        Fitted f = FitGun(dir, g);
        for (const char* const own : {"m40a5_1p_mesh", "f2000_1p_mesh"})
            if (f.mesh.tris.empty() && std::strncmp(own, g.shape, std::strlen(g.shape)) == 0)
                f = FitGun(dir + "\\gamemesh\\" + own, g);
        if (f.mesh.tris.empty()) {
            // (Its dump isn't here: from its shape, what the hands are kept out of, and below that its body's own points, its magazine's.)
            std::vector<Slice> s = OfShape(dir, g.shape);
            failed += s.empty();
            std::printf("%s: %s: from its shape and its body's points, %d slices\n", g.shape, f.why.c_str(), static_cast<int>(s.size()));
            if (!s.empty())
                all.push_back({g.shape, s});
            continue;
        }
        Mesh kept;  // (the parts the body leaves out: a spare magazine parked behind it)
        kept.pos = f.mesh.pos, kept.bone = f.mesh.bone;
        for (size_t t = 0; t + 2 < f.mesh.tris.size(); t += 3) {
            bool out = false;
            for (int i = 0; i < f.r.leftOutCount && f.r.ok; ++i)
                out = out || f.mesh.bone[f.mesh.tris[t]] == f.r.leftOut[i];
            if (!out)
                kept.tris.insert(kept.tris.end(), &f.mesh.tris[t], &f.mesh.tris[t] + 3);
        }
        add(g.shape, kept);
    }
    // What's on a gun or isn't: a mesh of its own, placed as the game has it on that gun.
    const auto apart = [&](const char* name, const std::string& where, int count, int start, const std::vector<float>& palette, const char* file = nullptr) {
        Dump d;
        Mesh m;
        std::string why;
        if (!Read(where, count, start, d, why, file) || !(d.stride == 32 ? AddRigid(d, m, why) : AddSkinned(d, palette, -1, m, why))) {
            ++failed, std::printf("%s: %s\n", name, why.c_str());
            return;
        }
        if (d.stride == 32)
            for (size_t v = 0; v < m.pos.size(); v += 3)
                for (int k = 0; k < 3; ++k)
                    m.pos[v + k] += palette[k * 4 + 3];
        add(name, m);
    };
    apart("+m320", dir, 7848, 0, Placed({{0.0f, 0.008f, -0.142f}, {-0.019f, 0.012f, 0.454f}}));  // (skin.cpp's kPartRests)
    apart("+foregrip", dir, 2178, 0, Placed({{0.0f, 0.0f, 0.0f}}));                              // (at its own bone 0: foregrips::Fitted::bone comes to it)

    std::string text = "#pragma once\n// How low every gun in the hands is, along its whole length and width, its magazine and its parts drawn apart with it: written by tools/gunlow.cpp from the mesh dumps, never by hand.\n"
                       "// A slice every centimetre: how far it reaches to its right, from where to where it's lowest, and to its left (x), and how low it is at its right, there and at its left (y), in the gun's own space, tenths of a millimetre.\n"
                       "#include <cstdint>\n#include <cstring>\n\nnamespace gunlow {\n\nstruct Slice {\n    int16_t z;              // from so many centimetres on, one centimetre\n    int16_t x[4], y[3];     // right, lowest from, lowest to, left\n};\nstruct Outline {\n    const char* name;       // gunbodies::Body::shape, \"m416\"; with a + before it what's on a gun or isn't\n    const Slice* slice;\n    int n;\n};\n\n";
    std::string table;
    int number = 0;
    for (const auto& [name, slices] : all) {
        text += Format("inline constexpr Slice k%d[] = {  // %s\n", number, name.c_str());
        std::string line;
        for (const Slice& s : slices) {
            const std::string one = Format("{%d, {%d, %d, %d, %d}, {%d, %d, %d}}, ", s.z, static_cast<int>(std::lround(s.x[0] * 1e4f)), static_cast<int>(std::lround(s.x[1] * 1e4f)), static_cast<int>(std::lround(s.x[2] * 1e4f)), static_cast<int>(std::lround(s.x[3] * 1e4f)),
                                           static_cast<int>(std::lround(s.y[0] * 1e4f)), static_cast<int>(std::lround(s.y[1] * 1e4f)), static_cast<int>(std::lround(s.y[2] * 1e4f)));
            if (line.size() + one.size() > 190)
                text += "    " + line.substr(0, line.size() - 1) + "\n", line.clear();
            line += one;
        }
        text += "    " + line.substr(0, line.size() - 1) + "\n};\n";
        table += Format("    {\"%s\", k%d, %d},\n", name.c_str(), number++, static_cast<int>(slices.size()));
    }
    text += "\ninline constexpr Outline kAll[] = {\n" + table + "};\ninline const Outline* For(const char* name) {\n    for (const Outline& o : kAll)\n        if (name && std::strcmp(o.name, name) == 0)\n            return &o;\n    return nullptr;\n}\n\n}  // namespace gunlow\n";
    std::string crlf;
    for (const char c : text)
        crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
    std::ofstream(argv[2], std::ios::binary) << crlf;
    std::printf("%d outlines, %d failed\n", static_cast<int>(all.size()), failed);
    return failed;
}
