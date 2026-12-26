// The player's own hands in the jet's back seat (src/seathands.h, pilotarms.h, jethands.h: header only, as skin.cpp's DrawPilotArms and hands.cpp's
// SeatHandsStep run them), without the game. Each check prints PASS, FAIL or SKIP with its numbers; the exit code is the number failed.
//   p1  the pilot's five draws: palettes of 60 at most, no bone twice in one, every bone under the skeleton's count, the entries no vertex uses inside;
//       every key told only by its own count and start with base 0, and no other draw's the mod knows or the game drew on the levels with gloves
//   p2  what a bone is drawn by (PartOf) against skin.cpp's own rows and maps, read from its text: every bone of the Marines' six rows that a vertex uses
//       on the same hand, the same part of the solved arm and, in the gloves' row, the same glove's bone; the body's folded
//   p3  every bone of hers that a vertex uses is known: a hand's, an arm's or the body's
//   p4  the palettes: hands in the bind pose come out as the view's own move, bone for bone; every bone finite, rigid where it's drawn (turned, never
//       mirrored or scaled) or on one point, the same bone alike in all five draws (the depth's under the colour's)
//   p5  the place: through each eye's own first-person view (the game's: turned anyhow, its eye metres from the origin, both eyes' from one place or each
//       from its own) every bone of the hands lands where the picture's eye sees the controller's hand, the depth the same; the correction for the head
//       pose the picture is drawn with taken in
//   p6  a hand not seen: every bone of it and its arm on the body's fold, the other hand as with both; neither seen: no palette
//   p7  the arms (armik.h) for hands all about the seat: the forearm's bones meet the hand at the wrist and the upper arm at the elbow, 26 and 30 cm long,
//       always: nothing of them stretches (at the shoulder the upper arm may run into the collar, as on foot: said, behind the eyes)
//   p8  weapon.txt's words: on without a line and without a file; "jethands 0", "2", "1", "jethandslog 1", the last line of each; a word that only holds them
//       left alone; their lines taken out of the text, every other line as it was
//   p9  when (TellWay): a scripted shot and the mod's hands off the game's arms, however else; hands three frames old the game's; neither hand seen nothing
//       drawn; a view or a block not known the game's
//   p10 the test's hands: ahead of the head and within its picture, right and left, each a turn
//   p11 the wiring in src: the draws by their key only in the back seat, before every other route (after the mesh dump's); the blocks kept whole there; the
//       words read at every read and without a file; the hands made in the seat's branch and let go of with it; the pod's seat without; camera.cpp's builds
//       named by the game camera's own rows in the jet
//   p12 the game's files (build\gamemesh\arms1p_femalepilot_mesh and arms1p_bareglove03_mesh, gamesounds --mesh; SKIP without them): each section's key,
//       palette and unused entries as the table says; her fingers' bind places against the Marines'; and her mesh drawn on hands and solved arms: no edge
//       of it ahead of the eyes stretched more than the Marines' own arms are by the same hands
//   p13 src/jethands.cpp's own Place with the head turning at 120 degrees a second, ten draws a picture as the game orders them (her depth view first, before
//       any main view), pictures drawn from the build before or after the one the hands were made for among them: every bone of all ten where the controllers
//       are, seen from the head the picture is drawn from. Her view not known for any build's: all ten still with one place of the hands, never torn
//   p14 the same through scripted shots of 1 to 12 pictures, the next picture's cameras built before this one is drawn and not: the game's arms in every
//       picture of the shot and in no other, all ten draws alike
//   p15 the seat's lines: why the hands are off, once
// Usage: pilotarmstest [--dump <folder>]   (p12's meshes posed, a view of each side written there as .bmp: to look at)

#include "../src/armik.h"
#include "../src/dimaarms.h"
#include "../src/handpose.h"
#include "../src/jetgrips.h"
#include "../src/jethands.h"
#include "../src/jetwholerun.h"
#include "../src/pilotarms.h"
#include "../src/pilotbody.h"
#include "../src/seathands.h"
#include "../src/viewturn.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// (Of the mod, what src/jethands.cpp asks for: at the file's end.)
namespace camera {
bool HandsOffDrawn(float* out);
}
namespace views {
float EyeOffset(int eye);
}

namespace {

using pilotarms::kDraws;
using seathands::Hands;
using seathands::Kind;
using seathands::Part;

constexpr float kDeg = 3.14159265f / 180.0f;
constexpr int kPaletteFloats = dimaarms::kPaletteBones * 12;
std::vector<std::string> g_log;  // what src/jethands.cpp logs
int g_failed = 0, g_counted = 0, g_skipped = 0;
std::string g_dump;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-4s SKIP  %s | %s\n", id, what, why);
    ++g_skipped;
}

bool SlurpFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::stringstream s;
    s << f.rdbuf();
    out.clear();
    for (char c : s.str())
        if (c != '\r')
            out += c;
    return true;
}
// The folder above this program's (the project's or the worktree's own, its build folder beside its sources).
std::string Above() {
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return {};
    std::string dir(self, n);
    for (int k = 0; k < 2; ++k) {
        const size_t at = dir.find_last_of("\\/");
        if (at == std::string::npos)
            return {};
        dir.resize(at);
    }
    return dir + "\\";
}
bool SlurpSource(const char* relative, std::string& out) {
    const std::string above = Above();
    return (!above.empty() && SlurpFile(above + relative, out)) || SlurpFile(relative, out);
}
const char* Wired(bool yes) { return yes ? "wired" : "NOT"; }

// ---- small matrices (3x4 rows) ----
void Identity(float* m) {
    std::memset(m, 0, 12 * sizeof(float));
    m[0] = m[5] = m[10] = 1.0f;
}
// A turn (degrees about x, then y, then z) and a place.
void Posed(float ax, float ay, float az, float x, float y, float z, float* m) {
    const float cx = std::cos(ax * kDeg), sx = std::sin(ax * kDeg), cy = std::cos(ay * kDeg), sy = std::sin(ay * kDeg), cz = std::cos(az * kDeg),
                sz = std::sin(az * kDeg);
    const float a[12] = {1, 0, 0, 0, 0, cx, -sx, 0, 0, sx, cx, 0}, b[12] = {cy, 0, sy, 0, 0, 1, 0, 0, -sy, 0, cy, 0},
                c[12] = {cz, -sz, 0, 0, sz, cz, 0, 0, 0, 0, 1, 0};
    float t[12];
    seathands::Compose(b, a, t);
    seathands::Compose(c, t, m);
    m[3] = x, m[7] = y, m[11] = z;
}
float Det(const float* m) {
    return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
}
// How far a matrix's turn is from a true one (its rows' lengths and squareness), the most.
float OffRigid(const float* m) {
    float worst = 0.0f;
    for (int r = 0; r < 3; ++r)
        for (int s = r; s < 3; ++s) {
            const float d = m[r * 4] * m[s * 4] + m[r * 4 + 1] * m[s * 4 + 1] + m[r * 4 + 2] * m[s * 4 + 2];
            worst = std::fmax(worst, std::fabs(d - (r == s ? 1.0f : 0.0f)));
        }
    return worst;
}
bool OnePoint(const float* m) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (m[r * 4 + c] != 0.0f)
                return false;
    return true;
}
float Apart(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

// ---- hands as hands.cpp's SeatHandsStep makes them ----
// The hand at its wrist: its palm bone's turn without its widening (hands.cpp's ArmHand).
void WristOf(const Hands& h, int side, float* hand) {
    float bone[12], at[3];
    seathands::GloveBone(h, side, side == 0 ? 1 : 32, bone);
    const float wrist[3] = {side == 0 ? armik::kWrist[0] : -armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
    seathands::At(bone, wrist, at);
    float x[3] = {bone[0], bone[4], bone[8]}, y[3] = {bone[1], bone[5], bone[9]};
    auto unit = [](float* v) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        for (int i = 0; i < 3; ++i)
            v[i] /= l;
    };
    unit(x);
    const float d = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
    for (int i = 0; i < 3; ++i)
        y[i] -= d * x[i];
    unit(y);
    const float z[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
    for (int i = 0; i < 3; ++i) {
        hand[i * 4] = x[i], hand[i * 4 + 1] = y[i], hand[i * 4 + 2] = z[i];
        hand[i * 4 + 3] = at[i] - (x[i] * wrist[0] + y[i] * wrist[1] + z[i] * wrist[2]);
    }
}
// Both hands with their palms at given places in the head's space, each on a controller's grip turned from the test's own, their fingers bent; the arms
// solved from shoulders below the head.
struct Pose {
    float palm[2][3];
    float turn[2][3];  // degrees
    float curl, thumb;
};
// The bind pose's hand onto a hand held out level: its fingers' way ahead (-z), its palm down.
void Level(int side, float* m) {
    const float sx = side == 0 ? 1.0f : -1.0f;
    // The hand's axes in the bind space (handpose.cpp's: along the fingers, across to the little finger, out of the palm).
    const float along[3] = {0.437f * sx, -0.544f, 0.716f}, palm[3] = {-0.639f * sx, -0.748f, -0.179f};
    float across[3] = {along[1] * palm[2] - along[2] * palm[1], along[2] * palm[0] - along[0] * palm[2], along[0] * palm[1] - along[1] * palm[0]};
    const float l = std::sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
    // The same three in the head's space: ahead, down, and their cross product.
    const float ahead[3] = {0, 0, -1}, down[3] = {0, -1, 0}, over[3] = {-1, 0, 0};  // (ahead x down = (0*0 - -1*-1, ...) = (-1, 0, 0))
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = ahead[i] * along[j] + down[i] * palm[j] + over[i] * across[j] / l;
    m[3] = m[7] = m[11] = 0.0f;
}
Hands Make(const Pose& p, bool left, bool right, bool arms) {
    Hands h;
    h.seen[0] = left, h.seen[1] = right;
    handpose::Fingers f;
    for (float& c : f.curl)
        c = p.curl;
    f.thumb = p.thumb;
    f.spread = 0.7f;
    f.slim = 1.0f;
    handpose::Pose(f, 1.0f, h.left);
    handpose::PoseRight(f, 1.0f, h.right);
    const float toSide[2][3] = {{-1, 0, 0}, {1, 0, 0}}, up[3] = {0, 1, 0}, back[3] = {0, 0, 1};
    const float shoulder[2][3] = {{-0.18f, -0.22f, 0.10f}, {0.18f, -0.22f, 0.10f}};
    for (int s = 0; s < 2; ++s) {
        float turn[12], level[12], anchor[3];
        Posed(p.turn[s][0], p.turn[s][1], p.turn[s][2], 0, 0, 0, turn);
        Level(s, level);
        seathands::Compose(turn, level, h.glove[s]);
        seathands::At(h.glove[s], seathands::kPalm[s], anchor);
        for (int i = 0; i < 3; ++i)
            h.glove[s][i * 4 + 3] = p.palm[s][i] - anchor[i];
        if (!arms)
            continue;
        float hand[12];
        WristOf(h, s, hand);
        armik::State state;
        armik::Result r;
        armik::Solve(hand, shoulder[s], toSide[s], up, back, s == 1, armik::Params{}, state, r);
        std::memcpy(h.forearm[s], r.frame, sizeof(r.frame));
        std::memcpy(h.forearm[s][3], r.upper, sizeof(r.upper));
        float* c = h.forearm[s][4];
        const float sb[3] = {s == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
        Identity(c);
        c[0] = -1.0f, c[10] = -1.0f;  // (the bind pose's x its left, z its front)
        for (int i = 0; i < 3; ++i)
            c[i * 4 + 3] = r.shoulder[i] - (c[i * 4] * sb[0] + c[i * 4 + 1] * sb[1] + c[i * 4 + 2] * sb[2]);
        std::memcpy(h.fold[s], r.fold, sizeof(r.fold));
        h.arm[s] = true;
    }
    h.chest[0] = 0.0f, h.chest[1] = -0.22f, h.chest[2] = 0.10f;
    h.haveChest = arms;
    return h;
}
// Over a cockpit's sides, palms in and down; one hand at the face with a fist, the other low ahead; wide apart, turned about.
const Pose kPoses[] = {
    {{{-0.18f, -0.18f, -0.42f}, {0.18f, -0.18f, -0.42f}}, {{15, -10, -30}, {15, 10, 30}}, 0.1f, 0.0f},
    {{{-0.10f, -0.05f, -0.35f}, {0.14f, -0.26f, -0.50f}}, {{40, -20, -80}, {-20, 15, 60}}, 1.0f, 1.0f},
    {{{-0.45f, -0.25f, -0.25f}, {0.38f, 0.05f, -0.34f}}, {{-20, 30, 15}, {45, 5, 100}}, 0.5f, 0.3f},
};

// The game's per-view constants (352 bytes; viewturn.h's layout) of a camera with rows at eye.
constexpr int kPerViewFloats = viewturn::kPerViewBytes / 4;
void MakePerView(float* f, const float rows[9], const double eye[3], float across, float up) {
    for (int i = 0; i < kPerViewFloats; ++i)
        f[i] = static_cast<float>(i % 7) - 3.0f;
    float* view = f + viewturn::kViewAt;
    float* p = f + viewturn::kProjectionAt;
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            view[4 * r + i] = rows[3 * r + i];
        view[4 * r + 3] = static_cast<float>(-(rows[3 * r] * eye[0] + rows[3 * r + 1] * eye[1] + rows[3 * r + 2] * eye[2]));
    }
    view[12] = view[13] = view[14] = 0.0f;
    view[15] = 1.0f;
    for (int i = 0; i < 16; ++i)
        p[i] = 0.0f;
    p[0] = across, p[5] = up;
    p[10] = -1.0005f, p[11] = -0.06003f, p[14] = -1.0f;
    viewturn::Mul4(p, view, f + viewturn::kViewProjectionAt);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            f[viewturn::kFromEyeAt + 4 * r + c] = p[4 * r] * view[c] + p[4 * r + 1] * view[4 + c] + p[4 * r + 2] * view[8 + c];
        f[viewturn::kFromEyeAt + 4 * r + 3] = p[4 * r + 3];
    }
    for (int i = 0; i < 3; ++i)
        f[viewturn::kEyeAt + i] = static_cast<float>(eye[i]);
}
void RowsOf(float yaw, float pitch, float roll, float rows[9]) {
    float m[12], y[12], t[12];
    Posed(pitch, 0, roll, 0, 0, 0, m);
    Posed(0, yaw, 0, 0, 0, 0, y);
    seathands::Compose(y, m, t);
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 3; ++i)
            rows[3 * r + i] = t[i * 4 + r];  // (a camera's axes are its turn's columns)
}

