#include "antclip.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "../src/dimaarms.h"
#include "antrig.h"

namespace antclip {

// ---------------------------------------------------------------- 3x4s

Mat Mul(const Mat& a, const Mat& b) {
    Mat r;
    for (int i = 0; i < 12; i += 4) {
        for (int j = 0; j < 4; ++j)
            r.m[i + j] = a.m[i] * b.m[j] + a.m[i + 1] * b.m[4 + j] + a.m[i + 2] * b.m[8 + j];
        r.m[i + 3] += a.m[i + 3];
    }
    return r;
}
Mat Inverse(const Mat& a) {
    Mat r;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r.m[i * 4 + j] = a.m[j * 4 + i];
        r.m[i * 4 + 3] = -(a.m[i] * a.m[3] + a.m[4 + i] * a.m[7] + a.m[8 + i] * a.m[11]);
    }
    return r;
}
float Distance(const Mat& a, const Mat& b) {
    return std::hypot(a.m[3] - b.m[3], a.m[7] - b.m[7], a.m[11] - b.m[11]);
}
float Degrees(const Mat& a, const Mat& b) {  // by the chord, which keeps its digits near none
    double s = 0.0;
    for (int i = 0; i < 12; ++i)
        if (i % 4 != 3)
            s += double(a.m[i] - b.m[i]) * (a.m[i] - b.m[i]);
    return static_cast<float>(2.0 * std::asin(std::min(1.0, std::sqrt(s / 8.0))) * 57.29577951308232);
}

namespace {

constexpr Mat kUnit = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}};
constexpr int kLeftWrist = 172, kRightWrist = 173;  // IK_Joint_LeftHand, IK_Joint_RightHand
static_assert(kFrame == 153 && std::size(antrig::kSkeleton) == kBones);

Mat Of(const float (&m)[12]) {
    Mat r;
    std::memcpy(r.m, m, sizeof(r.m));
    return r;
}
struct Channels { const char* id; const antrig::Channel* list; int count; };
constexpr Channels kKnown[] = {{"00080b37", antrig::kChannels_00080b37, int(std::size(antrig::kChannels_00080b37))},
                               {"000840dd", antrig::kChannels_000840dd, int(std::size(antrig::kChannels_000840dd))}};
const Channels* Find(const std::string& id) {
    for (const Channels& c : kKnown)
        if (id.compare(0, 8, c.id) == 0)
            return &c;
    return nullptr;
}

void Turn(const float* q, Mat& out) {  // a quaternion's, its length aside
    const float x = q[0], y = q[1], z = q[2], w = q[3], n = x * x + y * y + z * z + w * w, s = n > 0.0f ? 2.0f / n : 0.0f;
    float* m = out.m;
    m[0] = 1 - s * (y * y + z * z), m[1] = s * (x * y - z * w), m[2] = s * (x * z + y * w);
    m[4] = s * (x * y + z * w), m[5] = 1 - s * (x * x + z * z), m[6] = s * (y * z - x * w);
    m[8] = s * (x * z - y * w), m[9] = s * (y * z + x * w), m[10] = 1 - s * (x * x + y * y);
}

// Each bone's place from its parent in one key (4 numbers a channel).
std::vector<Mat> Locals(const Channels& ch, const std::vector<float>& key) {
    std::vector<Mat> out(kBones);
    for (int b = 0; b < kBones; ++b)
        out[b] = Of(antrig::kSkeleton[b].local);
    for (int c = 0; c < ch.count; ++c) {
        const int b = ch.list[c].bone;
        if (b < 0)
            continue;
        const float* v = &key[size_t(c) * 4];
        if (ch.list[c].place)
            out[b].m[3] = v[0], out[b].m[7] = v[1], out[b].m[11] = v[2];
        else
            Turn(v, out[b]);
    }
    return out;
}
Pose Joints(const Channels& ch, const std::vector<float>& key) {  // by the joints alone
    Pose w = Locals(ch, key);
    for (int b = 0; b < kBones; ++b)
        if (antrig::kSkeleton[b].parent >= 0)
            w[b] = Mul(w[antrig::kSkeleton[b].parent], w[b]);
    const Mat back = Inverse(w[kFrame]);
    for (Mat& m : w)
        m = Mul(back, m);
    return w;
}
struct Moves { float left[3], right[3]; };
Moves Wrists(const Pose& w) {  // from each hand's joints to where the clip has its wrist
    Moves r;
    for (int k = 0; k < 3; ++k) {
        r.left[k] = w[kLeftWrist].m[k * 4 + 3] - w[kLeftHand].m[k * 4 + 3];
        r.right[k] = w[kRightWrist].m[k * 4 + 3] - w[kRightHand].m[k * 4 + 3];
    }
    return r;
}
bool Under(int bone, int hand) {
    while (bone > hand)
        bone = antrig::kSkeleton[bone].parent;  // (a parent always comes before)
    return bone == hand;
}
void Shift(Pose& w, const Moves& by) {
    for (int b = 0; b < kBones; ++b) {
        const float* m = Under(b, kLeftHand) ? by.left : Under(b, kRightHand) ? by.right : nullptr;
        if (m)
            for (int k = 0; k < 3; ++k)
                w[b].m[k * 4 + 3] += m[k];
    }
}

