// The hands on a gun from the first picture, the first time it's held in a game start too (weapon.txt "firstrest 0" takes it off).
//
// The owner, 2026-12-22: "Hands late almost through the entire game"; of his Mk11 (2026-12-03): "It only ever bugs the first time." Where the game's own
// hands rest on a gun (skin.cpp's RigSet) was learnt anew in every start of the game, so the first time each gun was held the right glove hung beside or
// under the grip till the game's raise was over (rigsettle.h): 0.39 s at the middle of 35 first times in the kept logs, nine of ten under 0.72 s. The second
// time it was right from the first picture. Now every time is a second time. Known, in this order:
//   1. what was learnt with these arms on this PC (firstrest.bin, firstrestrun.h): a gun, the arms it was learnt on, with a foregrip on it or none;
//   2. the set that comes with the mod (firstholds.inc, tools/firstholds.py): measured from the game's own recordings;
//   3. a guess (Guess): the nearest known gun's hands, each moved to where this gun's row has its palm.
// What the game then shows at rest takes its place as it always did, eased (Blend).
//
// A hold is 52 bones of the first-person skeleton on the gun's own frame: every arms' draws are of that one skeleton (dimaarms.h, barehold.h) and a bone's
// matrix is the same in every draw of a picture, so one hold gives every row of skin.cpp's kArmDraws (RowBone). The hold is the gun's animation's, not the
// arms': in the kept logs the palms of the AKS-74u rest at the same place to the millimetre on Blackburn's bare arms, the Marines' gloves and Dima's, and
// two recordings of the PKP, the Marines' and Dima's, have no bone more than 2.8 mm apart (tools/firstholds.py --compare). So the set that comes with the
// mod serves every arms; a hold from the file only the arms it was learnt on.
//
// Header only and pure: no game memory, no Windows calls (tools/firstresttest.cpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "dimaarms.h"

namespace firstrest {

constexpr bool kOnByDefault = true;

// ---- A hold ----
constexpr int kBones = 52, kGloves = 45;
// The skeleton's bones: the gloves' 45 in the gloves' order, then the bare forearms' others.
inline constexpr uint8_t kBone[kBones] = {49,  50,  74,  65,  48,  47,  52,  53,  67,  68,  60,  58,  57,  63,  62,  70,  64,  73,  72,  69,  59,  54,  55,  125, 140, 126,
                                          141, 131, 130, 136, 135, 143, 123, 138, 137, 145, 146, 122, 142, 147, 133, 132, 127, 128, 121, 45,  46,  77,  118, 119, 120, 150};
constexpr bool SameAsGloves() {
    for (int k = 0; k < kGloves; ++k)
        if (kBone[k] != dimaarms::kMarineGloves[k])
            return false;
    return true;
}
static_assert(SameAsGloves(), "a hold's first 45 bones are the gloves', in their order");
constexpr int kRightHand = 37, kLeftHand = 1, kLeftForearm = 5, kRightForearm = 44;  // of them: the palms' bones (skin.cpp LearnRig), the forearms'
constexpr uint64_t kGlovesHave = (uint64_t{1} << kGloves) - 1, kAllHave = (uint64_t{1} << kBones) - 1;
constexpr float kRightPalm[3] = {-0.505f, 1.129f, 0.150f}, kLeftPalm[3] = {0.537f, 1.098f, 0.207f};  // the hands' middles in the bind space (skin.cpp's)

struct Hold {
    float rel[kBones][12] = {};  // each bone's palette matrix on the gun's frame
    uint64_t have = 0;           // the bones known, a bit each
};

// Which of a hold's bones a row's entry is (row: skin.cpp's kArmDraws, one for one with dimaarms.h's kMarineRows); -1 none.
constexpr int RowBone(int row, int entry) {
    if (row < 0 || row >= dimaarms::kRowCount || entry < 0 || entry >= dimaarms::kMarineRows[row].count)
        return -1;
    for (int k = 0; k < kBones; ++k)
        if (kBone[k] == dimaarms::kMarineRows[row].bones[entry])
            return k;
    return -1;
}

inline void Point(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
inline float Apart(const float* a, const float* b) {
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return std::sqrt(x * x + y * y + z * z);
}
inline void Palms(const Hold& h, float (*out)[3]) {  // right, left
    Point(h.rel[kRightHand], kRightPalm, out[0]);
    Point(h.rel[kLeftHand], kLeftPalm, out[1]);
}

// A bone moved about, never bent: its three axes at right angles and as long as 1, its place within 4 m.
inline bool Rigid(const float* m) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]) || std::fabs(m[i]) > 4.0f)
            return false;
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j)
            if (std::fabs(m[i] * m[j] + m[4 + i] * m[4 + j] + m[8 + i] * m[8 + j] - (i == j ? 1.0f : 0.0f)) > 0.02f)
                return false;
    return true;
}
// A whole pair of hands: every bone of the gloves there, none known bent.
inline bool Good(const Hold& h) {
    if ((h.have & kGlovesHave) != kGlovesHave || (h.have & ~kAllHave))
        return false;
    for (int k = 0; k < kBones; ++k)
        if (((h.have >> k) & 1u) && !Rigid(h.rel[k]))
            return false;
    return true;
}
// ... on this gun: each palm where the gun's row has it, right and left (skin.cpp's kHeldKinds; a foregrip's own). How far they may be off: the right hand
// never leaves the grip; the left's place has an unmeasured foregrip's 5 cm in it. A rest learnt wrong (in the kept logs: an M1014's 2 m off it, a grip's 6 cm)
// or another gun's with as many indices is neither kept nor used. (The row's palms a stand-in: from how far a stand-in may lie.)
constexpr float kRightOff = 0.03f, kLeftOff = 0.09f, kStandInOff = 0.30f;
inline bool Fits(const Hold& h, const float* right, const float* left, bool standIn = false) {
    float at[2][3];
    Palms(h, at);
    return Apart(at[0], right) <= (standIn ? kStandInOff : kRightOff) && Apart(at[1], left) <= (standIn ? kStandInOff : kLeftOff);
}

