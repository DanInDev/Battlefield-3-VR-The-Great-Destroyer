// In a scene his own neck stays behind him (src/sceneneck.h with src/viewturn.h MakeLevel, header only, as camera.cpp, headmove.cpp and skin.cpp run them with
// weapon.txt "sceneneck 1", the default), without the game. Each check prints PASS, FAIL or SKIP; the exit code is the number failed.
//   h1  the word: 1 with no line and no file, 0, 1, 2, its line alone taken out of the text
//   s1  the rope down the building, the game's own camera of it, 72 pictures a second: before, seconds on end with his neck straight before his eyes and half a turn's jump at the
//       bottom; now behind him within a second of the turn over the edge, no step over 4 degrees a picture anywhere the camera itself has none
//   s2  every camera upright, or steep with the neck behind: not a bit of its level way changed; nor with no body of his in the scene
//   s3  the head's way: taken off on the rope in a quarter of a second, given back after; elsewhere as it was, but for more than 4 cm towards his neck; "2" everywhere
//   s5  the rope at 30, 45, 90 and 144 pictures a second: behind him as soon and turned no faster
//   s6  the scene over with the head 15 cm into his neck, play's builds after it: what was held back given back with no step over 1 cm ("2": 1.3); towards his neck no hard stop
//   s4  what's drawn of him then: runs of whole triangles inside their draws, in order; no other draw
//   w1  the wiring (SKIP without src beside)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

namespace logx {
std::vector<std::string> g_lines;
void Write(const char* fmt, ...) {
    char text[2048];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    g_lines.push_back(text);
}
}  // namespace logx

