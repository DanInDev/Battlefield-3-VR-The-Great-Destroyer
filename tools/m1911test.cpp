// The M1911 (multiplayer: every US kit's sidearm), offline: skin.cpp's own rows for it (src/m1911rows.h) against its live dumps (build\m1911live:
// mesh_9828_0_*, mesh_10380_10380_*, reloadrec.bin; the bench of 2026-12-06, docs/research/m1911.md), and its rows in the shared tables. Each check
// on the dumps SKIPs without them (they're the game's meshes: never committed); the tables' checks run everywhere.
//   1  the tables: its kHeldKinds row in skin.cpp names m1911rows' numbers; its spread row is the table's last, at its speed; its shape's recipe
//      (shaperecipes.h) and its body (gunbodies.h) are there on its frame bone and draw
//   2  its bones at rest on the frame as the row says: the trigger, the slide home, the magazine's seat and rake
//   3  its sights from the mesh: the rear notch's floor and the front post's top on the row's line, the line's drop its kUp
//   4  its muzzle: the barrel's crown (on the frame bone, the gun's frontmost points) round the row's muzzle, an 11.4 mm bore
//   5  its port on the slide's right, behind its middle; nothing of the gun ahead of the muzzle
//   6  the depth pass's bones on its frame bone the colour pass's (the same bones in the same order)
//   7  the game's palms at rest on it in its recording, within 2 mm of the row's, all through it
//   9  its sounds and the other pistols': gamesounds.cpp cuts mag_out, mag_in and bolt for the M1911, the G18, the MP443 and the M9 from their
//      own long reloads; a pistol's slide pull plays nothing of the rifles' (magsound::Pistol, hands.cpp PlayGunsOwn)
//   10 the hand fitted round its magazine (magposes/m1911.h) wired into kMag and placed through the raked well where magfit had it on the frame
//   11 its slide's travel from a recording of it fired (build\survey\M1911_fire.bin): back along the frame's z by kSlideTravel, nowhere else
//   12 the slide stop by B or the trigger: only open on its stop with a fresh magazine in; asked ahead of the grenade, the magazine and the shot
//   13 its slide racked overhand (the train M9's S1, fitted on it): the hand on the slide as it's drawn back along the frame, not the raked well
//   14 its seated magazine pinched out by its floorplate, the pinch drawn on it down the well, then into the carry (G2) without a jump
//   15 the train M9's own hands: its slide, flat base and push tables as they are, the carry's opened only where it must; pushed in by the
//      flat base and the push, as the M9's
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/gunbodies.h"
#include "../src/magsound.h"
#include "../src/handmag.h"
#include "../src/m1911rows.h"
#include "../src/pistolposes.h"
#include "../src/recoilguns.h"
#include "../src/workhand.h"
#include "../src/shaperecipes.h"

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    ++g_counted;
    if (!pass)
        ++g_failed;
    std::printf("%s  %-3s %s: %s\n", pass ? "PASS" : "FAIL", id, what, numbers);
}
void Skip(const char* id, const char* what) {
    ++g_skipped;
    std::printf("SKIP  %-3s %s\n", id, what);
}

