#include "stockrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

#include "log.h"
#include "pouch.h"
#include "stockhold.h"

namespace stockrun {
namespace {

std::atomic<bool> g_any{stockhold::kOnByDefault};  // the word on, or its weight still going out
std::mutex g_mutex;                                // the words
stockhold::Words g_words;

// hands::Update's thread alone:
stockhold::State g_state;
float g_climb = 1.0f;
ULONGLONG g_at = 0;           // the last Steady
ULONGLONG g_since = 0;        // the butt at the shoulder since
ULONGLONG g_awaySince = 0;    // held in both hands and not at it since (0: not)
ULONGLONG g_saidAway = 0, g_saidIn = 0, g_saidOut = 0, g_saidLog = 0;
bool g_saidTook = false;      // the last "at the shoulder" was said (its end is too)
uint32_t g_saidNone = 0;      // the gun last said to have no stock
struct Tally {
    float most = 0.0f;        // the most it turned the gun (degrees)
    double off = 0.0;         // the point off the butt, squared (m)
    int frames = 0, both = 0;
} g_tally, g_second;

void Add(Tally& t, const stockhold::Out& o, bool two) {
    t.most = std::fmax(t.most, o.degrees);
    ++t.frames;
    if (two) {
        ++t.both;
        t.off += stockhold::Dot(g_state.off, g_state.off);
    }
}
float ShakeMm(const Tally& t) {
    return t.both ? static_cast<float>(std::sqrt(t.off / t.both)) * 1000.0f : 0.0f;
}

}  // namespace

void ReadWords(char* text) {
    const stockhold::Words w = stockhold::TakeLines(text);
    bool changed = false;
    {
        std::lock_guard lock(g_mutex);
        changed = w.on != g_words.on || w.strength != g_words.strength || w.climb != g_words.climb || w.reach != g_words.reach;
        g_words = w;
    }
    if (w.on)
        g_any.store(true, std::memory_order_relaxed);  // (off: Steady lets its weight go first)
    if (changed)
        Log("Stock: %s (weapon.txt stockhold): strength %.2f, the recoil's climb x%.2f, the butt within %.0f cm of the shoulder's line (off it at %.0f)",
            w.on ? "on, the butt at the shoulder steadies a gun held in both hands" : "off", w.strength, w.climb, w.reach * 100.0f,
            (w.reach + stockhold::kLeaveMore) * 100.0f);
}

steer::Output Steady(const steer::Output& s, const steer::Input& in, const Gun& gun) {
    if (!g_any.load(std::memory_order_relaxed))
        return s;
    stockhold::Words w;
    {
        std::lock_guard lock(g_mutex);
        w = g_words;
    }
    const ULONGLONG now = GetTickCount64();
    if (now - g_at > 500) {  // (another gun drawn, a scene, the headset off: afresh)
        if (g_saidTook && g_state.shouldered)
            Log("Stock: off the shoulder after %.1f s (the gun not in the hands since: let go of, put away, or a scene)", static_cast<double>(g_at - g_since) / 1000.0);
        g_saidTook = false;
        g_state = stockhold::State{};
        g_awaySince = 0;
    }
    g_at = now;
    stockhold::In f;
    f.dt = gun.seconds, f.gun = gun.id, f.side = gun.side;
    float butt[3] = {};
    const bool stock = gun.grip && gun.at && gun.turn && gun.headPose && stockhold::Butt(gun.shape, gun.grip, gun.boxMin, butt);
    f.held = gun.held && stock && pouch::BodyFrame(f.neck, f.yaw);
    f.coast = in.holding && in.coast;
    f.two = in.holding && in.lineOk && !in.coast && !in.freeze;
    if (f.held) {
        // The gun as the hands hold it, in the room: the trigger hand's turn of it, the steer's after that.
        const steer::Quat& q = s.weight > 0.0f ? s.turn : steer::Quat{};
        const float steered[9] = {1.0f - 2.0f * (q.y * q.y + q.z * q.z), 2.0f * (q.x * q.y - q.z * q.w), 2.0f * (q.x * q.z + q.y * q.w),
                                  2.0f * (q.x * q.y + q.z * q.w), 1.0f - 2.0f * (q.x * q.x + q.z * q.z), 2.0f * (q.y * q.z - q.x * q.w),
                                  2.0f * (q.x * q.z - q.y * q.w), 2.0f * (q.y * q.z + q.x * q.w), 1.0f - 2.0f * (q.x * q.x + q.y * q.y)};
        const float* h = gun.headPose;
        float view[9];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                view[i * 3 + j] = gun.turn[i * 3] * steered[j] + gun.turn[i * 3 + 1] * steered[3 + j] + gun.turn[i * 3 + 2] * steered[6 + j];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                f.turn[i * 3 + j] = h[i * 4] * view[j] + h[i * 4 + 1] * view[3 + j] + h[i * 4 + 2] * view[6 + j];
            f.at[i] = h[i * 4] * gun.at[0] + h[i * 4 + 1] * gun.at[1] + h[i * 4 + 2] * gun.at[2] + h[i * 4 + 3];
            f.butt[i] = butt[i] - gun.grip[i];
            f.front[i] = in.from[i] * in.apart;
        }
    }
    const stockhold::Out o = stockhold::Update(w, f, g_state);
    g_climb = stockhold::ClimbOf(w, o);

