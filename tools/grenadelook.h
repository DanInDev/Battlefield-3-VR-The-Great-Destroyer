#pragma once
// Pictures of the M67 in a hand (tools/grenadefit.cpp): the posed hand and the M67 drawn from the player's own eye and from six sides, shaded smooth, each
// pixel four samples. Saved as .bmp. Header only.

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "grenadefit.h"

namespace grenadelook {

using grenadefit::Cross;
using grenadefit::Dot;
using grenadefit::Sub;
using grenadefit::Unit;

struct Picture {
    int w, h;
    std::vector<uint8_t> rgb;
    Picture(int ww, int hh, uint8_t grey = 24) : w(ww), h(hh), rgb(static_cast<size_t>(ww) * static_cast<size_t>(hh) * 3, grey) {}
    uint8_t* At(int x, int y) { return &rgb[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3]; }
    void Put(int x, int y, const uint8_t* c) {
        if (x >= 0 && y >= 0 && x < w && y < h)
            std::memcpy(At(x, y), c, 3);
    }
    void Blit(Picture& o, int x0, int y0) {
        for (int y = 0; y < o.h; ++y)
            for (int x = 0; x < o.w; ++x)
                Put(x0 + x, y0 + y, o.At(x, y));
    }
    // 5x7 letters: each a column of five rows' bits a column (the usual small font), capitals for both cases.
    void Text(int x, int y, const std::string& s, int scale) {
        static const uint8_t kFont[][5] = {
            {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41},
            {0x7F, 0x09, 0x09, 0x09, 0x01}, {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01},
            {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40}, {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E},
            {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46}, {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
            {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63}, {0x07, 0x08, 0x70, 0x08, 0x07},
            {0x61, 0x51, 0x49, 0x45, 0x43}, {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
            {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03}, {0x36, 0x49, 0x49, 0x49, 0x36},
            {0x06, 0x49, 0x49, 0x29, 0x1E}, {0x00, 0x60, 0x60, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08}, {0x00, 0x50, 0x30, 0x00, 0x00}, {0x00, 0x05, 0x03, 0x00, 0x00}};
        const uint8_t white[3] = {240, 240, 240};
        for (char ch : s) {
            const int c = std::toupper(static_cast<unsigned char>(ch));
            const int g = c >= 'A' && c <= 'Z' ? c - 'A' : c >= '0' && c <= '9' ? c - '0' + 26 : c == '.' ? 36 : c == '-' ? 37 : c == ',' ? 38 : c == '\'' ? 39 : -1;
            if (g >= 0)
                for (int i = 0; i < 5; ++i)
                    for (int j = 0; j < 7; ++j)
                        if (kFont[g][i] >> j & 1)
                            for (int a = 0; a < scale; ++a)
                                for (int b = 0; b < scale; ++b)
                                    Put(x + i * scale + a, y + j * scale + b, white);
            x += 6 * scale;
        }
    }
    bool Save(const std::string& path) const {
        const int row = (w * 3 + 3) & ~3;
        std::vector<uint8_t> bmp(54 + static_cast<size_t>(row) * static_cast<size_t>(h), 0);
        auto put32 = [&](size_t at, uint32_t v) { std::memcpy(&bmp[at], &v, 4); };
        bmp[0] = 'B', bmp[1] = 'M';
        put32(2, static_cast<uint32_t>(bmp.size())), put32(10, 54), put32(14, 40), put32(18, static_cast<uint32_t>(w)), put32(22, static_cast<uint32_t>(h));
        bmp[26] = 1, bmp[28] = 24;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const uint8_t* c = &rgb[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3];
                uint8_t* o = &bmp[54 + static_cast<size_t>(h - 1 - y) * static_cast<size_t>(row) + static_cast<size_t>(x) * 3];
                o[0] = c[2], o[1] = c[1], o[2] = c[0];
            }
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "wb") || !f)
            return false;
        std::fwrite(bmp.data(), 1, bmp.size(), f);
        fclose(f);
        return true;
    }
};

// What's drawn: triangles in one space (metres), each corner its normal, each triangle its colour and how it shines.
struct Scene {
    std::vector<float> p, n;        // nine floats a triangle each
    std::vector<uint8_t> colour;    // three a triangle
    std::vector<float> shine;
    void Add(const float* a, const float* b, const float* c, const float* na, const float* nb, const float* nc, const uint8_t* rgb, float sh) {
        for (const float* q : {a, b, c})
            p.insert(p.end(), q, q + 3);
        for (const float* q : {na, nb, nc})
            n.insert(n.end(), q, q + 3);
        colour.insert(colour.end(), rgb, rgb + 3), shine.push_back(sh);
    }
};

struct Camera {
    float eye[3], right[3], up[3], toward[3];  // toward: from the scene to the viewer
    float span = 0.2f;                         // m across the picture (a flat view); at distance 1 with perspective
    bool perspective = false;
};
// A flat view of centre from the side `from` points to, `up` up.
inline Camera Flat(const float* centre, const float* from, const float* up, float span) {
    Camera c;
    std::memcpy(c.eye, centre, 12), std::memcpy(c.toward, from, 12);
    Unit(c.toward);
    Cross(up, c.toward, c.right), Unit(c.right), Cross(c.toward, c.right, c.up);
    c.span = span;
    return c;
}
// The eye at eye looking at target; across: how wide the picture is at the target (m).
inline Camera Look(const float* eye, const float* target, const float* up, float across) {
    Camera c;
    std::memcpy(c.eye, eye, 12);
    Sub(eye, target, c.toward);
    const float reach = grenadefit::Length(c.toward);
    Unit(c.toward);
    Cross(up, c.toward, c.right), Unit(c.right), Cross(c.toward, c.right, c.up);
    c.span = across / reach;
    c.perspective = true;
    return c;
}

