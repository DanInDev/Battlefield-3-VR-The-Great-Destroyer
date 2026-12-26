// The sights' rows worked out from the game's own data and then read in the game, and the AS Val's read first, held to the sum and what it was found on, to
// their recordings, to the guns' blueprints, to the marks' meshes, to the guns' own rows and to skin.cpp, without the game (docs/research/g3a3-sights.md,
// "The zoomed eye worked out from the game's data"; tools/zoomeye.h has the sum and its numbers):
//   s1  the sum on the ten sights it was found on, read zoomed in the game on five guns, each eye worked out from its gun's irons' alone, with each one's
//       error (none over a millimetre); one amount for both ways of the offsets wouldn't do; the AS Val's Kobra, outside the fit, taken back to where its
//       family's irons have the eye; the ten rows made with it, against what the game then had on the six guns; those recordings' own lines (SKIP without
//       build\survey's files); the irons' eyes used on their guns' own sights' lines; every number from the blueprints (SKIP without their dumps)
//   s2  src/rx01.h's rows on the UMP-45, the G36C, the SG 553 and the P90: the eye's distance the one read, the line the gun's own sights' (its bullets'),
//       the dot's middle on it, the projections the game's; the game's own view through the dot's middle too
//   s3  src/sightlines.h's Kobra rows on the AS Val and the AK-74M (Comrades' recordings of 2026-12-12 and 2026-12-16); how much too big every gun's marks
//       are there today
//   s4  src/eotechrows.h's rows on the UMP-45, the G36C, the SG 553, the P90 and the F2000 as s2 has the RX01's, and the MP7's, worked out and not read yet,
//       against the sum alone (its blueprint's numbers: a SKIP of its own without its dump); sightmodels::kEotechSmall the game's own small reticle to the
//       bit (SKIP without its mesh), not the big one made smaller; its middle the rows'; no row on any other gun, the M4A1 above all
//   s5  skin.cpp: weapon.txt "eotechline" (off unless a line says so) is the only way to those rows, its marks and its line both; "rx01lens" still holds
//       back the RX01's lens on every gun, "kobraline" the Kobra's lines; an EoTech's dot and the rounds at 50 m on each gun, by skin.cpp's own line for its
//       lens: on the SG 553 one place with "sg553 1" alone, everywhere with a row one place with "eotechline 1", the rest as before without
// Usage: sightrowstest [<build folder> [<src folder> [<unlocks.tsv>]]] (build, src and tools\recoil\unlocks.tsv of the project's folder by default). The
// blueprints' dumps: gamesounds --dump weapons/<gun>/<gun> (and the aiming controllers and zoom levels under weapons/common) into build\gamesounds\ebx. The
// exit code is the number of failed checks.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/aimrules.h"
#include "../src/asvalrows.h"
#include "../src/eotechrows.h"
#include "../src/f2000rows.h"
#include "../src/g36crows.h"
#include "../src/m249rows.h"
#include "../src/mp7rows.h"
#include "../src/p90rows.h"
#include "../src/rx01.h"
#include "../src/scopemarks.h"
#include "../src/sg553rows.h"
#include "../src/sightlines.h"
#include "../src/sightmodels.h"
#include "zoomeye.h"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
void Skip(const char* what) {
    ++g_skipped;
    std::printf("SKIP %s\n", what);
}

constexpr float kPi = 3.14159265f;
float Rad(float degrees) { return degrees * kPi / 180.0f; }
float Projection(float fov) { return 1.0f / std::tan(Rad(0.5f * fov)); }
bool Near(float a, float b, float by) { return std::fabs(a - b) < by; }

std::vector<std::string> Lines(const std::string& path) {
    std::ifstream f(path);
    std::vector<std::string> out;
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        out.push_back(line);
    }
    return out;
}
int Count(const std::vector<std::string>& lines, const std::string& text) {
    int n = 0;
    for (const std::string& line : lines)
        for (size_t at = line.find(text); at != std::string::npos; at = line.find(text, at + text.size()))
            ++n;
    return n;
}
int LineOf(const std::vector<std::string>& lines, const std::string& text) {
    for (size_t i = 0; i < lines.size(); ++i)
        if (lines[i].find(text) != std::string::npos)
            return static_cast<int>(i);
    return -1;
}
std::vector<uint8_t> ReadAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
float Half(uint16_t h) {
    const int s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const float v = e == 0 ? std::ldexp(m / 1024.0f, -14) : std::ldexp(1 + m / 1024.0f, e - 15);
    return s ? -v : v;
}
// A part's triangles out of a mesh dump: each vertex's place in the part's own bone and on its sheet, one an index. Its places are halves, or whole floats
// where a vertex takes 48 bytes (the M4A1's big reticle's, whose place on the sheet isn't read then).
bool LoadPart(const std::string& prefix, unsigned count, unsigned start, int uvAt, std::vector<sightmodels::Vertex>& out) {
    const std::vector<uint8_t> vb = ReadAll(prefix + "vb0.bin"), ib = ReadAll(prefix + "ib.bin");
    unsigned stride = 0, offset = 0;
    for (const std::string& line : Lines(prefix + "dump.txt"))
        if (std::sscanf(line.c_str(), "vb 0 stride %u offset %u", &stride, &offset) == 2)
            break;
    if (vb.empty() || stride < 8 || ib.size() < static_cast<size_t>(start + count) * 2)
        return false;
    out.clear();
    for (unsigned i = start; i < start + count; ++i) {
        uint16_t v, h[5];
        std::memcpy(&v, &ib[2 * static_cast<size_t>(i)], 2);
        const size_t o = offset + static_cast<size_t>(v) * stride;
        if (o + stride > vb.size())
            return false;
        if (stride == 48) {
            float at[3];
            std::memcpy(at, &vb[o], 12);
            out.push_back({at[0], at[1], at[2], 0.0f, 0.0f});
            continue;
        }
        std::memcpy(h, &vb[o], 6);
        std::memcpy(h + 3, &vb[o + uvAt], 4);
        out.push_back({Half(h[0]), Half(h[1]), Half(h[2]), Half(h[3]), Half(h[4])});
    }
    return true;
}
// The least and most of some vertices across (x) and up (y).
struct Extent {
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    void Add(float x, float y) {
        lo[0] = std::min(lo[0], x), hi[0] = std::max(hi[0], x), lo[1] = std::min(lo[1], y), hi[1] = std::max(hi[1], y);
    }
    float Middle(int k) const { return 0.5f * (lo[k] + hi[k]); }
    float Half(int k) const { return 0.5f * (hi[k] - lo[k]); }
};
Extent Of(const scopemarks::Marks& m) {
    Extent e;
    for (int i = 0; i < m.brightCount; ++i)
        e.Add(m.bright[i].x, m.bright[i].y);
    return e;
}

