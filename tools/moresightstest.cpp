// Kaffarov's sights (src/moresights.h) without the game: the RX01 on the SCAR-H and the M27 IAR, the M145, the IRNV on dropped guns.
//   m1  how far behind its marks each gun's zoomed eye is: tools/zoomeye.h's sum from the numbers of the gun's blueprint, against the header's
//   m2  the RX01's two dots: each one's middle on its gun's line, as big as its distance makes it (the size against the G3A3's, measured)
//   m3  the M145's marks: its cross on the line, its figures and its ring inside the glass's own edge; the IRNV's dots on their line, each gun's size
//   m4  the words: off, nothing of the RX01's and no row; on, the two guns and no other, no other sight, and never a gun rx01.h has a row for
//   m5  src/skin.cpp: the two rows with their words, the pictures' condition, the M416's ACOG's number (run from the project's folder)
//   m6  the marks against the game's meshes (build\gamemesh, or the folder given: SKIP without)
// The exit code is the number of failed checks.

#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/moresights.h"
#include "zoomeye.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(const char* id, bool pass, const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s %-3s %s\n", pass ? "PASS" : "FAIL", id, text);
}

// A sight on a gun as the blueprint has it: the gun's irons' zoomed eye along its frame (measured in the game for the first four, from its clip for the
// others), the gun's own WeaponZoomedOffsetZ and the sight's, and where its marks' bone sits.
struct On {
    const char* sight;
    unsigned body;
    float ironsZ, ownZ, offsetZ, marksZ;
};
constexpr On kOn[] = {
    {"RX01", 15030, 0.1603f, 0.1f, 0.300f, 0.5082f},   // the SCAR-H (its irons' from the ACOG's 0.139, measured, and its 0.444)
    {"RX01", 13392, 0.1360f, 0.0f, 0.029f, 0.5970f},   // the M27 IAR
    {"M145", 23064, 0.1260f, 0.666f, 0.737f, 0.3682f},  // the G3A3
    {"M145", 24492, 0.1260f, 0.0f, 0.631f, 0.3245f},   // the RPK-74M
    {"M145", 25248, 0.0473f, 0.0f, 0.694f, 0.2434f},   // the M60E4
    {"M145", 20703, 0.0830f, 0.0f, 0.074f, 0.3186f},   // the Type 88
    {"M145", 14136, 0.1267f, 0.0f, -0.147f, 0.3758f},  // the USAS-12
    {"IRNV", 14559, 0.2183f, 0.0f, 0.670f, 0.3954f},   // the DAO-12
    {"IRNV", 14136, 0.1267f, 0.0f, -0.558f, 0.5780f},  // the USAS-12
    {"IRNV", 24492, 0.1260f, 0.0f, 0.391f, 0.7931f},   // the RPK-74M
};
void Distances() {
    float worst = 0.0f;
    std::string all;
    for (const On& o : kOn) {
        const float eye = o.ironsZ + zoomeye::AlongBy(o.offsetZ) - zoomeye::AlongBy(o.ownZ), back = o.marksZ - eye;
        float ours = 0.0f;
        if (!std::strcmp(o.sight, "RX01"))
            for (const rx01::OnGun& g : moresights::kRx01)
                ours = g.body == o.body ? -g.eye[2] : ours;
        else if (!std::strcmp(o.sight, "M145"))
            ours = -moresights::kM145Eye[2];
        else
            for (const moresights::IrnvOn& g : moresights::kIrnvOn)
                ours = g.body == o.body ? g.back : ours;
        const float off = std::fabs(ours / back - 1.0f);
        worst = std::max(worst, off);
        char one[96];
        snprintf(one, sizeof(one), " %s/%u %.1f cm (%.1f%%)", o.sight, o.body, back * 100.0f, off * 100.0f);
        all += one;
    }
    Check("m1", worst < 0.04f, "the zoomed eye behind each sight's marks, the sum against the header's (under 4%% as every row's):%s", all.c_str());
}

