// The gun outside of what it meets while he moves (src/gunslide.h), in solidtest's made-up world (tools/solidtest.cpp taken in whole, its main left out): he walks, runs, turns, backs off and
// strafes with a capsule's body through an office's door, along walls, round pillars, between parked cars, at 30, 72 and 144 pictures a second, the game's camera smooth (as in the game) or by
// its 30 ticks. In every picture:
//   in      how deep the drawn barrel is in anything, against how far it went in that picture (what's allowed: his speed times one picture, and half a centimetre)
//   stuck   how long it's drawn elsewhere than in the hands with nothing in the hands' way any more (what's allowed: the answers' lateness and the tenth of a second it comes back in)
//   far     how much further from the hands it is than drawn straight back along its own barrel would be
//   jump    a step of the drawn gun, off both the world and the hands and past his own: over 3 cm, faster than kFast and his own of just before, and more than its share of a way over that takes a tenth of a second is a sudden one
// Usage: slideguntest [row [rate]] (with a rate: that row picture by picture). The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include <array>
#include <chrono>

namespace {

const char* g_only = nullptr;
bool g_faces = false;
int g_late = 1;
bool g_leftHanded = false;  // the gun in the left hand: from that shoulder
float g_trace = 0.0f;  // (the rate whose pictures are printed)

struct Vec {
    float x, y;
};

// Him: a body 0.3 m round, kept out of what stands from his knees up.
constexpr float kBody = 0.30f;

struct Course {
    const char* what;
    std::vector<Box> boxes;                       // x to his right, y up from his feet, z back (from where he starts)
    float grip[3] = {0.12f, 1.42f, -0.25f};
    float way[3] = {0, 0, -1};
    float muzzle = 0.78f;
    float seconds = 3.0f;
    float farther = 0.16f;                        // than straight back, for a moment on its way round (run past at 5.5 m/s: more)
    float deeper = 0.005f;                        // in it over his own step
    bool whole = true;                            // its handguard, its magazine, its stock and its muzzle's end too, as in the game (Sim::Part's places; a pistol's own), their lines from the bore at the hand
    float thirty = 0.055f;                        // ... and so much more at 30 a second: where it'll be in the next picture can't be known
    float partsDeeper = -1.0f;                    // ... those in it over his own step (-: as the barrel, and a centimetre)
    float down = 0.0f;                            // crouched, lying: the room so much lower
    int loseEvery = 0, spendEvery = 0;            // every so many-th ray lost; every so many-th fan's time spent before all its rays were cast
    bool prone = false;                           // ... lying: the floor carries it (solid.h's StepFloor)
    std::function<void(Sim&, float, float*, float&)> go;  // the time -> his wish (m/s, the course's x and z), his turn (degrees a second)
};

struct Told {
    float parts = 0.0f, in = 0.0f, over = 0.0f, stuck = 0.0f, far_ = 0.0f, jump = 0.0f, sudden = 0.0f, most = 0.0f, at[4] = {};
    int inside = 0, jumps = 0, held = 0, frames = 0, wrong = 0;
    bool finite = true;
};

Box At(const Sim& s, const Box& b) {
    Box c = b;
    c.at[0] += static_cast<float>(s.body[0]), c.at[1] += static_cast<float>(s.body[1]), c.at[2] += static_cast<float>(s.body[2]);
    return c;
}
Box Make(float x, float y, float z, float hx, float hy, float hz, float yaw = 0.0f, uint32_t entity = 1) {
    Box b;
    b.at[0] = x, b.at[1] = y, b.at[2] = z, b.half[0] = hx, b.half[1] = hy, b.half[2] = hz;
    b.yaw = yaw * kDeg, b.entity = entity;
    return b;
}

// How deep a place is in a box (0 outside).
float DeepIn(const Box& b, const float* p) {
    float axis[3][3];
    Axes(b, axis);
    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]};
    float least = 1e9f;
    for (int k = 0; k < 3; ++k)
        least = std::fmin(least, b.half[k] - std::fabs(Dot(d, axis[k])));
    return std::fmax(least, 0.0f);
}
float DeepIn(const std::vector<Box>& boxes, const float* a, const float* b) {
    float most = 0.0f;
    const int n = 80;
    for (int k = 0; k <= n; ++k) {
        const float p[3] = {a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n, a[2] + (b[2] - a[2]) * k / n};
        for (const Box& x : boxes)
            most = std::fmax(most, DeepIn(x, p));
    }
    return most;
}

// Whether the line comes nearer anything than so much.
bool NearTo(const std::vector<Box>& boxes, const float* a, const float* b, float gap) {
    std::vector<Box> wide = boxes;
    for (Box& x : wide)
        for (float& h : x.half)
            h += gap;
    return DeepIn(wide, a, b) > 0.0f;
}

