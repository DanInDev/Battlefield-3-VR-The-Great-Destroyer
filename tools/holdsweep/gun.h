#pragma once
// The gun as acheck2 loads it (its words on the command line, its environment), in its frame bone's space: the part the hand holds, what the pull alone
// carries, all the rest, the other drawn pieces (rest=); and the poses the part is drawn at while the hand is on it.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "magbase.h"
#include "meshdump.h"
#include "surface.h"

struct Pose {
    std::string name;
    float part[12], carry[12];  // the part's place (and what only the pull carries), from where it rests
    float slide = 0.0f;         // the hand moved along z on the part (handmag.cpp's g_lidGrabSlide), m
    int side = -1;              // only this hand's (0 the left, 1 the right: a handle swung out to the hand's side); -1 both
    bool Of(int hand) const { return side < 0 || side == hand; }
    Pose() { std::memcpy(part, kIdentity, 48), std::memcpy(carry, kIdentity, 48); }
};

struct Gun {
    meshdump::Mesh mesh;
    std::vector<int> label;  // each vertex's
    std::vector<std::string> labels;
    Surface surf[3], bare[3];  // 0 the part, 1 the carried, 2 the rest, at rest; bare: their triangles with their front in the air
    std::vector<Pose> poses;   // the first: where the part rests (a magazine's seat)
    std::vector<int> partTris, carryTris, restTris;  // (mesh.tris' first corners)
};
inline const char* const kWhat[3] = {"part", "carried", "gun"};

struct Words {  // key=value words, a key given more than once kept in order
    std::multimap<std::string, std::string> m;
    bool Has(const std::string& k) const { return m.count(k) > 0; }
    std::string Get(const std::string& k, const std::string& none = "") const {
        const auto it = m.find(k);
        return it == m.end() ? none : it->second;
    }
    float Num(const std::string& k, float none) const {
        const auto it = m.find(k);
        return it == m.end() ? none : std::strtof(it->second.c_str(), nullptr);
    }
    std::vector<std::string> All(const std::string& k) const {
        std::vector<std::string> out;
        for (auto r = m.equal_range(k); r.first != r.second; ++r.first)
            out.push_back(r.first->second);
        return out;
    }
};

// The line's own words before the environment's.
inline const Words*& OwnEnv() {
    static const Words* own = nullptr;
    return own;
}
inline const char* Env(const char* name) {
    if (const Words* own = OwnEnv())
        if (const auto it = own->m.find(name); it != own->m.end())
            return it->second.empty() ? nullptr : it->second.c_str();
    const char* e = std::getenv(name);
    return e && *e ? e : nullptr;
}
inline std::vector<float> Numbers(std::string text) {
    for (char& c : text)
        if (c == ',' || c == ';')
            c = ' ';
    std::istringstream in(text);
    std::vector<float> out;
    for (float f; in >> f;)
        out.push_back(f);
    return out;
}
inline std::vector<std::string> SplitAt(const std::string& text, char at) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string w; std::getline(in, w, at);)
        out.push_back(w);
    return out;
}

// A draw with no bones of its own (32 bytes a vertex: a sight, a rail), in its own space.
inline bool LoadRigid(const std::string& dir, int count, int start, meshdump::Mesh& m) {
    const std::string name = dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
    const auto vb = meshdump::ReadAll(name + "vb0.bin"), ib = meshdump::ReadAll(name + "ib.bin");
    size_t offset = 0;
    unsigned stride = 0;
    if (vb.empty() || ib.size() < static_cast<size_t>(start + count) * 2 || !magbase::VertexBuffer(name, offset, stride) || stride != 32)
        return false;
    const size_t n = (vb.size() - offset) / stride;
    for (size_t v = 0; v < n; ++v) {
        uint16_t h[3];
        std::memcpy(h, &vb[offset + v * stride], 6);
        for (int k = 0; k < 3; ++k)
            m.pos.push_back(meshdump::Half(h[k]));
        m.part.push_back(0);
    }
    for (int i = start; i + 2 < start + count; i += 3) {
        int c[3];
        bool keep = true;
        for (int k = 0; k < 3; ++k) {
            uint16_t v;
            std::memcpy(&v, &ib[2 * static_cast<size_t>(i + k)], 2);
            c[k] = v, keep = keep && v < n;
        }
        if (keep)
            m.tris.insert(m.tris.end(), c, c + 3);
    }
    return !m.tris.empty();
}

