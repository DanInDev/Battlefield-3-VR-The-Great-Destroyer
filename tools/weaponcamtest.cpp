// The weapon camera's check in together mode (src/weaponcam.h, issue #32), without the game: what [aim] game_camera holds against the render
// camera, and when camera.cpp says it. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the verdict: nothing read, not a camera (a w lane, a row not unit length, NaN), no render camera to compare, the same camera, one 0.6 m
//      away and turned 20 degrees (near), one 5 m away or turned 90 degrees (far), the bounds to the hundredth
//   2  when it's said: the first reading, a change, the same one again only after 30 s, the clock going back
//   3  camera.cpp: the check only in together mode, read only (no write, no watch of the weapon camera from it)
// Usage: weaponcamtest (from the project's folder, for 3)

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/weaponcam.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

// A camera at a place, turned yaw degrees about up (forward +z at 0).
void Camera(float* m, float x, float y, float z, float yawDegrees) {
    const float a = yawDegrees / 57.2957795f, c = std::cos(a), s = std::sin(a);
    const float rows[16] = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, x, y, z, 1};
    std::memcpy(m, rows, sizeof(rows));
}

using weaponcam::Verdict;

void Verdicts() {
    printf("1  the verdict\n");
    float render[16], weapon[16];
    Camera(render, 10.0f, 2.0f, -4.0f, 30.0f);
    Check(weaponcam::Compare(nullptr, render).verdict == Verdict::kNoChain, "nothing read: doesn't resolve");
    Camera(weapon, 10.0f, 2.0f, -4.0f, 30.0f);
    float bad[16];
    std::memcpy(bad, weapon, sizeof(bad));
    bad[3] = 0.5f;
    const bool wLane = weaponcam::Compare(bad, render).verdict == Verdict::kNotCamera;
    std::memcpy(bad, weapon, sizeof(bad));
    bad[0] = 2.0f;
    const bool longRow = weaponcam::Compare(bad, render).verdict == Verdict::kNotCamera;
    std::memcpy(bad, weapon, sizeof(bad));
    bad[9] = std::nanf("");
    const bool nan = weaponcam::Compare(bad, render).verdict == Verdict::kNotCamera;
    float zeros[16] = {};
    Check(wLane && longRow && nan && weaponcam::Compare(zeros, render).verdict == Verdict::kNotCamera, "a w lane, a row of length 2, a NaN, all zeros: no camera");
    Check(weaponcam::Compare(weapon, nullptr).verdict == Verdict::kNoRender && weaponcam::Compare(weapon, zeros).verdict == Verdict::kNoRender,
          "a camera, the render camera not read or not a camera: nothing to compare");
    const weaponcam::Seen same = weaponcam::Compare(weapon, render);
    Check(same.verdict == Verdict::kNear && same.metres < 1e-4f && same.degrees < 0.1f, "the same camera: near, %.3f m, %.2f degrees", same.metres, same.degrees);
    Camera(weapon, 10.6f, 2.0f, -4.0f, 50.0f);
    const weaponcam::Seen close = weaponcam::Compare(weapon, render);
    Check(close.verdict == Verdict::kNear && std::fabs(close.metres - 0.6f) < 0.01f && std::fabs(close.degrees - 20.0f) < 0.1f, "0.6 m and 20 degrees off: near (%.2f m, %.1f)",
          close.metres, close.degrees);
    Camera(weapon, 15.0f, 2.0f, -4.0f, 30.0f);
    const weaponcam::Seen away = weaponcam::Compare(weapon, render);
    Camera(weapon, 10.0f, 2.0f, -4.0f, 120.0f);
    const weaponcam::Seen turned = weaponcam::Compare(weapon, render);
    Check(away.verdict == Verdict::kFar && std::fabs(away.metres - 5.0f) < 0.01f && turned.verdict == Verdict::kFar && std::fabs(turned.degrees - 90.0f) < 0.1f,
          "5 m away: far (%.2f m); turned 90 degrees: far (%.1f)", away.metres, turned.degrees);
    Camera(weapon, 10.99f, 2.0f, -4.0f, 30.0f);
    const bool inM = weaponcam::Compare(weapon, render).verdict == Verdict::kNear;
    Camera(weapon, 11.01f, 2.0f, -4.0f, 30.0f);
    const bool outM = weaponcam::Compare(weapon, render).verdict == Verdict::kFar;
    Camera(weapon, 10.0f, 2.0f, -4.0f, 59.9f);
    const bool inD = weaponcam::Compare(weapon, render).verdict == Verdict::kNear;
    Camera(weapon, 10.0f, 2.0f, -4.0f, 60.1f);
    const bool outD = weaponcam::Compare(weapon, render).verdict == Verdict::kFar;
    Check(inM && outM && inD && outD, "the bounds: 0.99 m near, 1.01 far; 29.9 degrees near, 30.1 far");
    int worded = 0;
    for (Verdict v : {Verdict::kNoChain, Verdict::kNotCamera, Verdict::kNoRender, Verdict::kNear, Verdict::kFar})
        worded += std::strlen(weaponcam::Words(v)) > 10 && std::strcmp(weaponcam::Words(v), "?") != 0;
    Check(worded == 5, "each verdict has its words");
    std::memcpy(bad, weapon, sizeof(bad));
    bad[7] = 0.055f;  // (as the bench's render camera was for a moment at a death: its w lanes 0.055 1.021 -0.219)
    float longRows[16];
    std::memcpy(longRows, weapon, sizeof(longRows));
    longRows[4] = 3.0f;
    Check(std::strcmp(weaponcam::WhyNotCamera(bad), "a w lane not 0") == 0 && std::strcmp(weaponcam::WhyNotCamera(longRows), "a row not unit length") == 0 &&
              weaponcam::WhyNotCamera(weapon)[0] == 0,
          "why not a camera: a w lane, a row's length; a camera: nothing");
}

