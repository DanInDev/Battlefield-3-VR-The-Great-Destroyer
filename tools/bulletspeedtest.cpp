// Faster bullets (src/bulletspeed.h, header only, as ammo.cpp, recoilrun.cpp and skin.cpp run it), without the game: weapon.txt's "bulletspeed F".
//   b1  the factor: 1.5 with no line, "bulletspeed 1" and below (0, a minus) the game's own, at most 3, a number not read the default
//   b2  the table: every gun of a bullet kind in recoilguns.h's table (pistols, submachine guns, rifles, machine guns, shotguns, marksman and bolt
//       rifles) has its own speed there, a whole number of m/s; every entry names such a gun at its own speed (a shotgun's flechettes 450 besides);
//       none for a launcher (the M320, the SMAW, the Stinger, the Javelin, the AT4, the RPG-7) or anything of no kind (grenades, knives, gadgets,
//       the handcuffs, the dummy)
//   b3  the rule, every gun at factors 1 to 5: never slower than the game's, never past its round's real speed, its factor's at most; marked when
//       faster, the game's own read back exactly (Game) whatever factor wrote it, a written speed never a game speed; the game's own where no
//       faster (the M9, the M1911, the Glock 18, the .44, the UMP-45, the AS Val); "bulletspeed 1" puts the game's own back to the bit; a new factor taken from
//       the game's own, never compounded
//   b4  launchers and scripted things left alone: every row of a launcher's kind or none, at its own speed and at a rifle's, never written; a
//       rocket's tilted shot (the RPG-7's and the AT4's (0 0.01 1)), a shot taking on the gun's speed, one with a sideways speed: never a bullet's;
//       a gun at a speed the table doesn't know, no row: left alone
//   b5  the readers that know a gun by its speed: recoil's signature (recoilguns::BySignature) finds every gun's row from its speed as written;
//       skin.cpp's bullets' start (IsBulletSpeed's speeds, copied) and the Mk11's own firing data (swayown.h's 550) the same; no float that isn't
//       the mod's mark reads as one (whole numbers, halves, quarters of speeds the table hasn't, a NaN, the infinities, the far too fast)
//   b6  the step on made-up memory as ammo.cpp runs it (each gun's FiringFunctionData, its shot at +0x60, its speed at +0x88): written once, the
//       second look writes nothing; its start rewritten by the bullets' start meanwhile still a bullet's; a factor of 2, then of 1
//   And what a player feels at the default: each gun's speed, the time to 100 m, the drop there against the game's.
// Usage: bulletspeedtest (no arguments; reads nothing). The exit code is the number of failed checks.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>

#include "../src/bulletspeed.h"
#include "../src/recoilguns.h"

namespace {

int g_counted = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}

using bulletspeed::What;
using recoil::Kind;

const recoilguns::Row* RowNamed(const char* name) {
    for (const recoilguns::Row& r : recoilguns::kRows)
        if (std::strcmp(r.name, name) == 0)
            return &r;
    return nullptr;
}

// A bullet's shot as the game's data has it: start none, way straight, the speed along it, none of the gun's own speed taken on.
void Shot(float* s, float speed) {
    std::memset(s, 0, sizeof(float) * bulletspeed::kShotFloats);
    s[6] = 1.0f;
    s[bulletspeed::kSpeedFloat] = speed;
}

bool SameBits(float a, float b) {
    return std::memcmp(&a, &b, sizeof(a)) == 0;
}

}  // namespace