// A pistol's parts: its slide's front, its magazine in the grip, its slide's back.
std::vector<solid::Probe> PistolParts(float muzzle) {
    const float at[3][4][3] = {{{-0.01f, 0.03f, muzzle}, {0.01f, 0.03f, muzzle}, {-0.01f, 0.06f, muzzle}, {0.01f, 0.06f, muzzle}},
                               {{-0.012f, -0.09f, -0.03f}, {0.012f, -0.09f, -0.03f}, {-0.012f, -0.09f, 0.02f}, {0.012f, -0.09f, 0.02f}},
                               {{-0.012f, 0.03f, -0.05f}, {0.012f, 0.03f, -0.05f}, {-0.012f, 0.06f, -0.05f}, {0.012f, 0.06f, -0.05f}}};
    std::vector<solid::Probe> parts(3);
    for (int k = 0; k < 3; ++k)
        for (solid::Probe& p = parts[k]; p.n < 4; ++p.n)
            for (int i = 0; i < 3; ++i)
                p.points[p.n][i] = at[k][p.n][i], p.at[i] += at[k][p.n][i] / 4.0f;
    return parts;
}

Told Walk(const Course& c, float hz, int late, bool smooth, float noise = 0.0005f) {
    Sim s;
    if (g_leftHanded)
        s.shoulderX = -0.18f;
    if (c.muzzle < 0.5f)
        s.ownParts = PistolParts(c.muzzle);
    s.loseEvery = c.loseEvery, s.spendEvery = c.spendEvery;
    s.haveUnder = c.whole, s.under[2] = c.muzzle * 0.7f;
    s.hz = hz, s.late = late, s.smooth = smooth, s.noise = noise;
    s.words.gun = true;
    s.muzzle = c.muzzle;
    s.parts = c.whole, s.prone = c.prone;
    std::memcpy(s.grip, c.grip, sizeof(s.grip)), std::memcpy(s.way, c.way, sizeof(s.way));
    const double start[3] = {s.body[0], s.body[1], s.body[2]};
    for (const Box& b : c.boxes)
        s.boxes.push_back(At(s, b));
    s.body[1] -= c.down, s.bodyDrawn[1] -= c.down;
    s.Run(0.6f);
    Told t;
    float drawnWas[3] = {}, moveWas[3] = {}, tipWas[3] = {}, gripWas[3] = {}, freeFor = 0.0f;
    bool have = false;
    std::vector<float> needs;
    std::vector<std::array<float, 5>> moves;  // (and the step past his own)
    for (int n = 0; n < static_cast<int>(c.seconds * hz); ++n) {
        const float time = n / hz;
        float wish[2] = {}, turn = 0.0f;
        c.go(s, time, wish, turn);
        // His body: out of what it's in.
        double to[2] = {s.body[0] + wish[0] / hz, s.body[2] + wish[1] / hz};
        for (int pass = 0; pass < 3; ++pass)
            for (const Box& b : s.boxes) {
                if (b.at[1] + b.half[1] < start[1] + 0.35 || b.at[1] - b.half[1] > start[1] + 1.7 - c.down)
                    continue;
                float axis[3][3];
                Axes(b, axis);
                const float d[3] = {static_cast<float>(to[0] - b.at[0]), 0.0f, static_cast<float>(to[1] - b.at[2])};
                const float u = Dot(d, axis[0]), v = Dot(d, axis[2]);
                const float nu = u - solid::Within(u, -b.half[0], b.half[0]), nv = v - solid::Within(v, -b.half[2], b.half[2]);
                const float off = std::hypot(nu, nv);
                if (off > 1e-5f && off < kBody) {
                    const float by = (kBody - off) / off;
                    for (int i = 0; i < 2; ++i)
                        to[i] += (axis[0][i * 2] * nu + axis[2][i * 2] * nv) * by;
                }
            }
        s.walk[0] = static_cast<float>(to[0] - s.body[0]) * hz, s.walk[2] = static_cast<float>(to[1] - s.body[2]) * hz;
        s.stickTurn = turn;
        s.Frame();
        ++t.frames;
        t.finite = t.finite && s.finite;
        float drawnGrip[3], move[3];
        for (int i = 0; i < 3; ++i)
            move[i] = s.drawnTip[i] - s.realTip[i], drawnGrip[i] = s.realGrip[i] + move[i];
        const float in = DeepIn(s.boxes, drawnGrip, s.drawnTip);
        float parts = 0.0f;
        const float real = DeepIn(s.boxes, s.realGrip, s.realTip);
        const float step = have ? std::fmax(solid::Apart(tipWas, s.realTip), solid::Apart(gripWas, s.realGrip)) : 0.0f;
        bool wholeIn = false;  // (as the hands have it)
        for (int k = 0; c.whole && k < 3; ++k) {
            const solid::Probe p = s.ownParts.empty() ? Sim::Part(k) : s.ownParts[k];
            for (int i = 0; i < p.n; ++i) {
                float at[3], own[3];
                solid::Place(s.drawnGun, p.points[i], at);
                for (int j = 0; j < 3; ++j)
                    at[j] += s.drawnOrigin[j], own[j] = at[j] - move[j];
                parts = std::fmax(parts, DeepIn(s.boxes, drawnGrip, at));
                wholeIn = wholeIn || NearTo(s.boxes, s.realGrip, own, 0.025f + step * 1.5f);
            }
        }
        t.held += s.moved;
        t.most = std::fmax(t.most, solid::Length(move));
        t.in = std::fmax(t.in, in);
        if (in > 0.003f)
            ++t.inside;
        if (in - step * late > t.over)  // (seen so many pictures late)
            t.over = in - step * late, t.at[0] = time;
        t.parts = std::fmax(t.parts, parts - step * late);
        // Free: neither the barrel nor the arm to it through anything.
        const float shoulderRoom[3] = {s.shoulderX, 1.4f, 0.05f};
        float shoulder[3];
        s.ToWorld(shoulderRoom, shoulder);
        ground::SweepHit hit;
        const bool arm = Cast(s.boxes, shoulder, s.realGrip, hit), barred = real > 0.0f || Cast(s.boxes, s.realGrip, s.realTip, hit);
        freeFor = arm || wholeIn || NearTo(s.boxes, s.realGrip, s.realTip, 0.025f + step * 1.5f) ? 0.0f : freeFor + 1.0f / hz;
        if (solid::Length(move) > 0.004f && freeFor > t.stuck)
            t.stuck = freeFor, t.at[1] = time;
        // Further than straight back to where the barrel first meets something.
        if (barred && !arm && Cast(s.boxes, s.realGrip, s.realTip, hit)) {
            needs.push_back((1.0f - hit.along) * c.muzzle + 0.03f);
            // (The most of the last tenth of a second and an answer: it comes back over that.)
            float need = 0.0f;
            for (size_t k = needs.size() - std::min(needs.size(), static_cast<size_t>((solid::kOver + 0.03f) * hz + 1.0f)); k < needs.size(); ++k)
                need = std::fmax(need, needs[k]);
            const float by = solid::Length(move) - need;
            if (by > t.far_)
                t.far_ = by, t.at[2] = time;
        }
        // The drawn hand past a wall his own is before.
        t.wrong += !arm && Cast(s.boxes, shoulder, drawnGrip, hit) && DeepIn(s.boxes, shoulder, drawnGrip) > 0.02f + step;
        moves.push_back({move[0], move[1], move[2], 0.0f, step});
        if (have) {
            const float off = std::fmin(solid::Apart(move, moveWas), solid::Apart(s.drawnTip, drawnWas)) - step;
            if (off > t.jump)
                t.jump = off, t.at[3] = time;
            moves.back()[3] = off;
        }
        if (g_trace == hz && late == g_late && smooth)
            std::printf("%6.3f body (%6.2f %6.2f) yaw %5.0f  real %5.1f cm in  drawn %5.1f cm in (its parts %5.1f)  moved %5.1f (%5.1f %5.1f %5.1f)  arm %d grip in %d  at %d arm at %d held %d by %d  over %.2f\n", time, s.body[0] - start[0], s.body[2] - start[2],
                        s.bodyYaw / kDeg, real * 100, in * 100, parts * 100, solid::Length(move) * 100, move[0] * 100, move[1] * 100, move[2] * 100, arm, s.world.gripIn, s.world.slide.at, s.world.slide.armAt, s.world.slide.held,
                        s.world.slide.held >= 0 ? s.world.slide.patch[s.world.slide.held].by : -1, s.world.slide.left);
        for (int k = 0; g_trace == hz && late == g_late && smooth && g_faces && k < solid::Slide::kPatches; ++k)
            if (const solid::Patch& p = s.world.slide.patch[k]; p.have)
                std::printf("         %d: (%6.2f %6.2f %6.2f) out (%5.2f %5.2f %5.2f) seen %3d ms ago, met (%5.2f %5.2f), sides %d %5.2f, %d %5.2f, %d %5.2f, %d %5.2f, by %d\n", k, p.at[0] - start[0], p.at[1] - start[1], p.at[2] - start[2], p.normal[0], p.normal[1],
                            p.normal[2], static_cast<int>(100000.0 + s.time * 1000.0) - static_cast<int>(p.seen), p.met[0], p.met[1], p.side[0].known, p.side[0].to, p.side[1].known, p.side[1].to, p.side[2].known, p.side[2].to, p.side[3].known,
                            p.side[3].to, p.by);
        for (int k = 0; g_trace == hz && late == g_late && smooth && g_faces && k < s.world.asks; ++k) {
            const ground::Segment& q = s.world.ask[k];
            std::printf("         ask %2d (%6.2f %6.2f %6.2f) to (%6.2f %6.2f %6.2f)\n", q.tag, q.from[0] - start[0], q.from[1] - start[1], q.from[2] - start[2], q.to[0] - start[0], q.to[1] - start[1], q.to[2] - start[2]);
        }
        std::memcpy(drawnWas, s.drawnTip, sizeof(drawnWas)), std::memcpy(moveWas, move, sizeof(moveWas)), std::memcpy(tipWas, s.realTip, sizeof(tipWas)), std::memcpy(gripWas, s.realGrip, sizeof(gripWas));
        have = true;
    }
    const int window = static_cast<int>(0.12f * hz + 0.99f), all = static_cast<int>(moves.size());
    for (int n = 0; n < all; ++n) {
        float whole = 0.0f, own = 0.0f;
        for (int k = std::max(0, n - window); k <= std::min(all - 1, n + window); ++k)
            whole = std::fmax(whole, solid::Apart(moves[n].data(), moves[k].data())), own = std::fmax(own, k <= n ? moves[k][4] : 0.0f);
        if (moves[n][3] > 0.03f && moves[n][3] > std::fmax(whole * (hz < 60.0f ? 0.8f : hz < 100.0f ? 0.45f : 0.35f), 0.01f + solid::kFast / hz + own)) {
            if (!t.jumps++)
                t.sudden = n / hz;
        }
    }
    return t;
}

