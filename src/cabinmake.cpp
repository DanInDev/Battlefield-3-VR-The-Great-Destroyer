// The tank's cabin's file made on the player's own PC (cabinmake.h; docs/research/tank-cabin.md, "The file"): tools/cabindata.py, step for step, the same sums in
// doubles in the same order, so the very same bytes come out. Their SHA-1 is known beforehand (cabinaddr::kMade), and that is also how a kept file is known to be
// whole and this version's. Change the one, change the other, and have cabindata.py write src/cabinaddr.h anew. Offline test: cabinmaketest.
#include "cabinmake.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <exception>
#include <type_traits>

#include "cabinaddr.h"
#include "cabinfile.h"
#include "gamefiles.h"

// (Two sums in one step round otherwise than one after the other: never here.)
#pragma fp_contract(off)

namespace cabinmake {
namespace {

namespace addr = cabinaddr;
using Bytes = std::vector<uint8_t>;
using gamefiles::Key;

constexpr uint32_t kHead = sizeof(cabinfile::Head);
static_assert(kHead == 80 && sizeof(cabinfile::Mesh) == 96 && sizeof(cabinfile::Material) == 80 && sizeof(cabinfile::Texture) == 96 &&
                  sizeof(cabinfile::Bone) == 144 && sizeof(cabinfile::Section) == 32,
              "the file as cabindata.py writes it");

void Say(const Setup& setup, const char* format, ...) {
    if (!setup.log)
        return;
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    setup.log(text);
}

// ------------------------------------------------------------------------------------------------- the pieces, out of the game's archives
class Game {
public:
    explicit Game(const Setup& setup) : setup_(setup) {}

    // Where each of the pieces lies, by both catalogues. False: some piece is nowhere, and why.
    bool Find() {
        for (const addr::Piece& p : addr::kPieces)
            Want(p);
        for (const addr::Texture& t : addr::kTextures)
            Want(t.piece);
        std::sort(keys_.begin(), keys_.end());
        keys_.erase(std::unique(keys_.begin(), keys_.end()), keys_.end());
        places_.resize(keys_.size());
        // The patch's first, as the game itself does. (Where both name a piece its bytes are the same: the key is their SHA-1.)
        for (const wchar_t* at : {L"\\Update\\Patch\\Data", L"\\Data"}) {
            if (Stopped())
                return false;
            gamefiles::File file;
            if (file.Open(setup_.game + at + L"\\cas.cat") == 0 && gamefiles::ScanCatalogue(file, keys_, places_, static_cast<int>(roots_.size()), {}) >= 0)
                roots_.push_back(setup_.game + at);
        }
        if (roots_.empty())
            return No("the game's own files aren't in its folder (no Data\\cas.cat that can be read)");
        for (const addr::Piece& p : addr::kPieces)
            if (!Has(p))
                return false;
        for (const addr::Texture& t : addr::kTextures)
            if (!Has(t.piece))
                return false;
        return true;
    }

    // A piece's bytes, proven and unpacked, behind what `to` holds already. False: not to be had, and why (`to` is as long as it was).
    bool Read(const addr::Piece& p, Bytes& to) {
        const size_t before = to.size();
        if (Stopped())
            return false;
        Bytes stored;
        if (!Stored(p, stored))
            return false;
        if (p.bytes == p.stored)
            to.insert(to.end(), stored.begin(), stored.end());
        else if (!Unpacked(stored, p.bytes, to)) {
            to.resize(before);
            return stopped_ ? false : No("%s can't be unpacked", p.name);
        }
        return true;
    }

    bool Stopped() {
        if (!stopped_ && setup_.stop && setup_.stop())
            stopped_ = true, why_ = "stopped";
        return stopped_;
    }
    bool No(const char* format, ...) {
        char text[384];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        why_ = text;
        return false;
    }
    bool WasStopped() const { return stopped_; }
    const char* Why() const { return why_.c_str(); }

private:
    void Want(const addr::Piece& p) {
        Key key;
        if (gamefiles::KeyFrom(p.key, key))
            keys_.push_back(key);
    }
    const std::vector<gamefiles::Place>* Places(const addr::Piece& p, Key& key) const {
        if (!gamefiles::KeyFrom(p.key, key))
            return nullptr;
        const auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        return it == keys_.end() || !(*it == key) ? nullptr : &places_[static_cast<size_t>(it - keys_.begin())];
    }
    bool Has(const addr::Piece& p) {
        Key key;
        const auto* places = Places(p, key);
        return places && !places->empty() ? true : No("this copy of the game doesn't have %s as the mod knows it", p.name);
    }
    bool Stored(const addr::Piece& p, Bytes& out) {
        Key key;
        const auto* places = Places(p, key);
        if (!places)
            return No("%s wasn't looked for", p.name);
        std::string last = "it isn't in the catalogue";
        for (const gamefiles::Place& at : *places) {
            char name[16];
            std::snprintf(name, sizeof(name), "cas_%02u.cas", at.cas);
            gamefiles::File cas;
            if (at.size != p.stored || at.cas < 1 || at.cas > gamefiles::limits::kCasNumber) {
                last = std::string(name) + " has it in another size";
                continue;
            }
            if (const DWORD error = cas.Open(roots_[static_cast<size_t>(at.root)] + L"\\" + gamefiles::CasName(at.cas))) {
                last = std::string(name) + " can't be opened, Windows' error " + std::to_string(error);
                continue;
            }
            out.resize(p.stored);
            if (cas.Read(at.offset, out.data(), out.size(), {}) != out.size())
                last = std::string(name) + " ends before it does";
            else if (!(gamefiles::Sha1(out.data(), out.size()) == key))
                last = std::string(name) + " is damaged there";
            else
                return true;
        }
        return No("%s can't be read (%s)", p.name, last.c_str());
    }
    // A row of blocks (big-endian: u32 the size out, u16 the kind, u16 the size stored; none: as many as come out). gamefiles::Unblock isn't asked: a small
    // mip's block is a zlib stream even where that is longer than the plain bytes would be, which it takes for plain ones. So the stream itself says it.
    bool Unpacked(const Bytes& raw, uint32_t bytes, Bytes& to) {
        const size_t from = to.size();
        for (size_t at = 0; raw.size() - at >= 8;) {
            if (Stopped())
                return false;
            const uint32_t full = gamefiles::Be32(&raw[at]), stored = gamefiles::Be16(&raw[at + 6]);
            at += 8;
            const size_t take = stored ? stored : full, was = to.size();
            if (take > raw.size() - at || full > bytes - (was - from))
                return false;
            if (take > 2 && raw[at] == 0x78 && (0x7800u | raw[at + 1]) % 31 == 0) {
                gamefiles::Inflater inflater(raw.data() + at + 2, take - 2, to, was + full);
                if (!inflater.Run() || to.size() - was != full)
                    to.resize(was);
            }
            if (to.size() == was && full) {
                if (take != full)
                    return false;
                to.insert(to.end(), raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + take));
            }
            at += take;
        }
        return to.size() - from == bytes;
    }

