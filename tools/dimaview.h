#pragma once
// Dima's first-person mesh drawn without the game: its seven draws read from their dumps (build\gamemesh\arms1p_rus_mesh: mesh_<count>_<start>_vb0.bin, _ib.bin and
// _dump.txt, gamesounds --mesh), skinned by a palette as the game's vertex shader does (four bones a vertex, the weights out of 255), and drawn from an eye by a small
// rasterizer: front faces only, as the game draws them, or both sides of every triangle, to find what an eye sees the inside of. Pictures are written as PNG (stored, not
// packed). For dimasleevetest and dimabodytest. Nothing of the mod's: it reads files and draws into memory.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace dimaview {

inline float Half(uint16_t h) {
    const int e = (h >> 10) & 31, m = h & 1023;
    const float s = h >> 15 ? -1.0f : 1.0f;
    return e == 0 ? s * std::ldexp(static_cast<float>(m), -24) : e == 31 ? (m ? NAN : s * INFINITY) : s * std::ldexp(static_cast<float>(1024 + m), e - 25);
}

struct Vertex {
    float p[3], n[3], uv[2], second[2];  // (the mesh's two sets of places on the texture)
    uint8_t bone[4], weight[4];
};

// One of the mesh's draws: every vertex its indices reach (by the index the game draws it with) and its triangles.
struct Section {
    uint32_t count = 0, start = 0;
    int stride = 0;
    std::vector<uint8_t> skeleton;  // the palette's skeleton bones, in order
    std::vector<uint16_t> index;
    std::vector<Vertex> v;
    std::vector<uint8_t> used;
    std::vector<uint8_t> raw;  // the vertices as the file has them, stride bytes each
};

inline bool ReadFile(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return false;
    std::fseek(f, 0, SEEK_END);
    const long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? static_cast<size_t>(n) : 0);
    const bool ok = n > 0 && std::fread(out.data(), 1, out.size(), f) == out.size();
    std::fclose(f);
    return ok;
}

// A draw's dump. False: not there, or not as the dumps are.
inline bool Load(const std::string& folder, uint32_t count, uint32_t start, Section& s) {
    char name[64];
    std::snprintf(name, sizeof(name), "mesh_%u_%u_", count, start);
    const std::string at = folder + "\\" + name;
    std::vector<uint8_t> text, vb, ib;
    if (!ReadFile(at + "dump.txt", text) || !ReadFile(at + "vb0.bin", vb) || !ReadFile(at + "ib.bin", ib))
        return false;
    text.push_back(0);
    const char* t = reinterpret_cast<const char*>(text.data());
    int stride = 0;
    unsigned offset = 0;
    const char* v = std::strstr(t, "vb 0 stride ");
    if (!v || sscanf_s(v, "vb 0 stride %d offset %u", &stride, &offset) != 2 || (stride != 48 && stride != 16))
        return false;
    const char* k = std::strstr(t, "skeleton ");
    int bones = 0, used = 0;
    if (!k || sscanf_s(k, "skeleton %d%n", &bones, &used) != 1 || bones <= 0 || bones > 60)
        return false;
    k += used;
    s.skeleton.clear();
    for (int i = 0; i < bones; ++i) {
        int b = 0;
        if (sscanf_s(k, "%d%n", &b, &used) != 1)
            return false;
        s.skeleton.push_back(static_cast<uint8_t>(b));
        k += used;
    }
    if ((static_cast<size_t>(start) + count) * 2 > ib.size())
        return false;
    s.count = count, s.start = start, s.stride = stride;
    s.index.resize(count);
    std::memcpy(s.index.data(), ib.data() + static_cast<size_t>(start) * 2, static_cast<size_t>(count) * 2);
    const uint16_t last = *std::max_element(s.index.begin(), s.index.end());
    if (offset + (static_cast<size_t>(last) + 1) * stride > vb.size())
        return false;
    s.v.assign(static_cast<size_t>(last) + 1, Vertex{});
    s.used.assign(static_cast<size_t>(last) + 1, 0);
    s.raw.assign(vb.begin() + offset, vb.begin() + offset + (static_cast<size_t>(last) + 1) * stride);
    for (uint16_t i : s.index)
        s.used[i] = 1;
    for (size_t i = 0; i < s.v.size(); ++i) {
        const uint8_t* at0 = vb.data() + offset + i * stride;
        Vertex& x = s.v[i];
        uint16_t h[4];
        std::memcpy(h, at0, 8);
        for (int c = 0; c < 3; ++c)
            x.p[c] = Half(h[c]);
        std::memcpy(x.bone, at0 + 8, 4);
        std::memcpy(x.weight, at0 + 12, 4);
        if (stride == 48) {
            std::memcpy(h, at0 + 20, 8);
            for (int c = 0; c < 3; ++c)
                x.n[c] = Half(h[c]);
            std::memcpy(h, at0 + 36, 8);
            x.uv[0] = Half(h[0]), x.uv[1] = Half(h[1]), x.second[0] = Half(h[2]), x.second[1] = Half(h[3]);
        }
    }
    return true;
}