// ---- p1 ----
struct Key {
    uint32_t count, start;
};
const Key kDrawn[] = {
#include "barestatetest_draws.inc"
};
void Tables() {
    int wrong = 0, others = 0;
    bool keys = true;
    std::string why;
    for (int i = 0; i < pilotarms::kDrawCount; ++i) {
        const pilotarms::Draw& d = kDraws[i];
        std::set<int> seen;
        if (d.boneCount <= 0 || d.boneCount > dimaarms::kPaletteBones)
            ++wrong, why += std::string(" ") + d.what + ": its palette's length";
        for (int k = 0; k < d.boneCount; ++k)
            if (d.bones[k] >= dimaarms::kSkeletonBones || !seen.insert(d.bones[k]).second)
                ++wrong, why += std::string(" ") + d.what + ": a bone";
        for (int e = 0; e < d.emptyCount; ++e)
            if (d.empty[e] >= d.boneCount)
                ++wrong, why += std::string(" ") + d.what + ": an unused entry outside it";
        keys = keys && pilotarms::DrawOf(d.count, d.start, 0) == i && pilotarms::DrawOf(d.count, d.start, 1) == -1 &&
               pilotarms::DrawOf(d.count + 3, d.start, 0) == -1 && pilotarms::DrawOf(d.count, d.start + 3, 0) == -1;
        others += dimaarms::DrawOf(d.count, d.start, 0) >= 0;
        for (const Key& k : kDrawn)
            others += k.count == d.count && k.start == d.start;
        for (const Key& k : {Key{13755, 15051}, Key{7617, 49995}, Key{2016, 13035}, Key{8529, 0}, Key{21189, 28806}, Key{4506, 8529}})
            others += k.count == d.count && k.start == d.start;
    }
    Report("p1", "the pilot's draws: palettes of 60 at most, no bone twice, unused entries inside; each key its own, none another draw's the mod or the game has",
           wrong == 0 && keys && others == 0 && pilotarms::kDrawCount == 5 && std::size(kDrawn) > 500, "%d draws, %d wrong%s; keys %s; %d of %zu others' alike",
           pilotarms::kDrawCount, wrong, why.c_str(), keys ? "each told by its count and start, base 0" : "NOT", others, std::size(kDrawn));
}

// ---- p2 ----
bool ReadInts(const std::string& code, const std::string& name, std::vector<int>& out) {
    const std::string head = "constexpr int8_t " + name + "[] = {";
    size_t at = code.find(head);
    if (at == std::string::npos)
        return false;
    at += head.size();
    const size_t end = code.find("};", at);
    if (end == std::string::npos)
        return false;
    out.clear();
    std::istringstream in(code.substr(at, end - at));
    std::string number;
    while (std::getline(in, number, ','))
        out.push_back(std::atoi(number.c_str()));
    return !out.empty();
}
bool ReadRoles(const std::string& code, std::vector<std::string>& roles) {
    const size_t at = code.find("constexpr ArmDraw kArmDraws[] = {"), end = at == std::string::npos ? at : code.find("\n};", at);
    if (end == std::string::npos)
        return false;
    roles.clear();
    for (size_t i = at; i < end;) {
        const size_t q = code.find('"', i);
        if (q == std::string::npos || q >= end)
            break;
        const size_t r = code.find('"', q + 1);
        if (r == std::string::npos || r >= end)
            return false;
        roles.push_back(code.substr(q + 1, r - q - 1));
        i = r + 1;
    }
    return roles.size() == static_cast<size_t>(dimaarms::kRowCount);
}
void Parts(const std::string& skin) {
    const char* const maps[] = {"kGlovesForearm", "kGloveDepthForearm", "kBareForearm", "kSleevesForearm", "kBodyDepthForearm"};
    std::vector<std::string> roles;
    std::vector<int> m[5];
    bool read = ReadRoles(skin, roles);
    for (int i = 0; i < 5; ++i)
        read = read && ReadInts(skin, maps[i], m[i]);
    if (!read) {
        Report("p2", "skin.cpp's rows and forearm maps read", false, "not all of them found in src\\skin.cpp");
        return;
    }
    int checked = 0, wrong = 0;
    std::string why;
    auto bad = [&](int row, int k, const char* what) {
        ++wrong;
        char line[96];
        std::snprintf(line, sizeof(line), " row %d entry %d (bone %d): %s;", row, k, dimaarms::kMarineRows[row].bones[k], what);
        why += line;
    };
    for (int r = 0; r < dimaarms::kRowCount; ++r) {
        const dimaarms::Row& row = dimaarms::kMarineRows[r];
        for (int k = 0; k < row.count && k < static_cast<int>(roles[r].size()); ++k) {
            const char role = roles[r][k];
            if (role == '-')
                continue;  // (no vertex)
            ++checked;
            const Part p = seathands::PartOf(row.bones[k]);
            const int side = role == 'L' || role == 'l' ? 0 : role == 'R' || role == 'r' ? 1 : -1;
            const int part = r < 5 && k < static_cast<int>(m[r].size()) ? m[r][k] : -1;
            if (side != p.side)
                bad(r, k, "its side");
            if ((side < 0) != (p.kind == Kind::kBody))
                bad(r, k, "the body's or not");
            // (10 and up: the glove's own bone, at the wrist: no part of the solved arm.)
            if (side >= 0 && (part >= 10 ? -1 : part) != p.part)
                bad(r, k, "its part of the arm");
            if (part >= 10 && p.glove != part - 10)
                bad(r, k, "its glove's bone at the wrist");
            if (r == dimaarms::kGlovesRow && p.glove != k)
                bad(r, k, "its glove's bone");
        }
    }
    Report("p2", "what draws a bone (PartOf) as skin.cpp draws it in the Marines' six rows: its side, its part of the solved arm, its glove's bone",
           wrong == 0 && checked > 170, "%d entries, %d wrong%s", checked, wrong, why.c_str());
}

// ---- p3 ----
void Known() {
    int hand = 0, sleeve = 0, body = 0, unknown = 0;
    std::string why;
    std::set<int> hands[2];
    for (const pilotarms::Draw& d : kDraws)
        for (int k = 0; k < d.boneCount; ++k) {
            if (pilotarms::Empty(d, k))
                continue;
            const Part p = seathands::PartOf(d.bones[k]);
            if (p.kind == Kind::kHand)
                ++hand, hands[p.side].insert(p.glove);
            else if (p.kind == Kind::kSleeve)
                ++sleeve;
            else if (dimaarms::IndexIn(seathands::kBodyBones, static_cast<int>(std::size(seathands::kBodyBones)), d.bones[k]) >= 0)
                ++body;
            else
                ++unknown, why += " " + std::to_string(d.bones[k]) + " in " + d.what + ";";
        }
    Report("p3", "every bone of hers that a vertex uses is a hand's, an arm's or the body's; both hands whole", unknown == 0 && hands[0].size() >= 20 && hands[1].size() >= 20,
           "%d entries of the hands (%zu of the left glove's 23 bones, %zu of the right's 22), %d of the sleeves, %d of the body, %d not known%s", hand,
           hands[0].size(), hands[1].size(), sleeve, body, unknown, why.c_str());
}

// ---- p4 ----
void Palettes() {
    Hands bind;
    bind.seen[0] = bind.seen[1] = bind.arm[0] = bind.arm[1] = bind.haveChest = true;
    for (int s = 0; s < 2; ++s) {
        Identity(bind.glove[s]);
        for (auto& f : bind.forearm[s])
            Identity(f);
        std::memcpy(bind.fold[s], seathands::kForearmMiddle[s], sizeof(bind.fold[s]));
    }
    for (auto& b : bind.left)
        Identity(b);
    for (auto& b : bind.right)
        Identity(b);
    bind.chest[1] = 1.45f;
    float view[12];
    Posed(20, 130, -8, 1.5f, -2.0f, 3.0f, view);
    float worst = 0.0f;
    int counted = 0;
    for (const pilotarms::Draw& d : kDraws) {
        float palette[kPaletteFloats];
        if (!seathands::Palette(bind, view, d.bones, d.boneCount, palette))
            worst = 1e9f;
        else
            for (int k = 0; k < d.boneCount; ++k) {
                if (seathands::PartOf(d.bones[k]).kind == Kind::kBody)
                    continue;
                ++counted;
                for (int i = 0; i < 12; ++i)
                    worst = std::fmax(worst, std::fabs(palette[k * 12 + i] - view[i]));
            }
    }
    Report("p4", "hands in the bind pose: every bone of them the view's own move", worst < 1e-5f && counted > 100, "%d entries, %.7f the most off", counted, worst);
    int entries = 0, points = 0, mirrored = 0, notFinite = 0, unlike = 0, wrote = 0;
    float off = 0.0f;
    for (const Pose& pose : kPoses)
        for (const bool arms : {true, false}) {
            const Hands h = Make(pose, true, true, arms);
            std::map<int, std::array<float, 12>> bones;
            for (const pilotarms::Draw& d : kDraws) {
                std::vector<float> palette(4096 / 4, 77.0f);  // (a block: the bones, then the tail)
                if (!seathands::Palette(h, view, d.bones, d.boneCount, palette.data()))
                    ++notFinite;
                for (size_t i = static_cast<size_t>(d.boneCount) * 12; i < palette.size(); ++i)
                    wrote += palette[i] != 77.0f;
                for (int k = 0; k < d.boneCount; ++k) {
                    const float* m = palette.data() + k * 12;
                    ++entries;
                    notFinite += !seathands::Finite(m, 12);
                    if (OnePoint(m)) {
                        ++points;
                    } else {
                        off = std::fmax(off, OffRigid(m));
                        mirrored += Det(m) < 0.0f;
                    }
                    std::array<float, 12> a;
                    std::memcpy(a.data(), m, sizeof(a));
                    const auto [it, fresh] = bones.emplace(d.bones[k], a);
                    unlike += !fresh && it->second != a;
                }
            }
        }
    Report("p4", "hands posed, with their arms solved and without: every bone finite, turned only, or on one point; a bone alike in all five draws; the block's rest untouched",
           notFinite == 0 && mirrored == 0 && off < 0.02f && unlike == 0 && wrote == 0 && points > 0,
           "%d entries, %d on a point, %d not finite, %d mirrored, %.4f the most off a turn, %d unlike, %d numbers past the bones", entries, points, notFinite, mirrored,
           off, unlike, wrote);
}

