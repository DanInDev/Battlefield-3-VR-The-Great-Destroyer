#pragma once
// Whole guns in other men's hands: weapon.txt "wholeguns 0/1" (on without a line) and "wholegunslog 0/1".
//
// The owner, 2026-12-22, in Comrades: "some of the shotguns that the enemies are holding are missing parts of their gun". Seen on film the same evening: an M1014 with its
// fore-end gone, a grey piece hanging 15 cm under the barrel and a shell in the air by the man's thumb.
//
// Why, by the game's own animation files (docs/research/men-guns.md): a gun's loose pieces (magazine, slide, trigger, handle) are bones, and a man's walking, aiming and
// firing clips say nothing of them. Two lists of the game's give them their places: AI_WeaponAssemblerChooser has a pose for 37 guns and the M4A1's for every other one,
// AI_WeaponPoseChooser the M16A4's for all but four. The M1014, the M249, the Type 88, the SCAR-H, the SMAW and every pistol have none of their own: their pieces stand
// where an M4A1's belong. It's so in the flat game too. Most scenes' clips are made with an M16A4 as well, whatever gun the man has in that scene.
//
// The cure: a draw of a gun not the player's (kDraws, by its numbers and both its buffers' sizes), its pieces' places on its own frame:
//   - each within kHome of its place: the gun is whole, nothing done (the cost for every gun that is: a table's look and a few products, AllWhole);
//   - where the M4A1's or the M16A4's belong (kForeign), or left at nothing (as the mesh has them, on no place at all: the M82A3's barrel and a small piece of the
//     SV-98 in those guns' own poses): put to their own places. One piece alone there with the others at home is one that moves, not that. A piece of the
//     same gun near its foreign place, moved by a clip made for that rifle, moves the same from its own place (Ride);
//   - all of them the same part of the way from one place to the other (a scene's clip easing into its own gun's pose): put home whole;
//   - anything else is a piece that really moves: as sent.
// A shell, the rounds and a magazine of a mesh of its own have draws with no frame in them: theirs is found by the same gun's other draws, this picture's or the one
// before's (Note, OfNotes).
// Through a scope (its own picture, scopeview.h) the same, while a gun in pieces is about in the eyes' pictures (InScope).
//   wholeguns 0: as the game sends them.
//   wholegunslog 1: once a second for each kind of gun in other men's hands: its draws, whole and in pieces, with what's furthest off (with "wholeguns 0" as well).
//
// Not here: Solomon's revolver (revolver.h, its own way), and the pieces several guns share (the bipod, the foregrip, the launchers under a barrel): their place is another
// one on each gun, and their draws don't say which.
//
// Pure (no game, no Direct3D): skin.cpp's DrawMansGun runs it. Test: tools/mengunstest.cpp.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <mutex>

#include "log.h"
#include "mengunrows.h"
#include "weaponwords.h"