// The most any known bone's hand's middle is moved between the two holds (m); 1 when one has a bone the other hasn't.
inline float Farthest(const Hold& a, const Hold& b) {
    float most = a.have == b.have ? 0.0f : 1.0f;
    for (int k = 0; k < kBones; ++k)
        if (((a.have & b.have) >> k) & 1u) {
            const float* middle = kBone[k] < 100 ? kLeftPalm : kRightPalm;
            float p[3], q[3];
            Point(a.rel[k], middle, p), Point(b.rel[k], middle, q);
            most = std::max(most, Apart(p, q));
        }
    return most;
}

// ---- Turns ----
inline void ToMatrix(const float* q, const float* t, float* m) {  // q x y z w, of length 1
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float r[12] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w),     t[0],
                         2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w),     t[1],
                         2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y), t[2]};
    std::memcpy(m, r, sizeof(r));
}
inline void ToTurn(const float* m, float* q) {
    const auto r = [m](int i, int j) { return m[i * 4 + j]; };
    const float trace = r(0, 0) + r(1, 1) + r(2, 2);
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q[0] = (r(2, 1) - r(1, 2)) / s, q[1] = (r(0, 2) - r(2, 0)) / s, q[2] = (r(1, 0) - r(0, 1)) / s, q[3] = s / 4.0f;
    } else {
        const int i = r(0, 0) >= r(1, 1) && r(0, 0) >= r(2, 2) ? 0 : r(1, 1) >= r(2, 2) ? 1 : 2, j = (i + 1) % 3, k = (i + 2) % 3;
        const float s = std::sqrt(std::max(1e-9f, 1.0f + r(i, i) - r(j, j) - r(k, k))) * 2.0f;
        q[i] = s / 4.0f, q[j] = (r(j, i) + r(i, j)) / s, q[k] = (r(k, i) + r(i, k)) / s, q[3] = (r(k, j) - r(j, k)) / s;
    }
    const float n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (int i = 0; i < 4; ++i)
        q[i] /= n;
}
// One bone a part of the way (0 to 1) from one place to another: turned about the hand's middle it carries, which goes straight there.
inline void BlendBone(const float* from, const float* to, const float* middle, float part, float* out) {
    float a[4], b[4], q[4], p[3], r[3], t[3];
    ToTurn(from, a), ToTurn(to, b);
    const float sign = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0.0f ? -1.0f : 1.0f;
    float n = 0.0f;
    for (int i = 0; i < 4; ++i)
        q[i] = a[i] + (sign * b[i] - a[i]) * part, n += q[i] * q[i];
    n = std::sqrt(n);
    for (int i = 0; i < 4; ++i)
        q[i] /= n;
    Point(from, middle, p), Point(to, middle, r);
    constexpr float kZero[3] = {};
    ToMatrix(q, kZero, out);
    Point(out, middle, t);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = p[i] + (r[i] - p[i]) * part - t[i];
}
// The hands on their way from the hold given to the one learnt, over kEaseMs; the bones only the learnt has at once.
constexpr uint64_t kEaseMs = 200;
constexpr float kEaseOver = 0.0005f;  // m: nearer than this there's nothing to ease
inline float EasePart(uint64_t since, uint64_t now) {
    if (now <= since)
        return 0.0f;
    const float x = std::min(1.0f, static_cast<float>(now - since) / static_cast<float>(kEaseMs));
    return x * x * (3.0f - 2.0f * x);
}
inline void Blend(const Hold& from, const Hold& to, float part, Hold& out) {
    out.have = to.have;
    for (int k = 0; k < kBones; ++k) {
        if (part >= 1.0f || !((from.have >> k) & 1u))
            std::memcpy(out.rel[k], to.rel[k], sizeof(out.rel[k]));
        else if (part <= 0.0f)
            std::memcpy(out.rel[k], from.rel[k], sizeof(out.rel[k]));
        else
            BlendBone(from.rel[k], to.rel[k], kBone[k] < 100 ? kLeftPalm : kRightPalm, part, out.rel[k]);
    }
}

