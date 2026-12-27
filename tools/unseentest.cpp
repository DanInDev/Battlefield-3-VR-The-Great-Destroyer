// Untracked hands hidden (src/unseen.h) on made-up frames, without the game: which hand is drawn, whether the gun is, and what keeps the game's own.
// Every sided row runs for the left (0) and the right (1); a row passes only if both do.
//   u1  both hands the player's, the gun held by either: nothing hidden, nothing kept
//   u2  one hand's controller not tracked, the other holding the gun: that hand hidden, the gun and the other hand drawn (the game's left on the
//       handguard, gone)
//   u3  the holder's controller not tracked: that hand and the gun hidden, the other hand drawn
//   u4  both not tracked, held by either: both hands and the gun hidden (the game's whole picture, gone)
//   u5  the gun lying, flying from the ground, let go (no holder), both not tracked: both hands hidden, the gun never (a gun lying stays shown)
//   u6  the holder not tracked but the gun's pose from a hand this frame: the gun not hidden (never more than today's fallback frames)
//   u7  a test driving a hand makes it the player's: not hidden, nor the gun it holds
//   u8  each keep alone (off, a cutscene, the seated ride, the game's own reload, the train pistol, launcherhands 0, no gun of the mod's), both not
//       tracked and a holder: nothing hidden, the gun not, both hands kept, why the keep's own words; one tracked: only the other kept
//   u9  no keep acts on one hand alone (launcherhands 0 keeps both: its left is never kept by itself)
//   u10 a holder out of range with both hidden: the gun not hidden
//   u11 a frame not filled in (In as built): nothing hidden
//   u13 what's taken out of the hands' targets for each hidden hand and gun; u14 the word's modes
//   u15 a hidden gun's effects: the place the hand last had it on the game's own gun, carried along as that gun walks and turns
//   u16 what else a hand holds goes by its own rules: a grenade back at the chest before its hand is hidden, a charge after; both, and the carried
//       mortar, drawn on a drawn glove alone
//   u12 every combination of the twelve flags with holder -1, 0, 1, 2 (16384 frames): the gun hidden only with its holder hidden and not tracked; a
//       keep hides nothing; a hand tracked or driven by a test never hidden nor kept; no holder never hides the gun; never hidden and kept at once;
//       kept only with a keep and a hand not the player's; a hand not the player's with no keep always hidden
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>

#include "../src/chargerules.h"
#include "../src/grenade.h"
#include "../src/m224hold.h"
#include "../src/unseen.h"

namespace {

int g_counted = 0, g_failed = 0;

void Check(bool ok, const char* row, const char* what) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", row, what);
}

// A frame in play: free hands on, a gun the mod knows in hand, both hands tracked.
unseen::In Play(int holder, bool gunTracked) {
    unseen::In in;
    in.on = true;
    in.tracked[0] = in.tracked[1] = true;
    in.modGun = true;
    in.holder = holder;
    in.gunTracked = gunTracked;
    return in;
}

bool Nothing(const unseen::Out& o) {
    return !o.hidden[0] && !o.hidden[1] && !o.gun && !o.kept[0] && !o.kept[1];
}

void U1() {
    bool ok = true;
    for (int holder = 0; holder < 2; ++holder)
        ok = ok && Nothing(unseen::Decide(Play(holder, true)));
    Check(ok, "u1", "both hands the player's, the gun held by either: nothing hidden, nothing kept");
}

void U2() {
    bool ok = true;
    for (int s = 0; s < 2; ++s) {
        unseen::In in = Play(1 - s, true);
        in.tracked[s] = false;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && o.hidden[s] && !o.hidden[1 - s] && !o.gun && !o.kept[0] && !o.kept[1];
    }
    Check(ok, "u2", "one hand not tracked, the other holding the gun: that hand hidden, the gun and the other hand drawn (mirrored)");
}

void U3() {
    bool ok = true;
    for (int s = 0; s < 2; ++s) {
        unseen::In in = Play(s, false);
        in.tracked[s] = false;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && o.hidden[s] && !o.hidden[1 - s] && o.gun && !o.kept[0] && !o.kept[1];
    }
    Check(ok, "u3", "the holder not tracked: that hand and the gun hidden, the other hand drawn (mirrored)");
}

void U4() {
    bool ok = true;
    for (int holder = 0; holder < 2; ++holder) {
        unseen::In in = Play(holder, false);
        in.tracked[0] = in.tracked[1] = false;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && o.hidden[0] && o.hidden[1] && o.gun;
    }
    Check(ok, "u4", "both not tracked, held by either: both hands and the gun hidden");
}

void U5() {
    unseen::In in = Play(-1, false);
    in.tracked[0] = in.tracked[1] = false;
    const unseen::Out o = unseen::Decide(in);
    Check(o.hidden[0] && o.hidden[1] && !o.gun, "u5", "no holder (lying, flying from the ground, let go), both not tracked: both hands hidden, the gun drawn");
}