int main() {
    char what[512];
    const float kFactors[] = {1.0f, 1.01f, 1.25f, 1.5f, 2.0f, 2.5f, 3.0f, 5.0f};

    // ---- b1: the factor ----
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const bool ok = bulletspeed::kDefault == 1.5f && bulletspeed::Factor(nan) == 1.5f && bulletspeed::Factor(1.0f) == 1.0f &&
                        bulletspeed::Factor(0.0f) == 1.0f && bulletspeed::Factor(-2.0f) == 1.0f && bulletspeed::Factor(0.99f) == 1.0f &&
                        bulletspeed::Factor(1.5f) == 1.5f && bulletspeed::Factor(2.25f) == 2.25f && bulletspeed::Factor(3.0f) == 3.0f &&
                        bulletspeed::Factor(5.0f) == 3.0f && bulletspeed::Factor(std::numeric_limits<float>::infinity()) == 3.0f;
        std::snprintf(what, sizeof(what), "b1 the factor: the default %.2f (a number not read too), 1 and below the game's own, 1.5 and 2.25 as asked, at most %.0f",
                      static_cast<double>(bulletspeed::kDefault), static_cast<double>(bulletspeed::kMost));
        Check(ok, what);
    }

    // ---- b2: the table ----
    {
        int bulletRows = 0, missing = 0, others = 0, badEntries = 0, notWhole = 0;
        char missed[256] = {};
        for (const recoilguns::Row& r : recoilguns::kRows) {
            const bool bullets = bulletspeed::BulletKind(r.kind);
            const bulletspeed::Round* own = bulletspeed::RoundOf(&r, r.speed);
            if (bullets) {
                ++bulletRows;
                if (!own) {
                    ++missing;
                    std::strncat(missed, r.name, sizeof(missed) - std::strlen(missed) - 2);
                    std::strncat(missed, " ", sizeof(missed) - std::strlen(missed) - 1);
                }
            } else {
                for (const bulletspeed::Round& e : bulletspeed::kRounds)
                    if (std::strcmp(e.gun, r.name) == 0)
                        ++others;
            }
        }
        for (const bulletspeed::Round& e : bulletspeed::kRounds) {
            const recoilguns::Row* row = RowNamed(e.gun);
            const bool own = row && e.game == row->speed;
            const bool flechettes = row && row->kind == Kind::kShotgun && e.game == 450.0f;
            if (!row || !bulletspeed::BulletKind(row->kind) || (!own && !flechettes) || !(e.real > 0.0f))
                ++badEntries;
            if (!bulletspeed::RoundSpeed(e.game))
                ++notWhole;
        }
        std::snprintf(what, sizeof(what), "b2 the table: %d guns of a bullet kind, %d without their own speed in it%s%s; %zu entries, %d not such a gun at its own speed "
                                          "(or a shotgun's flechettes); %d not a whole number of m/s in %.0f-%.0f; %d for a launcher or a thing of no kind",
                      bulletRows, missing, missing ? ": " : "", missed, std::size(bulletspeed::kRounds), badEntries, notWhole,
                      static_cast<double>(bulletspeed::kSlowest), static_cast<double>(bulletspeed::kFastest), others);
        Check(bulletRows >= 40 && missing == 0 && badEntries == 0 && notWhole == 0 && others == 0, what);
    }

    // ---- b3: the rule ----
    {
        int cases = 0, slower = 0, pastReal = 0, pastFactor = 0, unmarked = 0, wrongBack = 0, gameLike = 0, notFaster = 0, notGame = 0, notBack = 0,
            compounded = 0;
        for (const bulletspeed::Round& e : bulletspeed::kRounds)
            for (const float f : kFactors) {
                ++cases;
                const float to = bulletspeed::Wanted(e.game, e.real, f);
                const float used = bulletspeed::Factor(f);
                float back = 0.0f;
                const bool written = bulletspeed::Written(to, &back);
                slower += to < e.game;
                pastReal += to > e.game && std::floor(to) > e.real;
                pastFactor += std::floor(to) > e.game * used;
                const bool faster = std::floor(e.game * used) >= e.game + 1.0f && std::floor(e.real) >= e.game + 1.0f;
                notFaster += faster != (to > e.game);
                if (to > e.game) {
                    unmarked += !written;
                    wrongBack += !(written && back == e.game) || bulletspeed::Game(to) != e.game;
                    for (const recoilguns::Row& r : recoilguns::kRows)
                        gameLike += r.speed == to;
                    for (const bulletspeed::Round& o : bulletspeed::kRounds)
                        gameLike += o.game == to;
                } else {
                    notGame += !SameBits(to, e.game);
                }
                // "bulletspeed 1" after it: the game's own to the bit; another factor after it: from the game's own.
                float shot[bulletspeed::kShotFloats];
                Shot(shot, to);
                const recoilguns::Row* row = RowNamed(e.gun);
                const bulletspeed::Look one = bulletspeed::Decide(row, shot, 1.0f);
                notBack += !SameBits(one.what == What::kWrite ? one.to : one.now, e.game);
                for (const float g : kFactors) {
                    const bulletspeed::Look again = bulletspeed::Decide(row, shot, g);
                    const float wanted = bulletspeed::Wanted(e.game, e.real, g);
                    compounded += !SameBits(again.what == What::kWrite ? again.to : again.now, wanted);
                }
            }
        std::snprintf(what, sizeof(what), "b3 the rule, %d cases (each gun, 8 factors): slower %d, past its round's real speed %d, past its factor %d, faster when it "
                                          "can be (and only then) wrong %d; faster but not marked %d, its game speed not read back exactly %d, a written one a game "
                                          "speed %d; no faster but not the game's own to the bit %d; \"bulletspeed 1\" after not the game's own to the bit %d; a "
                                          "new factor after not from the game's own %d",
                      cases, slower, pastReal, pastFactor, notFaster, unmarked, wrongBack, gameLike, notGame, notBack, compounded);
        Check(slower == 0 && pastReal == 0 && pastFactor == 0 && notFaster == 0 && unmarked == 0 && wrongBack == 0 && gameLike == 0 && notGame == 0 &&
                  notBack == 0 && compounded == 0,
              what);
        // The guns the game already fires at their round's speed or faster: as the game has them at every factor.
        const char* const asGame[] = {"M9", "M1911", "Glock 18", ".44 Magnum", "UMP-45", "AS Val"};
        int changed = 0;
        for (const char* name : asGame) {
            const recoilguns::Row* row = RowNamed(name);
            const bulletspeed::Round* r = bulletspeed::RoundOf(row, row ? row->speed : 0.0f);
            for (const float f : kFactors)
                changed += !r || !SameBits(bulletspeed::Wanted(r->game, r->real, f), r->game);
        }
        std::snprintf(what, sizeof(what), "b3 the M9, the M1911, the Glock 18, the .44 Magnum, the UMP-45 and the AS Val (the game's own at or past their rounds' real speed): "
                                          "changed at some factor %d", changed);
        Check(changed == 0, what);
        // The default's own numbers for the guns the campaign puts in the hands most.
        struct Expect {
            const char* gun;
            float game, to;
        };
        const Expect kExpect[] = {{"M416", 600, 880}, {"M4A1", 580, 870}, {"AK-74M", 600, 900}, {"M249", 620, 915}, {"PKP", 560, 825},
                                  {"Mk11 Mod 0", 550, 790}, {"SVD", 530, 795}, {"M1014", 300, 400}, {"M1014", 450, 500}, {"AKS-74u", 440, 660},
                                  {"UMP-45", 320, 320}, {"MP-443", 320, 460}};
        int off = 0;
        for (const Expect& x : kExpect) {
            const bulletspeed::Round* r = bulletspeed::RoundOf(RowNamed(x.gun), x.game);
            off += !r || std::floor(bulletspeed::Wanted(r->game, r->real, bulletspeed::kDefault)) != x.to;
        }
        std::snprintf(what, sizeof(what), "b3 at the default: the M416 600 to 880, the M4A1 580 to 870, the AK-74M 600 to 900, the M249 620 to 915, the PKP 560 to "
                                          "825, the Mk11 550 to 790, the SVD 530 to 795, the M1014's buckshot 300 to 400 and flechettes 450 to 500, the AKS-74u 440 "
                                          "to 660, the UMP-45 320 as it is, the MP-443 320 to 460: off %d", off);
        Check(off == 0, what);
    }

    // ---- b4: launchers and scripted things left alone ----
    {
        int rows = 0, written = 0;
        for (const recoilguns::Row& r : recoilguns::kRows) {
            if (bulletspeed::BulletKind(r.kind))
                continue;
            ++rows;
            for (const float speed : {r.speed, 600.0f, 300.0f, 350.0f})
                for (const float f : kFactors) {
                    float shot[bulletspeed::kShotFloats];
                    Shot(shot, speed);
                    written += bulletspeed::Decide(&r, shot, f).what != What::kNotKnown;
                }
        }
        std::snprintf(what, sizeof(what), "b4 the %d rows of a launcher's kind or none (the M320, the SMAW, the Stinger, the Javelin, the AT4, the RPG-7, the mortar, "
                                          "grenades, the claymore, knives, the handcuffs, the M26, the dummy), at their own speed and at 600, 300 and 350, every "
                                          "factor: anything but left alone %d", rows, written);
        Check(rows >= 15 && written == 0, what);
        const recoilguns::Row* m416 = RowNamed("M416");
        float tilted[bulletspeed::kShotFloats], inherit[bulletspeed::kShotFloats], sideways[bulletspeed::kShotFloats], unknown[bulletspeed::kShotFloats],
            plain[bulletspeed::kShotFloats];
        Shot(tilted, 600.0f);
        tilted[5] = 0.01f;  // (the RPG-7's and the AT4's way)
        Shot(inherit, 600.0f);
        inherit[12] = 1.0f;
        Shot(sideways, 600.0f);
        sideways[8] = 5.0f;
        Shot(unknown, 610.0f);
        Shot(plain, 600.0f);
        const bool ok = bulletspeed::Decide(m416, tilted, 1.5f).what == What::kNotShot && bulletspeed::Decide(m416, inherit, 1.5f).what == What::kNotShot &&
                        bulletspeed::Decide(m416, sideways, 1.5f).what == What::kNotShot && bulletspeed::Decide(m416, unknown, 1.5f).what == What::kNotKnown &&
                        bulletspeed::Decide(nullptr, plain, 1.5f).what == What::kNotKnown && bulletspeed::Decide(m416, plain, 1.5f).what == What::kWrite;
        Check(ok, "b4 a tilted shot (a rocket's), one taking on the gun's speed, one with a sideways speed: never a bullet's; the M416 at 610 (not its own) and a "
                  "gun with no row: left alone; the M416's own shot at 600: written");
    }

    // ---- b5: the readers ----
    {
        int signatures = 0, lost = 0;
        for (const recoilguns::Row& r : recoilguns::kRows) {
            if (!bulletspeed::BulletKind(r.kind))
                continue;
            const recoilguns::Row* before = recoilguns::BySignature(r.rate, r.speed, r.magazine, r.pellets, r.sig);
            for (const float f : kFactors) {
                const bulletspeed::Round* round = bulletspeed::RoundOf(&r, r.speed);
                const float to = round ? bulletspeed::Wanted(round->game, round->real, f) : r.speed;
                ++signatures;
                lost += recoilguns::BySignature(r.rate, bulletspeed::Game(to), r.magazine, r.pellets, r.sig) != before;
            }
        }
        // skin.cpp's IsBulletSpeed's speeds (copied) and swayown.h's Mk11 550 m/s: every gun at them, made faster at every factor, read back as them.
        const float kSkinSpeeds[] = {600, 580, 650, 500, 610, 440, 320, 300, 450, 550, 620, 560};
        int skinLost = 0, skinCases = 0;
        for (const bulletspeed::Round& e : bulletspeed::kRounds)
            for (const float s : kSkinSpeeds)
                if (e.game == s)
                    for (const float f : kFactors) {
                        ++skinCases;
                        skinLost += bulletspeed::Game(bulletspeed::Wanted(e.game, e.real, f)) != s;
                    }
        std::snprintf(what, sizeof(what), "b5 recoil's signature from the speed as written, every gun of a bullet kind at every factor (%d): another row or none %d; "
                                          "the bullets' start's and the Mk11's speeds (skin.cpp, swayown.h), %d made faster: not read back %d",
                      signatures, lost, skinCases, skinLost);
        Check(signatures > 0 && lost == 0 && skinCases > 0 && skinLost == 0, what);
        const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
        const float notMarks[] = {0.0f, -0.0f, 1.0f, 40.0f, 300.0f, 333.0f, 600.0f, 650.0f, 1023.0f, 600.5f, 333.25f, 900.75f, 420.5f, 512.5f, 899.9f,
                                  -870.56640625f, nan, inf, -inf, 5000.5f, 300.29296875f /* 300 + 300/1024: not faster */,
                                  2000.5859375f /* 600's mark past 3 times */, 870.5f};
        int marks = 0;
        for (const float v : notMarks)
            marks += bulletspeed::Written(v) || !(SameBits(bulletspeed::Game(v), v) || (v != v && bulletspeed::Game(v) != bulletspeed::Game(v)));
        std::snprintf(what, sizeof(what), "b5 %zu floats that aren't the mod's mark (whole numbers, halves and quarters, a mark's fraction on a speed no faster or "
                                          "past 3 times, a NaN, the infinities): read as one, or changed by Game, %d",
                      std::size(notMarks), marks);
        Check(marks == 0, what);
    }

    // ---- b6: the step on made-up memory ----
    {
        // Each gun's FiringFunctionData, as ammo.cpp walks them: the shot at +0x60 read, its speed at +0x88 written where Decide says.
        struct Data {
            const char* gun;
            float game;
            alignas(4) unsigned char bytes[0x200];
        };
        Data guns[] = {{"M416", 600.0f, {}}, {"M4A1", 580.0f, {}}, {"SVD", 530.0f, {}}, {"M1014", 450.0f, {}}, {"M9", 380.0f, {}}, {"SMAW", 40.0f, {}},
                       {"AT4", 40.0f, {}}, {"M320", 45.0f, {}}, {"Handcuffs", 350.0f, {}}};
        for (Data& d : guns) {
            std::memset(d.bytes, 0xCD, sizeof(d.bytes));
            float shot[bulletspeed::kShotFloats];
            Shot(shot, d.game);
            if (std::strcmp(d.gun, "SMAW") == 0 || std::strcmp(d.gun, "AT4") == 0)
                shot[5] = 0.01f, shot[0] = -0.3f, shot[2] = 2.0f;  // (a rocket's shot: its own start, its way tilted)
            std::memcpy(d.bytes + bulletspeed::kShotAt, shot, sizeof(shot));
        }
        auto speedOf = [](const Data& d) {
            float v;
            std::memcpy(&v, d.bytes + bulletspeed::kSpeedAt, sizeof(v));
            return v;
        };
        auto step = [&](float factor) {
            int writes = 0;
            for (Data& d : guns) {
                float shot[bulletspeed::kShotFloats];
                std::memcpy(shot, d.bytes + bulletspeed::kShotAt, sizeof(shot));
                const bulletspeed::Look l = bulletspeed::Decide(RowNamed(d.gun), shot, factor);
                if (l.what == What::kWrite) {
                    std::memcpy(d.bytes + bulletspeed::kSpeedAt, &l.to, sizeof(l.to));
                    ++writes;
                }
            }
            return writes;
        };
        auto untouched = [&]() {
            int bad = 0;
            for (const Data& d : guns) {
                for (size_t i = 0; i < sizeof(d.bytes); ++i)
                    if ((i < bulletspeed::kShotAt || i >= bulletspeed::kShotAt + bulletspeed::kShotFloats * 4) && d.bytes[i] != 0xCD)
                        ++bad;
                const bool alone = std::strcmp(d.gun, "SMAW") == 0 || std::strcmp(d.gun, "AT4") == 0 || std::strcmp(d.gun, "M320") == 0 ||
                                   std::strcmp(d.gun, "Handcuffs") == 0 || std::strcmp(d.gun, "M9") == 0;
                if (alone && !SameBits(speedOf(d), d.game))
                    ++bad;
            }
            return bad;
        };
        const int first = step(1.5f), second = step(1.5f);
        const bool fast = std::floor(speedOf(guns[0])) == 880.0f && std::floor(speedOf(guns[1])) == 870.0f && std::floor(speedOf(guns[2])) == 795.0f &&
                          std::floor(speedOf(guns[3])) == 500.0f;
        // The bullets' start (skin.cpp) writes the M416's shot's start each frame: still a bullet's shot, its speed as written.
        const float start[3] = {0.02f, -0.05f, 0.7f};
        std::memcpy(guns[0].bytes + bulletspeed::kShotAt, start, sizeof(start));
        const int withStart = step(1.5f);
        const int two = step(2.0f);
        const bool twice = std::floor(speedOf(guns[0])) == 880.0f && std::floor(speedOf(guns[1])) == 880.0f && std::floor(speedOf(guns[2])) == 830.0f &&
                           std::floor(speedOf(guns[3])) == 500.0f;
        const int back = step(1.0f);
        bool exact = true;
        for (const Data& d : guns)
            exact = exact && SameBits(speedOf(d), d.game);
        const int third = step(1.0f);
        std::snprintf(what, sizeof(what), "b6 nine guns' data at 1.5: %d written (the M416, the M4A1, the SVD, the M1014's flechettes), then %d; the M416 880, the M4A1 870, "
                                          "the SVD 795, the flechettes 500 %d; with the bullets' start written into the M416's shot %d more; at 2: %d rewritten (the "
                                          "M4A1 and the SVD; the M416 and the flechettes at their rounds' speed already) %d; at 1: %d put back, every speed the "
                                          "game's to the bit %d, then %d; nothing else in the data, the launchers', the handcuffs' or the M9's speed touched: %d",
                      first, second, fast, withStart, two, twice, back, exact, third, untouched());
        Check(first == 4 && second == 0 && fast && withStart == 0 && two == 2 && twice && back == 4 && exact && third == 0 && untouched() == 0, what);
    }

    // ---- What a player feels at the default ----
    std::printf("\nAt the default (bulletspeed %.1f): each gun's bullets, m/s, the time to 100 m and the drop there (the game's gravity, whatever it is, "
                "against the game's own drop)\n",
                static_cast<double>(bulletspeed::kDefault));
    for (const bulletspeed::Round& e : bulletspeed::kRounds) {
        const float to = std::floor(bulletspeed::Wanted(e.game, e.real, bulletspeed::kDefault));
        std::printf("  %-11s %4.0f -> %4.0f (real %4.0f): 100 m in %3.0f ms (was %3.0f), drop %3.0f%% of the game's\n", e.gun, static_cast<double>(e.game),
                    static_cast<double>(to), static_cast<double>(e.real), 100000.0 / to, 100000.0 / e.game,
                    100.0 * (static_cast<double>(e.game) * e.game) / (static_cast<double>(to) * to));
    }
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