void Judge(const char* row, const Course& c) {
    char id[12];
    std::snprintf(id, sizeof(id), "%s%s", row, g_leftHanded ? "L" : "");
    if (g_only && std::strcmp(g_only, id) != 0)
        return;
    for (const float hz : {30.0f, 72.0f, 144.0f})
        for (const bool smooth : {true, false}) {
            Told t;
            for (const int late : {1, 2}) {
                const Told one = Walk(c, hz, late, smooth);
                t.frames += one.frames, t.held += one.held, t.inside += one.inside, t.jumps += one.jumps, t.wrong += one.wrong;
                if (one.over > t.over)
                    t.at[0] = one.at[0];
                if (one.stuck > t.stuck)
                    t.at[1] = one.at[1];
                if (one.far_ > t.far_)
                    t.at[2] = one.at[2];
                if (one.jump > t.jump)
                    t.at[3] = one.at[3];
                if (one.jumps && !t.sudden)
                    t.sudden = one.sudden;
                t.parts = std::fmax(t.parts, one.parts), t.in = std::fmax(t.in, one.in), t.over = std::fmax(t.over, one.over), t.stuck = std::fmax(t.stuck, one.stuck), t.far_ = std::fmax(t.far_, one.far_), t.jump = std::fmax(t.jump, one.jump);
                t.most = std::fmax(t.most, one.most), t.finite = t.finite && one.finite;
            }
            const float free = solid::kOver + 5.0f / hz + (smooth ? 0.0f : 1.0f / 30.0f);
            // (By ticks, as no camera of the game's is: he leaps 30 times a second, what's between can't be known; only that it's held and let go.)
            const bool pass = smooth ? t.over < c.deeper + (hz < 60.0f ? c.thirty : 0.0f) && t.parts < (c.partsDeeper < 0.0f ? c.deeper + 0.01f : c.partsDeeper) + (hz < 60.0f ? c.thirty + 0.02f : 0.0f) && t.stuck <= free && t.finite && (t.wrong == 0 || hz < 60.0f) && t.jumps == 0 && t.far_ < c.farther : t.over < 0.21f && t.stuck <= free && t.finite;
            Report(id, c.what, pass, "%.0f a second%s: held in %d of %d; in at the most %.1f cm (in %d), %.1f over his own step (%.2f s), its parts %.1f; free and not in his hands %.0f ms (%.2f s; %.0f allowed); %.1f cm further than straight back (%.2f s), %.1f cm at the most; "
                   "the most in a picture %.1f cm (%.2f s), %d sudden (%.2f s); beyond a wall %d",
                   hz, smooth ? "" : ", by ticks", t.held, t.frames, t.in * 100, t.inside, t.over * 100, t.at[0], t.parts * 100, t.stuck * 1000, t.at[1], free * 1000, t.far_ * 100, t.at[2], t.most * 100, t.jump * 100, t.at[3], t.jumps, t.sudden, t.wrong);
        }
}

