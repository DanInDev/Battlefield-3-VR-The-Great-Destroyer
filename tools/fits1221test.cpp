// The hands fitted again on 2026-12-21 (src/fits1221.h, weapon.txt "fits1221"), without the game:
//   W1  the word: on without its line (the owner's yes of 2026-12-22), on with "fits1221 1" or the word alone, off with 0; a word it's inside of isn't it
//   W2  off: every gun's row and every front hand's is the very one asked of (the pointer), every row of the list included
//   W3  on: a row's copy differs from it in its hands' tables alone, those the list's; the same copy each time; a gun with none of them, itself; a copy's
//       own row told again (RowOf: hands.cpp keeps a gun's chamber by it as the word is switched). The 870's front hand only in place of its own, so its hold
//       point stays its row's with "fronthold" on
//   T1  each table: a turn and a move, each of its bones a turn, each joint in its place on the bone before it (stretch.h: no finger pulled off or squeezed)
//   T3  the hand where its gun lets it be taken: the SCAR-H's within handmag.cpp's reach of its magazine's grab, the 870's middle by the point it's held at
//       (the others' take, pull and seat: heldmagfitstest, otherhandfitstest, leverfingersfitstest, the same tests on these tables)
//   T2  each table's own first line (its header's): nothing past 1.5 mm on any hand it was measured on
//   S1  skin.cpp's wiring: read with the file and with no file, its line taken out of the chain, the two places it's given
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/fits1221.h"
#include "../src/magposes.h"
#include "../src/stretch.h"

// (log.cpp's, not wanted here: what was said is kept.)
static std::string g_said;
void Log(const char* format, ...) {
    va_list list;
    va_start(list, format);
    char text[1024];
    std::vsnprintf(text, sizeof(text), format, list);
    va_end(list);
    g_said += text, g_said += '\n';
}

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}

bool Turn(const float* m) {
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (!(std::fabs(d - (i == j ? 1.0f : 0.0f)) < 1e-3f))
                return false;
        }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return std::fabs(det - 1.0f) < 2e-3f && std::isfinite(m[3]) && std::isfinite(m[7]) && std::isfinite(m[11]);
}
bool Has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }

// A row with one of its tables the list's nth.
handmag::Gun RowWith(const fits1221::Swap& s, int where, handmag::BeltGun& belt) {
    handmag::Gun g{};
    static const float kOther[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    g.hold = g.leverHold = g.leverUnderHold = g.rightLever[0].hold = g.rightLever[1].hold = kOther;
    belt = handmag::BeltGun{};
    belt.lidHold = kOther, belt.lidSlideMost = 0.21f;
    g.belt = &belt;
    const float** const at[6] = {&g.hold, &g.leverHold, &g.leverUnderHold, &g.rightLever[0].hold, &g.rightLever[1].hold, &belt.lidHold};
    *at[where] = s.was;
    return g;
}
const float* TableOf(const handmag::Gun& g, int where) {
    const float* const at[6] = {g.hold, g.leverHold, g.leverUnderHold, g.rightLever[0].hold, g.rightLever[1].hold, g.belt->lidHold};
    return at[where];
}

}  // namespace

