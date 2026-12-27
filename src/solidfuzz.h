#pragma once
// The scripted hands wandering by themselves, for tests alone (weapon.txt "solidfuzz <seed> <seconds> [m/s]", nothing without the line; docs/research/solid-judge.md): the gun in one hand, the
// other open, each within its arm's reach, led to places drawn by the seed, and once something holds what's in it, pressed on, slid along it, shaken, held still or drawn off again; now and then both
// on the gun. The judge (solidjudge.h) watches. Pure, header only: src/solidfuzzhands.inl gives it hands.cpp's.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>

namespace solidfuzz {

struct Word {
    bool on = false;
    uint32_t seed = 1;
    float seconds = 60.0f, speed = 2.0f;  // speed: the fastest a hand goes (m/s); the slowest a tenth of it
};
// Its line taken out of the text (null: no file).
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* p = line;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!std::strncmp(p, "solidfuzz", 9) && std::strchr(" \t\r\n", p[9])) {
            unsigned seed = 1;
            float seconds = 60.0f, speed = 2.0f;
            char own[96] = {};
            for (size_t i = 0; i + 1 < sizeof(own) && p[9 + i] && p[9 + i] != '\n' && p[9 + i] != '\r'; ++i)
                own[i] = p[9 + i];
            const int n = std::sscanf(own, "%u %f %f", &seed, &seconds, &speed);
            w.seed = seed, w.seconds = n > 1 && seconds > 0.0f ? std::fmin(seconds, 3600.0f) : 60.0f, w.speed = n > 2 && speed > 0.0f ? std::clamp(speed, 0.1f, 5.0f) : 2.0f;
            w.on = n > 0 && !(n > 1 && !(seconds > 0.0f));  // ("solidfuzz 0 0" and "solidfuzz" alone: off)
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// Where each hand is to be: from his eyes, x to his right, y up, z back, turned with his head's yaw alone (m, radians).
struct Hand {
    float at[3] = {};
    float yaw = 0.0f, up = 0.0f;  // the gun's way (left and up positive); the open hand's turn from the scripted one's own
    bool onGun = false;           // the open hand: on the gun's front, its grip shut
};
inline constexpr float kReach = 0.62f;  // from the shoulder

// A hand's speed (m/s) and turn (radians a second, about each axis) from its place in the picture before and in this one: what a runtime tells of a real one, and the rules go by. Put somewhere
// else at once (over 12 m/s): none.
inline void SpeedOf(const float* was, const float* now, float dt, float* speed, float* spin) {
    for (int i = 0; i < 3; ++i)
        speed[i] = spin[i] = 0.0f;
    if (!(dt > 1e-4f))
        return;
    float v[3], r[3][3];
    for (int i = 0; i < 3; ++i) {
        v[i] = (now[i * 4 + 3] - was[i * 4 + 3]) / dt;
        for (int j = 0; j < 3; ++j)
            r[i][j] = now[i * 4] * was[j * 4] + now[i * 4 + 1] * was[j * 4 + 1] + now[i * 4 + 2] * was[j * 4 + 2];
    }
    if (!(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 12.0f * 12.0f))
        return;
    const float axis[3] = {0.5f * (r[2][1] - r[1][2]), 0.5f * (r[0][2] - r[2][0]), 0.5f * (r[1][0] - r[0][1])}, s = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    const float angle = std::atan2(s, 0.5f * (r[0][0] + r[1][1] + r[2][2] - 1.0f)), by = s > 1e-6f ? angle / s / dt : 0.0f;
    for (int i = 0; i < 3; ++i)
        speed[i] = v[i], spin[i] = axis[i] * by;
}
// From one place to another, e of the way (0 to 1), turned as it goes.
inline void Between(const float* a, const float* b, float e, float* out) {
    float m[12];
    for (int i = 0; i < 12; ++i)
        m[i] = a[i] + (b[i] - a[i]) * e;
    float x[3] = {m[0], m[4], m[8]}, y[3] = {m[1], m[5], m[9]};
    const float nx = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
    for (float& v : x)
        v /= std::fmax(nx, 1e-6f);
    const float on = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
    for (int i = 0; i < 3; ++i)
        y[i] -= on * x[i];
    const float ny = std::sqrt(y[0] * y[0] + y[1] * y[1] + y[2] * y[2]);
    if (!(nx > 0.05f) || !(ny > 0.05f)) {  // (half a turn apart, half way: straight to the other)
        for (int i = 0; i < 3; ++i)
            x[i] = b[i * 4], y[i] = b[i * 4 + 1];
    } else {
        for (float& v : y)
            v /= ny;
    }
    const float z[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
    for (int i = 0; i < 3; ++i)
        out[i * 4] = x[i], out[i * 4 + 1] = y[i], out[i * 4 + 2] = z[i], out[i * 4 + 3] = m[i * 4 + 3];
}
inline constexpr float kOnto = 0.35f;  // s: the open hand's way onto the gun, and off it

class Wander {
public:
    void Start(const Word& w) {
        *this = Wander{};
        word_ = w;
        dice_.seed(w.seed);
        left_ = w.seconds;
        const float rest[2][3] = {{-0.22f, -0.30f, -0.35f}, {0.10f, -0.25f, -0.35f}};
        for (int s = 0; s < 2; ++s) {
            std::memcpy(hand_[s].from, rest[s], sizeof(rest[s])), std::memcpy(hand_[s].to, rest[s], sizeof(rest[s])), std::memcpy(hand_[s].at, rest[s], sizeof(rest[s]));
            hand_[s].takes = 0.5f;
        }
        bothIn_ = 6.0f + 6.0f * Any();
    }
    bool Going() const { return left_ > 0.0f; }
    float Left() const { return left_; }
    int Pressed() const { return pressed_; }  // how many ways it went while something held a hand
    // held: how far each hand (0 the left, 1 the right with the gun) is from what's drawn of it (this frame's axes, m; 0 with nothing in the way).
    void Step(float dt, const float (&held)[2][3], Hand (&out)[2]) {
        dt = std::clamp(dt, 0.0f, 0.1f);
        left_ -= dt;
        bothIn_ -= dt;
        if (bothIn_ < -4.0f)
            bothIn_ = 8.0f + 8.0f * Any();
        for (int s = 0; s < 2; ++s) {
            One& h = hand_[s];
            h.into += dt;
            if (h.into >= h.takes)
                Next(h, s, held[s]);
            const float t = std::clamp(h.into / std::fmax(h.takes, 1e-3f), 0.0f, 1.0f), e = t * t * (3.0f - 2.0f * t);
            for (int i = 0; i < 3; ++i)
                h.at[i] = h.from[i] + (h.to[i] - h.from[i]) * e;
            if (h.shakes)
                h.at[h.shakes - 1] += 0.012f * std::sin(h.into * 45.0f);
            std::memcpy(out[s].at, h.at, sizeof(h.at));
            out[s].yaw = h.turnFrom[0] + (h.turnTo[0] - h.turnFrom[0]) * e, out[s].up = h.turnFrom[1] + (h.turnTo[1] - h.turnFrom[1]) * e;
            out[s].onGun = s == 0 && bothIn_ < 0.0f;
        }
    }

private:
    struct One {
        float from[3] = {}, to[3] = {}, at[3] = {}, turnFrom[2] = {}, turnTo[2] = {};
        float into = 0.0f, takes = 0.0f;
        int shakes = 0;  // 1 to 3: along which axis
    };
    float Any() { return static_cast<float>(dice_() % 1000000) * 1e-6f; }  // (0 to 1; not std's own distributions: each library's its own)
    float Between(float a, float b) { return a + (b - a) * Any(); }
    void Reach(float* p, int s) const {
        const float shoulder[3] = {s ? 0.18f : -0.18f, -0.22f, 0.02f};
        p[0] = std::clamp(p[0], s ? -0.35f : -0.60f, s ? 0.60f : 0.35f), p[1] = std::clamp(p[1], -0.80f, 0.35f), p[2] = std::clamp(p[2], -0.62f, -0.08f);
        const float d[3] = {p[0] - shoulder[0], p[1] - shoulder[1], p[2] - shoulder[2]}, n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        for (int i = 0; i < 3 && n > kReach; ++i)
            p[i] = shoulder[i] + d[i] * kReach / n;
    }
    void Next(One& h, int s, const float* held) {
        std::memcpy(h.from, h.at, sizeof(h.from)), std::memcpy(h.turnFrom, h.turnTo, sizeof(h.turnFrom));
        std::memcpy(h.to, h.from, sizeof(h.to));
        h.into = 0.0f, h.shakes = 0;
        const float in = std::sqrt(held[0] * held[0] + held[1] * held[1] + held[2] * held[2]), pick = Any();
        float speed = word_.speed * std::pow(10.0f, -Any());  // (as many slow ways as fast ones)
        if (in > 0.01f) {
            ++pressed_;
            const float n[3] = {held[0] / in, held[1] / in, held[2] / in};
            if (pick < 0.25f) {  // further in
                const float by = Between(0.03f, 0.25f);
                for (int i = 0; i < 3; ++i)
                    h.to[i] += n[i] * by;
            } else if (pick < 0.65f) {  // along it, and a little in or out
                float w[3] = {Between(-1.0f, 1.0f), Between(-1.0f, 1.0f), Between(-1.0f, 1.0f)};
                const float on = w[0] * n[0] + w[1] * n[1] + w[2] * n[2], by = Between(0.10f, 0.45f), deeper = Between(-0.02f, 0.05f);
                for (int i = 0; i < 3; ++i)
                    h.to[i] += (w[i] - on * n[i]) * by + n[i] * deeper;
            } else if (pick < 0.75f) {  // shaken there
                h.shakes = 1 + static_cast<int>(Any() * 2.999f), h.takes = Between(0.3f, 0.9f);
                return;
            } else if (pick < 0.85f) {  // held there
                h.takes = Between(0.3f, 1.2f);
                return;
            } else {  // off it
                for (int i = 0; i < 3; ++i)
                    h.to[i] -= n[i] * (in + Between(0.05f, 0.20f));
            }
        } else if (pick < 0.12f) {
            h.takes = Between(0.2f, 0.8f);
            return;
        } else {
            const float side = s ? 1.0f : -1.0f;
            h.to[0] = side * Between(-0.30f, 0.58f), h.to[1] = Between(-0.80f, 0.30f), h.to[2] = Between(-0.62f, -0.10f);
        }
        if (Any() < 0.6f)
            h.turnTo[0] = Between(-0.9f, 0.9f), h.turnTo[1] = Between(-1.0f, 0.7f);
        Reach(h.to, s);
        const float d[3] = {h.to[0] - h.from[0], h.to[1] - h.from[1], h.to[2] - h.from[2]};
        const float turned = std::fmax(std::fabs(h.turnTo[0] - h.turnFrom[0]), std::fabs(h.turnTo[1] - h.turnFrom[1]));
        // (1.5: the fastest of its way, in the middle, is that speed; no quicker round than 4 rad/s.)
        h.takes = std::fmax(std::fmax(1.5f * std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / speed, 1.5f * turned / 4.0f), 0.05f);
    }

    Word word_;
    std::mt19937 dice_{1};
    One hand_[2];
    float left_ = 0.0f, bothIn_ = 0.0f;
    int pressed_ = 0;
};

}  // namespace solidfuzz
