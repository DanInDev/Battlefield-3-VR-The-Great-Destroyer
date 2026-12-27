// src/posewire.h: the pose line the server mod reads (bf3-vr bfvr-sync). The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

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
using posewire::Mul;  // (posewire.h's own since issue #18)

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
    Check("gun down too: the aim's pitch -30 degrees sent", w.hasAim && Near(w.aimPitch, -kPi / 6));

    // 5  no aim: the head's forward is the frame
    Pose headRight = head;
    headRight.q = AboutY(-kPi / 2);  // facing +x
    Check("no aim: made", posewire::Make(headRight, nullptr, nullptr, nullptr, w));
    Check("no aim: yaw 0", Near(w.yaw, 0));
    Check("no aim: no aim's pitch sent", !w.hasAim);

    // 5a in a vehicle's seat: the head alone, whatever the hands do; with a view, its yaw in the game's world, left positive, and flag 1024
    Pose seatHead = head;
    seatHead.q = AboutY(kPi / 4);  // 45 degrees left
    char seatLine[256];
    int seatFlags = -1;
    auto flagsOf = [&](const posewire::Wire& of) {
        posewire::Format(seatLine, sizeof(seatLine), 1, 2, of);
        std::sscanf(seatLine, "%*u %*u %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %*f %d", &seatFlags);
        return seatFlags;
    };
    Check("seat, no view: the seat's own look, no flag", posewire::MakeSeated(seatHead, nullptr, w) && Near(w.yaw, 0) && Near(w.pitch, 0) && flagsOf(w) == 0);
    Check("seat: no aim, no hands, no lean", !w.hasAim && !w.hasLeft && !w.hasRight && !w.hasTurns && Near(w.head.x, 0) && Near(w.head.z, 0));
    const float ahead = kPi / 2;  // the room's forward shows the game yaw 90: 45 left of it is 45, sent as -45
    Check("seat: the yaw shown, in the world", posewire::MakeSeated(seatHead, &ahead, w) && Near(w.yaw, -kPi / 4) && flagsOf(w) == 1024);
    const float behind = -kPi * 0.9f;  // (past half a turn: brought back within one)
    Check("seat: within half a turn", posewire::MakeSeated(seatHead, &behind, w) && Near(w.yaw, kPi * 1.15f - 2 * kPi));
    const float none = NAN;
    Check("seat: no number, nothing made", !posewire::MakeSeated(seatHead, &none, w));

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
    const posewire::Wire aimed = one;
    one.hasAim = false;  // (the layouts before the aim; the aim's own below, 8c)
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

    // 8  the wrists' turns (issue #18)
    // the cant: an aim rolled 30 degrees about its own forward gives a 30-degree turn about the aim frame's z; a level aim none,
    // whatever way it points and however far up or down
    auto aboutZ = [](float a) { return posewire::Qn{0, 0, std::sin(a / 2), std::cos(a / 2)}; };
    const posewire::Qn pointed = Mul(AboutY(0.7f), AboutX(0.4f));  // turned left and looking up a little
    Check("cant: none level", posewire::Angle(posewire::Cant(pointed)) < 1e-3f);
    const posewire::Qn canted = Mul(pointed, aboutZ(kPi / 6));
    const posewire::Qn cant = posewire::Cant(canted);
    Check("cant: 30 degrees", Near(posewire::Angle(cant), kPi / 6));
    Check("cant: about z", Near(std::fabs(cant.z), std::sin(kPi / 12)) && Near(cant.x, 0) && Near(cant.y, 0));
    Check("cant: the right sign (the level frame turned by it is the aim)", posewire::Angle(Mul(posewire::Conj(Mul(pointed, cant)), canted)) < 1e-3f);
    // the left grip: no turn until learned; then none while it sits as learned, and a turn of the grip shows as that turn
    posewire::GripNormal grip;
    const posewire::Qn seat = Mul(AboutX(-0.6f), AboutY(0.2f));  // how the left grip sits against the aim when holding the gun
    Check("grip: nothing before it's learned", posewire::Angle(grip.Turn(seat)) < 1e-6f);
    for (unsigned i = 0; i < posewire::GripNormal::kReady; ++i)
        grip.Add(i % 2 ? seat : posewire::Qn{-seat.x, -seat.y, -seat.z, -seat.w});  // (either sign of the same turn)
    Check("grip: learned", grip.Ready());
    Check("grip: no turn in its seat", posewire::Angle(grip.Turn(seat)) < 1e-3f);
    const posewire::Qn twisted = Mul(AboutX(kPi / 2), seat);  // the grip turned 90 degrees more (in the aim frame)
    Check("grip: a 90-degree turn shows as 90", Near(posewire::Angle(grip.Turn(twisted)), kPi / 2));
    // the line: 8 more numbers and flag 4 with the turns
    posewire::Wire turned8 = one;
    turned8.hasTurns = true;
    turned8.leftTurn = grip.Turn(twisted);
    turned8.rightTurn = cant;
    char line8[320];
    const int n8 = posewire::Format(line8, sizeof(line8), 8, 99, turned8);
    int count8 = 0, flags8 = -1, at = 0;
    for (char* p = std::strtok(line8, " "); p; p = std::strtok(nullptr, " "), ++at) {
        ++count8;
        if (at == 14)
            flags8 = std::atoi(p);
    }
    Check("line: 23 numbers with the turns", n8 > 0 && count8 == 23);
    Check("line: flags 6 (right, turns)", flags8 == 6);

    // the fingers (issue #21): 4 more numbers after the turns and flag 8; clamped to 0..1, two decimals; NaN as 0; fits xr_runtime's 256
    auto words = [](char* text, std::vector<std::string>& out) {
        out.clear();
        for (char* p = std::strtok(text, " "); p; p = std::strtok(nullptr, " "))
            out.push_back(p);
    };
    posewire::Wire fingers = turned8;
    fingers.hasFingers = true;
    fingers.grip[0] = 0.333f, fingers.trigger[0] = 1.7f, fingers.grip[1] = -0.2f, fingers.trigger[1] = std::nanf("");
    char line9[256];
    std::vector<std::string> w9;
    const int n9 = posewire::Format(line9, sizeof(line9), 4294967295u, 18446744073709551615ull, fingers);
    words(line9, w9);
    Check("line: 27 numbers with turns and fingers, in 256 bytes even with the longest seq and time", n9 > 0 && w9.size() == 27);
    Check("line: flags 14 (right, turns, fingers)", w9.size() == 27 && w9[14] == "14");
    Check("line: the pulls clamped, two decimals, NaN as 0", w9.size() == 27 && w9[23] == "0.33" && w9[24] == "1.00" && w9[25] == "0.00" && w9[26] == "0.00");
    posewire::Wire fingersOnly = one;
    fingersOnly.hasFingers = true;
    fingersOnly.grip[1] = 0.5f;
    char line10[256];
    std::vector<std::string> w10;
    const int n10 = posewire::Format(line10, sizeof(line10), 1, 2, fingersOnly);
    words(line10, w10);
    Check("line: fingers without the turns right after the flags (flags 10)", n10 > 0 && w10.size() == 19 && w10[14] == "10" && w10[17] == "0.50");
    fingersOnly.leftOnGun = true;
    char line11[256];
    std::vector<std::string> w11;
    posewire::Format(line11, sizeof(line11), 1, 2, fingersOnly);
    words(line11, w11);
    Check("line: the left hand on the gun is flag 16 (26), nothing more sent", w11.size() == 19 && w11[14] == "26");
    // the gun in neither hand (flag 64, the others hang it on the sling): a flag only, nothing more sent, the numbers in their places
    fingersOnly.gunAway = true;
    char line11b[256];
    std::vector<std::string> w11b;
    posewire::Format(line11b, sizeof(line11b), 1, 2, fingersOnly);
    words(line11b, w11b);
    Check("line: the gun in neither hand is flag 64 (90), nothing more sent", w11b.size() == 19 && w11b[14] == "90" && w11b[17] == "0.50");
    posewire::Wire awayOnly = one;
    awayOnly.gunAway = true;
    char line11c[256];
    std::vector<std::string> w11c;
    posewire::Format(line11c, sizeof(line11c), 1, 2, awayOnly);
    words(line11c, w11c);
    std::vector<std::string> wOne;
    char lineOne[256];
    posewire::Format(lineOne, sizeof(lineOne), 1, 2, one);
    words(lineOne, wOne);
    Check("line: alone, the 15 numbers as without it but the flags (+64)", w11c.size() == 15 && wOne.size() == 15 &&
          std::stoi(w11c[14]) == std::stoi(wOne[14]) + 64 && std::equal(w11c.begin(), w11c.begin() + 14, wOne.begin()));
    // the weapon in hand in the left (flag 128, #54's M67 in the off hand): a flag only, the numbers as without it
    posewire::Wire leftItem = one;
    leftItem.itemLeft = true;
    char line11d[256];
    std::vector<std::string> w11d;
    posewire::Format(line11d, sizeof(line11d), 1, 2, leftItem);
    words(line11d, w11d);
    Check("line: the weapon in the left hand is flag 128, nothing more sent", w11d.size() == 15 &&
          std::stoi(w11d[14]) == std::stoi(wOne[14]) + 128 && std::equal(w11d.begin(), w11d.begin() + 14, wOne.begin()));
    // the knife or the M67 drawn at a VR hand's controller (flags 256, 512): flags only, the numbers as without them; both with 128 add up
    for (const int bit : {256, 512}) {
        posewire::Wire item = leftItem;
        (bit == 256 ? item.itemKnife : item.itemGrenade) = true;
        char lineItem[256];
        std::vector<std::string> wItem;
        posewire::Format(lineItem, sizeof(lineItem), 1, 2, item);
        words(lineItem, wItem);
        Check(bit == 256 ? "line: the knife at the controller is flag 256, nothing more sent" : "line: the M67 at the controller is flag 512, nothing more sent",
              wItem.size() == 15 && std::stoi(wItem[14]) == std::stoi(wOne[14]) + 128 + bit && std::equal(wItem.begin(), wItem.begin() + 14, wOne.begin()));
    }


    // 8b2 the reload by hand (#21): flags only, 2048 and 4096 a magazine in the left and right hand, 8192 the gun's own out of it
    {
        posewire::Wire mags{};
        char text[256];
        mags.magIn[0] = mags.magOut = true;
        const int n = posewire::Format(text, sizeof(text), 1, 2, mags);
        Check("line: the magazine in the left hand, out of the gun: flags 10240", n > 0 && std::strcmp(text + n - 6, " 10240") == 0);
        mags = {}, mags.magIn[1] = true;
        const int m = posewire::Format(text, sizeof(text), 1, 2, mags);
        Check("line: one in the right hand: flags 4096", m > 0 && std::strcmp(text + m - 5, " 4096") == 0);
    }
    // 8c the aim's pitch (flag 32): after the turns' eight places and the fingers' four (identity and zeros with flags 4 and 8 clear),
    //    so each number keeps its place; clamped to +-90 degrees; 28 numbers, in 256 bytes with everything and the longest seq and time
    posewire::Wire aimOnly = aimed;
    aimOnly.aimPitch = -0.5236f;
    char line12[256];
    std::vector<std::string> w12;
    const int n12 = posewire::Format(line12, sizeof(line12), 1, 2, aimOnly);
    words(line12, w12);
    Check("aim: alone, 28 numbers, flags 34, identity turns, zero fingers, the pitch last", n12 > 0 && w12.size() == 28 && w12[14] == "34" &&
          w12[18] == "1.0000" && w12[22] == "1.0000" && w12[23] == "0.00" && w12[27] == "-0.5236");
    posewire::Wire aimAll = fingers;
    aimAll.hasAim = true;
    aimAll.aimPitch = 9.0f;
    char line13[256];
    std::vector<std::string> w13;
    const int n13 = posewire::Format(line13, sizeof(line13), 4294967295u, 18446744073709551615ull, aimAll);
    words(line13, w13);
    Check("aim: with turns and fingers 28 numbers, flags 46, the pulls kept, in 256 bytes", n13 > 0 && w13.size() == 28 && w13[14] == "46" &&
          w13[23] == "0.33");
    Check("aim: held to 90 degrees", w13.size() == 28 && w13[27] == "1.5708");
    aimAll.aimPitch = std::nanf("");
    posewire::Format(line13, sizeof(line13), 1, 2, aimAll);
    words(line13, w13);
    Check("aim: NaN sent as 0", w13.size() == 28 && w13[27] == "0.0000");

    std::printf("posewiretest: %d of %d checks passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