std::vector<uint8_t> ReadAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
std::string ReadText(const std::string& path) {
    const auto b = ReadAll(path);
    return std::string(b.begin(), b.end());
}
float Half(uint16_t h) {
    const uint32_t sign = (h & 0x8000u) << 16, exp = (h >> 10) & 0x1F, man = h & 0x3FF;
    uint32_t bits;
    if (exp == 0)
        return (sign ? -1.0f : 1.0f) * std::ldexp(static_cast<float>(man), -24);
    if (exp == 31)
        bits = sign | 0x7F800000u | (man << 13);
    else
        bits = sign | ((exp + 112) << 23) | (man << 13);
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

// A 3x4 bone (rows, the translation in the last column).
struct M34 {
    float m[12];
};
void Apply(const M34& a, const float* p, float* o) {
    for (int r = 0; r < 3; ++r)
        o[r] = a.m[r * 4] * p[0] + a.m[r * 4 + 1] * p[1] + a.m[r * 4 + 2] * p[2] + a.m[r * 4 + 3];
}
// Into a bone's space (its turn orthonormal: every bone's scale is 1 in the dumps).
void Into(const M34& a, const float* p, float* o) {
    const float d[3] = {p[0] - a.m[3], p[1] - a.m[7], p[2] - a.m[11]};
    for (int c = 0; c < 3; ++c)
        o[c] = a.m[c] * d[0] + a.m[4 + c] * d[1] + a.m[8 + c] * d[2];
}
// b's origin and axes in a's space.
M34 Relative(const M34& a, const M34& b) {
    M34 out{};
    const float o[3] = {b.m[3], b.m[7], b.m[11]};
    float t[3];
    Into(a, o, t);
    for (int row = 0; row < 3; ++row)  // a's turn transposed times b's
        for (int c = 0; c < 3; ++c)
            out.m[row * 4 + c] = a.m[row] * b.m[c] + a.m[4 + row] * b.m[4 + c] + a.m[8 + row] * b.m[8 + c];
    out.m[3] = t[0], out.m[7] = t[1], out.m[11] = t[2];
    return out;
}

std::vector<M34> Bones(const std::string& file) {
    const auto b = ReadAll(file);
    std::vector<M34> out(b.size() / 48);
    for (size_t k = 0; k < out.size(); ++k)
        std::memcpy(out[k].m, &b[k * 48], 48);
    return out;
}

// The colour pass's vertices on the frame bone, with the bone of most weight.
struct Vert {
    float p[3];
    int bone;
};
bool LoadOnFrame(const std::string& dir, std::vector<Vert>& out) {
    const std::string name = dir + "\\mesh_9828_0_";
    const auto vb = ReadAll(name + "vb0.bin"), ib = ReadAll(name + "ib.bin");
    const auto bones = Bones(name + "bones.bin");
    if (vb.empty() || ib.size() < m1911rows::kBody * 2u || bones.size() < 5)
        return false;
    std::vector<bool> used(vb.size() / 48, false);
    for (unsigned i = 0; i < m1911rows::kBody; ++i) {
        uint16_t v;
        std::memcpy(&v, &ib[(m1911rows::kBodyStart + i) * 2], 2);
        if (v < used.size())
            used[v] = true;
    }
    for (size_t v = 0; v < used.size(); ++v) {
        if (!used[v])
            continue;
        const uint8_t* at = &vb[v * 48];
        uint16_t h[3];
        std::memcpy(h, at, 6);
        const float p[3] = {Half(h[0]), Half(h[1]), Half(h[2])};
        int best = 0;
        for (int k = 1; k < 4; ++k)
            if (at[12 + k] > at[12 + best])
                best = k;
        const int bone = at[8 + best];
        if (bone >= static_cast<int>(bones.size()))
            return false;
        float world[3];
        Vert out1{};
        Apply(bones[bone], p, world);
        Into(bones[m1911rows::kFrameBone], world, out1.p);
        out1.bone = bone;
        out.push_back(out1);
    }
    return !out.empty();
}

float Distance3(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

void Tables() {
    const std::string skin = ReadText("src\\skin.cpp");
    const bool row = skin.find("{m1911rows::kBody, m1911rows::kFrameBone, m1911rows::kUp,") != std::string::npos &&
                     skin.find("&kM1911Bones, m1911rows::kDepth, m1911rows::kSpreadRow, m1911rows::kShape, m1911rows::kBodyStart}") != std::string::npos;
    const bool spread = (skin.find("std::size(kGuns) == m1911rows::kSpreadRow + 1") != std::string::npos ||
                         skin.find("m1911rows::kSpreadRow + 1 == acrrows::kSpreadRow") != std::string::npos) &&  // (the ACR's after it since 2026-12-20)
                        skin.find("kGuns[m1911rows::kSpreadRow].speed == m1911rows::kSpeed") != std::string::npos;
    Report("1", "skin.cpp: its held-gun row is m1911rows', its spread row the table's last at its speed", !skin.empty() && row && spread,
           "read %d, row %d, spread %d", !skin.empty(), row, spread);
    const shaperecipes::Recipe* r = shaperecipes::Find(m1911rows::kShape);
    const bool recipe = r && r->frameBone == m1911rows::kFrameBone && r->drawCount == 1 && r->draws[0].count == m1911rows::kBody &&
                        r->draws[0].start == m1911rows::kBodyStart && !std::strcmp(r->leaveOut, "0,3");
    Report("1", "its shape's recipe: its frame bone and body draw, the magazine and the hammer left out", recipe, "%s", r ? "found" : "none");
    const gunbodies::Body* body = nullptr;
    for (const gunbodies::Body& b : gunbodies::kBodies)
        if (!std::strcmp(b.shape, m1911rows::kShape))
            body = &b;
    Report("1", "its body for the free hands (gunbodies.h), 1.1 kg, 8 rounds", body && body->spec && std::fabs(body->spec->massEmpty - 1.1f) < 1e-4f &&
           body->spec->capacity == 8, "%s", body ? "found" : "none");
    // Its recoil row (recoilgen.ps1 from tools/recoil): found by its blueprint, its body and its shape alike, the game's own numbers in it.
    const recoilguns::Row* rr = recoilguns::ByName("Weapons/M1911/M1911");
    const bool found = rr && rr->body == m1911rows::kBody && rr->shape && !std::strcmp(rr->shape, m1911rows::kShape) && recoilguns::ByBody(m1911rows::kBody) == rr &&
                       recoilguns::ByShape(m1911rows::kShape) == rr;
    Report("1", "its recoil row (recoilguns.h), found by its blueprint, body and shape", found, "%s", rr ? rr->name : "none");
    if (rr)
        Report("1", "... a pistol at its speed, 9 with the round chambered, 333 a minute; the body's magazine one fewer",
               rr->kind == recoil::Kind::kPistol && rr->speed == m1911rows::kSpeed && rr->magazine == 9 && rr->rate == 333.0f && body && body->spec &&
                   body->spec->capacity == rr->magazine - 1 && &recoilguns::Default(recoil::Kind::kPistol) != rr,
               "%.0f m/s, %d, %.0f a minute", rr->speed, rr->magazine, rr->rate);
    if (r)
        for (int i = 0; i < r->draws[0].restCount; ++i) {
            const shaperecipes::Rest& rest = r->draws[0].rest[i];
            const float* want = rest.bone == m1911rows::kTriggerBone ? m1911rows::kTriggerAt : rest.bone == m1911rows::kSlideBone ? m1911rows::kSlideAt : nullptr;
            Report("1", "the recipe's kept bone at rest where m1911rows has it", want && Distance3(rest.at, want) < 0.0002f, "bone %d, %.2f mm", rest.bone,
                   want ? Distance3(rest.at, want) * 1000.0 : -1.0);
        }
}

void Dumps(const std::string& dir) {
    const std::string name = dir + "\\mesh_9828_0_";
    const auto bones = Bones(name + "bones.bin");
    std::vector<Vert> verts;
    if (bones.size() < 5 || !LoadOnFrame(dir, verts)) {
        for (const char* id : {"2", "3", "4", "5", "6"})
            Skip(id, "no live dump (build\\m1911live\\mesh_9828_0_*): the bench's dumpown 9828 0");
        return;
    }
    const M34& frame = bones[m1911rows::kFrameBone];
    // 2: its bones at rest.
    const M34 trig = Relative(frame, bones[m1911rows::kTriggerBone]), slide = Relative(frame, bones[m1911rows::kSlideBone]),
              mag = Relative(frame, bones[m1911rows::kMagBone]);
    const float trigAt[3] = {trig.m[3], trig.m[7], trig.m[11]}, slideAt[3] = {slide.m[3], slide.m[7], slide.m[11]}, magAt[3] = {mag.m[3], mag.m[7], mag.m[11]};
    const float rake = static_cast<float>(std::atan2(mag.m[9], mag.m[5]) * 180.0 / 3.14159265358979);
    const bool slideStraight = std::fabs(slide.m[0] - 1) < 1e-3f && std::fabs(slide.m[5] - 1) < 1e-3f && std::fabs(slide.m[10] - 1) < 1e-3f;
    Report("2", "the trigger, the slide home (unturned) and the magazine's seat where the row has them",
           Distance3(trigAt, m1911rows::kTriggerAt) < 0.0002f && Distance3(slideAt, m1911rows::kSlideAt) < 0.0002f && slideStraight &&
               Distance3(magAt, m1911rows::kMagAt) < 0.0002f && std::fabs(std::fabs(rake) - m1911rows::kMagRake) < 0.1f,
           "trigger %.2f mm, slide %.2f mm (straight %d), magazine %.2f mm, raked %.2f degrees", Distance3(trigAt, m1911rows::kTriggerAt) * 1000.0,
           Distance3(slideAt, m1911rows::kSlideAt) * 1000.0, slideStraight, Distance3(magAt, m1911rows::kMagAt) * 1000.0, rake);
    // 3: the sights. The rear notch's floor: the slide's highest point within the notch (|x| < 1.2 mm) at the blade (z 0.035 to 0.046); the front
    // post's top: its highest point at z 0.19 and on.
    float notch = -1, post = -1, postZ = 0, notchZ = 0, ears = -1;
    for (const Vert& v : verts) {
        if (v.bone != m1911rows::kSlideBone)
            continue;
        if (v.p[2] > 0.035f && v.p[2] < 0.046f) {
            if (std::fabs(v.p[0]) < 0.0016f && v.p[1] > notch && v.p[1] < 0.0660f)
                notch = v.p[1], notchZ = v.p[2];
            if (v.p[1] > ears)
                ears = v.p[1];
        }
        if (v.p[2] > 0.19f && v.p[1] > post)
            post = v.p[1], postZ = v.p[2];
    }
    const float drop = static_cast<float>(std::atan2(notch - post, postZ - notchZ) * 180.0 / 3.14159265358979);
    const float atMuzzle = post - (m1911rows::kSights[2] - postZ) * std::tan(drop * 3.14159265f / 180.0f);
    Report("3", "the rear notch's floor and the front post's top: the row's line and its drop", std::fabs(atMuzzle - m1911rows::kSights[1]) < 0.0003f &&
           std::fabs(drop - m1911rows::kUp) < 0.05f && ears > notch + 0.001f, "notch %.4f at z %.4f (its ears %.4f), post %.4f at z %.4f: %.3f degrees down, y %.4f at the muzzle",
           notch, notchZ, ears, post, postZ, drop, atMuzzle);
    // 4: the muzzle: the gun's frontmost points (within 0.5 mm of its front) are the barrel's crown, on the frame bone: their middle the row's, the
    // nearest to it the bore's edge (5.7 mm: an 11.4 mm bore, the .45's).
    float front = -1;
    for (const Vert& v : verts)
        front = std::max(front, v.p[2]);
    float lo[2] = {1, 1}, hi[2] = {-1, -1}, inner = 1;
    int ring = 0, notFrame = 0;
    for (const Vert& v : verts)
        if (v.p[2] > front - 0.0005f) {
            ++ring;
            notFrame += v.bone != m1911rows::kFrameBone;
            lo[0] = std::min(lo[0], v.p[0]), hi[0] = std::max(hi[0], v.p[0]), lo[1] = std::min(lo[1], v.p[1]), hi[1] = std::max(hi[1], v.p[1]);
            inner = std::min(inner, std::hypot(v.p[0] - m1911rows::kMuzzle[0], v.p[1] - m1911rows::kMuzzle[1]));
        }
    const float mid[2] = {(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2};
    Report("4", "the barrel's crown round the row's muzzle, an 11.4 mm bore", ring >= 8 && !notFrame && std::fabs(mid[0] - m1911rows::kMuzzle[0]) < 0.0005f &&
           std::fabs(mid[1] - m1911rows::kMuzzle[1]) < 0.0005f && std::fabs(front - m1911rows::kMuzzle[2]) < 0.0005f && std::fabs(inner - 0.0057f) < 0.0005f,
           "%d points (%d not the frame's), middle (%.4f %.4f), at z %.4f, the bore's edge %.1f mm out", ring, notFrame, mid[0], mid[1], front, inner * 1000.0);
    // 5: the port on the slide's right (x < 0) behind its middle, within its outline; nothing ahead of the muzzle.
    float sx[2] = {1, -1}, sy[2] = {1, -1}, sz[2] = {1, -1};
    for (const Vert& v : verts)
        if (v.bone == m1911rows::kSlideBone) {
            sx[0] = std::min(sx[0], v.p[0]), sx[1] = std::max(sx[1], v.p[0]), sy[0] = std::min(sy[0], v.p[1]), sy[1] = std::max(sy[1], v.p[1]);
            sz[0] = std::min(sz[0], v.p[2]), sz[1] = std::max(sz[1], v.p[2]);
        }
    const float* port = m1911rows::kPort;
    Report("5", "the port on the slide's right behind its middle, nothing ahead of the muzzle", port[0] < 0 && port[0] > sx[0] && port[1] > sy[0] &&
           port[1] < sy[1] && port[2] > sz[0] && port[2] < (sz[0] + sz[1]) / 2 && front <= m1911rows::kMuzzle[2] + 0.0005f,
           "slide x %.4f..%.4f y %.4f..%.4f z %.4f..%.4f, port (%.4f %.4f %.4f)", sx[0], sx[1], sy[0], sy[1], sz[0], sz[1], port[0], port[1], port[2]);
    // 6: the depth pass's bones the colour's.
    const auto depth = Bones(dir + "\\mesh_10380_10380_bones.bin");
    if (depth.size() < 5) {
        Skip("6", "no depth pass dump (build\\m1911live\\mesh_10380_10380_*)");
    } else {
        // (Dumped a second apart, the arms moved between: each bone on its own pass's frame bone.)
        float most = 0;
        for (int k = 0; k < 5; ++k) {
            const M34 a = Relative(bones[m1911rows::kFrameBone], bones[k]), b = Relative(depth[m1911rows::kFrameBone], depth[k]);
            for (int i = 0; i < 12; ++i)
                most = std::max(most, std::fabs(a.m[i] - b.m[i]));
        }
        Report("6", "the depth pass's five bones on its frame bone 1 the colour pass's", most < 1e-3f, "most apart %.6f", most);
    }
}

// 7: the gloves' palms (13755/15051: the right on bone 37, the left on bone 1, the mod's points in their bind space, tools\allrec.ps1 -Palm's) on the
// frame through the recording.
void Palms(const std::string& dir) {
    const auto rec = ReadAll(dir + "\\reloadrec.bin");
    if (rec.size() < 32) {
        Skip("7", "no recording (build\\m1911live\\reloadrec.bin): the bench's allrec with the pistol drawn");
        return;
    }
    const float kR[3] = {-0.505f, 1.129f, 0.150f}, kL[3] = {0.537f, 1.098f, 0.207f};
    std::vector<std::pair<int, std::vector<M34>>> gun, glove;
    for (size_t pos = 0; pos + 32 <= rec.size();) {
        int32_t head[8];
        std::memcpy(head, &rec[pos], 32);
        pos += 32;
        const size_t bytes = static_cast<size_t>(head[7]) * 48;
        if (head[7] < 0 || pos + bytes > rec.size())
            break;
        std::vector<M34> b(head[7]);
        if (bytes)
            std::memcpy(b.data(), &rec[pos], bytes);
        if (head[0] == static_cast<int32_t>(m1911rows::kBody) && head[3] == 0)
            gun.emplace_back(head[6], std::move(b));
        else if (head[0] == 13755 && head[3] == 15051)
            glove.emplace_back(head[6], std::move(b));
        pos += bytes;
    }
    float most = 0;
    int n = 0;
    size_t g = 0;
    for (const auto& [ms, gl] : glove) {
        if (gun.empty() || gl.size() < 38)
            break;
        while (g + 1 < gun.size() && gun[g + 1].first <= ms)
            ++g;
        if (gun[g].second.size() <= static_cast<size_t>(m1911rows::kFrameBone))
            continue;
        const M34& frame = gun[g].second[m1911rows::kFrameBone];
        float w[3], r[3], l[3];
        Apply(gl[37], kR, w), Into(frame, w, r);
        Apply(gl[1], kL, w), Into(frame, w, l);
        most = std::max({most, Distance3(r, m1911rows::kRightPalm), Distance3(l, m1911rows::kLeftPalm)});
        ++n;
    }
    if (!n) {
        Skip("7", "the recording has no pistol and gloves drawn together");
        return;
    }
    Report("7", "the game's palms on it all through its recording within 2 mm of the row's", most < 0.002f, "%d samples, most apart %.2f mm", n, most * 1000.0);
}

// 8: its magazine and slide by hand (m1911rows.h kMag, handmag's raked well): the turn there and back, its places against the dump.
void ByHand(const std::string& dir) {
    const handmag::Gun& g = m1911rows::kMag;
    // The well's frame from a frame somewhere, and back: the same frame; its y the seat's line; the slide stop back on the frame where the mesh has it.
    const float frame[12] = {0.36f, -0.48f, 0.80f, 1.0f, 0.80f, 0.60f, 0.0f, 2.0f, -0.48f, 0.64f, 0.60f, 3.0f};
    float well[12], back[12], stop[3], ident[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, wellAxes[12], rock[12];
    handmag::WellPose(g, frame, well);
    handmag::FrameFromWell(g, well, back);
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::max(most, std::fabs(back[i] - frame[i]));
    handmag::WellPose(g, ident, wellAxes);
    handmag::OnFrame(g, g.release, stop);
    const float stopOnFrame[3] = {0.0144f, 0.030f, 0.080f};
    handmag::RockOnFrame(g, ident, rock);
    float rockOff = 0.0f;
    for (int i = 0; i < 12; ++i)
        rockOff = std::max(rockOff, std::fabs(rock[i] - ident[i]));
    const float rake = std::atan2(wellAxes[9], wellAxes[5]) * 57.29578f;
    Report("8", "the well's frame and back: the same frame; its y the magazine's line, 16 degrees forward at the top; the slide stop back where the mesh has it",
           most < 1e-6f && std::fabs(rake - m1911rows::kMagRake) < 0.05f && Distance3(stop, stopOnFrame) < 0.0005f && rockOff < 1e-6f,
           "back %.2g apart, the line %.2f degrees, the stop %.2f mm off, a still magazine still (%.2g)", most, rake, Distance3(stop, stopOnFrame) * 1000.0, rockOff);
    // A straight well (every other gun): untouched.
    handmag::Gun straight;
    float same[12];
    handmag::WellPose(straight, frame, same);
    Report("8", "a straight well's frame is the frame itself, bit for bit", std::memcmp(same, frame, sizeof(same)) == 0, "%s", "compared");
    const std::string skin = ReadText("src\\skin.cpp");
    Report("8", "skin.cpp: its row has its magazine by hand (kM1911Bones on m1911rows::kMag, its slide the lever)",
           skin.find("&kM1911Bones, m1911rows::kDepth") != std::string::npos && skin.find(".gun = &m1911rows::kMag") != std::string::npos &&
               skin.find(".lever = m1911rows::kSlideBone") != std::string::npos,
           "%s", "read");
    Report("8", "a button, nothing to knock it out, the slide stop a catch the slide locks on short of its travel",
           g.button && g.noKnock && g.boltCatch && g.leverLock > 0.0f && g.leverLock < g.leverTravel && g.mouth < 0.0f, "lock %.1f of %.1f mm, the mouth %.1f cm",
           g.leverLock * 1000.0, g.leverTravel * 1000.0, g.mouth * 100.0);

    // Against the dump: the seat's turn, the magazine on the well's frame, its own vertices' box.
    const std::string name = dir + "\\mesh_9828_0_";
    const auto vb = ReadAll(name + "vb0.bin"), ib = ReadAll(name + "ib.bin");
    const auto bones = Bones(name + "bones.bin");
    if (vb.empty() || ib.size() < m1911rows::kBody * 2u || bones.size() < 5) {
        Skip("8", "no live dump (build\\m1911live\\mesh_9828_0_*): the magazine's places unchecked");
        return;
    }
    const M34 seat = Relative(bones[m1911rows::kFrameBone], bones[m1911rows::kMagBone]);
    const float turn = std::atan2(seat.m[9], seat.m[5]);
    std::vector<bool> used(vb.size() / 48, false);
    for (unsigned i = 0; i < m1911rows::kBody; ++i) {
        uint16_t v;
        std::memcpy(&v, &ib[(m1911rows::kBodyStart + i) * 2], 2);
        if (v < used.size())
            used[v] = true;
    }
    float lo[3] = {1, 1, 1}, hi[3] = {-1, -1, -1}, rawLo[3] = {1, 1, 1}, rawHi[3] = {-1, -1, -1}, gripBottom = 1.0f;
    const float c = std::cos(m1911rows::kWellTurn), sn = std::sin(m1911rows::kWellTurn);
    std::vector<std::array<float, 3>> mag, grip;
    for (size_t v = 0; v < used.size(); ++v) {
        if (!used[v])
            continue;
        const uint8_t* at = &vb[v * 48];
        uint16_t h[3];
        std::memcpy(h, at, 6);
        const float p[3] = {Half(h[0]), Half(h[1]), Half(h[2])};
        int best = 0;
        for (int k = 1; k < 4; ++k)
            if (at[12 + k] > at[12 + best])
                best = k;
        const int bone = at[8 + best];
        if (bone != m1911rows::kMagBone && bone != m1911rows::kFrameBone)
            continue;
        float world[3], f[3];
        Apply(bones[bone], p, world);
        Into(bones[m1911rows::kFrameBone], world, f);
        const std::array<float, 3> w = {f[0], c * f[1] + sn * f[2], -sn * f[1] + c * f[2]};
        if (bone == m1911rows::kMagBone) {
            mag.push_back(w);
            for (int k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], w[k]), hi[k] = std::max(hi[k], w[k]), rawLo[k] = std::min(rawLo[k], p[k]), rawHi[k] = std::max(rawHi[k], p[k]);
        } else {
            grip.push_back(w);
        }
    }
    for (const auto& w : grip)
        if (std::fabs(w[0]) < 0.006f && w[2] > lo[2] - 0.002f && w[2] < hi[2] + 0.002f)
            gripBottom = std::min(gripBottom, w[1]);
    float topLo = 1.0f, topHi = -1.0f;
    for (const auto& w : mag)
        if (w[1] > hi[1] - 0.005f)
            topLo = std::min(topLo, w[2]), topHi = std::max(topHi, w[2]);
    const float top[3] = {0.0f, hi[1], 0.5f * (topLo + topHi)}, hook[3] = {0.0f, hi[1], topHi}, middle[3] = {0.0f, 0.5f * (lo[1] + hi[1]), 0.5f * (lo[2] + hi[2])};
    const float mouth = gripBottom - hi[1];
    Report("8", "the well's turn the seat's", std::fabs(turn - m1911rows::kWellTurn) < 0.0005f, "%.5f, the row %.5f", turn, m1911rows::kWellTurn);
    Report("8", "the magazine's top, front corner and middle on the well's frame, and where its top leaves the grip, as the row has them",
           Distance3(top, g.top) < 0.0005f && Distance3(hook, g.hook) < 0.0005f && Distance3(middle, m1911rows::kMagMiddle) < 0.0005f && std::fabs(mouth - g.mouth) < 0.0005f,
           "top %.2f, front %.2f, middle %.2f mm off; the mouth %.4f (the row %.4f)", Distance3(top, g.top) * 1000.0, Distance3(hook, g.hook) * 1000.0,
           Distance3(middle, m1911rows::kMagMiddle) * 1000.0, mouth, g.mouth);
    Report("8", "its own vertices' box as kM1911Bones has it", Distance3(rawLo, m1911rows::kMagBoxMin) < 0.0003f && Distance3(rawHi, m1911rows::kMagBoxMax) < 0.0003f,
           "%zu vertices, %.2f and %.2f mm off", mag.size(), Distance3(rawLo, m1911rows::kMagBoxMin) * 1000.0, Distance3(rawHi, m1911rows::kMagBoxMax) * 1000.0);
}

}  // namespace

void Sounds() {
    const std::string cuts = ReadText("tools\\gamesounds.cpp"), hands = ReadText("src\\hands.cpp");
    if (cuts.empty() || hands.empty()) {
        Skip("9", "the sources aren't here (run from the project's folder)");
        return;
    }
    int found = 0;
    std::string missing;
    for (const char* shape : {"m1911", "glock18", "mp443", "m9"})
        for (const char* part : {"mag_out", "mag_in", "bolt"}) {
            const std::string row = std::string("{\"") + part + "\", \"" + shape + "\", k";
            if (cuts.find(row) != std::string::npos)
                ++found;
            else
                missing += std::string(" ") + part + "_" + shape;
        }
    const bool waves = cuts.find("\"m1911/m1911_reload_long_wave\"") != std::string::npos && cuts.find("\"glock18/glock_18_reload_long_wave\"") != std::string::npos &&
                       cuts.find("\"mp443grach/mp443grach_reload_long_wave\"") != std::string::npos;
    const bool pistols = magsound::Pistol("m1911") && magsound::Pistol("m9") && magsound::Pistol("glock18") && magsound::Pistol("mp443") &&
                         !magsound::Pistol("m16a4") && !magsound::Pistol("ump45") && !magsound::Pistol(nullptr);
    const bool silent = hands.find("!std::strcmp(otherwise, \"lever\") && magsound::Pistol(shape)") != std::string::npos;
    Report("9", "the pistols' own sounds", found == 12 && waves && pistols && silent, "%d of 12 cuts%s; their own long reloads %s; pistols told %s; the pull %s", found,
           missing.empty() ? "" : (" missing:" + missing).c_str(), waves ? "named" : "NOT named", pistols ? "apart" : "WRONG",
           silent ? "silent, not the rifles' handle" : "NOT kept from the rifles' handle");
}

// 3x4 rigid poses (rows: x y z, the translation last in each).
void Mul34(const float* a, const float* b, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.0f);
}
void Inv34(const float* a, float* out) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = a[c * 4 + r];
        out[r * 4 + 3] = -(a[r] * a[3] + a[4 + r] * a[7] + a[8 + r] * a[11]);
    }
}

