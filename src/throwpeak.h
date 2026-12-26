#pragma once
// What leaves the hand goes at the swing's own speed (2026-12-23). A magazine, a gun or a spent case let go of by a hand went at the speed the hand had in
// the very frame its grip opened (loose.cpp's ReleaseFrom). The fingers open late as often as not, the hand slowing already: what was thrown stopped short
// of where the swing was going. Now the fastest kWindow of the hand's last kBefore counts instead, while the hand is still in that swing.
//
// Never in the way of a reload: a hand that has stopped (under kStillSwinging of the swing's speed), or never was at a throw's speed (kThrow), lets go as
// before, so what's laid down or dropped falls where it's let go of. Never backwards: only a swing going the way the hand goes now, or, where it already
// comes back, the way the head looks.
//
// weapon.txt "throwpeak 0": as before, bit for bit; on with no line. The grenades have their own way of it (grenadeflight.h, grenades.txt "peak").
// Pure and header only: tools/grenadeflighttest.cpp runs it.

#include <atomic>
#include <cmath>
#include <cstring>

#include "weaponwords.h"

namespace throwpeak {

constexpr float kBefore = 0.08f;         // s before the let-go a swing may have been
constexpr float kWindow = 0.045f;        // s: the mean over this long (one frame's sensor noise is no swing)
constexpr float kThrow = 1.8f;           // m/s: a throw (grenade.h's throwSpeed)
constexpr float kStillSwinging = 0.45f;  // of the swing's speed the hand still has: under it, it has stopped, and lets go
constexpr float kMore = 1.08f;           // the swing this much faster than the hand now, or the let-go's own speed stays (as before)
constexpr int kKept = 48;

inline std::atomic<bool> g_on{true};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// weapon.txt's word, read by skin.cpp's ReadWeaponSelection: BeginWords before its lines, ReadWord for each, EndWords after (says a change).
inline bool g_read = true;  // (the reader's thread alone)
inline void BeginWords() { g_read = true; }
inline bool ReadWord(const char* line) {
    const char* at = weaponwords::WordAt(line, "throwpeak");
    if (!at)
        return false;
    while (*at && weaponwords::WordChar(*at))
        ++at;
    while (*at == ' ' || *at == '\t')
        ++at;
    g_read = *at != '0';
    return true;
}
template <class Say>
void EndWords(Say say) {
    if (g_read == On())
        return;
    g_on.store(g_read, std::memory_order_relaxed);
    say(g_read ? "a thrown magazine or gun leaves the hand at its swing's own speed, the fingers opening a little late or not (throwpeak 1)"
               : "a thrown magazine or gun leaves the hand at the speed the hand has as its grip opens, as before (throwpeak 0)");
}

// A hand's last frames as its controller's own sensors gave them (the room's axes): its grip point's speed (m/s) and its turn (rad/s).
struct Hand {
    struct At {
        float t = 0.0f, v[3] = {}, w[3] = {};
    };
    At ring[kKept];
    int count = 0, next = 0;
    float clock = 0.0f;
    void Add(float dt, const float v[3], const float w[3]) {
        clock += std::isfinite(dt) && dt > 0.0f ? (dt < 0.1f ? dt : 0.1f) : 0.0f;
        if (clock > 1000.0f) {  // (the clock kept fine through a long session)
            for (At& a : ring)
                a.t -= clock;
            clock = 0.0f;
        }
        At& a = ring[next];
        a.t = clock;
        std::memcpy(a.v, v, sizeof(a.v));
        std::memcpy(a.w, w, sizeof(a.w));
        next = (next + 1) % kKept;
        count = count < kKept ? count + 1 : kKept;
    }
    void Forget() { count = 0; }
    const At& Back(int k) const { return ring[((next - 1 - k) % kKept + kKept) % kKept]; }
};

inline float Dot(const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float a[3]) { return std::sqrt(Dot(a, a)); }

// The swing a thing let go of now leaves by: its middle lever from the hand's grip point (the room, as the hand is now), at speed v by the let-go's own
// frame. look: which way the head looks (the room; null or all zero: not known). True: out its speed and spin its turn; false: v as it is.
inline bool Swing(const Hand& h, const float lever[3], const float v[3], const float* look, float out[3], float spin[3]) {
    const float now = Length(v);
    if (h.count < 2 || !std::isfinite(now))
        return false;
    float best = 0.0f;
    const float newest = h.Back(0).t;
    for (int k = 0; k < h.count; ++k) {
        const float end = h.Back(k).t;
        if (newest - end > kBefore + 1e-4f)
            break;
        float s[3] = {}, w[3] = {};
        int n = 0;
        for (int j = k; j < h.count && end - h.Back(j).t <= kWindow + 1e-4f; ++j, ++n)
            for (int i = 0; i < 3; ++i) {
                const Hand::At& a = h.Back(j);
                const int p = (i + 1) % 3, q = (i + 2) % 3;
                s[i] += a.v[i] + a.w[p] * lever[q] - a.w[q] * lever[p];
                w[i] += a.w[i];
            }
        for (int i = 0; i < 3; ++i)
            s[i] /= static_cast<float>(n), w[i] /= static_cast<float>(n);
        const float speed = Length(s);
        // (The way: as the hand goes now, or, the hand on its way back, as the head looks.)
        const bool ways = Dot(s, v) >= 0.0f || (look && Dot(look, look) > 0.25f && Dot(s, look) > 0.0f && Dot(v, look) < 0.0f);
        if (std::isfinite(speed) && speed > best && ways) {
            best = speed;
            std::memcpy(out, s, sizeof(s));
            std::memcpy(spin, w, sizeof(w));
        }
    }
    return best >= kThrow && best > now * kMore && now >= best * kStillSwinging;
}

}  // namespace throwpeak