// Where a moment is between two keys.
struct Between { int a, b; float u; };
Between Where(const std::vector<int>& times, double seconds) {
    const double f = std::max(0.0, seconds * 30.0);
    const int last = int(times.size()) - 1;
    if (f >= times[last])
        return {last, last, 0.0f};
    int i = 0;
    while (times[i + 1] <= f)
        ++i;
    return {i, i + 1, float((f - times[i]) / (times[i + 1] - times[i]))};
}
std::vector<float> Blend(const Clip& c, const Between& at) {
    std::vector<float> out = c.keys[at.a];
    if (at.u < 1e-6f)
        return out;
    const std::vector<float>& next = c.keys[at.b];
    for (size_t i = 0; i < out.size(); i += 4) {
        float dot = 0.0f;
        for (int k = 0; k < 4; ++k)
            dot += out[i + k] * next[i + k];
        const float sign = i < size_t(c.turns) * 4 && dot < 0.0f ? -1.0f : 1.0f;
        for (int k = 0; k < 4; ++k)
            out[i + k] += (sign * next[i + k] - out[i + k]) * at.u;
    }
    return out;
}

// ---------------------------------------------------------------- the file

uint32_t U32(const std::vector<uint8_t>& d, size_t at) {
    uint32_t v = 0;
    if (at < d.size() && d.size() - at >= 4)  // (a broken file's places can be anything: never added to first)
        std::memcpy(&v, &d[at], 4);
    return v;
}
std::string Text(const std::vector<uint8_t>& d, size_t at) {
    std::string s;
    while (at < d.size() && d[at] && s.size() < 256)
        s += char(d[at++]);
    return s;
}
size_t Section(const std::vector<uint8_t>& d, const char* tag) {
    const auto at = std::search(d.begin(), d.end(), tag, tag + std::strlen(tag));
    return at == d.end() ? std::string::npos : size_t(at - d.begin());
}
std::string Short(std::string name) {  // "Reload Anim[1]" -> "reload"
    name = name.substr(0, name.find('['));
    for (char& c : name)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    while (!name.empty() && name.back() == ' ')
        name.pop_back();
    if (name.size() > 5 && name.compare(name.size() - 5, 5, " anim") == 0)
        name.resize(name.size() - 5);
    return name;
}

class Bits {  // the most significant first, two's complement
public:
    Bits(const uint8_t* p, size_t n) : p_(p), n_(n * 8) {}
    int Get(int n) {
        int v = 0;
        for (int i = 0; i < n; ++i, ++at_)
            v = v << 1 | (at_ < n_ ? p_[at_ >> 3] >> (7 - (at_ & 7)) & 1 : 0);
        return n && v >> (n - 1) ? v - (1 << n) : v;
    }
    bool Past() const { return at_ > n_; }

private:
    const uint8_t* p_;
    size_t n_, at_ = 0;
};

}  // namespace