void When() {
    printf("2  when it's said\n");
    weaponcam::Say s;
    const bool first = weaponcam::Due(s, Verdict::kNoChain, 1000);
    int again = 0;
    for (unsigned long long t = 2000; t < 31000; t += 1000)
        again += weaponcam::Due(s, Verdict::kNoChain, t);
    const bool after = weaponcam::Due(s, Verdict::kNoChain, 31000);
    Check(first && again == 0 && after, "the first reading, then the same nothing for 30 s, then again (%d between)", again);
    const bool change = weaponcam::Due(s, Verdict::kNear, 32000);
    const bool sameSoon = weaponcam::Due(s, Verdict::kNear, 33000);
    const bool back = weaponcam::Due(s, Verdict::kNoChain, 34000);
    Check(change && !sameSoon && back, "a change said at once, the same a second later not, a change back at once");
    const bool clock = weaponcam::Due(s, Verdict::kNoChain, 100);
    Check(clock, "the clock gone back: said (and counted from there)");
}

std::string ReadSource(const char* path) {
    std::string s;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return s;
    char buffer[65536];
    for (size_t n; (n = fread(buffer, 1, sizeof(buffer), f)) > 0;)
        s.append(buffer, n);
    fclose(f);
    return s;
}

void Wiring() {
    printf("3  camera.cpp\n");
    const std::string src = ReadSource("src/camera.cpp");
    const size_t from = src.find("void CheckWeaponCamera(ULONGLONG now) {"), to = src.find("void Probe() {", from);
    const std::string body = from != std::string::npos && to != std::string::npos ? src.substr(from, to - from) : "";
    const bool together = src.find("    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether)\r\n        CheckWeaponCamera(now);") != std::string::npos ||
                          src.find("    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether)\n        CheckWeaponCamera(now);") != std::string::npos;
    const bool readOnly = !body.empty() && body.find("SafeRead(address, weapon") != std::string::npos && body.find("Write") == std::string::npos &&
                          body.find("memcpy(reinterpret_cast") == std::string::npos && body.find("Watch") == std::string::npos;
    Check(!src.empty() && together && readOnly, "read %d; called only in together mode %d; reads, writes and watches nothing %d", !src.empty(), together, readOnly);
}

}  // namespace

int main() {
    Verdicts();
    When();
    Wiring();
    printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
