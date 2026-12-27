// The game's own names and triangles on the men and vehicles themselves (src/nametags.h; src/hudplacerun.cpp's Place itself, on a device of its own), without the game.
//   n1  the places src/nametagsrun.cpp hooks and calls, their bytes and callers, in both builds (build\bf3_mem.exe, build\bf3_mem_20261210_update.exe; SKIP without them)
//       and whose tags the calls are: the list one of them goes through is the soldiers' own type
//   n2  a draw's mark: every number exact and its own, a depth inside the picture, none read off a menu's quad or any other draw
//   n3  a tag in each eye against a projection of the test's own: near and far, the head turned any way, an off-centre picture
//   n4  an enemy vehicle's triangle at 600 m while his own tank drives and turns, zoomed and not: within half a degree of the vehicle, its two eyes' alike
//       n4c the same for the level's own markers (Thunder Run's column: hudplace.h's way), their glow and their triangle together; held at the view's edge with the vehicle off it
//       n4e two tanks of a recorded run (Thunder Run, 2026-12-23), where the layout had them and where the head did: the triangle there, his head straight, turned 20 degrees and zoomed
//   n5  whose the name's text is; every other draw as before, the menus' quads among them
//   n6  not drawn: behind him, past the eyes' edge, too old (a load, a hitch), under a menu; drawn in a seat and in a scripted scene
//   n7  over a walking man's head: no tremble against him, an arm held up isn't his head, a new man at once
//   n8  a tag made from the game's numbers: whole pixels inside the picture, readable however far, a vehicle's over it; a lock's box and one at the edge the game's own
//   n9  the size by weapon.txt; "hudnames 0"
//   n10 the wiring in src\hudgame.cpp, src\overlay.cpp, src\hudplacerun.cpp
// Usage, from the project's folder: nametagstest [folder of the images, default build]   (the exit code is the number of failed checks)

#include <windows.h>
#include <d3d11.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "../src/hudplacerun.h"
#include "../src/log.h"
#include "../src/nametags.h"
#include "../src/overlay.h"
#include "../src/views.h"

// ---- What hudplacerun.cpp asks of the rest of the mod ----
namespace {
views::BuiltCameras g_cameras;
bool g_haveCameras = true;
float g_fov = 1.848f, g_ipd = 0.0695f, g_offRight[2] = {}, g_offUp[2] = {};
int g_said = 0;
}  // namespace
namespace logx {
void Write(const char*, ...) { ++g_said; }
}  // namespace logx
namespace overlay {
int EyePicturesSoFar() { return 2; }
}  // namespace overlay
namespace views {
float RenderedFov() { return g_fov; }
float EyeOffset(int eye) { return (eye ? 0.5f : -0.5f) * g_ipd; }
bool OffCentre(int eye, float& right, float& up) {
    right = g_offRight[eye], up = g_offUp[eye];
    return true;
}
bool LastCameras(BuiltCameras& out) {
    out = g_cameras;
    return g_haveCameras;
}
}  // namespace views