// 10: the hand fitted round its magazine (magposes/m1911.h, magfit grip from the game's empty reload): wired into kMag, and placed through the raked
// well where magfit had it on the frame: handmag's glove from the magazine's pose on the well's frame is the fit's glove from it on the gun's frame.
void FittedHand() {
    const handmag::Gun& g = m1911rows::kMag;
    const bool wired = g.hold == magposes::kM1911Hold && g.fingers == magposes::kM1911Fingers;
    const float frame[12] = {0.36f, -0.48f, 0.80f, 1.0f, 0.80f, 0.60f, 0.0f, 2.0f, -0.48f, 0.64f, 0.60f, 3.0f};
    float well[12], glove[12], holdInverse[12], want[12];
    handmag::WellPose(g, frame, well);
    handmag::GloveFor(g, well, glove, 0);
    Inv34(magposes::kM1911Hold, holdInverse);
    Mul34(frame, holdInverse, want);
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::max(most, std::fabs(glove[i] - want[i]));
    // A straight well's gun (wellTurn 0) keeps its hold as it is: the M1911's table on a copy with no rake.
    handmag::Gun straight = g;
    straight.wellTurn = 0.0f;
    float straightGlove[12];
    handmag::GloveFor(straight, frame, straightGlove, 0);
    float straightMost = 0.0f;
    for (int i = 0; i < 12; ++i)
        straightMost = std::max(straightMost, std::fabs(straightGlove[i] - want[i]));
    Report("10", "the hand fitted round its magazine, placed through the raked well", wired && most < 1e-4f && straightMost < 1e-4f,
           "%s; the glove off the fit's by %.4f mm through the well; a straight well's %.4f mm", wired ? "wired into kMag" : "NOT wired", most * 1000.0,
           straightMost * 1000.0);
}

