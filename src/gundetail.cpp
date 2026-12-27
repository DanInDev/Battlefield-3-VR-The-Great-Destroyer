#include "gundetail.h"

#include <atomic>
#include <cmath>
#include <cstdio>

#include "fireselect.h"
#include "log.h"
#include "magrounds.h"
#include "weaponwords.h"

namespace {

struct Words {
    int magRounds = magrounds::kOnByDefault ? 1 : 0;
    int chamberCheck = chamberround::kOnByDefault ? 1 : 0;
    int fireSelect = fireselect::kOnByDefault ? 1 : 0;
    float testBack = 0.0f;       // mm
    float place[3] = {};         // mm
    int selectTaps = 0;
};
Words g_read;  // the reader's own, while it reads

std::atomic<bool> g_magRounds{magrounds::kOnByDefault}, g_chamberCheck{chamberround::kOnByDefault}, g_fireSelect{fireselect::kOnByDefault};
std::atomic<float> g_testBack{0.0f}, g_place[3] = {0.0f, 0.0f, 0.0f};
std::atomic<int> g_selectTaps{0};

// What skin.cpp draws by (Step's).
std::atomic<bool> g_roundShown{false}, g_noRoundsHand{false}, g_noRoundsSeated{false};
std::atomic<float> g_roundBack{0.0f};
chamberround::Ease g_ease;

int Number(const char* at, int otherwise) {
    int n = otherwise;
    sscanf_s(at, "%d", &n);
    return n;
}

void Turn(std::atomic<bool>& now, bool on, const char* said, const char* off) {
    if (now.exchange(on, std::memory_order_relaxed) != on)
        Log("Gun details: %s", on ? said : off);
}

}  // namespace

namespace gundetail {

void BeginWords() {
    g_read = Words{};
}

bool WeaponLine(const char* line) {
    if (const char* at = weaponwords::WordAt(line, "magrounds")) {
        g_read.magRounds = Number(at + 9, 1);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "chambercheck")) {
        g_read.chamberCheck = Number(at + 12, 1);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "fireselect")) {
        g_read.fireSelect = Number(at + 10, 1);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "chambertest")) {
        sscanf_s(at + 11, "%f", &g_read.testBack);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "chamberplace")) {
        sscanf_s(at + 12, "%f %f %f", &g_read.place[0], &g_read.place[1], &g_read.place[2]);
        return true;
    }
    if (const char* at = weaponwords::WordAt(line, "fireselecttest")) {
        g_read.selectTaps = Number(at + 14, 1);
        return true;
    }
    return false;
}

void EndWords() {
    Turn(g_magRounds, g_read.magRounds != 0, "magazines keep their own rounds (magrounds 1): one put back in has what it had, the part-used ones at the belly come last",
         "magazines as before (magrounds 0): each one put in is as full as the spare rounds make it");
    Turn(g_chamberCheck, g_read.chamberCheck != 0, "the charging handle eased back shows the round in the chamber (chambercheck 1)", "no round shown in the port (chambercheck 0)");
    Turn(g_fireSelect, g_read.fireSelect != 0, "B tapped changes the gun's fire mode, the game's own key (fireselect 1)", "B's tap changes no fire mode (fireselect 0)");
    const float test = std::isfinite(g_read.testBack) && g_read.testBack > 0.0f ? std::fmin(g_read.testBack, 200.0f) * 0.001f : 0.0f;
    if (g_testBack.exchange(test, std::memory_order_relaxed) != test)
        Log("Gun details: %s (weapon.txt chambertest %.0f)", test > 0.0f ? "a held gun's charging handle held drawn" : "its charging handle the hand's again", test * 1000.0f);
    bool moved = false;
    for (int i = 0; i < 3; ++i) {
        const float by = std::isfinite(g_read.place[i]) ? std::fmax(-100.0f, std::fmin(100.0f, g_read.place[i])) * 0.001f : 0.0f;
        moved |= g_place[i].exchange(by, std::memory_order_relaxed) != by;
    }
    if (moved)
        Log("Gun details: the round in the port moved %.1f mm left, %.1f up, %.1f forward (chamberplace)", g_place[0].load() * 1000.0f, g_place[1].load() * 1000.0f,
            g_place[2].load() * 1000.0f);
    if (g_read.selectTaps > 0)
        g_selectTaps.store(g_read.selectTaps < 9 ? g_read.selectTaps : 9, std::memory_order_relaxed);
}

bool MagRounds() {
    return g_magRounds.load(std::memory_order_relaxed);
}

bool ChamberCheck() {
    return g_chamberCheck.load(std::memory_order_relaxed);
}

bool FireSelect() {
    return g_fireSelect.load(std::memory_order_relaxed);
}

float TestBack() {
    return g_testBack.load(std::memory_order_relaxed);
}

bool TakeSelectTap(unsigned long long nowMs) {
    static unsigned long long s_last = 0;
    if (g_selectTaps.load(std::memory_order_relaxed) <= 0 || nowMs - s_last < 500)
        return false;
    g_selectTaps.fetch_sub(1, std::memory_order_relaxed);
    s_last = nowMs;
    return true;
}

// Why the round in this gun's chamber isn't seen, for the log ("" it is).
static const char* NotDrawn(const char* shape) {
    const chamberround::Row* row = chamberround::Of(shape);
    const float moved[3] = {g_place[0].load(std::memory_order_relaxed), g_place[1].load(std::memory_order_relaxed), g_place[2].load(std::memory_order_relaxed)};
    return !row ? "; not drawn: this gun has no round of its own to draw" : !chamberround::Seen(*row, moved) ? "; not drawn: the game's own mesh has this port shut" : "";
}

void Step(const Frame& f) {
    const bool rounds = MagRounds() && f.shape && f.counted;
    // (The one the gun keeps is no round of the magazine's: loaded 1 is an empty magazine in.)
    const bool seatedNone = rounds && !f.magOut && f.loaded <= (f.live ? 2 : 1);
    g_noRoundsSeated.store(seatedNone, std::memory_order_relaxed);
    g_noRoundsHand.store(rounds && (f.handRounds >= 0 ? f.handRounds == 0 : seatedNone), std::memory_order_relaxed);

    const bool on = ChamberCheck() && f.shape && f.counted;
    const bool full = chamberround::Chambered(f.loaded, f.dry);
    const chamberround::Eased e = chamberround::Step(g_ease, on ? f.back : 0.0f, f.toCharge, full, on);
    g_roundBack.store(e.back, std::memory_order_relaxed);
    g_roundShown.store(e.shown, std::memory_order_relaxed);
    if (e.let)
        Log("Chamber check: the %s's charging handle eased back %.0f mm and let go forward: %s (%d loaded)%s", f.name, e.most * 1000.0f,
            e.was ? "a round in the chamber, kept" : "the chamber empty", f.loaded, !e.was ? "" : NotDrawn(f.shape));
}

bool RoundInPort(float& back, float moved[3]) {
    if (!g_roundShown.load(std::memory_order_relaxed))
        return false;
    back = g_roundBack.load(std::memory_order_relaxed);
    for (int i = 0; i < 3; ++i)
        moved[i] = g_place[i].load(std::memory_order_relaxed);
    return true;
}

bool NoRounds(bool inHand) {
    return (inHand ? g_noRoundsHand : g_noRoundsSeated).load(std::memory_order_relaxed);
}

}  // namespace gundetail
