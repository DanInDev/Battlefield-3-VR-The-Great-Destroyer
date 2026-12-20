// src/throwwire.h: a grenade's throw in the pose line's body frame, as our server writes it into the M67's shot (#54). The exit code is the
// number of failed checks.
//   1  the frame: straight ahead, to the left, up; the head turned; the aim's forward before the head's
//   2  the hand's offset from the eyes
//   3  caps: 30 m/s, 1.5 m
//   4  no flat forward: refused; a NaN refused
//   5  the line (a grenade's six numbers; a bag's a seventh, 1)

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/throwwire.h"

namespace {

int g_failed = 0, g_counted = 0;

void Check(bool ok, const char* name) {
    ++g_counted;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL %s\n", name);
    }
}

bool Near(float a, float b, float tolerance = 1e-3f) { return std::fabs(a - b) <= tolerance; }
bool Near(const posewire::V& v, float x, float y, float z) { return Near(v.x, x) && Near(v.y, y) && Near(v.z, z); }

constexpr float kPi = 3.14159265f;
posewire::Qn AboutY(float a) { return {0, std::sin(a / 2), 0, std::cos(a / 2)}; }
posewire::Qn AboutX(float a) { return {std::sin(a / 2), 0, 0, std::cos(a / 2)}; }

posewire::Pose At(posewire::Qn q, posewire::V p = {0, 1.6f, 0}) {
    posewire::Pose out;
    out.q = q;
    out.p = p;
    return out;
}

void Frame() {
    std::printf("1 the frame\n");
    const posewire::Pose head = At({0, 0, 0, 1});  // facing -z (OpenXR's forward)
    throwwire::Throw t;
    Check(throwwire::FromRoom(head, nullptr, {0, 3, -10}, head.p, t) && Near(t.velocity, 0, 3, 10), "straight ahead: 10 forward, 3 up");
    Check(throwwire::FromRoom(head, nullptr, {-5, 0, 0}, head.p, t) && Near(t.velocity, 5, 0, 0), "to the room's -x (the left): +x, the body's left");
    const posewire::Pose turned = At(AboutY(kPi / 2));  // turned 90 degrees left: facing -x
    Check(throwwire::FromRoom(turned, nullptr, {-10, 0, 0}, turned.p, t) && Near(t.velocity, 0, 0, 10), "the head turned left, thrown to -x: forward");
    Check(throwwire::FromRoom(turned, nullptr, {0, 0, -10}, turned.p, t) && Near(t.velocity, -10, 0, 0), "the head turned left, thrown to -z: the body's right");
    const posewire::Pose pitched = At(AboutX(-0.5f));  // looking down a little: the flat forward the same
    Check(throwwire::FromRoom(pitched, nullptr, {0, 0, -10}, pitched.p, t) && Near(t.velocity, 0, 0, 10), "the head pitched: its flat forward");
    const posewire::Pose aim = At(AboutY(kPi / 2));
    Check(throwwire::FromRoom(head, &aim, {-10, 0, 0}, head.p, t) && Near(t.velocity, 0, 0, 10), "the gun's aim before the head (as posewire::Make)");
}

void Offset() {
    std::printf("2 the hand's offset\n");
    const posewire::Pose head = At({0, 0, 0, 1}, {1, 1.6f, 2});
    throwwire::Throw t;
    Check(throwwire::FromRoom(head, nullptr, {0, 0, -1}, {1.2f, 1.3f, 1.6f}, t) && Near(t.offset, -0.2f, -0.3f, 0.4f),
          "0.2 right, 0.3 down, 0.4 ahead of the eyes: (-0.2, -0.3, 0.4)");
}

void Caps() {
    std::printf("3 caps\n");
    const posewire::Pose head = At({0, 0, 0, 1});
    throwwire::Throw t;
    Check(throwwire::FromRoom(head, nullptr, {0, 0, -50}, head.p, t) && Near(t.velocity, 0, 0, 30), "50 m/s ahead: 30");
    Check(throwwire::FromRoom(head, nullptr, {0, 0, -1}, {0, 1.6f, -3}, t) && Near(t.offset, 0, 0, 1.5f), "the hand 3 m ahead: 1.5");
    Check(throwwire::FromRoom(head, nullptr, {0, 0, -29}, head.p, t) && Near(t.velocity, 0, 0, 29), "29 m/s: as thrown");
}

void Refused() {
    std::printf("4 refused\n");
    throwwire::Throw t;
    const posewire::Pose down = At(AboutX(-kPi / 2));
    Check(!throwwire::FromRoom(down, nullptr, {0, 0, -10}, down.p, t), "straight down, no gun: no flat forward");
    const posewire::Pose head = At({0, 0, 0, 1});
    Check(!throwwire::FromRoom(head, nullptr, {NAN, 0, 0}, head.p, t), "a NaN velocity");
}

void Line() {
    std::printf("5 the line\n");
    throwwire::Throw t{{0.5f, 3, 10}, {-0.25f, -0.3f, 0.4f}};
    char line[96];
    const int n = throwwire::Format(line, sizeof(line), 3, t);
    Check(n > 0 && std::strcmp(line, "throw 3 0.50 3.00 10.00 -0.25 -0.30 0.40") == 0, "throw 3 0.50 3.00 10.00 -0.25 -0.30 0.40");
    char small_[12];
    Check(throwwire::Format(small_, sizeof(small_), 3, t) == 0, "too short a buffer: 0");
    t.what = 1;  // (#97: a bag's throw says so at the end; a grenade's line as before)
    Check(throwwire::Format(line, sizeof(line), 4, t) > 0 && std::strcmp(line, "throw 4 0.50 3.00 10.00 -0.25 -0.30 0.40 1") == 0,
          "a bag's: throw 4 0.50 3.00 10.00 -0.25 -0.30 0.40 1");
}

}  // namespace

int main() {
    Frame();
    Offset();
    Caps();
    Refused();
    Line();
    std::printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