// Every vertex placed by the palette (3x4 rows a bone, one entry of it for each of the section's skeleton bones).
inline void Skin(const Section& s, const float* palette, std::vector<float>& out) {
    out.assign(s.v.size() * 3, 0.0f);
    for (size_t i = 0; i < s.v.size(); ++i) {
        if (!s.used[i])
            continue;
        const Vertex& x = s.v[i];
        for (int k = 0; k < 4; ++k) {
            if (!x.weight[k])
                continue;
            const float* m = palette + x.bone[k] * 12;
            const float w = x.weight[k] / 255.0f;
            for (int r = 0; r < 3; ++r)
                out[i * 3 + r] += w * (m[r * 4] * x.p[0] + m[r * 4 + 1] * x.p[1] + m[r * 4 + 2] * x.p[2] + m[r * 4 + 3]);
        }
    }
}

// An eye: a rigid move from where the vertices are into its own axes (x right, y up, z back), and the picture's half width as a tangent.
struct Eye {
    float view[12];
    float tangent = 1.0f;
    float nearCut = 0.001f;  // nothing nearer than this is drawn (the mod's own arms: no near cut; the game's draws: its near plane, 6 cm)
};

// What a pixel shows. first: the first surface met with both sides of everything drawn (the tag its triangle was given), and whether it is its inside; front: the
// first front face met, what the game draws there.
struct Pixel {
    float firstZ = 1e9f, frontZ = 1e9f;
    int16_t first = -1, front = -1;  // the triangle's tag
    bool inside = false;
    uint8_t shade = 0;
};

struct Picture {
    int n = 0;
    std::vector<Pixel> px;
    explicit Picture(int size) : n(size), px(static_cast<size_t>(size) * size) {}
};