// 11: its slide's travel from a recording of it fired (build\survey\M1911_fire.bin, the bench's allrec while firing): bone 4 on the frame bone goes
// back along z by kSlideTravel and nowhere else; the lock short of it.
void SlideTravel(const std::string& dir) {
    const auto rec = ReadAll(dir + "\\..\\survey\\M1911_fire.bin");
    if (rec.size() < 32) {
        Skip("11", "no recording of it fired (build\\survey\\M1911_fire.bin: the bench's allrec 6 with the M1911 firing)");
        return;
    }
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    int n = 0;
    for (size_t pos = 0; pos + 32 <= rec.size();) {
        int32_t head[8];
        std::memcpy(head, &rec[pos], 32);
        pos += 32;
        const size_t bytes = static_cast<size_t>(head[7]) * 48;
        if (head[7] < 0 || pos + bytes > rec.size())
            break;
        if (head[0] == static_cast<int32_t>(m1911rows::kBody) && head[3] == 0 && head[7] > m1911rows::kSlideBone) {
            std::vector<M34> b(head[7]);
            std::memcpy(b.data(), &rec[pos], bytes);
            float w[3] = {b[m1911rows::kSlideBone].m[3], b[m1911rows::kSlideBone].m[7], b[m1911rows::kSlideBone].m[11]}, on[3];
            Into(b[m1911rows::kFrameBone], w, on);
            for (int k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], on[k]), hi[k] = std::max(hi[k], on[k]);
            ++n;
        }
        pos += bytes;
    }
    if (!n) {
        Skip("11", "the recording has no M1911 drawn");
        return;
    }
    const float along = hi[2] - lo[2], off = std::max(hi[0] - lo[0], hi[1] - lo[1]);
    Report("11", "its slide's travel as it cycles when fired", std::fabs(along - m1911rows::kSlideTravel) < 0.0005f && off < 0.0002f &&
                                                                 m1911rows::kSlideLock < m1911rows::kSlideTravel,
           "%d frames: back %.1f mm along z (the row %.1f), %.2f mm across; locked at %.1f", n, along * 1000.0, m1911rows::kSlideTravel * 1000.0, off * 1000.0,
           m1911rows::kSlideLock * 1000.0);
}

