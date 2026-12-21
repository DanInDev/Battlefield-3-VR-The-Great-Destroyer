// The menu pointer drawn as a laser (src/menulaser.h, #105, #20). Prints PASS or FAIL a check; the exit code is the number failed.
//   1  pointing at the screen: the beam from just ahead of the controller to the spot, along the ray, facing the eye; the dot at the spot, on the screen
//   2  a screen turned and placed elsewhere (#93's, in front of the head): the same spot the cursor goes to (menupointer::Aim)
//   3  pointing past it: a short beam, no dot; the controller at the screen: nothing
#include <cmath>
#include <cstdio>

#include "../src/menulaser.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
using menulaser::V;
using menupointer::Qn;
bool Near(const V& a, const V& b, float tol = 1e-4f) { return menulaser::Length(menulaser::Sub(a, b)) < tol; }
Qn Yaw(float degrees) {
    const float h = degrees * 3.14159265f / 360.0f;
    return {0, std::sin(h), 0, std::cos(h)};
}
Qn Pitch(float degrees) {
    const float h = degrees * 3.14159265f / 360.0f;
    return {std::sin(h), 0, 0, std::cos(h)};
}
// The beam's ends, its normal.
void Ends(const menulaser::Quad& q, V& a, V& b, V& normal) {
    const V y = menupointer::Rotate(q.turn, {0, 1, 0});
    a = menulaser::Sub(q.at, menulaser::Scale(y, q.height * 0.5f));
    b = menulaser::Add(q.at, menulaser::Scale(y, q.height * 0.5f));
    normal = menupointer::Rotate(q.turn, {0, 0, 1});
}
}  // namespace

int main() {
    const V eye{0, 0, 0};
    std::printf("1 at the screen\n");
    {
        const V screen{0, 0, -2};
        const V from{0.2f, -0.3f, -0.3f};
        // (aimed at the screen's middle)
        const V to = menulaser::Unit(menulaser::Sub(screen, from));
        const float yaw = std::atan2(-to.x, -to.z) * 57.29578f, pitch = std::asin(to.y) * 57.29578f;
        const Qn turn = menupointer::Mul(Yaw(yaw), Pitch(pitch));
        const menulaser::Laser l = menulaser::Make(from, turn, screen, {}, 2.0f, 1.125f, eye);
        V a, b, n;
        Ends(l.beam, a, b, n);
        Check(l.spot.on && std::fabs(l.spot.u - 0.5f) < 1e-3f && std::fabs(l.spot.v - 0.5f) < 1e-3f, "the spot at the screen's middle");
        Check(l.beam.on && Near(b, screen, 1e-3f) && Near(a, menulaser::Add(from, menulaser::Scale(to, menulaser::kFromController)), 1e-3f),
              "the beam from 3 cm ahead of the controller to the spot");
        const float facing = menulaser::Dot(n, menulaser::Unit(menulaser::Sub(eye, l.beam.at)));
        Check(std::fabs(menulaser::Dot(n, to)) < 1e-4f && facing > 0.3f, "its face along the ray and turned to the eye");
        Check(std::fabs(l.beam.width - menulaser::kBeamWidth) < 1e-6f && l.beam.height > 1.5f, "3 mm wide, as long as the ray");
        Check(l.dot.on && Near(l.dot.at, {0, 0, -2 + menulaser::kDotLift}, 1e-3f) && l.dot.width == menulaser::kDotSize, "the dot on the spot, just in front");
    }
    std::printf("2 a screen elsewhere\n");
    {
        const V screen{1.0f, 0.2f, -1.2f};
        const Qn screenTurn = Yaw(-40.0f);
        const V from{0.1f, -0.2f, -0.2f};
        const Qn turn = menupointer::Mul(Yaw(-35.0f), Pitch(8.0f));
        const menulaser::Laser l = menulaser::Make(from, turn, screen, screenTurn, 1.6f, 0.9f, eye);
        V inFrom = from;
        Qn inTurn = turn;
        menupointer::InScreen(screen, screenTurn, inFrom, inTurn);
        const menupointer::Spot cursor = menupointer::Aim(inFrom, inTurn, 0.0f, 1.6f, 0.9f);
        V a, b, n;
        Ends(l.beam, a, b, n);
        const V hitLocal{(cursor.u - 0.5f) * 1.6f, (0.5f - cursor.v) * 0.9f, 0};
        const V hit = menulaser::Add(screen, menupointer::Rotate(screenTurn, hitLocal));
        Check(cursor.on && l.spot.on && l.spot.u == cursor.u && l.spot.v == cursor.v, "the spot the cursor goes to");
        Check(Near(b, hit, 1e-3f), "the beam ends there");
        const V screenNormal = menupointer::Rotate(screenTurn, {0, 0, 1});
        Check(std::fabs(menulaser::Dot(menulaser::Sub(l.dot.at, hit), screenNormal) - menulaser::kDotLift) < 1e-4f, "the dot on it, off its face by the lift");
    }
    std::printf("3 past it\n");
    {
        const menulaser::Laser l = menulaser::Make({0.2f, -0.3f, -0.3f}, Yaw(100.0f), {0, 0, -2}, {}, 2.0f, 1.125f, eye);
        Check(!l.spot.on && !l.dot.on && l.beam.on && std::fabs(l.beam.height - (menulaser::kMissLength - menulaser::kFromController)) < 1e-4f,
              "pointing away: a short beam, no dot");
        const menulaser::Laser at = menulaser::Make({0, 0, -1.99f}, {}, {0, 0, -2}, {}, 2.0f, 1.125f, eye);
        Check(!at.beam.on, "the controller at the screen: no beam");
        const menulaser::Laser down = menulaser::Make({0, 0.5f, -0.5f}, Pitch(-90.0f), {0, 0, -2}, {}, 2.0f, 1.125f, {0, 1.5f, -0.5f});
        V a, b, n;
        Ends(down.beam, a, b, n);
        Check(down.beam.on && std::fabs(menulaser::Length(n) - 1.0f) < 1e-4f && std::isfinite(n.x), "looking straight down the beam: still a frame");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
