// src/posewire.h: the pose line the server mod reads (bf3-vr bfvr-sync). The exit code is the number of failed checks.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/posewire.h"

namespace {

int g_failed = 0, g_counted = 0;

void Check(const char* name, bool ok) {
    ++g_counted;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL %s\n", name);
    }
}

bool Near(float a, float b, float tolerance = 1e-3f) { return std::fabs(a - b) <= tolerance; }

constexpr float kPi = 3.14159265f;

posewire::Qn AboutY(float angle) { return {0, std::sin(angle / 2), 0, std::cos(angle / 2)}; }
posewire::Qn AboutX(float angle) { return {std::sin(angle / 2), 0, 0, std::cos(angle / 2)}; }
posewire::Qn Mul(const posewire::Qn& a, const posewire::Qn& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

}  // namespace

int main() {
    using posewire::Pose;
    using posewire::V;
    const Pose head{{}, {0, 1.7f, 0}};
    const Pose aim{{}, {0.2f, 1.4f, -0.4f}};
    const Pose rightHand{{}, {0.2f, 1.4f, -0.4f}};
    const Pose leftHand{{}, {-0.1f, 1.3f, -0.6f}};

    // 1  straight ahead: the right hand right (x negative), below, in front
    posewire::Wire w;
    Check("ahead: made", posewire::Make(head, &aim, &leftHand, &rightHand, w));
    Check("ahead: right hand to the right", Near(w.right.x, -0.2f) && Near(w.right.y, -0.3f) && Near(w.right.z, 0.4f));
    Check("ahead: left hand to the left", Near(w.left.x, 0.1f) && Near(w.left.y, -0.4f) && Near(w.left.z, 0.6f));
    Check("ahead: the head turned nowhere", Near(w.yaw, 0) && Near(w.pitch, 0) && Near(w.roll, 0));

    // 2  the head turned 60 degrees left of the gun: yaw +60
    Pose turned = head;
    turned.q = AboutY(kPi / 3);
    Check("head left: made", posewire::Make(turned, &aim, &leftHand, &rightHand, w));
    Check("head left: yaw +60 degrees", Near(w.yaw, kPi / 3));
    Check("head left: the hands as before (measured along the gun)", Near(w.right.x, -0.2f) && Near(w.right.z, 0.4f));

    // 3  the whole room turned 90 degrees (the player faced another wall): the same line
    const posewire::Qn room = AboutY(-kPi / 2);
    auto turn = [&](const Pose& p) {
        Pose q{Mul(room, p.q), posewire::Rotate(room, p.p)};
        return q;
    };
    const Pose h2 = turn(head), a2 = turn(aim), l2 = turn(leftHand), r2 = turn(rightHand);
    posewire::Wire w2;
    Check("room turned: made", posewire::Make(h2, &a2, &l2, &r2, w2));
    Check("room turned: the same hands", Near(w2.right.x, -0.2f) && Near(w2.right.z, 0.4f) && Near(w2.left.x, 0.1f) && Near(w2.left.z, 0.6f));

    // 4  looking 30 degrees down with the gun level: pitch -30; the gun 30 degrees down too: 0
    Pose down = head;
    down.q = AboutX(-kPi / 6);
    Check("look down: made", posewire::Make(down, &aim, nullptr, &rightHand, w));
    Check("look down: pitch -30 degrees", Near(w.pitch, -kPi / 6));
    Pose aimDown = aim;
    aimDown.q = AboutX(-kPi / 6);
    Check("gun down too: made", posewire::Make(down, &aimDown, nullptr, &rightHand, w));
    Check("gun down too: pitch 0", Near(w.pitch, 0));

    // 5  no aim: the head's forward is the frame
    Pose headRight = head;
    headRight.q = AboutY(-kPi / 2);  // facing +x
    Check("no aim: made", posewire::Make(headRight, nullptr, nullptr, nullptr, w));
    Check("no aim: yaw 0", Near(w.yaw, 0));

    // 5b the lean: 0.2 m to the right and 0.1 m up in the room -> x -0.2 (right), y 0 (a crouch is the game's own), z 0;
    //    with the room turned the same lean along the gun
    const V leanRight{0.2f, 0.1f, 0};
    Check("lean: made", posewire::Make(head, &aim, nullptr, &rightHand, w, &leanRight));
    Check("lean: right, flat", Near(w.head.x, -0.2f) && Near(w.head.y, 0) && Near(w.head.z, 0));
    const V leanTurned = posewire::Rotate(room, leanRight);
    Check("lean, room turned: made", posewire::Make(h2, &a2, nullptr, &r2, w2, &leanTurned));
    Check("lean, room turned: the same", Near(w2.head.x, -0.2f) && Near(w2.head.z, 0));
    Check("no lean given: 0", posewire::Make(head, &aim, nullptr, &rightHand, w) && Near(w.head.x, 0) && Near(w.head.z, 0));

    // 6  the line: 15 numbers, flags for the hands, an untracked hand at rest
    posewire::Wire one;
    posewire::Make(head, &aim, nullptr, &rightHand, one);
    char line[256];
    const int n = posewire::Format(line, sizeof(line), 7, 1234, one);
    Check("line: written", n > 0);
    int count = 0;
    for (char* p = std::strtok(line, " "); p; p = std::strtok(nullptr, " "))
        ++count;
    Check("line: 15 numbers", count == 15);
    char again[256];
    posewire::Format(again, sizeof(again), 7, 1234, one);
    Check("line: flags 2 (right only)", std::strcmp(again + std::strlen(again) - 2, " 2") == 0);
    Check("line: the left hand at rest", std::strstr(again, "0.2200 -0.5500 0.0500") != nullptr);
    char tiny[8];
    Check("line: too small a buffer gives 0", posewire::Format(tiny, sizeof(tiny), 7, 1234, one) == 0);

    std::printf("posewiretest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