// ---- p5 ----
void Views() {
    float worst = 0.0f, worstW = 0.0f;
    int bones = 0, unread = 0, refused = 0;
    float off[12];
    Posed(1.5f, -2.0f, 0.7f, 0.004f, -0.003f, 0.006f, off);
    const float turns[][3] = {{0, 0, 0}, {75, -20, 10}, {-160, 40, -35}, {10, -80, 170}};
    const double origins[][3] = {{0.0, 0.0, 0.0}, {-3.1, 0.6, 1.2}, {240.5, -66.0, 811.25}};
    const Hands h = Make(kPoses[1], true, true, true);
    const seathands::Folds folds = seathands::FoldsOf(h);
    const pilotarms::Draw& d = kDraws[pilotarms::kGloves];
    for (const auto& t : turns)
        for (const auto& origin : origins)
            for (int eye = 0; eye < 2; ++eye)
                for (const bool own : {true, false})
                    for (const bool corrected : {false, true}) {
                        const float along = eye == 0 ? -0.0315f : 0.0315f;
                        // The view's eye: this eye's own place, or both eyes' from the middle.
                        float rows[9], f[kPerViewFloats], toDraw[12], palette[kPaletteFloats];
                        double from[3];
                        RowsOf(t[0], t[1], t[2], rows);
                        for (int i = 0; i < 3; ++i)
                            from[i] = origin[i] + (own ? rows[i] * along : 0.0f);
                        MakePerView(f, rows, from, 0.7552f, 0.7552f);
                        viewturn::BodyView v;
                        if (viewturn::ReadPerView(f, v) != viewturn::kPerViewOk) {
                            ++unread;
                            continue;
                        }
                        if (!seathands::ToDraw(v.rows, v.eye, along, corrected ? off : nullptr, toDraw) ||
                            !seathands::Palette(h, toDraw, d.bones, d.boneCount, palette)) {
                            ++refused;
                            continue;
                        }
                        for (int k = 0; k < d.boneCount; ++k) {
                            const Part p = seathands::PartOf(d.bones[k]);
                            if (p.kind != Kind::kHand)
                                continue;
                            ++bones;
                            // Where the hand is in the head's space, seen from this eye...
                            float bone[12], at[3], drawn[3];
                            seathands::Place(h, folds, p, bone);
                            seathands::At(bone, seathands::kPalm[p.side], at);
                            if (corrected)
                                seathands::At(off, at, at);
                            const float x = at[0] - along, y = at[1], z = at[2];
                            // ... and where the draw's own view-projection puts it (in metres across at its distance).
                            seathands::At(palette + k * 12, seathands::kPalm[p.side], drawn);
                            const float* vp = f + viewturn::kViewProjectionAt;
                            const float cx = vp[0] * drawn[0] + vp[1] * drawn[1] + vp[2] * drawn[2] + vp[3],
                                        cy = vp[4] * drawn[0] + vp[5] * drawn[1] + vp[6] * drawn[2] + vp[7],
                                        cw = vp[12] * drawn[0] + vp[13] * drawn[1] + vp[14] * drawn[2] + vp[15];
                            worst = std::fmax(worst, std::fmax(std::fabs(cx / 0.7552f - x), std::fabs(cy / 0.7552f - y)));
                            worstW = std::fmax(worstW, std::fabs(cw + z));
                        }
                    }
    Report("p5", "every bone of the hands lands where each picture's eye sees the controller's hand, whatever the draw's own view: its turn, its eye's place, one for both eyes or each its own",
           unread == 0 && refused == 0 && bones > 2000 && worst < 5e-4f && worstW < 5e-4f, "%d bones, %.2f mm across the most off, %.2f mm deep; %d views not read, %d refused",
           bones, worst * 1000.0f, worstW * 1000.0f, unread, refused);
    // A number not finite: refused, nothing written.
    float rows[9], toDraw[12], palette[kPaletteFloats];
    RowsOf(0, 0, 0, rows);
    const double eye[3] = {0, 0, 0}, nowhere[3] = {std::numeric_limits<double>::infinity(), 0, 0};
    Hands broken = h;
    std::fill(std::begin(palette), std::end(palette), 5.0f);
    seathands::ToDraw(rows, eye, 0.0f, nullptr, toDraw);
    broken.glove[0][3] = std::numeric_limits<float>::quiet_NaN();
    const bool refusedHand = !seathands::Palette(broken, toDraw, d.bones, d.boneCount, palette) &&
                             std::all_of(std::begin(palette), std::end(palette), [](float f) { return f == 5.0f; });
    const bool refusedView = !seathands::ToDraw(rows, nowhere, 0.0f, nullptr, toDraw);
    Report("p5", "a hand or a view with a number not finite: refused, nothing written", refusedHand && refusedView, "the hand %s, the view %s",
           refusedHand ? "refused" : "NOT", refusedView ? "refused" : "NOT");
}

// ---- p6 ----
void Unseen() {
    float view[12];
    Posed(5, 90, 0, 0.5f, 1.0f, -2.0f, view);
    int wrong = 0, folded = 0, kept = 0;
    for (const Pose& pose : kPoses)
        for (int gone = 0; gone < 2; ++gone) {
            const Hands both = Make(pose, true, true, true), one = Make(pose, gone != 0, gone != 1, true);
            float body[3];
            seathands::At(view, seathands::FoldsOf(one).body, body);
            for (const pilotarms::Draw& d : kDraws) {
                float a[kPaletteFloats], b[kPaletteFloats];
                if (!seathands::Palette(both, view, d.bones, d.boneCount, a) || !seathands::Palette(one, view, d.bones, d.boneCount, b)) {
                    ++wrong;
                    continue;
                }
                for (int k = 0; k < d.boneCount; ++k) {
                    const Part p = seathands::PartOf(d.bones[k]);
                    if (p.side == gone) {
                        const float at[3] = {b[k * 12 + 3], b[k * 12 + 7], b[k * 12 + 11]};
                        wrong += !OnePoint(b + k * 12) || Apart(at, body) > 1e-5f;
                        ++folded;
                    } else if (p.side == 1 - gone) {
                        wrong += std::memcmp(a + k * 12, b + k * 12, 12 * sizeof(float)) != 0;
                        ++kept;
                    }
                }
            }
        }
    const Hands none = Make(kPoses[0], false, false, true);
    float palette[kPaletteFloats];
    const bool nothing = !seathands::Palette(none, view, kDraws[0].bones, kDraws[0].boneCount, palette);
    Report("p6", "a hand not seen folded away whole with its arm, the other as with both; neither seen, no palette", wrong == 0 && folded > 100 && kept > 100 && nothing,
           "%d entries folded, %d of the other hand's as before, %d wrong; neither seen: %s", folded, kept, wrong, nothing ? "none made" : "MADE");
}

// ---- p7 ----
void ArmsMeet() {
    float wristGap = 0.0f, elbowGap = 0.0f, shoulderGap = 0.0f, fore = 0.0f, upper = 0.0f;
    int solved = 0;
    for (float x = -0.5f; x <= 0.51f; x += 0.25f)
        for (float y = -0.5f; y <= 0.31f; y += 0.2f)
            for (float z = -0.65f; z <= -0.14f; z += 0.17f)
                for (Pose at : kPoses) {
                    for (int s = 0; s < 2; ++s)
                        at.palm[s][0] = x, at.palm[s][1] = y, at.palm[s][2] = z;
                    const Hands h = Make(at, true, true, true);
                    for (int s = 0; s < 2; ++s) {
                        ++solved;
                        const float sx = s == 0 ? 1.0f : -1.0f;
                        const float W[3] = {armik::kWrist[0] * sx, armik::kWrist[1], armik::kWrist[2]}, E[3] = {armik::kElbow[0] * sx, armik::kElbow[1], armik::kElbow[2]},
                                    S[3] = {armik::kShoulder[0] * sx, armik::kShoulder[1], armik::kShoulder[2]};
                        float bone[12], hand[3], forearm[3], elbow[3], upperElbow[3], shoulder[3], collar[3];
                        seathands::GloveBone(h, s, s == 0 ? 1 : 32, bone);
                        seathands::At(bone, W, hand);
                        seathands::At(h.forearm[s][2], W, forearm);
                        seathands::At(h.forearm[s][0], E, elbow);
                        seathands::At(h.forearm[s][3], E, upperElbow);
                        seathands::At(h.forearm[s][3], S, shoulder);
                        seathands::At(h.forearm[s][4], S, collar);
                        wristGap = std::fmax(wristGap, Apart(hand, forearm));
                        elbowGap = std::fmax(elbowGap, Apart(elbow, upperElbow));
                        shoulderGap = std::fmax(shoulderGap, Apart(shoulder, collar));
                        fore = std::fmax(fore, std::fabs(Apart(elbow, forearm) - armik::kFore));
                        upper = std::fmax(upper, std::fabs(Apart(upperElbow, shoulder) - armik::kUpper));
                    }
                }
    Report("p7", "the arms from hands all about the seat: the hand, forearm and upper arm meet at their joints, the forearm 26 cm and the upper arm 30 cm always",
           solved > 400 && wristGap < 2e-3f && elbowGap < 2e-3f && fore < 2e-3f && upper < 2e-3f,
           "%d arms: gaps of %.2f mm at the wrist, %.2f at the elbow; lengths off by %.2f and %.2f mm at most; the upper arm's end up to %.0f mm into the shoulder (armik.h's, as on foot)",
           solved, wristGap * 1000, elbowGap * 1000, fore * 1000, upper * 1000, shoulderGap * 1000);
}

// ---- p8 ----
void WordsRead() {
    struct Row {
        const char* text;
        bool on, test, log;
    };
    const Row rows[] = {
        {"", true, false, false},
        {"seatarms 1\n", true, false, false},
        {"jethands 0\n", false, false, false},
        {"jethands\n", true, false, false},
        {"jethands 1\r\njethandslog 1\r\n", true, false, true},
        {"jethands 2\njethandslog 0", true, true, false},
        {"jethands 0\njethands 1\n", true, false, false},
        {"jethandslog\n", true, false, true},
        {"myjethands 0\njethands_x 0\nsound jethandsy\n", true, false, false},
        {"  jethands 0  \n", false, false, false},
    };
    int wrong = 0;
    std::string why;
    for (const Row& r : rows) {
        std::string text = r.text;
        const jethands::Words w = jethands::TakeLines(text.data());
        if (w.on != r.on || w.test != r.test || w.log != r.log)
            ++wrong, why += std::string(" \"") + r.text + "\"";
    }
    const jethands::Words none = jethands::TakeLines(nullptr);
    std::string text = "jetlog 1\r\njethands 2\r\nstandin 1\njethandslog 1\nknife 0";
    const std::string before = text;
    jethands::TakeLines(text.data());
    const bool taken = text.size() == before.size() && text.find("jethands") == std::string::npos && text.find("jetlog 1\r\n") == 0 &&
                       text.find("standin 1\n") != std::string::npos && text.find("\nknife 0") != std::string::npos &&
                       std::count(text.begin(), text.end(), '\n') == std::count(before.begin(), before.end(), '\n');
    Report("p8", "weapon.txt's words: on with no line and no file, 0 off, 2 the test, the log's own, the last of each; their lines taken out of the text, the others as they were",
           wrong == 0 && none.on && !none.test && !none.log && taken, "%zu texts, %d wrong%s; no file: %s; the text %s", std::size(rows), wrong, why.c_str(),
           none.on ? "on" : "OFF", taken ? "as it should be" : "NOT");
}

// ---- p9 ----
void When() {
    using jethands::Case;
    using jethands::TellWay;
    using jethands::Way;
    using jethands::Why;
    int wrong = 0, cases = 0;
    for (int bits = 0; bits < 32; ++bits)
        for (uint32_t age = 0; age < 5; ++age) {
            Case c;
            c.scripted = bits & 1, c.have = bits & 2, c.anySeen = bits & 4, c.haveView = bits & 8, c.haveBlock = bits & 16;
            c.age = age;
            Why why = Why::kWhys;
            const Way way = TellWay(c, why);
            ++cases;
            const bool fresh = c.have && age <= jethands::kFramesFresh;
            const Way want = c.scripted || !fresh ? Way::kGame : !c.anySeen ? Way::kNothing : c.haveView && c.haveBlock ? Way::kHands : Way::kGame;
            wrong += way != want || why == Why::kWhys || (way == Way::kHands) != (why == Why::kPlaced) || (way == Way::kNothing) != (why == Why::kNoneSeen);
        }
    Report("p9", "when: a scripted shot and hands not handed over the last two frames the game's arms; neither hand seen nothing; else the player's hands", wrong == 0,
           "%d cases, %d wrong", cases, wrong);
}