#include "../src/sceneneckrun.h"
#include "../src/viewturn.h"
#include "sceneneck_rope.inc"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
std::string F(const char* f, ...) {
    char text[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    return text;
}
void Check(const char* id, bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
}
constexpr float kDegrees = 57.29578f;

// A camera's 4x4 from its up and back rows.
void Camera(const float* up, const float* back, float* m) {
    std::memset(m, 0, 64);
    float b[3], u[3];
    const float lb = std::sqrt(back[0] * back[0] + back[1] * back[1] + back[2] * back[2]);
    for (int i = 0; i < 3; ++i)
        b[i] = back[i] / lb;
    const float d = up[0] * b[0] + up[1] * b[1] + up[2] * b[2];
    float lu = 0.0f;
    for (int i = 0; i < 3; ++i)
        u[i] = up[i] - d * b[i], lu += u[i] * u[i];
    lu = std::sqrt(lu);
    for (int i = 0; i < 3; ++i)
        m[4 + i] = u[i] /= lu, m[8 + i] = b[i];
    m[0] = u[1] * b[2] - u[2] * b[1], m[1] = u[2] * b[0] - u[0] * b[2], m[2] = u[0] * b[1] - u[1] * b[0];
    m[15] = 1.0f;
}

void Word() {
    sceneneckrun::ReadWord(nullptr);
    const int none = sceneneckrun::g_mode;
    std::string zero = "scenehold 1\nsceneneck 0\nscenearms 1\n", two = "sceneneck 2\n", one = "sceneneck 1\n", other = "scenearms 1\n";
    sceneneckrun::ReadWord(zero.data());
    const bool off = sceneneckrun::g_mode == 0 && zero.find("sceneneck") == std::string::npos && zero.find("scenehold 1\n") == 0 && zero.find("\nscenearms 1\n") != std::string::npos;
    sceneneckrun::ReadWord(two.data());
    const int still = sceneneckrun::g_mode;
    sceneneckrun::ReadWord(other.data());
    const int line = sceneneckrun::g_mode;
    sceneneckrun::ReadWord(one.data());
    Check("h1", none == 1 && off && still == 2 && line == 1 && sceneneckrun::g_mode == 1, F("no file %d, no line %d, 0 and its line alone taken out %d, 2 %d", none, line, off, still));
}

struct Down {
    float before = 0.0f;    // seconds with his neck within 75 degrees of straight ahead and as high as the eye or higher
    float longest = 0.0f;   // ... on end
    float jump = 0.0f, at = 0.0f;  // the most straight ahead turned in one picture more than the camera itself, degrees
    float settled = 0.0f;   // seconds till it was behind for good
    int out = 0;            // pictures with his arms alone
    float worst = 180.0f;   // of the last six seconds: how near straight ahead his neck came, degrees
};
Down Rope(bool now, bool mine = true, int rate = 72) {
    const float dt = 1.0f / static_cast<float>(rate);
    Down d;
    viewturn::Level level;
    level.upright = now;
    sceneneck::State s;
    float run = 0.0f, last = 0.0f;
    const int frames = static_cast<int>(std::size(kRope));
    for (int k = 0; k * 30 < (frames - 1) * rate; ++k) {
        const float at = static_cast<float>(k) * 30.0f * dt;
        const int i = static_cast<int>(at);
        const float t = at - static_cast<float>(i);
        float up[3], back[3], m[16];
        for (int a = 0; a < 3; ++a) {
            up[a] = (kRope[i][a] * (1.0f - t) + kRope[i + 1][a] * t) / 10000.0f;
            back[a] = (kRope[i][3 + a] * (1.0f - t) + kRope[i + 1][3 + a] * t) / 10000.0f;
        }
        Camera(up, back, m);
        viewturn::MakeLevel(m, 1, level);
        const float x = -level.back[0], z = -level.back[1], yaw = std::atan2(x, z);
        float neck[3];
        sceneneck::Neck(level.rows, neck);
        const float aside = std::sqrt(neck[0] * neck[0] + neck[2] * neck[2]);
        const float ahead = aside > 0.02f ? std::acos(std::clamp((x * neck[0] + z * neck[2]) / aside, -1.0f, 1.0f)) * kDegrees : 180.0f;
        const float seconds = static_cast<float>(k) * dt;
        if (ahead < 75.0f && neck[1] > -0.02f && aside > 0.08f) {
            d.before += dt, run += dt;
            d.longest = std::max(d.longest, run), d.settled = seconds;
        } else {
            run = 0.0f;
        }
        if (seconds > 7.3f)
            d.worst = std::min(d.worst, ahead);
        const float step = k ? std::fabs(std::remainder(yaw - last, 6.2831853f)) * kDegrees : 0.0f;
        if (seconds > 7.3f && step > d.jump)
            d.jump = step, d.at = seconds;
        last = yaw;
        if (now)
            sceneneck::Step(s, true, mine, level.rows, level.back, dt);
        d.out += s.on;
    }
    return d;
}
void Ropes() {
    const Down was = Rope(false), now = Rope(true), nobody = Rope(true, false);
    Check("s1", was.longest > 5.0f && was.jump > 5.0f && now.longest < 0.4f && now.settled < 7.0f && now.worst > 150.0f && now.jump < 4.5f && now.out > 400 && !nobody.out,
          F("before: his neck before his eyes for %.1f s on end, straight ahead turned up to %.1f degrees in a picture on the way down and at the bottom; now %.2f s, for good behind him from %.1f s, "
            "never nearer than %.0f degrees after, %.1f degrees a picture at the most (%.1f s); his arms alone in %d pictures; with no body of his %d",
            was.longest, was.jump, now.longest, now.settled, now.worst, now.jump, now.at, now.out, nobody.out));
    bool all = true;
    std::string said;
    for (const int rate : {30, 45, 90, 144}) {
        const Down d = Rope(true, true, rate);
        const float seconds = static_cast<float>(d.out) / static_cast<float>(rate), was72 = static_cast<float>(now.out) / 72.0f;
        all = all && d.longest < 0.45f && d.settled < 7.0f && d.worst > 150.0f && d.jump * static_cast<float>(rate) < 330.0f && std::fabs(seconds - was72) < 0.15f;
        said += F("; at %d %.2f s, behind him from %.1f s, %.0f degrees a second at the most, his arms alone for %.1f s", rate, d.longest, d.settled, d.jump * static_cast<float>(rate), seconds);
    }
    Check("s5", all, F("at 72 a second his arms alone for %.1f s%s", static_cast<float>(now.out) / 72.0f, said.c_str()));
}

void Same() {
    std::mt19937 random(7);
    std::uniform_real_distribution<float> any(-1.0f, 1.0f);
    int wrong = 0, came = 0, seen = 0;
    for (int run = 0; run < 400; ++run) {
        // An upright camera's walk: to 50 degrees up and down and 40 over, any way round.
        viewturn::Level a, b;
        b.upright = true;
        sceneneck::State s;
        float yaw = any(random) * 3.0f, pitch = any(random) * 0.8f, roll = any(random) * 0.6f;
        for (int k = 0; k < 100; ++k) {
            yaw += any(random) * 0.05f, pitch = std::clamp(pitch + any(random) * 0.03f, -0.87f, 0.87f), roll = std::clamp(roll + any(random) * 0.03f, -0.7f, 0.7f);
            const float back[3] = {-std::sin(yaw) * std::cos(pitch), -std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
            const float side[3] = {std::cos(yaw), 0.0f, -std::sin(yaw)};
            const float over[3] = {back[1] * side[2] - back[2] * side[1], back[2] * side[0] - back[0] * side[2], back[0] * side[1] - back[1] * side[0]};
            float up[3], m[16], n[16];
            for (int i = 0; i < 3; ++i)
                up[i] = over[i] * std::cos(roll) + side[i] * std::sin(roll);
            if (up[1] < 0.0f)
                for (float& v : up)
                    v = -v;
            Camera(up, back, m);
            std::memcpy(n, m, sizeof(n));
            viewturn::MakeLevel(m, 1, a);
            viewturn::MakeLevel(n, 1, b);
            sceneneck::Step(s, true, true, b.rows, b.back, 1.0f / 72.0f);
            ++seen;
            wrong += std::memcmp(m, n, sizeof(m)) != 0 || std::memcmp(a.back, b.back, sizeof(a.back)) != 0;
            came += s.on;
        }
    }
    Check("s2", !wrong && !came, F("%d pictures of cameras to 50 degrees up and down, 40 over: %d with another way, %d with his neck brought behind", seen, wrong, came));
}

void Head() {
    constexpr float kDt = 1.0f / 72.0f;
    sceneneck::State s;
    float back[2] = {0.0f, 1.0f};
    // Straight down, the picture's top at +z, straight ahead at -z: his neck before him.
    const float rows[9] = {1.0f, 0.0f, 0.0f, 0.0f, 0.02f, 1.0f, 0.0f, 1.0f, -0.02f};
    int whole = -1;
    float first = 0.0f;
    for (int k = 0; k < 120; ++k) {
        sceneneck::Step(s, true, true, rows, back, kDt);
        float move[3] = {0.1f, 0.05f, -0.08f};
        sceneneck::Keep(s, sceneneck::Mode::kOn, move, true, kDt);
        if (!k)
            first = move[0];
        if (whole < 0 && move[0] == 0.0f && move[1] == 0.0f)
            whole = k;
    }
    const bool behind = back[1] < -0.999f;
    const float up[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    int given = -1;
    for (int k = 0; k < 60; ++k) {
        sceneneck::Step(s, true, true, up, back, kDt);
        float move[3] = {0.1f, 0.05f, -0.08f};
        sceneneck::Keep(s, sceneneck::Mode::kOn, move, true, kDt);
        if (given < 0 && move[0] == 0.1f && move[1] == 0.05f && move[2] == -0.08f)
            given = k;
    }
    // Upright: down and back into the neck, 4 cm of it; "2": nothing; no scene of his: all.
    float into[3] = {0.0f, -0.16f, 0.12f}, still[3] = {0.1f, 0.1f, 0.1f}, none[3] = {0.0f, -0.16f, 0.12f};
    sceneneck::Keep(s, sceneneck::Mode::kOn, into, true, kDt);
    const float deep = std::sqrt(into[1] * into[1] + into[2] * into[2]);
    for (int k = 0; k < 30; ++k) {
        still[0] = still[1] = still[2] = 0.1f;
        sceneneck::Keep(s, sceneneck::Mode::kStill, still, true, kDt);
    }
    // His body gone from the scene: let go a little a picture, no step.
    float most = 0.0f, was = 0.0f, last = 0.0f;
    sceneneck::State gone;
    for (int k = 0; k < 90; ++k) {
        sceneneck::Step(gone, true, k < 40, up, back, kDt);
        float move[3] = {0.0f, -0.16f, 0.12f};
        sceneneck::Keep(gone, sceneneck::Mode::kOn, move, true, kDt);
        last = std::sqrt(move[1] * move[1] + move[2] * move[2]);
        most = std::max(most, k ? std::fabs(last - was) : 0.0f), was = last;
    }
    sceneneck::State empty;
    sceneneck::Keep(empty, sceneneck::Mode::kStill, none, true, kDt);
    Check("s3", first == 0.1f && whole >= 6 && whole <= 30 && behind && given > 0 && given < 24 && deep > 0.07f && deep < sceneneck::kIntoMost && still[0] == 0.0f && none[1] == -0.16f && most < 0.01f && std::fabs(last - 0.2f) < 1e-4f,
          F("on the rope gone after %d pictures, his neck behind %d; upright again given back after %d; 20 cm into his neck made %.1f; \"2\" none left %d, another's scene as it was %d; in and out %.1f cm a picture at the most", whole, behind,
            given, deep * 100.0f, still[0] == 0.0f, none[1] == -0.16f, most * 100.0f));
    // The scene over: its last build known as taken by play's first.
    float step[2] = {}, end[2] = {}, stop = 0.0f;
    int wrong = 0;
    for (int m = 0; m < 2; ++m) {
        const sceneneck::Mode mode = m ? sceneneck::Mode::kStill : sceneneck::Mode::kOn;
        sceneneck::State e;
        float before = 0.0f;
        for (int k = 0; k < 140; ++k) {
            const bool scripted = k < 72;
            sceneneck::Step(e, k <= 72, true, up, back, kDt);
            float move[3] = {0.0f, -0.12f, 0.09f};  // (15 cm: the most headmove.h lets it)
            sceneneck::Keep(e, mode, move, scripted, kDt);
            const float now = std::sqrt(move[1] * move[1] + move[2] * move[2]);
            if (k)
                step[m] = std::max(step[m], std::fabs(now - before));
            before = end[m] = now;
            wrong += k == 71 && now > (m ? 0.001f : sceneneck::kIntoMost);
        }
        wrong += e.share != 0.0f || e.guard != 0.0f;
    }
    sceneneck::State whole1;
    whole1.known = true, whole1.guard = 1.0f;
    sceneneck::Neck(up, whole1.neck);
    float last1 = 0.0f;
    for (int mm = 1; mm <= 150; ++mm) {
        const float t = static_cast<float>(mm) * 0.001f;
        float move[3] = {0.0f, -0.8f * t, 0.6f * t};
        sceneneck::Keep(whole1, sceneneck::Mode::kOn, move, true, kDt);
        const float now = std::sqrt(move[1] * move[1] + move[2] * move[2]);
        stop = std::max(stop, mm > 1 ? 0.001f - (now - last1) : 0.0f);
        wrong += now < last1 - 1e-6f || now > sceneneck::kIntoMost || (mm > 41 && mm < 60 && now - last1 < 0.0005f);
        last1 = now;
    }
    Check("s6", !wrong && step[0] < 0.01f && step[1] < 0.013f && std::fabs(end[0] - 0.15f) < 1e-4f && std::fabs(end[1] - 0.15f) < 1e-4f,
          F("15 cm into his neck as the scene ends: given back %.1f cm a picture at the most, \"2\" %.1f, all of it %d; leaning on into it 15 cm come to %.1f, never a dead stop %d", step[0] * 100.0f,
            step[1] * 100.0f, end[0] > 0.1499f && end[1] > 0.1499f, last1 * 100.0f, !wrong));
}

void Draws() {
    int wrong = 0, kept[2] = {};
    const uint32_t draws[2][2] = {{8529, 0}, {21189, 28806}};
    for (int d = 0; d < 2; ++d) {
        const sceneneck::Kept k = sceneneck::KeptOf(draws[d][0], draws[d][1], 0);
        int end = 0;
        for (int i = 0; i < k.count; ++i) {
            wrong += k.runs[i].first < end || k.runs[i].first % 3 || k.runs[i].count % 3 || k.runs[i].count <= 0;
            end = k.runs[i].first + k.runs[i].count, kept[d] += k.runs[i].count / 3;
        }
        wrong += !k.his || end > static_cast<int>(draws[d][0]);
    }
    const sceneneck::Kept legs = sceneneck::KeptOf(4506, 8529, 0);
    const bool others = !sceneneck::KeptOf(13755, 15051, 0).his && !sceneneck::KeptOf(7617, 49995, 0).his && !sceneneck::KeptOf(2016, 13035, 0).his && !sceneneck::KeptOf(8529, 0, 7).his;
    sceneneckrun::g_armsAlone = false;
    sceneneckrun::NextPicture(70);
    bool play = !sceneneckrun::BodyOut(8529, 0, 0, 70).his;
    sceneneckrun::g_armsAlone = true;  // (the wish come in the middle of a picture: not for that one)
    play = play && !sceneneckrun::BodyOut(8529, 0, 0, 70).his;
    sceneneckrun::NextPicture(71);
    sceneneckrun::g_armsAlone = false;
    play = play && sceneneckrun::BodyOut(8529, 0, 0, 71).his && sceneneckrun::BodyOut(21189, 28806, 0, 71).his && !sceneneckrun::BodyOut(8529, 0, 0, 72).his;
    Check("s4", !wrong && legs.his && !legs.count && others && play, F("%d triangles of the sleeves kept, %d of the depth pass, none of the legs; the gloves' and the forearms' draws not asked %d", kept[0], kept[1], others));
}

void Wiring() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path);
    self.resize(self.find_last_of("\\/") + 1);
    const auto read = [&](const char* name) {
        std::ifstream f(self + "..\\src\\" + name, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    };
    const std::string skin = read("skin.cpp"), camera = read("camera.cpp"), head = read("headmove.cpp");
    if (skin.empty() || camera.empty() || head.empty()) {
        ++g_skipped;
        std::printf("w1   SKIP  no src here\n");
        return;
    }
    const size_t latch = camera.find("    sceneneckrun::Latch(g_level, g_levelTaken);"), ref = camera.find("    g_levelRef = g_level;"), taken = camera.find("    g_levelTaken = false;");
    const size_t keep = head.find("    sceneneckrun::Keep(in.scripted, world);"), noted = head.find("    camera::NoteBodyMove(world);", keep);
    const size_t out = skin.find("        if (SceneBodyOut(which, ctx, key)) {"), arms = skin.find("        if (FlatAfterScene(ctx, key, dimaDraw) || SceneArmsOut(which, ctx, key, dimaDraw)) {");
    const bool word = skin.find("    sceneneckrun::NextPicture(arms.next);") != std::string::npos && skin.find("    sceneneckrun::ReadWord(text);") != std::string::npos && skin.find("        sceneneckrun::ReadWord(nullptr);") != std::string::npos;
    const size_t none = std::string::npos;
    Check("w1", latch < ref && ref < taken && taken != none && keep != none && noted != none && out < arms && arms != none && word,
          F("each build's step before the way is latched %d, the head's way before it's noted for the body %d, his body before his arms are left out %d, both readers %d", latch < ref, noted != none,
            out < arms, word));
}

}  // namespace

int main() {
    Word();
    Ropes();
    Same();
    Head();
    Draws();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