// The triangles of s with their front in the air.
inline void Exposed(const Surface& s, Surface& out) {
    std::vector<uint8_t> bare(s.Count(), 0);
    ParallelFor(s.Count(), [&](size_t t) {
        const float* a = s.Tri(static_cast<int>(t));
        float e1[3], e2[3], n[3];
        Sub(a + 3, a, e1), Sub(a + 6, a, e2), Cross3(e1, e2, n);
        const float len = std::sqrt(Dot3(n, n));
        if (len < 1e-12f)
            return;
        float span = 0.0f;
        for (int k = 0; k < 3; ++k)
            span = std::max({span, std::fabs(e1[k]), std::fabs(e2[k]), std::fabs(a[6 + k] - a[3 + k])});
        const int steps = std::clamp(static_cast<int>(span / 0.003f) + 1, 1, 24);
        for (int i = 0; i < steps && !bare[t]; ++i)
            for (int j = 0; i + j < steps && !bare[t]; ++j) {
                const float u = (static_cast<float>(i) + 1.0f / 3) / static_cast<float>(steps), v = (static_cast<float>(j) + 1.0f / 3) / static_cast<float>(steps);
                float q[3];
                for (int k = 0; k < 3; ++k)
                    q[k] = a[k] + e1[k] * u + e2[k] * v + s.sign * n[k] / len * 0.0003f;
                if (s.Winding(q) < 0.5)
                    bare[t] = 1;
            }
    });
    out = Surface{};
    for (size_t t = 0; t < s.Count(); ++t)
        if (bare[t]) {
            const float* a = s.Tri(static_cast<int>(t));
            out.Add(a, a + 3, a + 6, s.label[t], s.tag[t]);
        }
    out.Build();
    out.sign = s.sign;
}

inline void RockAt(float degrees, float hy, float hz, float drop, float* out) {
    const float a = degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
    const float m[12] = {1, 0, 0, 0, 0, c, s, hy - (c * hy + s * hz) + drop, 0, -s, c, hz - (-s * hy + c * hz)};
    std::memcpy(out, m, sizeof(m));
}

