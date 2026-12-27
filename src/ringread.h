#pragma once
// weapon.txt "turretring 1" (turretwords.h): where the gun's ring really stands, read from the game (docs/research/mounted_gun.md 20.11).
//
// The ring sits on the tank's main turret, and that turret turns whenever its own gunner wants it to: all of Thunder Run's highway. Its turn was worked out from the game's camera,
// whose lean along its own right can't be told from that turn over two parts of the circle: there the ring was taken for up to 35 cm from where it was, the player's eye and hands
// with it, and once in a swing for a scene that throws the gun out of both hands (2026-12-23). The game itself knows: it keeps every part of a vehicle in one list.
//
//   [vehicle + 0x1C] -> 16 bytes: the vehicle, ..., in byte 6 how many parts there are (n)
//   n times 16 bytes:   the part's own object, its seat's, a call, and four bytes: the second its parent's number (0xFF: none), the third how many parts hang below it
//   n places:           each part's on its parent (16 floats: three axes and a place, a row each)
//   the vehicle's place in the world, then n places in the world, each the part's own place times its parent's
//
// (Read in the running game with the jet's 158 parts at 200 m a second: every one of them so, to the centimetre.) The turret and the ring are found in it by where the game's
// files have them (roofgun::kMounts): no number of a part is written down here.
//
// And the gun itself, the part on the ring that goes up and down: which way it points. That is taken from the game's camera on it, but a blast right beside the tank (a hit, or a shot of
// its own cannon) shakes that camera by up to 8 degrees while the gun stands still: his gloves were moved off the handles by up to 9 cm for a quarter of a second and more, the gun was
// sent after its own shaken picture, and once a count was learned 41 % too high by it (2026-12-23, Thunder Run). Then it's this part that is believed (roofgun.h's BuildStep).
//
// A gun whose ring stands on the vehicle itself has no such turret (the Humvee's, the truck's), and what of its parts is the gun isn't told by places alone: a holder that turns with it and
// never tips may stand at the very same point. So every part that stands on the pivot's circle round the ring is watched beside the game's camera on the gun: the gun's own is the one that
// points where that camera points while the gun is tipped and rests (Asked, Watch). Till one has, the camera alone is believed, as before. (2026-12-23, Uprising's Humvee: nothing was read
// there at all, and a blast had the gun 8 degrees up and down in his hands.)
//
// Pure: roofrun.cpp reads, tools/roofguntest.cpp tests.

#include <cmath>
#include <cstdint>