// 12: the slide stop by B or the trigger (the owner, 2026-12-06): ready only with the slide open on its stop and a fresh magazine in (never with the
// empty one still in: B drops that); B's tap and the trigger's pull ask for it in input.cpp, ahead of the grenade, the magazine and the shot.
void SlideStop() {
    const handmag::Gun& g = m1911rows::kMag;
    const bool open = workhand::SlideStopReady(g.leverLock, g.boltCatch, true, false, false, true, 9);
    const bool notDry = !workhand::SlideStopReady(g.leverLock, g.boltCatch, false, false, false, true, 9);
    const bool emptyIn = !workhand::SlideStopReady(g.leverLock, g.boltCatch, true, false, false, true, 1);
    const bool magOut = !workhand::SlideStopReady(g.leverLock, g.boltCatch, true, false, true, true, 9);
    const bool fist = !workhand::SlideStopReady(g.leverLock, g.boltCatch, true, true, false, true, 9);
    const bool uncounted = !workhand::SlideStopReady(g.leverLock, g.boltCatch, true, false, false, false, 9);
    const bool rifle = !workhand::SlideStopReady(0.0f, true, true, false, false, true, 31);  // (an M16's catch: slapped, as before)
    const std::string input = ReadText("src\\input.cpp"), hands = ReadText("src\\hands.cpp");
    bool wired = true;
    if (!input.empty() && !hands.empty()) {
        const size_t b = input.find("if ((b.grenade || b.magazine) && hands::HeldSlideStopReady()) {"), grenade = input.find("    if (b.grenade)\r\n        g_grenadeTapWanted = true;");
        const size_t pull = input.find("hands::HeldSlideStop(2);"), blocked = input.find("const char* why = down ? FireBlocked() : nullptr;");
        wired = b != std::string::npos && grenade != std::string::npos && b < grenade && pull != std::string::npos && blocked != std::string::npos && pull < blocked &&
                hands.find("workhand::SlideStopReady(magGun->leverLock") != std::string::npos;
    }
    Report("12", "the slide stop by B or the trigger", open && notDry && emptyIn && magOut && fist && uncounted && rifle && wired,
           "open on its stop with a fresh magazine: %s; not dry %s, the empty magazine in %s, out %s, a fist on the slide %s, uncounted %s, a rifle %s; %s",
           open ? "drops" : "NOT", notDry ? "no" : "DROPS", emptyIn ? "no (B drops it)" : "DROPS", magOut ? "no" : "DROPS", fist ? "no" : "DROPS",
           uncounted ? "no" : "DROPS", rifle ? "no" : "DROPS", wired ? "B before the grenade, the pull before the dry gun's block" : "NOT wired");
}