namespace {

namespace nt = nametags;
namespace hp = hudplace;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

constexpr double kRad = 3.14159265358979 / 180.0;
constexpr float kE = 2400.0f;
constexpr uint64_t kQuadPs = 0xcbbb9cbf99fe54eaull;

// The head's camera: turned across, up and over (degrees), at a place.
void Look(double yaw, double pitch, double roll, double x, double y, double z) {
    const double cy = std::cos(yaw * kRad), sy = std::sin(yaw * kRad), cp = std::cos(pitch * kRad), sp = std::sin(pitch * kRad), cr = std::cos(roll * kRad), sr = std::sin(roll * kRad);
    const double right[3] = {cy, 0, -sy}, back[3] = {sy * cp, -sp, cy * cp};
    const double up[3] = {back[1] * right[2] - back[2] * right[1], back[2] * right[0] - back[0] * right[2], back[0] * right[1] - back[1] * right[0]};
    for (int k = 0; k < 3; ++k) {
        g_cameras.headRows[k] = static_cast<float>(cr * right[k] + sr * up[k]);
        g_cameras.headRows[3 + k] = static_cast<float>(cr * up[k] - sr * right[k]);
        g_cameras.headRows[6 + k] = static_cast<float>(back[k]);
    }
    g_cameras.headEye[0] = static_cast<float>(x), g_cameras.headEye[1] = static_cast<float>(y), g_cameras.headEye[2] = static_cast<float>(z);
}
// Where an eye's own picture has a world point, in pixels of that eye; false behind it. The test's own sums, in doubles.
bool Seen(int eye, const double p[3], double out[2]) {
    double v[3];
    for (int k = 0; k < 3; ++k) {
        v[k] = 0;
        for (int i = 0; i < 3; ++i)
            v[k] += double(g_cameras.headRows[3 * k + i]) * (p[i] - double(g_cameras.headEye[i]) - double(eye ? 0.5 : -0.5) * g_ipd * double(g_cameras.headRows[i]));
    }
    if (v[2] > -1e-6)
        return false;
    const double t = std::tan(0.5 * double(g_fov));
    out[0] = (0.5 + 0.5 * v[0] / -v[2] / t - double(g_offRight[eye])) * kE;
    out[1] = (0.5 - 0.5 * v[1] / -v[2] / t + double(g_offUp[eye])) * kE;
    return true;
}

// ---- The device, the HUD's constants ----
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
ID3D11Buffer* g_constants = nullptr;
bool Device() {
    for (D3D_DRIVER_TYPE type : {D3D_DRIVER_TYPE_WARP, D3D_DRIVER_TYPE_HARDWARE})
        if (SUCCEEDED(D3D11CreateDevice(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_device, nullptr, &g_ctx)))
            break;
    if (!g_device)
        return false;
    D3D11_BUFFER_DESC d{hp::kBlockBytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    if (FAILED(g_device->CreateBuffer(&d, nullptr, &g_constants)))
        return false;
    g_ctx->VSSetConstantBuffers(0, 1, &g_constants);
    return true;
}
struct Matrix {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};
Matrix Marked(int mark) {
    Matrix m;
    m.m[10] = nt::MarkValue(mark);
    return m;
}
Matrix Text(float x, float y) {
    Matrix m;
    m.m[0] = 1.03e-05f, m.m[5] = -2.05e-05f, m.m[3] = x, m.m[7] = y;
    return m;
}
uint32_t g_sheet = 256u << 16 | 1024u;  // the next draws' first texture
DXGI_FORMAT g_sheetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
bool g_soldier = true;
struct Drawn {
    bool taken = false;
    hp::Pair to;
};
Drawn Draw(const Matrix& m, uint64_t ps, uint32_t count, int blurred = 0) {
    static float block[hp::kBlockBytes / 4] = {};
    std::memcpy(block + 4, m.m, sizeof(m.m));
    hp::NoteUpload(g_constants, block, hp::kBlockBytes, true);
    Drawn d;
    d.taken = hp::Place(g_ctx, ps, count, kE, blurred, g_soldier, [](ID3D11DeviceContext*, DXGI_FORMAT* f) { return *f = g_sheetFormat, g_sheet; }, d.to);
    return d;
}
// Where a point of the layout goes in an eye: pixels of that eye.
void Goes(const Drawn& d, int eye, const float n[2], double out[2]) {
    const eyefx::Viewport& v = d.to.eye[eye];
    out[0] = double(v.x) + 0.5 * v.w * (1.0 + n[0]) - eye * double(kE), out[1] = double(v.y) + 0.5 * v.h * (1.0 - n[1]);
}
hp::Words Lines(std::initializer_list<const char*> lines) {
    hp::Words w;
    for (const char* l : lines)
        hp::ReadLine(l, w);
    return w;
}
void Frame(bool scene = false, bool onFoot = true, bool seatPlay = false) {
    hp::Play p;
    p.scene = scene, p.onFoot = onFoot, p.tagsRead = true, p.seatPlay = seatPlay;
    hp::SetPlay(p);
    hp::NewFrame();
}
nt::Read Numbers(const double p[3]) {
    nt::Read r;
    r.matrix[0] = r.matrix[5] = r.matrix[10] = r.matrix[15] = 1.0f;
    for (int k = 0; k < 3; ++k)
        r.matrix[12 + k] = static_cast<float>(p[k]);
    r.wide = 4800.0f, r.high = 2400.0f;
    return r;
}
// A tag of the game's at p, its pixels where the game's own picture has it: its mark, and the tag.
int Put(nt::Kind kind, const double p[3], nt::Tag& t, float x = 2100.0f, float y = 900.0f, float* share = nullptr, uint32_t at = GetTickCount()) {
    float xy[2] = {x, y}, s = 1.0f;
    nt::Read r = Numbers(p);
    r.vehicle = kind == nt::Kind::kVehicle;
    if (!nt::MakeTag(r, kind, nullptr, at, xy, share ? *share : s, t))
        return 0;
    return nt::g_board.Put(t);
}

std::vector<uint8_t> File(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {(std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()};
}

void Places(const std::string& folder) {
    const struct {
        gamebuild::Build build;
        const char* file;
        uint32_t ctor;     // where the flat drawer's two states are put into it
        uint32_t list;     // where the step takes the list whose things 00927D02 makes a tag of each
        uint32_t soldier;  // ClientSoldierEntity's own "which type am I" (poseread.h)
    } images[] = {{gamebuild::kOriginal, "bf3_mem.exe", 0x007805DF, 0x00927BCB, 0x010C2A80}, {gamebuild::kUpdate1210, "bf3_mem_20261210_update.exe", 0x0085FE6F, 0x00A05BAB, 0x00DEAEB0}};
    for (const auto& i : images) {
        std::vector<uint8_t> image = File(folder + "\\" + i.file);
        if (image.empty()) {
            std::printf("n1   SKIP  no %s\\%s here\n", folder.c_str(), i.file);
            ++g_skipped;
            continue;
        }
        const auto read = [&](uint32_t va, uint8_t* out, size_t n) {
            const size_t at = va - gamebuild::kImageBase;
            if (va < gamebuild::kImageBase || at + n > image.size())
                return false;
            std::memcpy(out, image.data() + at, n);
            return true;
        };
        uint32_t at = 0;
        const char* wrong = nt::NotAsRead(i.build, read, &at);
        uint32_t quads = 0, tiles = 0;
        read(i.ctor + 6, reinterpret_cast<uint8_t*>(&quads), 4), read(i.ctor + 16, reinterpret_cast<uint8_t*>(&tiles), 4);
        const bool states = quads == nt::At(i.build, nt::kQuadsAt) && tiles == nt::At(i.build, nt::kTilesAt);
        uint8_t list[5] = {}, soldier[6] = {};
        read(i.list, list, 5), read(i.soldier, soldier, 6);
        Report("n1b", "the list whose things get a man's tag is the soldiers' (nobody of the players', so no vehicle's)",
               list[0] == 0x68 && soldier[0] == 0xB8 && soldier[5] == 0xC3 && std::memcmp(list + 1, soldier + 1, 4) == 0, "%02X%02X%02X%02X and %02X%02X%02X%02X", list[4], list[3], list[2], list[1],
               soldier[4], soldier[3], soldier[2], soldier[1]);
        // Each broken once: seen.
        int seen = 0, tried = 0;
        for (int c = 0; c < nt::kCodes; ++c) {
            uint8_t& b = image[nt::At(i.build, c) - gamebuild::kImageBase];
            b ^= 0x55, ++tried, seen += nt::NotAsRead(i.build, read) != nullptr, b ^= 0x55;
        }
        for (const nt::Call& c : nt::kCalls) {
            uint8_t& b = image[nt::At(i.build, c.old, c.now) + 1 - gamebuild::kImageBase];
            b ^= 0x55, ++tried, seen += nt::NotAsRead(i.build, read) != nullptr, b ^= 0x55;
        }
        int kinds = 0;
        for (const nt::Call& c : nt::kCalls)
            kinds += c.to == nt::kWorldAt && nt::KindOf(i.build, nt::At(i.build, c.old, c.now) + 5) == c.kind;
        Report("n1", i.file, !wrong && states && seen == tried && kinds == 5 && nt::KindOf(i.build, 0x401000) == nt::Kind::kNone && nt::NotAsRead(gamebuild::kUnknown, read),
               "%s (%08X); the drawer's two states %s; %d of %d changes seen; %d of 5 callers told", wrong ? wrong : "all as read", at, states ? "as put into it" : "OTHERS", seen, tried, kinds);
    }
}

void Marks() {
    std::set<float> values;
    int wrong = 0;
    for (int n = 1; n <= nt::kMarks; ++n) {
        const float v = nt::MarkValue(n);
        values.insert(v);
        wrong += !(v >= 0.75f && v < 1.0f) || nt::MarkOf(Marked(n).m) != n;
    }
    // None: the menus' own, a scaled, a moved, a turned one, a number between two marks, below the last.
    int none = 0, tried = 0;
    std::vector<Matrix> others(8);
    others[1].m[0] = 0.5f, others[2].m[3] = 0.1f, others[3].m[10] = 1.0f - 0.5f / 4096.0f, others[4].m[10] = 0.5f, others[5].m[10] = 0.0f, others[6] = Text(0.1f, 0.1f), others[7].m[10] = 1.5f;
    for (Matrix& m : others)
        ++tried, none += nt::MarkOf(m.m) == 0;
    Matrix moved = Marked(5);
    moved.m[3] = 0.2f;
    ++tried, none += nt::MarkOf(moved.m) == 0;
    // More tags than a second has: each its own number for long enough to be drawn.
    nt::Board board;
    int lost = 0;
    std::vector<int> late;
    for (int i = 0; i < 5000; ++i) {
        nt::Tag t, back;
        t.kind = nt::Kind::kMan, t.p[0] = static_cast<float>(i), t.at = 1000;
        late.push_back(board.Put(t));
        if (i >= 900)
            lost += !board.Take(late[i - 900], 1000, back) || back.p[0] != static_cast<float>(i - 900);
    }
    Report("n2", "each number exact, its own, between 0.75 and 1; none read off any other draw; 900 tags later still the right one", !wrong && values.size() == nt::kMarks && none == tried && !lost,
           "%d wrong of %d; %d of %d others none; %d lost", wrong, nt::kMarks, none, tried, lost);
}

void Both() {
    std::mt19937 rng(7);
    std::uniform_real_distribution<double> u(-1.0, 1.0);
    double most = 0.0, apartOff = 0.0;
    int placed = 0, missing = 0;
    for (int i = 0; i < 4000; ++i) {
        const bool off = i & 1;
        g_offRight[0] = off ? 0.04f : 0.0f, g_offRight[1] = off ? -0.04f : 0.0f, g_offUp[0] = g_offUp[1] = off ? 0.02f : 0.0f;
        Look(180 * u(rng), 60 * u(rng), 20 * u(rng), 400 * u(rng), 50 * u(rng), 400 * u(rng));
        const double away = std::exp(std::log(1.0) + (std::log(800.0) - std::log(1.0)) * 0.5 * (1 + u(rng))), a = 45 * u(rng) * kRad, b = 40 * u(rng) * kRad;
        const double v[3] = {std::tan(a) * away, std::tan(b) * away, away};
        double p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = g_cameras.headEye[k] + v[0] * g_cameras.headRows[k] + v[1] * g_cameras.headRows[3 + k] - v[2] * g_cameras.headRows[6 + k];
        Frame();
        nt::Tag t;
        const int mark = Put(nt::Kind::kMan, p, t, static_cast<float>(2400 + 6000 * u(rng)), static_cast<float>(1200 + 3000 * u(rng)));
        const Drawn d = Draw(Marked(mark), kQuadPs, 6);
        if (!d.taken || d.to.what != hp::What::kTag) {
            ++missing;
            continue;
        }
        ++placed;
        double at[2][2], want[2][2];
        for (int e = 0; e < 2; ++e) {
            Goes(d, e, t.n0, at[e]);
            Seen(e, p, want[e]);
            most = std::max(most, std::hypot(at[e][0] - want[e][0], at[e][1] - want[e][1]));
        }
        apartOff = std::max(apartOff, std::fabs((at[0][0] - at[1][0]) - (want[0][0] - want[1][0])));
    }
    g_offRight[0] = g_offRight[1] = g_offUp[0] = g_offUp[1] = 0.0f;
    Report("n3", "a tag 1 to 800 m away, wherever the game's own picture had it: in each eye on its point, its distance by the two eyes that of the point", !missing && most < 0.3 && apartOff < 0.3,
           "%d placed, %d not; %.3f px off at most, %.3f px between the eyes", placed, missing, most, apartOff);
}

void Tank() {
    // His own tank 12 m/s over dunes and turning up to 40 degrees a second, his head moving on it; the enemy's 600 m off, driving across at 10 m/s. Each eye's triangle against the vehicle
    // itself (its middle and its top, 1.2 m over that), in degrees; the tag's numbers of the step the picture is of.
    double most[3] = {}, beside[3] = {}, tremble[3] = {};
    int missing = 0;
    const float fovs[3] = {105.9f, 40.0f, 12.0f};
    for (int z = 0; z < 3; ++z) {
        g_fov = static_cast<float>(fovs[z] * kRad);
        double x = 0, zAt = 0, yaw = 0, was[2] = {};
        for (int f = 0; f < 72 * 12; ++f) {
            const double t = f / 72.0;
            const double p[3] = {-60 + 10 * t, 3.0 + 0.3 * std::sin(1.7 * t), -600};
            yaw = std::atan2(-(p[0] - x), -(p[2] - zAt)) / kRad + (z == 0 ? 25 : z == 1 ? 9 : 2) * std::sin(1.6 * t);
            x += 12.0 / 72 * std::sin(0.5 * t), zAt -= 12.0 / 72 * std::cos(0.5 * t);
            Look(yaw, (z == 0 ? 6 : 1) * std::sin(2.3 * t), 4 * std::sin(1.1 * t), x, 2.4 + 0.2 * std::sin(3 * t), zAt);
            Frame(false, false);
            nt::Tag tag;
            float share = 0.1f;
            const double over[3] = {p[0], p[1] + 1.2, p[2]};  // (the game's own point for a vehicle's tag: the top of its box)
            const int mark = Put(nt::Kind::kVehicle, over, tag, 1900.0f + 300.0f * static_cast<float>(std::sin(t)), 1100.0f, &share);
            const Drawn d = Draw(Marked(mark), kQuadPs, 6);
            if (!d.taken || d.to.what != hp::What::kTag) {
                ++missing;
                continue;
            }
            const float icon[2] = {tag.n0[0], tag.n0[1] + 2.0f * nt::kVehicleIcon / 2400.0f};  // (its middle: where the game has the tag)
            const double degree = 2.0 * std::tan(0.5 * double(g_fov)) / kE / kRad;             // (a pixel's in the middle of the picture)
            for (int e = 0; e < 2; ++e) {
                double at[2], tip[2], middle[2], top[2];
                Goes(d, e, icon, at), Goes(d, e, tag.n0, tip), Seen(e, p, middle), Seen(e, over, top);
                most[z] = std::max(most[z], std::hypot(at[0] - top[0], at[1] - top[1]) * degree);
                beside[z] = std::max(beside[z], std::hypot(tip[0] - middle[0], tip[1] - middle[1]) * degree);
                if (e == 0) {
                    const double now[2] = {at[0] - middle[0], at[1] - middle[1]};
                    if (f)
                        tremble[z] = std::max(tremble[z], std::hypot(now[0] - was[0], now[1] - was[1]));
                    was[0] = now[0], was[1] = now[1];
                }
            }
        }
    }
    g_fov = 1.848f;
    Report("n4", "an enemy vehicle's triangle 600 m off, his own tank driving and turning, at 106, 40 and 12 degrees: its middle within half a degree of the vehicle's top",
           !missing && most[0] < 0.5 && most[1] < 0.5 && most[2] < 0.5, "%d not drawn; %.2f, %.2f, %.2f degrees; its tip %.2f, %.2f, %.2f from the vehicle's middle", missing, most[0], most[1],
           most[2], beside[0], beside[1], beside[2]);
    // (Rolled with the hull a vertical metre leans: a pixel or so over the frames of a roll, never a jump.)
    Report("n4b", "... and no tremble against it from one picture to the next", tremble[0] < 0.2 && tremble[1] < 0.3 && tremble[2] < 0.6, "%.3f, %.3f, %.3f px at most", tremble[0], tremble[1],
           tremble[2]);
}

// The level's own markers (hudplace.h): the game's camera is the tank's sight, turned some way off his head's; the glow is two draws at the tag's origin, the triangle one off the icons' sheet, held by
// its own corner (as logged 2026-12-23).
Drawn Piece(float x, float y, bool triangle) {
    g_sheet = triangle ? 4096u << 16 | 128u : 128u << 16 | 32u, g_sheetFormat = DXGI_FORMAT_BC3_UNORM;
    const Drawn d = Draw(Text(x, y), hp::kIconPs, 6);
    g_sheet = 256u << 16 | 1024u, g_sheetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    return d;
}
void Markers() {
    double most[3] = {}, high[3] = {};
    int missing = 0, apart = 0;
    const float fovs[3] = {105.9f, 40.0f, 12.0f};
    const auto mark = [](const double p[3], float x, float y, bool edge) {
        hp::Tag t;
        for (int k = 0; k < 3; ++k)
            t.p[k] = static_cast<float>(p[k]);
        t.n1[0] = t.n0[0] = x, t.n1[1] = y, t.n0[1] = edge ? y : y - 0.0025f;
        t.edge = edge, t.id = 7, t.at = GetTickCount();
        hp::AddTag(t, 4800.0f, 2400.0f);
        return t;
    };
    const auto same = [](const Drawn& a, const Drawn& b) {
        for (int e = 0; e < 2; ++e)
            if (std::hypot(a.to.eye[e].x - b.to.eye[e].x, a.to.eye[e].y - b.to.eye[e].y) > 0.6f || a.to.eye[e].w != b.to.eye[e].w)
                return false;
        return true;
    };
    for (int z = 0; z < 3; ++z) {
        g_fov = static_cast<float>(fovs[z] * kRad);
        double x = 0, zAt = 0;
        for (int f = 0; f < 72 * 12; ++f) {
            const double t = f / 72.0, p[3] = {-60 + 10 * t, 3.0 + 0.3 * std::sin(1.7 * t), -600};
            const double yaw = std::atan2(-(p[0] - x), -(p[2] - zAt)) / kRad + (z == 0 ? 25 : z == 1 ? 9 : 2) * std::sin(1.6 * t);
            x += 12.0 / 72 * std::sin(0.5 * t), zAt -= 12.0 / 72 * std::cos(0.5 * t);
            Look(yaw, (z == 0 ? 6 : 1) * std::sin(2.3 * t), 4 * std::sin(1.1 * t), x, 2.4 + 0.2 * std::sin(3 * t), zAt);
            Frame(false, false, true);
            const hp::Tag tag = mark(p, static_cast<float>(0.6 * std::sin(0.9 * t)), static_cast<float>(0.3 * std::cos(0.7 * t)), false);
            const float left = tag.n1[0] - 7.9f / 2400.0f, up = tag.n1[1] + 2.0f * 9.2f / 2400.0f;
            // (The triangle after its glow, or before it: whichever way the game draws them.)
            const Drawn first = Piece(f & 1 ? left : tag.n1[0], f & 1 ? up : tag.n1[1], f & 1), glow = Piece(tag.n1[0], tag.n1[1], false), last = Piece(f & 1 ? tag.n1[0] : left, f & 1 ? tag.n1[1] : up, !(f & 1));
            if (!first.taken || !glow.taken || !last.taken || first.to.what != hp::What::kTag || last.to.what != hp::What::kTag) {
                ++missing;
                continue;
            }
            apart += !same(first, glow) || !same(glow, last);
            const double degree = 2.0 * std::tan(0.5 * double(g_fov)) / kE / kRad;
            for (int e = 0; e < 2; ++e) {
                double at[2], middle[2];
                Goes(f & 1 ? first : last, e, tag.n1, at), Seen(e, p, middle);  // (the triangle's middle is the tag's origin)
                most[z] = std::max(most[z], std::hypot(at[0] - middle[0], at[1] - middle[1]) * degree);
            }
            high[z] = 2.0 * 9.2 * double(glow.to.eye[0].h) / 2400.0 * 2.0 * std::tan(0.5 * 105.9 * kRad) / kE / kRad;
        }
    }
    g_fov = 1.848f;
    Report("n4c", "the same for a marker of the level's own: glow and triangle together, the triangle's middle within half a degree of the vehicle, half a degree high or more", !missing && !apart && most[0] < 0.5 &&
           most[1] < 0.5 && most[2] < 0.5 && high[0] > 0.49, "%d not placed, %d apart; %.2f, %.2f, %.2f degrees; %.2f high", missing, apart, most[0], most[1], most[2], high[0]);
    // As logged in the running game: the layout's -0.1141 is the head's -0.0804 (351.9 m), its 0.6805 the head's 0.4801. The tank's zoom: the head's across and up 2.64 times as long.
    const struct {
        double head;
        float layout;
        double yaw;
        float zoom;
    } logged[] = {{-0.0804, -0.1141f, 0, 1}, {0.4801, 0.6805f, 0, 1}, {-0.0804, -0.1141f, 20, 1}, {0.4801, 0.6805f, -20, 1}, {-0.0804, -0.1141f, 0, 2.64f}};
    double off = 0.0, plain = 0.0;
    int lost = 0;
    for (const auto& l : logged) {
        const double tanHalf = std::tan(0.5 * double(g_fov)), p[3] = {351.9 * l.head * tanHalf, 2.4 - 0.0017 * 351.9 * tanHalf, -351.9};
        Look(l.yaw, 0, 0, 0, 2.4, 0);
        for (int k = 0; k < 6; ++k)
            g_cameras.headRows[k] *= l.zoom;
        Frame(false, false, true);
        const hp::Tag tag = mark(p, l.layout, -0.0016f, false);
        const Drawn d = Piece(tag.n1[0] - 7.9f / 2400, tag.n1[1] + 18.4f / 2400, true);
        lost += !d.taken;
        for (int e = 0; e < 2 && d.taken; ++e) {
            double at[2], there[2];
            Goes(d, e, tag.n1, at), Seen(e, p, there);
            off = std::max(off, std::hypot(at[0] - there[0], at[1] - there[1]) * 2.0 * tanHalf / kE / kRad / l.zoom);
            if (l.yaw == 0 && l.zoom == 1)
                plain = std::max(plain, std::fabs(0.5 * (1.0 + l.layout) * kE - there[0]) * 2.0 * tanHalf / kE / kRad);
        }
    }
    Report("n4e", "two tanks of a recorded run, 350 m off: the triangle within half a degree, his head straight, turned 20 degrees and zoomed", !lost && off < 0.5 && plain > 5.0,
           "%d not placed, %.2f degrees at most; as the layout has them %.1f", lost, off, plain);
    // The vehicle 100 degrees to the left, the game's own marker at its picture's left edge: held at the view's edge on that side, all three; and a triangle of nobody's is left alone.
    Look(0, 0, 0, 0, 2.4, 0);
    Frame(false, false, true);
    const double p[3] = {-590, 3, 100};
    const hp::Tag tag = mark(p, -0.9373f, 0.1f, true);
    const Drawn glow = Piece(tag.n1[0], tag.n1[1], false), triangle = Piece(tag.n1[0] - 7.9f / 2400, tag.n1[1] + 18.4f / 2400, true), other = Piece(0.2f, 0.1f, true);
    double at[2] = {};
    Goes(triangle, 0, tag.n1, at);
    const double across = std::atan((at[0] / kE - 0.5) * 2.0 * std::tan(0.5 * double(g_fov))) / kRad;
    Report("n4d", "a vehicle behind to the left: its marker held at the view's edge (four degrees inside a picture of 105.9), whole, as the original holds it at its picture's edge; such a triangle where no marker is: as before", glow.taken && triangle.taken &&
           same(glow, triangle) && std::fabs(across + 48.95) < 0.5 && !other.taken, "%d %d %d, %.1f degrees, %d", glow.taken, triangle.taken, same(glow, triangle), across, other.taken);
}

void Whose() {
    Look(0, 0, 0, 0, 1.7, 0);
    const double a[3] = {-1.0, 2.0, -5.0}, b[3] = {2.0, 2.1, -9.0};
    Frame();
    nt::Tag ta, tb;
    const int ma = Put(nt::Kind::kMan, a, ta, 1800, 1000), mb = Put(nt::Kind::kMan, b, tb, 3000, 1100);
    // As the game draws two men: a triangle, its name, a triangle, its name.
    const Drawn ia = Draw(Marked(ma), kQuadPs, 6), na = Draw(Text(ta.n0[0], ta.n0[1] + 0.03f), hp::kTextPs, 36), ib = Draw(Marked(mb), kQuadPs, 6),
                nb = Draw(Text(tb.n0[0], tb.n0[1] + 0.03f), hp::kTextPs, 48);
    const auto same = [](const Drawn& i, const Drawn& n) {
        return i.taken && n.taken && i.to.what == hp::What::kTag && n.to.what == hp::What::kTag && std::memcmp(i.to.eye, n.to.eye, sizeof(i.to.eye)) == 0;
    };
    Report("n5", "two men's triangles and names, drawn one after the other: each name with its own triangle", same(ia, na) && same(ib, nb) && !same(ia, nb), "%d %d %d", same(ia, na), same(ib, nb),
           same(ia, nb));
    // A vehicle's triangle with no name of its own, then a marker's icon and its word right there: the word is the marker's.
    Frame();
    Draw(Marked(ma), kQuadPs, 6);
    const Drawn icon = Draw(Text(ta.n0[0], ta.n0[1] + 0.02f), hp::kIconPs, 6), word = Draw(Text(ta.n0[0], ta.n0[1] + 0.03f), hp::kTextPs, 36);
    Report("n5c", "a text after another marker's icon isn't the name of the tag before", icon.to.what != hp::What::kTag && word.to.what != hp::What::kTag, "%d %d", int(icon.to.what), int(word.to.what));
    // The same draws with no mark, in the same frame: the menus' quads, a text elsewhere, a text long after, a subtitle.
    Frame();
    const Drawn menu = Draw(Matrix{}, kQuadPs, 6);
    Draw(Marked(ma), kQuadPs, 6);
    const Drawn elsewhere = Draw(Text(ta.n0[0] + 0.3f, ta.n0[1]), hp::kTextPs, 36);
    Draw(Marked(ma), kQuadPs, 6);
    for (int i = 0; i < 6; ++i)
        Draw(Text(0.0f, 0.2f), 0x1234, 6);
    const Drawn late = Draw(Text(ta.n0[0], ta.n0[1] + 0.03f), hp::kTextPs, 36);
    const Drawn subtitle = Draw(Text(0.0f, -0.9f), hp::kTextPs, 72);
    Report("n5b", "a menu's quad as before; a text elsewhere or six draws later isn't his; a subtitle on its panel", !menu.taken && elsewhere.to.what != hp::What::kTag && late.to.what != hp::What::kTag &&
           subtitle.taken && subtitle.to.what == hp::What::kFlat && subtitle.to.panel == hp::kSubtitles, "%d, %d, %d, %d on %d", menu.taken, int(elsewhere.to.what), int(late.to.what), int(subtitle.to.what),
           subtitle.to.panel);
}

void NotDrawn() {
    Look(0, 0, 0, 0, 1.7, 0);
    const auto one = [](double x, double y, double z, uint32_t old = 0, int blurred = 0, bool scene = false, bool onFoot = true) {
        const double p[3] = {x, y, z};
        Frame(scene, onFoot);
        nt::Tag t;
        const int mark = Put(nt::Kind::kMan, p, t, 1800, 1000, nullptr, GetTickCount() - old);
        return Draw(Marked(mark), kQuadPs, 6, blurred);
    };
    const auto out = [](const Drawn& d) { return d.taken && d.to.what == hp::What::kOut && d.to.panel >= 0 && d.to.panel < hp::kPanels; };
    const auto in = [](const Drawn& d) { return d.taken && d.to.what == hp::What::kTag; };
    Report("n6", "behind him, over his head, past the eyes' edge: not drawn; at 50 degrees: drawn", out(one(0, 2, 5)) && out(one(0, 30, -1)) && out(one(-30, 2, -5)) && in(one(-5.9, 2, -5)), "%d %d %d %d",
           out(one(0, 2, 5)), out(one(0, 30, -1)), out(one(-30, 2, -5)), in(one(-5.9, 2, -5)));
    Report("n6b", "a tag half a second old (a load, a hitch) and one under the pause menu: not drawn; one a tenth old, one in a seat, one in a scripted scene: drawn",
           out(one(0, 2, -5, 500)) && out(one(0, 2, -5, 0, 2)) && in(one(0, 2, -5, 100)) && in(one(0, 2, -5, 0, 0, false, false)) && in(one(0, 2, -5, 0, 0, true)), "%d %d, %d %d %d",
           out(one(0, 2, -5, 500)), out(one(0, 2, -5, 0, 2)), in(one(0, 2, -5, 100)), in(one(0, 2, -5, 0, 0, false, false)), in(one(0, 2, -5, 0, 0, true)));
    // In a seat with both pictures blurred: a fight (no menu up by the game's own word), or a menu. With no corner panel ever drawn there, only that word tells.
    const auto seat = [&](bool seatPlay) {
        const double p[3] = {0, 2, -5};
        Frame(false, false, seatPlay);
        nt::Tag t;
        return Draw(Marked(Put(nt::Kind::kVehicle, p, t, 1800, 1000)), kQuadPs, 6, 2);
    };
    // A squad mate's the game holds at its picture's edge: at the view's; in view, on him.
    const auto edge = [&](double x, double z) {
        const double p[3] = {x, 2, z};
        Frame();
        nt::Read r = Numbers(p);
        r.edge = true;
        nt::Tag t;
        float xy[2] = {0.0f, 900.0f}, share = 1.0f;
        const Drawn d = nt::MakeTag(r, nt::Kind::kPlayers, nullptr, GetTickCount(), xy, share, t) ? Draw(Marked(nt::g_board.Put(t)), kQuadPs, 6) : Drawn{};
        double at[2] = {};
        Goes(d, 0, t.n0, at);
        return in(d) ? std::atan((at[0] / kE - 0.5) * 2.0 * std::tan(0.5 * double(g_fov))) / kRad : 999.0;
    };
    const double held = edge(-30, 5), there = edge(-1, -5), want = std::atan((-1 + 0.5 * double(g_ipd)) / 5.0) / kRad;
    Report("n6e", "in a seat under a fight's blur drawn, under a menu's not; one the game holds at its edge: at the view's while he's off it, on him in it", in(seat(true)) && out(seat(false)) && std::fabs(held + 48.95) < 1.0 &&
           std::fabs(there - want) < 0.1, "%d %d; %.1f and %.1f degrees (%.1f)", in(seat(true)), out(seat(false)), held, there, want);
    // "gamehud 1", dead for some seconds (no soldier, no corner panel): nothing else is placed then, he still is.
    hp::SetWords(Lines({"gamehud 1"}));
    g_soldier = false;
    const bool none = !one(0, 2, -5).taken;
    nt::g_shown.store(true);
    const bool still = in(one(0, 2, -5));
    nt::g_shown.store(false), g_soldier = true;
    hp::SetWords(Lines({}));
    Report("n6f", "with \"gamehud 1\" and no soldier: placed while the names are on", none && still, "%d %d", none, still);
    // The name goes with its triangle there: none left alone where the game has it.
    const auto name = [&](uint32_t old, int blurred, double z) {
        one(0, 2, z, old, blurred);
        return Draw(Text(2.0f * 1800 / 4800 - 1.0f, 1.0f - 2.0f * 1000 / 2400 + 0.03f), hp::kTextPs, 36, blurred);
    };
    Report("n6d", "its name's text not drawn where its triangle isn't: old, under the pause menu, behind him; drawn with it", out(name(500, 0, -5)) && out(name(0, 2, -5)) && out(name(0, 0, 5)) && in(name(0, 0, -5)),
           "%d %d %d %d", out(name(500, 0, -5)), out(name(0, 2, -5)), out(name(0, 0, 5)), in(name(0, 0, -5)));
    // He's dead, or the level is over: the game draws nothing of him, and nothing is drawn.
    one(0, 2, -5);
    Frame();
    const Drawn text = Draw(Text(-0.25f, 0.19f), hp::kTextPs, 36);
    g_haveCameras = false;
    const Drawn blind = one(0, 2, -5);
    g_haveCameras = true;
    Report("n6c", "the frame after the last of him nothing goes to his place; with no head's camera not drawn", text.to.what != hp::What::kTag && out(blind), "%d %d", int(text.to.what), out(blind));
}

void OverHead() {
    // A man walks 1.4 m/s, his head bobbing 3 cm twice a second and swaying 2; his arm goes up beside it for a moment.
    nt::Steady steady;
    double worst = 0.0, off = 0.0;
    float was[3] = {};
    int part = -1, taken = 0;
    for (int f = 0; f < 72 * 6; ++f) {
        const double t = f / 72.0;
        const float man[3] = {static_cast<float>(1.4 * t), 0.2f, -4.0f};
        knifebones::Parts parts;
        const auto add = [&](float x, float low, float high, float r) {
            knifehit::Body& b = parts.part[parts.count++];
            b.a[0] = b.b[0] = man[0] + x, b.a[1] = man[1] + low, b.b[1] = man[1] + high, b.a[2] = b.b[2] = man[2], b.radius = r;
        };
        const float bob = static_cast<float>(0.03 * std::sin(12.6 * t)), sway = static_cast<float>(0.02 * std::sin(6.3 * t));
        add(-0.2f, 1.1f, f > 200 && f < 260 ? 1.95f : 1.4f, 0.06f), add(0.0f, 1.0f, 1.4f, 0.25f), add(sway, 1.6f + bob, 1.7f + bob, 0.12f), add(0.1f, 0.5f, 0.9f, 0.09f);
        const nt::Top head = nt::HeadOf(parts, steady.Part(9, t));
        taken += head.part == 2;
        part = head.part;
        float at[3];
        steady.Over(9, man, head, t, at);
        off = std::max(off, std::fabs(double(at[1]) - man[1] - (1.82 + nt::kOver)));
        if (f) {
            const double step[3] = {at[0] - was[0] - 1.4 / 72, at[1] - was[1], at[2] - was[2]};
            worst = std::max(worst, std::sqrt(step[0] * step[0] + step[1] * step[1] + step[2] * step[2]));
        }
        std::memcpy(was, at, sizeof(was));
    }
    Report("n7", "a walking man's tag 25 cm over his head: goes with him, under 3 mm a picture against his walk; an arm held up isn't his head", worst < 0.003 && off < 0.035 && taken == 72 * 6 && part == 2,
           "%.4f m a picture at most, %.3f m off its height, the head taken %d of %d", worst, off, taken, 72 * 6);
    // Down on his belly (in the time that takes), and another man in his place, or he a second later: at once.
    nt::Top low;
    low.part = 1, low.at[0] = 50.0f, low.at[1] = 0.6f, low.at[2] = 0.0f;
    const float there[3] = {50.0f, 0.2f, 0.0f};
    float at[3], next[3];
    steady.Over(9, there, low, 6.02, at), steady.Over(10, there, low, 6.02, next);
    Report("n7b", "his head a metre lower at once, or a man not met before: the tag over it at once", std::fabs(at[1] - 0.85f) < 1e-3f && std::fabs(next[1] - 0.85f) < 1e-3f && steady.Part(9, 6.1) == 1 && steady.Part(9, 7.0) == -1,
           "%.3f %.3f", at[1], next[1]);
    knifebones::Parts none;
    Report("n7c", "no parts: no head (the game's own place)", nt::HeadOf(none, 3).part == -1, "%d", nt::HeadOf(none, 3).part);
    // Where he stands, by the two ways a thing of the game's keeps it.
    std::vector<uint8_t> memory(0x400);
    const auto word = [&](uint32_t at_, uint32_t v) { std::memcpy(memory.data() + at_, &v, 4); };
    const auto read = [&](uint32_t va, uint8_t* o, size_t n) { return va >= 0x1000 && va - 0x1000 + n <= memory.size() && (std::memcpy(o, memory.data() + (va - 0x1000), n), true); };
    const float place[3] = {12.5f, 3.0f, -7.0f};
    word(0x08, 1u << 18), word(0x1C, 0x1100), memory[0x106] = 2;
    std::memcpy(memory.data() + 0x100 + 0x10 + 2 * 0x50 + 0x30, place, 12);
    float a[3] = {}, b[3] = {}, c[3] = {};
    const bool listed = nt::ManAt(read, 0x1000u, a);
    word(0x08, 0), std::memcpy(memory.data() + 0x100 + 0x30, place, 12);
    const bool own = nt::ManAt(read, 0x1000u, b), nobody = nt::ManAt(read, 0u, c) || nt::ManAt(read, 0x9000u, c);
    Report("n7d", "where a man stands: his parts' own, else his; none for nobody", listed && own && !nobody && a[0] == 12.5f && b[2] == -7.0f, "%d %d %d", listed, own, nobody);
}

void Made() {
    const double p[3] = {3, 2, -40};
    nt::Read r = Numbers(p);
    r.point = 0.5f, r.up = 0.25f;
    float xy[2] = {2401.37f, 1121.6f}, share = 0.35f;
    nt::Tag t;
    const bool made = nt::MakeTag(r, nt::Kind::kMan, nullptr, 5, xy, share, t);
    Report("n8", "whole pixels of the game's picture, the size's share no less than 0.7, the point the tag's own with its data's right and up",
           made && xy[0] == 2401.0f && xy[1] == 1122.0f && share == nt::kLeastShare && std::fabs(t.p[0] - 3.5f) < 1e-5f && std::fabs(t.p[1] - 2.25f) < 1e-5f && std::fabs(t.n0[0] - (2.0f * 2401 / 4800 - 1)) < 1e-6f,
           "%.1f %.1f, %.2f, %.2f %.2f", xy[0], xy[1], share, t.p[0], t.p[1]);
    int inside = 0, tried = 0;
    for (float x : {-9000.0f, -10.0f, 0.0f, 4800.0f, 20000.0f, std::nanf("")})
        for (float y : {-9000.0f, 5.0f, 2399.0f, 9000.0f, std::nanf("")}) {
            float q[2] = {x, y}, s = 1.0f;
            ++tried;
            inside += nt::MakeTag(r, nt::Kind::kMan, nullptr, 5, q, s, t) && q[0] >= 0.08f * 4800 - 1 && q[0] <= 0.92f * 4800 + 1 && q[1] >= 0.08f * 2400 - 1 && q[1] <= 0.92f * 2400 + 1 && s == 1.0f;
        }
    Report("n8b", "off the edge of the game's own picture, or no number: kept inside it, so nothing of it is cut", inside == tried, "%d of %d", inside, tried);
    float q[2] = {2000.4f, 1000.4f}, s = 1.0f;
    nt::Read box = r;
    box.target = true;
    const bool other = nt::MakeTag(box, nt::Kind::kMan, nullptr, 5, q, s, t), nobody = nt::MakeTag(r, nt::Kind::kNone, nullptr, 5, q, s, t);
    nt::Read small_ = r;
    small_.wide = 0.0f;
    const bool size = nt::MakeTag(small_, nt::Kind::kMan, nullptr, 5, q, s, t);
    const bool who = nt::OverMan(nt::Kind::kMan, 0) && nt::OverMan(nt::Kind::kPlayers, 0) && !nt::OverMan(nt::Kind::kPlayers, 5) && nt::OverVehicle(nt::Kind::kPlayers, 5) && nt::OverVehicle(nt::Kind::kVehicle, 0) &&
                     !nt::OverVehicle(nt::Kind::kMan, 0) && !nt::OverMan(nt::Kind::kGadget, 0) && !nt::OverVehicle(nt::Kind::kPickup, 0);
    nt::Read crew = Numbers(p);
    crew.vehicle = true;
    nt::Tag ct;
    float cxy[2] = {2400.0f, 1200.0f}, cs = 1.0f;
    const bool crewed = nt::MakeTag(crew, nt::Kind::kPlayers, nullptr, 5, cxy, cs, ct) && ct.p[1] == 2.0f && std::fabs(ct.n0[1] + 2.0f * nt::kVehicleIcon / 2400.0f) < 1e-6f;
    Report("n8d", "a player's man on foot over his head, the vehicle he sits in by its own top, the triangle's tip there", who && crewed, "%d %d", who, crewed);
    Report("n8c", "a lock's box, one nobody known asked for, a picture of no size: the game's own numbers untouched", !other && !nobody && !size && q[0] == 2000.4f && q[1] == 1000.4f, "%d %d %d",
           other, nobody, size);
}

void Sizes() {
    Look(0, 0, 0, 0, 1.7, 0);
    const double p[3] = {0, 2, -10};
    const auto width = [&] {
        Frame();
        nt::Tag t;
        const Drawn d = Draw(Marked(Put(nt::Kind::kMan, p, t)), kQuadPs, 6);
        return d.to.what == hp::What::kTag ? d.to.eye[0].w : 0.0f;
    };
    const float plain = width();
    hp::SetWords(Lines({"hudnames 1 1.2"}));
    const float larger = width();
    hp::SetWords(Lines({"hudplace 0"}));
    nt::Tag t;
    Frame();
    const bool off = !Draw(Marked(Put(nt::Kind::kMan, p, t)), kQuadPs, 6).taken;
    hp::SetWords(Lines({}));
    // The names' capitals: 11 of the layout's pixels (filmed 2026-12-22).
    const double degrees = 11.0 * plain / 4800.0 * 2.0 * std::tan(0.5 * double(g_fov)) / kE / kRad;
    Report("n9", "the names' capitals 0.6 degrees or more near, 0.4 however far; \"hudnames 1 1.2\" a fifth larger; \"hudplace 0\" as before", degrees > 0.6 && degrees * nt::kLeastShare > 0.4 && std::fabs(larger / plain - 1.2f) < 1e-3f && off,
           "%.2f and %.2f degrees; %.0f and %.0f px; %d", degrees, degrees * nt::kLeastShare, plain, larger, off);
}

void Wiring() {
    const auto text = [](const char* path) {
        std::string s;
        for (uint8_t c : File(path))
            if (c != '\r')
                s += static_cast<char>(c);
        return s;
    };
    const std::string game = text("src\\hudgame.cpp"), over = text("src\\overlay.cpp"), run = text("src\\hudplacerun.cpp"), hooks = text("src\\nametagsrun.cpp");
    if (game.empty()) {
        std::printf("n10  SKIP  no src here\n");
        ++g_skipped;
        return;
    }
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    const bool mode = has(game, "nametags::OnPresent(jet || !Draws(w) || w.markers <= 0 ? nametags::kAsBefore : Names(w) ? nametags::kShown : nametags::kLeftOut, overlay::HudInEyes(),");
    const bool orange = has(over, "|| nametags::g_orange.load(std::memory_order_relaxed) || jethud::KeepOrange()) &&");
    const size_t name = run.find("if (PlaceName(s, eyePixels,"), corner = run.find("const int corner = CornerOf(s);");
    const bool first = name != std::string::npos && corner != std::string::npos && name < corner;
    const size_t world = hooks.find("const uint32_t r = g_world("), end = hooks.find("    Flush();  // (what the tag before put down"), put = hooks.find("t_now.mark = g_board.Put(t);");
    const bool order = world != std::string::npos && world < end && end < put && put != std::string::npos;
    Report("n10", "the wiring: not in the jet nor with hudplace 0 or hudmarkers 0; the orange kept with it; a tag's draw asked about first; the quads of the tag before drawn before the next one's mark",
           mode && orange && first && order, "%d %d %d %d", mode, orange, first, order);
}

}  // namespace

int main(int argc, char** argv) {
    Places(argc > 1 ? argv[1] : "build");
    Marks();
    if (Device()) {
        hp::SetWords(Lines({}));
        Both();
        Tank();
        Markers();
        Whose();
        NotDrawn();
        Sizes();
    } else {
        Report("n3", "a device of Direct3D 11", false, "none");
    }
    OverHead();
    Made();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
