// A foregrip on a held gun, without the game: src/foregrips.h's rows (the GIGN's SG 553 and G36C, the upper office's AK-74M) against the game's own
// recordings with one on (2026-12-16: build\survey\SG553LB_foregrip.bin, G36C_foregrip.bin, AK74M_foregrip.bin), and the places in skin.cpp that take the
// left palm from them. Each check prints PASS or FAIL, SKIP with what's missing; then the totals. The exit code is the number failed. Reads only.
//   g1  each gun's left palm with it on: the game's own (Dima's gloves' left palm, entry 4, skin.cpp's palm point) on the gun's frame, the median of the
//       recording's frames with both draws: the row's to 1 mm; 95 of 100 frames within 5 mm of it (the first quick way asks 15 mm: rigsettle.h); the
//       gun's row's palm, without one, more than 4 cm off it
//   g2  its own two draws: its depth pass in every frame with the gun, its colour draw in all but a few; its bone 0 on the frame the row's to 1 mm in
//       every one, unturned (AtPlace takes it; 2 cm off it doesn't)
//   g3  no other draw of the three recordings, nor of the guns' others (SG553LB_partial, G36C_partial, the upper office's AK-74M without one), has its
//       depth pass's count and start
//   g4  On: these three guns and no other of the mod's
//   s1  skin.cpp: the draw noted (its depth pass, or its colour draw at its place), forgotten with the gun, taken for the left palm in the three places
//       together (RigSettleRest, HeldPalms, HeldNow) and nowhere is the row's own left for the hand's place; its two draws the gun's own on the three
//       guns (kHeldParts: a first flight to a hand has it)
// Usage: foregriptest [build folder [src folder]]   (the recordings' folder: build by default; the sources: this program's ..\src by default)

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/foregrips.h"
#include "../src/g36crows.h"
#include "../src/sg553rows.h"
#include "streetrec.h"

namespace {

using namespace streetrec;

struct Gun {
    const char* name;
    const char* with;     // build\survey\<this>.bin: with the foregrip on
    const char* without;  // ... the same gun without one
    unsigned body, start;
    int frame;            // its frame's entry
    float rowPalm[3];     // its row's left palm (skin.cpp's kHeldKinds)
};
const Gun kGuns[] = {
    {"SG 553", "SG553LB_foregrip", "SG553LB_partial", sg553rows::kBody, sg553rows::kBodyStart, sg553rows::kFrameBone,
     {sg553rows::kLeftPalm[0], sg553rows::kLeftPalm[1], sg553rows::kLeftPalm[2]}},
    {"G36C", "G36C_foregrip", "G36C_partial", g36crows::kBody, g36crows::kBodyStart, g36crows::kFrameBone,
     {g36crows::kLeftPalm[0], g36crows::kLeftPalm[1], g36crows::kLeftPalm[2]}},
    {"AK-74M", "AK74M_foregrip", "AK74M_partial", 21723, 0, 2, {0.001f, -0.031f, 0.548f}},
};

int CountOf(const std::string& text, const std::string& what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size()))
        ++n;
    return n;
}