    // ---- The lines ----
    const char* const name = gun.shape ? gun.shape : "gun";
    if (w.on && gun.held && gun.shape && gun.id != g_saidNone && !stock) {
        g_saidNone = gun.id;
        Log("Stock: %s has no stock to shoulder (a launcher, or its back end isn't %.0f to %.0f cm behind the grip): held as before", name,
            stockhold::kLeastBehind * 100.0f, stockhold::kMostBehind * 100.0f);
    } else if (stock && g_saidNone) {
        g_saidNone = 0;
    }
    if (o.entered) {
        g_since = now;
        g_tally = Tally{};
        g_saidTook = now - g_saidIn > 1000;
        if (g_saidTook) {
            g_saidIn = now;
            Log("Stock: %s's butt at the %s shoulder: %.0f cm from its line (%.0f right, %.0f up, %.0f ahead of the neck), %s", name, f.side == 0 ? "left" : "right",
                o.from * 100.0f, o.at[0] * 100.0f, o.at[1] * 100.0f, o.at[2] * 100.0f,
                f.two || f.coast ? "both hands on it: steadied" : "one hand on it: as before till the other's on it");
        }
    }
    if (o.shouldered)
        Add(g_tally, o, f.two);
    if (o.left && g_saidTook) {
        g_saidTook = false;
        Log("Stock: off the shoulder after %.1f s (%s): in both hands for %.0f%% of it, the shoulder point %.1f mm off the butt (rms), the gun turned %.2f degrees by it at the most",
            static_cast<double>(now - g_since) / 1000.0, !w.on ? "switched off" : o.from < 0.0f ? "the gun let go of or put away" : "the butt away from it",
            g_tally.frames ? 100.0f * g_tally.both / g_tally.frames : 0.0f, ShakeMm(g_tally), g_tally.most);
    }
    // Held out in both hands and never at the shoulder: where the butt is, now and then (what "stockhold"'s reach is set from).
    if (w.on && f.held && f.two && !o.shouldered) {
        if (!g_awaySince)
            g_awaySince = now;
        if (now - g_awaySince > 3000 && now - g_saidAway > 15000) {
            g_saidAway = now;
            Log("Stock: %s in both hands, its butt %.0f cm from the %s shoulder's line (%.0f right, %.0f up, %.0f ahead of the neck): not at it (within %.0f cm)", name,
                o.from * 100.0f, f.side == 0 ? "left" : "right", o.at[0] * 100.0f, o.at[1] * 100.0f, o.at[2] * 100.0f, w.reach * 100.0f);
        }
    } else {
        g_awaySince = 0;
    }
    if (w.log) {
        Add(g_second, o, f.two);
        if (now - g_saidLog >= 1000) {
            g_saidLog = now;
            Log("Stock log: %s, the butt %.1f cm from the shoulder's line (%.1f right, %.1f up, %.1f ahead), weight %.2f, held still %.2f, the point %.1f mm off it (rms), turned %.2f "
                "degrees at the most, the hands %.0f cm apart, the climb x%.2f",
                o.shouldered ? "at the shoulder" : "not at it", o.from * 100.0f, o.at[0] * 100.0f, o.at[1] * 100.0f, o.at[2] * 100.0f, o.weight, g_state.hold,
                ShakeMm(g_second), g_second.most, in.apart * 100.0f, g_climb);
            g_second = Tally{};
        }
    }
    if (!w.on && g_state.weight <= 0.0f) {  // off, and nothing of it left on the gun
        g_state = stockhold::State{};
        g_climb = 1.0f;
        g_any.store(false, std::memory_order_relaxed);
    }
    if (!(o.weight > 0.0f))
        return s;
    steer::Output out = s;
    out.turn = steer::Normalized(steer::Mul(s.weight > 0.0f ? s.turn : steer::Quat{}, o.turn));
    if (!(out.weight > 0.0f))
        out.weight = 1e-4f;  // (the steer all gone and the stock's turn still going out: hands.cpp turns the gun by it only with a weight)
    return out;
}

float Climb() {
    return g_climb == 1.0f || GetTickCount64() - g_at > 200 ? 1.0f : g_climb;
}

}  // namespace stockrun