    const Setup& setup_;
    std::vector<Key> keys_;
    std::vector<std::vector<gamefiles::Place>> places_;
    std::vector<std::wstring> roots_;
    std::string why_;
    bool stopped_ = false;
};

// ------------------------------------------------------------------------------------------------- the meshes, in cabin space
using P = std::array<double, 3>;

template <class T>
T At(const Bytes& from, size_t at) {
    T v;
    std::memcpy(&v, &from[at], sizeof(T));
    return v;
}
double Half(const Bytes& from, size_t at) {
    const uint32_t h = At<uint16_t>(from, at), e = h >> 10 & 31, m = h & 1023;
    const double v = e ? std::ldexp(1024.0 + m, static_cast<int>(e) - 25) : std::ldexp(static_cast<double>(m), -24);
    return h & 0x8000 ? -v : v;
}
P Unit(const P& v) {
    const double n = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    return n > 0.0 ? P{v[0] / n, v[1] / n, v[2] / n} : P{0.0, 1.0, 0.0};
}
P Cross(const P& e, const P& f) { return {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]}; }
// Half a turn about y: the mesh faces the other way.
P Turned(const P& v) { return {0.0 - v[0], v[1], 0.0 - v[2]}; }
P Backwards(const P& v) { return {0.0 - v[0], 0.0 - v[1], 0.0 - v[2]}; }

struct Corner {
    P at{}, normal{}, tangent{};
    double sign = 1.0;
    std::array<double, 2> uv{};
    std::array<uint8_t, 4> bone{}, weight{255, 0, 0, 0};
    uint32_t uv2 = 0;  // two half floats, as the game has them
};
using Triangle = std::array<uint32_t, 3>;
struct Piece {  // a section of a mesh of the game's
    std::vector<Corner> corners;
    std::vector<int> part;  // each corner's part of the tank; -1: a mesh without
    std::vector<Triangle> triangles;
};

// set, parts: the tank's, whose corners hang on its parts. set, bones (the skeleton's bone -> the file's): the arms', whose corners hang on up to four bones.
bool Corners(Game& game, const Bytes& chunk, const addr::Section& s, const addr::Layout& l, const Bytes* set, bool parts, const std::vector<int>* bones, Piece& out) {
    if (game.Stopped())
        return false;
    if (size_t(s.vertexAt) + size_t(s.vertices) * addr::kStride > chunk.size() || size_t(s.indexAt) + size_t(s.triangles) * 6 > chunk.size())
        return game.No("%s lies outside its mesh", s.material);
    out.corners.assign(s.vertices, {});
    out.part.assign(s.vertices, -1);
    out.triangles.resize(s.triangles);
    const auto three = [&](size_t at) { return P{Half(chunk, at), Half(chunk, at + 2), Half(chunk, at + 4)}; };
    for (uint32_t v = 0; v < s.vertices; ++v) {
        const size_t o = s.vertexAt + size_t(v) * addr::kStride;
        Corner& c = out.corners[v];
        P p = three(o + l.at), n = three(o + l.normal), t = three(o + l.tangent);
        if (bones) {
            for (int k = 0; k < 4; ++k) {
                c.weight[k] = chunk[o + l.weight + k];
                const uint32_t b = chunk[o + l.bone + k];
                if (!c.weight[k])
                    continue;
                const uint32_t bone = b < s.bones ? At<uint16_t>(*set, s.boneAt + b * 2) : ~0u;
                if (bone >= bones->size() || (*bones)[bone] < 0)
                    return game.No("a corner of %s hangs on a bone that isn't known", s.material);
                c.bone[k] = static_cast<uint8_t>((*bones)[bone]);
            }
        } else if (parts) {
            const uint32_t part = chunk[o + l.bone];
            if (part >= addr::kParts)
                return game.No("a corner of %s hangs on a part that isn't known", s.material);
            out.part[v] = static_cast<int>(part);
            double r[16];
            for (int i = 0; i < 16; ++i)
                r[i] = At<float>(*set, addr::kPartAt + part * 64 + i * 4);
            const P p0 = p, n0 = n, t0 = t;
            for (int i = 0; i < 3; ++i) {
                p[i] = p0[0] * r[i] + p0[1] * r[4 + i] + p0[2] * r[8 + i] + r[12 + i];
                n[i] = n0[0] * r[i] + n0[1] * r[4 + i] + n0[2] * r[8 + i];
                t[i] = t0[0] * r[i] + t0[1] * r[4 + i] + t0[2] * r[8 + i];
            }
        }
        // (The game's shaders take the tangent the other way round: the file's runs along the texture's u.)
        c.at = Turned(p), c.normal = Turned(Unit(n)), c.tangent = Backwards(Turned(Unit(t)));
        c.sign = Half(chunk, o + l.sign) > 0.0 ? 1.0 : -1.0;
        c.uv = {Half(chunk, o + l.uv), Half(chunk, o + l.uv + 2)};
        c.uv2 = l.uv2 >= 0 ? At<uint32_t>(chunk, o + l.uv2) : 0;
    }
    for (uint32_t i = 0; i < s.triangles; ++i)
        for (int k = 0; k < 3; ++k) {
            out.triangles[i][k] = At<uint16_t>(chunk, s.indexAt + size_t(i) * 6 + k * 2);
            if (out.triangles[i][k] >= s.vertices)
                return game.No("a triangle of %s has a corner that isn't there", s.material);
        }
    return true;
}