// ---- p10 ----
void TestHands() {
    bool good = true;
    float across[2] = {}, down[2] = {};
    for (int s = 0; s < 2; ++s) {
        float m[12];
        jethands::TestGrip(s, m);
        const float side = s == 0 ? -1.0f : 1.0f;
        good = good && OffRigid(m) < 1e-5f && Det(m) > 0.0f && m[11] < -0.3f && m[11] > -0.5f && m[3] * side > 0.0f;
        // The palm's way (+x out of the left hand's palm, -x out of the right's): in, and down.
        good = good && -side * m[0] * -side > 0.0f && -side * m[4] < 0.0f;
        // The handle's top (-z) leans up and ahead.
        good = good && -m[6] > 0.3f && -m[10] < -0.5f;
        across[s] = std::atan2(m[3], -m[11]) / kDeg;
        down[s] = std::atan2(m[7], -m[11]) / kDeg;
        good = good && std::fabs(across[s]) < 45.0f && std::fabs(down[s]) < 45.0f;
    }
    Report("p10", "the test's hands (\"jethands 2\"): ahead, each on its side, in the picture, palms in and down", good, "%.0f and %.0f degrees across, %.0f down", across[0],
           across[1], down[0]);
}

// ---- p10b ----
// Her body in the game's own shots, an eye right at it (pilotbody.h). The trunk upright, the eyes where hers are over it: nothing of her cut open, looking ahead, down and to the sides; 14 cm
// lower and 10 to the side, a look at the stick: cut, so she's left out, and comes back only well clear of her; her hands and arms as the game has them all the while.
void OutOfHerBody() {
    using namespace pilotbody;
    const pilotarms::Draw& depth = pilotarms::kDraws[kBodyDepth];
    float palette[kPaletteFloats], turn[12];
    Posed(0.12f, 2.1f, -0.3f, 1.4f, -0.7f, 2.2f, turn);  // (the seat somewhere in the draws' space, the jet banked)
    for (int k = 0; k < depth.boneCount; ++k)
        std::memcpy(palette + 12 * k, turn, sizeof(turn));
    // An eye at that place of the bind pose, turned down and aside; her mesh looks along +z, so its right is -x.
    const auto at = [&](float x, float y, float z, float down, float aside) {
        const float cd = std::cos(down * kDeg), sd = std::sin(down * kDeg), ca = std::cos(aside * kDeg), sa = std::sin(aside * kDeg);
        const float ahead[3] = {-sa * cd, -sd, ca * cd}, right[3] = {-ca, 0.0f, -sa};
        const float up[3] = {-sa * sd, cd, ca * sd};
        const float m[9] = {right[0], right[1], right[2], up[0], up[1], up[2], -ahead[0], -ahead[1], -ahead[2]};
        float rows[9], place[3] = {x, y, z}, e[3];
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                rows[3 * r + i] = turn[4 * i] * m[3 * r] + turn[4 * i + 1] * m[3 * r + 1] + turn[4 * i + 2] * m[3 * r + 2];
        seathands::At(turn, place, e);
        const double eye[3] = {e[0], e[1], e[2]};
        return Nearest(palette, depth.bones, depth.boneCount, eye, rows, 1.30f, 1.30f);
    };
    float rest = kFar, restDown = 0.0f, restAside = 0.0f;
    for (float down : {0.0f, 20.0f, 40.0f, 60.0f})
        for (float aside : {-60.0f, 0.0f, 60.0f})
            if (const float n = at(0.0f, 1.70f, 0.09f, down, aside); n < rest)
                rest = n, restDown = down, restAside = aside;
    float bent = 0.0f;
    for (float aside : {-20.0f, 0.0f})
        bent = std::max(bent, at(-0.10f, 1.56f, 0.09f, 50.0f, aside));
    const float inside = at(0.02f, 1.35f, 0.0f, 10.0f, 0.0f), far_ = at(0.0f, 1.62f, 0.60f, 0.0f, 0.0f);
    State s;
    const bool first = s.Step(kFar, 10.0), cut = s.Step(bent, 10.1), still = s.Step(0.10f, 10.3), soon = s.Step(kFar, 10.5), back = s.Step(kFar, 10.8);
    Report("p10b", "her body in the game's own shots: left out with an eye at it, till it is well clear again; whole from where her own eyes are", rest > kCut && bent < kCut && inside == 0.0f && far_ == kFar && !first && cut && still && soon && !back,
           "from her eyes' place the nearest of her ahead %.0f cm (looking %.0f down, %.0f aside); from 10 cm aside and 14 down %.1f cm; inside her %.1f", rest * 100.0f, restDown, restAside, bent * 100.0f, inside * 100.0f);

    // Folded: the body's vertices on the line between the shoulders' ends, the collar's on theirs, hands and arms untouched, in every one of her draws alike.
    Ends e;
    const bool ends = EndsOf(palette, depth.bones, depth.boneCount, e);
    int wrong = 0, kept = 0, gone = 0;
    for (const pilotarms::Draw& d : pilotarms::kDraws) {
        float before[kPaletteFloats], after[kPaletteFloats];
        for (int k = 0; k < d.boneCount; ++k)
            std::memcpy(before + 12 * k, turn, sizeof(turn));
        std::memcpy(after, before, sizeof(after));
        gone += Fold(e, d.bones, d.boneCount, after);
        for (int k = 0; k < d.boneCount; ++k) {
            const seathands::Part part = seathands::PartOf(d.bones[k]);
            if (part.kind != seathands::Kind::kBody && d.bones[k] != 44 && d.bones[k] != 117) {
                wrong += std::memcmp(after + 12 * k, before + 12 * k, 12 * sizeof(float)) != 0;
                ++kept;
                continue;
            }
            const float p[3] = {0.15f, 1.36f, -0.02f}, q[3] = {-0.15f, 1.10f, 0.1f}, mid[3] = {0.0f, 0.9f, 0.05f};
            float l[3], r[3], m[3];
            seathands::At(after + 12 * k, p, l), seathands::At(after + 12 * k, q, r), seathands::At(after + 12 * k, mid, m);
            if (part.kind == seathands::Kind::kBody)
                wrong += Apart(l, e.at[0]) > 1e-4f || Apart(r, e.at[1]) > 1e-4f || std::fabs(Apart(m, e.at[0]) + Apart(m, e.at[1]) - Apart(e.at[0], e.at[1])) > 1e-4f;
            else
                wrong += Apart(l, e.at[d.bones[k] == 44 ? 0 : 1]) > 1e-4f || Apart(r, l) > 1e-6f;
        }
    }
    Report("p10b", "... folded between her shoulders, her arms and hands as the game has them", ends && !wrong && std::fabs(Apart(e.at[0], e.at[1]) - 0.35f) < 1e-3f, "%d bones of the body and the collar folded, %d of arms and hands kept, %d wrong", gone,
           kept, wrong);
}

// ---- p11 ----
std::string BodyOf(const std::string& code, const std::string& head) {
    const size_t at = code.find(head), end = at == std::string::npos ? at : code.find("\n}\n", at);
    return end == std::string::npos ? std::string() : code.substr(at, end - at);
}
void Wiring(const std::string& skin) {
    std::string hands;
    if (skin.empty() || !SlurpSource("src\\hands.cpp", hands)) {
        Report("p11", "src\\skin.cpp and hands.cpp", false, "not found beside the build folder nor in the working folder");
        return;
    }
    constexpr size_t npos = std::string::npos;
    const std::string draws = BodyOf(skin, "void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {"),
                      upload = BodyOf(skin, "void HandleUpload(const PendingMap& p) {"), read = BodyOf(skin, "void ReadWeaponSelection() {"),
                      pilot = BodyOf(skin, "bool DrawPilotArms("), update = BodyOf(hands, "void Update(const XrPosef& head) {"),
                      jet = BodyOf(hands, "void JetHands(const XrPosef& head) {");
    std::string camera;
    SlurpSource("src\\camera.cpp", camera);
    std::string jetHands;
    SlurpSource("src\\jethands.cpp", jetHands);
    const size_t own = jetHands.find("!seathands::Palette(g_hands, toDraw, d.bones, d.boneCount, palette)"), ownFold = own == std::string::npos ? own : jetHands.find("pilotbody::Fold(ends, d.bones, d.boneCount, palette);", own);
    Report("p11", "her own hands' picture: the body and the collars folded onto the shoulders' line as in the scripted shots (24 points of the sleeves hang partly on her chest)", ownFold != std::string::npos, "%s",
           ownFold != std::string::npos ? "folded after the hands' palette" : "NOT FOLDED");
    const std::string build = BodyOf(camera, "void NoteBuildPose(const float* turned, const camera::ViewTurn& turn, const float* made) {"),
                      named = BodyOf(camera, "void NoteDrawnView(const float* rows, const double* eye, uint32_t uploads) {");
    const size_t first = named.find("e.serial == s && OfBuild(e, rows))"), again = first == npos ? npos : named.find("e.serial == s && OfBuild(e, rows))", first + 1);
    const bool builds = build.find("e.game[3 * r + i] = made[4 * r + i];") != npos && build.find("e.jet = g_frameJetOn || turn.seat;") != npos &&
                        build.find("e.scripted = viewturn::Classify(made, true) == viewturn::kScripted;") != npos && again != npos &&
                        camera.find("return viewturn::RowsAlike(rows, e.rows) || (e.jet && viewturn::RowsAlike(rows, e.game));") != npos;
    const size_t route = draws.find("if (const int pilot = pilotarms::DrawOf(count, start, base); pilot >= 0 && JetHandsSeat() && DrawPilotArms(which, ctx, count, start, base, pilot))"),
                 dump = draws.find("            CaptureMesh(ctx, key);"), next = draws.find("SeatFoldDraw(which, ctx, count, start, base, key)"),
                 gloves = draws.find("if (key == kArmDraws[0].key &&");
    const bool drawn = route != npos && dump != npos && next != npos && gloves != npos && dump < route && route < gloves && gloves < next &&
                       skin.find("bool JetHandsSeat() { return mountseat::Jet() == jetseat::Kind::kBack && jethands::On(); }") != npos;
    const bool whole = upload.find("|| JetHandsSeat() ||") != npos && pilot.find("u.bytes.size() == kGloveUploadSize") != npos &&
                       pilot.find("BoundSlot(ctx, t_viewConstants.resource) >= 0") != npos && pilot.find("DrawWithPalette(") != npos;
    const size_t text = read.find("jethands::ReadWords(text);"), loop = read.find("for (char* line = text; line && *line;) {"), gone = read.find("jethands::ReadWords(nullptr);");
    const bool words = text != npos && loop != npos && text < loop && gone != npos && gone < text;
    const size_t branch = update.find("mountseat::Jet() != jetseat::Kind::kNone"), call = update.find("JetHands(head);"),
                 left = update.find("jethands::Say(false, nullptr, 0.0f, 0.0f);"), gun = update.find("    if (mountseat::Quiet(mountgun::kFreeHands)) {");
    const bool seat = branch != npos && call != npos && left != npos && gun != npos && branch < call && call < left && left < gun &&
                      jet.find("mountseat::Jet() == jetseat::Kind::kBack") != npos && jet.find("jethands::SetHands(on ? &h : nullptr, jetwholerun::Step(on ? &h : nullptr, turn, at));") != npos;
    Report("p11", "the wiring: her draws by their key only in the back seat, before the guns' routes; the blocks kept whole there; the words read at every read and without a file; the hands made in the seat's branch; the jet's builds named by the game camera's rows",
           drawn && whole && words && seat && builds, "the draws %s; the blocks %s; the words %s; the hands %s; the builds %s", Wired(drawn), Wired(whole), Wired(words),
           Wired(seat), Wired(builds));
}

// ---- src/jethands.cpp's own Place, on pictures as the game draws them ----
// What it asks of the mod: which view build the picture being drawn is, whether that one's camera was the game's scripted one, and the hands' correction for the
// head it was turned by. As camera.cpp has them, in short (NoteBuildPose, NoteDrawnView, TakeDrawnPose, NextDrawnPose, DrawnScripted, HandsOffDrawn, "nameby 2").
struct Build {
    uint32_t serial = 0;  // (its head pose's number too: a new pose each build)
    float rows[9] = {}, game[9] = {}, head[4] = {0, 0, 0, 1}, place[3] = {};
    bool scripted = false;
};
struct Mod {
    Build ring[8];
    uint32_t newest = 0, drawn = 0, last = 0, hands = 0, handsPose = 0, world = 0;
    int offset = 0, pictures = 0, run = 0;
    bool cutscene = false, stay = false;
    const Build* Of(uint32_t s) const { return s && ring[s % 8].serial == s ? &ring[s % 8] : nullptr; }
    void Upload(const float* rows, bool main) {
        const uint32_t oldest = newest >= 8 ? newest - 7 : 1;
        auto fits = [&](uint32_t s) {
            const Build* b = Of(s);
            return b && (viewturn::RowsAlike(rows, b->rows) || viewturn::RowsAlike(rows, b->game));
        };
        for (uint32_t s = std::max(oldest, last + 1); s <= newest && !drawn; ++s)
            if (fits(s))
                drawn = s;
        for (uint32_t s = newest; s >= oldest && !drawn; --s)
            if (fits(s))
                drawn = s;
        for (uint32_t s = newest; main && s >= oldest && !world; --s)
            if (const Build* b = Of(s); b && viewturn::RowsAlike(rows, b->rows))
                world = s;
    }
    void Present() {
        const uint32_t s = world ? world : drawn;
        offset = drawn && s ? static_cast<int>(s) - static_cast<int>(drawn) : 0;
        if (s)
            last = s;
        drawn = world = hands = 0;
        pictures = 0;
        cutscene = run >= 3;
        handsPose = last && newest > last ? (newest - last > 3 ? newest : last + 1) : 0;
    }
};
Mod g_mod;

