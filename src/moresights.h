#pragma once
// Kaffarov's sights that had no lens: the RX01 on the SCAR-H and on the M27 IAR (weapon.txt "rx01guns 1"), the M145 (the machine gunners' and heavy
// mercenaries' scope, "m145sight 1") and the IRNV night sight on dropped guns ("irnvsight 1"). Every number is worked out from the game's own files
// (docs/research/kaffarov-guns.md, "The sights"); none was read in the running game, so each word is off by default until a film has shown its sight. A word
// off: the sight has no row at all, everything as before. (The night sight's row also comes with its picture, "thermal", on with no line: kaffarovwords.h.)
//
// How they were worked out: the sight's glass, body and marks from its meshes (src/moresightmodels.h, by tools/moresights.py); how far behind them the game
// has the zoomed eye from the gun's own zoomed eye and the two offsets of its blueprint (tools/zoomeye.h's sum, which had ten sights right to 0.6 mm); the
// projections from the zoom's field of view and the sight's ZoomRenderFov. The marks are baked as every other sight's (rx01.h's Baked arithmetic): each
// point's slope from the sight's line as the game's own zoomed picture shows it.
//
// Pure, no game: skin.cpp has the two rows (kHeldSights) and asks Rx01 for the RX01's; tools/moresightstest.cpp runs it.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdio>

#include "irnvsight.h"
#include "moresightmodels.h"
#include "rx01.h"
#include "scopemarks.h"
#include "sightmodels.h"
#include "weaponwords.h"