// ---- A gun's own sights' line (its HeldKind's up and sights) and its zoomed eye's z (its HeldEye's), as skin.cpp has them: the rows written in numbers out
// of skin.cpp's own lines, the rest from their headers ----
struct OwnLine {
    bool found = false;
    float up = 0.0f, sights[3] = {}, eyeZ = 0.0f;
};
bool KindRow(const std::string& line, unsigned& body, OwnLine& out) {
    int bone = 0;
    const char* text = line.c_str() + std::min(line.find_first_not_of(' '), line.size());
    return std::sscanf(text, "{%u, %d, %ff, {%ff, %ff, %ff}", &body, &bone, &out.up, &out.sights[0], &out.sights[1], &out.sights[2]) == 6;
}
OwnLine LineOfGun(const std::vector<std::string>& skin, unsigned body) {
    const auto header = [](const float (&sights)[3], float up, float eyeZ) { return OwnLine{true, up, {sights[0], sights[1], sights[2]}, eyeZ}; };
    switch (body) {
    case m249rows::kBody: return header(m249rows::kSights, m249rows::kUp, m249rows::kEyeZ);
    case g36crows::kBody: return header(g36crows::kSights, g36crows::kUp, g36crows::kEyeZ);
    case sg553rows::kBody: return header(sg553rows::kSights, sg553rows::kUp, sg553rows::kEyeZ);
    case p90rows::kBody: return header(p90rows::kSights, p90rows::kUp, p90rows::kEyeZ);
    case f2000rows::kBody: return header(f2000rows::kSights, f2000rows::kUp, f2000rows::kEyeZ);
    case mp7rows::kBody: return header(mp7rows::kSights, mp7rows::kUp, mp7rows::kEyeZ);
    default: break;
    }
    OwnLine out;
    float eyeZ = -1.0f;
    for (const std::string& line : skin) {
        OwnLine row;
        unsigned b = 0;
        float z = 0.0f, rear = 0.0f;
        const char* text = line.c_str() + std::min(line.find_first_not_of(' '), line.size());
        if (!out.found && KindRow(line, b, row) && b == body)
            out = row, out.found = true;
        else if (std::sscanf(text, "{%u, %ff, %ff}", &b, &z, &rear) == 3 && b == body)
            eyeZ = z;
    }
    out.eyeZ = eyeZ;
    return out;
}

// ---- The guns' blueprints, as dumped (build\gamesounds\ebx). A gun here only for a row not read in the game yet (zoomeye::kUnread) has its dump apart: without
// it that row's check is skipped, and no other ----
bool OnlyUnread(const char* gun) {
    for (const zoomeye::Sight& s : zoomeye::kUnread)
        if (zoomeye::Same(s.gun, gun))
            return true;
    return false;
}
class Data {
public:
    explicit Data(const std::string& dir) : folder_(dir + "\\gamesounds\\ebx\\") {
        int more = -1;
        for (const zoomeye::Gun& g : zoomeye::kGuns) {
            there_[g.name] = guns_[g.name].Read(folder_ + g.dump + ".txt");
            if (!there_[g.name] && !OnlyUnread(g.name) && ++more == 0)
                missing_ = g.dump;
        }
        if (!guns_[zoomeye::kAsValKobra.gun].Read(folder_ + zoomeye::kAsValDump + ".txt") && ++more == 0)
            missing_ = zoomeye::kAsValDump;
        if (more > 0)
            missing_ += " and " + std::to_string(more) + " more of them";
        if (missing_.empty() && !(WorldFov("aim_default_eotech") > 0.0f))
            missing_ = "the aiming controllers and zoom levels under weapons/common";
    }
    const std::string& Missing() const { return missing_; }
    bool Has(const char* gun) { return there_[gun]; }
    const zoomeye::Blueprint& Of(const char* gun) { return guns_[gun]; }
    // The FOV an aiming controller zooms the world to: its zoom levels' second, that level's FieldOfView; 0: no dump.
    float WorldFov(const std::string& controller) const {
        zoomeye::Blueprint c, level;
        if (!c.Read(folder_ + "weapons_common_aimingcontrollers_" + controller + ".txt"))
            return 0.0f;
        const std::vector<std::string> levels = c.ZoomLevels();
        if (levels.size() < 2 || !level.Read(folder_ + "weapons_common_zoomlevels_" + levels[1] + ".txt"))
            return 0.0f;
        return static_cast<float>(std::atof(level.First("FieldOfView: ").c_str()));
    }

private:
    std::string folder_, missing_;
    std::map<std::string, zoomeye::Blueprint> guns_;
    std::map<std::string, bool> there_;
};