// An object's fields, by name: what its class says, else what its base's does.
struct Package::View {
    const Package& p;
    const Item& it;
    bool ok = true;  // every array asked for lay inside the file
    std::pair<size_t, const Field*> Find(const char* name) const {
        const auto in = [&](size_t object) -> std::pair<size_t, const Field*> {
            const auto c = p.classes_.find(U32(p.d_, object + 0x10));
            if (c == p.classes_.end())
                return {0, nullptr};
            const auto f = c->second.fields.find(name);
            return f == c->second.fields.end() ? std::pair<size_t, const Field*>{0, nullptr} : std::pair<size_t, const Field*>{object + 0x20 + f->second.at, &f->second};
        };
        auto r = in(it.at + 0x10);
        if (!r.second && it.base)
            r = in(it.at + 0x10 + it.base);
        return r;
    }
    uint32_t Number(const char* name) const {
        const auto f = Find(name);
        return !f.second || f.second->size > 4 ? 0 : U32(p.d_, f.first) & (f.second->size == 4 ? ~0u : (1u << f.second->size * 8) - 1);
    }
    std::string Id(const char* name) const {
        const auto f = Find(name);
        std::string s;
        if (f.second && f.first < p.d_.size() && p.d_.size() - f.first >= 16)
            for (int i = 0; i < 16; ++i)
                for (int k : {4, 0})
                    s += "0123456789abcdef"[p.d_[f.first + i] >> k & 15];
        return s;
    }
    template <class T> std::vector<T> List(const char* name) {
        std::vector<T> out;
        const auto f = Find(name);
        const size_t n = f.second && f.second->array ? U32(p.d_, f.first) : 0, at = it.at + 0x10 + (f.second ? U32(p.d_, f.first + 8) : 0);
        if (!f.second || !f.second->array || at > p.d_.size() || n > (p.d_.size() - at) / sizeof(T)) {
            ok = false;
            return out;
        }
        out.resize(n);
        if (n)
            std::memcpy(out.data(), &p.d_[at], n * sizeof(T));
        return out;
    }
};

std::string Package::Open(std::vector<uint8_t> bytes) {
    d_ = std::move(bytes);
    classes_.clear(), items_.clear();
    size_t reflection = Section(d_, "GD.REFLl"), p = Section(d_, "GD.STRM");
    if (reflection == std::string::npos || p == std::string::npos)
        return "not an animation package";
    reflection += 16;
    const uint32_t count = U32(d_, reflection);
    for (uint32_t i = 0; i < count && reflection + 8 + 8 * size_t(i) < d_.size(); ++i) {
        const size_t r = reflection + U32(d_, reflection + 8 + 8 * size_t(i));
        const uint32_t names = U32(d_, r + 16), namesSize = U32(d_, r + 20);
        Class c;
        c.name = U32(d_, r) ? Text(d_, r + names + 1) : "";
        for (size_t k = 0; 32 + 32 * (k + 1) <= names && r + 64 + 32 * k <= d_.size(); ++k) {
            const size_t f = r + 32 + 32 * k;
            if (U32(d_, f + 12) < namesSize)
                c.fields[Text(d_, r + names + U32(d_, f + 12))] = {U32(d_, f + 8), U32(d_, f + 4), U32(d_, f + 16) >> 16 != 0};
        }
        classes_[U32(d_, r + 28)] = c;
    }
    while (p + 20 <= d_.size() && !std::memcmp(&d_[p], "GD.", 3)) {
        const uint32_t size = U32(d_, p + 8);
        const bool stream = !std::memcmp(&d_[p + 3], "STRM", 4);
        const auto c = classes_.find(U32(d_, p + 0x20));
        if (!std::memcmp(&d_[p + 3], "DATA", 4) && c != classes_.end()) {
            Item it{"", c->second.name, p, 0};
            const View v{*this, it};
            if (const auto f = v.Find("__name"); f.second && U32(d_, f.first))
                it.name = Text(d_, p + 0x10 + U32(d_, f.first + 8));
            if (const auto f = v.Find("__base"); f.second)
                it.base = U32(d_, f.first);
            items_.push_back(it);
        }
        const size_t step = stream ? 16 : size;
        if (step < 16 || step > d_.size() - p)
            break;
        p += step;
    }
    return items_.empty() ? "an animation package with nothing in it" : "";
}

int Package::Count(const std::string& name) const {
    const std::string want = Short(name);
    return int(std::count_if(items_.begin(), items_.end(), [&](const Item& i) { return i.name.size() && Short(i.name) == want; }));
}