struct Box {
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
};
Box BoxOf(const scopemarks::Vertex* v, int count) {
    Box b;
    for (int i = 0; i < count; ++i) {
        b.lo[0] = std::min(b.lo[0], v[i].x), b.hi[0] = std::max(b.hi[0], v[i].x);
        b.lo[1] = std::min(b.lo[1], v[i].y), b.hi[1] = std::max(b.hi[1], v[i].y);
    }
    return b;
}
void Marks() {
    const auto radius = [](const Box& b) { return 0.25f * (b.hi[0] - b.lo[0] + b.hi[1] - b.lo[1]); };
    const Box g3 = BoxOf(rx01::kDots[0].data(), 60);
    float off = 0.0f, size = 0.0f;
    std::string said;
    for (size_t g = 0; g < 2; ++g) {
        const Box b = BoxOf(moresights::kRx01Dots[g].data(), 60);
        off = std::max(off, std::max(std::fabs(b.lo[0] + b.hi[0]), std::fabs(b.lo[1] + b.hi[1])) * 0.5f);
        const float want = radius(g3) * rx01::kOnGuns[0].eye[2] / moresights::kRx01[g].eye[2];
        size = std::max(size, std::fabs(radius(b) / want - 1.0f));
        char one[64];
        snprintf(one, sizeof(one), " %s %.2f mrad;", moresights::kRx01[g].gun, radius(b) * 1000.0f);
        said += one;
    }
    Check("m2", off < 0.0004f && size < 0.02f, "the RX01's dots:%s %.2f mrad off their line at most, their size against the G3A3's by the distance %.1f%% off", said.c_str(),
          off * 1000.0f, size * 100.0f);

    // The M145: its middle is where its four arms' lines cross; the glass's edge as the zoomed eye sees it, in the marks' terms.
    const auto& dark = moresights::kM145Dark;
    const float edge = 0.0144f / (-0.0488f - moresights::kM145Eye[2]) * moresights::kM145Weapon / moresights::kM145World;
    float high = -1e9f, low = 1e9f, left = -1e9f, right = 1e9f, ring = 0.0f, most = 0.0f;
    for (size_t i = 0; i < dark.size(); ++i) {
        const float r = std::hypot(dark[i].x, dark[i].y);
        if (i >= 150)
            ring = std::max(ring, r);
        else
            most = std::max(most, r);
        if (i < 150 && dark[i].x > 0.03f && std::fabs(dark[i].y) < 0.0022f)  // (the thin arms, across)
            high = std::max(high, dark[i].y), low = std::min(low, dark[i].y);
        if (i < 150 && dark[i].y > 0.04f && std::fabs(dark[i].x) < 0.0014f)  // (... and up)
            left = std::max(left, dark[i].x), right = std::min(right, dark[i].x);
    }
    Check("m3", std::fabs(high + low) * 0.5f < 0.0004f && std::fabs(left + right) * 0.5f < 0.0004f && ring < edge && most < edge && ring > edge * 0.6f &&
                    moresights::kM145Marks.darkCount == 630 && !moresights::kM145Marks.bright && moresights::kM145Marks.reach > 0.05f,
          "the M145's cross on its line to %.2f and %.2f mrad; its figures to %.1f, its ring to %.1f mrad, its glass's edge at %.1f", (high + low) * 500.0f, (left + right) * 500.0f,
          most * 1000.0f, ring * 1000.0f, edge * 1000.0f);
    std::string dots;
    float wide = 0.0f, least = 1.0f, worst = 0.0f;
    for (size_t g = 0; g < std::size(moresights::kIrnvOn); ++g) {
        const Box b = BoxOf(moresights::kIrnvDots[g].data(), 60);
        wide = std::max(wide, radius(b)), least = std::min(least, radius(b));
        worst = std::max(worst, std::max(std::fabs(b.lo[0] + b.hi[0]), std::fabs(b.lo[1] + b.hi[1])) * 0.5f);
        char one[64];
        snprintf(one, sizeof(one), " %s %.2f mrad;", moresights::kIrnvOn[g].gun, radius(b) * 1000.0f);
        dots += one;
    }
    Check("m3b", worst < 0.0002f && wide < 0.004f && least > 0.0008f && moresights::IrnvMarksOn(24492) == &moresights::kIrnvMarks[2] &&
                     moresights::IrnvMarksOn(1) == &moresights::kIrnvMarks[0],
          "the IRNV's dots:%s %.2f mrad off their line at most", dots.c_str(), worst * 1000.0f);
}

