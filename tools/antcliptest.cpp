// tools/antclip.cpp without the game: the guns' own animations read out of a package made here (each way of packing a clip, the clips that add to the
// hold, broken files), posed as bones and written as recordings; then, where the game's packages are at hand (build\ant\<gun>.ant.bin, made by
// "gamesounds --ant <gun> --out build\ant"; each skipped, and named, without), the guns' known numbers (docs/research/ant-clips.md, read by the other
// reader, tools/ant).
//   antcliptest [<folder of the packages>]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "antclip.h"
#include "antrig.h"

namespace {

int g_failed = 0, g_passed = 0;
void Check(bool ok, const std::string& what) {
    (ok ? g_passed : g_failed)++;
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
}
std::string Say(const char* form, double a, double b = 0, double c = 0) {
    char t[256];
    std::snprintf(t, sizeof(t), form, a, b, c);
    return t;
}

// ---------------------------------------------------------------- a package, made as the game's are

using Bytes = std::vector<uint8_t>;
void Put32(Bytes& b, size_t at, uint32_t v) {
    if (b.size() < at + 4)
        b.resize(at + 4);
    std::memcpy(&b[at], &v, 4);
}
struct F { const char* name; uint32_t size; bool array; };
struct C { const char* name; uint32_t hash; std::vector<F> fields; };  // each field 16 bytes on from the one before
const std::vector<C> kClasses = {
    {"AnimationAsset", 1, {{"ChannelToDofAsset", 16, false}, {"EndFrame", 2, false}, {"Additive", 1, false}}},
    {"FrameAnimationAsset", 2, {{"__name", 16, false}, {"__base", 8, false}, {"Data", 16, true}, {"Vec3Count", 4, false}, {"QuatCount", 4, false}}},
    {"RawAnimationAsset", 3, {{"__name", 16, false}, {"__base", 8, false}, {"KeyTimes", 16, true}, {"Data", 16, true}, {"Vec3Count", 4, false}, {"QuatCount", 4, false}}},
    {"CurveAnimationAsset", 4, {{"__name", 16, false}, {"__base", 8, false}, {"NumRotations", 2, false}, {"NumVectors", 2, false}, {"Values", 16, true}, {"Keys", 16, true},
                                {"Consts", 16, true}, {"ConstOffsets", 16, true}, {"ChannelOffsets", 16, true}}},
    {"DctAnimationAsset", 5, {{"__name", 16, false}, {"__base", 8, false}, {"NumKeys", 2, false}, {"NumQuats", 2, false}, {"NumVec3", 2, false}, {"QuantizeMultBlock", 2, false},
                              {"QuantizeMultSubblock", 1, false}, {"CatchAllBitCount", 1, false}, {"KeyTimes", 16, true}, {"DofTableDescBytes", 16, true}, {"DeltaBaseX", 16, true},
                              {"DeltaBaseY", 16, true}, {"DeltaBaseZ", 16, true}, {"DeltaBaseW", 16, true}, {"BitsPerSubblock", 16, true}, {"Data", 16, true}}},
    {"VbrAnimationAsset", 6, {{"__name", 16, false}, {"__base", 8, false}}},
};
constexpr int kTurns = 96, kPlaces = 39, kWide = kTurns + kPlaces;

struct Maker {
    Bytes d;
    Maker() {
        d.assign(16, 0);
        std::memcpy(d.data(), "GD.STRMl", 8);
        Bytes r(16);
        std::memcpy(r.data(), "GD.REFLl", 8);
        Put32(r, 16, uint32_t(kClasses.size()));
        r.resize(16 + 8 + 8 * kClasses.size());
        for (size_t i = 0; i < kClasses.size(); ++i) {
            const C& c = kClasses[i];
            const size_t at = r.size();
            Put32(r, 16 + 8 + 8 * i, uint32_t(at - 16));
            std::string names(1, '\0');
            names += c.name, names += '\0';
            const uint32_t text = uint32_t(32 + 32 * c.fields.size());
            r.resize(at + text);
            for (size_t k = 0; k < c.fields.size(); ++k) {
                const size_t f = at + 32 + 32 * k;
                Put32(r, f + 4, c.fields[k].size), Put32(r, f + 8, uint32_t(16 * k)), Put32(r, f + 12, uint32_t(names.size())), Put32(r, f + 16, c.fields[k].array ? 1u << 16 : 1);
                names += c.fields[k].name, names += '\0';
            }
            Put32(r, at, 1), Put32(r, at + 16, text), Put32(r, at + 20, uint32_t(names.size())), Put32(r, at + 28, c.hash);
            r.insert(r.end(), names.begin(), names.end());
            r.resize((r.size() + 15) / 16 * 16);
        }
        Put32(r, 8, uint32_t(r.size()));
        d.insert(d.end(), r.begin(), r.end());
    }
    struct Object {
        const C* c;
        Bytes b;  // from the object's own start (its places count from there)
        size_t At(const char* f, const C* of = nullptr) const {
            const C* k = of ? of : c;
            for (size_t i = 0; i < k->fields.size(); ++i)
                if (!std::strcmp(k->fields[i].name, f))
                    return 16 * i;
            return 0;
        }
        void Number(const char* f, uint32_t v) { Put32(b, 0x20 + At(f), v); }
        template <class T> void List(const char* f, const std::vector<T>& l) {
            const size_t at = b.size();
            b.resize((at + l.size() * sizeof(T) + 19) / 16 * 16);
            if (!l.empty())
                std::memcpy(&b[at], l.data(), l.size() * sizeof(T));
            Put32(b, 0x20 + At(f), uint32_t(l.size())), Put32(b, 0x20 + At(f) + 8, uint32_t(at));
        }
    };
    static Object New(const char* kind, const std::string& name, bool added, uint8_t channels = 0x37) {
        Object o{nullptr, {}};
        for (const C& c : kClasses)
            if (!std::strcmp(c.name, kind))
                o.c = &c;
        o.b.resize(0x20 + 16 * o.c->fields.size());
        Put32(o.b, 0x10, o.c->hash);
        std::vector<char> text(name.begin(), name.end());
        text.push_back('\0');
        o.List("__name", text);
        const size_t base = o.b.size();
        const C* a = &kClasses[0];
        o.b.resize(base + 0x20 + 16 * a->fields.size());
        Put32(o.b, base + 0x10, a->hash);
        const uint8_t id[4] = {0x00, 0x08, 0x0b, channels};
        std::memcpy(&o.b[base + 0x20 + o.At("ChannelToDofAsset", a)], id, 4);
        o.b[base + 0x20 + o.At("Additive", a)] = added ? 255 : 0;
        Put32(o.b, 0x20 + o.At("__base"), uint32_t(base));
        return o;
    }
    void Add(const Object& o) {
        const size_t at = d.size();
        d.resize(at + 16);
        std::memcpy(&d[at], "GD.DATAl", 8);
        d.insert(d.end(), o.b.begin(), o.b.end());
        d.resize((d.size() + 15) / 16 * 16);
        Put32(d, at + 8, uint32_t(d.size() - at));
    }
};

using Key = std::vector<float>;  // 4 a channel
constexpr int kMagTurn = 11, kMagPlace = kTurns + 8, kSlidePlace = kTurns + 5, kLeftWristPlace = kTurns + 1;
Key Hold() {
    Key k(kWide * 4, 0.0f);
    for (int i = 0; i < kTurns; ++i)
        k[i * 4 + 3] = 1.0f;
    k[kMagPlace * 4 + 1] = 0.1f, k[kMagPlace * 4 + 2] = 0.2f, k[kSlidePlace * 4 + 2] = 0.3f;
    return k;
}
Key Turned(float degrees) {  // the magazine turned about its x
    Key k = Hold();
    k[kMagTurn * 4] = std::sin(degrees / 114.59156f), k[kMagTurn * 4 + 3] = std::cos(degrees / 114.59156f);
    return k;
}
Maker::Object Frame(const std::string& name, const Key& k) {
    auto o = Maker::New("FrameAnimationAsset", name, false);
    o.Number("QuatCount", kTurns), o.Number("Vec3Count", kPlaces), o.List("Data", k);
    return o;
}

struct BitsOut {
    Bytes b;
    int n = 0;
    void Put(int v, int width) {
        for (int i = width - 1; i >= 0; --i, ++n) {
            if (n % 8 == 0)
                b.push_back(0);
            b.back() |= uint8_t((v >> i & 1) << (7 - n % 8));
        }
    }
};
// The keys packed as the game packs them: each block's cosine transform, every coefficient at the catch-all's width.
Maker::Object Dct(const std::string& name, const std::vector<Key>& keys, const std::vector<uint16_t>& times, int width = 18) {
    auto o = Maker::New("DctAnimationAsset", name, false);
    std::vector<int16_t> base[4];
    std::vector<uint8_t> table;
    std::vector<uint16_t> widths;
    BitsOut out;
    std::vector<bool> moves;
    for (int c = 0; c < kWide; ++c) {
        bool m = false;
        for (const Key& k : keys)
            m = m || std::memcmp(&k[c * 4], &keys[0][c * 4], 16);
        moves.push_back(m);
        table.push_back(uint8_t((m ? 8 : 0) << 4 | 3));
        for (int j = 0; m && j < 8; ++j)
            widths.push_back(0xFFFF);
    }
    const size_t blocks = (keys.size() + 7) / 8;
    for (size_t b = 0; b < blocks; ++b)
        for (int c = 0; c < kWide; ++c) {
            int co[8][4];
            for (int a = 0; a < 4; ++a)
                for (int j = 0; j < 8; ++j) {
                    double s = 0.0;
                    for (int k = 0; k < 8; ++k)
                        s += double(keys[std::min(keys.size() - 1, b * 8 + k)][c * 4 + a]) * 16384.0 * std::cos(3.14159265358979 * (2 * k + 1) * j / 16);
                    co[j][a] = int(std::lround(s / 8.0));
                }
            if (!b)
                for (int a = 0; a < 4; ++a)
                    base[a].push_back(int16_t(moves[c] ? co[0][a] : std::lround(keys[0][c * 4 + a] * 16384.0f)));
            for (int j = 0; moves[c] && j < 8; ++j)
                for (int a = 0; a < 4 && (b || j); ++a)
                    out.Put(co[j][a] - (j ? 0 : base[a][c]), width);
        }
    o.Number("NumKeys", uint32_t(keys.size())), o.Number("NumQuats", kTurns), o.Number("NumVec3", kPlaces), o.Number("QuantizeMultBlock", 4096), o.Number("CatchAllBitCount", width);
    o.List("KeyTimes", times), o.List("DofTableDescBytes", table), o.List("BitsPerSubblock", widths), o.List("Data", out.b);
    o.List("DeltaBaseX", base[0]), o.List("DeltaBaseY", base[1]), o.List("DeltaBaseZ", base[2]), o.List("DeltaBaseW", base[3]);
    return o;
}

float Y(const antclip::Mat& m) { return m.m[7]; }
constexpr int kMag = antclip::Weapon(7), kSlide = antclip::Weapon(4);

void Made() {
    std::vector<Key> keys;  // the magazine falling and turning, its last key far on
    std::vector<uint16_t> times;
    for (int i = 0; i < 11; ++i) {
        Key k = Turned(4.0f * i);
        k[kMagPlace * 4 + 1] = 0.1f - 0.004f * i * i;
        keys.push_back(k);
        times.push_back(uint16_t(i < 10 ? i : 16));
    }
    Maker m;
    m.Add(Frame("IdlePose Anim", Hold()));
    m.Add(Dct("ReloadClipFull Anim", keys, times));
    {
        auto o = Maker::New("RawAnimationAsset", "BoltAction Anim", true);  // adds: the slide 8 cm back, the magazine 10 degrees
        std::vector<float> data(kWide * 8, 0.0f);
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < kTurns; ++i)
                data[(k * kWide + i) * 4 + 3] = 1.0f;
        data[(kWide + kSlidePlace) * 4 + 2] = -0.08f;
        data[(kWide + kMagTurn) * 4] = std::sin(10.0f / 114.59156f), data[(kWide + kMagTurn) * 4 + 3] = std::cos(10.0f / 114.59156f);
        o.Number("QuatCount", kTurns), o.Number("Vec3Count", kPlaces), o.List("KeyTimes", std::vector<uint16_t>{0, 3}), o.List("Data", data);
        m.Add(o);
    }
    {
        auto o = Maker::New("CurveAnimationAsset", "Fire Anim", false);  // the magazine's three angles moving, every place but the slide's still
        std::vector<uint16_t> moving, still;
        std::vector<float> consts, values;
        const Key h = Hold();
        for (int c = 0; c < kWide; ++c)
            for (int a = 0; a < 3; ++a) {
                if (c == kMagTurn)
                    moving.push_back(uint16_t(c * 4 + a));
                else
                    still.push_back(uint16_t(c * 4 + a)), consts.push_back(c < kTurns ? 0.0f : h[c * 4 + a]);
            }
        for (float s : {0.0f, 1.0f})
            values.insert(values.end(), {0.3f * s, 0.2f * s, 0.5f * s});
        o.Number("NumRotations", kTurns), o.Number("NumVectors", kPlaces), o.List("Keys", std::vector<uint16_t>{0, 1});
        o.List("Values", values), o.List("Consts", consts), o.List("ConstOffsets", still), o.List("ChannelOffsets", moving);
        m.Add(o);
    }
    m.Add(Maker::New("VbrAnimationAsset", "zoomFire Anim", false));
    m.Add(Dct("ReloadClipEmpty Anim", keys, times));
    m.Add(Dct("ReloadClipEmpty Anim[1]", std::vector<Key>(keys.begin(), keys.begin() + 3), {0, 1, 2}));