Corner Same(const Corner& c) { return c; }
constexpr double kMiddle = 0.798;  // the monitors' middle x: the left stick is the right one mirrored about it
Corner Mirrored(const Corner& c) {
    Corner m = c;
    m.at[0] = 2.0 * kMiddle - c.at[0], m.normal[0] = 0.0 - c.normal[0], m.tangent[0] = 0.0 - c.tangent[0], m.sign = 0.0 - c.sign;
    return m;
}
// A stick's corner: bone 0 leans with the stick, bone 1 stands (the boot's lower rings): the boot bends between them.
Corner Leaning(const Corner& c) {
    Corner m = c;
    m.bone = {static_cast<uint8_t>(c.at[1] > 1.605 ? 0 : 1), 0, 0, 0};
    return m;
}
Corner About(const Corner& c) {  // of a face to be seen from its other side
    Corner m = c;
    m.normal = Backwards(c.normal), m.sign = 0.0 - c.sign;
    return m;
}

// What of the sleeves hangs on the body's bone hangs on its own side's collar bone instead: so each arm moves, or is left out, by itself.
Corner Collared(const Corner& c, const std::vector<int>& place) {
    const uint8_t hips = static_cast<uint8_t>(place[addr::kHips]), to = static_cast<uint8_t>(place[addr::kCollar[c.at[0] < 0.0 ? 0 : 1]]);
    Corner m = c;
    for (int k = 0; k < 4; ++k) {
        if (!m.weight[k] || m.bone[k] != hips)
            continue;
        m.bone[k] = to;
        for (int j = 0; j < 4; ++j)
            if (j != k && m.weight[j] && m.bone[j] == to) {
                m.weight[j] = static_cast<uint8_t>(m.weight[j] + m.weight[k]);
                m.weight[k] = m.bone[k] = 0;
                break;
            }
    }
    return m;
}

struct Mesh {
    const char* name;
    std::vector<Corner> corners;
    std::vector<uint32_t> index;
    std::vector<cabinfile::Section> sections;

    // Triangles of a list of corners; only the corners they use, in the order they come. change: makes another corner of one; round: the triangles turned round
    // (a mirrored one's, one seen from the other side).
    template <class Change>
    void Add(int material, int part, const std::vector<Corner>& from, const std::vector<Triangle>& triangles, Change change, bool round = false) {
        uint32_t first = static_cast<uint32_t>(index.size());
        std::vector<uint32_t> placed(from.size(), ~0u);
        for (const Triangle& t : triangles)
            for (const int k : {0, round ? 2 : 1, round ? 1 : 2}) {
                uint32_t& at = placed[t[k]];
                if (at == ~0u) {
                    at = static_cast<uint32_t>(corners.size());
                    corners.push_back(change(from[t[k]]));
                }
                index.push_back(at);
            }
        if (!sections.empty() && sections.back().material == material && sections.back().part == part) {
            first = sections.back().firstIndex;
            sections.pop_back();
        }
        if (index.size() > first)
            sections.push_back({material, first, static_cast<uint32_t>(index.size()) - first, part, {}});
    }
};

template <size_t N>
std::vector<Triangle> Taken(const std::vector<Triangle>& from, const addr::Run (&runs)[N], size_t first = 0, size_t count = N) {
    std::vector<Triangle> out;
    for (size_t i = first; i < first + count && i < N; ++i)
        for (uint32_t k = runs[i].first; k < uint32_t(runs[i].first) + runs[i].count && k < from.size(); ++k)
            out.push_back(from[k]);
    return out;
}

// ------------------------------------------------------------------------------------------------- the mod's own pieces: faces seen from the side they look to
uint16_t AsHalf(double x) {  // the nearest half float (of two as near the even one); 0 and what is between 0.0001 and 1000, no more is asked here
    if (x == 0.0)
        return 0;
    int e = 0;
    const double m = std::frexp(std::fabs(x), &e) * 2048.0;
    int k = static_cast<int>(m);
    const double rest = m - k;
    if (rest > 0.5 || (rest == 0.5 && (k & 1)))
        ++k;
    return static_cast<uint16_t>((x < 0.0 ? 0x8000 : 0) + ((e + 14) << 10) + k - 1024);
}

struct Paint {  // its places in the textures: `uv` at the point `mid`, `per` of them a metre from there; uv2 and per2 the second place
    P mid;
    double uv[2], per, uv2[2], per2;
};
struct Own {
    const Paint& paint;
    std::vector<Corner> corners;
    std::vector<Triangle> triangles;