std::string Package::Read(const std::string& name, int which, Clip& out) const {
    const std::string want = Short(name);
    for (const Item& it : items_) {
        if (it.name.empty() || Short(it.name) != want || which-- > 0)
            continue;
        std::string no = Decode(it, out);
        if (!no.empty() || !out.added)
            return no;
        // What it adds goes on the hold of the same channels: a turn in its bone's own axes, a place summed.
        for (const char* hold : {"IdlePose", "ZoomPose"}) {
            Clip h;
            if (!Count(hold) || !Read(hold, 0, h).empty() || h.added || h.channels != out.channels || h.keys[0].size() != out.keys[0].size())
                continue;
            for (std::vector<float>& key : out.keys)
                for (size_t i = 0; i < key.size(); i += 4) {
                    const float* a = &h.keys[0][i];
                    float* b = &key[i];
                    if (i < size_t(out.turns) * 4) {
                        const float x = b[0], y = b[1], z = b[2], w = b[3];
                        b[0] = a[3] * x + a[0] * w + a[1] * z - a[2] * y, b[1] = a[3] * y - a[0] * z + a[1] * w + a[2] * x;
                        b[2] = a[3] * z + a[0] * y - a[1] * x + a[2] * w, b[3] = a[3] * w - a[0] * x - a[1] * y - a[2] * z;
                    } else
                        for (int k = 0; k < 4; ++k)
                            b[k] += a[k];
                }
            return "";
        }
        return it.name + ": adds to a hold the package hasn't got";
    }
    return name + ": not in the package";
}

std::string Package::Decode(const Item& it, Clip& out) const {
    out = {};
    out.name = it.name, out.kind = it.kind;
    View v{*this, it};
    out.channels = v.Id("ChannelToDofAsset");
    out.added = v.Number("Additive") != 0;
    const auto bad = [&](const std::string& why) { return it.name + ": " + why; };
    const auto channels = [&](const char* turns, const char* places) {
        out.turns = int(v.Number(turns)), out.places = int(v.Number(places));
        return out.turns >= 0 && out.places >= 0 && out.turns + out.places > 0 && out.turns + out.places < 2000;
    };
    if (it.kind == "FrameAnimationAsset" || it.kind == "RawAnimationAsset") {
        // Plain floats, a pose a key.
        const std::vector<float> f = v.List<float>("Data");
        const bool raw = it.kind[0] == 'R';
        if (!(raw ? channels("QuatCount", "Vec3Count") : channels(v.Find("NumQuats").second ? "NumQuats" : "QuatCount", v.Find("NumVec3").second ? "NumVec3" : "Vec3Count")))
            return bad("no channels");
        const size_t wide = size_t(out.turns + out.places) * 4;
        std::vector<uint16_t> times = raw ? v.List<uint16_t>("KeyTimes") : std::vector<uint16_t>{0};
        if (!v.ok || times.empty() || f.size() < wide * times.size())
            return bad("its numbers don't fit its keys");
        for (size_t k = 0; k < times.size(); ++k)
            out.times.push_back(times[k]), out.keys.emplace_back(f.begin() + k * wide, f.begin() + (k + 1) * wide);
        return "";
    }
    if (it.kind == "CurveAnimationAsset") {
        // Plain floats, what moves a row a key, what doesn't once; a turn's three angles, about x, then y, then z.
        if (!channels("NumRotations", "NumVectors"))
            return bad("no channels");
        const auto moving = v.List<uint16_t>("ChannelOffsets"), still = v.List<uint16_t>("ConstOffsets"), times = v.List<uint16_t>("Keys");
        const auto values = v.List<float>("Values"), consts = v.List<float>("Consts");
        std::vector<float> row(size_t(out.turns + out.places) * 4, 0.0f);
        const auto fits = [&](const std::vector<uint16_t>& l) { return std::all_of(l.begin(), l.end(), [&](uint16_t i) { return i < row.size(); }); };
        if (!v.ok || times.empty() || values.size() != moving.size() * times.size() || consts.size() != still.size() || !fits(moving) || !fits(still))
            return bad("its numbers don't fit its keys");
        for (size_t i = 0; i < still.size(); ++i)
            row[still[i]] = consts[i];
        for (size_t k = 0; k < times.size(); ++k) {
            for (size_t i = 0; i < moving.size(); ++i)
                row[moving[i]] = values[k * moving.size() + i];
            std::vector<float> key = row;
            for (int t = 0; t < out.turns; ++t) {
                float* q = &key[size_t(t) * 4];
                const float sx = std::sin(q[0] / 2), cx = std::cos(q[0] / 2), sy = std::sin(q[1] / 2), cy = std::cos(q[1] / 2), sz = std::sin(q[2] / 2), cz = std::cos(q[2] / 2);
                q[0] = sx * cy * cz - cx * sy * sz, q[1] = cx * sy * cz + sx * cy * sz, q[2] = cx * cy * sz - sx * sy * cz, q[3] = cx * cy * cz + sx * sy * sz;
            }
            out.times.push_back(times[k]), out.keys.push_back(key);
        }
        return "";
    }
    if (it.kind != "DctAnimationAsset")
        return bad("a " + it.kind + ": not one this reads");
    // Blocks of 8 keys: each number's cosine transform, coefficient by coefficient at the width the clip gives it (4 bits a number: x, y, z, w; 15: the
    // catch-all's), the first block's own first coefficient left out (it is the base every key is from).
    if (v.Number("QuantizeMultBlock") != 4096 || v.Number("QuantizeMultSubblock") != 0)
        return bad("quantized as no gun's is");
    if (!channels("NumQuats", "NumVec3"))
        return bad("no channels");
    const auto widths = v.List<uint16_t>("BitsPerSubblock"), times = v.List<uint16_t>("KeyTimes");
    const auto table = v.List<uint8_t>("DofTableDescBytes"), data = v.List<uint8_t>("Data");
    const std::vector<int16_t> base[4] = {v.List<int16_t>("DeltaBaseX"), v.List<int16_t>("DeltaBaseY"), v.List<int16_t>("DeltaBaseZ"), v.List<int16_t>("DeltaBaseW")};
    const size_t keys = v.Number("NumKeys"), wide = size_t(out.turns + out.places);
    size_t coefficients = 0;
    for (uint8_t t : table)
        coefficients += t >> 4;
    if (!v.ok || !keys || times.size() < keys || table.size() < wide || widths.size() < coefficients ||
        std::any_of(std::begin(base), std::end(base), [&](const std::vector<int16_t>& b) { return b.size() < table.size(); }) ||
        std::any_of(table.begin(), table.end(), [](uint8_t t) { return t >> 4 > 8; }))
        return bad("its numbers don't fit its keys");
    const int catchAll = int(v.Number("CatchAllBitCount"));
    if (catchAll > 30)
        return bad("its numbers don't fit its keys");
    float cosine[8][8];
    for (int k = 0; k < 8; ++k)
        for (int j = 0; j < 8; ++j)
            cosine[k][j] = float(std::cos(3.14159265358979323846 * (2 * k + 1) * j / 16));
    Bits bits(data.data(), data.size());
    out.keys.assign((keys + 7) / 8 * 8, std::vector<float>(wide * 4));
    for (size_t block = 0; block * 8 < keys; ++block) {
        size_t w = 0;
        for (size_t c = 0; c < table.size(); ++c) {
            const int n = table[c] >> 4;
            int co[8][4] = {};
            for (int j = 0; j < n; ++j)
                if (block || j)
                    for (int a = 0; a < 4; ++a) {
                        const int width = widths[w + j] >> (12 - 4 * a) & 15;
                        co[j][a] = bits.Get(width == 15 ? catchAll : width);
                    }
            w += n;
            if (c < wide)
                for (int k = 0; k < 8; ++k)
                    for (int a = 0; a < 4; ++a) {
                        float s = 0.0f;
                        for (int j = 1; j < n; ++j)
                            s += cosine[k][j] * co[j][a];
                        out.keys[block * 8 + k][c * 4 + a] = (base[a][c] + co[0][a] + 2 * s) / 16384.0f;
                    }
        }
    }
    if (bits.Past())
        return bad("its data ends before its keys");
    out.keys.resize(keys);
    out.times.assign(times.begin(), times.begin() + keys);
    return "";
}