    antclip::Package p;
    const std::string no = p.Open(m.d);
    Check(no.empty() && p.Items().size() == 7 && p.Count("ReloadClipEmpty") == 2 && p.Count("reloadclipempty anim") == 2 && p.Count("Reload") == 0,
          "A1 a package's clips are found by name, capitals, \" Anim\" and \"[1]\" aside; two of one name are two" + (no.empty() ? "" : " (" + no + ")"));

    antclip::Clip hold, c;
    Check(p.Read("IdlePose", 0, hold).empty() && hold.Known() && hold.turns == kTurns && hold.places == kPlaces && hold.keys.size() == 1, "A2 a hold: one pose of plain floats");
    const antclip::Pose rest = hold.At(0.0);
    Check(std::fabs(Y(rest[kMag]) - 0.1f) < 1e-6f && std::fabs(rest[kSlide].m[11] - 0.3f) < 1e-6f && antclip::Distance(rest[antclip::kFrame], rest[antclip::Weapon(1)]) == 0.0f &&
              antclip::Degrees(rest[antclip::kFrame], antclip::Mul(rest[antclip::kFrame], antclip::Inverse(rest[antclip::kFrame]))) < 0.001f,
          "A3 its parts lie on the gun's frame, which stands still at none");

    bool same = p.Read("ReloadClipFull", 0, c).empty() && c.keys.size() == 11 && c.times.back() == 16 && !c.added;
    float worst = 0.0f;
    for (size_t k = 0; same && k < keys.size(); ++k)
        for (int i = 0; i < kWide * 4; ++i)
            worst = std::max(worst, std::fabs(c.keys[k][i] - keys[k][i]));
    Check(same && worst < 3.0f / 16384.0f, Say("B1 a packed reload of two blocks comes back as it was put in: at most %.5f off", worst));
    const antclip::Pose half = c.At(2.5 / 30);
    const float wantY = (keys[2][kMagPlace * 4 + 1] + keys[3][kMagPlace * 4 + 1]) / 2, gotTurn = antclip::Degrees(half[kMag], rest[kMag]);
    Check(std::fabs(Y(half[kMag]) - wantY) < 2e-4f && std::fabs(gotTurn - 10.0f) < 0.05f, Say("B2 half way between two keys it is half way: %.4f m up (%.4f), %.2f degrees (10)", Y(half[kMag]), wantY, gotTurn));
    const antclip::Pose late = c.At(13.0 / 30);  // keys 10 frames apart from 9 to 16: 4 of 7 on
    Check(std::fabs(antclip::Degrees(late[kMag], rest[kMag]) - (36.0f + 4.0f * 4 / 7)) < 0.05f && std::fabs(c.Seconds() - 16.0 / 30) < 1e-9 &&
              antclip::Distance(c.At(9.0)[kMag], c.At(16.0 / 30)[kMag]) == 0.0f && antclip::Distance(c.At(-1.0)[kMag], c.At(0.0)[kMag]) == 0.0f,
          "B3 its keys stand where their own times say, and before and after it, its ends");