// A head in the room (or its inverse) as a 3x4, from its quaternion and place.
void HeadOf(const Build& b, bool inverse, float* m) {
    const float n[4] = {-b.head[0], -b.head[1], -b.head[2], b.head[3]}, back[3] = {-b.place[0], -b.place[1], -b.place[2]};
    const float* q = inverse ? n : b.head;
    for (int j = 0; j < 3; ++j) {
        const float axis[3] = {j == 0 ? 1.0f : 0.0f, j == 1 ? 1.0f : 0.0f, j == 2 ? 1.0f : 0.0f};
        float v[3];
        viewturn::QuatRotate(q, axis, v);
        for (int i = 0; i < 3; ++i)
            m[i * 4 + j] = v[i];
    }
    float at[3] = {b.place[0], b.place[1], b.place[2]};
    if (inverse)
        viewturn::QuatRotate(n, back, at);
    for (int i = 0; i < 3; ++i)
        m[i * 4 + 3] = at[i];
}
// The hands somewhere else, all of them moved alike.
Hands Moved(const Hands& h, const float* m) {
    Hands o = h;
    for (int s = 0; s < 2; ++s) {
        seathands::Compose(m, h.glove[s], o.glove[s]);
        for (int p = 0; p < seathands::kForearmParts; ++p)
            seathands::Compose(m, h.forearm[s][p], o.forearm[s][p]);
        seathands::At(m, h.fold[s], o.fold[s]);
    }
    seathands::At(m, h.chest, o.chest);
    return o;
}
// The view builder makes the next build: the head turning at 120 degrees a second and moving, the seat's gimbal at 36, both nodding.
void MakeNext(bool scripted) {
    Build b;
    b.serial = ++g_mod.newest;
    const float t = b.serial / 72.0f, yaw = (35.0f + 60.0f * std::sin(2.0f * t)) * kDeg, pitch = -12.0f * std::sin(3.1f * t) * kDeg;
    const float qy[4] = {0, std::sin(yaw / 2), 0, std::cos(yaw / 2)}, qx[4] = {std::sin(pitch / 2), 0, 0, std::cos(pitch / 2)};
    viewturn::QuatMul(qy, qx, b.head);
    b.place[0] = 0.05f * std::sin(1.7f * t), b.place[1] = 1.2f + 0.02f * std::cos(2.3f * t), b.place[2] = 0.04f * std::sin(0.9f * t);
    float m[12];
    HeadOf(b, false, m);
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 3; ++i)
            b.rows[3 * r + i] = m[i * 4 + r];
    RowsOf(36.0f * t, 8.0f * std::sin(t), 20.0f * std::sin(0.7f * t), b.game);
    b.scripted = scripted;
    g_mod.ring[b.serial % 8] = b;
    g_mod.run = scripted ? g_mod.run + 1 : 0;
}
// One picture drawn from build d as the game draws it (bf3vr_1218_1006_jet_study.log's "Picture order", f4N20...f8N2...): for each eye her depth view and its two
// draws, the main views, her colour view and its three, the eye's picture out. seen: where each eye is shown each hand's bone, by the draw.
struct Shown {
    int hands = 0, game = 0, other = 0;
    std::map<int, std::array<float, 3>> at[2][pilotarms::kDrawCount];
    bool knownFirst = false, knownLater = false;  // the hands' correction there before her first draw; there only after it
};
Shown DrawPicture(uint32_t d, uint32_t frame, const float* herRows) {
    Shown out;
    const Build& b = *g_mod.Of(d);
    float f[kPerViewFloats], palette[kPaletteFloats], none[12];
    for (int eye = 0; eye < 2; ++eye) {
        g_mod.pictures = eye;
        for (const bool depth : {true, false}) {
            const double from[3] = {2.9429 + 0.31 * d, 2.161, 0.01 * d};  // (from the draws' origin, which the jet leaves behind)
            MakePerView(f, herRows, from, 0.7552f, 0.7552f);
            g_mod.Upload(herRows, false);
            for (const int section : depth ? std::vector<int>{3, 4} : std::vector<int>{0, 1, 2}) {
                std::fill(std::begin(palette), std::end(palette), 0.0f);
                const bool known = camera::HandsOffDrawn(none), first = eye == 0 && section == 3;
                out.knownFirst = out.knownFirst || (first && known), out.knownLater = out.knownLater || (!first && known);
                const jethands::Way way = jethands::Place(section, frame, f, palette);
                ++(way == jethands::Way::kHands ? out.hands : way == jethands::Way::kGame ? out.game : out.other);
                if (way != jethands::Way::kHands)
                    continue;
                const float* vp = f + viewturn::kViewProjectionAt;
                for (int k = 0; k < kDraws[section].boneCount; ++k) {
                    const int bone = kDraws[section].bones[k];
                    const Part p = seathands::PartOf(bone);
                    if (p.kind != Kind::kHand)
                        continue;
                    float a[3];
                    seathands::At(palette + k * 12, seathands::kPalm[p.side], a);
                    out.at[eye][section][bone] = {(vp[0] * a[0] + vp[1] * a[1] + vp[2] * a[2] + vp[3]) / 0.7552f, (vp[4] * a[0] + vp[5] * a[1] + vp[6] * a[2] + vp[7]) / 0.7552f,
                                                  -(vp[12] * a[0] + vp[13] * a[1] + vp[14] * a[2] + vp[15])};
                }
            }
            if (depth)
                g_mod.Upload(b.rows, true);
        }
    }
    return out;
}
void Turning() {
    const Hands inHead = Make(kPoses[1], true, true, true);
    const float toRoom[12] = {1, 0, 0, 0.0f, 0, 1, 0, 1.2f, 0, 0, 1, 0.0f};
    const Hands room = Moved(inHead, toRoom);
    // How many builds on from the last picture's each is drawn from: one; two, a picture missed or the views built twice; none, the same build drawn again.
    const uint32_t steps[] = {1, 1, 2, 1, 1, 0, 1, 2, 2, 1, 0, 1, 1, 1, 3, 1, 0, 0, 1, 2};
    uint32_t frame = 100;
    for (const bool hers : {true, false}) {
        g_mod = Mod{};
        MakeNext(false);
        g_mod.Present();
        float worst = 0.0f, torn = 0.0f, step = 0.0f;
        int pictures = 0, draws = 0, other = 0, corrected = 0, later = 0, off = 0;
        for (int n = 0; n < 200; ++n) {
            const uint32_t d = std::max(1u, g_mod.last + (g_mod.last ? steps[n % 20] : 1));
            if (!g_mod.handsPose) {  // (the first picture: measured from the pose its own build has)
                while (g_mod.newest < d)
                    MakeNext(false);
            }
            // The hands as hands.cpp makes them at the Present before: at the controllers, held still in the room, measured from the head the next picture's build is taken to have.
            float away[12];
            const Build measured = *g_mod.Of(g_mod.handsPose ? g_mod.handsPose : d);
            HeadOf(measured, true, away);
            const Hands h = Moved(room, away);
            jethands::SetHands(&h);
            while (g_mod.newest < d + (n % 3 == 0 ? 1 : 0))
                MakeNext(false);
            const Build b = *g_mod.Of(d);
            float herRows[9], other1[9];
            RowsOf(36.0f * d / 72.0f + 1.0f, -40.0f, 5.0f, other1);  // (a view of hers no build's camera has)
            std::memcpy(herRows, hers ? b.game : other1, sizeof(herRows));
            const Shown s = DrawPicture(d, ++frame, herRows);
            ++pictures;
            draws += s.hands, other += s.game + s.other;
            corrected += s.knownFirst, later += !s.knownFirst && s.knownLater;
            // Where they should be: seen from the head the picture is drawn from.
            HeadOf(b, true, away);
            const Hands want = Moved(room, away);
            const seathands::Folds folds = seathands::FoldsOf(want);
            float most = 0.0f;
            for (int eye = 0; eye < 2; ++eye)
                for (int section = 0; section < pilotarms::kDrawCount; ++section)
                    for (const auto& [bone, at] : s.at[eye][section]) {
                        const Part p = seathands::PartOf(bone);
                        float m[12], w[3];
                        seathands::Place(want, folds, p, m);
                        seathands::At(m, seathands::kPalm[p.side], w);
                        w[0] -= eye == 0 ? -0.0315f : 0.0315f;
                        most = std::fmax(most, Apart(w, at.data()));
                        for (int e = 0; e < 2; ++e)  // (one bone by any two of the ten draws: in one place, but the eyes apart)
                            for (int o = 0; o < pilotarms::kDrawCount; ++o)
                                if (const auto it = s.at[e][o].find(bone); it != s.at[e][o].end()) {
                                    const float there[3] = {it->second[0] + (e == 0 ? -0.0315f : 0.0315f) - (eye == 0 ? -0.0315f : 0.0315f), it->second[1], it->second[2]};
                                    torn = std::fmax(torn, Apart(there, at.data()));
                                }
                    }
            worst = std::fmax(worst, most);
            off += most > 1e-3f;
            step = std::fmax(step, most);
            g_mod.Present();
            if (g_mod.newest == g_mod.last) {  // (the next one's build is there by the Present, as in the game)
                MakeNext(false);
                g_mod.handsPose = g_mod.last + 1;
            }
        }
        if (hers)
            Report("p13", "the head turning at 120 degrees a second, nearly half the pictures from another build than their hands: all ten draws of each picture at the controllers, seen from the head it is drawn from",
                   draws == pictures * 10 && other == 0 && corrected > 50 && later == 0 && worst < 1e-3f && torn < 5e-4f,
                   "%d pictures, %d draws on the hands, %d not; %d pictures put right for another head, known before her first draw in every one (%d not); %.2f mm the most off, %.2f mm between any two draws of a picture",
                   pictures, draws, other, corrected, later, worst * 1000, torn * 1000);
        else
            Report("p13", "her view not known for any build's: the head it is drawn from known only after her depth draws, and still all ten draws of a picture alike, never torn",
                   draws == pictures * 10 && other == 0 && corrected == 0 && later > 50 && torn < 5e-4f && off <= later,
                   "%d pictures, %d of them with a correction that came after her first draw; %.2f mm between any two draws of a picture; %d pictures late, by %.0f mm at the most (a head's step or three)",
                   pictures, later, torn * 1000, off, step * 1000);
    }
}
void Shots() {
    const Hands h = Make(kPoses[0], true, true, true);
    uint32_t frame = 10000;
    int wrong = 0, mixed = 0, pictures = 0, shotPictures = 0, early = 0;
    std::string why;
    for (const int length : {1, 2, 3, 4, 12})
        for (const bool ahead : {false, true}) {  // the next picture's build made before this one is drawn, or while it is
            g_mod = Mod{};
            auto scripted = [&](uint32_t s) { return s >= 20 && s < 20 + static_cast<uint32_t>(length); };
            MakeNext(false);
            for (uint32_t d = 1; d < 60; ++d) {
                while (g_mod.newest < d + (ahead ? 1 : 0))
                    MakeNext(scripted(g_mod.newest + 1));
                jethands::SetHands(&h);
                const Build b = *g_mod.Of(d);
                early += !b.scripted && g_mod.Of(g_mod.newest)->scripted;
                const Shown s = DrawPicture(d, ++frame, b.game);
                ++pictures;
                shotPictures += b.scripted;
                mixed += s.hands != 0 && s.game != 0;
                if ((b.scripted ? s.game : s.hands) != 10) {
                    ++wrong;
                    if (why.size() < 200)
                        why += " shot of " + std::to_string(length) + (ahead ? " built ahead" : "") + ", picture " + std::to_string(static_cast<int>(d) - 20) + " from its start: " +
                               std::to_string(s.hands) + " on the hands;";
                }
                while (g_mod.newest < d + 1)
                    MakeNext(scripted(g_mod.newest + 1));
                g_mod.Present();
            }
        }
    Report("p14", "scripted shots of 1, 2, 3, 4 and 12 pictures: the game's arms in every picture of the shot, the player's hands in every other, the last before the cut and the first after it too",
           wrong == 0 && mixed == 0 && early > 0 && shotPictures == 44, "%d pictures, %d of shots, %d of the player's own with the shot's camera built already; %d wrong, %d of two kinds%s", pictures,
           shotPictures, early, wrong, mixed, why.c_str());

    // The takeoff's shot: his hands stay till her own thumbs up in it is over (takeoffrun::HandsStay), from there on the game's arms.
    int odd = 0, own = 0, hers = 0;
    g_mod = Mod{};
    MakeNext(false);
    for (uint32_t d = 1; d < 60; ++d) {
        while (g_mod.newest < d + 1)
            MakeNext(g_mod.newest + 1 >= 20);
        g_mod.stay = d >= 19 && d < 40;
        jethands::SetHands(&h);
        const Build b = *g_mod.Of(d);
        const Shown s = DrawPicture(d, ++frame, b.game);
        odd += (d < 40 ? s.hands : s.game) != 10;
        own += b.scripted && s.hands == 10, hers += s.game == 10;
        g_mod.Present();
    }
    g_mod.stay = false;
    Report("p14b", "the takeoff's shot: the player's hands go on in it for as long as she'd give her own thumbs up, then hers", odd == 0 && own == 20 && hers == 20,
           "%d pictures of the shot on the hands, %d hers, %d odd", own, hers, odd);
}