void U6() {
    bool ok = true;
    for (int s = 0; s < 2; ++s) {
        unseen::In in = Play(s, true);
        in.tracked[s] = false;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && o.hidden[s] && !o.gun;
    }
    Check(ok, "u6", "the holder not tracked, the gun's pose from a hand this frame: the gun not hidden (mirrored)");
}

void U7() {
    bool ok = true;
    for (int s = 0; s < 2; ++s) {
        unseen::In in = Play(s, false);
        in.tracked[s] = false;
        in.test[s] = true;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && !o.hidden[s] && !o.gun && !o.kept[s];
        in.tracked[1 - s] = false;  // the other not tracked, no test: hidden alone
        const unseen::Out p = unseen::Decide(in);
        ok = ok && !p.hidden[s] && p.hidden[1 - s] && !p.gun;
    }
    Check(ok, "u7", "a test driving a hand: the player's, not hidden, nor the gun it holds; the other, not tracked, hidden alone (mirrored)");
}

struct Keep {
    const char* why;
    void (*set)(unseen::In&);
};
const Keep kKeeps[] = {
    {"off", [](unseen::In& in) { in.on = false; }},
    {"a cutscene or scripted moment", [](unseen::In& in) { in.scripted = true; }},
    {"the seated ride", [](unseen::In& in) { in.seated = true; }},
    {"the game's own reload", [](unseen::In& in) { in.gameReload = true; }},
    {"the train pistol", [](unseen::In& in) { in.trainPistol = true; }},
    {"launcherhands 0", [](unseen::In& in) { in.gameHolds = true; }},
    {"no gun of the mod's in hand", [](unseen::In& in) { in.modGun = false; }},
};

void U8() {
    bool ok = true;
    for (const Keep& k : kKeeps)
        for (int holder = 0; holder < 2; ++holder) {
            unseen::In in = Play(holder, false);
            in.tracked[0] = in.tracked[1] = false;
            k.set(in);
            const unseen::Out o = unseen::Decide(in);
            const bool both = !o.hidden[0] && !o.hidden[1] && !o.gun && o.kept[0] && o.kept[1] && std::strcmp(o.why, k.why) == 0;
            if (!both)
                std::printf("     u8 %s, holder %d: hidden %d %d, gun %d, kept %d %d, why \"%s\"\n", k.why, holder, o.hidden[0], o.hidden[1], o.gun, o.kept[0],
                            o.kept[1], o.why);
            ok = ok && both;
            for (int s = 0; s < 2; ++s) {
                unseen::In one = Play(holder, false);
                one.tracked[s] = false;
                k.set(one);
                const unseen::Out p = unseen::Decide(one);
                ok = ok && !p.hidden[0] && !p.hidden[1] && !p.gun && p.kept[s] && !p.kept[1 - s];
            }
        }
    Check(ok, "u8", "each keep alone: nothing hidden, the gun drawn, the hands not tracked kept, why the keep's own words");
}

void U9() {
    bool ok = true;
    for (const Keep& k : kKeeps)
        for (int holder = -1; holder < 2; ++holder) {
            unseen::In in = Play(holder, false);
            in.tracked[0] = in.tracked[1] = false;
            k.set(in);
            const unseen::Out o = unseen::Decide(in);
            ok = ok && o.kept[0] == o.kept[1] && o.hidden[0] == o.hidden[1];
        }
    unseen::In in = Play(1, false);
    in.tracked[0] = in.tracked[1] = false;
    in.gameHolds = true;
    const unseen::Out o = unseen::Decide(in);
    ok = ok && o.kept[0] && o.kept[1] && !o.gun;
    Check(ok, "u9", "no keep acts on one hand alone; launcherhands 0 keeps both hands and the gun");
}

void U10() {
    bool ok = true;
    for (int holder : {2, -2, -5, INT_MAX, INT_MIN}) {
        unseen::In in = Play(holder, false);
        in.tracked[0] = in.tracked[1] = false;
        const unseen::Out o = unseen::Decide(in);
        ok = ok && o.hidden[0] && o.hidden[1] && !o.gun;
    }
    Check(ok, "u10", "a holder out of range, both hidden: the gun not hidden");
}

void U11() {
    const unseen::Out o = unseen::Decide(unseen::In{});
    Check(!o.hidden[0] && !o.hidden[1] && !o.gun, "u11", "a frame not filled in: nothing hidden");
}