inline Picture Draw(const Scene& s, const Camera& cam, int size, const std::string& caption) {
    const int n = size * 2;
    std::vector<float> depth(static_cast<size_t>(n) * static_cast<size_t>(n), -1e9f), colour(static_cast<size_t>(n) * static_cast<size_t>(n) * 3);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x)
            for (int k = 0; k < 3; ++k)
                colour[(static_cast<size_t>(y) * static_cast<size_t>(n) + static_cast<size_t>(x)) * 3 + static_cast<size_t>(k)] = 78.0f - 34.0f * static_cast<float>(y) / static_cast<float>(n);
    float key[3], fill[3];
    for (int k = 0; k < 3; ++k)
        key[k] = 0.55f * cam.up[k] - 0.45f * cam.right[k] + 0.75f * cam.toward[k], fill[k] = -0.2f * cam.up[k] + 0.8f * cam.right[k] + 0.5f * cam.toward[k];
    Unit(key), Unit(fill);
    const float scale = static_cast<float>(n) / cam.span;
    for (size_t t = 0; t < s.shine.size(); ++t) {
        const float* a = &s.p[t * 9];
        float q[3][3], flat[3], e1[3], e2[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross(e1, e2, flat);
        if (grenadefit::Length(flat) < 1e-13f)
            continue;
        Unit(flat);
        bool seen = true;
        for (int v = 0; v < 3; ++v) {
            float d[3];
            Sub(a + v * 3, cam.eye, d);
            const float z = Dot(d, cam.toward);  // (towards the viewer; behind the eye with perspective: past 0)
            const float by = cam.perspective ? 1.0f / std::max(1e-4f, -z) : 1.0f;
            seen = seen && (!cam.perspective || z < -0.01f);
            q[v][0] = static_cast<float>(n) * 0.5f + Dot(d, cam.right) * by * scale, q[v][1] = static_cast<float>(n) * 0.5f - Dot(d, cam.up) * by * scale;
            q[v][2] = cam.perspective ? by : z;  // (1 / the distance: straight across the picture; the nearest the greatest, as z flat)
            if (cam.perspective)
                q[v][2] = by;
        }
        if (!seen)
            continue;
        float view[3];  // (towards the viewer from here: the picture's own way only in a flat one)
        std::memcpy(view, cam.toward, 12);
        if (cam.perspective)
            Sub(cam.eye, a, view), Unit(view);
        const int x0 = std::max(0, static_cast<int>(std::min({q[0][0], q[1][0], q[2][0]}))), x1 = std::min(n - 1, static_cast<int>(std::max({q[0][0], q[1][0], q[2][0]})) + 1);
        const int y0 = std::max(0, static_cast<int>(std::min({q[0][1], q[1][1], q[2][1]}))), y1 = std::min(n - 1, static_cast<int>(std::max({q[0][1], q[1][1], q[2][1]})) + 1);
        const float area = (q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[2][0] - q[0][0]) * (q[1][1] - q[0][1]);
        if (std::fabs(area) < 1e-9f)
            continue;
        const float* nn = &s.n[t * 9];
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
                const float w0 = ((q[1][0] - px) * (q[2][1] - py) - (q[2][0] - px) * (q[1][1] - py)) / area, w1 = ((q[2][0] - px) * (q[0][1] - py) - (q[0][0] - px) * (q[2][1] - py)) / area,
                            w2 = 1.0f - w0 - w1;
                if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f)
                    continue;
                const size_t at = static_cast<size_t>(y) * static_cast<size_t>(n) + static_cast<size_t>(x);
                const float z = w0 * q[0][2] + w1 * q[1][2] + w2 * q[2][2];
                if (z <= depth[at])
                    continue;
                depth[at] = z;
                float m[3];
                for (int k = 0; k < 3; ++k)
                    m[k] = w0 * nn[k] + w1 * nn[3 + k] + w2 * nn[6 + k];
                Unit(m);
                if (Dot(m, flat) * Dot(flat, view) < 0.0f && Dot(m, view) < 0.0f)
                    for (float& v : m)
                        v = -v;
                float half[3];
                for (int k = 0; k < 3; ++k)
                    half[k] = key[k] + cam.toward[k];
                Unit(half);
                const float light = 0.30f + 0.60f * std::max(0.0f, Dot(m, key)) + 0.22f * std::max(0.0f, Dot(m, fill)) + 0.08f * std::max(0.0f, Dot(m, cam.toward));
                const float spark = s.shine[t] * std::pow(std::max(0.0f, Dot(m, half)), 24.0f) * 255.0f;
                for (int k = 0; k < 3; ++k)
                    colour[at * 3 + static_cast<size_t>(k)] = std::min(255.0f, static_cast<float>(s.colour[t * 3 + static_cast<size_t>(k)]) * light + spark);
            }
    }
    Picture out(size, size);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x)
            for (int k = 0; k < 3; ++k) {
                float sum = 0.0f;
                for (int j = 0; j < 2; ++j)
                    for (int i = 0; i < 2; ++i)
                        sum += colour[(static_cast<size_t>(y * 2 + j) * static_cast<size_t>(n) + static_cast<size_t>(x * 2 + i)) * 3 + static_cast<size_t>(k)];
                out.At(x, y)[k] = static_cast<uint8_t>(sum * 0.25f);
            }
    if (!caption.empty())
        out.Text(12, 12, caption, std::max(1, size / 360));
    return out;
}

}  // namespace grenadelook
