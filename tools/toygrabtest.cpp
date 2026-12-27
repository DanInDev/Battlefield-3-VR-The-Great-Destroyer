// toygrabtest: Night Shift's toy dinosaur in the player's hands (src/toygrab.h; weapon.txt "loosegrab"), without the game.
//   m  its draws and its place: this mesh's alone
//   w  whether it's still Campo's: his scene by its own track, a load after it, never on a guess
//   h  the hands: taken, passed, thrown, dropped, and what takes nothing
//   l  let go of (src/loose.cpp): thrown and dropped on a floor, every way up: at rest on it, never in it, never on its nose
//   d  its draw: the game's block moved; the game's own left out only while the mod draws it
//   r  its rows: a rigid place on each palm, before the hand and not in the wrist
//   c  hooked in
//   toygrabtest [<the checkout's folder>]

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include "../src/loose.h"
#include "../src/toygrab.h"
#include "../src/toyrows.h"

using namespace toygrab;

namespace {

int g_checks = 0, g_failed = 0;
void Report(const char* name, const char* what, bool ok, const char* format, ...) {
    char text[500];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += !ok;
    printf("%-4s %s  %s | %s\n", name, ok ? "PASS" : "FAIL", what, text);
}

// Its three rows by the game's own track (millers_dino, against its first place; turned by 143.8 degrees as he puts it down), s into his scene.
void Rows(const float* at, float degrees, float* m) {
    const float a = degrees / 57.29578f, c = std::cos(a), s = std::sin(a), r[12] = {c, 0, s, at[0], 0, 1, 0, at[1], -s, 0, c, at[2]};
    std::memcpy(m, r, sizeof(r));
}
void Track(double t, float* m) {
    float x = 0, y = 0, z = 0;
    if (t > 48.6 && t < 53.8)
        y = 0.6f * static_cast<float>(std::min({1.0, (t - 48.6) / 0.9, (53.8 - t) / 0.9})), x = 0.1f * static_cast<float>(std::sin(4.0 * t)), z = -0.074f * static_cast<float>((t - 48.6) / 5.2);
    else if (t >= 53.8)
        x = -0.009f, y = 0.001f, z = -0.074f;
    const float at[3] = {kPlace[0] + x, kPlace[1] + y, kPlace[2] + z};
    Rows(at, t <= 48.6 ? 0.0f : 143.8f, m);
}
// When it's free, watching from a second of the scene on (looking away between two others); below 0 never.
double FreeAt(Watch& w, double from, double awayFrom = 1e9, double awayTo = 1e9, double until = 200.0) {
    for (double t = from; t < until; t += 1.0 / 72.0) {
        if (t >= awayFrom && t < awayTo)
            continue;
        float m[12];
        Track(t, m);
        if (See(w, m, 1000.0 + t))
            return t;
    }
    return -1.0;
}

Hand H(float squeeze, bool near1 = true, bool empty = true, bool tracked = true) {
    Hand h;
    h.tracked = h.read = tracked, h.empty = empty, h.near_ = near1, h.squeeze = squeeze;
    return h;
}
Out Do(State& s, Hand left, Hand right, bool free = true, bool scene = false, float dt = 1.0f / 72.0f) {
    const Hand h[2] = {left, right};
    return toygrab::Step(s, h, dt, free, scene);
}

int Floor(void*, const float* at, loose::Plane* planes, int) {
    planes[0] = loose::Plane{};
    planes[0].point[0] = at[0], planes[0].point[1] = 0.0f, planes[0].point[2] = at[2];
    planes[0].normal[1] = 1.0f, planes[0].firm = true;
    return 1;
}
void Turn(std::mt19937& rng, float* m) {
    std::normal_distribution<float> n;
    float q[4], l = 0;
    for (float& v : q)
        v = n(rng), l += v * v;
    l = std::sqrt(l);
    for (float& v : q)
        v /= l;
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float r[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)};
    for (int i = 0; i < 3; ++i)
        for (int c = 0; c < 3; ++c)
            m[i * 4 + c] = r[i * 3 + c];
}
loose::Spec Body() {
    loose::Spec s{};
    s.name = "toy";
    std::memcpy(s.boxMin, kLo, 12), std::memcpy(s.boxMax, kHi, 12);
    s.massEmpty = kWeight, s.capacity = 1, s.bounce = 1.3f, s.keep = s.trueRest = true, s.hull = kHull, s.hullPoints = kHullPoints;
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    // m
    {
        const bool its = Which(7530, 0, 30120, 76480) && Which(7530, 0, 30120, 76480)->colour && Which(3222, 3222, 12888, 30832) && !Which(3222, 3222, 12888, 30832)->colour;
        const bool others = !Which(7530, 0, 30120, 76000) && !Which(7530, 3222, 30120, 76480) && !Which(16626, 0, 30120, 76480) && MayBe(3222, 0) && !MayBe(3222, 7530) && !MayBe(16626, 0);
        Report("m1", "its four draws and no other", its && others, "%d %d", its, others);
        float m[12] = {0, 0, 1, kPlace[0], 0, 1, 0, kPlace[1], -1, 0, 0, kPlace[2]}, off[12], big[12];
        std::memcpy(off, m, 48), std::memcpy(big, m, 48);
        off[3] += 4.5f;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                big[r * 4 + c] *= 1.2f;
        Report("m2", "only in its room, at its own size", Placed(m) && !Placed(off) && !Placed(big), "%d %d %d", Placed(m), Placed(off), Placed(big));
        Report("m3", "the word", kDefault == 2 && Value(" 1") == 1 && Value(" 2\r\n") == 2 && Value(" 3") == 3 && Value(" 4") == 2 && Value("\t0") == 0 && Value(" 7") == 2 && Value("") == 2 && Value(" 12") == 2, "the toy without a line");
    }
    // w
    {
        Watch all, half, late, away, held;
        const double a = FreeAt(all, 0.0), b = FreeAt(half, 40.0), c = FreeAt(late, 60.0), d = FreeAt(away, 0.0, 45.0, 58.0), e = FreeAt(held, 50.0);
        Report("w1", "free once he has put it down and it has stood 2 s", a > 55.8 && a < 57.5 && b > 55.8 && b < 57.5, "watched from the start %.1f s, from 40 s %.1f s (put down at 53.8)", a, b);
        Report("w2", "never where it was only ever seen standing", c < 0.0, "a level loaded after his scene: %.1f", c);
        Report("w3", "his back turned while he had it: by how far and how turned it stands from before", d > 58.0 && d < 61.0, "%.1f s (seen again from 58)", d);
        Report("w4", "first seen in his hand", e > 55.8 && e < 57.5, "%.1f s", e);
        Again(all);
        const double again = FreeAt(all, 60.0);
        Again(all);
        const double replay = FreeAt(all, 0.0);
        Report("w5", "a new life: free where he put it before, his again where it stood at first", again > 61.9 && again < 63.0 && replay > 55.8, "after his scene %.1f s (from 60), from its start %.1f s", again, replay);
        // A life begun behind his scene (the checkpoint written as it ends): it stands as it did before it, so only where the life began says so.
        const float room[3] = {37.57f, 73.6f, -130.07f}, sewers[3] = {65.15f, 61.6f, -64.71f}, hall[3] = {51.43f, 73.6f, -109.45f}, roof[3] = {151.0f, 76.4f, -129.7f};
        Watch behind;
        behind.behind = Behind(room, 1.0);
        const double at0 = FreeAt(behind, 0.0, 1e9, 1e9, 40.0);
        Again(behind);
        const bool kept = behind.behind;
        const double his = FreeAt(behind, 0.0, 1e9, 1e9, 40.0);
        Report("w8", "a life begun in his room is behind his scene: free as it stands there 2 s; one begun in the sewers or past it isn't, nor one whose place is read too soon or too late",
               at0 > 1.9 && at0 < 2.2 && !kept && his < 0.0 && Behind(hall, 1.0) && !Behind(sewers, 1.0) && !Behind(roof, 1.0) && !Behind(room, 0.5) && !Behind(room, 25.0), "free at %.1f s; the next life %s, %.1f",
               at0, kept ? "still so" : "asked anew", his);
        // Held still in the air for longer than 2 s, and trembling on the floor.
        Watch still;
        float at[3] = {kPlace[0], kPlace[1], kPlace[2]};
        float m[12];
        bool early = false;
        Rows(at, 0.0f, m);
        for (int i = 0; i < 200; ++i)
            early |= See(still, m, i * 0.02);
        at[1] += 0.55f, Rows(at, 0.0f, m);
        for (int i = 0; i < 400; ++i)
            early |= See(still, m, 4.0 + i * 0.02);
        Report("w6", "never free in the air, however still", !early, "%d", early);
        // The level has it somewhere else than the scene's track begins: put there in one picture as the scene starts, wherever and however turned. His till he has had it,
        // seen or not.
        int wrong = 0, late1 = 0, tries = 0;
        for (int k = 0; k < 48; ++k) {
            Watch s;
            const float by = 0.02f + 0.02f * static_cast<float>(k % 8), way = 0.7f * static_cast<float>(k);
            float level[3], r[12];
            Track(0.0, r);
            level[0] = r[3] + by * std::cos(way), level[1] = r[7], level[2] = r[11] + by * std::sin(way);
            Rows(level, 60.0f * static_cast<float>(k / 8), r);
            for (double t = -20.0; t < 0.0; t += 1.0 / 72.0)
                wrong += See(s, r, 1000.0 + t);
            const double seen = k % 2 ? FreeAt(s, 0.0) : FreeAt(s, 0.0, 45.0, 58.0);
            ++tries;
            wrong += seen >= 0.0 && seen < 55.0, late1 += seen < 0.0 || seen > 61.0;
        }
        Report("w7", "moved by the scene's first picture: never free by that, and free all the same once he has put it back", wrong == 0 && late1 == 0, "%d of %d too early, %d not", wrong, tries, late1);
    }
    // h
    {
        State s;
        Do(s, H(0), H(0));
        const Out t = Do(s, H(0), H(0.9f));
        const Out keep = Do(s, H(0), H(0.5f, false));
        const Out go = Do(s, H(0), H(0.1f, false));
        Report("h1", "taken at once by the grip, held to a light squeeze, let go of as it opens", t.event == Event::kTaken && t.side == 1 && keep.event == Event::kNone && go.event == Event::kThrown && s.where == Where::kLoose, "%d %d %d", (int)t.event, (int)keep.event, (int)go.event);
        Do(s, H(0), H(0));
        const Out left = Do(s, H(0.9f), H(0));
        Do(s, H(0.9f), H(0));
        const Out pass = Do(s, H(0.9f), H(0.9f));
        Report("h2", "taken again where it lies, by the left; over to the right", left.event == Event::kTaken && left.side == 0 && pass.event == Event::kPassed && s.side == 1, "%d %d", (int)left.event, (int)pass.event);
        State n;
        Do(n, H(0), H(0));
        const bool far1 = Do(n, H(0.9f, false), H(0.9f, true, false)).event == Event::kNone;
        const bool passing = Do(n, H(0.9f), H(0.9f)).event == Event::kNone;  // (both squeezed before they got there)
        State m;
        Do(m, H(0), H(0));
        const bool his = Do(m, H(0.9f), H(0.9f), false).event == Event::kNone;
        State p;
        Do(p, H(0), H(0));
        const bool scene = Do(p, H(0.9f), H(0.9f), true, true).event == Event::kNone;
        Report("h3", "nothing out of reach, by a full hand, a fist closed on its way, while it's Campo's, in a scene", far1 && passing && his && scene, "%d %d %d %d", far1, passing, his, scene);
        State u;
        Do(u, H(0), H(0));
        Do(u, H(0), H(0.9f));
        Event ev = Event::kNone;
        float gone = 0;
        while (ev == Event::kNone && gone < 5.0f)
            ev = Do(u, H(0), H(0, false, true, false), true, false, 0.1f).event, gone += 0.1f;
        State v;
        Do(v, H(0), H(0));
        Do(v, H(0), H(0.9f));
        const Out taken = Do(v, H(0), H(0.9f), true, true);
        Report("h4", "a hand not seen keeps it 2 s; a scene lets it fall", ev == Event::kDropped && gone > 1.9f && gone < 2.3f && taken.event == Event::kDropped, "%.1f s, %s", gone, taken.why);
        float body[12] = {1, 0, 0, 10, 0, 1, 0, 0.053f, 0, 0, 1, 5};
        const float by[3] = {10.10f, 0.05f, 5}, over[3] = {10.1f, 0.6f, 5.1f}, beside[3] = {10.3f, 0.5f, 5}, high[3] = {10, 1.0f, 5}, in[3] = {10, 0.05f, 5};
        Report("h5", "its reach", InReach(body, by, false) && !InReach(body, over, false) && InReach(body, over, true) && !InReach(body, beside, true) && !InReach(body, high, true) && BoxAway(body, in) == 0.0f, "10 cm from its box; an arm stretched down: from 75 cm over it");
    }
    // l
    {
        std::mt19937 rng(1223);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        const loose::Spec body = Body();
        int rested = 0, deep = 0, stands = 0, nose = 0, gone = 0;
        float worst = 0, slowest = 0;
        constexpr int kThrows = 300;
        for (int n = 0; n < kThrows; ++n) {
            loose::Clear();
            loose::Frame f;
            f.dt = 1.0f / 72.0f;
            f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
            f.floor = &Floor;
            f.eye[1] = 1.6f, f.look[1] = -1.0f;
            const float speed = n % 3 == 0 ? 0.0f : n % 3 == 1 ? 1.5f : 6.0f;
            for (auto& h : f.hands) {
                h.tracked = h.sensed = true;
                h.room[0] = h.room[5] = h.room[10] = 1.0f, h.room[7] = 1.2f;
                for (int c = 0; c < 3; ++c)
                    h.velocity[c] = u(rng) * speed, h.spin[c] = u(rng) * speed * 1.5f;
            }
            float bone[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            if (n % 5)
                Turn(rng, bone);
            bone[7] = 1.1f;
            const int id = loose::ReleaseBy(body, 20, bone, 0, f, n & 1);
            bool rest = false;
            float at[12] = {}, low = 1.0f, took = 0;
            for (int i = 0; i < 72 * 15 && id && !rest; ++i) {
                const loose::Result& r = loose::Step(f);
                took += f.dt;
                gone += r.gone;
                for (int p = 0; p < r.poses; ++p)
                    if (r.pose[p].id == id) {
                        std::memcpy(at, r.pose[p].bone, 48);
                        rest = r.pose[p].resting;
                    }
            }
            for (const auto& h : kHull)
                low = std::min(low, at[4] * h[0] + at[5] * h[1] + at[6] * h[2] + at[7]);
            rested += rest, deep += low < -0.0015f || low > 0.0015f, worst = std::max(worst, std::fabs(low)), slowest = std::max(slowest, took);
            stands += rest && at[5] > 0.95f, nose += rest && std::fabs(at[6]) > 0.9f;
        }
        Report("l1", "thrown and dropped every way up: comes to rest", rested == kThrows && !gone, "%d of %d, the slowest %.1f s, %d gone", rested, kThrows, slowest, gone);
        Report("l2", "on the floor, never in it nor over it", deep == 0, "the worst %.2f mm", worst * 1000);
        Report("l3", "standing or on a side, never on its nose or its tail", nose == 0 && stands > 0, "%d standing, %d on an end", stands, nose);
        loose::Clear();
    }
    // d
    {
        float block[kMatrices * 12], out[kMatrices * 12], to[12] = {0, 1, 0, 3, 1, 0, 0, 4, 0, 0, -1, 5};
        for (int i = 0; i < kMatrices * 12; ++i)
            block[i] = 0.01f * i;
        const float own[12] = {1, 0, 0, kPlace[0], 0, 1, 0, kPlace[1], 0, 0, 1, kPlace[2]};
        std::memcpy(block, own, 48), std::memcpy(block + 36, own, 48);
        block[50] = NAN;
        const bool ok = Moved(block, to, out);
        Report("d1", "its place in the game's block (and the frame before's beside it) made the new one, the rest as it was, no broken number", ok && !memcmp(out, to, 48) && !memcmp(out + 36, to, 48) && !memcmp(out + 12, block + 12, 96) && out[50] == 0.0f && out[51] == block[51], "%d", ok);
        const bool rules = !LeftOut(Where::kGame, true, 100, 100, 100) && LeftOut(Where::kHand, true, 100, 100, 0) && LeftOut(Where::kHand, true, 200, 100, 199) && !LeftOut(Where::kHand, true, 200, 100, 190) && !LeftOut(Where::kLoose, false, 100, 100, 100);
        Report("d2", "the game's own left out only while the mod draws it", rules, "%d", rules);
    }
    // r
    for (int side = 0; side < 2; ++side) {
        const float* m = toyrows::kHold[side];
        float worst = 0;
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b)
                worst = std::max(worst, std::fabs(m[a] * m[b] + m[4 + a] * m[4 + b] + m[8 + a] * m[8 + b] - (a == b ? 1.0f : 0.0f)));
        const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
        const float apart = std::fabs(toyrows::kHold[0][3] + toyrows::kHold[1][3]) + std::fabs(toyrows::kHold[0][7] - toyrows::kHold[1][7]) + std::fabs(toyrows::kHold[0][11] - toyrows::kHold[1][11]);
        Report(side ? "r2" : "r1", side ? "the right's place a turn, no mirror" : "the left's place a turn, no mirror", worst < 1e-4f && det > 0.999f && apart < 0.02f, "off by %.6f, determinant %.4f, the two hands' %.1f mm apart", worst, det, apart * 1000);
    }
    // c
    const auto source = [&](const char* name) {
        std::ifstream in(root + "\\" + name, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), {});
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        return text;
    };
    const auto count = [](const std::string& text, const char* what) {
        int n = 0;
        for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
            ++n;
        return n;
    };
    const std::string skin = source("src\\skin.cpp"), hands = source("src\\hands.cpp"), grenades = source("src\\grenades.cpp");
    const std::string draw = source("src\\toygrabdraw.inl");
    if (skin.empty())
        printf("c1   SKIP  no source here\n");
    else {
        const bool draws = count(skin, "ToyLeftOut(which, ctx, count, start, base, false)") == 1 && count(skin, "ToyLeftOut(which, ctx, count, start, 0, true)") == 1 && count(skin, "    DrawToy(which, ctx);") == 1 && count(skin, "toygrabrun::WantsWhole(data)") == 1;
        const bool words = count(skin, "toygrabrun::ReadWord(nullptr);") == 1 && count(skin, "toygrabrun::ReadWord(text);") == 1;
        const bool body = count(hands, "ToyHands(gi, go, f);") == 1 && count(hands, "toygrabrun::Holding(s)") == 3 && count(hands, "toygrabrun::BeforeStep(f);") == 1 && count(hands, "toygrabrun::AfterStep(r, f);") == 1 && count(hands, "toygrabrun::Clear();") == 1 &&
                          count(hands, "toygrabrun::HoldOut(fromHead, solidLift, true)") == 1 && count(hands, "ToyFingersLeft(t, onSkin);") == 1 && count(hands, "toygrabrun::GripTable(1, charge, share)") == 1 && count(grenades, "toygrabrun::Holding(hand)") == 1;
        Report("c2", "in a hand that isn't drawn just now it's drawn where that was", count(draw, "else if (inHand = false; !t.haveDrawnFromWorld || !t.seenHaveOrigin)") == 1, "read from skin.cpp's side");
        Report("c1", "hooked in: its draws, the word, the hands, the ground", draws && words && body, "%d %d %d", draws, words, body);
    }
    printf("toygrabtest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