void Words() {
    using namespace moresights;
    const auto rx = [](unsigned gun) { return Rx01(rx01::kBody[0], rx01::kBody[1], gun); };
    const bool off = !rx(15030) && !rx(13392);
    g_rx01 = true;
    const bool on = rx(15030) == &kRx01Marks[0] && rx(13392) == &kRx01Marks[1] && !rx(23064) && !rx(12768) && !Rx01(kM145Body[0], kM145Body[1], 15030);
    g_rx01 = kOnByDefault;
    int own = 0;
    for (const rx01::OnGun& g : kRx01)
        own += rx01::On(g.body) != nullptr;
    Check("m4", !kOnByDefault && off && on, "the RX01 on the two guns only with its word, on no other gun or sight (%d of the two have a row of their own in rx01.h)", own);
    // The guns whose own tables have a sight of these: no second row of it on them (the M60E4 and the Type 88: their M145, the Type 88's IRNV; the M40A5 and
    // the M82A3: their night scope). None of them has marks here either.
    const auto in = [](const auto& guns, unsigned gun) { return std::find(std::begin(guns), std::end(guns), gun) != std::end(guns); };
    int here = 0;
    for (const IrnvOn& g : kIrnvOn)
        here += in(kIrnvNotOn, g.body);
    Check("m4c", in(kM145NotOn, 25248) && in(kM145NotOn, 20703) && in(kIrnvNotOn, 20703) && in(kIrnvNotOn, 14127) && in(kIrnvNotOn, 17022) && !here,
          "the M145 and the IRNV leave the guns that have them in a table of their own to it (%d of those with a dot here)", here);
    Check("m4b", OwnPicture(kIrnvBody[0], kIrnvBody[1]) && !OwnPicture(kM145Body[0], kM145Body[1]) && !OwnPicture(rx01::kBody[0], rx01::kBody[1]),
          "a picture of its own under 1.5 times: the IRNV's only");
}