const float kAcross[3] = {0.8f, 0, -0.6f}, kLeft[3] = {-0.8f, 0, -0.6f}, kAside[3] = {1.0f, 0, -0.05f}, kDown[3] = {0.1f, -0.5f, -0.86f};

// An office's door: a wall 36 cm thick, the opening 0.9 m, its middle so far ahead.
std::vector<Box> Door(float ahead) {
    return {Make(-2.45f, 1.3f, -ahead, 2.0f, 1.6f, 0.18f, 0, 11), Make(2.45f, 1.3f, -ahead, 2.0f, 1.6f, 0.18f, 0, 12), Make(0, 2.5f, -ahead, 0.45f, 0.4f, 0.18f, 0, 13)};
}

// The rifle is 1.03 m long and the door 0.9 m wide: across it 13 cm of the gun are in one of its jambs whatever's done, and that's its stock, never its barrel; and the gaps at both ends.
constexpr float kTooLong = 0.165f;

void Doors() {
    struct Hold {
        const char* what;
        float way[3], grip[3], muzzle;
    };
    const Hold holds[] = {{"ahead", {0, 0, -1}, {0.12f, 1.42f, -0.25f}, 0.78f},          {"across to the right", {0.8f, 0, -0.6f}, {0.12f, 1.42f, -0.25f}, 0.78f},
                          {"across to the left", {-0.8f, 0, -0.6f}, {0.12f, 1.42f, -0.25f}, 0.78f}, {"right out to the side", {1, 0, -0.05f}, {0.12f, 1.42f, -0.25f}, 0.78f},
                          {"held out in one hand", {0.3f, 0, -0.95f}, {0.55f, 1.3f, -0.20f}, 0.78f}, {"a pistol held out to the side", {0.9f, 0, -0.4f}, {0.50f, 1.4f, -0.20f}, 0.20f},
                          {"down, low", {0.5f, -0.5f, -0.7f}, {0.15f, 1.2f, -0.25f}, 0.78f}};
    int k = 0;
    static char names[64][160];
    for (const Hold& h : holds) {
        int v = 0;
        for (const float speed : {1.4f, 3.0f, 5.5f, -2.0f}) {
            Course c;
            std::snprintf(names[k], sizeof(names[k]), "through a door %s, the gun %s", speed < 0 ? "backwards" : speed > 5 ? "sprinting" : speed > 2 ? "at full stick" : "at half stick", h.what);
            c.what = names[k];
            c.boxes = Door(speed < 0 ? -1.5f : 1.5f);
            std::memcpy(c.way, h.way, sizeof(c.way)), std::memcpy(c.grip, h.grip, sizeof(c.grip)), c.muzzle = h.muzzle;
            c.partsDeeper = h.muzzle > 0.5f ? kTooLong : -1.0f;
            c.seconds = 3.5f / std::fabs(speed), c.farther = speed > 5 ? 0.26f : speed < 0 && h.muzzle < 0.5f ? 0.17f : 0.16f;  // (17: it waits for a ray before it goes aside, gunslide.h's kGoes)
            c.go = [speed](Sim&, float, float* wish, float&) { wish[1] = -speed; };
            char id[8];
            std::snprintf(id, sizeof(id), "D%d%c", static_cast<int>(&h - holds) + 1, 'a' + v);
            Judge(id, c);
            ++k, ++v;
        }
        // Turning in it, half a turn a second; standing in it and turning; strafing through with the wall before him.
        for (int kind = 0; kind < 3; ++kind) {
            Course c;
            std::snprintf(names[k], sizeof(names[k]), "%s, the gun %s", kind == 0 ? "through a door, turning 180 degrees a second in it" : kind == 1 ? "standing in a door, turning 180 degrees a second" : "strafing past a door along its wall", h.what);
            c.what = names[k];
            c.boxes = Door(kind == 2 ? 0.7f : kind == 1 ? 0.0f : 1.2f);
            if (kind == 2)
                for (Box& b : c.boxes)
                    b.at[0] += 1.5f;
            std::memcpy(c.way, h.way, sizeof(c.way)), std::memcpy(c.grip, h.grip, sizeof(c.grip)), c.muzzle = h.muzzle;
            c.partsDeeper = h.muzzle > 0.5f ? kTooLong : -1.0f;
            c.seconds = kind == 1 ? 4.0f : 2.4f;
            c.go = [kind](Sim&, float t, float* wish, float& turn) {
                if (kind == 0)
                    wish[1] = -1.5f, turn = t > 0.5f && t < 1.6f ? (t < 1.05f ? 180.0f : -180.0f) : 0.0f;
                else if (kind == 1)
                    turn = t > 0.3f ? 180.0f : 0.0f;
                else
                    wish[0] = 1.5f;
            };
            // (The hand itself, half a metre out, swept through a jamb at 2 m/s: which side of it is out is known only once its edges are, two answers on.)
            if (kind == 1 && h.grip[0] > 0.4f)
                c.deeper = 0.13f;
            char id[8];
            std::snprintf(id, sizeof(id), "D%d%c", static_cast<int>(&h - holds) + 1, 'e' + kind);
            Judge(id, c);
            ++k;
        }
    }
}