// A triangle into the picture. a, b, c in its winding; outward: +1 if (b - a) x (c - a) points out of the cloth, -1 if into it.
inline void Triangle(Picture& pic, const Eye& eye, const float* a, const float* b, const float* c, float outward, int tag) {
    float v[3][3];
    const float* in[3] = {a, b, c};
    for (int i = 0; i < 3; ++i)
        for (int r = 0; r < 3; ++r)
            v[i][r] = eye.view[r * 4] * in[i][0] + eye.view[r * 4 + 1] * in[i][1] + eye.view[r * 4 + 2] * in[i][2] + eye.view[r * 4 + 3];
    const float e1[3] = {v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2]}, e2[3] = {v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2]};
    float nrm[3] = {(e1[1] * e2[2] - e1[2] * e2[1]) * outward, (e1[2] * e2[0] - e1[0] * e2[2]) * outward, (e1[0] * e2[1] - e1[1] * e2[0]) * outward};
    const float len = std::sqrt(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
    if (!(len > 1e-12f))
        return;
    const bool front = nrm[0] * v[0][0] + nrm[1] * v[0][1] + nrm[2] * v[0][2] < 0.0f;
    // Lit from the eye and a little from above: its shape shows.
    const float towards = std::fabs(nrm[2]) / len, above = nrm[1] / len;
    const int shade = std::clamp(static_cast<int>(60.0f + 130.0f * towards + 40.0f * above), 0, 255);
    float poly[4][3];
    int corners = 0;
    for (int i = 0; i < 3; ++i) {
        const float *p = v[i], *q = v[(i + 1) % 3];
        const bool pin = -p[2] >= eye.nearCut, qin = -q[2] >= eye.nearCut;
        if (pin)
            std::memcpy(poly[corners++], p, 12);
        if (pin != qin) {
            const float k = (-eye.nearCut - p[2]) / (q[2] - p[2]);
            for (int r = 0; r < 3; ++r)
                poly[corners][r] = p[r] + (q[r] - p[r]) * k;
            ++corners;
        }
    }
    const float half = pic.n * 0.5f;
    for (int k = 1; k + 1 < corners; ++k) {
        const float* q[3] = {poly[0], poly[k], poly[k + 1]};
        double sx[3], sy[3], iz[3];
        for (int i = 0; i < 3; ++i) {
            iz[i] = 1.0 / -q[i][2];
            sx[i] = half + half * (q[i][0] * iz[i]) / eye.tangent;
            sy[i] = half - half * (q[i][1] * iz[i]) / eye.tangent;
        }
        const double area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sy[1] - sy[0]) * (sx[2] - sx[0]);
        if (std::fabs(area) < 1e-9)
            continue;
        const double x0 = std::min({sx[0], sx[1], sx[2]}), x1 = std::max({sx[0], sx[1], sx[2]}), y0 = std::min({sy[0], sy[1], sy[2]}), y1 = std::max({sy[0], sy[1], sy[2]});
        if (x1 < 0 || y1 < 0 || x0 > pic.n || y0 > pic.n)
            continue;
        const int fx0 = std::max(0, static_cast<int>(std::floor(x0 - 0.5))), fx1 = std::min(pic.n - 1, static_cast<int>(std::ceil(x1 - 0.5)));
        const int fy0 = std::max(0, static_cast<int>(std::floor(y0 - 0.5))), fy1 = std::min(pic.n - 1, static_cast<int>(std::ceil(y1 - 0.5)));
        for (int y = fy0; y <= fy1; ++y)
            for (int x = fx0; x <= fx1; ++x) {
                const double cx = x + 0.5, cy = y + 0.5;
                const double w0 = ((sx[1] - cx) * (sy[2] - cy) - (sy[1] - cy) * (sx[2] - cx)) / area;
                const double w1 = ((sx[2] - cx) * (sy[0] - cy) - (sy[2] - cy) * (sx[0] - cx)) / area;
                const double w2 = 1.0 - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0)
                    continue;
                const float z = static_cast<float>(1.0 / (w0 * iz[0] + w1 * iz[1] + w2 * iz[2]));
                Pixel& at = pic.px[static_cast<size_t>(y) * pic.n + x];
                if (z < at.firstZ)
                    at.firstZ = z, at.first = static_cast<int16_t>(tag), at.inside = !front;
                if (front && z < at.frontZ)
                    at.frontZ = z, at.front = static_cast<int16_t>(tag), at.shade = static_cast<uint8_t>(shade);
            }
    }
}

// +1 if the section's triangles are wound so that (b - a) x (c - a) points out of it, as its vertices' normals do; -1 if into it.
inline float Outward(const Section& s) {
    int votes = 0;
    for (size_t i = 0; i + 2 < s.index.size(); i += 3) {
        const Vertex &a = s.v[s.index[i]], &b = s.v[s.index[i + 1]], &c = s.v[s.index[i + 2]];
        float e1[3], e2[3];
        for (int r = 0; r < 3; ++r)
            e1[r] = b.p[r] - a.p[r], e2[r] = c.p[r] - a.p[r];
        const float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
        votes += n[0] * a.n[0] + n[1] * a.n[1] + n[2] * a.n[2] > 0 ? 1 : -1;
    }
    return votes >= 0 ? 1.0f : -1.0f;
}