    Check(p.Read("BoltAction", 0, c).empty() && c.added && antclip::Distance(c.At(0.0)[kSlide], rest[kSlide]) < 1e-6f && std::fabs(c.At(0.1)[kSlide].m[11] - 0.22f) < 1e-5f &&
              std::fabs(antclip::Degrees(c.At(0.1)[kMag], rest[kMag]) - 10.0f) < 0.01f && std::fabs(Y(c.At(0.1)[kMag]) - 0.1f) < 1e-6f,
          "C1 a clip that adds is put on the hold: it starts there, the slide comes 8 cm back from its own place, the magazine turns where it is");
    Check(p.Read("Fire", 0, c).empty() && c.keys.size() == 2 && antclip::Distance(c.At(0.0)[kMag], rest[kMag]) < 1e-6f, "C2 a clip of curves starts in the hold");
    {
        const antclip::Mat w = c.At(1.0 / 30)[kMag];  // about x, then y, then z: Rz Ry Rx
        const float a = 0.3f, b = 0.2f, z = 0.5f;
        const float want[9] = {std::cos(z) * std::cos(b), std::cos(z) * std::sin(b) * std::sin(a) - std::sin(z) * std::cos(a), std::cos(z) * std::sin(b) * std::cos(a) + std::sin(z) * std::sin(a),
                               std::sin(z) * std::cos(b), std::sin(z) * std::sin(b) * std::sin(a) + std::cos(z) * std::cos(a), std::sin(z) * std::sin(b) * std::cos(a) - std::cos(z) * std::sin(a),
                               -std::sin(b), std::cos(b) * std::sin(a), std::cos(b) * std::cos(a)};
        float off = 0.0f;
        for (int i = 0; i < 9; ++i)
            off = std::max(off, std::fabs(w.m[i / 3 * 4 + i % 3] - want[i]));
        Check(off < 1e-5f, Say("C3 its three angles turn about x, then y, then z (at most %.6f off)", off));
    }
    Check(!p.Read("zoomFire", 0, c).empty() && !p.Read("ReloadClipFull", 1, c).empty() && !p.Read("Nothing", 0, c).empty(), "C4 a clip packed as none it knows, a second of one, a name it hasn't got: each said, none made up");

