#include "loosethingsrun.h"

#include <windows.h>

#include <cmath>
#include <cstring>

#include "camera.h"
#include "gamebuild.h"
#include "log.h"
#include "toygrabrun.h"

namespace {

// The game's DynamicPhysicsEntity (docs/research/loosegrab.md 3): its vtable; +0x60 and +0x70 its shape's own box; +0xA0 its Havok body, whose place is four
// times four numbers at +0xF0, how it's moved at +0xE8 (4 put where the game wants it, 5 fixed, below them by the physics) and one over its weight at +0x1AC.
constexpr gamebuild::Va kMovingVtable = 0x020841B8;
constexpr uint32_t kBoxAt = 0x60, kBodyAt = 0xA0, kPlaceAt = 0xF0, kMotionAt = 0xE8, kLightnessAt = 0x1AC;

loosethings::Known g_known;
bool g_any = false;
uint32_t g_said[16] = {};
int g_saidNext = 0;

bool Pointer(uint32_t p) { return p >= 0x10000 && p < 0xFFFF0000u && p % 4 == 0; }

// Its box and its place now. False: it isn't there any more, or not one of these.
bool Read(uint32_t entity, loosethings::Thing& t, uint32_t& body) {
    uint32_t vtable = 0;
    float box[8];
    if (!Pointer(entity) || !camera::SafeRead(entity, &vtable, sizeof(vtable)) || vtable != kMovingVtable || !camera::SafeRead(entity + kBoxAt, box, sizeof(box)) ||
        !camera::SafeRead(entity + kBodyAt, &body, sizeof(body)) || !Pointer(body) || !camera::SafeRead(body + kPlaceAt, t.pose, sizeof(t.pose)))
        return false;
    std::memcpy(t.low, box, sizeof(t.low));
    std::memcpy(t.high, box + 4, sizeof(t.high));
    return loosethings::Small(t.low, t.high) && loosethings::Placed(t.pose);
}
void Say(const loosethings::Thing& t, uint32_t body, int material) {
    for (uint32_t s : g_said)
        if (s == t.entity)
            return;
    g_said[g_saidNext++ % 16] = t.entity;
    uint8_t motion = 0;
    float lightness = 0.0f;
    camera::SafeRead(body + kMotionAt, &motion, sizeof(motion));
    camera::SafeRead(body + kLightnessAt, &lightness, sizeof(lightness));
    char weight[48] = "no weight of its own";
    if (std::isfinite(lightness) && lightness > 1e-6f)
        std::snprintf(weight, sizeof(weight), "%.1f kg", 1.0 / static_cast<double>(lightness));
    Log("Loose grab: a hand by a small thing the game moves (%.0f x %.0f x %.0f cm, material %d, at (%.2f %.2f %.2f), its body here moved by way %u, %s): no palm is laid on it",
        static_cast<double>((t.high[0] - t.low[0]) * 100.0f), static_cast<double>((t.high[1] - t.low[1]) * 100.0f), static_cast<double>((t.high[2] - t.low[2]) * 100.0f), material,
        static_cast<double>(t.pose[12]), static_cast<double>(t.pose[13]), static_cast<double>(t.pose[14]), motion, weight);
}

}  // namespace

namespace loosethingsrun {

void Answered(const ground::FanAnswer& a) {
    if (!toygrabrun::Things())
        return;
    for (int i = 0; i < a.n && i < ground::kFanMost; ++i) {
        const ground::SweepHit& h = a.hit[i];
        if (a.lost[i] || !h.hit || h.what != ground::kMoving || !h.entity)
            continue;
        loosethings::Thing& t = g_known.For(h.entity);
        if (t.entity == h.entity && t.at == a.at)
            continue;  // (another of the same fan's)
        loosethings::Thing now;
        uint32_t body = 0;
        if (t.entity == h.entity)
            now = t;
        now.entity = h.entity, now.at = a.at;
        if (!Read(h.entity, now, body)) {
            if (t.entity == h.entity)
                t.entity = 0;
            continue;
        }
        if (t.entity == h.entity)
            std::memcpy(now.pose, t.pose, sizeof(now.pose));  // (as of the last picture: what a hand knows of it is so too, and Near takes both on)
        else
            now.Keep(a.at);
        t = now;
        g_any = true;
        Say(t, body, h.material);
    }
}

const loosethings::Known* Near(unsigned long long now) {
    if (!g_any)
        return nullptr;
    g_any = false;
    const bool on = toygrabrun::Things();
    for (loosethings::Thing& t : g_known.of) {
        uint32_t body = 0;
        if (t.entity && (!on || now > t.at + loosethings::kLasts || !Read(t.entity, t, body)))
            t.entity = 0;
        if (t.entity)
            t.Keep(now);
        g_any = g_any || t.entity;
    }
    return g_any ? &g_known : nullptr;
}

const ground::SweepHit& Now(const ground::SweepHit& h, unsigned long long at, ground::SweepHit& moved) {
    if (!g_any || !h.hit || h.what != ground::kMoving || !h.entity)
        return h;
    moved = h;
    return loosethings::Later(&g_known, h.entity, at, moved.point, moved.normal) ? moved : h;
}

}  // namespace loosethingsrun