// ---------------------------------------------------------------- the bones

bool Clip::Known() const {
    const Channels* ch = Find(channels);
    return ch && ch->count == turns + places && !keys.empty();
}

Pose Clip::At(double seconds) const {
    const Channels* ch = Find(channels);
    const Between at = Where(times, seconds);
    Pose w = Joints(*ch, Blend(*this, at));
    const Moves a = Wrists(Joints(*ch, keys[at.a])), b = at.u > 0.0f ? Wrists(Joints(*ch, keys[at.b])) : a;
    Moves m;
    for (int k = 0; k < 3; ++k)
        m.left[k] = a.left[k] + (b.left[k] - a.left[k]) * at.u, m.right[k] = a.right[k] + (b.right[k] - a.right[k]) * at.u;
    Shift(w, m);
    return w;
}

Mat Clip::InTheRig(double seconds) const {
    const std::vector<Mat> l = Locals(*Find(channels), Blend(*this, Where(times, seconds)));
    Mat m = l[kFrame];
    for (int p = antrig::kSkeleton[kFrame].parent; p >= 0; p = antrig::kSkeleton[p].parent)
        m = Mul(l[p], m);
    return m;
}

// ---------------------------------------------------------------- recordings

std::vector<Draw> ArmsDraws() {
    const auto list = [](const auto& a) { return std::vector<int>(std::begin(a), std::end(a)); };
    return {{13755, 15051, false, list(dimaarms::kMarineGloves)}, {2016, 13035, false, list(dimaarms::kMarineForearms)}, {8529, 0, false, list(dimaarms::kMarineSleeves)},
            {9684, 6759, false, list(dimaarms::kGlovesBones)}, {4890, 16443, false, list(dimaarms::kFingersBones)}};
}