    // The hands: the whole hand goes to where the clip has its wrist.
    Key reach = Hold();
    reach[kLeftWristPlace * 4] = 0.25f;
    Maker h;
    h.Add(Frame("IdlePose Anim", reach));
    antclip::Package q;
    q.Open(h.d), q.Read("IdlePose", 0, c);
    const antclip::Pose out = c.At(0.0);
    const float apart = antclip::Distance(out[51], out[antclip::kLeftHand]), was = antclip::Distance(rest[51], rest[antclip::kLeftHand]);
    Check(std::fabs(out[antclip::kLeftHand].m[3] - 0.25f) < 1e-5f && std::fabs(apart - was) < 1e-5f && antclip::Distance(out[antclip::kRightHand], rest[antclip::kRightHand]) < 1e-5f,
          "D1 a wrist the clip puts elsewhere takes its whole hand there, its fingers as they were, the other hand left");

    // Broken files.
    antclip::Package bad;
    Check(!bad.Open({}).empty() && !bad.Open(Bytes(4000, 7)).empty(), "E1 nothing, or no package at all: said");
    size_t read = 0;
    for (size_t cut = 40; cut < m.d.size(); cut += 173) {
        Bytes d(m.d.begin(), m.d.begin() + cut);
        antclip::Package t;
        if (t.Open(d).empty())
            for (const auto& it : t.Items())
                read += t.Read(it.name, 0, c).empty() && c.Known() && !c.At(0.1).empty();
    }
    Check(read > 0, Say("E2 the package cut short anywhere: read as far as it goes (%.0f clips), never past its end", double(read)));
    size_t opened = 0;
    for (int from = 0; from < 400; ++from) {  // a few wrong bytes, elsewhere each time, and all of a place's bits
        Bytes odd = m.d;
        for (size_t i = 30 + size_t(from) * 131 % 4000; i < odd.size(); i += 4001)
            odd[i] = uint8_t(from % 2 ? 0xFF : odd[i] ^ 0x5A);
        antclip::Package o;
        if (!o.Open(odd).empty())
            continue;
        ++opened;
        for (const auto& it : o.Items())
            if (o.Read(it.name, 0, c).empty() && c.Known())
                c.At(0.1);
    }
    Check(opened > 100, Say("E3 packages with wrong bytes in them, 400 ways (%.0f still open): gone through to the end", double(opened)));

