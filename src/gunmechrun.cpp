#include "gunmechrun.h"

#include <windows.h>

#include <atomic>
#include <string>

#include "ammo.h"
#include "gunlearn.h"
#include "skin.h"
#include "gunmechshadow.h"
#include "log.h"
#include "recoilguns.h"
#include "togetherpolicy.h"

namespace gunmechrun {
namespace {

gunmechshadow::Shadow g_gun;
const recoilguns::Row* g_row = nullptr;  // the gun the shadow is of (its row in the guns' table), nullptr none
const recoilguns::Row* g_unknownSaid = nullptr;
int g_slot = -1;
int g_lastRounds = -1;  // the mod's count at the last frame
bool g_counted = false;  // the shadow follows a count (else met full, following nothing: together mode with the server mod not asking)
std::atomic<int> g_outs{0}, g_ins{0};
std::atomic<int> g_ask{static_cast<int>(Ask::kNone)};
ULONGLONG g_apartSaidAt = 0;
// A magazine out or in on a server: the server sets the count a moment later (posebridge), so nothing is compared or taken for a shot or the game's own
// reload till then.
ULONGLONG g_settleUntil = 0;
int g_apartQuiet = 0;  // parts not said since the last said (one line a second at most)

const char* Name() { return g_row ? g_row->name : "gun"; }

void Say(const char* what, gunmech::Event e) {
    Log("Gunmech: the %s, %s: %s (the rules)", Name(), what, gunmechshadow::EventName(e));
}

// The rules and the mod's count part: said (a line a second at most), then the rules put back on the mod's count, so one part isn't said again
// at every shot after it.
void Apart(int rounds, const char* after) {
    const ULONGLONG now = GetTickCount64();
    if (now - g_apartSaidAt >= 1000) {
        Log("Gunmech: apart after %s: the rules count %d (%s), the mod %d: the rules put back on the mod's count%s", after, g_gun.Rounds(), g_gun.Line().c_str(),
            rounds, g_apartQuiet ? " (more parts since the last line, not said)" : "");
        g_apartSaidAt = now;
        g_apartQuiet = 0;
    } else {
        ++g_apartQuiet;
    }
    g_gun.Adopt(rounds);
}

void Drill() {
    if (!g_gun.known()) {
        Log("Gunmech: drill: no gun the rules know in the hands (%s)", g_row ? g_row->name : "none counted");
        return;
    }
    gunmechshadow::Shadow d = g_gun;  // (a copy: the gun in hand's own shadow untouched)
    Log("Gunmech: drill on the %s (%s), the rules alone, nothing written to the game: %s", Name(), d.Kind().c_str(), d.Line().c_str());
    int shots = 0;
    gunmech::Event e = gunmech::Event::kNone;
    for (int i = 0; i < 300; ++i) {
        e = d.Shot();
        if (e != gunmech::Event::kShot && e != gunmech::Event::kShotLocked)
            break;
        ++shots;
        if (e == gunmech::Event::kShotLocked)
            break;
    }
    Log("Gunmech: drill: %d shots, the last %s: %s", shots, gunmechshadow::EventName(e), d.Line().c_str());
    e = d.Shot();
    Log("Gunmech: drill: the trigger again: %s: %s", gunmechshadow::EventName(e), d.Line().c_str());
    e = d.MagazineOut();
    Log("Gunmech: drill: B: %s: %s", gunmechshadow::EventName(e), d.Line().c_str());
    e = d.MagazineIn(d.gun().traits().capacity);
    Log("Gunmech: drill: a fresh magazine: %s: %s (%d counted)", gunmechshadow::EventName(e), d.Line().c_str(), d.Rounds());
    const bool byCatch = d.gun().state().boltLocked && d.gun().traits().boltCatch;
    e = d.BoltHome();
    Log("Gunmech: drill: %s: %s: %s", byCatch ? "the catch" : "the handle racked", gunmechshadow::EventName(e), d.Line().c_str());
}

}  // namespace

void MagazineOut() {
    g_outs.fetch_add(1, std::memory_order_relaxed);
}

void MagazineIn() {
    g_ins.fetch_add(1, std::memory_order_relaxed);
}

void Asked(Ask what) {
    g_ask.store(static_cast<int>(what), std::memory_order_relaxed);
}

// The held body and its slot's row as last seen, since when, and whether that pair has been weighed (gunlearn::Weigh: a learned body's own weight).
// A switch changes the slot's row and the body drawn a few frames apart (the row first on the bench, 2026-12-18: the M9's body was weighed as the
// .44), so only a pair unchanged for kWeighSteady is weighed.
constexpr ULONGLONG kWeighSteady = 1000;  // ms
uint32_t g_pairBody = 0;
const recoilguns::Row* g_pairRow = nullptr;
ULONGLONG g_pairSince = 0;
bool g_pairWeighed = false;

void Frame() {
    // The gun counted: on a server the one the client Lua says is in the hands (the server's count is that gun's; ammo's HandSlot follows the campaign's
    // soldier, and stayed on slot 0 with the M1911 drawn on the bench, 2026-12-06); in the campaign the hands' slot, whose gun ammo::Get counts.
    const bool server = !togetherpolicy::On(togetherpolicy::Feature::kAmmoByHand);
    const int slot = server && ammo::GameSlot() >= 0 ? ammo::GameSlot() : ammo::HandSlot();
    const recoilguns::Row* row = ammo::RowInSlot(slot);
    int loaded = 0, spare = 0;
    const bool counted = row && ammo::Get(loaded, spare);
    const int rounds = loaded - 1;  // (the mod's hidden round out: ammo.h Get)
    const int outs = g_outs.exchange(0, std::memory_order_relaxed), ins = g_ins.exchange(0, std::memory_order_relaxed);
    // A gun held by a learned row weighs its own (gunweights.h) once its slot's row names it and the two have held still together.
    if (const uint32_t body = row ? skin::HeldBody() : 0; body != g_pairBody || row != g_pairRow) {
        g_pairBody = body, g_pairRow = row, g_pairSince = GetTickCount64(), g_pairWeighed = false;
    } else if (body && !g_pairWeighed && GetTickCount64() - g_pairSince >= kWeighSteady) {
        g_pairWeighed = true;
        gunlearn::Weigh(body, row->name, row->magazine);
    }
    if (!row) {
        // (No gun the guns' table knows in the hands' slot: none, or one it doesn't know. Met afresh when one comes back.)
        g_row = nullptr;
        g_gun = gunmechshadow::Shadow();
        g_lastRounds = -1;
    } else if (row != g_row || slot != g_slot || counted != g_counted) {
        g_row = row;
        g_slot = slot;
        g_counted = counted;
        g_lastRounds = rounds;
        const gunfacts::Gun* fact = gunmechshadow::FactOf(row->name);
        // Not counted (together mode with the server mod not asking for this player's pose, as on the bench without a headset; the train pistol and
        // a tube shotgun, which keep their own counts): met with its magazine full and a round chambered, following no shots.
        // Its magazine: the mod's (the game's count), or with none read (MagazineSize falls back to 1) its data's: MagazineCapacity counts the
        // round chambered on a closed bolt (the M16A4's 31), not on an open bolt's box (the M249's 100).
        int capacity = ammo::MagazineSize();
        if (fact && capacity <= 1 && row->magazine > 1)
            capacity = row->magazine - (fact->traits.openBolt ? 0 : 1);
        g_gun = fact ? gunmechshadow::Shadow(*fact, capacity, counted ? rounds : capacity + 1) : gunmechshadow::Shadow();
        if (fact)
            Log("Gunmech: the %s in hand (slot %d; the class issues' %s: %s%s): %s, %s", row->name, slot, std::string(fact->name).c_str(), g_gun.Kind().c_str(),
                fact->checked ? "" : "; a \"?\" in its row", g_gun.Line().c_str(),
                counted ? "as the mod counts it" : "met full: its count isn't read (no shots followed till it is)");
        else if (g_unknownSaid != row)
            Log("Gunmech: the %s in hand isn't in the class issues' table (gunfacts.h): no rules follow it", row->name);
        if (!fact)
            g_unknownSaid = row;
    } else if (g_gun.known() && g_counted) {
        const ULONGLONG now = GetTickCount64();
        if (server && (outs || ins))
            g_settleUntil = now + 1500;
        const bool settling = now < g_settleUntil;
        if (outs) {
            const gunmech::Event e = g_gun.MagazineOut();
            Say("the magazine out by hand", e);
        }
        if (ins) {
            // (The fresh magazine's rounds: what the mod's count rose by over what stayed in the gun.)
            const int stayed = g_gun.Rounds();
            const gunmech::Event e = g_gun.MagazineIn(rounds > stayed ? rounds - stayed : 0);
            Say("a fresh magazine pushed home", e);
            if (g_gun.gun().state().boltLocked || g_gun.gun().state().chamber != gunmech::Chamber::kLive)
                Log("Gunmech: the %s: %s; the bolt %s (the rules: the catch or the handle chambers it; the mod's count already has it)", Name(), g_gun.Line().c_str(),
                    g_gun.gun().state().boltLocked ? "locked back" : "forward on an empty chamber");
        }
        if (settling) {
            // (The server's count on its way to the magazine's: taken as it comes.)
        } else if (!outs && !ins && rounds < g_lastRounds && g_lastRounds - rounds <= 3) {
            // The game fired: the trigger, as the rules have it, once a round.
            for (int i = g_lastRounds - rounds; i > 0; --i) {
                const gunmech::Event e = g_gun.Shot();
                if (e == gunmech::Event::kShotLocked)
                    Say("its last round", e);
                else if (e != gunmech::Event::kShot)
                    Log("Gunmech: the %s fired a round the rules wouldn't (%s): %s", Name(), gunmechshadow::EventName(e), g_gun.Line().c_str());
            }
        } else if (!outs && !ins && rounds > g_lastRounds) {
            // Risen with no hand: the game's own reload (X held, a resupply) or a new life.
            Log("Gunmech: the %s's count rose %d -> %d with no magazine by hand (the game's own reload, a resupply): the rules put on it", Name(), g_lastRounds,
                rounds);
            g_gun.Adopt(rounds);
        }
        if (settling && g_gun.Rounds() != rounds && (ins || g_gun.gun().state().magIn))
            g_gun.Adopt(rounds);  // (the fresh magazine's rounds as the server set them)
        else if (!settling && g_gun.Rounds() != rounds)
            Apart(rounds, outs ? "the magazine out" : ins ? "the magazine in" : "a shot");
        g_lastRounds = rounds;
    } else {
        g_lastRounds = rounds;
    }

    switch (static_cast<Ask>(g_ask.exchange(static_cast<int>(Ask::kNone), std::memory_order_relaxed))) {
    case Ask::kSay:
        if (g_gun.known() && g_counted)
            Log("Gunmech: the %s (%s): %s; the mod counts %d", Name(), g_gun.Kind().c_str(), g_gun.Line().c_str(), rounds);
        else if (g_gun.known())
            Log("Gunmech: the %s (%s): %s; its count not read", Name(), g_gun.Kind().c_str(), g_gun.Line().c_str());
        else
            Log("Gunmech: no gun the rules know in the hands (%s)", row ? row->name : "none counted");
        break;
    case Ask::kDrill: Drill(); break;
    case Ask::kNone: break;
    }
}

}  // namespace gunmechrun