// 12b: a rifle's locked bolt sent home by the trigger (#72; [together] trigger_bolt, off unless set): only with a catch to slap, run dry, a fresh
// magazine in and no fist on the handle; never a pistol (12 has it), never for B, and input.cpp asks before the dry gun's block.
void TriggerBolt() {
    using workhand::TriggerSendsBolt;
    const bool sends = TriggerSendsBolt(true, 0.0f, true, true, false, false, true, 31);
    const bool never = !TriggerSendsBolt(false, 0.0f, true, true, false, false, true, 31) && !TriggerSendsBolt(true, 0.0f, false, true, false, false, true, 31) &&
                       !TriggerSendsBolt(true, 0.0f, true, false, false, false, true, 31) && !TriggerSendsBolt(true, 0.0f, true, true, true, false, true, 31) &&
                       !TriggerSendsBolt(true, 0.0f, true, true, false, true, true, 31) && !TriggerSendsBolt(true, 0.0f, true, true, false, false, false, 31) &&
                       !TriggerSendsBolt(true, 0.0f, true, true, false, false, true, 1) &&
                       !TriggerSendsBolt(true, m1911rows::kMag.leverLock, true, true, false, false, true, 9);
    const std::string input = ReadText("src\\input.cpp"), hands = ReadText("src\\hands.cpp"), config = ReadText("src\\config.h");
    bool wired = true;
    if (!input.empty() && !hands.empty() && !config.empty()) {
        const size_t pull = input.find("hands::HeldTriggerBoltReady()"), blocked = input.find("const char* why = down ? FireBlocked() : nullptr;");
        wired = pull != std::string::npos && blocked != std::string::npos && pull < blocked && input.find("hands::HeldTriggerBoltReady()", pull + 1) == std::string::npos &&
                hands.find("if (ask == 2 && bolt)") != std::string::npos && config.find("togetherTriggerBolt = false;") != std::string::npos;
    }
    Report("12b", "a rifle's locked bolt sent home by the trigger", sends && never && wired, "set, dry, a fresh magazine: %s; the eight cases it mustn't: %s; %s",
           sends ? "home" : "NOT", never ? "none" : "SOME", wired ? "the trigger alone, before the dry gun's block, off unless set" : "NOT wired");
}

// ---- handmag driven frame by frame (13, 14): the gun's frame as hands.cpp has it, the module given it turned onto the well's frame (WellPose) ----
constexpr float kHeldFrame[12] = {0.36f, -0.48f, 0.80f, 1.0f, 0.80f, 0.60f, 0.0f, 2.0f, -0.48f, 0.64f, 0.60f, 3.0f};
constexpr float kFrameDt = 1.0f / 90.0f;

handmag::Frame HeldFrame(const float* glove, float squeeze) {
    handmag::Frame f;
    f.dt = kFrameDt;
    f.gun = &m1911rows::kMag;
    f.gunTracked = true;
    handmag::WellPose(m1911rows::kMag, kHeldFrame, f.gunPose);
    std::memcpy(f.glove, glove, sizeof(f.glove));
    f.left = true;
    f.spare = true;
    f.squeeze = squeeze;
    f.frontGrip[2] = 0.6f;  // (far ahead of the gun: nothing here is the front grip's)
    return f;
}