    // Recordings.
    p.Read("ReloadClipFull", 0, c);
    std::vector<antclip::Draw> draws = {{300, 12, true, {4, 1, 7}}};
    for (const auto& d : antclip::ArmsDraws())
        draws.push_back(d);
    const Bytes r = antclip::Recording(c, rest, draws);
    size_t at = 0, records = 0;
    int frames = 0, lastMs = -1;
    bool whole = true, order = true;
    float seated = 0, there = 0;
    while (at + 32 <= r.size()) {
        int32_t head[8];
        std::memcpy(head, &r[at], 32);
        const antclip::Draw& d = draws[records % draws.size()];
        whole = whole && head[0] == d.count && head[3] == d.start && head[2] == -1 && head[7] == int(d.bones.size()) && at + 32 + head[7] * 48u <= r.size();
        if (!whole)
            break;
        if (records % draws.size() == 0) {
            ++frames;
            antclip::Mat mag;
            std::memcpy(&mag, &r[at + 32 + 2 * 48], 48);
            const antclip::Mat placed = antclip::Mul(mag, antclip::Inverse(antclip::Palette(rest, d)[2]));
            if (head[6] == 0)
                seated = antclip::Distance(placed, antclip::Mul(placed, antclip::Inverse(placed)));
            if (head[6] == antclip::kLeadMs + 267)
                there = antclip::Distance(antclip::Mul(mag, antclip::Mat{{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}}), antclip::Palette(c.At(16 / 60.0), d)[2]);
            order = order && head[6] >= lastMs && head[1] == frames;
            lastMs = head[6];
        }
        at += 32 + head[7] * 48u;
        ++records;
    }
    Check(whole && at == r.size() && records == size_t(frames) * draws.size() && frames == 60 + 33 + 30 && order, Say("F1 a recording: every draw once a frame, %.0f frames, their times in order, each record whole", frames));
    Check(seated < 1e-5f && there < 1e-6f && lastMs == 1000 + 533 + 500, "F2 it opens in the hold, has the clip from 1000 ms and ends half a second after it, in the hold");