namespace ringread {

constexpr int kPartsMost = 255;
constexpr uint32_t kHead = 0x10, kEntry = 0x10, kPlace = 0x40;
constexpr uint32_t OwnAt(int n, int part) { return kHead + kEntry * static_cast<uint32_t>(n) + kPlace * static_cast<uint32_t>(part); }
constexpr uint32_t WorldAt(int n, int part) { return kHead + (kEntry + kPlace) * static_cast<uint32_t>(n) + kPlace * static_cast<uint32_t>(part + 1); }
constexpr float kSame = 0.02f;  // m: a part stands where the files have it, to this

struct Found {
    int turret = -1, ring = -1, gun = -1;
};
inline int ParentOf(const uint8_t* entries, int part) { return entries[kEntry * part + 13]; }
// A part's place in the space of the part (or the vehicle, until 0xFF) `under`: false where the list doesn't lead there.
inline bool PlaceUnder(int n, const uint8_t* entries, const float* own, int part, int under, float at[3]) {
    const float* m = own + 16 * part;
    for (int i = 0; i < 3; ++i)
        at[i] = m[12 + i];
    int p = ParentOf(entries, part);
    for (int steps = 0; p != under; ++steps) {
        if (p < 0 || p >= n || steps > 32)
            return false;
        const float* q = own + 16 * p;
        const float x = at[0], y = at[1], z = at[2];
        for (int i = 0; i < 3; ++i)
            at[i] = x * q[i] + y * q[4 + i] + z * q[8 + i] + q[12 + i];
        p = ParentOf(entries, p);
    }
    return std::isfinite(at[0] + at[1] + at[2]);
}
inline bool Near(const float at[3], const float is[3]) {
    return std::fabs(at[0] - is[0]) < kSame && std::fabs(at[1] - is[1]) < kSame && std::fabs(at[2] - is[2]) < kSame;
}
// The turret's part and the ring's below it. turretAt: the turret's axis in the vehicle; ringOn: the ring from it, the turret straight ahead (metres, the files' own numbers).
// gunOn: the gun's pivot from the ring's axis (mountgun's row; null: not asked for): the ring's own child there.
inline Found Find(int n, const uint8_t* entries, const float* own, const float turretAt[3], const float ringOn[3], const float* gunOn = nullptr) {
    Found f;
    float at[3];
    for (int i = 0; i < n; ++i) {
        if (!PlaceUnder(n, entries, own, i, 0xFF, at) || !Near(at, turretAt))
            continue;
        for (int k = i + 1; k < n; ++k)  // (a part comes after its parent)
            if (PlaceUnder(n, entries, own, k, i, at) && Near(at, ringOn)) {
                f.turret = i, f.ring = k;
                for (int g = k + 1; g < n && gunOn && f.gun < 0; ++g)
                    if (ParentOf(entries, g) == k && PlaceUnder(n, entries, own, g, k, at) && Near(at, gunOn))
                        f.gun = g;
                return f;
            }
    }
    return f;
}

// ---- A gun with no turret under it ----
constexpr int kAsked = 8;
constexpr float kRest = 0.05f;    // degrees the camera turned since the build before, at most: at rest, so list and camera are of one moment whichever is a build older
constexpr float kTipped = 2.0f;   // ... the gun up or down from the vehicle's level, at least
constexpr float kAgree = 0.3f;    // ... a part points where the camera does
constexpr int kSure = 24;         // builds
constexpr int kWatched = 720;     // ... of them with none sure: it's none of these
struct Asked {
    int part[kAsked] = {};
    int count = 0;
    int with[kAsked] = {}, against[kAsked] = {};
    int told = -1;       // the gun's, an index into part
    bool none = false;
    int watched = 0;
    bool have = false;
    float camera[3] = {};
};
// The parts that stand on the pivot's circle round the ring's axis (ringAt: the vehicle's space, gunOn: the pivot from it), whichever way the gun has turned by now.
inline int AskOnCircle(int n, const uint8_t* entries, const float* own, const float ringAt[3], const float gunOn[3], Asked& a) {
    a = Asked{};
    const float radius = std::sqrt(gunOn[0] * gunOn[0] + gunOn[2] * gunOn[2]);
    for (int i = 0; i < n && a.count < kAsked; ++i) {
        float at[3];
        if (!PlaceUnder(n, entries, own, i, 0xFF, at))
            continue;
        const float x = at[0] - ringAt[0], z = at[2] - ringAt[2];
        if (std::fabs(std::sqrt(x * x + z * z) - radius) < kSame && std::fabs(at[1] - ringAt[1] - gunOn[1]) < kSame)
            a.part[a.count++] = i;
    }
    return a.count;
}
inline float Between(const float* a, const float* b) {  // degrees
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]}, half = 0.5f * std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return 2.0f * std::asin(half < 1.0f ? half : 1.0f) * 57.29578f;
}
// One build: which way each of them points, which way the game's camera on the gun does, the vehicle's up (unit, the world's). True: the gun's own is told now.
inline bool Watch(Asked& a, const float (*ahead)[3], const float camera[3], const float up[3]) {
    if (a.told >= 0 || a.none || !a.count)
        return false;
    const float moved = a.have ? Between(camera, a.camera) : 180.0f;
    for (int i = 0; i < 3; ++i)
        a.camera[i] = camera[i];
    a.have = true;
    const float sine = camera[0] * up[0] + camera[1] * up[1] + camera[2] * up[2];
    if (!(moved <= kRest) || !(std::fabs(sine) > kTipped / 57.29578f))
        return false;
    ++a.watched;
    for (int i = 0; i < a.count; ++i)
        ++(Between(ahead[i], camera) < kAgree ? a.with : a.against)[i];
    for (int i = 0; i < a.count; ++i)
        if (a.with[i] >= kSure && a.against[i] * 8 < a.with[i]) {
            a.told = i;
            return true;
        }
    a.none = a.watched >= kWatched;
    return false;
}
// What was told in another game of the same vehicle (partsThen, partThen): believed at once where its list is as long now and that very part stands on the gun's circle. Anywhere else the
// gun's own is told anew, as above.
inline bool AsTold(const Asked& a, int parts, int partsThen, int partThen) {
    bool on = false;
    for (int i = 0; i < a.count; ++i)
        on = on || a.part[i] == partThen;
    return on && partsThen > 0 && parts == partsThen;
}

}  // namespace ringread