// ---- A picture to look at: front faces only, as the game draws them, lit by the mesh's own normals (a light above and a little from the eye), over a
// chequered nothing ----
struct Lit {
    int n = 0;
    std::vector<float> z;
    std::vector<uint8_t> rgb;
    explicit Lit(int size) : n(size), z(static_cast<size_t>(size) * size, 1e9f), rgb(static_cast<size_t>(size) * size * 3) {
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const int c = (x * 12 / size + y * 12 / size) & 1;
                uint8_t* o = &rgb[(static_cast<size_t>(y) * size + x) * 3];
                o[0] = c ? 120 : 132, o[1] = c ? 128 : 140, o[2] = c ? 138 : 150;
            }
    }
};
inline void Unit(float* v) {
    const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 1e-9f)
        v[0] /= l, v[1] /= l, v[2] /= l;
}
// The vertices' normals turned by the palette, as Skin has their places (a section with a stride of 48: the colour draws).
inline void SkinNormals(const Section& s, const float* palette, std::vector<float>& out) {
    out.assign(s.v.size() * 3, 0.0f);
    for (size_t i = 0; i < s.v.size(); ++i) {
        if (!s.used[i])
            continue;
        const Vertex& x = s.v[i];
        for (int k = 0; k < 4; ++k) {
            if (!x.weight[k])
                continue;
            const float* m = palette + x.bone[k] * 12;
            for (int r = 0; r < 3; ++r)
                out[i * 3 + r] += x.weight[k] / 255.0f * (m[r * 4] * x.n[0] + m[r * 4 + 1] * x.n[1] + m[r * 4 + 2] * x.n[2]);
        }
        Unit(&out[i * 3]);
    }
}
// A picture of the game's own to draw the cloth with: a 32-bit .bmp with its top row first, as gamesounds --ui writes a texture.
struct Texture {
    int w = 0, h = 0;
    std::vector<uint8_t> px;  // blue, green, red, see-through
};
inline bool LoadBmp(const std::string& path, Texture& t) {
    std::vector<uint8_t> d;
    int32_t at = 0, w = 0, h = 0;
    uint16_t bits = 0;
    if (!ReadFile(path, d) || d.size() < 54)
        return false;
    std::memcpy(&at, &d[10], 4), std::memcpy(&w, &d[18], 4), std::memcpy(&h, &d[22], 4), std::memcpy(&bits, &d[28], 2);
    if (bits != 32 || w <= 0 || w > 16384 || h >= 0 || h < -16384 || at < 54 || static_cast<size_t>(at) + static_cast<size_t>(w) * -h * 4 > d.size())
        return false;
    t.w = w, t.h = -h;
    t.px.assign(d.begin() + at, d.begin() + at + static_cast<size_t>(w) * t.h * 4);
    return true;
}
// Its colour at a place on it (0 to 1 each way, round again past them), between its nearest four.
inline void ColourAt(const Texture& t, float u, float v, float* rgb) {
    const float x = (u - std::floor(u)) * t.w - 0.5f, y = (v - std::floor(v)) * t.h - 0.5f;
    const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
    rgb[0] = rgb[1] = rgb[2] = 0;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            const uint8_t* p = &t.px[(static_cast<size_t>((y0 + j + t.h) % t.h) * t.w + (x0 + i + t.w) % t.w) * 4];
            const float part = (i ? x - x0 : 1 - (x - x0)) * (j ? y - y0 : 1 - (y - y0));
            for (int r = 0; r < 3; ++r)
                rgb[r] += p[2 - r] * part;
        }
}
// texture, places: drawn with that picture, its colours times colour, at those places for the three corners; without them in the one colour.
inline void LitTriangle(Lit& pic, const Eye& eye, const std::vector<float>& at, const std::vector<float>& normal, const uint16_t* t, float outward, const float* colour,
                        const Texture* texture = nullptr, const float (*places)[2] = nullptr) {
    constexpr int kOf = 8;
    float v[3][kOf] = {};  // place and normal in the eye's axes, the place on the texture
    for (int i = 0; i < 3; ++i) {
        for (int r = 0; r < 3; ++r) {
            const float *p = &at[t[i] * 3], *n = &normal[t[i] * 3], *m = eye.view + r * 4;
            v[i][r] = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
            v[i][3 + r] = m[0] * n[0] + m[1] * n[1] + m[2] * n[2];
        }
        if (texture && places)
            v[i][6] = places[i][0], v[i][7] = places[i][1];
    }
    float e1[3], e2[3];
    for (int r = 0; r < 3; ++r)
        e1[r] = v[1][r] - v[0][r], e2[r] = v[2][r] - v[0][r];
    const float g[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    if ((g[0] * v[0][0] + g[1] * v[0][1] + g[2] * v[0][2]) * outward >= 0)
        return;  // its back: not drawn
    float light[3] = {eye.view[1] * 0.8f - 0.3f, eye.view[5] * 0.8f, eye.view[9] * 0.8f + 0.5f};
    Unit(light);
    float poly[4][kOf];
    int corners = 0;
    for (int i = 0; i < 3; ++i) {
        const float *p = v[i], *q = v[(i + 1) % 3];
        const bool pin = -p[2] >= eye.nearCut, qin = -q[2] >= eye.nearCut;
        if (pin)
            std::memcpy(poly[corners++], p, sizeof(poly[0]));
        if (pin != qin) {
            const float k = (-eye.nearCut - p[2]) / (q[2] - p[2]);
            for (int r = 0; r < kOf; ++r)
                poly[corners][r] = p[r] + (q[r] - p[r]) * k;
            ++corners;
        }
    }
    const float half = pic.n * 0.5f;
    for (int k = 1; k + 1 < corners; ++k) {
        const float* q[3] = {poly[0], poly[k], poly[k + 1]};
        double sx[3], sy[3], iz[3];
        for (int i = 0; i < 3; ++i) {
            iz[i] = 1.0 / -q[i][2];
            sx[i] = half + half * q[i][0] * iz[i] / eye.tangent;
            sy[i] = half - half * q[i][1] * iz[i] / eye.tangent;
        }
        const double area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sy[1] - sy[0]) * (sx[2] - sx[0]);
        if (std::fabs(area) < 1e-9)
            continue;
        const double x0 = std::min({sx[0], sx[1], sx[2]}), x1 = std::max({sx[0], sx[1], sx[2]}), y0 = std::min({sy[0], sy[1], sy[2]}), y1 = std::max({sy[0], sy[1], sy[2]});
        if (x1 < 0 || y1 < 0 || x0 > pic.n || y0 > pic.n)
            continue;
        const int fx0 = std::max(0, static_cast<int>(std::floor(x0 - 0.5))), fx1 = std::min(pic.n - 1, static_cast<int>(std::ceil(x1 - 0.5)));
        const int fy0 = std::max(0, static_cast<int>(std::floor(y0 - 0.5))), fy1 = std::min(pic.n - 1, static_cast<int>(std::ceil(y1 - 0.5)));
        for (int y = fy0; y <= fy1; ++y)
            for (int x = fx0; x <= fx1; ++x) {
                const double cx = x + 0.5, cy = y + 0.5;
                const double w0 = ((sx[1] - cx) * (sy[2] - cy) - (sy[1] - cy) * (sx[2] - cx)) / area, w1 = ((sx[2] - cx) * (sy[0] - cy) - (sy[2] - cy) * (sx[0] - cx)) / area;
                const double w2 = 1.0 - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0)
                    continue;
                const double z = 1.0 / (w0 * iz[0] + w1 * iz[1] + w2 * iz[2]);
                const size_t px = static_cast<size_t>(y) * pic.n + x;
                if (static_cast<float>(z) >= pic.z[px])  // (as stored: the same triangle again is as far, and stays out)
                    continue;
                pic.z[px] = static_cast<float>(z);
                float n[3];
                for (int r = 0; r < 3; ++r)
                    n[r] = static_cast<float>((w0 * iz[0] * q[0][3 + r] + w1 * iz[1] * q[1][3 + r] + w2 * iz[2] * q[2][3 + r]) * z);
                Unit(n);
                const float l = 0.25f + 0.75f * std::max(0.0f, n[0] * light[0] + n[1] * light[1] + n[2] * light[2]);
                float own[3] = {1, 1, 1};
                if (texture && places)
                    ColourAt(*texture, static_cast<float>((w0 * iz[0] * q[0][6] + w1 * iz[1] * q[1][6] + w2 * iz[2] * q[2][6]) * z),
                             static_cast<float>((w0 * iz[0] * q[0][7] + w1 * iz[1] * q[1][7] + w2 * iz[2] * q[2][7]) * z), own);
                for (int r = 0; r < 3; ++r)
                    pic.rgb[px * 3 + r] = static_cast<uint8_t>(std::clamp(colour[r] * own[r] * l, 0.0f, 255.0f));
            }
    }
}
// Half as large, each pixel the mean of four: what's drawn with a texture.
inline Lit Halved(const Lit& p) {
    Lit out(p.n / 2);
    for (int y = 0; y < out.n; ++y)
        for (int x = 0; x < out.n; ++x)
            for (int r = 0; r < 3; ++r) {
                int sum = 0;
                for (int k = 0; k < 4; ++k)
                    sum += p.rgb[(static_cast<size_t>(y * 2 + k / 2) * p.n + x * 2 + k % 2) * 3 + r];
                out.rgb[(static_cast<size_t>(y) * out.n + x) * 3 + r] = static_cast<uint8_t>((sum + 2) / 4);
            }
    return out;
}