// ---- p16: her whole body where she sits (jetwhole.h), through src/jethands.cpp's own Place ----
// The jet rolls and pitches in the draws' space and its place there jumps every few pictures; the head turns, leans and nods in the seat; the hands are free. Each of her draws is asked for with
// her body handed over and without.
struct Seat {  // one picture
    float jet[12];           // the jet's frame in the draws' space
    float seatFromHead[12], headFromSeat[12];
    float view[2][kPerViewFloats];
};
void Sit(int n, Seat& s) {
    const float t = n / 72.0f;
    Posed(-25.0f * std::sin(3.0f * t), 40.0f * t, 170.0f * std::sin(2.2f * t), 2.9f + 0.31f * (n % 7), -1.4f * ((n / 5) % 3), 0.7f * (n % 4), s.jet);
    float room[12];
    Posed(-30.0f - 45.0f * std::sin(1.9f * t), 85.0f * std::sin(5.0f * t), 12.0f * std::sin(4.0f * t), 0.14f * std::sin(3.1f * t), 1.15f - 0.05f + 0.07f * std::sin(2.7f * t), -0.03f + 0.17f * std::sin(2.3f * t), room);
    const float shift[3] = {-jetwhole::kHerEye[0], jetwhole::kHerEye[1] - 1.15f, -jetwhole::kHerEye[2]};
    jetgrips::IntoMesh(shift, room, s.seatFromHead);
    jetwhole::Inverse(s.seatFromHead, s.headFromSeat);
    float head[12], rows[9];
    seathands::Compose(s.jet, s.seatFromHead, head);
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 3; ++i)
            rows[3 * r + i] = head[4 * i + r];
    for (int eye = 0; eye < 2; ++eye) {
        const float along[3] = {views::EyeOffset(eye), 0, 0};
        float at[3];
        seathands::At(head, along, at);
        const double from[3] = {at[0], at[1], at[2]};
        MakePerView(s.view[eye], rows, from, 0.7552f, 0.7552f);
    }
}
bool UpperOrBody(int bone) {
    const Part p = seathands::PartOf(bone);
    return p.kind == Kind::kBody || p.side < 0 || p.part == 3 || bone == jetwhole::kLeftCollar || bone == jetwhole::kRightCollar;
}
void WholeBody(const std::string& skin) {
    uint32_t frame = 50000;
    float legs = 0.0f, trunk = 0.0f, eyes = 0.0f, torn = 0.0f, elbows = 0.0f, long_ = 0.0f, ends = 0.0f, near_ = 1e9f;
    int entries = 0, changed = 0, notHands = 0, folded = 0, draws = 0;
    for (const int seen : {3, 1, 2, 0})
        for (int n = 0; n < 72; ++n) {
            Seat s;
            Sit(n, s);
            const Hands h = Make(kPoses[n % 3], (seen & 1) != 0, (seen & 2) != 0, true);
            jetwhole::Worn w;
            const jetwhole::Pose pose = jetwhole::Sit(s.seatFromHead);
            jetwhole::Place(pose, s.headFromSeat, w.body);
            jetwhole::Join(h, w);
            near_ = std::min(near_, pose.clear);
            std::map<int, std::array<float, 12>> first;
            for (int pass = 0; pass < 2; ++pass) {  // with her body; as before
                g_mod = Mod{};
                jethands::SetHands(&h, pass == 0 ? &w : nullptr);
                ++frame;
                static float kept[2][pilotarms::kDrawCount][kPaletteFloats];
                for (int eye = 0; eye < 2; ++eye)
                    for (const int section : {3, 4, 0, 1, 2}) {
                        g_mod.pictures = eye;
                        float palette[kPaletteFloats];
                        std::fill(std::begin(palette), std::end(palette), 7.0f);
                        const jethands::Way way = jethands::Place(section, frame, s.view[eye], palette);
                        const pilotarms::Draw& d = kDraws[section];
                        if (pass == 1) {
                            folded += jethands::Whole();
                            if (way != jethands::Way::kHands) {
                                notHands += seen != 0;
                                continue;
                            }
                            for (int k = 0; k < d.boneCount; ++k)
                                if (!UpperOrBody(d.bones[k]) && h.seen[seathands::PartOf(d.bones[k]).side]) {
                                    ++entries;
                                    changed += std::memcmp(palette + 12 * k, kept[eye][section] + 12 * k, 48) != 0;
                                }
                            continue;
                        }
                        ++draws;
                        notHands += way != jethands::Way::kHands || !jethands::Whole();
                        std::memcpy(kept[eye][section], palette, sizeof(palette));
                        for (int k = 0; k < d.boneCount; ++k) {
                            const int bone = d.bones[k], seat = jetwhole::SeatOf(bone);
                            const float* m = palette + 12 * k;
                            // One bone by any two of the ten draws, the two eyes' and the depth's and colour's: the same numbers in one view, the same place in both.
                            if (const auto it = first.find(bone); it == first.end()) {
                                std::copy(m, m + 12, first[bone].begin());
                            } else {
                                const float p[3] = {0.1f, 1.2f, 0.05f};
                                float a[3], b[3];
                                seathands::At(m, p, a), seathands::At(it->second.data(), p, b);
                                (eye == 0 ? torn : eyes) = std::fmax(eye == 0 ? torn : eyes, eye == 0 ? (std::memcmp(m, it->second.data(), 48) ? 1.0f : 0.0f) : Apart(a, b));
                            }
                            if (seat < 0 || bone == jetwhole::kLeftCollar || bone == jetwhole::kRightCollar)
                                continue;
                            // Where the jet has it, whatever the head and the draws' origin do.
                            float want[12], in[12];
                            if (jetwhole::Trunk(bone))
                                seathands::Compose(pose.trunk, jetwhole::kSeated[seat].at, in);
                            else
                                std::memcpy(in, jetwhole::kSeated[seat].at, sizeof(in));
                            seathands::Compose(s.jet, in, want);
                            const float p[3] = {0.1f, bone >= 14 && bone <= 36 ? 0.4f : 1.3f, 0.08f};
                            float a[3], b[3];
                            seathands::At(m, p, a), seathands::At(want, p, b);
                            float& worst = jetwhole::Trunk(bone) ? trunk : legs;
                            worst = std::fmax(worst, Apart(a, b));
                        }
                    }
            }
            for (int side = 0; side < 2; ++side)
                if (w.arm[side].have) {
                    const float sx = side == 0 ? 1.0f : -1.0f, elbow[3] = {armik::kElbow[0] * sx, armik::kElbow[1], armik::kElbow[2]}, joint[3] = {armik::kShoulder[0] * sx, armik::kShoulder[1], armik::kShoulder[2]};
                    float a[3], b[3], e[3], c[3];
                    seathands::At(w.arm[side].upper, elbow, a), seathands::At(h.forearm[side][3], elbow, b), seathands::At(w.arm[side].upper, joint, e), seathands::At(w.arm[side].collar, joint, c);
                    elbows = std::fmax(elbows, Apart(a, b)), long_ = std::fmax(long_, Apart(a, e) - armik::kUpper);
                    float at[3];
                    seathands::At(w.body.bone[jetwhole::SeatOf(side == 0 ? jetwhole::kLeftCollar : jetwhole::kRightCollar)], joint, at);
                    for (int i = 0; i < 3; ++i)
                        at[i] += e[i] - w.body.shoulder[side][i];
                    ends = std::fmax(ends, Apart(c, at));
                }
        }
    Report("p16", "her whole body in the seat, 72 pictures of a turning, nodding, leaning head in a rolling jet whose place in the draws jumps, with both hands seen, one, the other and none: every draw hers, her legs where the jet has them, her trunk where it leans",
           notHands == 0 && folded == 0 && legs < 5e-5f && trunk < 5e-5f && draws == 4 * 72 * 10, "%d draws, %d not so; her legs %.4f mm off at the most, her trunk %.4f mm", draws, notHands, legs * 1000, trunk * 1000);
    Report("p16", "... the gloves' and forearms' bones bit for bit as without her body", changed == 0 && entries > 10000, "%d bones, %d changed", entries, changed);
    Report("p16", "... the depth's bones the colour's to the bit in each eye's view, and the same body for both eyes", torn == 0.0f && eyes < 5e-5f, "%s in a view; %.4f mm between the eyes'",
           torn == 0.0f ? "the same" : "NOT THE SAME", eyes * 1000);
    Report("p16", "... each upper arm from the elbow it had, never longer than an arm, its collar's end on it", elbows < 1e-4f && long_ < 1e-4f && ends < 1e-4f, "elbows %.3f mm off, %.3f mm longer, collars %.3f mm",
           elbows * 1000, long_ * 1000, ends * 1000);
    Report("p16", "... no nearer to an eye than the near cut at any of those heads", near_ > 0.075f, "%.1f cm the nearest", near_ * 100);

    // The takeoff's shot with the player's hands still in it: her body where it is in his own pictures, though nobody knows there where the room stands in the jet: by her hips as the game sent them.
    Seat s;
    Sit(3, s);
    const Hands h = Make(kPoses[0], true, true, true);
    const jetwhole::Pose sits = jetwhole::Sit(s.seatFromHead);
    int wrong = 0, left = 0;
    float apart = 0.0f, joints = 0.0f;
    for (const bool on : {true, false}) {
        g_mod = Mod{};
        g_mod.cutscene = g_mod.stay = true;
        jetwholerun::g_on = on;
        jethands::SetHands(&h);
        ++frame;
        for (int eye = 0; eye < 2; ++eye)
            for (const int section : {3, 4, 0, 1, 2}) {
                g_mod.pictures = eye;
                const pilotarms::Draw& d = kDraws[section];
                float palette[kPaletteFloats] = {}, game[kPaletteFloats] = {};
                for (int k = 0; k < d.boneCount; ++k)
                    if (const int seat = jetwhole::SeatOf(d.bones[k]); seat >= 0)
                        seathands::Compose(s.jet, jetwhole::kSeated[seat].at, game + 12 * k);
                std::memcpy(palette, game, sizeof(palette));
                const jethands::Way way = jethands::Place(section, frame, s.view[eye], palette);
                wrong += way != jethands::Way::kHands || jethands::Whole() != on;
                left += !on;
                for (int k = 0; on && k < d.boneCount; ++k)
                    if (const int seat = jetwhole::SeatOf(d.bones[k]); seat >= 0 && d.bones[k] != jetwhole::kLeftCollar && d.bones[k] != jetwhole::kRightCollar) {
                        const float p[3] = {0.1f, 1.0f, 0.05f};
                        float in[12], want[12], a[3], b[3];
                        if (jetwhole::Trunk(d.bones[k]))
                            seathands::Compose(sits.trunk, jetwhole::kSeated[seat].at, in);
                        else
                            std::memcpy(in, jetwhole::kSeated[seat].at, sizeof(in));
                        seathands::Compose(s.jet, in, want);
                        seathands::At(palette + 12 * k, p, a), seathands::At(want, p, b);
                        apart = std::fmax(apart, Apart(a, b));
                    }
            }
    }
    // The game's own shots with her own arms: the game's hands, forearms and legs to the bit, her trunk so too, the near cut the game's; with "jetwhole 0" as before.
    int odd2 = 0, moved2 = 0, cut2 = 0;
    float trunk2 = 0.0f, eyes2 = 0.0f;
    for (const bool on : {true, false})
        for (int n = 0; n < 72; n += 5) {
            Seat q;
            Sit(n, q);
            const jetwhole::Pose pose = jetwhole::Sit(q.seatFromHead);
            const Hands hers = Make(kPoses[0], true, true, true);
            g_mod = Mod{};
            g_mod.cutscene = true;
            jetwholerun::g_on = on;
            jethands::SetHands(&h);
            ++frame;
            float firstEye[kPaletteFloats] = {};
            for (int eye = 0; eye < 2; ++eye)
                for (const int section : {3, 4, 0, 1, 2}) {
                    g_mod.pictures = eye;
                    const pilotarms::Draw& d = kDraws[section];
                    float palette[kPaletteFloats] = {}, game[kPaletteFloats] = {}, head[12];
                    seathands::Compose(q.jet, q.seatFromHead, head);
                    seathands::Palette(hers, head, d.bones, d.boneCount, game);
                    for (int k = 0; k < d.boneCount; ++k)
                        if (const int seat = jetwhole::SeatOf(d.bones[k]); seat >= 0)
                            seathands::Compose(q.jet, jetwhole::kSeated[seat].at, game + 12 * k);
                    std::memcpy(palette, game, sizeof(palette));
                    const jethands::Way way = jethands::Place(section, frame, q.view[eye], palette);
                    odd2 += on ? way != jethands::Way::kHands || !jethands::Whole() || !jethands::ShotsOwnArms() : jethands::Whole() || jethands::ShotsOwnArms();
                    cut2 += on && jethands::ShotsOwnArms();
                    if (section == pilotbody::kBodyDepth && on) {
                        if (eye == 0)
                            std::memcpy(firstEye, palette, sizeof(firstEye));
                        for (int k = 0; eye == 1 && k < 12 * d.boneCount; ++k)
                            eyes2 = std::fmax(eyes2, std::fabs(palette[k] - firstEye[k]));
                    }
                    for (int k = 0; on && k < d.boneCount; ++k) {
                        if (!UpperOrBody(d.bones[k]) || (jetwhole::SeatOf(d.bones[k]) >= 0 && !jetwhole::Trunk(d.bones[k]))) {
                            moved2 += std::memcmp(palette + 12 * k, game + 12 * k, 48) != 0;
                        } else if (const int seat = jetwhole::SeatOf(d.bones[k]); seat >= 0 && d.bones[k] != jetwhole::kLeftCollar && d.bones[k] != jetwhole::kRightCollar) {
                            const float p[3] = {0.1f, 1.3f, 0.08f};
                            float in[12], want[12], a[3], b[3];
                            seathands::Compose(pose.trunk, jetwhole::kSeated[seat].at, in);
                            seathands::Compose(q.jet, in, want);
                            seathands::At(palette + 12 * k, p, a), seathands::At(want, p, b);
                            trunk2 = std::fmax(trunk2, Apart(a, b));
                        }
                    }
                }
        }
    Report("p19", "a shot of the game's with her own arms: her hands, forearms and legs as sent to the bit, her trunk where it is in his own pictures, in every draw and alike in both eyes, cut by the game's near cut; with \"jetwhole 0\" as before",
           odd2 == 0 && moved2 == 0 && cut2 == 150 && trunk2 < 2e-4f && eyes2 == 0.0f, "%d draws not so, %d of the game's bones touched; her trunk %.3f mm off, %.4f between the eyes'", odd2, moved2, trunk2 * 1000, eyes2);
    jetwholerun::g_on = jetwhole::kDefault;
    g_mod = Mod{};
    for (int side = 0; side < 2; ++side) {
        const float joint[3] = {side == 0 ? armik::kShoulder[0] : -armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
        float a[3];
        seathands::At(jetwhole::kSeated[jetwhole::SeatOf(side == 0 ? jetwhole::kLeftCollar : jetwhole::kRightCollar)].at, joint, a);
        joints = std::fmax(joints, Apart(a, jetwhole::kHerShoulder[side]));
    }
    Report("p17", "the takeoff's shot while the player's hands stay in it: her body where it is in his own pictures, in every draw of the picture; with \"jetwhole 0\" her arms alone", wrong == 0 && left == 10 && apart < 2e-4f && joints < 0.03f,
           "%d draws wrong; her body %.4f mm off; her shoulders by her collars %.1f mm from the clip's own joints", wrong, apart * 1000, joints * 1000);

    char lines[] = "jethands 1\r\njetwhole 0\r\nthing 3\r\n", twice[] = "jetwhole 0\njetwhole 1\njetwholes 0\n";
    const bool zero = jetwhole::TakeLine(lines), one = jetwhole::TakeLine(twice);
    const std::string pilot = BodyOf(skin, "bool DrawPilotArms(");
    Report("p18", "weapon.txt \"jetwhole\": on without its line, its own line taken out, read at every read and with no file; her open rings closed after each draw that has them",
           !zero && one && jetwhole::TakeLine(nullptr) && std::strstr(lines, "jetwhole") == nullptr && std::strstr(lines, "jethands 1") && std::strstr(lines, "thing 3") && std::strstr(twice, "jetwholes 0") &&
               skin.find("jetwholerun::ReadWords(nullptr);") != std::string::npos && skin.find("jetwholerun::ReadWords(text);") != std::string::npos &&
               pilot.find("if (drawn && jethands::Whole())") != std::string::npos && pilot.find("jetwhole::LidBound lid(ctx, section, g_frameSerial") != std::string::npos,
           "%d with \"0\", %d with the last \"1\"", zero, one);
}
void Lines() {
    g_log.clear();
    const Hands h = Make(kPoses[0], true, true, true);
    jethands::Say(true, &h, 0, 0);
    jethands::Say(false, nullptr, 0, 0, "the mod's hands are off: the game's arms there");
    jethands::Say(false, nullptr, 0, 0, "the mod's hands are off: the game's arms there");
    jethands::Say(true, &h, 0, 0);
    jethands::Say(false, nullptr, 0, 0);
    jethands::Say(false, nullptr, 0, 0);
    const bool right = g_log.size() == 4 && g_log[0].rfind("Jet hands: on: ", 0) == 0 && g_log[1] == "Jet hands: off (the mod's hands are off: the game's arms there)" &&
                       g_log[2].rfind("Jet hands: on: ", 0) == 0 && g_log[3] == "Jet hands: off (the back seat left)";
    Report("p15", "the seat's lines: on, off and why, once each", right, "%zu lines: %s | %s", g_log.size(), g_log.size() > 1 ? g_log[1].c_str() : "none",
           g_log.size() > 3 ? g_log[3].c_str() : "none");
}

// ---- p12: the game's files ----
struct Section {
    uint32_t count = 0, start = 0, stride = 0, offset = 0;
    std::vector<int> skeleton;
    std::vector<uint8_t> vb, ib;
};
std::vector<uint8_t> ReadAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
float Half(uint16_t h) {
    const int s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const float v = e == 0 ? std::ldexp(m / 1024.0f, -14) : std::ldexp(1 + m / 1024.0f, e - 15);
    return s ? -v : v;
}
std::string MeshFolder(const char* name) {
    const std::string above = Above();
    for (const std::string& base : {above + "build\\gamemesh\\", std::string("build\\gamemesh\\"), std::string("gamemesh\\")}) {
        std::error_code ec;
        if (std::filesystem::is_directory(base + name, ec))
            return base + name;
    }
    return {};
}
bool ReadSections(const std::string& dir, std::vector<Section>& out) {
    out.clear();
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        const std::string name = entry.path().filename().string();
        if (name.rfind("mesh_", 0) != 0 || name.size() < 9 || name.compare(name.size() - 9, 9, "_dump.txt") != 0)
            continue;
        std::string text;
        if (!SlurpFile(entry.path().string(), text))
            continue;
        Section s;
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line)) {
            std::istringstream in(line);
            std::string word;
            in >> word;
            if (word == "draw") {
                in >> s.count >> s.start;
            } else if (word == "vb") {
                int slot = -1;
                std::string a, b;
                in >> slot >> a >> s.stride >> b >> s.offset;
            } else if (word == "skeleton") {
                int n = 0;
                in >> n;
                for (int b; n-- > 0 && in >> b;)
                    s.skeleton.push_back(b);
            }
        }
        const std::string prefix = entry.path().string().substr(0, entry.path().string().size() - 8);
        s.vb = ReadAll(prefix + "vb0.bin");
        s.ib = ReadAll(prefix + "ib.bin");
        out.push_back(std::move(s));
    }
    return !out.empty();
}
struct Vertex {
    float at[3];
    int bone[4], weight[4];
};
bool VertexOf(const Section& s, uint16_t v, Vertex& out) {
    const size_t o = s.offset + static_cast<size_t>(v) * s.stride;
    if (o + 16 > s.vb.size())
        return false;
    uint16_t h[3];
    std::memcpy(h, &s.vb[o], 6);
    for (int i = 0; i < 3; ++i)
        out.at[i] = Half(h[i]);
    for (int j = 0; j < 4; ++j)
        out.bone[j] = s.vb[o + 8 + j], out.weight[j] = s.vb[o + 12 + j];
    return true;
}
std::vector<uint16_t> Indices(const Section& s) {
    std::vector<uint16_t> out;
    for (uint32_t i = s.start; i < s.start + s.count && (i + 1) * 2 <= s.ib.size(); ++i) {
        uint16_t v;
        std::memcpy(&v, &s.ib[i * 2], 2);
        out.push_back(v);
    }
    return out;
}
// Each palette entry's vertices (weights > 0) and their weighted middle in the bind space.
void Weigh(const Section& s, std::vector<int>& count, std::vector<double>& middle /* 4 a entry: x y z weight */) {
    const size_t n = s.skeleton.size();
    count.assign(n, 0);
    middle.assign(n * 4, 0.0);
    const std::vector<uint16_t> list = Indices(s);
    for (uint16_t v : std::set<uint16_t>(list.begin(), list.end())) {
        Vertex x;
        if (!VertexOf(s, v, x))
            continue;
        for (int j = 0; j < 4; ++j) {
            const int k = x.bone[j], w = x.weight[j];
            if (!w || k >= static_cast<int>(n))
                continue;
            ++count[k];
            for (int c = 0; c < 3; ++c)
                middle[k * 4 + c] += x.at[c] * w / 255.0;
            middle[k * 4 + 3] += w / 255.0;
        }
    }
}
// How much longer than in the bind pose a mesh's edges are drawn, of those ahead of the eyes with nothing folded at either end.
struct Stretch {
    float most = 0.0f;  // metres
    float at[3] = {};
    int over = 0, edges = 0;  // edges more than 1 cm longer, all
};
void PoseSection(const Section& s, const Hands& h, std::vector<std::array<float, 3>>& tris, Stretch& st) {
    float id[12], palette[kPaletteFloats];
    Identity(id);
    std::vector<uint8_t> bones(s.skeleton.begin(), s.skeleton.end());
    if (bones.size() > static_cast<size_t>(dimaarms::kPaletteBones) || !seathands::Palette(h, id, bones.data(), static_cast<int>(bones.size()), palette))
        return;
    struct Put {
        std::array<float, 3> at{}, bind{};
        bool whole = true;
    };
    const std::vector<uint16_t> list = Indices(s);
    std::map<uint16_t, Put> put;
    for (uint16_t v : list) {
        Vertex x;
        if (put.count(v) || !VertexOf(s, v, x))
            continue;
        Put p;
        for (int j = 0; j < 4; ++j) {
            if (!x.weight[j] || x.bone[j] >= static_cast<int>(bones.size()))
                continue;
            const float* m = palette + x.bone[j] * 12;
            p.whole = p.whole && !OnePoint(m);
            float q[3];
            seathands::At(m, x.at, q);
            for (int i = 0; i < 3; ++i)
                p.at[i] += q[i] * x.weight[j] / 255.0f;
        }
        p.bind = {x.at[0], x.at[1], x.at[2]};
        put[v] = p;
    }
    for (size_t t = 0; t + 2 < list.size(); t += 3) {
        if (!put.count(list[t]) || !put.count(list[t + 1]) || !put.count(list[t + 2]))
            continue;
        for (int e = 0; e < 3; ++e) {
            const Put &a = put[list[t + e]], &b = put[list[t + (e + 1) % 3]];
            tris.push_back(a.at);
            if (!a.whole || !b.whole || a.at[2] > 0.0f || b.at[2] > 0.0f)
                continue;
            const float longer = Apart(a.at.data(), b.at.data()) - Apart(a.bind.data(), b.bind.data());
            ++st.edges;
            st.over += longer > 0.01f;
            if (longer > st.most)
                st.most = longer, std::memcpy(st.at, a.at.data(), sizeof(st.at));
        }
    }
}
// Triangles lit from the eye into a .bmp, to look at: from the head (orbit false), or from round their middle.
void Picture(const std::string& path, const std::vector<std::array<float, 3>>& tris, bool orbit, float yaw, float pitch) {
    constexpr int kSize = 900;
    std::vector<float> depth(kSize * kSize, 1e9f);
    std::vector<uint8_t> pixel(kSize * kSize * 3, 40);
    float turnYaw[12], turnPitch[12], turn[12];
    Posed(0, yaw, 0, 0, 0, 0, turnYaw), Posed(pitch, 0, 0, 0, 0, 0, turnPitch);
    seathands::Compose(turnPitch, turnYaw, turn);
    const float middle[3] = {0.0f, -0.2f, -0.35f};
    for (size_t t = 0; t + 2 < tris.size(); t += 3) {
        float p[3][3], s[3][2];
        bool ahead = true;
        for (int e = 0; e < 3; ++e) {
            float q[3] = {tris[t + e][0], tris[t + e][1], tris[t + e][2]};
            if (orbit) {
                for (int i = 0; i < 3; ++i)
                    q[i] -= middle[i];
                seathands::At(turn, q, q);
                q[2] -= 0.9f;
            }
            std::memcpy(p[e], q, sizeof(q));
            ahead = ahead && q[2] < -0.05f;
            s[e][0] = kSize / 2 + q[0] / -q[2] * kSize * 0.6f, s[e][1] = kSize / 2 + q[1] / -q[2] * kSize * 0.6f;
        }
        if (!ahead)
            continue;
        const float a[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, b[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
        const float n[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
        const float length = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
        if (length < 1e-10f || std::fabs(area) < 1e-6f)
            continue;
        const float light = 60 + 180 * std::fabs(0.3f * n[0] + 0.5f * n[1] + 0.8f * n[2]) / length;
        const int x0 = std::max(0, static_cast<int>(std::min({s[0][0], s[1][0], s[2][0]}))), x1 = std::min(kSize - 1, static_cast<int>(std::max({s[0][0], s[1][0], s[2][0]})) + 1);
        const int y0 = std::max(0, static_cast<int>(std::min({s[0][1], s[1][1], s[2][1]}))), y1 = std::min(kSize - 1, static_cast<int>(std::max({s[0][1], s[1][1], s[2][1]})) + 1);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float w0 = ((s[1][0] - x) * (s[2][1] - y) - (s[2][0] - x) * (s[1][1] - y)) / area,
                            w1 = ((s[2][0] - x) * (s[0][1] - y) - (s[0][0] - x) * (s[2][1] - y)) / area, w2 = 1 - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0)
                    continue;
                const float z = -(w0 * p[0][2] + w1 * p[1][2] + w2 * p[2][2]);
                if (z >= depth[y * kSize + x])
                    continue;
                depth[y * kSize + x] = z;
                for (int c = 0; c < 3; ++c)
                    pixel[(y * kSize + x) * 3 + c] = static_cast<uint8_t>(std::min(255.0f, light));
            }
    }
    std::ofstream f(path, std::ios::binary);
    const uint32_t bytes = kSize * kSize * 3;
    uint8_t head[54] = {'B', 'M'};
    auto put = [&](int at, uint32_t v) { std::memcpy(head + at, &v, 4); };
    put(2, 54 + bytes), put(10, 54), put(14, 40), put(18, kSize), put(22, kSize), put(26, 1 | (24 << 16)), put(34, bytes);
    f.write(reinterpret_cast<const char*>(head), 54);
    f.write(reinterpret_cast<const char*>(pixel.data()), bytes);
}
void Files() {
    const std::string hersDir = MeshFolder("arms1p_femalepilot_mesh"), marineDir = MeshFolder("arms1p_bareglove03_mesh");
    std::vector<Section> hers, marines;
    if (hersDir.empty() || !ReadSections(hersDir, hers)) {
        Skip("p12", "her mesh from the game's files",
             "no build\\gamemesh\\arms1p_femalepilot_mesh (gamesounds --mesh characters/arms/arms1p_femalepilot/arms1p_femalepilot_mesh --out build\\gamemesh\\arms1p_femalepilot_mesh)");
        return;
    }
    int wrong = 0;
    std::string why;
    std::vector<const Section*> colour;
    size_t known = 0;
    for (const pilotarms::Draw& d : kDraws) {
        const auto it = std::find_if(hers.begin(), hers.end(), [&](const Section& s) { return s.count == d.count && s.start == d.start; });
        if (it == hers.end()) {
            ++wrong, why += std::string(" no section for ") + d.what;
            continue;
        }
        ++known;
        if (!d.depth)
            colour.push_back(&*it);
        if (it->skeleton.size() != static_cast<size_t>(d.boneCount) || !std::equal(it->skeleton.begin(), it->skeleton.end(), d.bones)) {
            ++wrong, why += std::string(" ") + d.what + ": its palette";
            continue;
        }
        std::vector<int> count;
        std::vector<double> middle;
        Weigh(*it, count, middle);
        for (int k = 0; k < d.boneCount; ++k)
            if ((count[k] == 0) != pilotarms::Empty(d, k))
                ++wrong, why += std::string(" ") + d.what + ": entry " + std::to_string(k) + "'s vertices;";
    }
    Report("p12", "her mesh's sections (the game's files): each key, palette and unused entry as the table has them, no other near one", wrong == 0 && hers.size() == known,
           "%zu sections in %s, %d wrong%s", hers.size(), hersDir.c_str(), wrong, why.c_str());
    const bool haveMarines = !marineDir.empty() && ReadSections(marineDir, marines);
    std::vector<const Section*> gloves, marineColour;
    for (const Section& s : marines) {
        if (s.count == 13755 && s.start == 15051)
            gloves.push_back(&s);
        for (const Key& k : {Key{13755, 15051}, Key{2016, 13035}, Key{8529, 0}})
            if (s.count == k.count && s.start == k.start)
                marineColour.push_back(&s);
    }
    if (!haveMarines) {
        Skip("p12", "the Marines' mesh from the game's files", "no build\\gamemesh\\arms1p_bareglove03_mesh");
    } else {
        // Every finger bone's vertices' middle, hers against the Marines' gloves'.
        auto middles = [](const std::vector<const Section*>& sections, std::map<int, std::array<double, 4>>& out) {
            for (const Section* s : sections) {
                std::vector<int> count;
                std::vector<double> middle;
                Weigh(*s, count, middle);
                for (size_t k = 0; k < s->skeleton.size(); ++k)
                    for (int c = 0; c < 4; ++c)
                        out[s->skeleton[k]][c] += middle[k * 4 + c];
            }
        };
        std::map<int, std::array<double, 4>> a, b;
        middles(colour, a), middles(gloves, b);
        std::vector<std::pair<double, int>> apart;
        for (const auto& [bone, m] : b) {
            const auto it = a.find(bone);
            const bool wrist = bone == 47 || bone == 48 || bone == 49 || bone == 50 || bone == 121 || bone == 122 || bone == 123;
            if (wrist || it == a.end() || it->second[3] <= 0 || m[3] <= 0)
                continue;
            double d = 0;
            for (int c = 0; c < 3; ++c)
                d += std::pow(it->second[c] / it->second[3] - m[c] / m[3], 2);
            apart.push_back({std::sqrt(d), bone});
        }
        std::sort(apart.begin(), apart.end());
        // The fingertips' own bones apart: nothing but the glove's end hangs on them, so they say where the skeleton's fingers are. (A finger's root carries
        // the knuckle's pad on the Marines' glove, its palm's side on hers: its middle lies up to 16 mm off with the joint in one place.)
        double tips = 0.0;
        int tipCount = 0;
        for (const auto& [d, bone] : apart)
            for (const int tip : {74, 70, 55, 60, 65, 147, 143, 128, 133, 138})
                if (bone == tip)
                    tips = std::max(tips, d), ++tipCount;
        std::string list;
        for (size_t i = apart.size() > 6 ? apart.size() - 6 : 0; i < apart.size(); ++i) {
            char one[32];
            std::snprintf(one, sizeof(one), " %d:%.1f", apart[i].second, apart[i].first * 1000.0);
            list += one;
        }
        Report("p12", "her fingers lie where the Marines' gloved ones do in the bind space (each fingertip's vertices' middle within 5 mm, each finger bone's within 18): the mod's finger poses fit hers",
               apart.size() >= 30 && apart.back().first < 0.018 && tipCount == 10 && tips < 0.005,
               "%d fingertips, %.1f mm the most apart; %zu finger bones, %.1f mm the median, the furthest (bone:mm)%s", tipCount, tips * 1000.0, apart.size(),
               apart.empty() ? 0.0 : apart[apart.size() / 2].first * 1000.0, list.c_str());
    }
    // Her mesh on hands and arms: the colour's draws (what is seen), against the Marines' gloves, forearms and sleeves on the same.
    int pose = 0;
    Stretch worst, theirs;
    for (const Pose& p : kPoses) {
        const Hands h = Make(p, true, true, true);
        std::vector<std::array<float, 3>> tris, marineTris;
        for (const Section* s : colour)
            PoseSection(*s, h, tris, worst);
        for (const Section* s : marineColour)
            PoseSection(*s, h, marineTris, theirs);
        if (!g_dump.empty()) {
            const std::string base = g_dump + "\\pose" + std::to_string(pose);
            Picture(base + "_hers_head.bmp", tris, false, 0, 0);
            Picture(base + "_hers_side.bmp", tris, true, 70, 10);
            Picture(base + "_hers_top.bmp", tris, true, 0, 80);
            if (!marineTris.empty())
                Picture(base + "_marines_head.bmp", marineTris, false, 0, 0);
        }
        ++pose;
    }
    Report("p12", "her sleeves and gloves on hands and solved arms: no edge ahead of the eyes drawn out more than an arm's is (within 1 cm of the Marines' own by the same hands, where theirs are here; 6 cm without)",
           worst.edges > 1000 && worst.most < (haveMarines ? theirs.most + 0.01f : 0.06f),
           "hers %.1f mm longer at most (at %.2f %.2f %.2f), %.2f%% of %d edges over 1 cm; the Marines' %.1f mm, %.2f%% of %d", worst.most * 1000, worst.at[0], worst.at[1],
           worst.at[2], worst.edges ? 100.0 * worst.over / worst.edges : 0.0, worst.edges, theirs.most * 1000, theirs.edges ? 100.0 * theirs.over / theirs.edges : 0.0, theirs.edges);
}

}  // namespace

