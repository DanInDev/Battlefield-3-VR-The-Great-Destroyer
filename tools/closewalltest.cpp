// closewalltest: a man pushes the held gun, or a free hand, at a wall, a pillar, a car beside it (src/solidmen.h's Step with src/solidmenwalls.h's GunWalls and solidmen::Faces, as src/solidmenrun.cpp
// runs them; the rays by src/gunslide.h's SlideAsks), in solidtest's made-up world (tools/solidtest.cpp taken in whole, its main left out), where an answer is back a picture or two late. The man is a
// made-up one, four stretches of one thickness on top of each other: none of the game's files needed.
//   P   the gun and a pillar or a wall: alongside it, at its muzzle alone, at the hand alone, behind it, across a corner; 5 to 40 cm off, none of its own rays ever having met it: nothing of the gun
//       in it once he's pushed it there, whatever he does; and the same with nothing looked for: in it (or the row proves nothing)
//   S   the shot's start and its rays go along with the gun
//   H   a flat hand he pushes at a wall
//   C   the hand's faces: never further out than the world itself had it
// The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include "../src/solidmen.h"
#include "../src/solidmenwalls.h"

namespace {

bool g_verbose_ = false;

// A man: a round post of a man's height at x, z (the world less origin).
struct Post {
    static constexpr int kFrom = 12;  // (his thighs and shins: the longest there are, some 40 cm each)
    menshape::Tables tables;
    solidmen::Men men;
    explicit Post(float radius) {
        for (int p = kFrom; p < kFrom + 4; ++p) {
            std::memset(tables.out[p], static_cast<int>(radius / menshape::kUnit + 0.5f), sizeof(tables.out[p]));
            tables.reach[p] = radius;
        }
    }
    void To(float x, float y, float z) {
        menshape::Body& b = men.man[0];
        const bool was = men.n == 1;
        men.n = 1, b.id = 7, b.tables = &tables, b.moved = was;
        float at = y;
        for (int p = kFrom; p < kFrom + 4; ++p) {
            menshape::Part& q = b.part[p];
            std::memcpy(q.wasA, q.a, sizeof(float) * 12);
            q.a[0] = x, q.a[1] = at, q.a[2] = z;
            const float u[9] = {0, 1, 0, 1, 0, 0, 0, 0, -1};
            std::memcpy(q.u, u, sizeof(u));
            if (!was)
                std::memcpy(q.wasA, q.a, sizeof(float) * 12);
            at += menshape::kStretch[p].length;
        }
        b.centre[0] = x, b.centre[1] = 0.5f * (y + at), b.centre[2] = z, b.reach = 1.5f;
    }
};

float InBox(const Box& b, const float* p) {
    float axis[3][3], least = 1e9f;
    Axes(b, axis);
    const float d[3] = {p[0] - b.at[0], p[1] - b.at[1], p[2] - b.at[2]};
    for (int k = 0; k < 3; ++k)
        least = std::fmin(least, b.half[k] - std::fabs(Dot(d, axis[k])));
    return std::fmax(least, 0.0f);
}

struct Case {
    const char* what;
    Box box;                 // from where he stands: x to his right, y up from his feet, z back
    float from[2], to[2];    // the man's way
};
Box Made(float x, float y, float z, float hx, float hy, float hz, float yaw = 0.0f) {
    Box b;
    b.at[0] = x, b.at[1] = y, b.at[2] = z, b.half[0] = hx, b.half[1] = hy, b.half[2] = hz;
    b.yaw = yaw * kDeg, b.entity = 1;
    return b;
}

struct Seen {
    float in = 0.0f, blind = 0.0f, most = 0.0f, step = 0.0f, home = 0.0f, shot = 0.0f;
};
// looks: as in the game; else the walls are only what the gun's own rays met.
Seen Push(const Case& c, float speed, int late, float hz, bool looks) {
    Sim s;
    s.hz = hz, s.late = late, s.smooth = true;
    s.words.gun = true;
    s.parts = true;
    Box box = c.box;
    for (int i = 0; i < 3; ++i)
        box.at[i] += static_cast<float>(s.body[i]);
    s.boxes.push_back(box);
    static Post post(0.18f);
    post.men.n = 0;
    solidmen::Held held;
    float extra[3] = {}, was[3] = {}, x = c.from[0], z = c.from[1], went = 0.0f;
    Seen seen;
    s.stepped = [&](const solid::World& world, const solid::FrameIn& f, const solid::HandIn*) {
        solid::World& w = const_cast<solid::World&>(world);
        w.slide.men[0] = w.slide.men[1] = w.slide.men[2] = 0.0f;
        if (!w.room.have)
            return;
        post.To(static_cast<float>(s.body[0] - w.room.origin[0]) + x, static_cast<float>(s.body[1] - w.room.origin[1]) + 0.2f, static_cast<float>(s.body[2] - w.room.origin[2]) + z);
        float pose[12], grip[3];
        solid::Then(w.toWorld, f.gunPose, pose);
        solid::Place(pose, f.grip, grip);
        static solidmen::Cloud cloud;
        cloud.n = 0;
        const auto add = [&](const float* at, float thick) {
            float p[3];
            solid::Place(pose, at, p);
            for (int i = 0; i < 3; ++i)
                cloud.at[cloud.n][i] = p[i] - grip[i];
            cloud.thick[cloud.n++] = thick;
        };
        for (float d = f.grip[2]; d < f.tip[2] + 0.01f; d += 0.03f) {
            const float on[3] = {f.tip[0], f.tip[1], d};
            add(on, 0.012f);
        }
        for (int k = 0; k < f.probes; ++k)
            for (int i = 0; i < f.probe[k].n; ++i)
                add(f.probe[k].points[i], 0.0f);
        cloud.Done();
        solid::Moving m;
        std::memcpy(m.toWorld, w.toWorld, sizeof(m.toWorld)), std::memcpy(m.grip, grip, sizeof(grip));
        solid::Place(pose, f.tip, m.tip);
        const float length = solid::Apart(m.tip, m.grip);
        for (int i = 0; i < 3; ++i)
            m.forward[i] = (m.tip[i] - m.grip[i]) / length;
        solid::PlacesOf(f, pose, m);
        float base[3] = {w.push[0], w.push[1], w.push[2]};
        solidmen::GunWalls walls{w, m, f.now, base, 1.0f, {0.0f, -1.0f, 0.0f}};
        solidmen::Step(post.men, cloud, grip, base, f.dt, held, extra, walls);
        const float shotWas[3] = {w.shot.muzzle[0], w.shot.muzzle[1], w.shot.muzzle[2]};
        float eyeTo[3] = {}, now[3] = {};
        for (int k = 0; k < w.asks; ++k)
            if (w.ask[k].tag == solid::kEye)
                std::memcpy(eyeTo, w.ask[k].to, sizeof(eyeTo));
        solidmen::GunWent(w, extra);
        for (int k = 0; k < w.asks; ++k)
            if (w.ask[k].tag == solid::kEye)
                std::memcpy(now, w.ask[k].to, sizeof(now));
        for (int i = 0; i < 3; ++i)
            seen.shot = std::fmax(seen.shot, std::fmax(std::fabs(w.shot.muzzle[i] - shotWas[i] - extra[i]), std::fabs(now[i] - eyeTo[i] - extra[i])));
        const float middle[3] = {0.5f * (m.grip[0] + m.tip[0]) + base[0], 0.5f * (m.grip[1] + m.tip[1]) + base[1], 0.5f * (m.grip[2] + m.tip[2]) + base[2]};
        if (float way[3]; looks && solidmen::Aim(post.men, middle, 0.5f * length, extra, way))
            std::memcpy(w.slide.men, way, sizeof(way));
        for (int i = 0; i < 3; ++i)
            extra[i] += base[i];
        // How deep the drawn gun is in the thing, and how far it went by itself.
        for (int i = 0; i < cloud.n; ++i) {
            float p[3];
            for (int j = 0; j < 3; ++j)
                p[j] = grip[j] + cloud.at[i][j] + extra[j] + static_cast<float>(w.room.origin[j]);
            seen.in = std::fmax(seen.in, InBox(box, p));
        }
        seen.most = std::fmax(seen.most, solid::Length(extra));
        seen.step = std::fmax(seen.step, solid::Apart(extra, was) - went);
        std::memcpy(was, extra, sizeof(was));
    };
    s.Run(0.5f);
    const float way[2] = {c.to[0] - c.from[0], c.to[1] - c.from[1]}, length = std::hypot(way[0], way[1]);
    const int in = static_cast<int>(length / speed * hz) + 1, stands = static_cast<int>(0.8f * hz);
    for (int k = 0; k < 2 * in + stands; ++k) {
        const float share = std::fmin(static_cast<float>(k < in + stands ? std::min(k, in) : 2 * in + stands - k) / static_cast<float>(in), 1.0f);
        const float nx = c.from[0] + way[0] * share, nz = c.from[1] + way[1] * share;
        went = std::hypot(nx - x, nz - z), x = nx, z = nz;
        s.Frame();
    }
    went = 0.0f;
    s.Run(0.6f);
    seen.home = solid::Length(extra);
    return seen;
}

void Pillars() {
    // (The gun: the hand at 0.12, 1.42, -0.25, its muzzle 78 cm on before him.)
    std::vector<Case> cases;
    static char names[40][120];
    int n = 0;
    const auto add = [&](const char* what, float off, Box b, float fx, float fz, float tx, float tz) {
        std::snprintf(names[n], sizeof(names[n]), "%s, %.0f cm off", what, off * 100);
        cases.push_back({names[n++], b, {fx, fz}, {tx, tz}});
    };
    for (const float off : {0.05f, 0.15f, 0.25f, 0.40f}) {
        const float face = 0.12f - 0.03f - off, to = std::fmax(0.10f, face + 0.18f + 0.03f), askew = std::fmax(to, face + 0.33f);  // (he himself is kept out of a wall)
        add("a wall alongside it on the left, he comes from the right", off, Made(face - 0.15f, 1.3f, -0.6f, 0.15f, 1.6f, 2.0f), 1.2f, -0.6f, to, -0.6f);
        add("a pillar beside its muzzle", off, Made(face - 0.15f, 1.3f, -0.95f, 0.15f, 1.6f, 0.15f), 1.2f, -0.75f, to, -0.75f);
        add("a pillar beside the hand", off, Made(face - 0.15f, 1.3f, -0.3f, 0.15f, 1.6f, 0.15f), 1.2f, -0.55f, to, -0.55f);
        add("a wall askew on the left", off, Made(face - 0.25f, 1.3f, -0.6f, 0.15f, 1.6f, 2.0f, 12.0f), 1.2f, -0.6f, askew, -0.6f);
        add("a wall behind its stock, he comes from ahead", off, Made(0.12f, 1.3f, 0.02f + off + 0.15f, 2.0f, 1.6f, 0.15f), 0.12f, -2.2f, 0.12f, -0.95f);
    }
    for (const float hz : {72.0f, 45.0f})
        for (const float speed : {1.0f, 1.8f}) {
            float in = 0, blind = 0, step = 0, home = 0, most = 0, shot = 0;
            const char* worst = "";
            int over = 0, runs = 0;
            for (const Case& c : cases)
                for (const int late : {1, 2}) {
                    const Seen s = Push(c, speed, late, hz, true), b = Push(c, speed, late, hz, false);
                    if (s.in > in)
                        worst = c.what;
                    over += s.in > 0.005f, ++runs;
                    in = std::fmax(in, s.in), step = std::fmax(step, s.step), home = std::fmax(home, s.home), most = std::fmax(most, s.most), shot = std::fmax(shot, s.shot), blind = std::fmax(blind, b.in);
                    if (g_verbose_)
                        std::printf("   %s late %d: in %.1f cm, blind %.1f, most %.1f, step %.1f, home %.1f\n", c.what, late, s.in * 100, b.in * 100, s.most * 100, s.step * 100, s.home * 100);
                }
            char what[120];
            std::snprintf(what, sizeof(what), "a man pushes the gun at %.1f m/s to a wall or a pillar, %.0f a second", speed, hz);
            // (Its own step: under 5.5 cm till 2026-12-24, up to 7.1 since it goes along him; between him and a wall that's a hop. Open.)
            Report("P", what, in < 0.005f && blind > 0.05f && home < 0.0005f && step < 0.072f * std::fmax(72.0f / hz, 1.0f), "%d runs: %.1f cm in it at the most (%s), over 5 mm in %d; %.1f with nothing looked for; the gun %.0f cm off the hand at the most; a step of its own %.1f cm; %.2f mm from the hand in the end", runs, in * 100,
                   worst, over, blind * 100, most * 100, step * 100, home * 1000);
            Report("S", "the shot's start and its ray from the eye go with the gun", shot < 1e-4f, "%.4f mm apart at the most", shot * 1000);
        }
}

// A flat hand a man pushes at a wall behind it: by a ray of its own from where the world has it (solidmenrun.cpp's Hands).
void Hand() {
    float in = 0, blind = 0, step = 0;
    for (const float clear : {0.05f, 0.15f, 0.30f})
        for (const float speed : {1.0f, 1.8f})
            for (const float slant : {0.0f, 25.0f})
                for (const bool looks : {true, false}) {
                    const float off = clear + (slant > 0.0f ? 0.06f : 0.0f);  // (askew: one end of the hand is nearer)
                    const Box wall = Made(-off - 0.15f, 1.3f, 0.0f, 0.15f, 2.0f, 2.0f, slant);
                    static Post post(0.18f);
                    post.men.n = 0;
                    solidmen::Held held;
                    solidmen::Cloud c;
                    const float palm[3] = {0.0f, 1.3f, 0.0f}, push[3] = {};
                    solidmen::HandLook look;
                    const int origin[3] = {};
                    float ask[2][2][3] = {}, asked[2][2][3] = {};  // (this picture's, and the last one's: an answer is two late)
                    int which[2] = {}, whichWas[2] = {}, n = 0, nWas = 0;
                    float was[3] = {};
                    for (int k = 0; k < 150; ++k) {
                        c.n = 0;
                        for (int i = 0; i < 28; ++i) {
                            c.at[c.n][0] = 0.0f, c.at[c.n][1] = 0.02f * static_cast<float>(i / 7) - 0.03f, c.at[c.n][2] = 0.025f * static_cast<float>(i % 7) - 0.05f;
                            c.thick[c.n++] = 0.012f;
                        }
                        c.Done();
                        const float x = std::fmax(1.0f - speed * k / 72.0f, slant > 0.0f ? 0.18f - off + 0.10f : 0.18f - off + 0.03f);
                        post.To(x, 0.2f, 0.0f);
                        solidmen::Faces walls;
                        const unsigned long long now = 1000 + k * 14;
                        for (int i = 0; i < nWas && looks; ++i) {
                            ground::SweepHit met;
                            Cast({wall}, asked[i][0], asked[i][1], met);
                            look.Answer(whichWas[i], met.hit, met.point, met.normal, now - 28);
                        }
                        look.Put(walls, origin, palm, c, push, now);
                        float extra[3];
                        solidmen::Step(post.men, c, palm, push, 1.0f / 72.0f, held, extra, walls);
                        nWas = n, std::memcpy(asked, ask, sizeof(ask)), std::memcpy(whichWas, which, sizeof(which));
                        float way[3];
                        n = solidmen::Aim(post.men, palm, 0.1f, extra, way) ? look.Rays(origin, palm, way, now, ask, which) : 0;
                        for (int i = 0; i < c.n; ++i) {
                            const float p[3] = {palm[0] + c.at[i][0] + extra[0] - 0.012f, palm[1] + c.at[i][1] + extra[1], palm[2] + c.at[i][2] + extra[2]};
                            (looks ? in : blind) = std::fmax(looks ? in : blind, InBox(wall, p));
                        }
                        if (looks)
                            step = std::fmax(step, solid::Apart(extra, was) - speed / 72.0f);
                        std::memcpy(was, extra, sizeof(was));
                    }
                }
    Report("H", "a flat hand a man pushes at a wall 5 to 30 cm behind it", in < 0.002f && blind > 0.02f && step < 0.045f, "%.1f mm in it at the most; %.1f with nothing looked for; a step of its own %.1f cm", in * 1000, blind * 1000, step * 100);
    // C: a plane met before the hand as the world has it doesn't put it out further.
    solidmen::Cloud c;
    c.n = 1, c.thick[0] = 0.01f, c.Done();
    solidmen::Faces f;
    const float normal[3] = {1, 0, 0}, at[3] = {0.05f, 0, 0}, push[3] = {0.02f, 0, 0};
    f.Plane(normal, at, c, push);
    float off[3] = {0.02f, 0, 0}, back[3] = {-0.1f, 0.03f, 0};
    const bool still = !f(off) && off[0] == 0.02f, held = f(back) && std::fabs(back[0] - 0.02f) < 1e-6f && back[1] == 0.03f;
    Report("C", "a face holds the hand where the world had it, no further out", still && held, "still %d, held %d", still, held);
}

}  // namespace

int main(int argc, char**) {
    g_verbose_ = argc > 1;
    Pillars(), Hand();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