// Rows of 8-bit red, green, blue, top first, as a PNG (its data stored, not packed).
inline bool WritePng(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") != 0 || !f)
        return false;
    uint32_t table[256];
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k)
            c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[i] = c;
    }
    auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
        const uint32_t n = static_cast<uint32_t>(data.size());
        const uint8_t head[8] = {static_cast<uint8_t>(n >> 24), static_cast<uint8_t>(n >> 16), static_cast<uint8_t>(n >> 8), static_cast<uint8_t>(n),
                                 static_cast<uint8_t>(type[0]), static_cast<uint8_t>(type[1]), static_cast<uint8_t>(type[2]), static_cast<uint8_t>(type[3])};
        uint32_t c = 0xFFFFFFFFu;
        for (int i = 4; i < 8; ++i)
            c = table[(c ^ head[i]) & 255] ^ (c >> 8);
        for (uint8_t b : data)
            c = table[(c ^ b) & 255] ^ (c >> 8);
        c ^= 0xFFFFFFFFu;
        const uint8_t tail[4] = {static_cast<uint8_t>(c >> 24), static_cast<uint8_t>(c >> 16), static_cast<uint8_t>(c >> 8), static_cast<uint8_t>(c)};
        std::fwrite(head, 1, 8, f), std::fwrite(data.data(), 1, data.size(), f), std::fwrite(tail, 1, 4, f);
    };
    const uint8_t sign[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::fwrite(sign, 1, 8, f);
    std::vector<uint8_t> ihdr = {static_cast<uint8_t>(w >> 24), static_cast<uint8_t>(w >> 16), static_cast<uint8_t>(w >> 8), static_cast<uint8_t>(w),
                                 static_cast<uint8_t>(h >> 24), static_cast<uint8_t>(h >> 16), static_cast<uint8_t>(h >> 8), static_cast<uint8_t>(h), 8, 2, 0, 0, 0};
    chunk("IHDR", ihdr);
    std::vector<uint8_t> raw;
    raw.reserve((static_cast<size_t>(w) * 3 + 1) * h);
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), rgb.begin() + static_cast<ptrdiff_t>(y) * w * 3, rgb.begin() + static_cast<ptrdiff_t>(y + 1) * w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw)
        a = (a + v) % 65521, b = (b + a) % 65521;
    for (size_t at = 0; at < raw.size();) {
        const size_t n = std::min<size_t>(65535, raw.size() - at);
        z.push_back(at + n == raw.size() ? 1 : 0);
        z.push_back(static_cast<uint8_t>(n)), z.push_back(static_cast<uint8_t>(n >> 8)), z.push_back(static_cast<uint8_t>(~n)), z.push_back(static_cast<uint8_t>(~n >> 8));
        z.insert(z.end(), raw.begin() + static_cast<ptrdiff_t>(at), raw.begin() + static_cast<ptrdiff_t>(at + n));
        at += n;
    }
    z.push_back(static_cast<uint8_t>(b >> 8)), z.push_back(static_cast<uint8_t>(b)), z.push_back(static_cast<uint8_t>(a >> 8)), z.push_back(static_cast<uint8_t>(a));
    chunk("IDAT", z);
    chunk("IEND", {});
    std::fclose(f);
    return true;
}

// Several square pictures side by side and in rows, each with a thin frame, as one picture.
struct Sheet {
    int tile, columns, rows;
    std::vector<uint8_t> rgb;
    Sheet(int size, int cols, int rowCount) : tile(size), columns(cols), rows(rowCount), rgb(static_cast<size_t>(Width()) * Height() * 3, 255) {}
    int Width() const { return columns * (tile + 4); }
    int Height() const { return rows * (tile + 4); }
    uint8_t* At(int column, int row, int x, int y) { return &rgb[(static_cast<size_t>(row * (tile + 4) + 2 + y) * Width() + column * (tile + 4) + 2 + x) * 3]; }
    void Put(int column, int row, const Lit& p) {
        for (int y = 0; y < p.n && y < tile; ++y)
            std::memcpy(At(column, row, 0, y), &p.rgb[static_cast<size_t>(y) * p.n * 3], static_cast<size_t>(std::min(p.n, tile)) * 3);
    }
    bool Save(const std::string& path) const { return WritePng(path, Width(), Height(), rgb); }
};

}  // namespace dimaview