    // The rig: at rest every bone's turning is none, and its lists hold together.
    bool parents = true;
    for (int b = 0; b < antclip::kBones; ++b)
        parents = parents && antrig::kSkeleton[b].parent < b;
    for (int b = 1; b <= 24; ++b)
        parents = parents && (!std::strncmp(antrig::kWeapon[b].name, "Wep_", 4) || !std::strncmp(antrig::kWeapon[b].name, "IK_", 3)) && !std::strcmp(antrig::kWeapon[b].name, antrig::kSkeleton[antclip::Weapon(b)].name);
    Check(parents && !std::strcmp(antrig::kSkeleton[antclip::kLeftHand].name, "LeftHand") && !std::strcmp(antrig::kSkeleton[antclip::kRightHand].name, "RightHand") &&
              !std::strcmp(antrig::kSkeleton[antclip::kCamera].name, "CameraJoint") && !std::strcmp(antrig::kWeapon[7].name, "Wep_Mag"),
          "G1 the skeleton: every parent before its child, a gun's bones named the same in both");
}

// ---------------------------------------------------------------- the game's own packages, where they are

void Game(const std::string& dir) {
    struct Row { const char* gun; const char* clip; int which; double seconds; int bone; float travel; float turn; };  // millimetres and degrees from the hold at its furthest (the sheets')
    const Row rows[] = {{"m9", "ReloadFull", 0, 1.90, 7, 212.5f, 0.0f},       {"m9", "ReloadEmpty", 0, 2.17, 4, 36.1f, 0.0f},          {"m9", "ReloadEmpty", 0, 2.17, 7, 297.1f, 0.0f},
                        {"m40a5", "ReloadClipEmpty", 0, 3.17, 7, 471.0f, 139.1f}, {"m40a5", "ReloadClipEmpty", 1, 4.40, 4, 83.2f, 75.0f}, {"model98b", "BoltAction", 1, 1.70, 4, 152.5f, 66.6f},
                        {"pp2000", "ReloadClipFull", 1, 2.83, 7, 628.1f, 42.1f}, {"mp7", "ReloadClipFull", 0, 3.33, 7, 938.6f, 168.3f},   {"usas_12", "ReloadClipEmpty", 0, 4.07, 7, 507.8f, 108.9f}};
    int there = 0;
    for (const Row& r : rows) {
        std::ifstream f(dir + "\\" + r.gun + ".ant.bin", std::ios::binary);
        const Bytes d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (d.empty()) {
            std::printf("SKIP  H %s %s: no %s\\%s.ant.bin (gamesounds --ant %s --out %s)\n", r.gun, r.clip, dir.c_str(), r.gun, r.gun, dir.c_str());
            continue;
        }
        ++there;
        antclip::Package p;
        antclip::Clip hold, c;
        const bool ok = p.Open(d).empty() && p.Read("IdlePose", 0, hold).empty() && p.Read(r.clip, r.which, c).empty() && hold.Known() && c.Known();
        float far = 0.0f, turn = 0.0f, wrist = 0.0f;
        if (ok) {
            const antclip::Pose h = hold.At(0.0);
            for (int i = 0; i <= int(c.Seconds() * 60); ++i) {
                const antclip::Pose w = c.At(i / 60.0);
                far = std::max(far, antclip::Distance(w[antclip::Weapon(r.bone)], h[antclip::Weapon(r.bone)]) * 1000);
                turn = std::max(turn, antclip::Degrees(w[antclip::Weapon(r.bone)], h[antclip::Weapon(r.bone)]));
            }
            wrist = antclip::Distance(h[172], h[antclip::kLeftHand]) * 1000;
        }
        // (a sixtieth of a second's rounding: the furthest between two of its steps)
        Check(ok && std::fabs(c.Seconds() - r.seconds) < 0.006 && std::fabs(far - r.travel) < 1.0f && std::fabs(turn - r.turn) < 0.5f && wrist < 0.05f,
              std::string("H ") + r.gun + " " + r.clip + Say(": %.2f s, its part %.1f mm and %.1f degrees at the most", c.Seconds(), far, turn) + Say(" (want %.2f, %.1f, %.1f)", r.seconds, r.travel, r.turn));
    }
    std::ifstream f(dir + "\\mp7.ant.bin", std::ios::binary);
    const Bytes d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    antclip::Package p;
    antclip::Clip z;
    if (!d.empty()) {
        const bool ok = p.Open(d).empty() && p.Read("ZoomPose", 0, z).empty() && z.Known();
        const antclip::Mat eye = ok ? z.At(0.0)[antclip::kCamera] : antclip::Mat{};
        Check(ok && std::fabs(eye.m[3]) < 5e-4f && std::fabs(eye.m[7] - 0.056f) < 6e-4f && std::fabs(eye.m[11] - 0.074f) < 6e-4f && eye.m[10] > 0.99999f,
              Say("I the MP7's zoomed eye is where the game's was measured (0, 0.056, 0.074): %.4f, %.4f, %.4f", eye.m[3], eye.m[7], eye.m[11]));
    }
    std::printf("%d of the %d checks on the game's own packages run\n", there, int(std::size(rows)));
}

}  // namespace

int main(int argc, char** argv) {
    Made();
    Game(argc > 1 ? argv[1] : "build\\ant");
    std::printf("%d passed, %d failed\n", g_passed, g_failed);
    return g_failed ? 1 : 0;
}