// A sight's own recording: heldlog's and glassdump's lines with it zoomed on its gun. The zoomed lines once the eye stands still (within 0.6 mm along of their
// middle one's: the first can have it on its way), the eye on the gun's frame in them and their forward's mean; the eye in the marks' bone (its readings'
// mean), the marks' projection, and whether they're drawn red.
struct Recorded {
    int views = 0, readings = 0;
    float lo[3] = {9.0f, 9.0f, 9.0f}, hi[3] = {-9.0f, -9.0f, -9.0f}, forward[2] = {}, eye[3] = {}, projection = 0.0f;
    bool red = false;
};
Recorded ReadRecord(const std::vector<std::string>& lines, unsigned body, const std::string& marks, float worldFov) {
    const std::string view = "Held gun: " + std::to_string(body) + ": the view on its frame: eye (", glass = "Glass " + marks + ": the view in its bone 0: eye (";
    std::string draw = "_" + marks + ": ";
    std::replace(draw.begin(), draw.end(), '/', '_');
    char zoomed[32];
    std::snprintf(zoomed, sizeof(zoomed), "FOV source %.1f", worldFov);
    Recorded out;
    std::vector<std::array<float, 6>> views;
    for (const std::string& line : lines) {
        std::array<float, 6> v{};
        const size_t on = line.find(view), in = line.find(glass), its = line.find(draw);
        const auto six = [&](size_t at) { return std::sscanf(line.c_str() + at, "%f %f %f), forward (%f %f %f)", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6; };
        if (on != std::string::npos && line.find(zoomed) != std::string::npos && six(on + view.size()))
            views.push_back(v);
        else if (in != std::string::npos && six(in + glass.size())) {
            ++out.readings;
            for (int k = 0; k < 3; ++k)
                out.eye[k] += (v[k] - out.eye[k]) / static_cast<float>(out.readings);
        } else if (its != std::string::npos) {
            std::sscanf(line.c_str() + its + draw.size(), "the view's projection %f", &out.projection);
            out.red = out.red || line.find("its pixel shader's constants 1, c0: 1 0 0 0", its) != std::string::npos;
        }
    }
    std::vector<float> along;
    for (const auto& v : views)
        along.push_back(v[2]);
    std::sort(along.begin(), along.end());
    for (const auto& v : views)
        if (std::fabs(v[2] - along[along.size() / 2]) < 0.0006f) {
            ++out.views;
            for (int k = 0; k < 3; ++k)
                out.lo[k] = std::min(out.lo[k], v[k]), out.hi[k] = std::max(out.hi[k], v[k]);
            for (int k = 0; k < 2; ++k)
                out.forward[k] += (v[3 + k] - out.forward[k]) / static_cast<float>(out.views);
        }
    return out;
}

// Where the line from an eye meets the plane of its marks (z 0 of their bone), and its degrees under that bone's z.
struct Meets {
    float x, y;
};
Meets AtMarks(const float* eye, const float* forward) {
    return {eye[0] - eye[2] * forward[0] / forward[2], eye[1] - eye[2] * forward[1] / forward[2]};
}
float Under(const float* forward) {
    return std::atan2(-forward[1], forward[2]) * 180.0f / kPi;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "build", src = argc > 2 ? argv[2] : "src", unlocks = argc > 3 ? argv[3] : "tools\\recoil\\unlocks.tsv";
    char what[2000];
    const std::vector<std::string> skin = Lines(src + "\\skin.cpp"), table = Lines(unlocks);
    Data data(dir);
    const bool dumps = data.Missing().empty();
    const auto noDumps = [&](const char* id, const char* of) {
        std::snprintf(what, sizeof(what), "%s %s against the guns' blueprints: no dump in build\\gamesounds\\ebx of %s", id, of, data.Missing().c_str());
        Skip(what);
    };
    // An unlock's ZoomRenderFov in the recoil tools' own table of the game's data (its sixth column); -1 without.
    const auto tableFov = [&](const std::string& unlock) {
        for (const std::string& line : table) {
            std::vector<std::string> cells;
            std::stringstream ss(line);
            for (std::string cell; std::getline(ss, cell, '\t');)
                cells.push_back(cell);
            const size_t slash = cells.size() > 5 ? cells[1].rfind('/') : std::string::npos;
            if (slash != std::string::npos && cells[1].substr(slash + 1) == unlock)
                return static_cast<float>(std::atof(cells[5].c_str()));
        }
        return -1.0f;
    };

    // ---- s1: the sum on the sights that are measured ----
    {
        // The irons' eyes it starts from lie on the guns' own sights' lines, where recoil has them along the gun.
        float worst = 0.0f;
        const char* whose = "";
        bool rows = true;
        for (const zoomeye::Gun& g : zoomeye::kGuns) {
            const OwnLine own = LineOfGun(skin, g.body);
            const float y = own.sights[1] + (own.sights[2] - g.eyeZ) * std::tan(Rad(own.up)), off = std::fabs(y - g.eyeY);
            rows = rows && own.found && Near(own.eyeZ, g.eyeZ, 1e-4f);
            if (off > worst)
                worst = off, whose = g.name;
        }
        std::snprintf(what, sizeof(what),
                      "s1 the %zu guns' irons' zoomed eyes, read in the game, are where skin.cpp's kHeldEyes has them along each gun (%d) and on its own sights' line: the furthest "
                      "off it %.1f mm, the %s's (its eye a little low in its aperture: m249.md)",
                      std::size(zoomeye::kGuns), rows, worst * 1000.0f, whose);
        Check(rows && worst < 0.0016f, what);

        float up = 0.0f, along = 0.0f;
        double zz = 0.0, zo = 0.0, yy = 0.0, yo = 0.0;  // (the best single amount for both ways: least squares through 0)
        std::vector<std::array<float, 4>> moves;
        for (const zoomeye::Measured& m : zoomeye::kMeasured) {
            const zoomeye::Gun* g = zoomeye::GunNamed(m.gun);
            if (!g) {
                Check(false, "s1 a measured sight on a gun zoomeye.h hasn't got");
                continue;
            }
            const zoomeye::Eye out = zoomeye::WorkedOut(*g, m.offsetY, m.offsetZ);
            const float y = m.socketY + m.eyeY, z = m.socketZ + m.eyeZ, dy = out.y - y, dz = out.z - z;
            up = std::max(up, std::fabs(dy)), along = std::max(along, std::fabs(dz));
            std::snprintf(what, sizeof(what),
                          "s1 the %s on the %s (offsets Y %+.3f Z %+.3f, the gun's own %+.3f %+.3f): the zoomed eye worked out %.4f up and %.4f along its frame, read in the game "
                          "%.4f and %.4f: %+.1f mm up, %+.1f mm along",
                          m.sight, m.gun, m.offsetY, m.offsetZ, g->ownY, g->ownZ, out.y, out.z, y, z, dy * 1000.0f, dz * 1000.0f);
            Check(std::fabs(dy) < 0.001f && std::fabs(dz) < 0.001f, what);
            moves.push_back({m.offsetY - g->ownY, y - g->eyeY, m.offsetZ - g->ownZ, z - g->eyeZ});
            yy += moves.back()[0] * moves.back()[0], yo += moves.back()[0] * moves.back()[1];
            zz += moves.back()[2] * moves.back()[2], zo += moves.back()[2] * moves.back()[3];
        }
        float oneUp = 0.0f, oneAlong = 0.0f;
        for (const auto& m : moves)
            oneUp = std::max(oneUp, std::fabs(m[0] * static_cast<float>(yo / yy) - m[1])), oneAlong = std::max(oneAlong, std::fabs(m[2] * static_cast<float>(zo / zz) - m[3]));
        std::snprintf(what, sizeof(what),
                      "s1 all %zu of them to %.1f mm up and %.1f mm along with an amount for each way (%.2f cm a unit toward the stock, %.2f toward the muzzle; %.2f down, %.2f up); "
                      "the best single amount for both ways is %.1f mm out up and %.1f along",
                      std::size(zoomeye::kMeasured), up * 1000.0f, along * 1000.0f, zoomeye::kBack * 100.0f, zoomeye::kAhead * 100.0f, zoomeye::kDown * 100.0f, zoomeye::kUp * 100.0f,
                      oneUp * 1000.0f, oneAlong * 1000.0f);
        Check(std::size(zoomeye::kMeasured) == 10 && up < 0.0007f && along < 0.0007f && oneAlong > 2.0f * along && oneUp > 2.0f * up, what);

        // Outside the fit: the AS Val's Kobra was zoomed through (its row's marks' eye), its irons never.
        const sightlines::Line* valLine = sightlines::On(asvalrows::kBody, 6492, 210);
        const float val = zoomeye::kAsValKobra.socket[2] + (valLine ? valLine->marksEye[2] : 0.0f), back = val - zoomeye::AlongBy(zoomeye::kAsValKobra.offsetZ);
        std::snprintf(what, sizeof(what),
                      "s1 a sixth gun, outside the fit: the AS Val's Kobra (offset Z %+.3f) has the eye at z %.4f; taken back by it, z %.4f, where the AK family's irons all have theirs "
                      "(%.3f): %+.1f mm",
                      zoomeye::kAsValKobra.offsetZ, val, back, zoomeye::kAkFamilyZ, (back - zoomeye::kAkFamilyZ) * 1000.0f);
        Check(Near(back, zoomeye::kAkFamilyZ, 0.001f), what);

        // The rows made with it, every one written before the game was looked at: what it then had.
        float rowUp = 0.0f, rowAlong = 0.0f, lo = 0.0f, hi = 0.0f;
        for (const zoomeye::Sight& s : zoomeye::kSights) {
            const zoomeye::Gun* g = zoomeye::GunNamed(s.gun);
            if (!g) {
                Check(false, "s1 a row's sight on a gun zoomeye.h hasn't got");
                continue;
            }
            const float dy = zoomeye::HeightOver(*g, s) - s.read.eyeY, dz = zoomeye::DistanceBack(*g, s) + s.read.eyeZ;
            rowUp = std::max(rowUp, std::fabs(dy)), rowAlong = std::max(rowAlong, std::fabs(dz)), lo = std::min(lo, s.offsetZ), hi = std::max(hi, s.offsetZ);
            std::printf("     the %s on the %s (offsets Y %+.3f Z %+.3f): worked out %.2f cm behind its marks, read in the game %.2f: %+.1f mm; up it %+.1f mm\n", s.sight, s.gun, s.offsetY,
                        s.offsetZ, zoomeye::DistanceBack(*g, s) * 100.0f, -s.read.eyeZ * 100.0f, dz * 1000.0f, dy * 1000.0f);
        }
        std::snprintf(what, sizeof(what),
                      "s1 the %zu rows made with it, read in the game after they were written: as far behind their marks to %.1f mm and as high to %.1f, from Z %+.3f to %+.3f: on either "
                      "side of 0 the sum's one straight line the whole way",
                      std::size(zoomeye::kSights), rowAlong * 1000.0f, rowUp * 1000.0f, lo, hi);
        Check(std::size(zoomeye::kSights) == 10 && rowAlong < 0.0008f && rowUp < 0.0008f && lo < -0.8f && hi == 1.0f, what);

        // Those readings (and the AS Val's) out of their own files.
        int records = 0, right = 0;
        std::string none;
        const auto itsLines = [&](const zoomeye::Sight& s, unsigned body) {
            const std::vector<std::string> lines = Lines(dir + "\\survey\\" + s.read.record);
            if (lines.empty()) {
                none += (none.empty() ? "" : ", ") + std::string(s.read.record);
                return;
            }
            const Recorded r = ReadRecord(lines, body, s.read.marks, s.worldFov);
            // (The eye on the frame, said to a millimetre and swaying by one, where the marks' socket and the eye in their bone put it.)
            const float up = s.socket[1] + r.eye[1], along = s.socket[2] + r.eye[2];
            const bool same = r.views >= 12 && r.readings >= 1 && Near(r.eye[0], 0.0f, 2e-4f) && Near(r.eye[1], s.read.eyeY, 6e-5f) && Near(r.eye[2], s.read.eyeZ, 6e-5f) &&
                              Near(r.forward[0], 0.0f, 6e-4f) && Near(r.forward[1], s.read.forwardY, 6e-5f) && Near(r.projection, Projection(s.renderFov), 1e-3f) && r.red &&
                              Near(r.lo[1], up, 0.0015f) && Near(r.hi[1], up, 0.0015f) && Near(r.lo[2], along, 0.0015f) && Near(r.hi[2], along, 0.0015f);
            ++records, right += same;
            std::printf("     %s: %d zoomed lines, the eye on the frame (%.3f %.3f %.3f), the forward's mean (%.5f %.5f); its marks' eye (%.5f %.5f %.5f) in %d readings, projection %.3f, "
                        "red (%d)%s\n",
                        s.read.record, r.views, r.hi[0], r.hi[1], r.hi[2], r.forward[0], r.forward[1], r.eye[0], r.eye[1], r.eye[2], r.readings, r.projection, r.red,
                        same ? "" : ": NOT the numbers in zoomeye.h");
        };
        for (const zoomeye::Sight& s : zoomeye::kSights)
            itsLines(s, zoomeye::GunNamed(s.gun)->body);
        itsLines(zoomeye::kAsValKobra, asvalrows::kBody);
        if (records) {
            std::snprintf(what, sizeof(what), "s1 the recordings' own lines (build\\survey): %d of %d have the numbers they're given in zoomeye.h%s%s", right, records,
                          none.empty() ? "" : "; not there: ", none.c_str());
            Check(right == records, what);
        } else {
            Skip("s1 the recordings' own lines: none of them in build\\survey (Comrades, 2026-12-12 and 2026-12-16)");
        }

        if (!dumps) {
            noDumps("s1", "the measured sights' offsets and sockets");
        } else {
            size_t own = 0, guns = 0, offsets = 0, sockets = 0, withMarks = 0;
            for (const zoomeye::Gun& g : zoomeye::kGuns) {
                if (!data.Has(g.name))  // (a gun only for a row not read yet: s4 says its dump isn't there)
                    continue;
                float y = 9.0f, z = 9.0f;
                ++guns, own += data.Of(g.name).Own(y, z) && Near(y, g.ownY, 1e-4f) && Near(z, g.ownZ, 1e-4f);
            }
            for (const zoomeye::Measured& m : zoomeye::kMeasured) {
                const zoomeye::Blueprint& b = data.Of(m.gun);
                const zoomeye::Blueprint::Modifiers its = b.Of(m.unlock);
                offsets += its.offsets && Near(its.y, m.offsetY, 1e-4f) && Near(its.z, m.offsetZ, 1e-4f);
                if (!m.marks)
                    continue;
                ++withMarks;
                std::string bone;
                float at[3] = {}, forward[3] = {};
                sockets += b.Socket(m.unlock, m.marks, bone, at, forward) && bone == "\"Wep_Root\"" && forward[2] == 1.0f && Near(at[0], 0.0f, 1e-3f) &&
                           Near(at[1], m.socketY, 6e-5f) && Near(at[2], m.socketZ, 6e-5f);
            }
            std::snprintf(what, sizeof(what),
                          "s1 those numbers the blueprints' (build\\gamesounds\\ebx): %zu of %zu guns' own offsets, %zu of %zu measured sights' offsets, %zu of %zu places of their "
                          "marks, each on Wep_Root and unturned",
                          own, guns, offsets, std::size(zoomeye::kMeasured), sockets, withMarks);
            Check(own == guns && guns >= std::size(zoomeye::kGuns) - std::size(zoomeye::kUnread) && offsets == std::size(zoomeye::kMeasured) && sockets == withMarks && withMarks == 8,
                  what);
        }
    }
    // What a row's sight has in its gun's blueprint: its offsets, its marks' place, its two FOVs.
    const auto fromData = [&](const char* id, const zoomeye::Sight& s) {
        const zoomeye::Blueprint& b = data.Of(s.gun);
        const zoomeye::Blueprint::Modifiers its = b.Of(s.unlock);
        std::string bone;
        float at[3] = {}, forward[3] = {};
        const bool socket = b.Socket(s.unlock, s.marks, bone, at, forward);
        const float world = data.WorldFov(its.controller), listed = tableFov(s.unlock);
        std::snprintf(what, sizeof(what),
                      "%s the %s on the %s in its blueprint: offsets Y %+.3f Z %+.3f, its marks %s at (%.4f %.4f %.4f) on %s, ZoomRenderFov %.1f (tools\\recoil\\unlocks.tsv: "
                      "%.1f), the world's FOV %.0f by %s",
                      id, s.sight, s.gun, its.y, its.z, s.marks, at[0], at[1], at[2], bone.c_str(), its.renderFov, listed, world, its.controller.c_str());
        Check(its.offsets && Near(its.y, s.offsetY, 1e-4f) && Near(its.z, s.offsetZ, 1e-4f) && socket && bone == "\"Wep_Root\"" && forward[2] == 1.0f &&
                  Near(at[0], s.socket[0], 6e-5f) && Near(at[1], s.socket[1], 6e-5f) && Near(at[2], s.socket[2], 6e-5f) && its.fov && Near(its.renderFov, s.renderFov, 1e-3f) &&
                  (table.empty() || Near(listed, s.renderFov, 1e-3f)) && Near(world, s.worldFov, 1e-3f),
              what);
    };

    // ---- s2: the RX01's rows on the police's guns ----
    {
        int police = 0;
        for (const rx01::OnGun& row : rx01::kOnGuns) {
            const zoomeye::Sight* s = zoomeye::SightOn(row.gun, "RX01");
            if (row.body == 23064 && !s)  // (the G3A3's, one of the ten the sum was found on: tools/g3a3sighttest.cpp g5)
                continue;
            ++police;
            const zoomeye::Gun* g = zoomeye::GunNamed(row.gun);
            const OwnLine own = LineOfGun(skin, row.body);
            if (!g || !s || !own.found || g->body != row.body) {
                std::snprintf(what, sizeof(what), "s2 the RX01 on the %s: its gun, its sight's data or its own line not found", row.gun);
                Check(false, what);
                continue;
            }
            const float distance = zoomeye::DistanceBack(*g, *s), game = zoomeye::ViewAtMarks(s->read) - rx01::kEyepiece[1];
            const Meets at = AtMarks(row.eye, row.forward);
            std::snprintf(what, sizeof(what),
                          "s2 the RX01 on the %s, read in the game: the eye %.2f cm behind its dot (read %.2f, worked out %.2f), looking along the gun's own sights' line (up %.2f: "
                          "%.3f) through the dot's middle (%.4f %.5f), FOV %.0f over %.0f (%.3f over %.3f); the game's own view, %.2f degrees down there, passes %+.2f mm of that middle "
                          "(%+.1f mrad of the world)",
                          row.gun, -row.eye[2] * 100.0f, -s->read.eyeZ * 100.0f, distance * 100.0f, own.up, Under(row.forward), at.x, at.y, s->renderFov, s->worldFov, row.weapon,
                          row.world, std::atan(-s->read.forwardY) * 180.0f / kPi, game * 1000.0f, game / -s->read.eyeZ * row.weapon / row.world * 1000.0f);
            Check(row.known == rx01::Known::kMeasured && row.eye[2] == s->read.eyeZ && Near(-row.eye[2], distance, 0.0008f) && row.eye[0] == 0.0f && row.forward[0] == 0.0f &&
                      row.forward[2] == 1.0f && Near(row.forward[1], -std::tan(Rad(own.up)), 2e-6f) && Near(at.y, rx01::kEyepiece[1], 2e-5f) &&
                      Near(row.weapon, Projection(s->renderFov), 1e-4f) && Near(row.world, Projection(s->worldFov), 1e-4f) && std::fabs(game) < 2e-4f,
                  what);
            if (dumps)
                fromData("s2", *s);
        }
        if (!dumps)
            noDumps("s2", "the RX01's offsets, places and FOVs");
        // The dots as the lens draws them: each the mesh's own shape, its middle (the fan's middle vertex, the third) on the line, as big as its eye's distance
        // makes it.
        const rx01::OnGun* g3 = rx01::On(23064);
        const scopemarks::Marks* g3Dot = rx01::MarksOn(23064);
        Extent mesh;
        for (const sightmodels::Vertex& v : sightmodels::kRx01Dot)
            mesh.Add(v.x, v.y);
        std::string sizes;
        float offLine = 0.0f;
        bool round = g3 && g3Dot && Near(sightmodels::kRx01Dot[2].x, rx01::kDotMiddleX, 1e-5f) && Near(sightmodels::kRx01Dot[2].y, rx01::kEyepiece[1], 2e-5f);
        for (const rx01::OnGun& row : rx01::kOnGuns) {
            const scopemarks::Marks* m = rx01::MarksOn(row.body);
            const Extent e = m ? Of(*m) : Extent{};
            if (m)
                offLine = std::max(offLine, std::max(std::fabs(m->bright[2].x), std::fabs(m->bright[2].y)));
            round = round && m && Near(e.Half(0) / e.Half(1), mesh.Half(0) / mesh.Half(1), 0.01f) &&
                    Near(e.Half(0) / Of(*g3Dot).Half(0), g3->eye[2] / row.eye[2], 0.01f);
            char one[80];
            std::snprintf(one, sizeof(one), "%s%s %.2f mrad", sizes.empty() ? "" : ", ", row.gun, e.Half(0) * 2000.0f);
            sizes += one;
        }
        std::snprintf(what, sizeof(what),
                      "s2 the dots' sizes across, each one's eye's distance's: %s; each one's middle on its line, the furthest off it %.2f mrad (%.1f cm at 50 m: the G3A3's as it was "
                      "read)",
                      sizes.c_str(), offLine * 1000.0f, offLine * 5000.0f);
        Check(round && offLine < 2e-4f && police == 4, what);
    }

    // ---- s3: the Kobra's rows ----
    {
        // Comrades, 2026-12-12 (build\survey\ASVal_zoom2.txt): 29 zoomed lines, "Held gun: 15012: the view on its frame: eye (0.000 0.104 0.153)" (its y 0.104 in
        // 24 of them, 0.105 in 5), its forward's mean over them; "Glass 18/0: the view in its bone 0: eye (0.0001 0.0402 -0.5849)"; "Glass 23398_18_0: the view's
        // projection 6.314: a FOV of 18.00"; "c0: 1 0 0 0".
        const sightlines::Line* val = sightlines::On(asvalrows::kBody, 6492, 210);
        const bool numbers = val && val->measured && val->eye[0] == 0.0f && val->eye[1] == 0.104f && val->eye[2] == 0.153f && val->forward[0] == -0.0004f &&
                             val->forward[1] == -0.0001f && val->forward[2] == 1.0f && val->marksEye[0] == 0.0001f && val->marksEye[1] == 0.0402f &&
                             val->marksEye[2] == -0.5849f && val->weapon == 6.314f && Near(val->world, Projection(40.0f), 1e-4f) && val->colour[0] == 1.0f &&
                             val->colour[1] == 0.0f && val->colour[2] == 0.0f;
        bool own = val != nullptr;
        for (int k = 0; own && k < 3; ++k)
            own = val->eye[k] == asvalrows::kZoomedEye[k] && val->forward[k] == asvalrows::kZoomedForward[k];
        const zoomeye::Sight& valSight = zoomeye::kAsValKobra;
        const float up = val ? sightlines::Up(*val) : 9.0f, frameY = val ? valSight.socket[1] + val->marksEye[1] : 0.0f, frameZ = val ? valSight.socket[2] + val->marksEye[2] : 0.0f;
        std::snprintf(what, sizeof(what),
                      "s3 the Kobra's line on the AS Val, read in the game: its eye, its forward and its marks' eye the recording's (%d), the first two asvalrows.h's (%d); %.3f degrees "
                      "under the frame's z, the gun's own up %.2f: its bullets fly as without it; its marks' eye %.4f up and %.4f along the frame, the view's %.3f and %.3f",
                      numbers, own, up, asvalrows::kUp, frameY, frameZ, val ? val->eye[1] : 0.0f, val ? val->eye[2] : 0.0f);
        Check(numbers && own && std::fabs(up - asvalrows::kUp) < 0.01f && Near(frameY, 0.104f, 0.001f) && Near(frameZ, 0.153f, 0.001f), what);

        if (dumps)
            fromData("s3", valSight);

        const sightlines::Line* ak = sightlines::On(21723, 6492, 210);
        const zoomeye::Gun& g = *zoomeye::GunNamed("AK-74M");
        const zoomeye::Sight& s = *zoomeye::SightOn("AK-74M", "Kobra");
        const OwnLine irons = LineOfGun(skin, g.body);
        const float distance = zoomeye::DistanceBack(g, s);
        if (!ak || !irons.found) {
            Check(false, "s3 no Kobra row for the AK-74M in sightlines.h, or its own line not found in skin.cpp");
        } else {
            // Comrades, 2026-12-16 (build\survey\ak74m_Kobra_glass.txt): 16 zoomed lines, the eye on the frame (0.000 0.107 0.114) in every one.
            const Meets onMarks = AtMarks(ak->marksEye, ak->forward);
            const float frame[2] = {s.socket[1] + ak->marksEye[1], s.socket[2] + ak->marksEye[2]};
            const bool read = ak->measured && ak->eye[0] == 0.0f && ak->eye[1] == 0.107f && ak->eye[2] == 0.114f && ak->forward[0] == -0.0002f && ak->forward[1] == s.read.forwardY &&
                              ak->forward[2] == 1.0f && ak->marksEye[0] == 0.0f && ak->marksEye[1] == s.read.eyeY && ak->marksEye[2] == s.read.eyeZ && ak->weapon == 6.314f &&
                              ak->colour[0] == 1.0f && ak->colour[1] == 0.0f && ak->colour[2] == 0.0f;
            std::snprintf(what, sizeof(what),
                          "s3 the Kobra's line on the AK-74M, read in the game (its numbers the recording's: %d): the eye %.2f cm behind its marks (worked out %.2f), %.4f up and %.4f "
                          "along the frame by them, the view's %.3f and %.3f; its line %.3f degrees under the frame's z, its irons' own %.2f: its bullets move %.1f cm at 50 m with it; "
                          "on the marks at y %.4f, where every gun's Kobra has it (0.0402)",
                          read, -ak->marksEye[2] * 100.0f, distance * 100.0f, frame[0], frame[1], ak->eye[1], ak->eye[2], sightlines::Up(*ak), irons.up,
                          std::tan(Rad(irons.up - sightlines::Up(*ak))) * 5000.0f, onMarks.y);
            Check(read && Near(-ak->marksEye[2], distance, 0.0008f) && Near(frame[0], ak->eye[1], 0.0006f) && Near(frame[1], ak->eye[2], 0.0006f) &&
                      std::fabs(sightlines::Up(*ak) - irons.up) < 0.05f && Near(onMarks.y, 0.0402f, 1e-4f) && Near(ak->weapon, Projection(s.renderFov), 1e-3f) &&
                      Near(ak->world, Projection(s.worldFov), 1e-4f),
                  what);
        }
        if (dumps)
            fromData("s3", s);
        else
            noDumps("s3", "the AS Val's and the AK-74M's Kobras' offsets, places and FOVs");

        // Every gun's marks there today, against the game's own.
        if (val && ak) {
            const float every = Of(scopemarks::kKobra).Half(0), valWide = Of(*sightlines::MarksOf(val)).Half(0), akWide = Of(*sightlines::MarksOf(ak)).Half(0);
            const float valBig = every / valWide, akBig = every / akWide;
            std::snprintf(what, sizeof(what),
                          "s3 every gun's Kobra marks (read on the AN-94, the eye 42.4 cm behind them) are %.2f times too big on the AS Val (%.1f cm) and %.2f on the AK-74M (%.1f cm): "
                          "the bars %.1f mrad across, their rows' %.1f and %.1f",
                          valBig, -val->marksEye[2] * 100.0f, akBig, -ak->marksEye[2] * 100.0f, every * 2000.0f, valWide * 2000.0f, akWide * 2000.0f);
            Check(Near(valBig, 1.38f, 0.01f) && Near(akBig, 1.36f, 0.01f), what);
        }
    }

    // ---- s4: the EoTech's rows ----
    {
        Extent ours;
        for (const sightmodels::Vertex& v : sightmodels::kEotechSmall)
            ours.Add(v.x, v.y);
        std::vector<sightmodels::Vertex> small, big;
        if (!LoadPart(dir + "\\gamemesh\\eotech_reticule_small_1p_mesh\\mesh_324_0_", 324, 0, 24, small)) {
            Skip("s4 sightmodels::kEotechSmall against the game's mesh: no build\\gamemesh\\eotech_reticule_small_1p_mesh (gamesounds --mesh "
                 "weapons/accessories/eotech/eotech_reticule_small_1p_mesh)");
        } else {
            bool same = small.size() == std::size(sightmodels::kEotechSmall);
            for (size_t i = 0; same && i < small.size(); ++i) {
                const sightmodels::Vertex &a = small[i], &b = sightmodels::kEotechSmall[i];
                same = a.x == b.x && a.y == b.y && a.z == b.z && a.u == b.u && a.v == b.v;
            }
            Extent bigs;
            if (LoadPart(dir + "\\gamemesh\\eotech_reticule_1p_mesh\\mesh_324_0_", 324, 0, 24, big))
                for (const sightmodels::Vertex& v : big)
                    bigs.Add(v.x, v.y);
            std::snprintf(what, sizeof(what),
                          "s4 sightmodels::kEotechSmall the game's small reticle to the bit (%zu vertices), its middle (%.6f %.6f), the rows' (%.6f %.6f), %.2f mm to its side; the big "
                          "one's, the M4A1's, %.2f",
                          small.size(), ours.Middle(0), ours.Middle(1), eotechrows::kMiddle[0], eotechrows::kMiddle[1], ours.Half(0) * 1000.0f, big.empty() ? 0.0f : bigs.Half(0) * 1000.0f);
            Check(same && Near(ours.Middle(0), eotechrows::kMiddle[0], 2e-5f) && Near(ours.Middle(1), eotechrows::kMiddle[1], 2e-5f) &&
                      (big.empty() || Near(ours.Half(0) / bigs.Half(0), 0.61f, 0.02f)),
                  what);
        }
        struct Was {
            const char* gun;
            float tooBig;
        };
        // (How much too big the M4A1's marks are there.)
        constexpr Was kWas[] = {{"UMP-45", 1.35f}, {"G36C", 1.16f}, {"SG 553", 1.46f}, {"P90", 1.30f}, {"F2000", 1.39f}, {"MP7", 1.12f}};
        int inGame = 0, bySum = 0;  // (the rows read in the game, those worked out alone)
        for (const eotechrows::OnGun& row : eotechrows::kOnGuns) {
            const zoomeye::Gun* g = zoomeye::GunNamed(row.gun);
            const zoomeye::Sight* s = zoomeye::SightOn(row.gun, "EoTech");
            const OwnLine own = LineOfGun(skin, row.body);
            float was = 0.0f;
            for (const Was& w : kWas)
                was = std::strcmp(w.gun, row.gun) == 0 ? w.tooBig : was;
            if (!g || !s || !own.found || g->body != row.body) {
                std::snprintf(what, sizeof(what), "s4 the EoTech on the %s: its gun, its sight's data or its own line not found", row.gun);
                Check(false, what);
                continue;
            }
            const bool read = zoomeye::IsRead(*s);
            ++(read ? inGame : bySum);
            const float distance = zoomeye::DistanceBack(*g, *s), over = zoomeye::HeightOver(*g, *s);
            const float game = read ? zoomeye::ViewAtMarks(s->read) - eotechrows::kMiddle[1] : 0.0f;
            const Meets at = AtMarks(row.eye, row.forward);
            const scopemarks::Marks* m = eotechrows::MarksOf(eotechrows::On(row.body));
            const Extent e = Of(*m);
            const float tooBig = Of(scopemarks::kEotech).Half(0) / e.Half(0);
            char known[200], view[200];
            if (read) {
                std::snprintf(known, sizeof(known), "read in the game: the eye %.2f cm behind its marks (read %.2f, worked out %.2f)", -row.eye[2] * 100.0f, -s->read.eyeZ * 100.0f,
                              distance * 100.0f);
                std::snprintf(view, sizeof(view), "the game's own view, %.2f degrees down there, passes %+.2f mm of that middle", std::atan(-s->read.forwardY) * 180.0f / kPi,
                              game * 1000.0f);
            } else {
                std::snprintf(known, sizeof(known), "WORKED OUT, not read in the game yet: the eye %.2f cm behind its marks (the sum %.2f)", -row.eye[2] * 100.0f, distance * 100.0f);
                std::snprintf(view, sizeof(view), "by the sum the eye is %.2f mm over their bone, that middle %.2f", over * 1000.0f, eotechrows::kMiddle[1] * 1000.0f);
            }
            std::snprintf(what, sizeof(what),
                          "s4 the EoTech on the %s, %s, along the gun's own sights' line (up %.2f: %.3f) through their middle (%.5f %.5f), FOV %.1f over %.0f (%.3f over %.3f); its ring "
                          "%.2f mrad across (its marks reach %.4f), the M4A1's there today %.2f (%.4f), %.2f times too big; %s",
                          row.gun, known, own.up, Under(row.forward), at.x, at.y, s->renderFov, s->worldFov, row.weapon, eotechrows::kWorld, e.Half(0) * 2000.0f, m->reach,
                          Of(scopemarks::kEotech).Half(0) * 2000.0f, scopemarks::kEotech.reach, tooBig, view);
            const bool eye = read ? row.known == rx01::Known::kMeasured && row.eye[2] == s->read.eyeZ && Near(-row.eye[2], distance, 0.0008f) && std::fabs(game) < 2e-4f
                                  : row.known == rx01::Known::kWorkedOut && Near(-row.eye[2], distance, 6e-5f) && Near(over, eotechrows::kMiddle[1], 0.001f);
            Check(eye && row.eye[0] == 0.0f && row.forward[0] == 0.0f && row.forward[2] == 1.0f && Near(row.forward[1], -std::tan(Rad(own.up)), 2e-6f) &&
                      Near(at.y, eotechrows::kMiddle[1], 2e-5f) && Near(row.weapon, Projection(s->renderFov), 1e-4f) && Near(eotechrows::kWorld, Projection(s->worldFov), 1e-4f) &&
                      m->brightCount == 324 && !m->dark && std::fabs(e.Middle(0)) < 1e-4f && std::fabs(e.Middle(1)) < 1e-4f && Near(tooBig, was, 0.02f),
                  what);
            if (dumps && data.Has(row.gun)) {
                fromData("s4", *s);
            } else if (dumps) {
                std::snprintf(what, sizeof(what), "s4 the EoTech on the %s in its blueprint: no dump of it in build\\gamesounds\\ebx (gamesounds --dump: %s.txt)", row.gun, g->dump);
                Skip(what);
            }
        }
        if (!dumps)
            noDumps("s4", "the EoTech's offsets, places and FOVs");
        // Every other gun as before: no row on the M4A1 (whose marks they are) nor on any other gun with a row in skin.cpp.
        int others = 0, withRow = 0;
        for (const std::string& line : skin) {
            OwnLine row;
            unsigned b = 0;
            if (KindRow(line, b, row) && b != 19314)
                ++others, withRow += eotechrows::On(b) != nullptr;
        }
        for (unsigned b : {m249rows::kBody, asvalrows::kBody, 0u})
            ++others, withRow += eotechrows::On(b) != nullptr;
        std::snprintf(what, sizeof(what),
                      "s4 %d rows read in the game and %d worked out alone (the MP7's); no row of the EoTech's on the M4A1 (%d) nor on any of %d guns but those (%d with one): there its "
                      "marks are the M4A1's and its lens along the gun's z, with the word or without",
                      inGame, bySum, eotechrows::On(22194) != nullptr, others, withRow);
        Check(!eotechrows::On(22194) && others > 12 && withRow == 0 && inGame == 5 && bySum == 1 && std::size(zoomeye::kUnread) == 1, what);
    }

    // ---- s5: skin.cpp ----
    if (skin.empty() || Lines(src + "\\eotechrows.h").empty()) {
        std::snprintf(what, sizeof(what), "s5 skin.cpp: %s isn't this test's sources (no eotechrows.h in it): run it from the folder it was built in", src.c_str());
        Skip(what);
    } else {
        const int startsOff = Count(skin, "std::atomic<bool> g_eotechLine{kSightWordsOnByDefault};"), offAgain = Count(skin, "int eotechLine = kSightWordsOnByDefault;"),
                  word = Count(skin, "std::strstr(line, \"eotechline\")"), takes = Count(skin, "sscanf_s(el + 10, \"%d\", &eotechLine);"),
                  set = Count(skin, "g_eotechLine.exchange(eotechLine != 0) != (eotechLine != 0)"), loads = Count(skin, "g_eotechLine.load("), asked = Count(skin, "eotechrows::On("),
                  gated = Count(skin, "return g_eotechLine.load(std::memory_order_relaxed) && s.body.indexCount == eotechrows::kSightBody[0] && s.body.startIndex == eotechrows::kSightBody[1]"),
                  row = Count(skin, "{{9384, 0, 0}, "), lens = Count(skin, "const bool gunsLine = sight.gunsLine || g_sightsLineAll.load(std::memory_order_relaxed) || EotechRow(sight, kind.bodyIndices) ||"),
                  uses = Count(skin, "EotechRow("), marksOf = Count(skin, "eotechrows::MarksOf(");
        std::snprintf(what, sizeof(what),
                      "s5 skin.cpp: weapon.txt \"eotechline\" on at the start (%d), on again with its line gone (%d), read (%d, %d), set and said (%d); the rows only with it and only for "
                      "the EoTech (the word read %d, the rows asked %d, gated %d; the sight's row %d); its marks (%d) and its line (%d) all they're used for (%d with the function itself)",
                      startsOff, offAgain, word, takes, set, loads, asked, gated, row, marksOf, lens, uses);
        Check(startsOff == 1 && offAgain == 1 && word == 1 && takes == 1 && set == 1 && loads == 1 && asked == 1 && gated == 1 && row == 1 && marksOf == 1 && lens == 1 && uses == 3 &&
                  eotechrows::kSightBody[0] == 9384 && eotechrows::kSightBody[1] == 0,
              what);
        // The marks a lens is given: a Kobra's own line's, the EoTech's own row's, else every gun's as before.
        const int line = LineOf(skin, "if (const sightlines::Line* line = MeasuredLine(s, gunBody))"), its = LineOf(skin, "if (const eotechrows::OnGun* row = EotechRow(s, gunBody))"),
                  before = LineOf(skin, "return s.marksOn ? s.marksOn(gunBody) : s.marks;");
        std::snprintf(what, sizeof(what), "s5 SightMarks: a Kobra's own line (line %d), the EoTech's own row (%d), then every gun's as before (%d)", line + 1, its + 1, before + 1);
        Check(line > 0 && its == line + 2 && before > its && before < its + 8, what);
        // An EoTech's dot and the rounds at 50 m on each gun held with it, its own word on ("sg553 1"...) and no other, then with "eotechline 1" too. The lens's
        // line is skin.cpp's own statement, its terms taken out of the source and worked out here one by one (one this test doesn't know fails it); the rounds
        // go along the gun's sights' line through the glass (aimrules::HeldShotLine), wherever the glass is.
        std::string said;
        for (int i = LineOf(skin, "const bool gunsLine = "); i > 0 && i < static_cast<int>(skin.size()) && said.find(';') == std::string::npos && said.size() < 600; ++i)
            said += skin[static_cast<size_t>(i)].substr(std::min(skin[static_cast<size_t>(i)].find_first_not_of(' '), skin[static_cast<size_t>(i)].size())) + " ";
        std::vector<std::string> terms;
        const size_t from = said.find("= "), to = said.find(';');
        for (size_t a = from == std::string::npos || to == std::string::npos ? to : from + 2; a < to;) {
            const size_t next = std::min(said.find(" || ", a), to);
            terms.push_back(said.substr(a, next - a));
            a = next + 4;
        }
        bool known = !terms.empty();
        const auto onLine = [&](unsigned body, bool word) {
            bool out = false;
            for (const std::string& t : terms)
                if (t == "EotechRow(sight, kind.bodyIndices)")
                    out = out || (word && eotechrows::On(body));
                else if (t == "kind.optIn == kOptInSg553")  // (the SG 553's row's own word: its lens is drawn only with it)
                    out = out || body == sg553rows::kBody;
                else if (t != "sight.gunsLine" && t != "g_sightsLineAll.load(std::memory_order_relaxed)")  // (the EoTech's row's, false: g3a3sighttest g4; "sightsline")
                    known = false;
            return out;
        };
        const auto apart = [&](unsigned body, bool word) {  // (how far over the rounds the dot is at 50 m, metres)
            const OwnLine own = LineOfGun(skin, body);
            const float glass[3] = {0.0f, own.sights[1], 0.15f}, range = 50.0f, up = std::tan(Rad(own.up));
            float start[3];
            aimrules::HeldShotLine(own.sights, own.up, glass, start);
            const float rounds = start[1] - (range - start[2]) * up, dot = glass[1] - (onLine(body, word) ? (range - glass[2]) * up : 0.0f);
            return own.found ? dot - rounds : 9.0f;
        };
        struct Held {
            const char* gun;
            unsigned body;
            float before;  // (with its own word alone, cm: as before the rows of 2026-12-16)
        };
        constexpr Held kHeld[] = {{"SG 553", 17937, 0.0f}, {"P90", 16398, 69.6f}, {"G36C", 21105, -5.2f}, {"UMP-45", 19314, 4.4f}, {"F2000", 18720, 0.0f}, {"MP7", 24186, 0.0f},
                                  {"M4A1", 22194, 0.0f}};
        std::string alone, withWord;
        bool asBefore = true, together = true;
        for (const Held& h : kHeld) {
            const float one = apart(h.body, false) * 100.0f, two = apart(h.body, true) * 100.0f;
            asBefore = asBefore && Near(one, h.before, 0.1f), together = together && Near(two, 0.0f, 0.1f);
            const auto add = [&](std::string& list, float cm) {
                char text[80];
                std::snprintf(text, sizeof(text), "%s%s %.1f", list.empty() ? "" : ", ", h.gun, std::fabs(cm) < 0.05f ? 0.0f : cm);
                list += text;
            };
            add(alone, one);
            add(withWord, two);
        }
        std::snprintf(what, sizeof(what),
                      "s5 an EoTech's dot over the rounds at 50 m, cm, its lens's line skin.cpp's own (%zu terms, each known here: %d): with the gun's own word alone %s (the SG 553's "
                      "line and rounds moved on 2026-12-16, so its dot with them; the others as they always were); with \"eotechline 1\" %s",
                      terms.size(), known, alone.c_str(), withWord.c_str());
        Check(known && asBefore && together, what);
        const int rx = Count(skin, "{{rx01::kBody[0], rx01::kBody[1], 0}, &g_rx01Lens,"), rxOff = Count(skin, "std::atomic<bool> g_rx01Lens{kSightWordsOnByDefault};"),
                  kobraOff = Count(skin, "std::atomic<bool> g_kobraLine{kSightWordsOnByDefault};"),
                  kobraGate = Count(skin, "return g_kobraLine.load(std::memory_order_relaxed) ? sightlines::On(gunBody, s.body.indexCount, s.body.startIndex) : nullptr;");
        std::snprintf(what, sizeof(what),
                      "s5 the RX01's lens goes by \"rx01lens\" on every gun with a row (%d, on at the start %d), a Kobra's own line by \"kobraline\" (%d, on at the start %d)", rx,
                      rxOff, kobraGate, kobraOff);
        Check(rx == 1 && rxOff == 1 && kobraOff == 1 && kobraGate == 1, what);
    }

    std::printf("sightrowstest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