void Recordings(const std::string& dir) {
    for (const Gun& gun : kGuns) {
        char what[500];
        const foregrips::Fitted* f = foregrips::On(gun.body);
        const std::string path = dir + "\\survey\\" + gun.with + ".bin";
        std::vector<Frame> frames;
        if (!f || !Load(path, frames)) {
            Skip("g1", "no " + path + " (tools\\allrec.ps1 in Comrades with one of these on the gun)");
            Skip("g2", "no " + path);
            Skip("g3", "no " + path);
            continue;
        }
        GunSpec g{};
        g.name = gun.name;
        g.body = gun.body, g.bodyStart = gun.start, g.bodyEntries = gun.frame + 1, g.frame = gun.frame;
        const std::vector<size_t> body = WithBody(frames, g);
        // The palm, every frame with the gun and his gloves.
        std::vector<std::vector<float>> lefts;
        for (size_t i : body) {
            float r[3], l[3];
            if (PalmsOn(frames[i], g, kDima, g.frame, r, l))
                lefts.push_back({l[0], l[1], l[2]});
        }
        float median[3] = {}, spread = 0.0f;
        if (!lefts.empty())
            MedianOf(lefts, median, spread);
        size_t near5 = 0;
        for (const std::vector<float>& l : lefts)
            near5 += Distance(l.data(), f->leftPalm) <= 0.005f ? 1 : 0;
        const float off = Distance(median, f->leftPalm), apart = Distance(gun.rowPalm, f->leftPalm);
        std::snprintf(what, sizeof(what),
                      "%s: the game's left palm with the foregrip on (%.4f %.4f %.4f), %zu frames: the row's %.2f mm off (1 wanted), %.1f%% of the frames within 5 mm of it, "
                      "the furthest %.1f; the gun's own row %.1f cm off",
                      gun.name, median[0], median[1], median[2], lefts.size(), off * 1000.0f, lefts.empty() ? 0.0 : 100.0 * near5 / lefts.size(), spread * 1000.0f,
                      apart * 100.0f);
        Check(lefts.size() > 300 && off <= 0.001f && near5 * 100 >= lefts.size() * 95 && apart > 0.04f, "g1", what);
        // Its draws.
        size_t depths = 0, colours = 0, off1 = 0, others = 0;
        float most = 0.0f, turned = 0.0f;
        for (size_t i : body) {
            const Record* b = Find(frames[i], g.body, g.bodyStart, g.bodyEntries);
            const Record* draws[2] = {Find(frames[i], foregrips::kDepth[0], foregrips::kDepth[1], 1), Find(frames[i], foregrips::kDraw[0], foregrips::kDraw[1], 1)};
            depths += draws[0] ? 1 : 0, colours += draws[1] ? 1 : 0;
            for (const Record* d : draws) {
                if (!d)
                    continue;
                float on[12];
                Relative(Entry(*b, g.frame), Entry(*d, 0), on);
                const float at[3] = {on[3], on[7], on[11]};
                const float unturned[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
                most = std::max(most, Distance(at, f->bone)), turned = std::max(turned, TurnBetween(on, unturned) / kDegree);
                off1 += foregrips::AtPlace(*f, on) ? 0 : 1;
                on[11] += 0.02f;
                others += foregrips::AtPlace(*f, on) ? 1 : 0;
            }
        }
        std::snprintf(what, sizeof(what),
                      "%s: %zu frames with the gun: the foregrip's depth pass in %zu, its colour draw in %zu; its bone 0 on the frame at most %.2f mm from the row's place "
                      "(1 wanted), %.2f degrees turned; AtPlace misses %zu, takes %zu of them 2 cm off",
                      gun.name, body.size(), depths, colours, most * 1000.0f, turned, off1, others);
        Check(depths == body.size() && colours + 5 >= body.size() && most <= 0.001f && turned < 0.2f && off1 == 0 && others == 0, "g2", what);
        // The same gun without one.
        std::vector<Frame> bare;
        const std::string barePath = dir + "\\survey\\" + gun.without + ".bin";
        if (!Load(barePath, bare)) {
            Skip("g3", "no " + barePath);
            continue;
        }
        size_t strays = 0, colour = 0;
        for (const Frame& frame : bare)
            for (const Record& r : frame.records) {
                strays += foregrips::IsDepth(static_cast<unsigned>(r.head[0]), static_cast<unsigned>(r.head[3]), 0) ? 1 : 0;
                colour += foregrips::IsColour(static_cast<unsigned>(r.head[0]), static_cast<unsigned>(r.head[3]), 0) ? 1 : 0;
            }
        std::snprintf(what, sizeof(what), "%s without one (%s.bin, %zu frames): %zu draws with its depth pass's count and start (none wanted), %zu with its colour draw's", gun.name,
                      gun.without, bare.size(), strays, colour);
        Check(strays == 0, "g3", what);
    }
}

void Rows() {
    const unsigned others[] = {24492, 16188, 21585, 23064, 17991, 19314, 20298, 17013, 18720, 24186, 0};
    bool ok = foregrips::On(sg553rows::kBody) && foregrips::On(g36crows::kBody) && foregrips::On(21723);
    for (unsigned o : others)
        ok = ok && !foregrips::On(o);
    Check(ok && std::size(foregrips::kFitted) == 3, "g4", "rows for the SG 553, the G36C and the AK-74M, none for any other gun");
    Check(foregrips::IsDepth(2178, 2178, 0) && !foregrips::IsDepth(2178, 0, 0) && !foregrips::IsDepth(2178, 2178, 4) && foregrips::IsColour(2178, 0, 0) &&
              !foregrips::IsColour(2178, 2178, 0) && !foregrips::IsColour(2178, 0, 4),
          "g4", "its two draws by their count, start and base");
}

void Sources(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp");
    if (skin.empty()) {
        Skip("s1", "no " + src + "\\skin.cpp");
        return;
    }
    Check(Has(skin, "if (!colour && !depth && (foregrips::IsDepth(count, start, base) || foregrips::IsColour(count, start, base))) {") &&
              Has(skin, "if (foregrips::IsDepth(count, start, base) || foregrips::AtPlace(*f, on)) {") && Has(skin, "g_foregripKind = kind.bodyIndices;") &&
              CountOf(skin, "g_foregripFrame = 0, g_foregripKind = 0;") == 1,
          "s1", "skin.cpp notes it on the held gun by its own draw, and forgets it with the gun");
    Check(Has(skin, "std::memcpy(rest[1], HeldLeftPalm(kind), sizeof(kind.leftPalm));") && Has(skin, "std::memcpy(left, HoldLeftPalm(kind), sizeof(kind.leftPalm));") &&
              Has(skin, "std::memcpy(out.leftPalm, HoldLeftPalm(kind), sizeof(out.leftPalm));") &&
              Has(skin, "    return f ? f->leftPalm : HeldLeftPalm(kind);") && Has(skin, "!HeldForegrip(gunBody) ? fits1221::Front(fronthold::On(gunBody), gunBody) : nullptr;") && !Has(skin, "memcpy(rest[1], kind.leftPalm") &&
              !Has(skin, "memcpy(left, kind.leftPalm") && !Has(skin, "memcpy(out.leftPalm, kind.leftPalm"),
          "s1", "the left palm from it in all three places (a first draw's wait, the hands' palms, the held gun's line for hands.cpp), never a fitted front hand's (src/fronthold.h) with it on");
    int rows = 0;
    for (const char* gun : {"{sg553rows::kBody", "{g36crows::kBody", "{21723"})
        for (const char* draw : {", foregrips::kDraw[0], foregrips::kDraw[1]},", ", foregrips::kDepth[0], foregrips::kDepth[1]},"})
            rows += Has(skin, (std::string(gun) + draw).c_str()) ? 1 : 0;
    Check(rows == 6, "s1", "its two draws the gun's own on the three guns (kHeldParts)");
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "build";
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string src = exe;
    src = src.substr(0, src.find_last_of("\\/")) + "\\..\\src";
    if (argc > 2)
        src = argv[2];
    Rows();
    Recordings(dir);
    Sources(src);
    return Totals("foregriptest");
}