int main() {
    using namespace fits1221;
    Check(!On() && g_said.empty(), "W1 none given before the words are read, nothing said");
    Read("vanknock 1\nscarh 1\n");
    Check(On() && kOnByDefault && Has(g_said, "fits1221 1, the default"), "W1 on without its line, said once");
    Read("fits1221 0\n");
    Read("vanknock 1\nfits1221 1\nscarh 1\n");
    const bool one = On() && Has(g_said, "fits1221 1");
    Read("fits1221 0\n");
    Read("fits1221\n");
    const bool alone = On();
    const size_t said = g_said.size();
    Read("fits1221 1\n");
    const bool once = g_said.size() == said;
    Read("fits1221 0\n");
    const bool zero = !On();
    Read("xfits1221 0\n");
    const bool other = On();
    Read("fits1221 0\n");
    Check(one && alone && once && zero && other && !On(), "W1 on with 1 or the word alone, off with 0; 0 in another word isn't it; said as it changes, once");

    bool off = true, on = true, first = true, tables = true;
    int swaps = 0;
    static std::vector<handmag::Gun> rows(std::size(kSwaps) * 6);
    static std::vector<handmag::BeltGun> belts(rows.size());
    for (size_t i = 0; i < std::size(kSwaps); ++i) {
        const Swap& s = kSwaps[i];
        if (!s.was)
            continue;
        ++swaps;
        for (size_t j = 0; j < i; ++j)
            on = on && kSwaps[j].was != s.was;
        off = off && Of(&rows[i]) == &rows[i];
        for (int where = 0; where < 6; ++where) {
            const size_t at = i * 6 + static_cast<size_t>(where);
            rows[at] = RowWith(s, where, belts[at]), rows[at].belt = &belts[at];
            handmag::Gun to{};
            handmag::BeltGun belt{};
            const bool any = Swapped(rows[at], to, belt);
            for (int other = 0; other < 6; ++other)
                on = on && TableOf(to, other) == (other == where ? s.hold : TableOf(rows[at], other));
            on = on && any && to.leverTravel == rows[at].leverTravel && (where != 5 || (belt.lidFingers == s.fingers && belt.lidSlideMost == (s.lidSlideMost > 0.0f ? s.lidSlideMost : 0.21f)));
        }
        first = first && s.hold && s.fingers;
        if (!s.hold || !s.fingers)
            continue;
        tables = tables && Turn(s.hold);
        for (int b = 0; b < handpose::kBones; ++b)
            tables = tables && Turn(s.fingers[b]);
        tables = tables && !stretch::CheckTable(nullptr, s.fingers).bad;
    }
    tables = tables && !stretch::CheckTable(nullptr, kScarhMag.fingers).bad;
    for (const fronthold::Fitted& k : kFronts)
        tables = tables && !stretch::CheckTable(nullptr, k.fingers).bad;
    char what[256];
    char said2[96];
    std::snprintf(said2, sizeof(said2), "Hands: %d of the hands", Swaps());
    Check(Swaps() > 0 && Fronts() > 0 && Swaps() == swaps + (kScarhMag.hold ? 1 : 0) && Has(g_said, said2), "W1 the list isn't empty, and its line says how many there are");
    Check(off, "W2 off: every row is the very one asked of");
    std::snprintf(what, sizeof(what), "W3 on: each of the list's %d tables stands in for its own wherever a row has it, and nothing else of the row changes; none listed twice", swaps);
    Check(on && first, what);
    static handmag::Gun plain{};
    Read("fits1221 1\n");
    bool copies = Of(&plain) == &plain && Of(nullptr) == nullptr;
    if (swaps) {
        const handmag::Gun* a = Of(&rows[rows.size() - 6]);
        copies = copies && a != &rows[rows.size() - 6] && a == Of(&rows[rows.size() - 6]) && RowOf(a) == &rows[rows.size() - 6];
    }
    copies = copies && RowOf(&plain) == &plain && RowOf(nullptr) == nullptr && RowOf(&rows[0]) == &rows[0];
    if (kScarhMag.hold) {
        const handmag::Gun* a = Of(&scarhrows::kMag);
        copies = copies && a->hold == kScarhMag.hold && a->fingers == kScarhMag.fingers && a->leverTravel == scarhrows::kMag.leverTravel && Turn(a->hold);
    }
    Check(copies, "W3 on: a gun with none of them is itself; one with is the same copy each time; the SCAR-H's magazine has its own");
    bool fronts = true;
    for (const fronthold::Fitted& f : fronthold::kFitted) {
        const fronthold::Fitted* to = Front(&f, f.gunBody);
        bool listed = false;
        for (const fronthold::Fitted& k : kFronts)
            listed = listed || k.gunBody == f.gunBody;
        fronts = fronts && to && to->gunBody == f.gunBody && (to != &f) == listed && Turn(to->hold) && to->leftPalm[2] > 0.2f;
        for (int b = 0; b < handpose::kBones; ++b)
            fronts = fronts && Turn(to->fingers[b]);
    }
    fronts = fronts && Front(nullptr, 1) == nullptr;
    for (const fronthold::Fitted& k : kFronts)  // (one a gun; given where the gun has no row of its own as well)
        fronts = fronts && k.gunBody && (k.gunBody == r870rows::kBody ? Front(nullptr, k.gunBody) == nullptr && Front(&fronthold::kR870, k.gunBody) == &k : Front(nullptr, k.gunBody) == &k);
    Read("fits1221 0\n");
    for (const fronthold::Fitted& f : fronthold::kFitted)
        fronts = fronts && Front(&f, f.gunBody) == &f;
    for (const fronthold::Fitted& k : kFronts)
        fronts = fronts && Front(nullptr, k.gunBody) == nullptr;
    if (swaps)
        fronts = fronts && Of(&rows[rows.size() - 6]) == &rows[rows.size() - 6];
    Check(fronts, "W3 the front hands likewise, and all of them their own again with the word off");
    Check(tables, "T1 each table a turn and a move, each bone a turn and in its joint");

    // T3: the hand's middle on the gun (as handmag.cpp's kGrabReach and kGrabForward take it, and pumptest's S8 the 870's).
    const auto middle = [](const float* h, float* out) {
        const float m[3] = {0.537f - h[3], 1.098f - h[7], 0.207f - h[11]};
        for (int i = 0; i < 3; ++i)
            out[i] = h[i] * m[0] + h[4 + i] * m[1] + h[8 + i] * m[2];
    };
    const auto apart = [](const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); };
    float scarh[3], pump[3];
    middle(kScarhMag.hold, scarh);
    const float reach = apart(scarh, scarhrows::kMag.grab), forward = scarh[2] - scarhrows::kMag.grab[2];
    float slip = 0.0f;
    for (const fronthold::Fitted& k : kFronts)
        if (k.gunBody == r870rows::kBody)
            middle(k.hold, pump), slip = apart(pump, r870rows::kLeftPalm);
    std::snprintf(what, sizeof(what), "T3 the SCAR-H's hand %.1f cm from its magazine's grab, %.1f ahead of it (taken within 9, and 4.5 ahead); the 870's %.1f mm from where it's held (15 at most)", reach * 100.0f,
                  forward * 100.0f, slip * 1000.0f);
    Check(reach < 0.085f && forward < 0.040f && slip < 0.015f, what);

    // T2: the headers' own words.
    std::ifstream list("src/fits1221_tables.h", std::ios::binary);
    std::stringstream text;
    text << list.rdbuf();
    int headers = 0, past = 0;
    std::string bad;
    for (size_t at = text.str().find("#include \"magposes/f1221/"); at != std::string::npos; at = text.str().find("#include \"magposes/f1221/", at + 1)) {
        const std::string all = text.str(), name = all.substr(at + 10, all.find('"', at + 10) - at - 10);
        std::ifstream h("src/" + name, std::ios::binary);
        std::string line, whole{std::istreambuf_iterator<char>(h), std::istreambuf_iterator<char>()};
        ++headers;
        const size_t most = whole.find("the deepest anywhere ");
        const float mm = most == std::string::npos ? 99.0f : std::strtof(whole.c_str() + most + 21, nullptr);
        if (!(mm <= 1.5f))
            ++past, bad += " " + name;
    }
    std::snprintf(what, sizeof(what), "T2 each of the %d headers says its deepest on every hand it was measured on, none past 1.5 mm%s", headers, bad.c_str());
    if (list.good() || headers)
        Check(!past, what);
    else
        std::printf("SKIP  T2 (run from the project folder)\n");

    std::ifstream skinFile("src/skin.cpp", std::ios::binary);
    std::stringstream skinText;
    skinText << skinFile.rdbuf();
    const std::string skin = skinText.str();
    if (skin.empty())
        std::printf("SKIP  S1 (run from the project folder)\n");
    else
        Check(Has(skin, "fits1221::Read(text);") && Has(skin, "fits1221::Read(\"\");") && Has(skin, "weaponwords::WordAt(line, \"fits1221\")") && Has(skin, "fits1221::Of(mag->gun)") &&
                  Has(skin, "fits1221::Front(fronthold::On(gunBody), gunBody)") && Has(skin, "fits1221::Front(&fronthold::kR870, r870rows::kBody)"),
              "S1 skin.cpp reads the word with the file and without one, keeps its line from the rest of the chain, and gives the rows through it");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
