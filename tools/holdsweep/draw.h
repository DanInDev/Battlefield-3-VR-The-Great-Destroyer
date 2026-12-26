#pragma once
// The pictures: the hand on the gun from the front, behind, above, the left, the right and below (one sheet), and cuts through it where it comes nearest
// to being in something, or is (another): the hand's fingers each its colour, the part held light, the gun grey; in a cut magenta is hand and part both
// past 1.5 mm (purple less), cyan hand and gun both (teal less).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "check.h"
#include "gun.h"
#include "hand.h"
#include "image.h"
#include "surface.h"

inline const uint8_t kSetColour[6][3] = {{188, 160, 132}, {232, 84, 70}, {245, 152, 56}, {232, 216, 70}, {96, 208, 96}, {98, 146, 245}};
inline const uint8_t kCuffColour[3] = {128, 112, 132};
inline const uint8_t* ColourOfSet(int set) { return set == 21 || set < 0 ? kCuffColour : kSetColour[set == 0 ? 0 : (set - 1) / 4 + 1]; }

struct Scene {  // what's drawn at one pose, on the gun
    const Gun* gun = nullptr;
    const HandMesh* hand = nullptr;
    const Pose* pose = nullptr;
    PosedHand posed;             // in the hand's own place on the part
    std::vector<float> on;       // its vertices on the gun
    std::vector<float> normal;   // and their normals (the welded skin's)
    int side = 0;
    float mirror = 0.0f;
    Surface handOn;              // the closed hand on the gun
};
inline void MakeScene(const Gun& g, const HandMesh& h, const float (*whole)[12], const float* place, const Pose& pose, int side, float mirror, Scene& s) {
    s.gun = &g, s.hand = &h, s.pose = &pose, s.side = side, s.mirror = mirror;
    BuildPosed(h, whole, place, s.posed);
    auto put = [&](const float* p, float* o) {
        float q[3];
        OnPart(p, side, mirror, pose.slide, q);
        ApplyM(pose.part, q, o);
    };
    s.on.resize(s.posed.at.size());
    for (size_t i = 0; i + 2 < s.on.size(); i += 3)
        put(&s.posed.at[i], &s.on[i]);
    s.handOn = Surface{};
    for (size_t t = 0; t < s.posed.all.Count(); ++t) {
        float a[9];
        for (int v = 0; v < 3; ++v)
            put(s.posed.all.Tri(static_cast<int>(t)) + v * 3, a + v * 3);
        s.handOn.Add(a, a + 3, a + 6, s.posed.all.label[t], s.posed.all.tag[t]);
    }
    s.handOn.Build();
    s.normal.assign(s.on.size(), 0.0f);
    std::vector<float> sum(s.on.size(), 0.0f);
    for (size_t t = 0; t + 2 < h.tris.size(); t += 3) {
        const size_t v[3] = {static_cast<size_t>(h.tris[t]), static_cast<size_t>(h.tris[t + 1]), static_cast<size_t>(h.tris[t + 2])};
        float e1[3], e2[3], n[3];
        Sub(&s.on[v[1] * 3], &s.on[v[0] * 3], e1), Sub(&s.on[v[2] * 3], &s.on[v[0] * 3], e2), Cross3(e1, e2, n);
        for (size_t c : v)
            for (int k = 0; k < 3; ++k)
                sum[static_cast<size_t>(h.weld[c]) * 3 + static_cast<size_t>(k)] += n[k];
    }
    for (size_t i = 0; i < h.v.size(); ++i) {
        float n[3];
        std::memcpy(n, &sum[static_cast<size_t>(h.weld[i]) * 3], 12);
        meshdump::Normalize(n);
        std::memcpy(&s.normal[i * 3], n, 12);
    }
}

inline bool g_plain = false;  // plain=yes: the hand all one colour on a light ground, as it's shown to someone, not measured

// One view, size pixels a side (drawn twice as fine, then averaged), span metres across, its middle at c.
inline Image ViewOf(const Scene& s, const float* right, const float* up, const float* c, float span, int size, const std::string& caption) {
    const int n = size * 2;
    std::vector<float> depth(static_cast<size_t>(n) * n, -1e9f), colour(static_cast<size_t>(n) * n * 3, 0.0f);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            const float t = static_cast<float>(y) / static_cast<float>(n);
            for (int k = 0; k < 3; ++k)
                colour[(static_cast<size_t>(y) * n + x) * 3 + k] = g_plain ? 214.0f : 38.0f - 14.0f * t;
        }
    float fwd[3];
    Cross3(right, up, fwd);  // towards the viewer
    float key[3];
    for (int k = 0; k < 3; ++k)
        key[k] = 0.45f * up[k] - 0.40f * right[k] + 0.80f * fwd[k];
    meshdump::Normalize(key);
    const float scale = static_cast<float>(n) / span;
    auto tri = [&](const float* a, const float* normals, const float* base) {
        float p[3][3], flat[3], e1[3], e2[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, flat);
        if (std::sqrt(Dot3(flat, flat)) < 1e-12f)
            return;
        meshdump::Normalize(flat);
        for (int v = 0; v < 3; ++v) {
            float d[3];
            Sub(a + v * 3, c, d);
            p[v][0] = static_cast<float>(n) * 0.5f + Dot3(d, right) * scale, p[v][1] = static_cast<float>(n) * 0.5f - Dot3(d, up) * scale, p[v][2] = Dot3(d, fwd);
        }
        const int x0 = std::max(0, static_cast<int>(std::min({p[0][0], p[1][0], p[2][0]}))), x1 = std::min(n - 1, static_cast<int>(std::max({p[0][0], p[1][0], p[2][0]})) + 1);
        const int y0 = std::max(0, static_cast<int>(std::min({p[0][1], p[1][1], p[2][1]}))), y1 = std::min(n - 1, static_cast<int>(std::max({p[0][1], p[1][1], p[2][1]})) + 1);
        const float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (std::fabs(area) < 1e-9f)
            return;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float qx = static_cast<float>(x) + 0.5f, qy = static_cast<float>(y) + 0.5f;
                const float w0 = ((p[1][0] - qx) * (p[2][1] - qy) - (p[2][0] - qx) * (p[1][1] - qy)) / area, w1 = ((p[2][0] - qx) * (p[0][1] - qy) - (p[0][0] - qx) * (p[2][1] - qy)) / area,
                            w2 = 1.0f - w0 - w1;
                if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f)
                    continue;
                const float z = w0 * p[0][2] + w1 * p[1][2] + w2 * p[2][2];
                float& d = depth[static_cast<size_t>(y) * n + static_cast<size_t>(x)];
                if (z <= d)
                    continue;
                d = z;
                float nn[3];
                std::memcpy(nn, flat, 12);
                if (normals) {
                    for (int k = 0; k < 3; ++k)
                        nn[k] = w0 * normals[k] + w1 * normals[3 + k] + w2 * normals[6 + k];
                    meshdump::Normalize(nn);
                }
                if (Dot3(nn, fwd) < 0.0f)
                    for (float& v : nn)
                        v = -v;
                const float light = 0.30f + 0.62f * std::max(0.0f, Dot3(nn, key)) + 0.16f * std::max(0.0f, Dot3(nn, fwd));
                for (int k = 0; k < 3; ++k)
                    colour[(static_cast<size_t>(y) * n + x) * 3 + k] = std::min(255.0f, base[k] * light);
            }
    };
    const float grey[3] = {138, 140, 152}, light[3] = {236, 228, 200}, tan[3] = {196, 160, 104}, other[3] = {104, 118, 138};
    const meshdump::Mesh& m = s.gun->mesh;
    auto gunTris = [&](const std::vector<int>& list, const float* mat, const float* base) {
        for (int t : list) {
            float a[9];
            for (int v = 0; v < 3; ++v)
                ApplyM(mat, &m.pos[static_cast<size_t>(m.tris[static_cast<size_t>(t + v)]) * 3], a + v * 3);
            tri(a, nullptr, m.part[static_cast<size_t>(m.tris[static_cast<size_t>(t)])] == -3 ? other : base);
        }
    };
    gunTris(s.gun->restTris, kIdentity, grey);
    gunTris(s.gun->carryTris, s.pose->carry, tan);
    gunTris(s.gun->partTris, s.pose->part, light);
    for (size_t t = 0; t + 2 < s.hand->tris.size(); t += 3) {
        float a[9], nn[9], base[3];
        for (int v = 0; v < 3; ++v) {
            const size_t i = static_cast<size_t>(s.hand->tris[t + static_cast<size_t>(v)]) * 3;
            std::memcpy(a + v * 3, &s.on[i], 12), std::memcpy(nn + v * 3, &s.normal[i], 12);
        }
        const uint8_t* col = ColourOfSet(s.hand->triSet[t / 3]);
        for (int k = 0; k < 3; ++k)
            base[k] = g_plain ? tan[k] * 0.86f : col[k];
        tri(a, nn, base);
    }
    Image out(size, size);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            uint8_t col[3];
            // A dark line where the depth steps: the fingers apart from each other and from the gun.
            float lo = 1e9f, hi = -1e9f;
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    const float d = depth[static_cast<size_t>(std::min(y * 2 + j * 2, n - 1)) * n + static_cast<size_t>(std::min(x * 2 + i * 2, n - 1))];
                    lo = std::min(lo, d), hi = std::max(hi, d);
                }
            const float dim = hi - lo > 0.004f ? 0.45f : 1.0f;
            for (int k = 0; k < 3; ++k) {
                float sum = 0.0f;
                for (int j = 0; j < 2; ++j)
                    for (int i = 0; i < 2; ++i)
                        sum += colour[(static_cast<size_t>(y * 2 + j) * n + static_cast<size_t>(x * 2 + i)) * 3 + k];
                col[k] = static_cast<uint8_t>(std::clamp(sum * 0.25f * dim, 0.0f, 255.0f));
            }
            out.Put(x, y, col);
        }
    out.Text(10, size - 20, caption, 2);
    return out;
}