std::vector<Mat> Palette(const Pose& pose, const Draw& draw) {
    std::vector<Mat> out;
    for (int b : draw.bones) {
        if (draw.weapon)
            out.push_back(b <= 0 || b >= int(std::size(antrig::kWeapon)) ? kUnit : Mul(pose[Weapon(b)], Inverse(Of(antrig::kWeapon[b].model))));
        else
            out.push_back(b < 0 || b >= kBones ? kUnit : Mul(pose[b], Inverse(Of(antrig::kSkeleton[b].model))));
    }
    return out;
}

void Record(std::vector<uint8_t>& out, const Draw& draw, int frame, int ms, const Pose& pose) {
    const std::vector<Mat> p = Palette(pose, draw);
    const int32_t head[8] = {draw.count, frame, -1, draw.start, 0, 0, ms, int32_t(p.size())};
    const auto put = [&](const void* at, size_t n) { out.insert(out.end(), static_cast<const uint8_t*>(at), static_cast<const uint8_t*>(at) + n); };
    put(head, sizeof(head));
    put(p.data(), p.size() * sizeof(Mat));
}

std::vector<uint8_t> Recording(const Clip& clip, const Pose& hold, const std::vector<Draw>& draws) {
    std::vector<uint8_t> out;
    int frame = 0;
    const auto one = [&](int ms, const Pose& p) {
        ++frame;
        for (const Draw& d : draws)
            Record(out, d, frame, ms, p);
    };
    const auto at = [](int k) { return int(std::lround(k * 1000 / 60.0)); };
    for (int k = 0; k < kLeadMs * 60 / 1000; ++k)
        one(at(k), hold);
    const int n = int(clip.Seconds() * 60 + 0.5);
    for (int k = 0; k <= n; ++k)
        one(kLeadMs + at(k), clip.At(k / 60.0));
    for (int k = 1; k <= 30; ++k)
        one(kLeadMs + at(n) + at(k), hold);
    return out;
}

bool WriteClips(const Package& package, const std::string& gun, std::vector<Draw> draws, const std::function<bool(const std::string&, const std::vector<uint8_t>&)>& put) {
    std::map<std::string, int> seen;
    Clip hold, zoom;
    const std::string no = package.Read("IdlePose", 0, hold);
    if (!no.empty() || !hold.Known()) {
        std::printf("%s's hold can't be read: %s\n", gun.c_str(), no.c_str());
        return false;
    }
    const Pose rest = hold.At(0.0);
    const bool write = !draws.empty();
    for (const Draw& d : ArmsDraws())
        draws.push_back(d);
    bool ok = true;
    for (const Package::Item& it : package.Items()) {
        if (it.name.empty())
            continue;
        const std::string name = Short(it.name);
        const int which = seen[name]++;
        Clip c;
        const std::string why = package.Read(name, which, c);
        if (!why.empty() || !c.Known()) {
            std::printf("  %s (%s): %s\n", it.name.c_str(), it.kind.c_str(), why.empty() ? "other channels than the reloads' or the zooms'" : "not read");
            continue;
        }
        std::printf("  %s: %.2f s, %zu keys%s\n", it.name.c_str(), c.Seconds(), c.keys.size(), c.added ? ", added to the hold" : "");
        if (write && (name.find("reload") != std::string::npos || name.find("bolt") != std::string::npos))
            ok = put(gun + "_" + name + (which ? "_" + std::to_string(which + 1) : "") + ".bin", Recording(c, rest, draws)) && ok;
    }
    if (write) {
        std::vector<uint8_t> poses;
        const bool zoomed = package.Read("ZoomPose", 0, zoom).empty() && zoom.Known();
        for (const Draw& d : draws)
            Record(poses, d, 1, 0, rest);
        if (zoomed) {
            const Pose z = zoom.At(0.0);
            for (const Draw& d : draws)
                Record(poses, d, 2, 1000, z);
        }
        ok = put(gun + "_poses.bin", poses) && ok;
    }
    return ok;
}

}  // namespace antclip