int main(int argc, char** argv) {
    for (int i = 1; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], "--dump") == 0)
            g_dump = argv[i + 1];
    std::string skin;
    SlurpSource("src\\skin.cpp", skin);
    Tables();
    Parts(skin);
    Known();
    Palettes();
    Views();
    Unseen();
    ArmsMeet();
    WordsRead();
    When();
    TestHands();
    OutOfHerBody();
    Wiring(skin);
    Files();
    Turning();
    Shots();
    WholeBody(skin);
    Lines();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}

// ---- what src/jethands.cpp asks of the mod (g_mod) ----
namespace camera {
bool BodyTurnWanted() { const Build* b = g_mod.Of(g_mod.newest); return b && b->scripted; }
bool DrawnScripted(bool& scripted) {
    const Build* b = g_mod.Of(g_mod.drawn);
    if (b)
        scripted = b->scripted;
    return b != nullptr;
}
bool HandsOffDrawn(float* out) {
    if (!g_mod.handsPose || !g_mod.drawn)
        return false;
    if (!g_mod.hands)
        g_mod.hands = static_cast<uint32_t>(std::clamp(static_cast<int>(g_mod.drawn) + g_mod.offset, 1, static_cast<int>(g_mod.newest)));
    const Build *drawn = g_mod.Of(g_mod.hands), *assumed = g_mod.Of(g_mod.handsPose);
    if (!drawn || !assumed || drawn == assumed)
        return false;
    float from[12], to[12];
    HeadOf(*drawn, true, from), HeadOf(*assumed, false, to);
    seathands::Compose(from, to, out);
    return true;
}
}  // namespace camera
namespace input {
bool InCutscene() { return g_mod.cutscene; }
}  // namespace input
namespace takeoffrun {
bool HandsStay() { return g_mod.stay; }
}  // namespace takeoffrun
namespace input {
}
namespace overlay {
int EyePicturesSoFar() { return g_mod.pictures; }
}
namespace views {
bool Active() { return true; }
float EyeOffset(int eye) { return eye == 0 ? -0.0315f : 0.0315f; }
bool RightEyeAtLeft() { return true; }
}
namespace logx {
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx
