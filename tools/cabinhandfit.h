#pragma once
// The hands of the tank's cabin (src/cabinholds.h, src/cabinhands.cpp) on the player's own meshes (the cabin's file, as tools/cabindata.py and the mod make it), for
// tools/cabinholdfit.cpp, which fits them, and tools/cabinhandstest.cpp, which measures them again: the gloves as grenadefit.h's hands (both in the left's
// layout, the right mirrored into it), the things they hold as closed surfaces, how deep anything is in anything, and pictures of it.

#include "../src/cabinfile.h"
#include "../src/cabinholds.h"
#include "../src/cabinplaces.h"
#include "../src/seathands.h"
#include "grenadefit.h"
#include "grenadelook.h"

namespace cabinhandfit {

using namespace grenadefit;

// ---------------------------------------------------------------- what the file has

struct File {
    std::vector<uint8_t> bytes;
    cabinfile::View view;
    Hand hand[2];      // the gloves, in the left's layout, in the gloves' own bind space (the file's turned half round)
};
inline bool Load(const std::string& path, File& f) {
    f.bytes = meshdump::ReadAll(path);
    if (f.bytes.empty() || !cabinfile::Good(f.bytes.data(), static_cast<uint32_t>(f.bytes.size())))
        return false;
    f.view.base = reinterpret_cast<const char*>(f.bytes.data());
    const cabinfile::Mesh* arms = f.view.mesh("arms");
    if (!arms)
        return false;
    const cabinfile::Vertex* v = f.view.vertices(*arms);
    const uint32_t* index = f.view.indices(*arms);
    for (int side = 0; side < 2; ++side) {
        Hand& h = f.hand[side];
        h.name = side ? "the right glove" : "the left glove", h.side = side;
        std::map<uint32_t, int> had;
        for (uint32_t s = 0; s < arms->sectionCount; ++s) {
            const cabinfile::Section& part = f.view.sections(*arms)[s];
            if (part.material < 0 || std::strncmp(f.view.materials()[part.material].name, "Gloves", 6) != 0)
                continue;
            for (uint32_t t = part.firstIndex; t + 2 < part.firstIndex + part.indexCount; t += 3) {
                int corner[3] = {};
                bool mine = true;
                for (int c = 0; c < 3 && mine; ++c) {
                    const cabinfile::Vertex& from = v[index[t + static_cast<uint32_t>(c)]];
                    GloveVertex x{};
                    x.pos[0] = side ? from.at[0] : -from.at[0], x.pos[1] = from.at[1], x.pos[2] = -from.at[2];
                    int best = 0;
                    for (int k = 0; k < 4; ++k) {
                        x.weight[k] = static_cast<float>(from.weight[k]) / 255.0f;
                        x.bone[k] = handpose::kBones;
                        if (!from.weight[k])
                            continue;
                        const seathands::Part is = seathands::PartOf(static_cast<int>(f.view.bones()[from.bone[k]].spare[0]) - 1);
                        if (is.kind != seathands::Kind::kHand || is.side != side)
                            mine = false;
                        else
                            x.bone[k] = side ? handpose::kLeftOfRight[is.glove - handpose::kRightFirst] : is.glove;
                        if (x.weight[k] > x.weight[best])
                            best = k;
                    }
                    if (!mine)
                        break;
                    x.finger = handpose::FingerOf(x.bone[best]);
                    const auto it = had.insert({index[t + static_cast<uint32_t>(c)], static_cast<int>(h.v.size())});
                    if (it.second)
                        h.v.push_back(x), h.bareSkin.push_back(0);
                    corner[c] = it.first->second;
                }
                if (mine)
                    h.tris.insert(h.tris.end(), {corner[0], corner[side ? 2 : 1], corner[side ? 1 : 2]});
            }
        }
        if (h.tris.empty())
            return false;
        detail::Finish(h);
    }
    return true;
}

// A mesh of the file's into a thing, in axes of its own: about origin; mirrored: across x = 0 there.
inline void AddMesh(const File& f, const char* name, const float* origin, bool mirrored, M67& m) {
    const cabinfile::Mesh* mesh = f.view.mesh(name);
    if (!mesh)
        return;
    const cabinfile::Vertex* v = f.view.vertices(*mesh);
    const uint32_t* index = f.view.indices(*mesh);
    for (uint32_t t = 0; t + 2 < mesh->indexCount; t += 3) {
        float p[3][3], n[3][3];
        for (int c = 0; c < 3; ++c) {
            const cabinfile::Vertex& from = v[index[t + static_cast<uint32_t>(mirrored && c ? 3 - c : c)]];
            for (int k = 0; k < 3; ++k)
                p[c][k] = from.at[k] - origin[k], n[c][k] = from.normal[k];
            if (mirrored)
                p[c][0] = -p[c][0], n[c][0] = -n[c][0];
        }
        float e1[3], e2[3], x[3];
        Sub(p[1], p[0], e1), Sub(p[2], p[0], e2), Cross(e1, e2, x);
        if (Length(x) < 1e-12f)
            continue;
        for (int c = 0; c < 3; ++c) {
            m.tris.push_back(static_cast<int>(m.pos.size() / 3));
            m.pos.insert(m.pos.end(), p[c], p[c] + 3), m.normal.insert(m.normal.end(), n[c], n[c] + 3);
        }
        m.piece.push_back(static_cast<uint8_t>(kBody));
        m.body.Add(p[0], p[1], p[2], kBody);
    }
}
inline void AddTriangle(const float* a, const float* b, const float* c, M67& m) {
    float e1[3], e2[3], x[3];
    Sub(b, a, e1), Sub(c, a, e2), Cross(e1, e2, x), Unit(x);
    for (const float* p : {a, b, c}) {
        m.tris.push_back(static_cast<int>(m.pos.size() / 3));
        m.pos.insert(m.pos.end(), p, p + 3), m.normal.insert(m.normal.end(), x, x + 3);
    }
    m.piece.push_back(static_cast<uint8_t>(kBody));
    m.body.Add(a, b, c, kBody);
}
// A box with its edges cut off by cut (as cabindata.py's boxed).
inline void AddBox(const float* least, const float* most, float cut, M67& m) {
    float mid[3], half[3];
    for (int k = 0; k < 3; ++k)
        mid[k] = 0.5f * (least[k] + most[k]), half[k] = 0.5f * (most[k] - least[k]);
    using P = std::array<float, 3>;
    const auto point = [&](const float* sign, int on) {
        P o{};
        for (int k = 0; k < 3; ++k)
            o[static_cast<size_t>(k)] = mid[k] + sign[k] * (half[k] - (k == on ? 0.0f : cut));
        return o;
    };
    const auto face = [&](const std::vector<P>& p, const float* n) {
        for (size_t k = 1; k + 1 < p.size(); ++k) {
            float e1[3], e2[3], x[3];
            Sub(p[k].data(), p[0].data(), e1), Sub(p[k + 1].data(), p[0].data(), e2), Cross(e1, e2, x);
            const bool out = Dot(x, n) > 0.0f;
            AddTriangle(p[0].data(), p[out ? k : k + 1].data(), p[out ? k + 1 : k].data(), m);
        }
    };
    for (int a = 0; a < 3; ++a) {
        const int b = (a + 1) % 3, c = (a + 2) % 3;
        for (float s : {-1.0f, 1.0f}) {
            std::vector<P> p;
            for (int i = 0; i < 4; ++i) {
                float q[3];
                q[a] = s, q[b] = i == 0 || i == 3 ? -1.0f : 1.0f, q[c] = i < 2 ? -1.0f : 1.0f;
                p.push_back(point(q, a));
            }
            float n[3] = {};
            n[a] = s;
            face(p, n);
            for (float w : {-1.0f, 1.0f}) {
                if (cut <= 0.0f)
                    continue;
                float e0[3], e1[3], en[3] = {};
                e0[a] = e1[a] = s, e0[b] = e1[b] = w, e0[c] = -1.0f, e1[c] = 1.0f;
                en[a] = s, en[b] = w;
                face({point(e0, a), point(e1, a), point(e1, b), point(e0, b)}, en);
            }
        }
    }
    for (int i = 0; i < 8 && cut > 0.0f; ++i) {
        const float q[3] = {i & 1 ? 1.0f : -1.0f, i & 2 ? 1.0f : -1.0f, i & 4 ? 1.0f : -1.0f};
        face({point(q, 0), point(q, 1), point(q, 2)}, q);
    }
}
// A round bar along y: so many faces about it, the middle of each `half` from its axis, the rims of its flat ends cut off by cut.
inline void AddRod(float x, float z, float half, int faces, float low, float high, float cut, M67& m) {
    const float step = 6.2831853f / static_cast<float>(faces), out = half / std::cos(0.5f * step);
    const auto at = [&](int i, float r, float y, float* p) {
        const float a = (static_cast<float>(i) + 0.5f) * step;
        p[0] = x + r * std::sin(a), p[1] = y, p[2] = z + r * std::cos(a);
    };
    for (int i = 0; i < faces; ++i) {
        const float r[4] = {out - cut, out, out, out - cut}, y[4] = {low, low + cut, high - cut, high};
        for (int k = 0; k < 3; ++k) {
            float a[3], b[3], c[3], d[3];
            at(i, r[k], y[k], a), at(i + 1, r[k], y[k], b), at(i + 1, r[k + 1], y[k + 1], c), at(i, r[k + 1], y[k + 1], d);
            AddTriangle(a, b, c, m), AddTriangle(a, c, d, m);
        }
        for (int end = 0; end < 2; ++end) {
            const float middle[3] = {x, end ? high : low, z};
            float a[3], b[3];
            at(i, out - cut, middle[1], a), at(i + 1, out - cut, middle[1], b);
            AddTriangle(middle, end ? a : b, end ? b : a, m);
        }
    }
}
inline void Finished(M67& m) {
    m.body.Build();
    Exposed(m.body, m.bodyBare);
}

// The things, in the left hand's layout and in axes of their own: a stick about its foot, a handle about its bar's middle (its posts and the panel behind it),
// the toy about its foot's middle.
inline void MakeStick(const File& f, int side, M67& m) {
    const float foot[3] = {cabinplaces::kStickFoot[side].x, cabinplaces::kStickFoot[side].y, cabinplaces::kStickFoot[side].z};
    AddMesh(f, side ? "stickR" : "stickL", foot, side == 1, m);
    Finished(m);
}
inline constexpr float kPanelFront = 0.0977f;  // z: the plates of the keys on the panel, the furthest that stands out of it beside the handles
struct Bar {
    float half = cabinplaces::kHandle[0].half, z = cabinplaces::kHandle[0].middle.z;
    int faces = 16;
};
inline Bar g_bar;  // (cabinplaces.h's; the fitter tries others)
inline void MakeHandle(M67& m, bool panel) {
    const cabinplaces::Handle& h = cabinplaces::kHandle[0];
    const float r = g_bar.half, behind = kPanelFront - g_bar.z;
    AddRod(0.0f, 0.0f, r, g_bar.faces, -h.up, h.up, 0.002f, m);
    for (float s : {-1.0f, 1.0f}) {
        const float a = s * h.up, b = s * (h.up - cabinplaces::kHandlePost);
        const float low[3] = {-r + 0.001f, std::min(a, b), behind - 0.002f}, high[3] = {r - 0.001f, std::max(a, b), 0.0f};
        AddBox(low, high, 0.002f, m);
    }
    if (panel) {
        const float low[3] = {-0.12f, -0.25f, behind - 0.06f}, high[3] = {0.05f, 0.25f, behind};
        AddBox(low, high, 0.0f, m);
    }
    Finished(m);
}
// The steel wall right of the right handle, in a handle's axes and the left's layout: how far a point is before it (m; - past it). It leans: its face is at
// x 1.009 at y 2.12 and 0.2135 of a metre further out each metre down.
inline float ToWall(const float* p) {
    const cabinplaces::Handle& h = cabinplaces::kHandle[1];
    const float y = h.middle.y + p[1], x = h.middle.x - p[0];
    return (1.009f + (2.12f - y) * 0.2135f - x) * 0.978f;
}
inline void MakeToy(const File& f, bool mirrored, M67& m) {
    const float none[3] = {};
    AddMesh(f, "toy", none, mirrored, m);
    Finished(m);
}

// ---------------------------------------------------------------- measured whole

struct Judged {
    Measured me;
    float fingers = 0.0f, palm = 0.0f;  // mm: a finger in another; a finger's last two parts (the thumb's last) in the palm
    int which[2] = {}, tip = 0;
    float Deepest() const { return std::max({me.Most(), fingers, palm}); }
};
// The palm with the skin over the knuckles, a closed thing of its own.
inline Hand PalmOf(const Hand& h) {
    Hand p;
    p.name = h.name, p.side = h.side, p.v = h.v;
    for (size_t t = 0; t < h.tris.size(); t += 3)
        if (const int set = h.triSet[t / 3]; set == 0 || (set != kCuff && (set - 1) % 4 == 0))
            p.tris.insert(p.tris.end(), h.tris.begin() + static_cast<std::ptrdiff_t>(t), h.tris.begin() + static_cast<std::ptrdiff_t>(t) + 3);
    detail::Finish(p);
    return p;
}
inline float FingersInPalm(const Hand& h, const float (*bones)[12], float step, int& which) {
    float same[12], most = 0.0f;
    grenadedraw::Identity(same);
    Posed palm;
    PoseHand(PalmOf(h), bones, same, palm);
    for (int f = 0; f < 5; ++f) {
        Posed finger;
        PoseHand(FingerOfHand(h, f), bones, same, finger);
        Measured me;
        Measure(finger, palm.all, palm.bare, step, me, 0.02f);
        for (int part = f ? 2 : 3; part < 4; ++part)
            if (me.skin[SetOf(f, part)].mm > most)
                most = me.skin[SetOf(f, part)].mm, which = f;
    }
    return most;
}
inline void Judge(const M67& thing, const Hand& h, const float* on, const float (*bones)[12], float step, Judged& j) {
    float place[12];
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Measure(posed, thing.body, thing.bodyBare, step, j.me);
    j.fingers = FingersInEachOther(h, bones, step, j.which), j.palm = FingersInPalm(h, bones, step, j.tip);
}
// How much can be seen through a hand and what it holds, looked at along `way`: the background they close in all round, in mm2 (a fist round a bar: none).
struct Flat3 {
    std::vector<std::array<float, 3>> corner;  // (three a triangle)
};
inline double Daylight(const Flat3& all, const float* way, float cell = 0.0005f) {
    float w[3] = {way[0], way[1], way[2]}, u[3], v[3];
    Unit(w);
    const float some[3] = {std::fabs(w[1]) < 0.8f ? 0.0f : 1.0f, std::fabs(w[1]) < 0.8f ? 1.0f : 0.0f, 0.0f};
    Cross(some, w, u), Unit(u), Cross(w, u, v);
    float least[2] = {1e9f, 1e9f}, most[2] = {-1e9f, -1e9f};
    std::vector<std::array<float, 2>> at(all.corner.size());
    for (size_t i = 0; i < at.size(); ++i) {
        at[i] = {Dot(all.corner[i].data(), u), Dot(all.corner[i].data(), v)};
        for (size_t k = 0; k < 2; ++k)
            least[k] = std::min(least[k], at[i][k]), most[k] = std::max(most[k], at[i][k]);
    }
    const int across = static_cast<int>((most[0] - least[0]) / cell) + 5, down = static_cast<int>((most[1] - least[1]) / cell) + 5;
    std::vector<uint8_t> is(static_cast<size_t>(across) * static_cast<size_t>(down), 0);
    const auto cellOf = [&](int x, int y) -> uint8_t& { return is[static_cast<size_t>(y) * static_cast<size_t>(across) + static_cast<size_t>(x)]; };
    for (size_t t = 0; t + 2 < at.size(); t += 3) {
        float p[3][2];
        for (size_t c = 0; c < 3; ++c)
            for (size_t k = 0; k < 2; ++k)
                p[c][k] = (at[t + c][k] - least[k]) / cell + 2.0f;
        const float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
        if (std::fabs(area) < 1e-6f)
            continue;
        const int x0 = static_cast<int>(std::min({p[0][0], p[1][0], p[2][0]})), x1 = static_cast<int>(std::max({p[0][0], p[1][0], p[2][0]})) + 1;
        const int y0 = static_cast<int>(std::min({p[0][1], p[1][1], p[2][1]})), y1 = static_cast<int>(std::max({p[0][1], p[1][1], p[2][1]})) + 1;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                bool in = true;
                for (int c = 0; c < 3 && in; ++c) {
                    const float *a = p[c], *b = p[(c + 1) % 3];
                    in = ((b[0] - a[0]) * (static_cast<float>(y) - a[1]) - (b[1] - a[1]) * (static_cast<float>(x) - a[0])) * (area > 0.0f ? 1.0f : -1.0f) >= -1e-4f;
                }
                if (in)
                    cellOf(x, y) = 1;
            }
    }
    std::vector<int> go = {0};
    is[0] = 2;
    while (!go.empty()) {
        const int c = go.back(), x = c % across, y = c / across;
        go.pop_back();
        for (const auto& s : {std::array<int, 2>{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}})
            if (s[0] >= 0 && s[1] >= 0 && s[0] < across && s[1] < down && cellOf(s[0], s[1]) == 0)
                cellOf(s[0], s[1]) = 2, go.push_back(s[1] * across + s[0]);
    }
    size_t held = 0;
    for (const uint8_t c : is)
        held += c == 0;
    return static_cast<double>(held) * cell * cell * 1e6;
}
// ... a posed hand on a bar alone, looked at from all round: the most of it, and from where.
inline double DaylightRound(const Hand& h, const float (*bones)[12], const float* on, const M67& bar, float* from, double* mean = nullptr) {
    float place[12];
    grenadedraw::Invert(on, place);
    Flat3 all;
    for (const int v : h.tris) {
        float p[3];
        std::array<float, 3> q{};
        PoseVertex(h.v[static_cast<size_t>(v)], bones, p), grenadedraw::Transform(place, p, q.data());
        all.corner.push_back(q);
    }
    for (const int v : bar.tris)
        all.corner.push_back({bar.pos[static_cast<size_t>(v) * 3], bar.pos[static_cast<size_t>(v) * 3 + 1], bar.pos[static_cast<size_t>(v) * 3 + 2]});
    double most = 0.0, sum = 0.0;
    constexpr int kViews = 60;  // (half a ball of them: from the other side it is the same light)
    for (int i = 0; i < kViews; ++i) {
        const float y = 1.0f - (static_cast<float>(i) + 0.5f) / static_cast<float>(kViews), r = std::sqrt(1.0f - y * y), a = 2.39996323f * static_cast<float>(i);
        const float way[3] = {r * std::cos(a), y, r * std::sin(a)};
        const double light = Daylight(all, way);
        sum += light;
        if (light > most)
            most = light, std::memcpy(from, way, sizeof(way));
    }
    if (mean)
        *mean = sum / kViews;
    return most;
}
// ---------------------------------------------------------------- pictures