    void Face(const P* points, int count, const P& normal) {
        const P n = Unit(normal);
        P e, f;
        for (int k = 0; k < 3; ++k)
            e[k] = points[1][k] - points[0][k], f[k] = points[2][k] - points[0][k];
        const P g = Cross(e, f);
        const bool turn = g[0] * n[0] + g[1] * n[1] + g[2] * n[2] < 0.0;
        // u along x (along z on the faces to the side), v along z on what lies flat, else downwards
        const bool flat = std::fabs(n[1]) > 0.7, side = !flat && std::fabs(n[0]) > 0.7;
        const int k = side ? 2 : 0;
        const double d = n[k];
        P t;
        for (int i = 0; i < 3; ++i)
            t[i] = (i == k ? 1.0 : 0.0) - n[i] * d;
        t = Unit(t);
        const double sign = flat ? (n[1] > 0.0 ? 1.0 : -1.0) : side ? (n[0] > 0.0 ? -1.0 : 1.0) : (n[2] > 0.0 ? 1.0 : -1.0);
        const uint32_t first = static_cast<uint32_t>(corners.size());
        for (int i = 0; i < count; ++i) {
            const P& p = points[turn ? count - 1 - i : i];
            Put(p, n, t, sign, p[k] - paint.mid[k], flat ? p[2] - paint.mid[2] : paint.mid[1] - p[1]);
        }
        for (uint32_t i = 1; i + 1 < static_cast<uint32_t>(count); ++i)
            triangles.push_back({first, first + i, first + i + 1});
    }
    void Put(const P& at, const P& normal, const P& tangent, double sign, double along, double down) {
        Corner c;
        c.at = at, c.normal = normal, c.tangent = tangent, c.sign = sign;
        c.uv = {paint.uv[0] + along * paint.per, paint.uv[1] + down * paint.per};
        c.uv2 = AsHalf(paint.uv2[0] + along * paint.per2) | uint32_t(AsHalf(paint.uv2[1] + down * paint.per2)) << 16;
        corners.push_back(c);
    }
    // An upright round bar: sixteen sides that look like one round, the ends' edges cut off; the textures' u runs round it from behind.
    void Rod(double x, double z, double half, double low, double high, double cut) {
        const auto cosine = [](int k) {  // of k times 22.5 degrees: numbers, the same on every PC
            constexpr double kCosines[] = {1.0, 0.9238795325112867, 0.7071067811865476, 0.3826834323650898, 0.0};
            k = std::min(k % 16, 16 - k % 16);
            return k <= 4 ? kCosines[k] : 0.0 - kCosines[8 - k];
        };
        const auto band = [&](double y0, double r0, double up0, double y1, double r1, double up1) {  // from one ring to the one above it
            const uint32_t first = static_cast<uint32_t>(corners.size());
            for (int ring = 0; ring < 2; ++ring) {
                const double y = ring ? y1 : y0, r = ring ? r1 : r0, up = ring ? up1 : up0;
                for (int i = 0; i < 17; ++i) {
                    const double a = cosine(i + 8), b = cosine(i + 4);
                    const P at{x + b * r, y, z + a * r}, out = up != 0.0 ? P{0.0, up, 0.0} : P{b, 0.0, a}, round{a, 0.0, 0.0 - b};
                    Put(at, out, round, 1.0, x - paint.mid[0] + (i - 8) * (half * 0.39269908169872414), paint.mid[1] - y);
                }
            }
            for (uint32_t i = first; i < first + 16; ++i)
                triangles.push_back({i, i + 1, i + 18}), triangles.push_back({i, i + 18, i + 17});
        };
        band(low + cut, half, 0.0, high - cut, half, 0.0);
        band(low, half - cut, -1.0, low + cut, half, 0.0);
        band(high - cut, half, 0.0, high, half - cut, 1.0);
        for (const double up : {-1.0, 1.0}) {
            P cap[16];
            for (int i = 0; i < 16; ++i)
                cap[i] = {x + cosine(i + 4) * (half - cut), up < 0.0 ? low : high, z + cosine(i + 8) * (half - cut)};
            Face(cap, 16, P{0.0, up, 0.0});
        }
    }
    // A box with its edges cut off.
    void Box(const P& least, const P& most, double cut) {
        P mid, half;
        for (int k = 0; k < 3; ++k)
            mid[k] = (least[k] + most[k]) * 0.5, half[k] = (most[k] - least[k]) * 0.5;
        const auto point = [&](const P& sign, int on) {  // the corner's point on the face of the axis `on`
            P p;
            for (int k = 0; k < 3; ++k)
                p[k] = mid[k] + sign[k] * (k == on ? half[k] : half[k] - cut);
            return p;
        };
        for (int a = 0; a < 3; ++a) {
            const int b = (a + 1) % 3, c = (a + 2) % 3;
            for (const double way : {-1.0, 1.0}) {
                P points[4];
                for (int i = 0; i < 4; ++i) {
                    P q;
                    q[a] = way, q[b] = i == 1 || i == 2 ? 1.0 : -1.0, q[c] = i >= 2 ? 1.0 : -1.0;
                    points[i] = point(q, a);
                }
                P n{};
                n[a] = way;
                Face(points, 4, n);
                for (const double w : {-1.0, 1.0}) {  // the edge between this face and the next axis'
                    P e0, e1;
                    e0[a] = way, e0[b] = w, e0[c] = -1.0;
                    e1[a] = way, e1[b] = w, e1[c] = 1.0;
                    P m{};
                    m[a] = way, m[b] = w;
                    const P edge[4] = {point(e0, a), point(e1, a), point(e1, b), point(e0, b)};
                    Face(edge, 4, m);
                }
            }
        }
        for (const double x : {-1.0, 1.0})
            for (const double y : {-1.0, 1.0})
                for (const double z : {-1.0, 1.0}) {
                    const P q{x, y, z}, corner[3] = {point(q, 0), point(q, 1), point(q, 2)};
                    Face(corner, 3, q);
                }
    }
    // A box seen from inside.
    void Room(const P& least, const P& most) {
        for (int a = 0; a < 3; ++a) {
            const int b = (a + 1) % 3, c = (a + 2) % 3;
            for (const double way : {-1.0, 1.0}) {
                P points[4];
                for (int i = 0; i < 4; ++i)
                    points[i][a] = way < 0.0 ? least[a] : most[a], points[i][b] = i == 1 || i == 2 ? most[b] : least[b], points[i][c] = i >= 2 ? most[c] : least[c];
                P n{};
                n[a] = 0.0 - way;
                Face(points, 4, n);
            }
        }
    }
};