void ResetHeld() {
    handmag::Clear();
    const float none[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    handmag::Frame f = HeldFrame(none, 0.0f);
    f.gun = nullptr;
    handmag::Update(f);
}

// The glove as a fitted hold on the frame has it (hold: from the frame to the bind space), moved by this on the frame first.
void GloveOnFrame(const float* hold, const float* move, float* glove) {
    float inverse[12], moved[12];
    Inv34(hold, inverse);
    Mul34(move, inverse, moved);
    Mul34(kHeldFrame, moved, glove);
}

float Most12(const float* a, const float* b) {
    float most = 0.0f;
    for (int i = 0; i < 12; ++i)
        most = std::max(most, std::fabs(a[i] - b[i]));
    return most;
}

// 13: its slide racked overhand (magposes/m1911.h kM1911SlideHold: the train M9's S1 moved onto it), wired as kMag's lever hand; taken with the hand where
// the fit has it, then drawn back along the frame's z: the glove stays where the fit has it on the slide as drawn, the slide drawn back along the frame's z
// by leverBack (skin.cpp PullLever), not along the raked well's (16 degrees off: 12 mm off the slide over its travel), the fingers the fit's.
void SlideHand() {
    const handmag::Gun& g = m1911rows::kMag;
    const bool wired = g.leverHold == magposes::kM1911SlideHold && g.leverFingers == pistolposes::kSlide;
    ResetHeld();
    const float home[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float glove[12];
    GloveOnFrame(magposes::kM1911SlideHold, home, glove);
    handmag::Update(HeldFrame(glove, 0.0f));
    const handmag::Result took = handmag::Update(HeldFrame(glove, 1.0f));
    handmag::Result r;
    float most = 0.0f, back = 0.0f;
    bool fingers = true;
    for (int k = 1; k <= 12; ++k) {
        const float drawn[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -0.0035f * static_cast<float>(k)};
        GloveOnFrame(magposes::kM1911SlideHold, drawn, glove);
        r = handmag::Update(HeldFrame(glove, 1.0f));
        const float slide[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -r.leverBack};
        float want[12];
        GloveOnFrame(magposes::kM1911SlideHold, slide, want);
        most = std::max(most, Most12(r.glove, want));
        fingers = fingers && r.leverFingers == pistolposes::kSlide;
        back = r.leverBack;
    }
    Report("13", "its slide racked overhand: the fitted hand on the slide as it's drawn back along the frame", wired && took.leverTaken && back > 0.03f && most < 1e-4f && fingers,
           "%s; %s; drawn back %.1f mm; the glove off the fit's on the drawn slide by %.4f mm at most; the fingers %s", wired ? "wired into kMag" : "NOT wired",
           took.leverTaken ? "taken" : "NOT taken", back * 1000.0, most * 1000.0, fingers ? "the fit's" : "NOT the fit's");
    ResetHeld();
}

// 14: its seated magazine taken by its floorplate (magposes/m1911.h kM1911PinchHold): taken with the hand where the pinch has it (under the grip, its
// middle 15 cm from the magazine's), then drawn down the well: the pinch drawn on the magazine as it slides (the glove on it as the fit has it on the
// frame), the pinch's fingers; its top out of the well, it comes out without a jump and the fingers go over to the carry's (G2) within kPinchHandover.
void FloorplatePinch() {
    const handmag::Gun& g = m1911rows::kMag;
    const bool wired = g.seatedHold == magposes::kM1911PinchHold && g.seatedFingers == magposes::kM1911PinchFingers && g.hold == magposes::kM1911Hold;
    ResetHeld();
    float pinchWell[12], pinchInverse[12];
    handmag::WellPose(g, magposes::kM1911PinchHold, pinchWell);
    Inv34(pinchWell, pinchInverse);
    const float home[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    float glove[12];
    GloveOnFrame(magposes::kM1911PinchHold, home, glove);
    handmag::Update(HeldFrame(glove, 0.0f));
    const handmag::Result took = handmag::Update(HeldFrame(glove, 1.0f));
    // Down the well's line (on the frame: (0, -cos, -sin) of the turn).
    const float c = std::cos(g.wellTurn), s = std::sin(g.wellTurn);
    float most = 0.0f, jump = 0.0f, lastMag[12] = {};
    bool sliding = false, pinchFingers = true, out = false, handedOver = false, between = true;
    int slid = 0, afterOut = 0;
    for (int k = 1; k <= 60 && !handedOver; ++k) {
        const float d = std::min(0.004f * static_cast<float>(k), 0.16f);
        const float down[12] = {1, 0, 0, 0, 0, 1, 0, -c * d, 0, 0, 1, -s * d};
        GloveOnFrame(magposes::kM1911PinchHold, down, glove);
        const handmag::Result r = handmag::Update(HeldFrame(glove, 1.0f));
        if (!out && r.hideSeated && r.holding && !r.pulledOut) {
            sliding = true;
            ++slid;
            float magInverse[12], inMag[12];
            Inv34(r.magPose, magInverse);
            Mul34(magInverse, r.glove, inMag);
            most = std::max(most, Most12(inMag, pinchInverse));
            pinchFingers = pinchFingers && r.leverFingers == magposes::kM1911PinchFingers;
            std::memcpy(lastMag, r.magPose, sizeof(lastMag));
        } else if (r.pulledOut) {
            out = true;
            jump = std::sqrt((r.magPose[3] - lastMag[3]) * (r.magPose[3] - lastMag[3]) + (r.magPose[7] - lastMag[7]) * (r.magPose[7] - lastMag[7]) +
                             (r.magPose[11] - lastMag[11]) * (r.magPose[11] - lastMag[11]));
        } else if (out) {
            ++afterOut;
            if (r.leverFingers == nullptr && r.holding)
                handedOver = true;
            else if (r.leverFingers == magposes::kM1911PinchFingers || r.leverFingers == magposes::kM1911Fingers)
                between = false;  // (the hand-over's table is drawn between the two, never either outright while it lasts)
        }
    }
    const int most0 = static_cast<int>(std::ceil(0.15f / kFrameDt)) + 1;
    Report("14", "its seated magazine pinched out by its floorplate, then into the carry",
           wired && took.grabbed && sliding && most < 1e-4f && pinchFingers && out && jump < 0.01f && handedOver && between && afterOut <= most0,
           "%s; %s; %d frames sliding, the glove off the pinch on it by %.4f mm, the fingers %s; %s, %.1f mm from the last frame; the carry's fingers %d frames after",
           wired ? "wired into kMag" : "NOT wired", took.grabbed ? "taken" : "NOT taken", slid, most * 1000.0, pinchFingers ? "the pinch's" : "NOT the pinch's",
           out ? "out" : "NEVER out", jump * 1000.0, handedOver ? afterOut : -1);
    ResetHeld();
}

// 16 (#90): a hand cupping the pistol's grip is the other hand's front grip, never the seated magazine's take: the floorplate pinch's hand moved 4 cm
// and 6 cm up the frame, onto the grip, squeezed, takes nothing (freehands test 16's left on the game's own hold took the seated magazine at every
// squeeze but the first); 1 cm up, still under the grip's end, it takes it, as 14's from below.
void CupNotMagazine() {
    const handmag::Gun& g = m1911rows::kMag;
    bool upTaken[2] = {}, lowTaken = false;
    const float ups[2] = {0.04f, 0.06f};
    for (int k = 0; k < 2; ++k) {
        ResetHeld();
        const float up[12] = {1, 0, 0, 0, 0, 1, 0, ups[k], 0, 0, 1, 0};
        float glove[12];
        GloveOnFrame(magposes::kM1911PinchHold, up, glove);
        handmag::Update(HeldFrame(glove, 0.0f));
        upTaken[k] = handmag::Update(HeldFrame(glove, 1.0f)).grabbed;
    }
    ResetHeld();
    const float low[12] = {1, 0, 0, 0, 0, 1, 0, 0.01f, 0, 0, 1, 0};
    float glove[12];
    GloveOnFrame(magposes::kM1911PinchHold, low, glove);
    handmag::Update(HeldFrame(glove, 0.0f));
    lowTaken = handmag::Update(HeldFrame(glove, 1.0f)).grabbed;
    Report("16", "a hand cupping the grip doesn't take the seated magazine; one under its end does", g.seatedHold && !upTaken[0] && !upTaken[1] && lowTaken,
           "4 cm up the grip: %s; 6 cm: %s; 1 cm: %s", upTaken[0] ? "TAKEN" : "nothing", upTaken[1] ? "TAKEN" : "nothing", lowTaken ? "taken" : "NOT taken");
    ResetHeld();
}

// 15: the train M9's own hands (the owner, 2026-12-06: "the same finger positions as the m9"): the slide's, the flat base's and the push's fingers are
// pistolposes.h's own tables; the carry's is kCarryG2 with only the thumb, the index and the middle finger opened (the ring's and the little finger's
// bones the M9's to the bit, the wrist and palm too). A fresh one caught at the well's mouth and flown home: the hand goes over from the carry to the
// flat base and ends on the push, as the M9's does, its fingers the M9's push at the seat and its glove where the push has it on the seated magazine.
void M9Hands() {
    const handmag::Gun& g = m1911rows::kMag;
    const bool tables = g.leverFingers == pistolposes::kSlide && g.flatFingers == pistolposes::kFlat && g.pushFingers == pistolposes::kSeated &&
                        g.flatHold == magposes::kM1911FlatHold && g.pushHold == magposes::kM1911PushHold;
    // handpose.cpp's bones: 0 the wrist, 1 the palm; which finger each other bone is, by where the carry's differ from the M9's.
    int same = 0, differ = 0;
    for (int b = 0; b < 23; ++b) {
        bool equal = true;
        for (int i = 0; i < 12; ++i)
            equal = equal && std::fabs(magposes::kM1911Fingers[b][i] - pistolposes::kCarryG2[b][i]) < 2e-5f;
        (equal ? same : differ) += 1;
    }
    // The fly: a fresh one in the hand with the well empty, its top put at the mouth.
    ResetHeld();
    float carry[12], carryInverse[12], glove[12], wellPose[12];
    handmag::HoldFor(g, carry, 0);
    Inv34(carry, carryInverse);
    handmag::WellPose(g, kHeldFrame, wellPose);
    const float atMouth[12] = {1, 0, 0, 0, 0, 1, 0, g.mouth + 0.01f, 0, 0, 1, 0};
    float mag[12];
    Mul34(wellPose, atMouth, mag);
    Mul34(mag, carryInverse, glove);
    handmag::Frame f = HeldFrame(glove, 0.0f);
    f.wellEmpty = true;
    handmag::Update(f);
    f.squeeze = 1.0f;
    f.shoulder = true;
    const handmag::Result took = handmag::Update(f);
    f.shoulder = false;
    bool caught = false, seated = false, wentFlat = false;
    float endGlove = 1.0f, endFingers = 1.0f;
    for (int k = 0; k < 80 && !seated; ++k) {
        const handmag::Result r = handmag::Update(f);
        caught = caught || r.caught;
        if (caught && r.leverFingers) {
            // On the way: nearer the flat base's fingers than the carry's at some frame.
            float toFlat = 0.0f, toCarry = 0.0f;
            for (int b = 0; b < 23; ++b)
                for (int i = 0; i < 12; ++i)
                    toFlat += std::fabs(r.leverFingers[b][i] - pistolposes::kFlat[b][i]), toCarry += std::fabs(r.leverFingers[b][i] - magposes::kM1911Fingers[b][i]);
            wentFlat = wentFlat || toFlat < toCarry;
        }
        if (r.seated) {
            seated = true;
            float push[12], pushInverse[12], want[12];
            handmag::TableHoldFor(g, g.pushHold, push, 0);
            Inv34(push, pushInverse);
            Mul34(wellPose, pushInverse, want);
            endGlove = Most12(r.glove, want);
            endFingers = 0.0f;
            if (r.leverFingers)
                for (int b = 0; b < 23; ++b)
                    endFingers = std::max(endFingers, Most12(r.leverFingers[b], pistolposes::kSeated[b]));
            else
                endFingers = 1.0f;
        }
    }
    Report("15", "the train M9's own hands: its tables, and a fresh one pushed in by the flat base and the push",
           tables && differ <= 9 && same >= 14 && took.took && caught && wentFlat && seated && endGlove < 1e-4f && endFingers < 1e-4f,
           "%s; the carry %d bones the M9's, %d opened; %s, %s, %s, %s; at the seat the glove %.4f mm off the push's, the fingers %.5f off the M9's push",
           tables ? "the M9's tables wired" : "NOT the M9's tables", same, differ, took.took ? "taken" : "NOT taken", caught ? "caught" : "NOT caught",
           wentFlat ? "over to the flat base" : "NEVER the flat base", seated ? "seated" : "NOT seated", endGlove * 1000.0, endFingers);
    ResetHeld();
}

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "build\\m1911live";
    Tables();
    Dumps(dir);
    Palms(dir);
    ByHand(dir);
    Sounds();
    FittedHand();
    SlideTravel(dir);
    SlideStop();
    TriggerBolt();
    SlideHand();
    FloorplatePinch();
    CupNotMagazine();
    M9Hands();
    std::printf("%d of %d checks failed, %d skipped\n", g_failed, g_counted, g_skipped);
    return g_failed;
}