// A posed hand (its table in the left's layout) on the thing (on: the thing in the hand's bind space, the left's layout), drawn in the thing's own axes;
// mirrored: as the right hand has it.
inline void HandScene(const Hand& h, const float (*bones)[12], const float* on, bool mirrored, grenadelook::Scene& s) {
    float place[12];
    grenadedraw::Invert(on, place);
    std::vector<float> at(h.v.size() * 3), sum(h.v.size() * 3, 0.0f);
    for (size_t i = 0; i < h.v.size(); ++i) {
        PoseVertex(h.v[i], bones, &at[i * 3]);
        grenadedraw::Transform(place, &at[i * 3], &at[i * 3]);
        if (mirrored)
            at[i * 3] = -at[i * 3];
    }
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        float e1[3], e2[3], x[3];
        const float* a = &at[static_cast<size_t>(h.tris[t]) * 3];
        Sub(&at[static_cast<size_t>(h.tris[t + 1]) * 3], a, e1), Sub(&at[static_cast<size_t>(h.tris[t + 2]) * 3], a, e2), Cross(e1, e2, x);
        for (size_t c = 0; c < 3; ++c)
            for (size_t k = 0; k < 3; ++k)
                sum[static_cast<size_t>(h.weld[static_cast<size_t>(h.tris[t + c])]) * 3 + k] += mirrored ? -x[k] : x[k];
    }
    static const uint8_t kOf[6][3] = {{186, 140, 108}, {168, 150, 116}, {150, 134, 104}, {168, 150, 116}, {150, 134, 104}, {160, 140, 108}};  // (each finger its own shade: which is which)
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        const float* p[3];
        float n[3][3];
        for (size_t c = 0; c < 3; ++c) {
            const size_t v = static_cast<size_t>(h.tris[t + c]);
            p[c] = &at[v * 3];
            std::memcpy(n[c], &sum[static_cast<size_t>(h.weld[v]) * 3], 12), Unit(n[c]);
        }
        const int set = h.triSet[t / 3], f = set == 0 || set == kCuff ? 5 : (set - 1) / 4;
        s.Add(p[0], p[1], p[2], n[0], n[1], n[2], kOf[f], 0.05f);
    }
}
inline void ThingScene(const M67& m, bool mirrored, const uint8_t* colour, grenadelook::Scene& s) {
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        float p[3][3], n[3][3];
        for (size_t c = 0; c < 3; ++c) {
            const size_t v = static_cast<size_t>(m.tris[t + c]);
            std::memcpy(p[c], &m.pos[v * 3], 12), std::memcpy(n[c], &m.normal[v * 3], 12);
            if (mirrored)
                p[c][0] = -p[c][0], n[c][0] = -n[c][0];
        }
        s.Add(p[0], p[1], p[2], n[0], n[1], n[2], colour, 0.12f);
    }
}
struct Shot {
    const char* name;
    float from[3], up[3];
};
inline bool Shots(const grenadelook::Scene& s, const float* middle, float span, const Shot* shots, int count, int across, int size, const std::string& path, const std::string& what) {
    grenadelook::Picture sheet(size * across, size * ((count + across - 1) / across));
    for (int i = 0; i < count; ++i) {
        grenadelook::Picture one = grenadelook::Draw(s, grenadelook::Flat(middle, shots[i].from, shots[i].up, span), size, (i ? "" : what + ", ") + shots[i].name);
        sheet.Blit(one, (i % across) * size, (i / across) * size);
    }
    return sheet.Save(path);
}
inline constexpr Shot kRound[8] = {{"from the player", {0, 0, 1}, {0, 1, 0}},          {"from the player's eye", {0.15f, 0.9f, 0.75f}, {0, 1, 0}},
                            {"from the left", {-1, 0, 0}, {0, 1, 0}},           {"from the right", {1, 0, 0}, {0, 1, 0}},
                            {"from ahead", {0, 0, -1}, {0, 1, 0}},              {"from ahead and right", {0.8f, 0.2f, -0.8f}, {0, 1, 0}},
                            {"from above", {0, 1, 0.001f}, {0, 0, -1}},         {"from below", {0, -1, 0.001f}, {0, 0, 1}}};
inline constexpr uint8_t kSteel[3] = {112, 132, 156};

}  // namespace cabinhandfit