// ---- The set that comes with the mod ----
struct ShippedBone {
    int16_t turn[4];  // a quaternion x y z w, 1 = 32767; all 0: not recorded
    int32_t at[3];    // hundredths of a millimetre
};
struct Shipped {
    uint32_t gun;      // its colour pass's index count (skin.cpp's kHeldKinds)
    int foregrip;      // 1: with a foregrip on it
    const char* from;  // the recording
    ShippedBone bone[kBones];
};
#include "firstholds.inc"
constexpr int kShippedCount = static_cast<int>(sizeof(kShipped) / sizeof(kShipped[0]));

inline void Unpack(const Shipped& s, Hold& out) {
    out = Hold{};
    for (int k = 0; k < kBones; ++k) {
        const ShippedBone& b = s.bone[k];
        float q[4], t[3], n = 0.0f;
        for (int i = 0; i < 4; ++i)
            q[i] = static_cast<float>(b.turn[i]) / 32767.0f, n += q[i] * q[i];
        if (n < 0.5f)
            continue;
        n = std::sqrt(n);
        for (int i = 0; i < 4; ++i)
            q[i] /= n;
        for (int i = 0; i < 3; ++i)
            t[i] = static_cast<float>(b.at[i]) * 1e-5f;
        ToMatrix(q, t, out.rel[k]);
        out.have |= uint64_t{1} << k;
    }
}
// The set's hold of a gun: with the foregrip as asked, else the gun's other (told by its foregrip); null: none.
inline const Shipped* ShippedFor(uint32_t gun, int foregrip) {
    const Shipped* other = nullptr;
    for (const Shipped& s : kShipped)
        if (s.gun == gun) {
            if (s.foregrip == foregrip)
                return &s;
            other = &s;
        }
    return other;
}

