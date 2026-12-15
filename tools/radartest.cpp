// The wrist minimap the mod draws itself (src/radar.h, issue #89) without the game. Each check prints PASS or FAIL; the exit code is the number
// failed.
//   1  the teammates' line: "S,10.5,-3_T,-40,2" read as a squad mate and a teammate; "-" none; a wrong kind, a missing number, a stray
//      character refused; past kMostMates left out; the request's tail (" HTTP/1.1") closes it; percent-encoded commas
//   2  the frame: the head's back and right rows flattened into the heading and its right (looking along -z: ahead (0, -1), right (1, 0)); a
//      rolled head's right still square to the heading; looking straight down keeps none (ok false)
//   3  the picture's places: a point 40 m ahead is straight up at half the radius, 40 m to the right straight right, behind straight down; the same
//      points turned with the player (facing +x, what was to the right is now ahead); past 80 m pinned inside the rim in the right direction
//   4  the painting: see-through outside the disc, the disc dark inside; a squad mate 40 m ahead green at its spot, a teammate to the right blue;
//      the player's arrow pale at the middle; flag A of the other side orange at its spot (its letter's stroke), our own blue; an M-COM marked;
//      an objective 500 m away pinned at the rim, still drawn
// Usage: radartest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/radar.h"

namespace {

int g_counted = 0, g_failed = 0;

void Check(bool ok, const char* what, ...) {
    ++g_counted;
    if (!ok)
        ++g_failed;
    char text[400];
    va_list args;
    va_start(args, what);
    std::vsnprintf(text, sizeof(text), what, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
}

bool Near(float a, float b, float tolerance) { return std::fabs(a - b) <= tolerance; }

void Line() {
    printf("1  the teammates' line\n");
    radar::Mates m;
    Check(radar::ParseMates("S,10.5,-3_T,-40,2 HTTP/1.1", m) && m.count == 2 && m.item[0].kind == 'S' && Near(m.item[0].x, 10.5f, 1e-4f) &&
              Near(m.item[0].z, -3.0f, 1e-4f) && m.item[1].kind == 'T' && Near(m.item[1].x, -40.0f, 1e-4f) && Near(m.item[1].z, 2.0f, 1e-4f),
          "\"S,10.5,-3_T,-40,2\": a squad mate at (10.5, -3), a teammate at (-40, 2) (%d read)", m.count);
    Check(radar::ParseMates("S%2C-170%2C-481_T%2c-237%2C-469 HTTP/1.1", m) && m.count == 2 && m.item[0].kind == 'S' && Near(m.item[0].x, -170.0f, 1e-4f) &&
              Near(m.item[1].z, -469.0f, 1e-4f),
          "as VU sends it, the commas percent-encoded (\"S%%2C-170%%2C-481_...\", the bench 2026-12-15): read the same");
    Check(radar::ParseMates("- HTTP/1.1", m) && m.count == 0, "\"-\": nobody");
    Check(!radar::ParseMates("X,1,2", m) && !radar::ParseMates("S,1", m) && !radar::ParseMates("S,1,2x", m) && !radar::ParseMates("S,,2", m),
          "a wrong kind, a missing number, a stray character, an empty number: refused");
    char longLine[2048] = "";
    for (int i = 0; i < radar::kMostMates + 5; ++i)
        std::snprintf(longLine + std::strlen(longLine), sizeof(longLine) - std::strlen(longLine), "%sT,%d,0", i ? "_" : "", i);
    Check(radar::ParseMates(longLine, m) && m.count == radar::kMostMates, "%d teammates: the first %d kept", radar::kMostMates + 5, m.count);
}

void Frames() {
    printf("2  the frame\n");
    const float eye[3] = {5.0f, 30.0f, -7.0f};
    const float right[3] = {1.0f, 0.0f, 0.0f};
    const float back[3] = {0.0f, 0.0f, 1.0f};
    const radar::Frame f = radar::FrameFrom(eye, right, back);
    Check(f.ok && Near(f.x, 5.0f, 1e-5f) && Near(f.z, -7.0f, 1e-5f) && Near(f.aheadX, 0.0f, 1e-5f) && Near(f.aheadZ, -1.0f, 1e-5f) &&
              Near(f.rightX, 1.0f, 1e-5f) && Near(f.rightZ, 0.0f, 1e-5f),
          "looking along -z: at (5, -7), ahead (%.2f, %.2f), right (%.2f, %.2f)", f.aheadX, f.aheadZ, f.rightX, f.rightZ);
    const float tilted[3] = {0.0f, 0.6f, 0.8f};  // the head 37 degrees down: still ahead along -z
    const radar::Frame t = radar::FrameFrom(eye, right, tilted);
    Check(t.ok && Near(t.aheadZ, -1.0f, 1e-5f), "the head tipped down: the heading unchanged (%.2f, %.2f)", t.aheadX, t.aheadZ);
    const float rolled[3] = {0.8f, 0.6f, 0.0f};  // rolled 37 degrees: the right tips up
    const radar::Frame r = radar::FrameFrom(eye, rolled, back);
    Check(r.ok && Near(r.rightX, 1.0f, 1e-5f) && Near(r.rightZ, 0.0f, 1e-5f), "the head rolled: the right still (%.2f, %.2f)", r.rightX, r.rightZ);
    const float down[3] = {0.0f, 1.0f, 0.02f};
    Check(!radar::FrameFrom(eye, right, down).ok, "looking straight down: no heading (the caller keeps the last)");
}

void Places() {
    printf("3  the picture's places\n");
    const float eye[3] = {0.0f, 0.0f, 0.0f};
    const float rightX[3] = {1.0f, 0.0f, 0.0f};
    const float alongMinusZ[3] = {0.0f, 0.0f, 1.0f};
    const radar::Frame f = radar::FrameFrom(eye, rightX, alongMinusZ);
    const float c = radar::kSize * 0.5f, half = radar::kRadius * 0.5f;
    radar::Spot s = radar::ToPicture(f, 0.0f, -40.0f);
    Check(Near(s.px, c, 0.01f) && Near(s.py, c - half, 0.01f) && !s.pinned, "40 m ahead: straight up at half the radius (%.1f, %.1f)", s.px, s.py);
    s = radar::ToPicture(f, 40.0f, 0.0f);
    Check(Near(s.px, c + half, 0.01f) && Near(s.py, c, 0.01f), "40 m to the right (+x): straight right (%.1f, %.1f)", s.px, s.py);
    s = radar::ToPicture(f, 0.0f, 40.0f);
    Check(Near(s.px, c, 0.01f) && Near(s.py, c + half, 0.01f), "40 m behind: straight down (%.1f, %.1f)", s.px, s.py);
    const float rightZ[3] = {0.0f, 0.0f, 1.0f};
    const float alongPlusX[3] = {-1.0f, 0.0f, 0.0f};  // facing +x, the right +z (a y-up right-handed world: the head's own rows say which)
    const radar::Frame g = radar::FrameFrom(eye, rightZ, alongPlusX);
    s = radar::ToPicture(g, 40.0f, 0.0f);
    Check(Near(s.px, c, 0.01f) && Near(s.py, c - half, 0.01f), "turned to face +x: the point at +x now straight up (%.1f, %.1f)", s.px, s.py);
    s = radar::ToPicture(g, 0.0f, 40.0f);
    Check(Near(s.px, c + half, 0.01f) && Near(s.py, c, 0.01f), "facing +x, +z is to the right (%.1f, %.1f)", s.px, s.py);
    s = radar::ToPicture(f, 300.0f, -300.0f);
    const float r = std::sqrt((s.px - c) * (s.px - c) + (s.py - c) * (s.py - c));
    Check(s.pinned && Near(r, radar::kPinned, 0.01f) && s.px > c && s.py < c && Near(s.px - c, c - s.py, 0.01f),
          "424 m ahead-right: pinned %.1f px out (inside the rim), up and right at 45 degrees", r);
}

const unsigned char* At(const std::vector<unsigned char>& rgba, float x, float y) {
    return &rgba[(static_cast<size_t>(static_cast<int>(y)) * radar::kSize + static_cast<int>(x)) * 4];
}

bool InkIs(const unsigned char* p, const unsigned char* ink, int tolerance) {
    return std::abs(p[0] - ink[0]) <= tolerance && std::abs(p[1] - ink[1]) <= tolerance && std::abs(p[2] - ink[2]) <= tolerance && p[3] > 240;
}

void Painting() {
    printf("4  the painting\n");
    const float eye[3] = {0.0f, 0.0f, 0.0f};
    const float right[3] = {1.0f, 0.0f, 0.0f};
    const float back[3] = {0.0f, 0.0f, 1.0f};
    const radar::Frame f = radar::FrameFrom(eye, right, back);
    radar::Mates mates;
    radar::ParseMates("S,0,-40_T,40,0", mates);
    objmarks::Round round;
    round.myTeam = 1;
    round.count = 4;
    round.item[0] = {'F', 'A', 2, 'c', {-40.0f, 0.0f, 0.0f}};
    round.item[1] = {'F', 'B', 1, 'c', {0.0f, 0.0f, 40.0f}};
    round.item[2] = {'M', '-', 2, 'n', {-28.0f, 0.0f, -28.0f}};
    round.item[3] = {'F', 'C', 0, 'n', {0.0f, 0.0f, -500.0f}};
    std::vector<unsigned char> rgba;
    radar::Paint(f, &round, &mates, rgba);
    Check(rgba.size() == static_cast<size_t>(radar::kSize) * radar::kSize * 4, "%dx%d RGBA", radar::kSize, radar::kSize);
    Check(At(rgba, 1, 1)[3] == 0 && At(rgba, radar::kSize - 2, radar::kSize - 2)[3] == 0, "the corners see-through");
    const float c = radar::kSize * 0.5f, half = radar::kRadius * 0.5f;
    const unsigned char* disc = At(rgba, c + 30, c + 70);
    Check(disc[3] == radar::kDisc[3] && disc[0] == radar::kDisc[0], "the disc dark inside (%d %d %d %d)", disc[0], disc[1], disc[2], disc[3]);
    const unsigned char* rim = At(rgba, c + radar::kRadius + radar::kRimWidth * 0.5f, c);
    Check(rim[3] > 240 && rim[1] > 120, "the rim lit (%d %d %d %d)", rim[0], rim[1], rim[2], rim[3]);
    Check(InkIs(At(rgba, c, c - half), radar::kSquad, 2), "the squad mate 40 m ahead: green at its spot");
    Check(InkIs(At(rgba, c + half, c), radar::kTeam, 2), "the teammate 40 m to the right: blue at its spot");
    Check(InkIs(At(rgba, c, c - 4), radar::kSelf, 3), "the player's arrow at the middle");
    // Flag A (the other side's) 40 m to the left: its letter's left leg crosses the cell's middle row near its left quarter.
    const float ax = c - half, ay = c;
    bool orange = false, blue = false;
    for (int y = static_cast<int>(ay - radar::kLetterH * 0.5f); y < ay + radar::kLetterH * 0.5f; ++y)
        for (int x = static_cast<int>(ax - radar::kLetterW * 0.5f); x < ax + radar::kLetterW * 0.5f; ++x)
            orange |= InkIs(At(rgba, static_cast<float>(x), static_cast<float>(y)), objmarks::kInkTheirs, 3);
    const float bx = c, by = c + half;
    for (int y = static_cast<int>(by - radar::kLetterH * 0.5f); y < by + radar::kLetterH * 0.5f; ++y)
        for (int x = static_cast<int>(bx - radar::kLetterW * 0.5f); x < bx + radar::kLetterW * 0.5f; ++x)
            blue |= InkIs(At(rgba, static_cast<float>(x), static_cast<float>(y)), objmarks::kInkOurs, 3);
    Check(orange, "flag A of the other side 40 m to the left: its letter orange");
    Check(blue, "flag B, ours, 40 m behind: its letter blue");
    const radar::Spot m = radar::ToPicture(f, -28.0f, -28.0f);
    Check(InkIs(At(rgba, m.px, m.py), objmarks::kInkTheirs, 3), "the other side's M-COM ahead-left: its diamond's middle orange");
    const radar::Spot far = radar::ToPicture(f, 0.0f, -500.0f);
    bool white = false;
    for (int y = static_cast<int>(far.py - radar::kLetterH * 0.5f); y < far.py + radar::kLetterH * 0.5f; ++y)
        for (int x = static_cast<int>(far.px - radar::kLetterW * 0.5f); x < far.px + radar::kLetterW * 0.5f; ++x)
            white |= InkIs(At(rgba, static_cast<float>(x), static_cast<float>(y)), objmarks::kInkNobody, 3);
    Check(far.pinned && white, "flag C, nobody's, 500 m ahead: pinned at the rim (y %.0f), its letter drawn", far.py);
    // Nothing known: the disc and the arrow alone.
    radar::Paint(f, nullptr, nullptr, rgba);
    Check(InkIs(At(rgba, c, c - 4), radar::kSelf, 3) && At(rgba, c, c - 40)[1] == radar::kDisc[1], "no round, no mates: the disc and the arrow alone");
}

}  // namespace

int main() {
    Line();
    Frames();
    Places();
    Painting();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