namespace menguns {

// ---- Its words ----
constexpr int kDefault = 1;
inline std::atomic<int> g_mode{kDefault}, g_log{0};
inline int Mode() { return g_mode.load(std::memory_order_relaxed); }
inline bool Logs() { return g_log.load(std::memory_order_relaxed) != 0; }
struct Words {  // skin.cpp's ReadWeaponSelection: one call a line, one after the last; Words{}.Done() with no file
    int mode = kDefault, log = 0;
    bool Read(const char* line) {
        int n = 1;
        if (const char* l = weaponwords::WordAt(line, "wholegunslog")) {
            sscanf_s(l + 12, "%d", &n);
            log = n != 0;
        } else if (const char* w = weaponwords::WordAt(line, "wholeguns")) {
            sscanf_s(w + 9, "%d", &n);
            mode = n != 0;
        } else {
            return false;
        }
        return true;
    }
    void Done() const {
        if (g_mode.exchange(mode, std::memory_order_relaxed) != mode)
            Log("Men's guns: %s (weapon.txt wholeguns %d%s)",
                mode ? "a piece that stands where another gun's belongs put back on its own" : "drawn as the game sends them, their pieces wherever its clips have them", mode,
                mode == kDefault ? ", the default" : "");
        if (g_log.exchange(log, std::memory_order_relaxed) != log)
            Log("Men's guns: each kind in sight %s (weapon.txt wholegunslog %d)", log ? "told once a second" : "no longer told once a second", log);
    }
};

// ---- Whose a draw is ----
constexpr int kDrawCount = static_cast<int>(std::size(kDraws)), kGunCount = static_cast<int>(std::size(kGuns));
constexpr uint32_t Mixed(uint32_t count, uint32_t start) { return (count * 2654435761u ^ start * 2246822519u) >> 18; }  // 14 bits
struct Filter {  // nearly every draw there is ends at one bit of it
    uint32_t bit[512] = {};
    Filter() {
        for (const Draw& d : kDraws)
            bit[Mixed(d.count, d.start) >> 5] |= 1u << (Mixed(d.count, d.start) & 31u);
    }
    bool Has(uint32_t count, uint32_t start) const { return bit[Mixed(count, start) >> 5] >> (Mixed(count, start) & 31u) & 1u; }
};
inline const Filter g_filter;
// The first of kDraws with these numbers, -1 none. (More than one gun can have them: DrawOf tells by the sizes.)
inline int FirstOf(uint32_t count, uint32_t start) {
    if (!g_filter.Has(count, start))
        return -1;
    const Draw* d = std::lower_bound(std::begin(kDraws), std::end(kDraws), 0, [&](const Draw& a, int) { return a.count != count ? a.count < count : a.start < start; });
    return d != std::end(kDraws) && d->count == count && d->start == start ? static_cast<int>(d - kDraws) : -1;
}
inline bool SameNumbers(int i, int first) { return i >= 0 && i < kDrawCount && kDraws[i].count == kDraws[first].count && kDraws[i].start == kDraws[first].start; }
inline int DrawOf(int first, uint32_t ib, uint32_t vb) {
    for (int i = first; SameNumbers(i, first); ++i)
        if (kDraws[i].ib == ib && kDraws[i].vb == vb)
            return i;
    return -1;
}

// ---- Where its pieces are ----
constexpr uint8_t kFrame = 1;
constexpr float kHome = 0.01f;     // m from its place: at home
constexpr float kAt = 0.01f;       // ... from another gun's place: there
constexpr float kTeller = 0.03f;   // ... between the two: far enough apart to tell them by
constexpr float kNear = 0.12f;     // ... from another gun's place: moved by a clip made for that gun (a magazine carried off in a hand is further)
constexpr float kOffLine = 0.004f; // ... from where a piece is with every piece the same part of the way between the two
constexpr float kExact = 0.002f;  // ... from the other gun's place, every piece of the draw: there, though none is far enough to tell by
constexpr float kTogether = 0.03f; // how far apart on that way the pieces may be, of 1
constexpr int kRefs = 3;           // kForeign's two, and nothing at all
constexpr float kNothing[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
inline const float* Ref(int k, uint8_t bone) { return k < 2 && bone < 24 ? kForeign[k][bone] : kNothing; }
inline const char* RefName(int k) { return k == 0 ? "an M4A1's belong" : k == 1 ? "an M16A4's belong" : "nothing is"; }

inline const Piece* PieceOf(int gun, uint8_t bone) {
    const Gun& g = kGuns[gun];
    for (int i = g.first; i < g.first + g.pieces; ++i)
        if (kPieces[i].bone == bone)
            return &kPieces[i];
    return nullptr;
}
inline int FrameEntry(const Draw& d) {
    for (int k = 0; k < d.bones; ++k)
        if (d.bone[k] == kFrame)
            return k;
    return -1;
}
// Whether any gun's draw with these numbers (FirstOf) has its frame in it.
inline bool AnyFramed(int first) {
    for (int i = first; SameNumbers(i, first); ++i)
        if (FrameEntry(kDraws[i]) >= 0)
            return true;
    return false;
}
// A bone of an upload that can be a gun's: every number one, its axes one long and square to each other.
inline bool BoneFit(const float* m) {
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(m[i]))
            return false;
    for (int a = 0; a < 3; ++a)
        for (int b = a; b < 3; ++b)
            if (!(std::fabs(m[a] * m[b] + m[4 + a] * m[4 + b] + m[8 + a] * m[8 + b] - (a == b ? 1.0f : 0.0f)) < (a == b ? 0.04f : 0.02f)))
                return false;
    return true;
}
inline void Mul(const float* a, const float* b, float* out) {  // a after b
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[4 * i + j] = a[4 * i] * b[j] + a[4 * i + 1] * b[4 + j] + a[4 * i + 2] * b[8 + j] + (j == 3 ? a[4 * i + 3] : 0.0f);
    for (int i = 0; i < 12; ++i)
        out[i] = r[i];
}
inline void Back(const float* a, float* out) {  // the way back (turned and moved only)
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[4 * i + j] = a[4 * j + i];
        r[4 * i + 3] = -(a[i] * a[3] + a[4 + i] * a[7] + a[8 + i] * a[11]);
    }
    for (int i = 0; i < 12; ++i)
        out[i] = r[i];
}
inline void Put(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[4 * i] * p[0] + m[4 * i + 1] * p[1] + m[4 * i + 2] * p[2] + m[4 * i + 3];
}
inline float Apart(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
// A bone on the frame, the frame's far place taken off first (a level's kilometres leave a float a tenth of a millimetre).
inline void OnFrame(const float* frame, const float* bone, float* out) {
    float f[12], b[12];
    for (int i = 0; i < 12; ++i)
        f[i] = frame[i], b[i] = bone[i];
    for (int i = 3; i < 12; i += 4)
        b[i] = bone[i] - frame[i], f[i] = 0.0f;
    Back(f, f);
    Mul(f, b, out);
}
inline float TurnedApart(const float* a, const float* b) {  // the furthest any number of the one's turn is from the other's
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        if (i % 4 != 3 && !(std::fabs(a[i] - b[i]) <= most))
            most = std::fabs(a[i] - b[i]);
    return most;
}
inline bool TurnedAlike(const float* a, const float* b) { return TurnedApart(a, b) < 0.06f; }

struct Judged {
    enum class Is : uint8_t { kUnknown, kWhole, kForeign, kGliding, kMoving } is = Is::kUnknown;
    int ref = 0;            // kForeign, kGliding: whose places
    float way = 0.0f;       // kGliding: how far on the way there, of 1
    uint16_t home = 0;      // bit i: the palette's entry i put to its place
    uint16_t ride = 0;      // ... moved from its own place as it is from the other gun's
    float worst = 0.0f;     // m: the furthest from its place ...
    uint8_t worstBone = 0;  // ... and which
    bool others = false;    // ref 2: a piece besides the one its own pose leaves there is at nothing
    bool either = false;    // ref 0 or 1: these pieces' places are the same in both rifles' poses, so it may be the other's
    bool Loose() const { return (home | ride) != 0; }
};

// Whether these bones are a whole gun's for every draw with these numbers (FirstOf): as Judge finds it, by a few products and nothing asked of the device.
inline bool AllWhole(int first, const float* palette, size_t bytes) {
    for (int i = first; SameNumbers(i, first); ++i) {
        const Draw& d = kDraws[i];
        const int f = FrameEntry(d);
        if (f < 0 || bytes < 48u * d.bones)
            return false;
        const float* frame = palette + 12 * f;
        for (int k = 0; k < d.bones; ++k) {
            const Piece* piece = k == f ? nullptr : PieceOf(d.gun, d.bone[k]);
            if (!piece)
                continue;
            const float *m = palette + 12 * k, *p = piece->middle;
            float own[3], square = 0.0f;
            Put(piece->home, p, own);
            for (int c = 0; c < 12; c += 4) {  // (the far places taken off each other first, as OnFrame does)
                const float off = m[c] * p[0] + m[c + 1] * p[1] + m[c + 2] * p[2] + (m[c + 3] - frame[c + 3]) - (frame[c] * own[0] + frame[c + 1] * own[1] + frame[c + 2] * own[2]);
                square += off * off;
            }
            if (!(square <= kHome * kHome))
                return false;
        }
    }
    return true;
}
// A draw with its frame in it, by the bones bound for it (d.bones matrices).
inline Judged Judge(const Draw& d, const float* palette) {
    Judged j;
    const int f = FrameEntry(d);
    if (f < 0 || !BoneFit(palette + 12 * f))
        return j;
    struct At {
        int entry;
        const Piece* piece;
        float rel[12], now[3], own[3], away;
    } at[kMostBones];
    int n = 0;
    for (int k = 0; k < d.bones; ++k) {
        const Piece* piece = k == f ? nullptr : PieceOf(d.gun, d.bone[k]);
        if (!piece)
            continue;
        At& a = at[n];
        a.entry = k, a.piece = piece;
        OnFrame(palette + 12 * f, palette + 12 * k, a.rel);
        Put(a.rel, piece->middle, a.now);
        Put(piece->home, piece->middle, a.own);
        a.away = Apart(a.now, a.own);
        if (!std::isfinite(a.away))
            return j;
        if (a.away > j.worst)
            j.worst = a.away, j.worstBone = piece->bone;
        ++n;
    }
    if (!n)
        return j;
    j.is = Judged::Is::kWhole;
    if (j.worst <= kHome)
        return j;
    j.is = Judged::Is::kMoving;
    const auto either = [&](uint32_t bits) {  // whether the pieces of these entries stand at the same places in both rifles' poses
        for (int i = 0; i < n; ++i) {
            float one[3], two[3];
            Put(kForeign[0][at[i].piece->bone], at[i].piece->middle, one), Put(kForeign[1][at[i].piece->bone], at[i].piece->middle, two);
            if ((bits >> at[i].entry & 1u) && !(Apart(one, two) <= kAt))
                return false;
        }
        return true;
    };
    for (int r = 0; r < 2; ++r) {  // on the way there or back, or there, all together
        float least = 2.0f, furthest = -1.0f, sum = 0.0f, weight = 0.0f;
        int tellers = 0, off = 0;
        bool exact = true;
        for (int i = 0; i < n; ++i) {
            float other[3], along = 0.0f;
            Put(Ref(r, at[i].piece->bone), at[i].piece->middle, other);
            const float way = Apart(other, at[i].own);
            for (int c = 0; c < 3; ++c)
                along += (at[i].now[c] - at[i].own[c]) * (other[c] - at[i].own[c]);
            sum += along, weight += way * way;
            exact = exact && Apart(at[i].now, other) <= kExact && TurnedAlike(at[i].rel, Ref(r, at[i].piece->bone)), off += at[i].away > kHome;
            if (way >= kTeller)
                ++tellers, least = std::min(least, along / (way * way)), furthest = std::max(furthest, along / (way * way));
        }
        const float part = weight > 0.0f ? sum / weight : 0.0f;
        bool on = tellers >= 2 && furthest - least <= kTogether && part <= 1.05f;
        for (int i = 0; i < n && on; ++i) {
            float other[3], then[3];
            Put(Ref(r, at[i].piece->bone), at[i].piece->middle, other);
            for (int c = 0; c < 3; ++c)
                then[c] = at[i].own[c] + part * (other[c] - at[i].own[c]);
            on = Apart(at[i].now, then) <= kOffLine;
        }
        exact = exact && off >= 2;  // (one alone may be one that moves)
        if (on || exact) {
            j.is = exact || part > 0.97f ? Judged::Is::kForeign : Judged::Is::kGliding, j.ref = r, j.way = part;
            for (int i = 0; i < n; ++i)
                j.home |= 1u << at[i].entry;
            j.either = either(j.home);
            return j;
        }
    }
    int most = 0;
    for (int r = 0; r < kRefs; ++r) {
        uint16_t there = 0, near2 = 0, with = 0;
        bool leftThere = false, others = false;  // the piece this gun's own pose leaves at nothing, there; any other
        int stay = 0;  // pieces at home that would be elsewhere with that rifle's clip
        for (int i = 0; i < n; ++i) {
            const float* ref = Ref(r, at[i].piece->bone);
            float other[3];
            Put(ref, at[i].piece->middle, other);
            const float off = Apart(at[i].now, other);
            if (at[i].away <= kHome || Apart(other, at[i].own) < kTeller) {
                if (off <= kAt)
                    with |= 1u << i;  // (the two too near each other to tell by it: home with the others)
                stay += at[i].away <= kHome && Apart(other, at[i].own) >= kTeller;
                continue;
            }
            if (off <= kAt && TurnedAlike(at[i].rel, ref))
                there |= 1u << i, (at[i].piece->bone == kGuns[d.gun].left ? leftThere : others) = true;
            else if (r < 2 && off <= kNear)
                near2 |= 1u << i;
        }
        if (!there || (stay && !(there & (there - 1)) && !(r == 2 && leftThere)))
            continue;  // (one alone there and the others at home: a slide going back passes such a place too)
        // (Two rifles' places are the same for most pieces: whose says more is it.)
        uint16_t home = 0, ride = 0;
        for (int i = 0; i < n; ++i) {
            if ((there | with) >> i & 1u)
                home |= 1u << at[i].entry;
            else if (near2 >> i & 1u)
                ride |= 1u << at[i].entry;
        }
        const auto many = [](uint32_t bits) {
            int c = 0;
            for (; bits; bits &= bits - 1u)
                ++c;
            return c;
        };
        if (j.is != Judged::Is::kForeign || many(there) > most)
            j.is = Judged::Is::kForeign, j.ref = r, j.home = home, j.ride = ride, j.others = r == 2 && others, most = many(there);
    }
    j.either = j.is == Judged::Is::kForeign && j.ref < 2 && either(j.home | j.ride);
    return j;
}
// The pieces Judge found put to their places, in a copy of the bones; every other bone as sent.
inline void PutBack(const Draw& d, const Judged& j, float* palette) {
    const int f = FrameEntry(d);
    float frame[12];
    for (int i = 0; i < 12; ++i)
        frame[i] = palette[12 * f + i];
    for (int k = 0; k < d.bones; ++k) {
        const Piece* piece = (j.home | j.ride) >> k & 1u ? PieceOf(d.gun, d.bone[k]) : nullptr;
        if (!piece)
            continue;
        if (j.home >> k & 1u) {
            Mul(frame, piece->home, palette + 12 * k);
        } else {
            float rel[12], back[12];
            OnFrame(frame, palette + 12 * k, rel);
            Back(Ref(j.ref, piece->bone), back);
            Mul(back, rel, rel);          // how it's moved on the other gun's place ...
            Mul(piece->home, rel, rel);   // ... from its own
            Mul(frame, rel, palette + 12 * k);
        }
    }
}

// ---- The draws with no frame in them ----
constexpr uint32_t kAbout = 72;  // pictures
struct Note {
    float frame[12] = {};
    uint32_t picture = 0;
    int gun = -1;
    Judged::Is is = Judged::Is::kUnknown;
    int ref = 0;
    float way = 1.0f;
    bool others = false, either = false;  // (Judged's)
};
constexpr int kNotes = 48;
struct Notes {
    Note n[kNotes];
    int next = 0;
    void Add(int gun, const Judged& j, const float* frame, uint32_t picture) {
        Note* to = nullptr;
        for (Note& o : n)
            if (o.gun == gun && o.picture == picture && std::fabs(o.frame[3] - frame[3]) + std::fabs(o.frame[7] - frame[7]) + std::fabs(o.frame[11] - frame[11]) < 0.02f)
                to = &o;
        if (to && (to->is == Judged::Is::kForeign || to->is == Judged::Is::kGliding) && !j.Loose())
            return;  // (another draw of it told more: a far detail's has fewer pieces)
        if (!to)
            to = &n[next], next = (next + 1) % kNotes, to->others = false;
        for (int i = 0; i < 12; ++i)
            to->frame[i] = frame[i];
        to->others = j.others || (to->others && to->ref == j.ref);  // (one of its draws may have only the piece its own pose leaves)
        to->picture = picture, to->gun = gun, to->is = j.is, to->ref = j.ref, to->either = j.either, to->way = j.is == Judged::Is::kGliding ? j.way : 1.0f;
    }
};
// The pieces of a draw with no frame put to their places by the same gun's other draws: true, and `palette` changed; false, as sent. Every one of them is of one gun.
inline bool OfNotes(const Notes& notes, const Draw& d, uint32_t picture, float* palette) {
    int k0 = -1;
    const Piece* piece = nullptr;
    for (int k = 0; k < d.bones && !piece; ++k)
        piece = PieceOf(d.gun, d.bone[k]), k0 = k;
    if (!piece || !BoneFit(palette + 12 * k0))
        return false;
    const Note* best = nullptr;
    int whose = 0;  // of the best: the rifle's, one of the two where its other pieces fit both
    float nearest = 1.0e9f, least = 1.0e9f, L[12];
    const auto between = [](const Piece& p, const Note& o, int r, float* out) {  // where such a piece stands on a gun found so (one its own pose leaves at nothing: that piece alone)
        const bool home = o.is == Judged::Is::kWhole || o.is == Judged::Is::kMoving || (r == 2 && !o.others && p.bone != kGuns[o.gun].left);
        const float* ref = home ? p.home : Ref(r, p.bone);
        for (int i = 0; i < 12; ++i)
            out[i] = i % 4 == 3 ? p.home[i] + (ref[i] - p.home[i]) * o.way : o.way > 0.5f ? ref[i] : p.home[i];
    };
    for (int age = 0; age < 2 && !best; ++age)
        for (const Note& o : notes.n) {
            if (o.gun != d.gun || o.picture != picture - age)
                continue;
            float rel[12], now[3], then[3];
            OnFrame(o.frame, palette + 12 * k0, rel);
            Put(rel, piece->middle, now);
            for (int other = 0; other < (o.either ? 2 : 1); ++other) {
                const int r = other ? 1 - o.ref : o.ref;
                between(*piece, o, r, L);
                Put(L, piece->middle, then);
                const float off = Apart(now, then), all = off + (o.either ? 0.2f * TurnedApart(rel, L) : 0.0f);  // (how it's turned tells the two apart with the man on the move too)
                if (all < least)
                    least = all, nearest = off, best = &o, whose = r;
            }
        }
    if (!best || !(nearest <= (best->picture == picture ? kNear : 0.25f)) || (best->is != Judged::Is::kForeign && best->is != Judged::Is::kGliding))
        return false;
    bool any = false;
    for (int k = 0; k < d.bones; ++k)
        if (const Piece* p = PieceOf(d.gun, d.bone[k])) {
            float mid[3], own[3], back[12], rel[12];
            between(*p, *best, whose, L);
            Put(L, p->middle, mid), Put(p->home, p->middle, own);
            if (Apart(mid, own) <= 0.002f)
                continue;
            Back(L, back);
            Mul(back, p->home, rel);
            Mul(palette + 12 * k, rel, palette + 12 * k);  // (from where it is itself: no other picture's frame in it)
            any = true;
        }
    return any;
}

// ---- What's known from picture to picture ----
constexpr uint32_t kNever = 0x80000000u;
struct Seen {
    std::atomic<uint32_t> looseIn[kGunCount];  // the picture each kind was last found loose in
    std::atomic<uint32_t> anyIn{kNever}, anyFrom{0};
    std::atomic<uint32_t> deepIn{kNever}, deepFrom{0};
    Seen() {
        for (auto& l : looseIn)
            l.store(kNever, std::memory_order_relaxed);
    }
};
inline Seen g_seen;
inline bool Lately(const std::atomic<uint32_t>& in, uint32_t picture) { return picture - in.load(std::memory_order_relaxed) <= kAbout; }
// A gun of this kind found in pieces in this picture.
inline void Found(int gun, uint32_t picture) {
    g_seen.looseIn[gun].store(picture, std::memory_order_relaxed);
    if (picture - g_seen.anyIn.exchange(picture, std::memory_order_relaxed) > kAbout)
        g_seen.anyFrom.store(picture, std::memory_order_relaxed);
}
// Whether the bones of the picture through a scope are kept too: while a gun in pieces is about, from the picture after it was found on.
inline bool InScope(uint32_t picture) { return Mode() && Lately(g_seen.anyIn, picture) && g_seen.anyFrom.load(std::memory_order_relaxed) != picture; }
// Whether a gun with such a draw (FirstOf) was lately found in pieces.
inline bool AnyLoose(int first, uint32_t picture) {
    for (int i = first; SameNumbers(i, first); ++i)
        if (Lately(g_seen.looseIn[kDraws[i].gun], picture))
            return true;
    return false;
}
// How much of a bones' upload is kept (skin.cpp's HandleUpload): the first six bones as ever, every one a gun can have while a gun with more is about (a machine gun's).
constexpr int kAsEver = 6;
inline bool HasMore(int gun) {
    static const struct All {
        bool more[kGunCount] = {};
        All() {
            for (const Draw& d : kDraws)
                more[d.gun] = more[d.gun] || d.bones > kAsEver;
        }
    } s_all;
    return s_all.more[gun];
}
inline uint32_t Kept(uint32_t picture, uint32_t asEver) {
    constexpr uint32_t kAll = kMostBones * 48;
    return Lately(g_seen.deepIn, picture) && kAll > asEver ? kAll : asEver;
}
// Whether such a gun's bones are all there: asks for them, true from the picture after on (a picture's passes and both its eyes all or none).
inline bool AllBones(uint32_t picture) {
    if (picture - g_seen.deepIn.exchange(picture, std::memory_order_relaxed) > kAbout)
        g_seen.deepFrom.store(picture, std::memory_order_relaxed);
    return g_seen.deepFrom.load(std::memory_order_relaxed) != picture;
}

// A draw (FirstOf) of a gun that's whole, and none of its kind lately in pieces: nothing more to ask of it. (A machine gun's bones go on being kept.)
inline bool DoneWith(int first, const float* palette, size_t bytes, uint32_t picture) {
    if (AnyLoose(first, picture) || !AllWhole(first, palette, bytes))
        return false;
    for (int i = first; SameNumbers(i, first); ++i)
        if (HasMore(kDraws[i].gun)) {
            AllBones(picture);
            break;
        }
    return true;
}

// ---- Its lines ----
inline const char* BoneName(uint8_t bone) {
    switch (bone) {
    case 2: return "bolt, handle or cover";
    case 3: return "trigger";
    case 4: return "slide or fore-end";
    case 5: case 6: return "grenade";
    case 7: return "magazine or shell";
    case 8: return "rounds";
    case 9: case 10: case 11: return "loose part";
    case 12: case 13: case 14: case 15: case 16: return "belt";
    case 17: case 18: case 19: return "bipod";
    default: return "further part";
    }
}
struct Told {  // one a kind of gun
    unsigned long long looseAt = 0, window = 0;
    uint32_t draws = 0, whole = 0, loose = 0, moving = 0, unknown = 0;
    float worst = 0.0f;
    uint8_t worstBone = 0;
};
constexpr unsigned long long kGone = 60000;
inline std::mutex g_mutex;  // (draws come on more than one thread; only a gun found loose, or one told of, takes it)
inline Notes g_notes;
inline Told g_told[kGunCount];
// A draw judged: true with its line, if it's one to say (the first loose one of its kind, and again once none was for a minute; with the log, once a second each kind).
inline bool Tell(Told& t, const Draw& d, const Judged& j, bool put, bool log, float away, unsigned long long now, char* line, size_t size) {
    if (j.Loose()) {
        const bool first = !t.looseAt || now - t.looseAt > kGone;
        t.looseAt = now;
        if (first) {
            std::snprintf(line, size, "Men's guns: the %s in another man's hands %.1f m away in pieces (LOD %d, %u from %u): they stand where %s, the %s %.0f cm from its place: %s", kGuns[d.gun].name, away,
                          d.lod, d.count, d.start, RefName(j.ref), BoneName(j.worstBone), j.worst * 100.0f, put ? "put back on it (weapon.txt wholeguns 1)" : "left so (weapon.txt wholeguns 0)");
            return true;
        }
    }
    if (!log)
        return false;
    ++t.draws;
    t.whole += j.is == Judged::Is::kWhole, t.moving += j.is == Judged::Is::kMoving, t.unknown += j.is == Judged::Is::kUnknown, t.loose += j.Loose();
    if (j.worst > t.worst)
        t.worst = j.worst, t.worstBone = j.worstBone;
    if (now - t.window < 1000)
        return false;
    std::snprintf(line, size, "Men's guns: the %s (LOD %d, %.1f m away): %u draws since the last line, %u whole, %u in pieces%s, %u with a piece that moves, %u with no bones known; furthest from its place: %s %.1f cm",
                  kGuns[d.gun].name, d.lod, away, t.draws, t.whole, t.loose, t.loose ? put ? " and put back" : " and left so" : "", t.moving, t.unknown, t.worst > 0.0f ? BoneName(t.worstBone) : "none",
                  t.worst * 100.0f);
    const unsigned long long looseAt = t.looseAt;
    t = Told{}, t.looseAt = looseAt, t.window = now;
    return true;
}

}  // namespace menguns