void Walls() {
    const auto walk = [](float x, float z, float turn = 0.0f) {
        return [=](Sim&, float t, float* wish, float& by) { wish[0] = x, wish[1] = z, by = t > 0.4f ? turn : 0.0f; };
    };
    {
        Course c;
        c.what = "up to a wall at 1.5 m/s, on against it";
        c.boxes = {Make(0, 1.3f, -2.1f, 6, 2, 0.1f)};
        c.go = walk(0, -1.5f);
        Judge("L1", c);
        c.what = "up to a wall sprinting", c.go = walk(0, -5.5f), c.seconds = 1.5f;
        Judge("L2", c);
        c.what = "along a wall with the muzzle against it", c.boxes = {Make(0, 1.3f, -0.75f, 12, 2, 0.1f)}, c.go = walk(1.5f, -0.5f), c.seconds = 3.0f;
        Judge("L3", c);
        c.what = "along a wall beside him sprinting, the gun toward it", c.boxes = {Make(0.65f, 1.3f, 0, 0.1f, 2, 30)}, std::memcpy(c.way, kAcross, 12), c.go = walk(0.3f, -5.5f);
        Judge("L4", c);
        c.what = "along a wall whose corner he turns, the gun toward it", c.boxes = {Make(0.95f, 1.3f, 0, 0.4f, 2, 2.0f)}, c.go = walk(0.0f, -1.5f), c.seconds = 2.5f;
        Judge("L5", c);
        c.what = "before a wall, turning 180 degrees a second", c.boxes = {Make(0, 1.3f, -0.55f, 6, 2, 0.1f)}, std::memcpy(c.way, Course{}.way, 12), c.go = walk(0, 0, 180), c.seconds = 4.4f;
        Judge("L6", c);
        c.what = "backwards away from a wall", c.go = walk(0, 1.5f), c.seconds = 2.0f;
        Judge("L7", c);
        c.what = "in a passage 1.1 m wide, turning as he walks", c.boxes = {Make(-0.65f, 1.3f, 0, 0.1f, 2, 30), Make(0.65f, 1.3f, 0, 0.1f, 2, 30)}, c.go = walk(0, -1.5f, 120), c.seconds = 6.0f;
        Judge("L8", c);
        c.what = "into a room's corner and along it", c.boxes = {Make(0, 1.3f, -1.5f, 6, 2, 0.1f), Make(1.2f, 1.3f, 0, 0.1f, 2, 6)}, c.go = walk(1.0f, -1.0f, 40), c.seconds = 4.0f;
        c.deeper = 0.03f;  // (drawn back by most of a rifle's length in a corner, what's behind the hand is met by a later ray)
        Judge("L9", c);
    }
    static char names[40][120];
    int k = 0;
    for (const float wide : {0.05f, 0.15f, 0.25f})
        for (const float off : {0.55f, 0.15f, -0.35f})
            for (const float speed : {1.5f, 5.5f}) {
                Course c;
                std::snprintf(names[k], sizeof(names[k]), "past a pillar %.0f cm wide, %.0f cm to his %s, %s", wide * 200, std::fabs(off) * 100, off > 0 ? "right" : "left", speed > 5 ? "sprinting" : "walking");
                c.what = names[k];
                c.boxes = {Make(off, 1.3f, -2.0f, wide, 2, wide)};
                std::memcpy(c.way, off > 0 ? kAcross : kLeft, 12);
                if (off > 0.0f && off < 0.3f)
                    std::memcpy(c.way, Course{}.way, 12);
                c.go = walk(0, -speed), c.seconds = 4.0f / speed, c.farther = speed > 5 ? 0.26f : 0.16f;
                char id[8];
                std::snprintf(id, sizeof(id), "P%d", ++k);
                Judge(id, c);
            }
    for (int kind = 0; kind < 4; ++kind) {
        Course c;
        c.what = kind == 0 ? "round a pillar, strafing with the gun at it" : kind == 1 ? "strafing past a post, the gun ahead" : kind == 2 ? "sprinting sideways past a post, the gun ahead" : "a post 4 cm wide, strafing slowly";
        const float half = kind == 0 ? 0.25f : kind == 3 ? 0.02f : 0.05f;
        c.boxes = {Make(kind == 0 ? 0.12f : 1.0f, 1.3f, -0.75f, half, 2, half)};
        if (kind == 0)
            c.go = [](Sim& s, float t, float* wish, float& turn) {
                // (round it, always facing it: his own way turned with him)
                const float a = s.bodyYaw;
                turn = t > 0.3f ? 90.0f : 0.0f;
                wish[0] = t > 0.3f ? std::cos(a) * 1.18f : 0.0f, wish[1] = t > 0.3f ? -std::sin(a) * 1.18f : 0.0f;
            },
            c.seconds = 4.0f;
        else
            c.go = walk(kind == 2 ? 5.5f : kind == 3 ? 0.4f : 1.5f, 0), c.seconds = kind == 2 ? 0.6f : kind == 3 ? 5.0f : 1.6f;
        char id[8];
        std::snprintf(id, sizeof(id), "Q%d", kind + 1);
        Judge(id, c);
    }
}