std::string Text(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void Sources() {
    const std::string skin = Text("src\\skin.cpp");
    if (skin.empty()) {
        std::printf("SKIP m5  src\\skin.cpp isn't here (run it from the project's folder)\n");
        return;
    }
    const auto has = [&](const char* what) { return skin.find(what) != std::string::npos; };
    const bool rows = has("{}, {}, true, nullptr, nullptr, 0, &moresights::g_m145, {moresights::kM145NotOn[0], moresights::kM145NotOn[1]}},") &&
                      has("moresights::IrnvMarksOn, moresights::IrnvWhyNot, 0, &moresights::g_irnv,\n     {moresights::kIrnvNotOn[0], moresights::kIrnvNotOn[1], moresights::kIrnvNotOn[2]}},");
    const bool word = has("if (s.word && (!s.word->load(std::memory_order_relaxed) || gunBody == s.notOn[0] || gunBody == s.notOn[1] || gunBody == s.notOn[2]))\n        return false;");
    const bool picture = has("if (sight.power <= 1.5f && SightPictured(sight))\n                            zoomLens.magnified = true;") && has("} else if (SightPictured(sight)) {");
    const bool marks = has("moresights::Rx01(s.body.indexCount, s.body.startIndex, gunBody))\n        return rx01;") &&
                       has("if (moresights::Rx01(s.body.indexCount, s.body.startIndex, gunBody))\n        return nullptr;");
    const bool acog = has("out.sight = skin::kSightM416Acog;") && !has("out.sight = 10;");
    Check("m5", rows && word && picture && marks && acog, "skin.cpp: the two rows %d, only with their words %d, the picture's condition %d, the RX01's marks %d, the M416's ACOG's number %d",
          rows, word, picture, marks, acog);
}

float Half(uint16_t h) {
    const int s = h >> 15, e = (h >> 10) & 31, m = h & 1023;
    const double v = e == 0 ? std::pow(2.0, -14) * (m / 1024.0) : std::pow(2.0, e - 15) * (1 + m / 1024.0);
    return static_cast<float>(s ? -v : v);
}
// The part's triangles from its dump (gamesounds --mesh) against the header's: the most a vertex is off (m), or -1 without the files.
template <size_t N, size_t V>
float Against(const std::string& mesh, unsigned count, unsigned start, const sightmodels::Vertex (&vertex)[V], const uint8_t (&index)[N], size_t from) {
    const std::string name = mesh + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_", dump = Text(name + "dump.txt");
    std::ifstream vf(name + "vb0.bin", std::ios::binary), xf(name + "ib.bin", std::ios::binary);
    const std::vector<char> vb((std::istreambuf_iterator<char>(vf)), {}), ib((std::istreambuf_iterator<char>(xf)), {});
    unsigned stride = 0, offset = 0;
    const size_t at = dump.find("vb 0 stride");
    if (vb.empty() || ib.size() < (start + count) * 2u || at == std::string::npos || std::sscanf(dump.c_str() + at, "vb 0 stride %u offset %u", &stride, &offset) != 2)
        return -1.0f;
    float most = 0.0f;
    for (unsigned i = 0; i < count; ++i) {
        uint16_t v = 0, h[3] = {}, t[2] = {};
        std::memcpy(&v, ib.data() + (start + i) * 2, 2);
        const size_t o = offset + static_cast<size_t>(v) * stride;
        if (o + 32 > vb.size())
            return 1.0f;
        std::memcpy(h, vb.data() + o, 6), std::memcpy(t, vb.data() + o + 28, 4);
        const sightmodels::Vertex& m = vertex[index[from + i]];
        most = std::max({most, std::fabs(m.x - Half(h[0])), std::fabs(m.y - Half(h[1])), std::fabs(m.z - Half(h[2])), std::fabs(m.u - Half(t[0])), std::fabs(m.v - Half(t[1]))});
    }
    return most;
}
void Meshes(const std::string& dir) {
    using namespace moresightmodels;
    const float a = Against(dir + "\\m145_zoom_1p_mesh", 150, 0, kM145, kM145Index, 0), b = Against(dir + "\\m145_zoom_1p_mesh", 480, 4281, kM145, kM145Index, 150),
                c = Against(dir + "\\irnv_dotreticule_1p_mesh", 60, 0, kIrnvDot, kIrnvDotIndex, 0),
                d = Against(dir + "\\irnv_dotreticule_small_1p_mesh", 60, 0, kIrnvDotSmall, kIrnvDotSmallIndex, 0);
    // (Each by itself: a mesh whose folder isn't there is no difference. One that is there and can't be read is: -1.)
    const auto one = [&](const char* folder, const char* what, bool as) {
        if (!std::filesystem::exists(dir + "\\" + folder))
            std::printf("SKIP m6  %s against the game's mesh: no %s\\%s\n", what, dir.c_str(), folder);
        else
            Check("m6", as, "%s the game's mesh's to the bit (%g %g %g %g)", what, a, b, c, d);
    };
    one("m145_zoom_1p_mesh", "the M145's marks", a == 0.0f && b == 0.0f);
    one("irnv_dotreticule_1p_mesh", "the IRNV's dot", c == 0.0f);
    one("irnv_dotreticule_small_1p_mesh", "the IRNV's small dot", d == 0.0f);
}

}  // namespace

int main(int argc, char** argv) {
    Distances();
    Marks();
    Words();
    Sources();
    Meshes(argc > 1 ? argv[1] : "build\\gamemesh");
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