namespace moresights {

constexpr bool kOnByDefault = false;  // each of the three words without its line
inline std::atomic<bool> g_rx01{kOnByDefault}, g_m145{kOnByDefault}, g_irnv{kOnByDefault};

// weapon.txt's reader: a line of these three words (true).
struct Words {
    bool rx01 = kOnByDefault, m145 = kOnByDefault, irnv = kOnByDefault;
};
inline bool ReadWord(const char* line, Words& w) {
    const auto word = [&](const char* name, int length, bool& value) {
        const char* at = weaponwords::WordAt(line, name);
        if (!at)
            return false;
        int n = 1;
        sscanf_s(at + length, "%d", &n);
        value = n != 0;
        return true;
    };
    return word("rx01guns", 8, w.rx01) || word("m145sight", 9, w.m145) || word("irnvsight", 9, w.irnv);
}

// The marks' triangles baked: each point's slope from the line (the eye's, along the bone's z), in the world's terms (sightmodels::Baked).
template <size_t N, size_t V>
constexpr std::array<scopemarks::Vertex, N> Bake(const sightmodels::Vertex (&vertex)[V], const uint8_t (&index)[N], const float* eye, float scale) {
    std::array<scopemarks::Vertex, N> out{};
    for (size_t i = 0; i < N; ++i)
        out[i] = sightmodels::Baked(vertex[index[i]], eye, scale);
    return out;
}
template <size_t N>
constexpr float ReachOf(const std::array<scopemarks::Vertex, N>& marks) {
    float most = 0.0f;
    for (const scopemarks::Vertex& v : marks) {
        const float x = v.x < 0.0f ? -v.x : v.x, y = v.y < 0.0f ? -v.y : v.y;
        most = most > x ? most : x;
        most = most > y ? most : y;
    }
    return most;
}

// ------------------------------------------------------- the RX01 on two guns more -------------------------------------------------------
// As rx01.h's own rows (its comment tells what each number is): the dot's distance worked out, its line the gun's sights'. A gun that gets a row of its own
// in rx01.h has that one instead.
inline constexpr rx01::OnGun kRx01[] = {
    // The SCAR-H: its zoomed eye with the RX01 at z 0.1479 (its irons' 0.1603, its own offset 0.1, the RX01's 0.3), the dot's socket (0 0.0756 0.5082).
    // Up 0.05.
    {"SCAR-H", 15030, rx01::kWeapon, rx01::kWorld, rx01::Known::kWorkedOut, {0.0f, 0.03451f, -0.3603f}, {0.0f, -0.000873f, 1.0f}},
    // The M27 IAR: the eye at z 0.1342 (its irons' 0.136, the RX01's offset 0.029), the dot's socket (0 0.0760 0.5970). Up 0.77.
    {"M27 IAR", 13392, rx01::kWeapon, rx01::kWorld, rx01::Known::kWorkedOut, {0.0f, 0.0404f, -0.4628f}, {0.0f, -0.0134f, 1.0f}},
};
inline constexpr std::array<rx01::Dot, 2> kRx01Dots = {rx01::Bake(kRx01[0]), rx01::Bake(kRx01[1])};
constexpr scopemarks::Marks Rx01Marks(size_t g) {
    return {nullptr, 0, kRx01Dots[g].data(), static_cast<int>(kRx01Dots[g].size()), {rx01::kColour[0], rx01::kColour[1], rx01::kColour[2]}, rx01::Reach(kRx01Dots[g])};
}
inline constexpr scopemarks::Marks kRx01Marks[2] = {Rx01Marks(0), Rx01Marks(1)};
// The marks of a sight (by its body's draw) on a gun: only the RX01's, on these two, with the word on. nullptr: none of this file's (skin.cpp goes on as ever).
inline const scopemarks::Marks* Rx01(unsigned sightCount, unsigned sightStart, unsigned gunBody) {
    if (!g_rx01.load(std::memory_order_relaxed) || sightCount != rx01::kBody[0] || sightStart != rx01::kBody[1] || rx01::On(gunBody))
        return nullptr;
    for (size_t g = 0; g < std::size(kRx01); ++g)
        if (kRx01[g].body == gunBody)
            return &kRx01Marks[g];
    return nullptr;
}

// ------------------------------------------------------------- the M145 -------------------------------------------------------------
// A closed tube with a round glass, flat at z -0.0488, 14.4 mm round (0 0.0366): the game zooms it from 55 to 20 degrees, 2.95 times. Its glass's draw
// (48/0) is the PK-A's too: the row whose body was drawn last has it (sightpick.h). Zoomed the game swaps in its black cross, its figures and the dark ring at
// its edge; unzoomed it draws no mark. The zoomed eye behind its bone: 23.9 cm on the M60E4, 24.0 on the Type 88, 23.8 on the USAS-12 and the RPK-74M, 24.7 on
// the G3A3; baked once from 23.95 (the other rows' rule: under 4 % off on every gun). Never on the M60E4 and the Type 88 (kM145NotOn): the belt fed guns'
// own table (beltsights.h, with their rows) has theirs, and two rows of one sight on a gun would each take its draws.
inline constexpr unsigned kM145Body[2] = {6162, 48}, kM145Depth[2] = {6162, 6210}, kM145Glass[2] = {48, 0};
inline constexpr float kM145Eyepiece[3] = {0.0f, 0.0366f, -0.0488f};
inline constexpr float kM145Radius = 0.0142f, kM145Power = 2.95f;
inline constexpr float kM145Eye[3] = {0.0f, 0.0366f, -0.2395f};
inline constexpr unsigned kM145NotOn[2] = {25248, 20703};
inline constexpr float kM145Weapon = 7.595754f, kM145World = 5.671282f;  // 1 / tan(15 / 2), 1 / tan(20 / 2)
inline constexpr auto kM145Dark = Bake(moresightmodels::kM145, moresightmodels::kM145Index, kM145Eye, kM145Weapon / kM145World);
inline constexpr scopemarks::Marks kM145Marks{kM145Dark.data(), static_cast<int>(kM145Dark.size()), nullptr, 0, {0.0f, 0.0f, 0.0f}, ReachOf(kM145Dark)};

// ------------------------------------------------------------- the IRNV -------------------------------------------------------------
// The night sight on dropped guns (the shotgunners', the RPK-74M's): a closed tube with a screen at its back, 12.4 mm round (0 0.0390) at z
// -0.0828, that the game never sees through unzoomed. The game zooms it as its irons, from 55 to 40 degrees: 1.43 times. Being a screen in a closed tube it
// gets the scope's picture (scopezoom::Lens::magnified, as the Javelin's CLU at the same 1.43): a hole through it would be a square one, the tube's inside
// round it. Its dot is the RX01's shader's, red, each gun's own size by where its socket is. The two rifles with the level's own 8.5x night scope (the M40A5, the
// M82A3) are never this row's (kIrnvNotOn): theirs is a row of their own; nor is the Type 88, whose own is the belt fed guns' (beltsights.h).
// Where it is and how much it magnifies: irnvsight.h, once for both rows.
inline constexpr const auto &kIrnvBody = irnvsight::kBody, &kIrnvDepth = irnvsight::kDepth, &kIrnvGlass = irnvsight::kGlass;
inline constexpr const auto& kIrnvEyepiece = irnvsight::kEyepiece;
inline constexpr float kIrnvRadius = irnvsight::kRadius, kIrnvPower = irnvsight::PowerOn(0);
inline constexpr unsigned kIrnvNotOn[3] = {irnvsight::kM40A5, irnvsight::kM82A3, 20703};
inline constexpr float kIrnvWeapon = 5.671282f, kIrnvWorld = 2.747477f;  // 1 / tan(20 / 2), 1 / tan(40 / 2)
struct IrnvOn {
    const char* gun;
    unsigned body;
    bool littleDot;
    float back;  // the zoomed eye behind its dot's bone, metres
};
inline constexpr IrnvOn kIrnvOn[] = {
    {"DAO-12", 14559, true, 0.2186f},  // (first: a gun with no row here has this one's dot)
    {"USAS-12", 14136, false, 0.4087f},
    {"RPK-74M", 24492, false, 0.6913f},
};
constexpr std::array<scopemarks::Vertex, 60> IrnvDot(const IrnvOn& on) {
    const float eye[3] = {-0.0000635f, 0.0389709f, -on.back};  // (its own middle on the line)
    return on.littleDot ? Bake(moresightmodels::kIrnvDotSmall, moresightmodels::kIrnvDotSmallIndex, eye, kIrnvWeapon / kIrnvWorld)
                    : Bake(moresightmodels::kIrnvDot, moresightmodels::kIrnvDotIndex, eye, kIrnvWeapon / kIrnvWorld);
}
inline constexpr std::array<scopemarks::Vertex, 60> kIrnvDots[] = {IrnvDot(kIrnvOn[0]), IrnvDot(kIrnvOn[1]), IrnvDot(kIrnvOn[2])};
constexpr scopemarks::Marks IrnvMarks(size_t g) {
    return {nullptr, 0, kIrnvDots[g].data(), static_cast<int>(kIrnvDots[g].size()), {rx01::kColour[0], rx01::kColour[1], rx01::kColour[2]}, ReachOf(kIrnvDots[g])};
}
inline constexpr scopemarks::Marks kIrnvMarks[] = {IrnvMarks(0), IrnvMarks(1), IrnvMarks(2)};
static_assert(std::size(kIrnvMarks) == std::size(kIrnvOn));
constexpr const scopemarks::Marks* IrnvMarksOn(unsigned gunBody) {
    for (size_t g = 0; g < std::size(kIrnvOn); ++g)
        if (kIrnvOn[g].body == gunBody)
            return &kIrnvMarks[g];
    return &kIrnvMarks[0];
}
constexpr const char* IrnvWhyNot(unsigned) { return nullptr; }  // (never refused: with its word off it has no row)

// A sight with its own picture though it magnifies less than a scope does (a screen in a closed tube).
constexpr bool OwnPicture(unsigned sightCount, unsigned sightStart) { return sightCount == kIrnvBody[0] && sightStart == kIrnvBody[1]; }

}  // namespace moresights