void Cars() {
    static char names[40][120];
    int k = 0;
    for (const float speed : {1.5f, 5.5f, -1.5f})
        for (int low = 0; low < 3; ++low) {
            Course c;
            std::snprintf(names[k], sizeof(names[k]), "between two parked cars %s%s", speed < 0 ? "backwards" : speed > 5 ? "sprinting" : "walking", low == 0 ? ", the gun over the bonnet" : low == 1 ? ", crouched" : ", crouched, the gun across");
            c.what = names[k++];
            const float z = speed < 0 ? 2.5f : -2.5f;
            c.boxes = {Make(-1.4f, 0.5f, z, 0.9f, 0.45f, 2.0f, 0, 31), Make(-1.4f, 1.15f, z, 0.75f, 0.25f, 1.0f, 0, 31), Make(1.4f, 0.5f, z, 0.9f, 0.45f, 2.0f, 0, 32), Make(1.4f, 1.15f, z, 0.75f, 0.25f, 1.0f, 0, 32)};
            c.down = low ? 0.6f : 0.0f;
            std::memcpy(c.way, low == 2 ? kAcross : low == 0 ? kDown : Course{}.way, 12);
            c.go = [speed](Sim&, float t, float* wish, float& turn) { wish[1] = -speed, turn = std::fabs(speed) < 2 && t > 1.0f && t < 2.0f ? (t < 1.5f ? 90.0f : -90.0f) : 0.0f; };
            c.seconds = 5.5f / std::fabs(speed);
            char id[8];
            std::snprintf(id, sizeof(id), "C%d", k);
            Judge(id, c);
        }
}