// ---- A guess, for a gun neither has: the known gun whose hands lie most nearly as far apart, each hand moved to where this gun's row has its palm ----
inline const Shipped* Nearest(const float* right, const float* left) {
    const Shipped* best = nullptr;
    float least = 1e9f;
    for (const Shipped& s : kShipped) {
        if (s.foregrip)
            continue;
        Hold h;
        Unpack(s, h);
        float at[2][3], off = 0.0f;
        Palms(h, at);
        for (int i = 0; i < 3; ++i) {
            const float d = (at[1][i] - at[0][i]) - (left[i] - right[i]);
            off += d * d;
        }
        if (off < least)
            least = off, best = &s;
    }
    return best;
}
inline bool Guess(const float* right, const float* left, Hold& out) {
    const Shipped* s = Nearest(right, left);
    if (!s)
        return false;
    Unpack(*s, out);
    float at[2][3];
    Palms(out, at);
    for (int k = 0; k < kBones; ++k)
        for (int i = 0; i < 3; ++i)
            out.rel[k][i * 4 + 3] += kBone[k] < 100 ? left[i] - at[1][i] : right[i] - at[0][i];
    return true;
}

// ---- The file ----
enum Arms : uint8_t { kUnknown = 0, kMarines = 1, kDima = 2, kBare = 3, kArmsCount = 4 };
inline const char* ArmsName(int arms) {
    static const char* const kNames[kArmsCount] = {"arms not seen yet", "the Marines' gloves", "Dima's gloves", "Blackburn's bare arms"};
    return kNames[arms >= 0 && arms < kArmsCount ? arms : 0];
}
constexpr int kSeats = 4;  // seatrest.h's
struct Entry {
    uint32_t gun = 0;      // 0: the SMAW (its seats 0 and 1 are its tube's rear and its case on its frame)
    uint8_t arms = 0, foregrip = 0, seats = 0, spare = 0;  // seats: a bit each of the magazine's bones' places known (seatrest.h)
    Hold hold;
    float seat[kSeats][12] = {};
};
static_assert(sizeof(Entry) == 8 + sizeof(Hold) + sizeof(float) * kSeats * 12 && sizeof(Hold) == kBones * 48 + 8 && alignof(Entry) == 8);
constexpr int kMost = 96;  // holds kept (32 guns on three arms): 262 KB
constexpr char kMagic[8] = {'B', 'F', '3', 'V', 'R', 'F', 'R', '\0'};
constexpr uint32_t kVersion = 1;
struct Header {
    char magic[8];
    uint32_t version, entryBytes, count, spare;
    uint64_t sum;  // of the entries' bytes
};
static_assert(sizeof(Header) == 32);
constexpr size_t kMostBytes = sizeof(Header) + kMost * sizeof(Entry);

inline uint64_t Sum(const void* data, size_t size) {  // FNV-1a
    const auto* p = static_cast<const uint8_t*>(data);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < size; ++i)
        h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
inline bool SeatsGood(const Entry& e) {
    for (int i = 0; i < kSeats; ++i)
        for (int k = 0; ((e.seats >> i) & 1u) && k < 12; ++k)
            if (!std::isfinite(e.seat[i][k]) || std::fabs(e.seat[i][k]) > 4.0f)
                return false;
    return e.seats < (1u << kSeats);
}
inline bool Good(const Entry& e) { return e.arms > kUnknown && e.arms < kArmsCount && e.foregrip <= 1 && Good(e.hold) && SeatsGood(e); }

inline std::vector<uint8_t> Write(const std::vector<Entry>& entries) {
    const size_t count = std::min<size_t>(entries.size(), kMost);
    std::vector<uint8_t> out(sizeof(Header) + count * sizeof(Entry));
    if (count)
        std::memcpy(out.data() + sizeof(Header), entries.data(), count * sizeof(Entry));
    Header h{};
    std::memcpy(h.magic, kMagic, sizeof(h.magic));
    h.version = kVersion, h.entryBytes = sizeof(Entry), h.count = static_cast<uint32_t>(count);
    h.sum = Sum(out.data() + sizeof(Header), count * sizeof(Entry));
    std::memcpy(out.data(), &h, sizeof(h));
    return out;
}
// The file's holds, those that are whole (a bent one alone is left out, counted in bad); null, or why nothing of the file is used.
inline const char* Read(const uint8_t* data, size_t size, std::vector<Entry>& out, int* bad = nullptr) {
    out.clear();
    if (bad)
        *bad = 0;
    Header h;
    if (size < sizeof(h))
        return size ? "cut short" : "empty";
    std::memcpy(&h, data, sizeof(h));
    if (std::memcmp(h.magic, kMagic, sizeof(kMagic)) != 0)
        return "not one of this mod's";
    if (h.version != kVersion || h.entryBytes != sizeof(Entry))
        return "another version's";
    if (h.count > static_cast<uint32_t>(kMost) || size != sizeof(h) + h.count * sizeof(Entry))
        return "not as long as it says";
    if (Sum(data + sizeof(h), size - sizeof(h)) != h.sum)
        return "damaged";
    for (uint32_t i = 0; i < h.count; ++i) {
        Entry e;
        std::memcpy(static_cast<void*>(&e), data + sizeof(h) + i * sizeof(Entry), sizeof(Entry));
        if (Good(e))
            out.push_back(e);
        else if (bad)
            ++*bad;
    }
    return nullptr;
}