constexpr Paint kSteel = {{0.0, 0.0, 0.0}, {0.0, 0.0}, 2.8, {0.0, 0.0}, 2.8};                   // its marks as fine as the panel's
constexpr Paint kPanel = {{0.639, 1.622, 0.063}, {0.421, 0.390}, 0.078, {0.725, 0.850}, 0.28};  // the panel's own paint, at a bare spot of it

// The shoulder's open end closed: a fan over its ring, looking out of it, black.
void Capped(const std::vector<Corner>& from, const uint16_t (&ring)[std::extent_v<std::remove_reference_t<decltype(addr::kRings[0])>>], std::vector<Corner>& corners,
            std::vector<Triangle>& triangles) {
    corners.clear(), triangles.clear();
    for (size_t i = std::size(ring); i-- > 0;)
        corners.push_back(from[ring[i]]);
    P a{};
    for (size_t k = 1; k + 1 < corners.size(); ++k) {
        P e, f;
        for (int i = 0; i < 3; ++i)
            e[i] = corners[k].at[i] - corners[0].at[i], f[i] = corners[k + 1].at[i] - corners[0].at[i];
        const P g = Cross(e, f);
        for (int i = 0; i < 3; ++i)
            a[i] = a[i] + g[i];
        triangles.push_back({0u, static_cast<uint32_t>(k), static_cast<uint32_t>(k + 1)});
    }
    const P n = Unit(a);
    const P t = Unit(std::fabs(n[0]) < 0.7 ? P{1.0 - n[0] * n[0], 0.0 - n[1] * n[0], 0.0 - n[2] * n[0]}
                                           : P{0.0 - n[0] * n[2], 0.0 - n[1] * n[2], 1.0 - n[2] * n[2]});
    for (Corner& c : corners)
        c.normal = n, c.tangent = t, c.sign = 1.0, c.uv = {0.75, 0.66}, c.uv2 = 0;  // (a patch of the sleeves' textures that is black all round)
}

// ------------------------------------------------------------------------------------------------- the file
int MaterialOf(const char* name) {
    for (int i = 0; i < static_cast<int>(std::size(addr::kMaterials)); ++i)
        if (std::strcmp(addr::kMaterials[i].name, name) == 0)
            return i;
    return -1;
}
template <size_t N>
void Text(char (&to)[N], const char* text) {  // (the rest of it is 0 already)
    std::memcpy(to, text, std::min(std::strlen(text), N - 1));
}
struct File {
    Bytes bytes;
    uint32_t Place() {  // where the next thing begins: all lies on 16 bytes
        bytes.resize((bytes.size() + 15) & ~size_t(15));
        return static_cast<uint32_t>(bytes.size());
    }
    template <class T>
    uint32_t Put(const std::vector<T>& things) {
        const uint32_t at = Place();
        const uint8_t* from = reinterpret_cast<const uint8_t*>(things.data());
        bytes.insert(bytes.end(), from, from + things.size() * sizeof(T));
        return at;
    }
    template <class T>
    void Fill(uint32_t at, const std::vector<T>& things) {
        std::memcpy(&bytes[at], things.data(), things.size() * sizeof(T));
    }
};

bool Tank(Game& game, const Bytes& chunk, const Bytes& set, Mesh& tank, Mesh& left, Mesh& right) {
    if (set.size() < addr::kPartAt + addr::kParts * 64)
        return game.No("the tank's parts aren't where they were");
    Piece now;
    const auto parts = [&](const std::vector<Triangle>& triangles) {
        std::vector<std::vector<Triangle>> by(addr::kParts);
        for (const Triangle& t : triangles)
            by[static_cast<size_t>(now.part[t[0]])].push_back(t);
        return by;
    };
    std::vector<Corner> carried;
    std::vector<Triangle> carrier;
    for (int s = 0; s < static_cast<int>(std::size(addr::kTank)); ++s) {
        if (!Corners(game, chunk, addr::kTank[s], addr::kTankLayout, &set, true, nullptr, now))
            return false;
        const int material = MaterialOf(addr::kTank[s].material);
        std::vector<Triangle> triangles = now.triangles;
        if (s == addr::kSteel) {
            const std::vector<Triangle> stick = Taken(now.triangles, addr::kStick);
            const auto sticks = [](uint32_t i) {
                return std::any_of(std::begin(addr::kStick), std::end(addr::kStick), [i](const addr::Run& r) { return i >= r.first && i < uint32_t(r.first) + r.count; });
            };
            left.Add(material, 11, now.corners, stick, [](const Corner& c) { return Leaning(Mirrored(c)); }, true);
            right.Add(material, 11, now.corners, stick, Leaning);
            carried = now.corners, carrier = Taken(now.triangles, addr::kCarrier);
            triangles.clear();
            for (uint32_t i = 0; i < now.triangles.size(); ++i)
                if (!sticks(i))
                    triangles.push_back(now.triangles[i]);
        }
        const auto by = parts(triangles);
        for (int p = 0; p < static_cast<int>(by.size()); ++p) {
            if (p == 12)  // the door of the ammunition's bunker looks out of the inside: turned round
                tank.Add(material, p, now.corners, by[p], About, true);
            else
                tank.Add(material, p, now.corners, by[p], Same);
        }
    }
    const int steel = MaterialOf("Interior_Main");
    tank.Add(steel, 11, carried, carrier, Mirrored, true);
    // The roof: the inside's own mesh leaves both hatches open (it was made for one camera); the outside's has their undersides and the vision blocks' frames.
    int section = -1;
    for (const addr::Roof& r : addr::kRoof) {
        if (section != r.section && !Corners(game, chunk, addr::kOutside[r.section], addr::kTankLayout, &set, true, nullptr, now))
            return false;
        section = r.section;
        tank.Add(MaterialOf(addr::kOutside[r.section].material), r.part, now.corners, Taken(now.triangles, addr::kRoofRuns, r.run, r.runs), Same);
    }
    // The left stick's pod is the right one's, mirrored: what holds the right one isn't there for it, so it hangs on a bracket under the monitors' panel.
    Own bracket{kPanel}, own{kSteel}, shell{kSteel};
    bracket.Box({0.609, 1.570, 0.042}, {0.669, 1.674, 0.084}, 0.004);
    tank.Add(steel, 11, bracket.corners, bracket.triangles, Same);
    // The toy's plate, and the two grab handles beside the upper monitor's glass (cabinplaces.h has both).
    own.Box({0.435, 2.092, 0.005}, {0.565, 2.102, 0.130}, 0.001);
    for (const double x : {0.650, 0.946})
        own.Rod(x, 0.153, 0.012, 2.031, 2.269, 0.004);
    for (const double x : {0.650, 0.946})
        for (const double y : {2.031, 2.255})
            own.Box({x - 0.006, y, 0.092}, {x + 0.006, y + 0.014, 0.153}, 0.004);
    tank.Add(MaterialOf("Plate"), 11, own.corners, own.triangles, Same);
    // Round everything, just outside it: what is seen through the slots the meshes leave.
    shell.Room({-1.12, 0.18, -1.37}, {1.35, 2.67, 1.48});
    tank.Add(MaterialOf("Shell"), 11, shell.corners, shell.triangles, Same);
    return true;
}