// Its magazine, its stock, its sides: a wall under the barrel, one along it, a table, someone standing there.
void Whole() {
    const auto walk = [](float x, float z, float turn = 0.0f) {
        return [=](Sim&, float t, float* wish, float& by) { wish[0] = x, wish[1] = z, by = t > 0.4f ? turn : 0.0f; };
    };
    static char names[40][160];
    int k = 0;
    for (const float speed : {1.5f, 5.5f}) {
        const auto row = [&](const char* what, std::vector<Box> boxes, const float* way, const float* grip, std::function<void(Sim&, float, float*, float&)> go, float seconds, float deeper = 0.005f) {
            Course c;
            std::snprintf(names[k], sizeof(names[k]), "%s, %s", what, speed > 5 ? "sprinting" : "walking");
            c.what = names[k++], c.boxes = std::move(boxes), c.go = std::move(go), c.seconds = seconds, c.whole = true, c.deeper = deeper, c.farther = 0.26f;
            std::memcpy(c.way, way, 12), std::memcpy(c.grip, grip, 12);
            char id[8];
            std::snprintf(id, sizeof(id), "M%d", k);
            Judge(id, c);
        };
        const float ahead[3] = {0, 0, -1}, high[3] = {0.12f, 1.42f, -0.25f}, out[3] = {0.40f, 1.42f, -0.20f}, low[3] = {0.12f, 1.0f, -0.25f};
        row("up to a low wall under the barrel, its magazine at it", {Make(0, 0.65f, -2.1f, 6, 0.70f, 0.1f)}, ahead, high, walk(0, -speed), 4.0f / speed);
        row("along a low wall under the barrel", {Make(0, 0.65f, -0.50f, 6, 0.70f, 0.1f)}, ahead, high, walk(speed, -0.3f), 4.0f / speed);
        row("past the end of a low wall", {Make(1.5f, 0.65f, -0.50f, 0.5f, 0.70f, 0.1f)}, ahead, high, walk(speed, 0), 3.0f / speed);
        row("to a wall at his side, the gun along it", {Make(1.2f, 1.3f, 0, 0.1f, 2, 8)}, ahead, out, walk(speed, -0.5f), 2.5f / speed);
        row("up to a table, the gun low over it", {Make(0, 0.45f, -1.9f, 0.8f, 0.44f, 0.5f)}, ahead, low, walk(0, -speed), 4.0f / speed);
        row("along a table and past its end, the gun low over it", {Make(0.6f, 0.45f, -0.85f, 0.8f, 0.44f, 0.5f)}, ahead, low, walk(speed, 0), 4.0f / speed);
        std::vector<Box> man = {Make(0.1f, 0.9f, -2.0f, 0.22f, 0.9f, 0.15f, 0, 700)};
        man[0].what = ground::kCharacter;
        row("up to a soldier who stands there", man, ahead, high, walk(0, -speed), 3.0f / speed);
        man[0].at[0] = 0.55f;
        row("past a soldier who stands there, the gun toward him", man, kAcross, high, walk(0, -speed), 4.0f / speed);
        // One who kneels, his arms, his pack and his back at other depths: the gun's ray goes from one to the next as he turns on the way up to him (solidtest T4b: from the first ray).
        std::vector<Box> knelt;
        for (int rib = 0; rib < 14; ++rib)
            knelt.push_back(Make(-0.55f + 0.09f * rib, 0.9f, -2.0f + (rib % 2 ? 0.045f : -0.045f), 0.045f, 0.9f, 0.15f, 0, 701)), knelt.back().what = ground::kCharacter;
        row("up to a soldier who kneels, turning on the way", knelt, ahead, high, [speed](Sim&, float t, float* wish, float& by) { wish[1] = -speed, by = 28.0f * std::sin(9.0f * t); }, 3.0f / speed, 0.045f);
    }
    // Rays lost: one in 400 and one in 20 (odd ones), and every tenth and every other fan's time spent before all of it was cast.
    for (int kind = 0; kind < 8; ++kind) {
        static const char* const kWhat[4] = {"one ray in 400 lost", "one ray in 20 lost", "every tenth fan's time spent", "every other fan's time spent"};
        const bool low = kind < 4;
        Course c;
        static char what[8][120];
        std::snprintf(what[kind], sizeof(what[kind]), "%s, %s", low ? "along a low wall under the barrel" : "along a wall, the gun toward it", kWhat[kind & 3]);
        c.what = what[kind];
        c.loseEvery = (kind & 3) == 0 ? 400 : (kind & 3) == 1 ? 20 : 0, c.spendEvery = (kind & 3) == 2 ? 10 : (kind & 3) == 3 ? 2 : 0;
        c.boxes = low ? std::vector<Box>{Make(0, 0.65f, -0.75f, 6, 0.70f, 0.1f)} : std::vector<Box>{Make(0.65f, 1.3f, 0, 0.1f, 2, 30)};
        if (!low)
            std::memcpy(c.way, kAcross, 12);
        c.partsDeeper = 0.025f;  // (met by a ray that was lost: a picture later, 2 cm on at 72 a second)
        c.seconds = 2.5f, c.farther = 0.26f, c.go = low ? walk(1.5f, -0.3f) : walk(0, -1.5f);
        char id[8];
        std::snprintf(id, sizeof(id), "R%d", kind + 1);
        Judge(id, c);
    }
    // The gun and the hand on it let down through a table by half a metre and up again; and under one from its front edge, never thrown up onto it.
    const Box table = Make(0.1f, 0.45f, -0.85f, 0.8f, 0.44f, 0.5f);
    {
        Course c;
        c.what = "let down through a table, 55 cm deep, and up again", c.boxes = {table}, c.whole = true, c.seconds = 4.0f, c.farther = 0.26f;
        c.grip[1] = 1.15f, c.grip[2] = -0.50f;
        c.go = [](Sim& s, float t, float*, float&) { s.grip[1] = 1.15f - 0.80f * solid::Within(t < 2.0f ? (t - 0.3f) / 1.0f : (3.3f - t) / 1.0f, 0.0f, 1.0f); };
        Judge("T1", c);
    }
    // Heaps of three and four things turned every way and in one another, the gun across to them on his way past, and before him till he stops.
    std::mt19937 dice(23);
    std::uniform_real_distribution<float> roll(-1.0f, 1.0f);
    for (int n = 0; n < 24; ++n) {
        Course c;
        const bool past = n % 2 == 0;
        const float speed = n % 4 < 2 ? 1.5f : 5.5f;
        static char what[24][120];
        std::snprintf(what[n], sizeof(what[n]), "%s a heap (%d), %s", past ? "past" : "up to", n / 4 + 1, speed > 5 ? "sprinting" : "walking");
        c.what = what[n];
        for (int k = 0; k < 3 + n / 12; ++k)
            c.boxes.push_back(past ? Make(0.95f + 0.12f * roll(dice), 1.3f, -1.6f + 0.35f * roll(dice), 0.22f + 0.07f * roll(dice), 0.8f, 0.22f + 0.07f * roll(dice), 90.0f * roll(dice), 40 + k)
                                   : Make(0.12f + 0.30f * roll(dice), 1.3f, -2.3f + 0.12f * roll(dice), 0.25f + 0.08f * roll(dice), 0.8f, 0.25f + 0.08f * roll(dice), 90.0f * roll(dice), 40 + k));
        if (past)
            std::memcpy(c.way, kAcross, 12);
        c.seconds = past ? 3.2f / speed : 1.4f / speed + 0.8f, c.farther = 0.30f;
        c.deeper = 0.03f, c.thirty = 0.18f;  // (one thing out of another: the second is met as the gun comes out of the first)
        c.go = [=](Sim&, float t, float* wish, float&) { wish[1] = past || t * speed < 1.4f ? -speed : 0.0f; };
        char id[8];
        std::snprintf(id, sizeof(id), "H%d", n + 1);
        Judge(id, c);
    }
    // Lying, crawling: the ground under him, a door before him.
    for (int kind = 0; kind < 3; ++kind) {
        Course c;
        c.what = kind == 0 ? "crawling through a door, the gun ahead" : kind == 1 ? "crawling through a door, the gun across to the right" : "crawling along a wall, the gun toward it";
        c.boxes = kind == 2 ? std::vector<Box>{Make(0.65f, 1.3f, 0, 0.1f, 2, 30)} : Door(1.5f);
        c.boxes.push_back(Make(0, -5.0f, 0, 60, 5.0f, 60, 0, 90));
        c.boxes.back().what = ground::kTerrain;
        c.down = 1.3f, c.prone = c.whole = true, c.grip[1] = 1.45f, c.seconds = 4.0f, c.farther = 0.6f;
        if (kind)
            std::memcpy(c.way, kAcross, 12);
        c.go = walk(0, -0.9f);
        char id[8];
        std::snprintf(id, sizeof(id), "K%d", kind + 1);
        Judge(id, c);
    }
}

