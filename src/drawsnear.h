#pragma once
// weapon.txt "drawsnear 1 [METRES]" (off with no line): the draws of the people and things near the eyes in a scripted picture, in the log, whosever they are
// ("drawscan" has the player's own alone): what somebody holds before the face, by which numbers, through which call, in which eye, and what the mod did with it.
//
// Listed: every indexed draw with a bones' block bound for it (so nothing rigid without one), the game's scripted camera on, one of its kept bones' frames within
// METRES of the game's own eye (2.5 with no number: a frame stands where the MESH'S origin comes by that bone, a body's at the feet, a gun's at the gun), or the
// player's own. A line for each kind as it's first met, and again whenever what's done with it or the eyes it's drawn for change, once a second at most:
//   "Draws near: 7032 from 0 (base 0), DrawIndexed, stencil 0, view 4320 x 2160, buffers 34044 and 173616 bytes, frames 0.41 m from the eye: left eye 72 not as sent, right eye 72 ..."
// The two sizes name the mesh (the game binds its files' own). A shadow's draws, before both eyes', count as the left eye's: its view tells them. Five seconds with none near: all of them anew.
//
// Pure (no game, no Direct3D): skin.cpp's NearDraw runs it; tools/drawsneartest.cpp.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>

#include "log.h"
#include "weaponwords.h"

namespace drawsnear {

constexpr float kReach = 2.5f, kReachMost = 50.0f;
inline std::atomic<float> g_reach{0.0f};  // m, 0: off
inline float Reach() { return g_reach.load(std::memory_order_relaxed); }
inline bool On() { return Reach() > 0.0f; }

struct Words {  // skin.cpp's ReadWeaponSelection: one call a line, one after the last; Words{}.Done() with no file
    float reach = 0.0f;
    bool Read(const char* line) {
        const char* w = weaponwords::WordAt(line, "drawsnear");
        if (!w)
            return false;
        int on = 1;
        float metres = kReach;
        sscanf_s(w + 9, "%d %f", &on, &metres);
        reach = on ? std::isfinite(metres) && metres > 0.0f ? std::min(metres, kReachMost) : kReach : 0.0f;
        return true;
    }
    void Done() const {
        if (g_reach.exchange(reach, std::memory_order_relaxed) == reach)
            return;
        if (reach > 0.0f)
            Log("Draws near: every draw with bones within %.1f m of the eyes listed while the game's scripted camera is on (weapon.txt drawsnear)", reach);
        else
            Log("Draws near: no longer listed");
    }
};

// What became of a draw: drawn as the game sent it; placed on the player's hands; neither (left out, cut down, or drawn another way of the mod's); drawn instanced
// (what the mod does with those isn't followed).
enum Did : int { kAsSent, kPlaced, kChanged, kInstanced, kDids };
constexpr const char* kDidWords[kDids] = {"as sent", "placed on the hands", "not as sent (left out, cut down or changed)", "by DrawIndexedInstanced"};
struct Draw {
    uint32_t count = 0, start = 0;
    int base = 0;
    uint32_t ib = 0, vb = 0;  // its buffers' sizes in bytes
    uint32_t stencil = 0, wide = 0, high = 0;  // ... and its viewport (a shadow's own is square)
    bool own = false, instanced = false;
    bool operator==(const Draw&) const = default;
};
struct Row {
    Draw draw;
    float nearest = 0.0f;
    uint32_t n[3][kDids] = {};  // since the last look: by eye (none known, left, right) and by what became of it
    uint32_t told = 0;          // which of those were there when it was last said
};
constexpr int kRows = 192;
constexpr unsigned long long kWindow = 1000, kGone = 5000;
struct List {
    Row row[kRows];
    int rows = 0;
    uint32_t lost = 0;  // draws of kinds there was no room for
    unsigned long long last = 0, window = 0;
};

// How near the nearest of a block's bones is (m; infinity: none that is one).
inline float Nearest(const float* bones, int count, const float* eye) {
    float best = INFINITY;
    for (int k = 0; k < count; ++k) {
        const float* m = bones + 12 * k;
        if (m[0] == 0.0f && m[1] == 0.0f && m[2] == 0.0f)
            continue;  // (an entry of nothing)
        const float x = m[3] - eye[0], y = m[7] - eye[1], z = m[11] - eye[2], d = std::sqrt(x * x + y * y + z * z);
        if (d < best)
            best = d;
    }
    return best;
}

inline void Note(List& l, const Draw& d, int eye, Did did, float nearest, unsigned long long now) {
    if (l.last && now - l.last > kGone)
        l.rows = 0, l.lost = 0, l.last = 0;
    if (!l.last)
        l.window = now;
    l.last = now;
    Row* r = std::find_if(l.row, l.row + l.rows, [&](const Row& x) { return x.draw == d; });
    if (r == l.row + l.rows) {
        if (l.rows == kRows) {
            ++l.lost;
            return;
        }
        ++l.rows, *r = Row{}, r->draw = d, r->nearest = nearest;
    }
    r->nearest = std::min(r->nearest, nearest);
    ++r->n[std::clamp(eye + 1, 0, 2)][did];
}
inline bool Due(const List& l, unsigned long long now) { return l.last && now - l.window >= kWindow; }
// The window's lines, one after another (say(line)): the kinds new or with something else become of them.
template <class Say>
void Tell(List& l, unsigned long long now, Say&& say) {
    for (Row* r = l.row; r < l.row + l.rows; ++r) {
        uint32_t is = 0;
        for (int e = 0; e < 3; ++e)
            for (int k = 0; k < kDids; ++k)
                is |= r->n[e][k] ? 1u << (e * kDids + k) : 0u;
        if (is && is != r->told) {
            char line[640];
            const Draw& d = r->draw;
            char where[48] = "the player's own";
            if (!d.own)
                std::snprintf(where, sizeof(where), "frames %.2f m from the eye", r->nearest);
            int at = std::snprintf(line, sizeof(line), "Draws near: %u from %u (base %d), %s, stencil %u, view %u x %u, buffers %u and %u bytes, %s:", d.count, d.start, d.base,
                                   d.instanced ? "DrawIndexedInstanced" : "DrawIndexed", d.stencil, d.wide, d.high, d.ib, d.vb, where);
            constexpr const char* kEyes[3] = {"no eye known", "left eye", "right eye"};
            bool first = true;
            for (const int e : {1, 2, 0})
                for (int k = 0; k < kDids; ++k)
                    if (r->n[e][k] && at > 0 && at < static_cast<int>(sizeof(line)))
                        at += std::snprintf(line + at, sizeof(line) - at, "%s %s %u %s", first ? "" : ",", kEyes[e], r->n[e][k], kDidWords[k]), first = false;
            say(line);
            r->told = is;
        }
        for (auto& e : r->n)
            for (uint32_t& k : e)
                k = 0;
    }
    if (l.lost) {
        char line[96];
        std::snprintf(line, sizeof(line), "Draws near: %u more draws of kinds there was no room for", l.lost);
        say(line);
        l.lost = 0;
    }
    l.window = now;
}

inline std::mutex g_mutex;
inline List g_list;

}  // namespace drawsnear