// ---- The holds known, the last kept first ----
// The one learnt on these arms (never another arms'), with the foregrip as asked (-1: as it was last), else the gun's other on them; null: none.
inline const Entry* Find(const std::vector<Entry>& entries, uint32_t gun, int arms, int foregrip) {
    const Entry* other = nullptr;
    if (arms <= kUnknown)
        return nullptr;
    for (const Entry& e : entries)
        if (e.gun == gun && e.arms == arms) {
            if (foregrip < 0 || e.foregrip == foregrip)
                return &e;
            if (!other)
                other = &e;
        }
    return other;
}
// One learnt just now, put first: true when the file is to be written (new, or a bone more than kChanged off the one kept, or a seat it hadn't or more than
// kSeatChanged off). The rest is taken again every 1.5 s a gun is held, and the game's idle breathes: 1 to 7 mm from one to the next in the recordings (at
// 1.5 mm, 83 of 127 would have written the file again). What's kept is one whole picture of it, right wherever in that breath it's from.
constexpr float kChanged = 0.010f, kSeatChanged = 0.003f;  // m
inline bool Put(std::vector<Entry>& entries, const Entry& e) {
    const auto same = std::find_if(entries.begin(), entries.end(), [&](const Entry& o) { return o.gun == e.gun && o.arms == e.arms && o.foregrip == e.foregrip; });
    if (same == entries.end()) {
        if (entries.size() >= static_cast<size_t>(kMost))
            entries.pop_back();  // (the one longest not held)
        entries.insert(entries.begin(), e);
        return true;
    }
    Entry now = e;
    bool changed = Farthest(same->hold, e.hold) > kChanged;
    for (int i = 0; i < kSeats; ++i) {
        const bool was = (same->seats >> i) & 1u, is = (e.seats >> i) & 1u;
        if (was && !is)
            std::memcpy(now.seat[i], same->seat[i], sizeof(now.seat[i])), now.seats |= static_cast<uint8_t>(1u << i);
        else if (is && !was)
            changed = true;
        else if (is && was) {
            const float a[3] = {same->seat[i][3], same->seat[i][7], same->seat[i][11]}, b[3] = {e.seat[i][3], e.seat[i][7], e.seat[i][11]};
            changed = changed || Apart(a, b) > kSeatChanged;
        }
    }
    if (!changed)
        now = *same;  // (the one in the file: nothing to write)
    entries.erase(same);
    entries.insert(entries.begin(), now);
    return changed;
}

// ---- The word ----
// weapon.txt "firstrest 0/1", before the reader's lines are split (text null: no file), its line blanked so that no other word sees it.
inline bool ReadWord(char* text) {
    const auto word = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
    constexpr size_t kLength = 9;
    bool on = kOnByDefault;
    for (char* at = text; at && (at = std::strstr(at, "firstrest")) != nullptr;) {
        if ((at != text && word(at[-1])) || word(at[kLength])) {
            at += kLength;
            continue;
        }
        const char* p = at + kLength;
        while (*p == ' ' || *p == '\t')
            ++p;
        on = !(*p == '0' && !word(p[1]));
        while (at != text && at[-1] != '\n')
            --at;
        for (; *at && *at != '\n'; ++at)
            *at = ' ';
    }
    return on;
}

}  // namespace firstrest