void U12() {
    int bad[8] = {};
    int frames = 0;
    for (int bits = 0; bits < (1 << 12); ++bits)
        for (int holder = -1; holder <= 2; ++holder) {
            unseen::In in;
            auto bit = [&](int i) { return (bits >> i & 1) != 0; };
            in.on = bit(0);
            in.tracked[0] = bit(1), in.tracked[1] = bit(2);
            in.test[0] = bit(3), in.test[1] = bit(4);
            in.scripted = bit(5);
            in.seated = bit(6);
            in.gameReload = bit(7);
            in.trainPistol = bit(8);
            in.gameHolds = bit(9);
            in.modGun = bit(10);
            in.gunTracked = bit(11);
            in.holder = holder;
            const unseen::Out o = unseen::Decide(in);
            ++frames;
            const bool keep = !in.on || in.scripted || in.seated || in.gameReload || in.trainPistol || in.gameHolds || !in.modGun;
            const bool holderOk = holder == 0 || holder == 1;
            if (o.gun && !(holderOk && o.hidden[holder] && !in.gunTracked))
                ++bad[0];  // (a)
            if (keep && (o.hidden[0] || o.hidden[1] || o.gun))
                ++bad[1];  // (b)
            for (int s = 0; s < 2; ++s) {
                const bool players = in.tracked[s] || in.test[s];
                if (players && (o.hidden[s] || o.kept[s]))
                    ++bad[2];  // (c)
                if (o.hidden[s] && o.kept[s])
                    ++bad[4];  // (e)
                if (o.kept[s] && !(keep && !players))
                    ++bad[5];  // (f)
                if (!players && !keep && !o.hidden[s])
                    ++bad[6];  // (g)
                if (o.kept[s] && !*o.why)
                    ++bad[7];  // (h)
            }
            if (holder == -1 && o.gun)
                ++bad[3];  // (d)
        }
    std::printf("     u12: %d frames\n", frames);
    Check(!bad[0], "u12a", "the gun hidden only with its holder hidden and its pose not from a hand");
    Check(!bad[1], "u12b", "a keep hides nothing");
    Check(!bad[2], "u12c", "a hand tracked or driven by a test never hidden nor kept");
    Check(!bad[3], "u12d", "no holder never hides the gun");
    Check(!bad[4], "u12e", "never hidden and kept at once");
    Check(!bad[5], "u12f", "kept only with a keep and the hand not the player's");
    Check(!bad[6], "u12g", "a hand not the player's with no keep always hidden");
    Check(!bad[7], "u12h", "a hand kept always says why");
}

// The targets' fields Apply writes, named as skin.h's.
struct Targets {
    bool gun = true, left = true, gunDrawn = true, launcherDrawn = true, leftHidden = false, rigLeftArm = true, mag = true, m320HandRound = true, stowed = false, gunUnseen = false;
    bool arm[2] = {true, true}, bareArm[2] = {true, true};
    int rightGlove = 1, launcherCase = 2, heldShells = 2;
};

void U13() {
    using namespace unseen;
    Targets t;
    Out o;
    Apply(t, o, {0, 0, 0, true, false}, 3);
    Check(t.gun && t.left && t.mag && t.m320HandRound && t.heldShells == 2 && t.launcherCase == 2 && t.rightGlove == 1 && !t.stowed && !t.leftHidden && t.arm[0] && t.arm[1],
          "u13a", "nothing hidden: the targets as they were, whatever the hands hold");
    o.hidden[0] = true;
    Apply(t, o, {0, 1, 0, true, false}, 3);
    Check(!t.left && t.leftHidden && !t.arm[0] && !t.bareArm[0] && !t.rigLeftArm && t.arm[1] && t.gun && !t.stowed && !t.mag && t.m320HandRound && t.heldShells == 1 &&
              t.launcherCase == 1 && t.rightGlove == 1,
          "u13b", "the left hidden: its arm, its magazine, its shell and the case it carries gone; the gun, the right hand and its round drawn");
    t = Targets{};
    o = Out{};
    o.hidden[1] = o.gun = true;
    t.launcherCase = 3;
    Apply(t, o, {-1, -1, -1}, 3);
    Check(t.left && t.arm[0] && !t.arm[1] && t.rightGlove == 3 && t.stowed && !t.gun && !t.gunDrawn && !t.launcherDrawn && !t.mag && t.launcherCase == 1 && t.heldShells == 2 && t.gunUnseen,
          "u13c", "the right hidden with its gun: the gun put nowhere, its case and a magazine going into its well with it, the left hand drawn");
    t = Targets{};
    Apply(t, o, {0, -1, -1, true, false}, 3);
    Check(t.mag && t.launcherCase == 2, "u13d", "the right hidden with its gun: the magazine and the case in the left hand drawn");
    t = Targets{};
    Apply(t, o, {-1, -1, -1, false, true}, 3);
    const bool withGun = t.launcherCase == 1;
    t = Targets{};
    t.stowed = true;
    Apply(t, o, {-1, -1, -1}, 3);
    Check(withGun && t.stowed && !t.gunUnseen, "u13e", "the right hidden with its launcher: the case on its frame goes with it; a gun put away stays put away alone");
    o = Out{};
    o.hidden[0] = true;
    t = Targets{};
    Apply(t, o, {-1, -1, -1, false, true}, 3);
    const bool onFrame = t.launcherCase == 2;
    t = Targets{};
    Apply(t, o, {-1, -1, -1, false, false}, 3);
    Check(onFrame && t.launcherCase == 2 && !t.gunUnseen, "u13f", "the left hidden: a case on the launcher held in sight, and one falling, stay drawn");
}