// The rows {at, 3x4} of a way's table in its header.
inline std::vector<std::array<float, 13>> WayRows(const std::string& file, const std::string& name) {
    std::ifstream f(file, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::vector<std::array<float, 13>> out;
    const size_t at = text.find(name + "[");
    const size_t open = at == std::string::npos ? at : text.find('{', at), end = open == std::string::npos ? open : text.find("};", open);
    if (end == std::string::npos)
        return out;
    std::vector<float> all;
    for (size_t i = open; i < end;) {
        if (text[i] == '/' && text[i + 1] == '/') {
            i = text.find('\n', i);
            continue;
        }
        if ((text[i] >= '0' && text[i] <= '9') || text[i] == '-') {
            char* after = nullptr;
            all.push_back(std::strtof(&text[i], &after));
            i = static_cast<size_t>(after - text.c_str());
            if (i < end && text[i] == 'f')
                ++i;
        } else
            ++i;
    }
    for (size_t i = 0; i + 13 <= all.size(); i += 13) {
        std::array<float, 13> r;
        std::copy(all.begin() + static_cast<std::ptrdiff_t>(i), all.begin() + static_cast<std::ptrdiff_t>(i) + 13, r.begin());
        out.push_back(r);
    }
    return out;
}

// The poses: the pull (acheck2's two numbers), turned and moved by its environment, or a magazine's way (way=). fine: close together, for the fit.
//   way=rock:<hook y>,<hook z>,<degrees in>,<mouth m>[,<degrees out, 20>]   off its hook, and hooked in (handmag.cpp's Rock and HookedAt)
//   way=down:<mm>                                                            straight down
//   way=rows:<header>:<kName>:<free m>                                       <kName>Off to free, and <kName>On
//   turns=<axis>,<a>,<b>:<deg>,<deg>,...                                     a lid: every opening; slides=<mm>,<mm>,...: the hand further along it
//   swing=<axis>,<a>,<b>:<deg>,...                                           a handle swung out to the hand's side: the left's so, the right's the other way
inline bool MakePoses(const Words& w, float pullMax, float pullStep, bool fine, std::vector<Pose>& out, std::string& why) {
    out.clear();
    float turn[12], move[12], slide0 = 0.0f;
    std::memcpy(turn, kIdentity, 48), std::memcpy(move, kIdentity, 48);
    if (const char* t = Env("VCHECK_TURN")) {
        char axis = 'y';
        float degrees = 0, a = 0, b = 0;
        if (std::sscanf(t, " %c %f %f %f", &axis, &degrees, &a, &b) != 4)
            return why = "VCHECK_TURN: <x|y|z> <degrees> <a> <b>", false;
        Turn(axis, degrees * 3.14159265f / 180.0f, a, b, turn);
    }
    if (const char* m = Env("VCHECK_MOVE")) {
        const std::vector<float> n = Numbers(m);
        if (n.size() != 12)
            return why = "VCHECK_MOVE: 12 numbers", false;
        std::memcpy(move, n.data(), 48);
    }
    if (const char* s = Env("VCHECK_SLIDE"))
        slide0 = std::strtof(s, nullptr) * 0.001f;
    std::vector<std::pair<std::string, std::array<float, 12>>> ways;
    auto way = [&](const std::string& name, const float* m) {
        std::array<float, 12> a;
        std::memcpy(a.data(), m, 48);
        ways.push_back({name, a});
    };
    char name[64];
    const std::string text = w.Get("way");
    if (text.rfind("rock:", 0) == 0) {
        const std::vector<float> n = Numbers(text.substr(5));
        if (n.size() < 4)
            return why = "way=rock:<hook y>,<hook z>,<degrees in>,<mouth>", false;
        const float most = n.size() > 4 ? n[4] : 20.0f;
        for (float a = 0.0f; a <= most + 0.01f; a += fine ? 1.0f : 2.0f) {
            float m[12];
            RockAt(a, n[0], n[1], 0.0f, m);
            std::snprintf(name, sizeof(name), "out%g", a), way(name, m);
        }
        for (int k = 1; k <= (fine ? 40 : 20); ++k) {
            const float x = static_cast<float>(k) / (fine ? 40.0f : 20.0f);
            float m[12];
            RockAt(n[2] * x, n[0], n[1], n[3] * x, m);
            std::snprintf(name, sizeof(name), "in%g", x), way(name, m);
        }
    } else if (text.rfind("down:", 0) == 0) {
        const float most = std::strtof(text.c_str() + 5, nullptr);
        for (float d = 0.0f; d <= most + 0.01f; d += fine ? 1.0f : 3.0f) {
            float m[12];
            std::memcpy(m, kIdentity, 48);
            m[7] = -d * 0.001f;
            std::snprintf(name, sizeof(name), "down%g", d), way(name, m);
        }
    } else if (text.rfind("rows:", 0) == 0) {
        const size_t last = text.rfind(':'), mid = text.rfind(':', last - 1);
        const std::string file = text.substr(5, mid - 5), table = text.substr(mid + 1, last - mid - 1);
        const float freeAt = std::strtof(text.c_str() + last + 1, nullptr);
        for (const char* which : {"Off", "On"}) {
            const auto rows = WayRows(file, table + which);
            if (rows.empty())
                return why = "no " + table + which + " in " + file, false;
            for (size_t i = 0; i < rows.size(); ++i) {
                if (which[1] == 'f' && rows[i][0] > freeAt + 0.006f)
                    break;
                std::snprintf(name, sizeof(name), "%s%g", which[1] == 'f' ? "off" : "on", rows[i][0]), way(name, &rows[i][1]);
                if (!fine || i + 1 >= rows.size())
                    continue;
                // (between two rows: their numbers blended, the turns a degree or two apart)
                for (int k = 1; k < 4; ++k) {
                    float m[12];
                    for (int c = 0; c < 12; ++c)
                        m[c] = rows[i][1 + static_cast<size_t>(c)] + (rows[i + 1][1 + static_cast<size_t>(c)] - rows[i][1 + static_cast<size_t>(c)]) * static_cast<float>(k) / 4.0f;
                    std::snprintf(name, sizeof(name), "%s%g+%d", which[1] == 'f' ? "off" : "on", rows[i][0], k), way(name, m);
                }
            }
        }
    } else if (!text.empty()) {
        return why = "way? " + text, false;
    } else {
        way("", kIdentity);
    }
    std::vector<std::pair<std::string, std::array<float, 12>>> turns;
    std::vector<int> sides;
    if (w.Has("swing")) {  // the left hand's turned as given, the right's the other way
        const std::string t = w.Get("swing");
        const size_t colon = t.find(':');
        const std::vector<float> at = Numbers(t.substr(2, colon - 2));
        if (colon == std::string::npos || at.size() != 2)
            return why = "swing=<axis>,<a>,<b>:<deg>,...", false;
        for (int s = 0; s < (w.Has("mirror") ? 2 : 1); ++s)
            for (float d : Numbers(t.substr(colon + 1))) {
                std::array<float, 12> m;
                Turn(t[0], (s ? -d : d) * 3.14159265f / 180.0f, at[0], at[1], m.data());
                std::snprintf(name, sizeof(name), "swing%g", s ? -d : d), turns.push_back({name, m}), sides.push_back(s);
            }
    } else if (w.Has("turns")) {
        const std::string t = w.Get("turns");
        const size_t colon = t.find(':');
        const std::vector<float> at = Numbers(t.substr(2, colon - 2));
        std::vector<float> degrees = Numbers(t.substr(colon + 1));
        if (at.size() != 2 || degrees.empty())
            return why = "turns=<axis>,<a>,<b>:<deg>,...", false;
        for (float d : degrees) {
            std::array<float, 12> m;
            Turn(t[0], d * 3.14159265f / 180.0f, at[0], at[1], m.data());
            std::snprintf(name, sizeof(name), "turn%g", d), turns.push_back({name, m});
        }
    } else {
        std::array<float, 12> m;
        std::memcpy(m.data(), turn, 48);
        turns.push_back({"", m});
    }
    std::vector<float> slides = w.Has("slides") ? Numbers(w.Get("slides")) : std::vector<float>{slide0 * 1000.0f};
    std::vector<float> pulls;
    const float step = fine ? std::min(1.0f, std::max(pullStep, 0.1f)) : pullStep;
    for (float p = 0.0f; p < pullMax - 0.001f; p += step)
        pulls.push_back(p);
    pulls.push_back(pullMax);
    sides.resize(turns.size(), -1);
    for (const auto& y : ways)
        for (const auto& t : turns)
            for (float s : slides)
                for (float p : pulls) {
                    Pose o;
                    const float back[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -p * 0.001f};
                    float a[12], b[12];
                    Mul(back, t.second.data(), a);
                    Mul(y.second.data(), a, b);
                    Mul(move, b, o.part);
                    std::memcpy(o.carry, back, 48);
                    o.slide = s * 0.001f;
                    o.name = y.first + t.first;
                    o.side = sides[static_cast<size_t>(&t - turns.data())];
                    if (slides.size() > 1)
                        std::snprintf(name, sizeof(name), "s%g", s), o.name += name;
                    if (pullMax > 0.0f || o.name.empty())
                        std::snprintf(name, sizeof(name), "pull%g", p), o.name += name;
                    out.push_back(o);
                }
    return true;
}

// The gun: acheck2's words <count> <start> <frame> <part bone>; its VCHECK_PART, VCHECK_PARTAT, VCHECK_ADD, VCHECK_ALSO; rest=, hide=, carry= here.
inline bool LoadGun(const std::string& build, int count, int start, int frame, int partBone, const Words& w, Gun& g, std::string& why) {
    if (!meshdump::LoadDraw(build, count, frame, {}, g.mesh, -1, 0, start))
        return why = "no draw " + std::to_string(count) + "@" + std::to_string(start) + " in " + build, false;
    std::map<std::string, int> labelOf;
    auto Label = [&](const std::string& s) {
        const auto it = labelOf.find(s);
        if (it != labelOf.end())
            return it->second;
        g.labels.push_back(s);
        const int n = static_cast<int>(g.labels.size()) - 1;
        labelOf[s] = n;
        return n;
    };
    for (int b : g.mesh.part)
        g.label.push_back(Label("bone " + std::to_string(b)));
    auto addMesh = [&](const meshdump::Mesh& m, const float* at, int id, int label) {
        const int base = static_cast<int>(g.mesh.pos.size() / 3);
        for (size_t v = 0; v < m.part.size(); ++v) {
            float q[3];
            ApplyM(at, &m.pos[v * 3], q);
            g.mesh.pos.insert(g.mesh.pos.end(), q, q + 3);
            g.mesh.part.push_back(id), g.label.push_back(label);
        }
        for (int t : m.tris)
            g.mesh.tris.push_back(base + t);
    };
    if (const char* text = Env("VCHECK_ADD"))
        for (const std::string& one : SplitAt(text, ';')) {
            std::vector<std::string> words{"add"};
            std::istringstream in(one);
            for (std::string x; in >> x;)
                words.push_back(x);
            std::vector<char*> av;
            for (std::string& x : words)
                av.push_back(x.data());
            magbase::Piece piece;
            int used = 0;
            if (!magbase::ParsePiece(static_cast<int>(av.size()), av.data(), 0, piece, used) || !magbase::AddPiece(build, piece, count, start, frame, g.mesh))
                return why = "VCHECK_ADD " + one, false;
            g.label.resize(g.mesh.part.size(), Label("the part's " + words[1]));
        }
    if (const char* text = Env("VCHECK_PART")) {
        int pc = 0, ps = 0, pb = 0;
        char drawText[64] = {};
        if (std::sscanf(text, "%63s %d", drawText, &pb) != 2)
            return why = "VCHECK_PART: <count>@<start> <bone>", false;
        meshdump::ParseDraw(drawText, pc, ps);
        float at[12];
        const std::vector<float> given = Env("VCHECK_PARTAT") ? Numbers(Env("VCHECK_PARTAT")) : std::vector<float>{};
        if (given.size() == 12) {
            std::memcpy(at, given.data(), 48);
        } else {
            const auto own = meshdump::ReadAll(build + "\\mesh_" + std::to_string(pc) + "_" + std::to_string(ps) + "_bones.bin");
            const auto first = meshdump::ReadAll(build + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_bones.bin");
            if (own.size() < 48u * static_cast<unsigned>(pb + 1) || first.size() < 48u * static_cast<unsigned>(frame + 1))
                return why = std::string("no bones for VCHECK_PART ") + text, false;
            float inverse[12];
            InvertRigid(reinterpret_cast<const float*>(first.data()) + frame * 12, inverse);
            Mul(inverse, reinterpret_cast<const float*>(own.data()) + pb * 12, at);
        }
        meshdump::Mesh part;
        if (!meshdump::LoadDraw(build, pc, pb, {}, part, pb, 0, ps))
            return why = std::string("no part draw ") + text, false;
        addMesh(part, at, -2, Label("the part's " + std::string(drawText)));
    }
    std::vector<std::string> rests = w.All("rest");
    for (const std::string& text : rests) {
        const std::vector<std::string> f = SplitAt(text, '|');
        if (f.size() < 6)
            return why = "rest=<folder>|<count>|<start>|<bone>|<x> <y> <z>|<label>: " + text, false;
        const int rc = std::atoi(f[1].c_str()), rs = std::atoi(f[2].c_str()), rb = std::atoi(f[3].c_str());
        float at[12];
        std::memcpy(at, kIdentity, 48);
        std::sscanf(f[4].c_str(), "%f %f %f", &at[3], &at[7], &at[11]);
        meshdump::Mesh m;
        if (!LoadRigid(f[0], rc, rs, m) && !meshdump::LoadDraw(f[0], rc, rb, {}, m, rb, 0, rs))
            return why = "no draw for rest=" + text, false;
        addMesh(m, at, -3, Label(f[5]));
    }
    std::set<int> part{-2}, carry, hide;
    if (partBone >= 0)
        part.insert(partBone);
    if (const char* also = Env("VCHECK_ALSO"))
        for (float b : Numbers(also))
            part.insert(static_cast<int>(b));
    for (float b : Numbers(w.Get("carry")))
        carry.insert(static_cast<int>(b));
    for (float b : Numbers(w.Get("hide")))
        hide.insert(static_cast<int>(b));
    int mixed = 0, hidden = 0;
    for (size_t t = 0; t + 2 < g.mesh.tris.size(); t += 3) {
        const size_t v[3] = {static_cast<size_t>(g.mesh.tris[t]), static_cast<size_t>(g.mesh.tris[t + 1]), static_cast<size_t>(g.mesh.tris[t + 2])};
        int on[3] = {}, gone = 0;
        for (const size_t c : v) {
            const int b = g.mesh.part[c];
            gone += b >= 0 && hide.count(b) ? 1 : 0;
            ++on[b != -3 && part.count(b) ? 0 : b >= 0 && carry.count(b) ? 1 : 2];
        }
        if (gone) {
            ++hidden;
            continue;
        }
        const int which = on[0] == 3 ? 0 : on[1] == 3 ? 1 : 2;
        mixed += on[which] != 3 ? 1 : 0;
        const int l = g.label[v[0]] == g.label[v[1]] ? g.label[v[0]] : g.label[v[2]];
        g.surf[which].Add(&g.mesh.pos[v[0] * 3], &g.mesh.pos[v[1] * 3], &g.mesh.pos[v[2] * 3], l);
        (which == 0 ? g.partTris : which == 1 ? g.carryTris : g.restTris).push_back(static_cast<int>(t));
    }
    if (!g.surf[0].Count())
        return why = "the part has no triangles", false;
    for (int k = 0; k < 3; ++k) {
        g.surf[k].Build();
        g.surf[k].sign = 1.0f;  // every draw's triangles turn the same way; a strip's own volume can't tell it
        Exposed(g.surf[k], g.bare[k]);
    }
    std::printf("the gun: the part %zu triangles (%zu exposed), carried %zu, the rest %zu (%zu exposed); %d mixed (with the rest), %d hidden\n", g.surf[0].Count(), g.bare[0].Count(),
                g.surf[1].Count(), g.surf[2].Count(), g.bare[2].Count(), mixed, hidden);
    return true;
}