// What it costs: the rays a picture, and the step's own sums (with the made-up world's casting in it).
void Costs() {
    struct Case {
        const char* what;
        std::vector<Box> boxes;
        float walk, most;  // (his way ahead; the rays a picture allowed)
    };
    const Case cases[] = {{"standing, nothing near", {}, 0.0f, 8.5f}, {"walking, nothing near", {}, 1.5f, 9.5f}, {"walking along a wall, the gun at it", {Make(0.65f, 1.3f, 0, 0.1f, 2, 30)}, 1.5f, 17.0f}};
    int k = 0;
    for (const Case& c : cases) {
        float rays[2] = {}, micros[2] = {};
        for (int on = 0; on < 2; ++on) {
            Sim s;
            s.late = 1, s.smooth = true, s.words.gun = true, s.words.walk = on != 0, s.parts = s.haveUnder = true;
            if (!c.boxes.empty())
                std::memcpy(s.way, kAcross, 12);
            for (const Box& b : c.boxes)
                s.boxes.push_back(At(s, b));
            s.walk[2] = -c.walk;
            s.Run(0.5f);
            const auto before = s.asked;
            const auto began = std::chrono::steady_clock::now();
            s.Run(4.0f);
            micros[on] = std::chrono::duration<float, std::micro>(std::chrono::steady_clock::now() - began).count() / (4.0f * s.hz);
            rays[on] = static_cast<float>(s.asked - before) / (4.0f * s.hz);
        }
        char id[8];
        std::snprintf(id, sizeof(id), "F%d", ++k);
        Report(id, c.what, rays[1] <= c.most, "%.1f rays a picture (\"solidwalk 0\": %.1f); a picture of this test %.1f us (%.1f)", rays[1], rays[0], micros[1], micros[0]);
    }
}

}  // namespace

int main(int argc, char** argv) {
    g_only = argc > 1 ? argv[1] : nullptr;
    g_trace = argc > 2 ? static_cast<float>(std::atof(argv[2])) : 0.0f;
    g_faces = argc > 3, g_late = argc > 4 ? std::atoi(argv[4]) : 1;
    std::printf("slideguntest: the gun outside of what it meets while he moves (src/gunslide.h)\n");
    for (const bool left : {false, true}) {
        g_leftHanded = left;
        if (!left)
            Doors(), Cars();
        Walls();
    }
    g_leftHanded = false;
    Whole();
    if (!g_only)
        Costs();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