// The toy: its foot's middle at the origin, its nose to -z.
bool Toy(Game& game, const Bytes& chunk, Mesh& toy) {
    Piece now;
    P foot{};
    for (const addr::Section& s : addr::kToy) {
        if (!Corners(game, chunk, s, addr::kToyLayout, nullptr, false, nullptr, now))
            return false;
        if (&s == &addr::kToy[0]) {
            double low = 1e9, least[3] = {1e9, 1e9, 1e9}, most[3] = {-1e9, -1e9, -1e9};
            for (const Corner& c : now.corners)
                low = std::min(low, c.at[1]);
            for (const Corner& c : now.corners)
                if (c.at[1] < low + 0.004)
                    for (int k = 0; k < 3; ++k)
                        least[k] = std::min(least[k], c.at[k]), most[k] = std::max(most[k], c.at[k]);
            foot = {(least[0] + most[0]) * 0.5, low, (least[2] + most[2]) * 0.5};
        }
        toy.Add(MaterialOf(s.material), -1, now.corners, now.triangles, [&foot](const Corner& c) {
            Corner m = c;
            m.at = {c.at[0] - foot[0], c.at[1] - foot[1], c.at[2] - foot[2]};
            return m;
        });
    }
    return true;
}

// A bone's rest (three axes and the place, each a row of four in the game's file) in cabin space, and its inverse.
void Rest(const Bytes& skeleton, size_t at, cabinfile::Bone& bone) {
    double m[3][4], v[3][4];
    for (int c = 0; c < 4; ++c) {
        const P a = Turned({At<float>(skeleton, at + c * 16), At<float>(skeleton, at + c * 16 + 4), At<float>(skeleton, at + c * 16 + 8)});
        for (int row = 0; row < 3; ++row)
            m[row][c] = a[row];
    }
    const double *a = m[0], *b = m[1], *c = m[2];
    const double det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
    v[0][0] = (b[1] * c[2] - b[2] * c[1]) / det, v[0][1] = (a[2] * c[1] - a[1] * c[2]) / det, v[0][2] = (a[1] * b[2] - a[2] * b[1]) / det;
    v[1][0] = (b[2] * c[0] - b[0] * c[2]) / det, v[1][1] = (a[0] * c[2] - a[2] * c[0]) / det, v[1][2] = (a[2] * b[0] - a[0] * b[2]) / det;
    v[2][0] = (b[0] * c[1] - b[1] * c[0]) / det, v[2][1] = (a[1] * c[0] - a[0] * c[1]) / det, v[2][2] = (a[0] * b[1] - a[1] * b[0]) / det;
    for (auto& row : v)
        row[3] = 0.0 - (row[0] * m[0][3] + row[1] * m[1][3] + row[2] * m[2][3]);
    for (int i = 0; i < 12; ++i)
        bone.rest[i] = static_cast<float>(m[i / 4][i % 4]), bone.inverse[i] = static_cast<float>(v[i / 4][i % 4]);
}