void U14() {
    using namespace unseen;
    Check(Mode() == (kOnByDefault ? 1 : 0) && !FilmLost(0) && !FilmLost(1), "u14a", "without its line the one constant's, no hand lost by the word");
    bool ok = true;
    for (int m = -1; m < 7; ++m) {
        SetMode(m);
        ok = ok && Mode() == (m < 0 || m > 4 ? 0 : m) && FilmLost(0) == (m == 2 || m == 4) && FilmLost(1) == (m == 3 || m == 4);
    }
    SetMode(0);
    Check(ok, "u14b", "unseenhands 1 to 4: 2 the left lost, 3 the right, 4 both; any other number off");
}

// Rigid rows: a turn about y then x, and a place.
void Rows(float yaw, float pitch, float x, float y, float z, float* m) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    const float r[12] = {cy, sy * sp, sy * cp, x, 0.0f, cp, -sp, y, -sy, cy * sp, cy * cp, z};
    std::memcpy(m, r, sizeof(r));
}
void Times(const float* a, const float* b, float* c) {
    for (int r = 0; r < 3; ++r)
        for (int k = 0; k < 4; ++k)
            c[r * 4 + k] = a[r * 4] * b[k] + a[r * 4 + 1] * b[4 + k] + a[r * 4 + 2] * b[8 + k] + (k == 3 ? a[r * 4 + 3] : 0.0f);
}
void Back(const float* m, float* o) {
    for (int r = 0; r < 3; ++r) {
        for (int k = 0; k < 3; ++k)
            o[r * 4 + k] = m[k * 4 + r];
        o[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
    }
}
float Apart(const float* a, const float* b) {
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::fmax(most, std::fabs(a[i] - b[i]));
    return most;
}

void U15() {
    float game[12], seen[12], inverse[12], hold[12], move[12], at[12];
    Rows(0.3f, -0.1f, 10.0f, 1.5f, -4.0f, game);   // the game's own gun as last drawn with the hand seen
    Rows(1.6f, 0.4f, 10.4f, 1.1f, -4.3f, seen);    // where the hand had it, round a corner
    Back(game, inverse);
    Times(inverse, seen, hold);
    unseen::KeptMove(game, hold, inverse, move);
    Times(move, game, at);
    Check(Apart(at, seen) < 1e-4f, "u15a", "the frame the hand is lost: the effects where the gun was last seen");
    float turn[12], next[12], want[12];
    Rows(0.9f, 0.0f, 3.0f, 0.2f, 2.0f, turn);      // the player walks 3.6 m and turns, the game's gun with him
    Times(turn, game, next);
    Times(turn, seen, want);
    Back(next, inverse);
    unseen::KeptMove(next, hold, inverse, move);
    Times(move, next, at);
    Check(Apart(at, want) < 1e-3f, "u15b", "walking and turning on, still hidden: carried along with him, not left behind nor swung away");
}

void U16() {
    Check(grenade::Settings{}.lostMost < 0.5f && charge::kUnseenMost > 0.5f && charge::kUnseenMost <= 2.0f, "u16a",
          "a lost hand's grenade is back at the chest before the hand is hidden (0.5 s), a charge or the clacker soon after");
    Check(m224hold::Carrier(false, false) == -1 && m224hold::Carrier(false, true) == 0, "u16b", "the mortar: carried by the hand that's drawn, by none not drawn");
    std::ifstream f("src\\skin.cpp", std::ios::binary);
    if (!f) {
        std::printf("SKIP u16c the sources aren't here (run it from the project's folder)\n");
        return;
    }
    std::stringstream text;
    text << f.rdbuf();
    const std::string skin = text.str();
    const auto count = [&skin](const char* part) {
        int n = 0;
        for (size_t at = skin.find(part); at != std::string::npos; at = skin.find(part, at + 1))
            ++n;
        return n;
    };
    Check(count("if (d.hand == 1 && t.rightGlove == skin::kRightOwn) {") == 2 && count("} else if (d.hand == 0 && t.left) {") == 2, "u16c",
          "a grenade's and a charge's draws in a hand go by that hand's glove drawn");
}

}  // namespace

int main() {
    U1();
    U2();
    U3();
    U4();
    U5();
    U6();
    U7();
    U8();
    U9();
    U10();
    U11();
    U12();
    U13();
    U14();
    U15();
    U16();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