// A cut across axis (0 x, 1 y, 2 z) at value, half metres about c, size pixels a side.
inline Image CutOf(const Scene& s, int ax, const float* c, float half, int size, const std::string& caption) {
    const int ia = ax == 0 ? 2 : 0, ib = ax == 1 ? 2 : 1;
    const int px = 2, cells = size / px;
    const float cell = 2.0f * half / static_cast<float>(cells), a0 = c[ia] - half, b1 = c[ib] + half, value = c[ax];
    Image img(cells * px, cells * px);
    float inversePart[12], inverseCarry[12];
    InvertRigid(s.pose->part, inversePart), InvertRigid(s.pose->carry, inverseCarry);
    const float* inv[3] = {inversePart, inverseCarry, kIdentity};
    std::vector<std::array<uint8_t, 3>> colours(static_cast<size_t>(cells) * cells);
    ParallelFor(colours.size(), [&](size_t k) {
        float q[3];
        q[ax] = value, q[ia] = a0 + (static_cast<float>(k % static_cast<size_t>(cells)) + 0.5f) * cell, q[ib] = b1 - (static_cast<float>(k / static_cast<size_t>(cells)) + 0.5f) * cell;
        bool in[3] = {};
        float d[3] = {};
        for (int w = 0; w < 3; ++w) {
            float l[3];
            ApplyM(inv[w], q, l);
            if (!s.gun->surf[w].Count() || !s.gun->surf[w].In(l))
                continue;
            in[w] = true, d[w] = s.gun->bare[w].Nearest(l, 0.2f, nullptr);
        }
        const bool hand = s.handOn.In(q);
        std::array<uint8_t, 3> col{22, 22, 24};
        if (hand && (in[0] || in[1] || in[2])) {
            // (past the softness by either's surface: the less of how deep the point is in the two)
            const float deep = in[0] ? d[0] : in[1] ? d[1] : d[2];
            if (in[0])
                col = deep > 0.0015f ? std::array<uint8_t, 3>{255, 0, 255} : std::array<uint8_t, 3>{170, 70, 170};
            else
                col = deep > 0.0015f ? std::array<uint8_t, 3>{0, 255, 255} : std::array<uint8_t, 3>{60, 160, 160};
        } else if (hand) {
            int tri = -1;
            s.handOn.Nearest(q, 0.03f, &tri);
            const uint8_t* f = ColourOfSet(tri >= 0 ? s.handOn.label[static_cast<size_t>(tri)] : -1);
            for (int c2 = 0; c2 < 3; ++c2)
                col[static_cast<size_t>(c2)] = static_cast<uint8_t>(f[c2] * 0.72f);
        } else if (in[0])
            col = {150, 145, 125};
        else if (in[1])
            col = {130, 110, 70};
        else if (in[2])
            col = {78, 80, 94};
        colours[k] = col;
    });
    for (int j = 0; j < cells * px; ++j)
        for (int i = 0; i < cells * px; ++i)
            img.Put(i, j, colours[static_cast<size_t>(j / px) * static_cast<size_t>(cells) + static_cast<size_t>(i / px)].data());
    auto cut = [&](const float* t, const float* mat, const uint8_t* colour) {
        float v[9], pts[2][3];
        for (int k = 0; k < 3; ++k)
            ApplyM(mat, t + k * 3, v + k * 3);
        int n = 0;
        for (int e = 0; e < 3 && n < 2; ++e) {
            const float* p = v + e * 3;
            const float* q = v + ((e + 1) % 3) * 3;
            const float dp = p[ax] - value, dq = q[ax] - value;
            if ((dp < 0) == (dq < 0) || dp == dq)
                continue;
            for (int k = 0; k < 3; ++k)
                pts[n][k] = p[k] + (q[k] - p[k]) * dp / (dp - dq);
            ++n;
        }
        if (n < 2)
            return;
        const int steps = std::max(1, static_cast<int>(std::hypot(pts[1][ia] - pts[0][ia], pts[1][ib] - pts[0][ib]) / cell * px * 2));
        for (int k = 0; k <= steps; ++k) {
            const float u = static_cast<float>(k) / static_cast<float>(steps);
            img.Put(static_cast<int>(std::floor((pts[0][ia] + (pts[1][ia] - pts[0][ia]) * u - a0) / cell * px)), static_cast<int>(std::floor((b1 - pts[0][ib] - (pts[1][ib] - pts[0][ib]) * u) / cell * px)),
                    colour);
        }
    };
    const uint8_t cr[3] = {120, 200, 255}, cc[3] = {255, 190, 90}, cp[3] = {255, 235, 60}, cg[3] = {255, 255, 255};
    for (size_t t = 0; t < s.gun->surf[2].Count(); ++t)
        cut(s.gun->surf[2].Tri(static_cast<int>(t)), kIdentity, cr);
    for (size_t t = 0; t < s.gun->surf[1].Count(); ++t)
        cut(s.gun->surf[1].Tri(static_cast<int>(t)), s.pose->carry, cc);
    for (size_t t = 0; t < s.gun->surf[0].Count(); ++t)
        cut(s.gun->surf[0].Tri(static_cast<int>(t)), s.pose->part, cp);
    for (size_t t = 0; t < s.handOn.Count(); ++t)
        if (!s.handOn.tag[t])
            cut(s.handOn.Tri(static_cast<int>(t)), kIdentity, cg);
    // A tick every 5 mm, longer at 10.
    for (int k = 0; k * 0.005f <= 2.0f * half; ++k) {
        const int at = static_cast<int>(static_cast<float>(k) * 0.005f / cell * px), len = k % 2 ? 4 : 9;
        for (int i = 0; i < len; ++i)
            img.Put(at, i, cg), img.Put(i, at, cg);
    }
    const int mx = img.w / 2, my = img.h / 2;
    for (int r = 8; r < 16; ++r)
        img.Put(mx + r, my, cg), img.Put(mx - r, my, cg), img.Put(mx, my + r, cg), img.Put(mx, my - r, cg);
    img.Text(10, img.h - 38, caption, 2);
    char text[96];
    std::snprintf(text, sizeof(text), "%c=%.1f  %c right  %c up  ticks 5 mm", "xyz"[ax], value * 1000.0f, "xyz"[ia], "xyz"[ib]);
    img.Text(10, img.h - 20, text, 2);
    return img;
}

// The sheet of views about what's held.
inline void SaveViews(const Scene& s, const float* c, float span, int size, const std::string& title, const std::string& file) {
    const float px[3] = {1, 0, 0}, nx[3] = {-1, 0, 0}, py[3] = {0, 1, 0}, pz[3] = {0, 0, 1}, nz[3] = {0, 0, -1};
    Image sheet(size * 3 + 16, size * 2 + 8 + 26);
    sheet.Blit(ViewOf(s, px, py, c, span, size, "from the front"), 0, 0);
    sheet.Blit(ViewOf(s, nx, py, c, span, size, "from behind"), size + 8, 0);
    sheet.Blit(ViewOf(s, nx, pz, c, span, size, "from above"), (size + 8) * 2, 0);
    sheet.Blit(ViewOf(s, nz, py, c, span, size, "from its left"), 0, size + 8);
    sheet.Blit(ViewOf(s, pz, py, c, span, size, "from its right"), size + 8, size + 8);
    sheet.Blit(ViewOf(s, px, pz, c, span, size, "from below"), (size + 8) * 2, size + 8);
    sheet.Text(8, size * 2 + 14, title, 2);
    sheet.Save(file);
}