bool Arms(Game& game, const Bytes& chunk, const Bytes& set, const Bytes& skeleton, Mesh& arms, std::vector<cabinfile::Bone>& bones) {
    constexpr uint32_t n = addr::kSkeletonBones;
    if (skeleton.size() < size_t(addr::kRestAt) + n * 64 || skeleton.size() < size_t(addr::kNameAt) + n * 4 || skeleton.size() < size_t(addr::kParentAt) + n * 4)
        return game.No("the arms' skeleton isn't as it was");
    std::vector<int> place(n, -1);  // the skeleton's bone -> the file's
    for (int i = 0; i < static_cast<int>(std::size(addr::kBones)); ++i)
        place[addr::kBones[i]] = i;
    for (const uint16_t b : addr::kBones) {
        cabinfile::Bone bone{};
        const size_t name = size_t(addr::kTextAt) + At<uint32_t>(skeleton, addr::kNameAt + b * 4);
        for (size_t i = 0; i + 1 < sizeof(bone.name) && name + i < skeleton.size() && skeleton[name + i]; ++i)
            bone.name[i] = static_cast<char>(skeleton[name + i]);
        const int32_t parent = At<int32_t>(skeleton, addr::kParentAt + b * 4);
        bone.parent = parent >= 0 && parent < static_cast<int32_t>(n) ? place[static_cast<size_t>(parent)] : -1;
        bone.spare[0] = b + 1u;
        Rest(skeleton, addr::kRestAt + size_t(b) * 64, bone);
        bones.push_back(bone);
    }
    Piece now;
    for (const addr::Section& s : addr::kArms) {
        if (size_t(s.boneAt) + s.bones * 2 > set.size())
            return game.No("the arms' lists of bones aren't where they were");
        if (!Corners(game, chunk, s, addr::kArmsLayout, &set, false, &place, now))
            return false;
        const int material = MaterialOf(s.material);
        if (&s != &addr::kArms[std::size(addr::kArms) - 1]) {
            arms.Add(material, -1, now.corners, now.triangles, Same);
            continue;
        }
        // The sleeves end at the shoulders: no chest, no belly, no pouches.
        const auto own = [&place](const Corner& c) { return Collared(c, place); };
        arms.Add(material, -1, now.corners, Taken(now.triangles, addr::kSleeves), own);
        for (const auto& ring : addr::kRings) {
            std::vector<Corner> corners;
            std::vector<Triangle> triangles;
            Capped(now.corners, ring, corners, triangles);
            arms.Add(material, -1, corners, triangles, own);
        }
    }
    return true;
}

cabinfile::Vertex Packed(const Corner& c) {
    cabinfile::Vertex v{};
    for (int k = 0; k < 3; ++k)
        v.at[k] = static_cast<float>(c.at[k]), v.normal[k] = static_cast<float>(c.normal[k]), v.tangent[k] = static_cast<float>(c.tangent[k]);
    v.tangent[3] = static_cast<float>(c.sign);
    v.uv[0] = static_cast<float>(c.uv[0]), v.uv[1] = static_cast<float>(c.uv[1]);
    std::copy(c.bone.begin(), c.bone.end(), v.bone);
    std::copy(c.weight.begin(), c.weight.end(), v.weight);
    v.open = 1.0f;
    v.uv2[0] = static_cast<uint16_t>(c.uv2), v.uv2[1] = static_cast<uint16_t>(c.uv2 >> 16);
    return v;
}

bool Made(Game& game, File& file) {
    if (!game.Find())
        return false;
    Mesh meshes[] = {{"tank"}, {"stickL"}, {"stickR"}, {"toy"}, {"arms"}};
    std::vector<cabinfile::Bone> bones;
    {
        Bytes set, chunk, skeleton;
        if (!game.Read(addr::kPieces[addr::kTankSet], set) || !game.Read(addr::kPieces[addr::kTankChunk], chunk) ||
            !Tank(game, chunk, set, meshes[0], meshes[1], meshes[2]))
            return false;
        chunk.clear();
        if (!game.Read(addr::kPieces[addr::kToyChunk], chunk) || !Toy(game, chunk, meshes[3]))
            return false;
        chunk.clear(), set.clear();
        if (!game.Read(addr::kPieces[addr::kArmsSet], set) || !game.Read(addr::kPieces[addr::kArmsChunk], chunk) ||
            !game.Read(addr::kPieces[addr::kSkeleton], skeleton) || !Arms(game, chunk, set, skeleton, meshes[4], bones))
            return false;
    }
    // The tables first (the meshes' and the textures' filled in at the end), then what they name.
    file.bytes.reserve(addr::kBytes);
    file.bytes.resize(kHead);
    std::vector<cabinfile::Mesh> meshRows(std::size(meshes));
    std::vector<cabinfile::Texture> textureRows(std::size(addr::kTextures));
    std::vector<cabinfile::Material> materials;
    for (const addr::Material& m : addr::kMaterials) {
        cabinfile::Material to{};
        Text(to.name, m.name), Text(to.channels, m.channels);
        to.colour = m.colour, to.normal = m.normal, to.gloss = m.gloss, to.light = m.light;
        for (int k = 0; k < 4; ++k)
            to.tint[k] = static_cast<float>(m.tint[k]);
        materials.push_back(to);
    }
    cabinfile::Head head{};
    std::memcpy(head.magic, cabinfile::kMagic, sizeof(head.magic));
    head.version = cabinfile::kVersion;
    head.meshes = static_cast<uint32_t>(meshRows.size()), head.meshAt = file.Put(meshRows);
    head.materials = static_cast<uint32_t>(materials.size()), head.materialAt = file.Put(materials);
    head.textures = static_cast<uint32_t>(textureRows.size()), head.textureAt = file.Put(textureRows);
    head.bones = static_cast<uint32_t>(bones.size()), head.boneAt = file.Put(bones);
    for (size_t i = 0; i < std::size(meshes); ++i) {
        Mesh& m = meshes[i];
        cabinfile::Mesh& row = meshRows[i];
        Text(row.name, m.name);
        row.vertexCount = static_cast<uint32_t>(m.corners.size()), row.indexCount = static_cast<uint32_t>(m.index.size());
        row.sectionCount = static_cast<uint32_t>(m.sections.size());
        std::vector<cabinfile::Vertex> vertices;
        vertices.reserve(m.corners.size());
        P least = m.corners.front().at, most = least;
        for (const Corner& c : m.corners) {
            vertices.push_back(Packed(c));
            for (int k = 0; k < 3; ++k)
                least[k] = std::min(least[k], c.at[k]), most[k] = std::max(most[k], c.at[k]);
        }
        row.vertices = file.Put(vertices), row.indices = file.Put(m.index), row.sections = file.Put(m.sections);
        for (int k = 0; k < 3; ++k)
            row.least[k] = static_cast<float>(least[k]), row.most[k] = static_cast<float>(most[k]);
        m = Mesh{m.name};
    }
    for (size_t i = 0; i < std::size(addr::kTextures); ++i) {
        const addr::Texture& t = addr::kTextures[i];
        cabinfile::Texture& row = textureRows[i];
        const char* slash = std::strrchr(t.piece.name, '/');
        Text(row.name, slash ? slash + 1 : t.piece.name);
        row.format = t.format, row.width = t.width, row.height = t.height, row.mips = t.mips, row.srgb = t.srgb;
        row.bytes = t.piece.bytes, row.at = file.Place();
        if (!game.Read(t.piece, file.bytes))
            return false;
    }
    head.bytes = file.Place();
    file.Fill(head.meshAt, meshRows);
    file.Fill(head.textureAt, textureRows);
    const Key made = gamefiles::Sha1(file.bytes.data() + kHead, file.bytes.size() - kHead);
    std::memcpy(head.made, made.b, sizeof(head.made));
    std::memcpy(file.bytes.data(), &head, sizeof(head));
    return !game.Stopped();
}

// ------------------------------------------------------------------------------------------------- kept for the next start
// Whether these are the very bytes this version of the mod makes.
bool Ours(const Bytes& bytes) {
    Key known;
    if (bytes.size() != addr::kBytes || !gamefiles::KeyFrom(addr::kMade, known))
        return false;
    const Key made = gamefiles::Sha1(bytes.data() + kHead, bytes.size() - kHead);
    return made == known && std::memcmp(reinterpret_cast<const cabinfile::Head*>(bytes.data())->made, made.b, sizeof(made.b)) == 0 &&
           cabinfile::Good(bytes.data(), static_cast<uint32_t>(bytes.size()));
}
// 1: read whole; 0: none there; -1: there, but damaged or another version's.
int Kept(const std::wstring& path, Bytes& bytes) {
    gamefiles::File file;
    if (file.Open(path))
        return 0;
    if (file.Size() == addr::kBytes) {
        bytes.resize(addr::kBytes);
        if (file.Read(0, bytes.data(), bytes.size(), {}) == bytes.size() && Ours(bytes))
            return 1;
    }
    bytes = {};
    return -1;
}
// Written beside its place and then moved there: nobody ever reads half a one. 0, or Windows' error.
DWORD Keep(const Setup& setup, const std::wstring& folder, const std::wstring& path, const Bytes& bytes) {
    CreateDirectoryW(setup.keep.c_str(), nullptr);
    CreateDirectoryW(folder.c_str(), nullptr);
    const std::wstring part = path + L".new";
    const HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError();
    DWORD error = 0;
    for (size_t at = 0; at < bytes.size() && !error;) {
        const DWORD want = static_cast<DWORD>(std::min<size_t>(bytes.size() - at, 1u << 20));
        DWORD n = 0;
        if (setup.stop && setup.stop())
            error = ERROR_CANCELLED;
        else if (!WriteFile(h, bytes.data() + at, want, &n, nullptr) || n != want)
            error = GetLastError() ? GetLastError() : ERROR_WRITE_FAULT;
        at += n;
    }
    CloseHandle(h);
    if (!error && !MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        error = GetLastError();
    if (error)
        DeleteFileW(part.c_str());
    return error;
}

std::vector<uint8_t> Whole(const Setup& setup) {
    const ULONGLONG began = GetTickCount64();
    const auto seconds = [began] { return static_cast<double>(GetTickCount64() - began) / 1000.0; };
    const std::wstring folder = setup.keep + L"\\cabin", path = folder + L"\\cabin.bin";
    File file;
    const int kept = Kept(path, file.bytes);
    if (kept > 0) {
        Say(setup, "The tank's inside: read from cabin\\cabin.bin, %.1f MB in %.1f s", static_cast<double>(file.bytes.size()) / 1e6, seconds());
        return std::move(file.bytes);
    }
    Game game(setup);
    if (!Made(game, file)) {
        if (!game.WasStopped())
            Say(setup, "The tank's inside can't be made from the game's own files: %s. The tanks are as without it", game.Why());
        return {};
    }
    if (!cabinfile::Good(file.bytes.data(), static_cast<uint32_t>(file.bytes.size()))) {
        Say(setup, "The tank's inside came out wrong and isn't used. The tanks are as without it");
        return {};
    }
    const bool ours = Ours(file.bytes);
    const double took = seconds();
    const DWORD error = Keep(setup, folder, path, file.bytes);
    char keeping[96] = "kept as cabin\\cabin.bin";
    if (error)
        std::snprintf(keeping, sizeof(keeping), "not kept for the next start (Windows' error %lu)", error);
    Say(setup, "The tank's inside: made from the game's own files%s, %.1f MB in %.1f s, %s%s", kept < 0 ? " (the kept one was damaged or another version's)" : "",
        static_cast<double>(file.bytes.size()) / 1e6, took, keeping, ours ? "" : "; not the bytes this version knows");
    return std::move(file.bytes);
}

}  // namespace

std::vector<uint8_t> Get(const Setup& setup) {
    try {
        return Whole(setup);
    } catch (const std::exception& e) {  // (no memory left for it, in a 32-bit game late in a level)
        Say(setup, "The tank's inside can't be made: %.200s. The tanks are as without it", e.what());
    } catch (...) {
        Say(setup, "The tank's inside can't be made. The tanks are as without it");
    }
    return {};
}

}  // namespace cabinmake
