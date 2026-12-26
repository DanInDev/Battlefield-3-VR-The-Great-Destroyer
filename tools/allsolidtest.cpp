// Which of a thing's two shapes stops the gun and the hands (src/allsolid.h, header only, as src/ground.cpp's CastFan runs it), in solidtest's made-up world:
// tools/solidtest.cpp taken in whole, its main left out. What the detail ray sees is the Sim's own boxes, as the game's code has it: a thing's detail shape,
// or its coarse one where it has no detail shape. What the coarse ray sees is a second list. The sizes are the game's own (each level's GroupHavokAsset, its
// Aabb list, read in the files' dump): sandbags_wall_straight 2.84 x 1.06 x 0.47 m, metalshelf_01 0.65 x 2.16 x 2.57, me_cafewallcounter_01 1.31 x 0.91 x 0.34,
// container_red 13.0 x 3.4 x 3.0, cardboardbox_01_notext 0.98 x 0.59 x 0.57, civiliancar_03 1.90 x 1.39 x 4.67.
//   S   sandbags, shelves, counters, containers, boxes: a hand on each one's side and top, the gun pushed into it, the flat palm on it
//   C   a car's parts: the hood, the roof, the side, a wheel, an open door; through its window opening nothing's stopped
//   O   a floor only the coarse shapes have (the overpass): a hand, the gun and his own floor on it; as before with the word off
//   F   false friends: an unseen wall, a ramp over stairs, a box round a statue (its side, its top), a lid over an open bed: never
//   D   a thing with no detail shape the detail ray passed all the same; "allsolid 2"
//   H   walking past each with a hand or the gun in it: drawn is real; a car that drives off; a level's change
//   T   the time: the fan's 250 microseconds kept, how many casts more a frame, and the gun and both hands held in it at 8, 10 and 14 us a cast
//   W   the word, off as before to the bit; the wiring read from src
// Usage: allsolidtest. The exit code is the number of failed checks.

#define main solidtest_main
#include "solidtest.cpp"
#undef main

#include "../src/allsolid.h"
#include "palmworld.h"

namespace {

struct Both {
    std::vector<Box> coarse;        // what the coarse ray sees
    std::vector<uint32_t> bare;     // the entities with no detail shape at all
    allsolid::Both both;
    int level = 1, casts = 0, most = 0, fans = 0, own = 0;  // (casts: the second question's; own: the fan's own rays)
    float perCast = 8.3f;           // microseconds (the game's logs of 2026-12-21: 7 to 9 a ray on average)
    float worst = 0.0f;
    int faultAt = 0;                // the so many-th cast faults
    bool faulted = false;
    // As ground.cpp's CastFan goes over a fan: what such a floor holds first, then the rays themselves till the time's out, then the rest of the questions.
    void Answer(const std::vector<Box>& detail, ground::FanAnswer& a, unsigned long long now) {
        float spent = 0.0f;
        const int before = casts;
        const auto cast = [&](const float* from, const float* to, uint32_t flags) {
            allsolid::Met m;
            ++casts;
            if (faultAt && casts >= faultAt) {
                m.fault = faulted = true;
                return m;
            }
            m.ok = true;
            Cast((flags & 1u) ? detail : coarse, from, to, m.hit, flags);
            m.hit.micros = perCast;
            return m;
        };
        const auto none = [&](const ground::SweepHit& h) { return std::find(bare.begin(), bare.end(), h.entity) != bare.end(); };
        for (int i = 0; i < a.n; ++i)
            a.hit[i] = ground::SweepHit{}, a.lost[i] = true;
        const int first = both.First(a, spent, 250.0f, level, now, cast, none);
        for (int n = 0; n < a.n; ++n) {
            const int i = (first + n) % a.n;
            if (faulted || both.Done(i) || spent > 250.0f)
                continue;
            Cast(detail, a.asked[i].from, a.asked[i].to, a.hit[i], a.asked[i].flags);
            a.lost[i] = false;
            spent += a.hit[i].micros = perCast;
            ++own;
        }
        if (!faulted)
            both.Run(a, spent, 250.0f, level, now, cast, none);
        a.spent = spent > 250.0f;
        most = std::max(most, casts - before);
        worst = std::fmax(worst, spent);
        ++fans;
    }
    void Join(Sim& s) {
        s.after = [this, &s](ground::FanAnswer& a, unsigned long long now) { Answer(s.boxes, a, now); };
    }
};

// A box in the room: its near face `ahead` metres before the player, its foot at `foot`, so wide, high and deep; the middle `aside` to the right.
Box Before(const Sim& s, float ahead, float foot, float width, float height, float deep, uint32_t entity, float aside = 0.0f) {
    Box b{};
    const float room[3] = {aside, foot + height * 0.5f, -ahead - deep * 0.5f};
    s.ToWorld(room, b.at);
    b.yaw = s.bodyYawDrawn;
    b.half[0] = width * 0.5f, b.half[1] = height * 0.5f, b.half[2] = deep * 0.5f;
    b.what = ground::kGroup, b.entity = entity;
    return b;
}
// Someone with a free hand (and a gun or not), stood a second.
Sim Ready(bool gun) {
    Sim s;
    s.gun = gun, s.words.gun = gun, s.words.floor = false;
    s.hands = s.words.hands = !gun;
    s.hand[1].free = true;
    s.palm[1][0] = 0.2f, s.palm[1][1] = 1.3f, s.palm[1][2] = -0.25f;
    s.Run(1.0f);
    return s;
}
struct Got {
    int held = 0, frames = 0;
    float past = -1.0f;  // the most its drawn end was past the face, once held (metres)
    bool fine = true;
};
using Set = std::function<void(Sim&, Both&)>;
// A hand brought level at a face 45 cm before him, 5 cm into it, at a height of the room.
Got HandAtSide(const Set& set, float height, int level = 1, float walk = 0.0f, Both* tell = nullptr) {
    Sim s = Ready(false);
    Both b;
    b.level = level;
    b.Join(s);
    set(s, b);
    s.walk[0] = walk;
    Got g;
    s.palm[1][1] = height;
    const float reach = 0.45f - 0.108f + 0.05f;
    for (int n = 0; n < 200; ++n) {
        const float z = std::fmin(0.20f + 0.4f * n / 72.0f, reach);
        s.palmVelocity[1][2] = z < reach ? -0.4f : 0.0f;
        s.palm[1][2] = -z;
        s.Frame();
        if (n >= 120)
            ++g.frames, g.held += s.handMoved[1];
        if (s.handMoved[1])
            g.past = std::fmax(g.past, z + 0.108f - s.handMove[1][2] - 0.45f);
    }
    g.fine = s.finite;
    if (tell)
        *tell = b;
    s.after = nullptr;
    return g;
}
// A hand let down onto a top at a height, 5 cm into it, 40 cm before him.
Got HandOnTop(const Set& set, float top, int level = 1, Both* tell = nullptr) {
    Sim s = Ready(false);
    Both b;
    b.level = level;
    b.Join(s);
    set(s, b);
    Got g;
    s.palm[1][2] = -0.40f;
    for (int n = 0; n < 200; ++n) {
        const float down = std::fmin(0.3f * n / 72.0f, 0.135f);
        s.palmVelocity[1][1] = down < 0.135f ? -0.3f : 0.0f;
        s.palm[1][1] = top + 0.10f - down;
        s.Frame();
        if (n >= 120)
            ++g.frames, g.held += s.handMoved[1] || s.world.lift[2] > 0.001f;
        if (s.handMoved[1] || s.world.lift[2] > 0.001f)
            g.past = std::fmax(g.past, top - (s.palm[1][1] - 0.015f + s.handMove[1][1] + s.world.lift[2]));
    }
    g.fine = s.finite;
    if (tell)
        *tell = b;
    s.after = nullptr;
    return g;
}
// The gun brought level at the face, its muzzle 10 cm in, at a height.
Got GunAtSide(const Set& set, float height, int level = 1, float walk = 0.0f) {
    Sim s = Ready(true);
    Both b;
    b.level = level;
    b.Join(s);
    set(s, b);
    Got g;
    s.walk[0] = walk;
    s.grip[0] = 0.0f, s.grip[1] = height - 0.045f;
    const float in = 0.45f - 0.78f + 0.10f;  // (the grip's place ahead)
    for (int n = 0; n < 200; ++n) {
        const float z = std::fmin(in - 0.30f + 0.5f * n / 72.0f, in);
        s.grip[2] = -z;
        s.Frame();
        if (n >= 120)
            ++g.frames, g.held += s.moved;
        if (s.moved)
            g.past = std::fmax(g.past, z + 0.78f - s.move[2] - 0.45f);
    }
    g.fine = s.finite;
    s.after = nullptr;
    return g;
}
// The flat palm (src/palmflat.h, in tools/palmworld.h's run) laid on the prop's side, a box so wide and high round the place: lands, and never deeper than its give.
struct Palm {
    bool landed = false;
    float deepest = 0.0f;
};
Palm PalmOn(float width, float height, float deep) {
    using namespace palmworld;
    Player p;
    p.world.of.push_back(palmworld::BoxAt(0.0f, 0.0f, deep * 0.5f, width * 0.5f, height * 0.5f, deep * 0.5f));
    p.world.of[0].what = ground::kGroup;
    RealHand r;
    Relaxed(r);
    Palm out;
    Frame f;
    for (int n = 0; n < 216; ++n) {
        const float z = std::fmin(-0.12f + 0.3f * n / 72.0f, 0.02f);
        r.velocity[2] = z < 0.02f ? 0.3f : 0.0f;
        r.palm[2] = z;
        p.Go(r, f);
        out.landed = out.landed || f.out.landed;
        out.deepest = std::fmax(out.deepest, CloseOf(p.world, *p.skin, f.glove, f.bones).deepest);
    }
    return out;
}

bool Held(const Got& g) { return g.held == g.frames && g.past < 0.004f && g.fine; }
bool Free(const Got& g) { return g.held == 0 && g.fine; }

// ---- S: the six names (the car's parts are C) ----
void RowsProps() {
    struct Prop {
        const char* name;
        float size[3];       // as it stands before him: wide, high, deep
        float foot;          // where it stands in the room (a box on another, a board of a shelf)
        float side, top;     // the height a hand and the gun meet its side at (0: a thin edge under the shoulder, not asked); its top, where a hand reaches one (0: too high)
    };
    static constexpr Prop kProps[] = {
        {"sandbags, a wall's side at the chest", {2.84f, 1.06f, 0.47f}, 0.30f, 1.20f, 0.0f},
        {"sandbags, a wall's side and top", {2.84f, 1.06f, 0.47f}, 0.0f, 0.95f, 1.06f},
        {"a metal shelf's upper board", {0.65f, 0.05f, 2.57f}, 1.35f, 1.375f, 0.0f},
        {"a metal shelf's middle board", {0.65f, 0.05f, 2.57f}, 1.05f, 0.0f, 1.10f},
        {"a metal shelf's end", {0.65f, 2.16f, 0.06f}, 0.0f, 1.40f, 0.0f},
        {"a cafe's counter", {1.31f, 0.91f, 0.34f}, 0.0f, 0.82f, 0.91f},
        {"a container's side", {13.0f, 3.4f, 3.0f}, 0.0f, 1.55f, 0.0f},
        {"a cardboard box on another", {0.98f, 0.59f, 0.57f}, 0.59f, 1.00f, 1.18f},
    };
    int k = 0;
    for (const Prop& p : kProps) {
        ++k;
        // It has the coarse shape alone: both rays meet that.
        const Set set = [&p, k](Sim& s, Both& b) {
            s.boxes = {Before(s, 0.45f, p.foot, p.size[0], p.size[1], p.size[2], 100 + k)};
            b.coarse = s.boxes, b.bare = {100u + k};
        };
        const Set under = [&p, k](Sim& s, Both& b) {
            s.boxes = {Before(s, 0.40f - p.size[2] * 0.5f, p.foot, p.size[0], p.size[1], p.size[2], 100 + k)};
            b.coarse = s.boxes, b.bare = {100u + k};
        };
        const Got hand = p.side > 0.0f ? HandAtSide(set, p.side) : Got{1, 1, 0.0f, true}, gun = GunAtSide(set, p.side > 0.0f ? p.side : p.foot + p.size[1] * 0.5f);
        const Got top = p.top > 0.0f ? HandOnTop(under, p.top) : Got{1, 1, 0.0f, true};
        // (The muzzle against a board's thin edge slips aside over it: past its face, not in it. slideguntest has that.)
        const bool wide = p.size[1] > 0.2f && p.size[0] > 0.3f;
        const Palm palm = wide ? PalmOn(p.size[0], p.size[1], p.size[2]) : Palm{true, 0.0f};
        char id[16];
        std::snprintf(id, sizeof(id), "S%d", k);
        Report(id, p.name, Held(hand) && (Held(gun) || (p.size[1] < 0.1f && gun.held == gun.frames && gun.fine)) && Held(top) && palm.landed && palm.deepest <= 0.0017f,
               "%.2f x %.2f x %.2f m: a hand on its side held %d of %d (%.1f mm past), the gun %d of %d (%.1f mm past), a hand on its top %s, the flat palm %s, %.2f mm in at the most",
               p.size[0], p.size[1], p.size[2], hand.held, hand.frames, hand.past * 1000.0f, gun.held, gun.frames, gun.past * 1000.0f, p.top > 0.0f ? (Held(top) ? "held" : "NOT held") : "out of reach",
               wide ? (palm.landed ? "laid" : "NOT laid") : "(a board too narrow for it)", palm.deepest * 1000.0f);
    }
}

// ---- C: a car: 1.90 x 1.39 x 4.67 m, its coarse shape one box, its detail its parts; he stands at its side ----
void CarAt(const Sim& s, float ahead, std::vector<Box>& detail, std::vector<Box>& coarse) {
    constexpr uint32_t kCar = 77;
    detail.clear();
    // (Along the car: x; across it, away from him: z. Its nose to the right.)
    detail.push_back(Before(s, ahead, 0.25f, 4.67f, 0.65f, 1.90f, kCar));                 // the lower body to the sills (0.90), the hood's top with it
    detail.push_back(Before(s, ahead + 0.10f, 1.33f, 2.0f, 0.06f, 1.70f, kCar, -0.5f));   // the roof
    for (const float x : {-1.5f, -0.45f, 0.5f})
        detail.push_back(Before(s, ahead + 0.05f, 0.90f, 0.08f, 0.45f, 0.08f, kCar, x));  // its pillars, near side
    detail.push_back(Before(s, ahead - 0.02f, 0.0f, 0.62f, 0.62f, 0.22f, kCar, 1.45f));   // the front wheel
    coarse = {Before(s, ahead, 0.0f, 4.67f, 1.39f, 1.90f, kCar)};
}
void RowsCar() {
    // (aside: which part is before the hand; the hand is 0.2 to the right.)
    // up: how much higher the car stands for him (crouched by a wheel; below 0: he stands a kerb higher).
    const auto car = [](float aside, float ahead = 0.45f, float up = 0.0f) {
        return Set([aside, ahead, up](Sim& s, Both& b) {
            CarAt(s, ahead, s.boxes, b.coarse);
            float right[3], none[3];
            const float x[3] = {aside, up, 0}, o[3] = {};
            s.ToWorld(x, right), s.ToWorld(o, none);
            for (std::vector<Box>* v : {&s.boxes, &b.coarse})
                for (Box& q : *v)
                    for (int i = 0; i < 3; ++i)
                        q.at[i] += right[i] - none[i];
        });
    };
    const Got hood = HandOnTop(car(-1.2f, 0.10f), 0.90f);
    Report("C1", "the hood under a hand", Held(hood), "held %d of %d, %.1f mm in", hood.held, hood.frames, hood.past * 1000.0f);
    const Got roof = HandOnTop(car(0.5f, 0.10f, -0.15f), 1.24f), level = HandOnTop(car(0.5f, 0.10f), 1.39f);
    // (solid.h's own reach: the shoulder's height is 1.40 here; a top as high as that is met edge on by the ray from the shoulder. lane solid's own rays to
    // the face that holds the hand are for that: said here, not judged.)
    Report("C2", "the roof under a hand, from a kerb 15 cm up", Held(roof), "held %d of %d, %.1f mm in; from the street, the roof as high as the shoulder: %d of %d", roof.held, roof.frames, roof.past * 1000.0f, level.held, level.frames);
    const Got side = HandAtSide(car(0.0f), 0.80f), gun = GunAtSide(car(0.2f), 0.80f);
    Report("C3", "its side: a hand, the gun", Held(side) && Held(gun), "%d of %d, %d of %d", side.held, side.frames, gun.held, gun.frames);
    // (The wheel stands 2 cm out of the body: the face 47 cm on is the body's.)
    const Got wheel = HandAtSide(car(-1.25f, 0.47f, 0.50f), 1.05f), low = HandAtSide(car(-1.25f, 0.47f), 0.55f);
    Report("C4", "a wheel, crouched by it", Held(wheel), "%d of %d, %.1f mm past; stood, the arm let down to it: %d of %d (the arm's ray comes down too steeply: solid.h's own)", wheel.held, wheel.frames, wheel.past * 1000.0f, low.held, low.frames);
    const Set door = [](Sim& s, Both& b) {
        s.boxes = {Before(s, 0.45f, 0.30f, 1.0f, 0.60f, 0.12f, 77)};  // (open, across his way: a thin thing of its own detail, to the sill; its coarse part the same)
        b.coarse = {Before(s, 0.45f, 0.30f, 1.0f, 1.05f, 0.12f, 77)};
    };
    const Got open = HandAtSide(door, 0.80f), over = HandAtSide(door, 1.15f), through = GunAtSide(door, 1.15f);
    Report("C5", "an open door: held at its panel, through its window opening not", Held(open) && Free(over) && Free(through), "the panel %d of %d; the opening: a hand %d, the gun %d frames", open.held, open.frames,
           over.held, through.held);
    Both told;
    const Got window = HandAtSide(car(-0.25f), 1.12f, 1, 0.0f, &told), barrel = GunAtSide(car(-0.05f), 1.12f);
    Report("C6", "the window opening: a hand and the gun go in", Free(window) && Free(barrel) && told.both.Told().passed > 0, "a hand held %d frames, the gun %d; the coarse box met and passed by %u times", window.held, barrel.held,
           told.both.Told().passed);
}

// ---- O: a floor only the coarse shapes have ----
const Set kOverpass = [](Sim& s, Both& b) {
    s.boxes = {Before(s, -20.0f, -7.5f, 60.0f, 0.5f, 60.0f, 3)};  // (the embankment, 7 m down)
    b.coarse = s.boxes;
    b.coarse.push_back(Before(s, -5.0f, 0.60f, 12.0f, 0.24f, 10.0f, 1173));  // (its pavement, here at 84 cm so a hand reaches it stood)
    s.words.floor = true;  // (without a line: his own floor is asked for)
};
void RowsFloor2() {
    Both told;
    const Got with = HandOnTop(kOverpass, 0.84f, 1, &told), without = HandOnTop(kOverpass, 0.84f, 0);
    Report("O1", "a hand on a floor the detail shapes don't have", Held(with) && Free(without), "held %d of %d, %.1f mm in; allsolid 0: %d", with.held, with.frames, with.past * 1000.0f, without.held);
    // Lying on it: the floor he's on is found by the ray under his eye (kFeet) and carries the gun.
    const auto prone = [](int level) {
        Sim s = Ready(true);
        s.words.floor = true;
        Both b;
        b.level = level;
        b.Join(s);
        s.boxes = {Before(s, -20.0f, -7.5f, 60.0f, 0.5f, 60.0f, 3)};
        b.coarse = s.boxes;
        b.coarse.push_back(Before(s, -5.0f, 1.06f, 12.0f, 0.24f, 10.0f, 1173));  // (30 cm under the eye at 1.60)
        s.prone = false;
        s.parts = true;
        s.grip[1] = 1.28f;
        s.Run(1.5f);
        float feet = 1e9f;
        const solid::Ray r = s.world.rays[solid::kFeet];
        if (r.have && r.shot)
            feet = r.point[1] - (s.boxes[0].at[1] + 0.25f + 7.0f);
        s.after = nullptr;
        return feet;
    };
    const float seen = prone(1), unseen = prone(0);
    Report("O2", "the floor he's on, by the ray under his eye", std::fabs(seen - 1.30f) < 0.01f && unseen > 100.0f, "met at %.3f m of the room (1.300); allsolid 0: %s", seen, unseen > 100.0f ? "not met" : "met");
}

// ---- F: false friends ----
void RowsFalse() {
    const auto wall = [](float height) {
        return Set([height](Sim& s, Both& b) {
            s.boxes.clear();  // (its detail shape isn't there; the coarse one is)
            b.coarse = {Before(s, 0.45f, 0.0f, 8.0f, height, 0.2f, 50)};
        });
    };
    const Got hand = HandAtSide(wall(8.0f), 1.3f), gun = GunAtSide(wall(8.0f), 1.3f), tall = HandAtSide(wall(8.0f), 1.3f, 2);
    Report("F1", "an unseen wall the detail ray doesn't meet", Free(hand) && Free(gun) && Free(tall), "a hand %d, the gun %d frames held; with allsolid 2, 8 m high: %d", hand.held, gun.held, tall.held);
    // Stairs of 18 cm steps 28 cm deep going up ahead, the coarse shape a ramp over their noses.
    const Set stairs = [](Sim& s, Both& b) {
        s.boxes.clear();
        for (int i = 0; i < 8; ++i)
            s.boxes.push_back(Before(s, 0.15f + 0.28f * i, 0.30f, 2.0f, 0.18f * (i + 1), 0.28f, 60));
        Box ramp = Before(s, 0.0f, 0.0f, 2.0f, 0.5f, 3.4f, 60);
        const float pitch = std::atan2(0.18f, 0.28f), room[3] = {0.0f, 0.48f, -0.15f};  // (the first nose)
        s.ToWorld(room, ramp.at);
        ramp.pitch = pitch;
        float axis[3][3];
        Axes(ramp, axis);
        if (axis[2][1] > 0.0f)
            ramp.pitch = -pitch, Axes(ramp, axis);
        for (int i = 0; i < 3; ++i)
            ramp.at[i] += -axis[2][i] * 1.2f - axis[1][i] * 0.25f;
        b.coarse = {ramp};
    };
    // (The step under the hand, 40 cm on: from 0.15 to 0.43, its top at 0.48; the ramp over it there 16 cm higher.)
    Both told;
    const Got onto = HandOnTop(stairs, 0.48f, 1, &told), off = HandOnTop(stairs, 0.48f, 0);
    Report("F2", "a ramp over stairs: a hand on a step", Held(onto) && onto.held == off.held && onto.past == off.past && told.both.Told().floors == 0,
           "held %d of %d, %.1f mm in, as with the word off; the ramp held it %u times", onto.held, onto.frames, onto.past * 1000.0f, told.both.Told().floors);
    const Set statue = [](Sim& s, Both& b) {
        s.boxes = {Before(s, 0.95f, 0.0f, 0.2f, 2.0f, 0.2f, 70)};
        b.coarse = {Before(s, 0.45f, 0.0f, 1.2f, 2.0f, 1.2f, 70)};
    };
    const Got round = HandAtSide(statue, 1.3f), roundGun = GunAtSide(statue, 1.3f);
    Report("F3", "a box round a statue", Free(round) && Free(roundGun), "a hand %d, the gun %d frames", round.held, roundGun.held);
    // The same from above, a post 1.10 m high in a box of the coarse shape alone: a hand let down before it, at the box's top. On a street the detail has, and on
    // a floor only the coarse shapes have.
    for (const bool street : {true, false}) {
        int held = 0, runs = 0;
        for (const float wide : {1.0f, 1.2f, 1.6f})
            for (const ground::What what : {ground::kGroup, ground::kStatic}) {
                const Got g = HandOnTop(
                    [&](Sim& s, Both& b) {
                        s.words.floor = true;
                        const Box floor = Before(s, -5.0f, -0.3f, 12.0f, 0.3f, 10.0f, 3);
                        Box post = Before(s, 0.40f + wide * 0.5f - 0.1f, 0.0f, 0.2f, 1.10f, 0.2f, 70), box = Before(s, 0.40f - 0.25f, 0.0f, wide, 1.10f, wide, 70);
                        post.what = box.what = what;
                        s.boxes = {post}, b.coarse = {box, floor};
                        if (street)
                            s.boxes.push_back(floor);
                    },
                    1.10f);
                held += g.held, ++runs;
            }
        Report(street ? "F5" : "F6", street ? "the top of a box round a post, on a street" : "the same on a floor only the coarse shapes have", held == 0, "%d frames held in %d tries, boxes of 1.0 to 1.6 m", held, runs);
    }
    const Set bed = [](Sim& s, Both& b) {
        s.boxes = {Before(s, 0.0f, 0.0f, 3.0f, 0.55f, 2.0f, 80)};      // (a truck's bed at 0.55)
        b.coarse = {Before(s, 0.0f, 0.0f, 3.0f, 1.10f, 2.0f, 80)};     // (its box to the rails)
    };
    const Got lid = HandOnTop(bed, 1.10f), real = HandOnTop(bed, 0.55f);
    Report("F4", "the lid of an open bed: through it, onto the bed", Free(lid) && Held(real), "%d frames at the lid; on the bed %d of %d", lid.held, real.held, real.frames);
}

// ---- D: the reading of the game's code wrong somewhere ----
void RowsDefence() {
    const auto passed = [](bool bare, float height) {
        return Set([bare, height](Sim& s, Both& b) {
            s.boxes.clear();
            b.coarse = {Before(s, 0.45f, 0.0f, 2.84f, height, 0.47f, 90)};
            if (bare)
                b.bare = {90};
        });
    };
    Both told;
    const Got hand = HandAtSide(passed(true, 1.35f), 1.2f, 1, 0.0f, &told), gun = GunAtSide(passed(true, 1.35f), 1.2f), off = HandAtSide(passed(true, 1.35f), 1.2f, 0);
    Report("D1", "a thing with no detail shape the detail ray passed", Held(hand) && Held(gun) && Free(off) && told.both.Told().bare > 0, "a hand %d of %d, the gun %d of %d; allsolid 0: %d", hand.held, hand.frames, gun.held,
           gun.frames, off.held);
    const Got one = HandAtSide(passed(false, 1.35f), 1.2f, 1), two = HandAtSide(passed(false, 1.35f), 1.2f, 2), high = HandAtSide(passed(false, 3.4f), 1.2f, 2);
    Report("D2", "allsolid 2: a coarse side with no detail near", Free(one) && Held(two) && Held(high), "1: %d; 2: %d of %d; 3.4 m high: %d", one.held, two.held, two.frames, high.held);
}

// ---- H: never stuck ----
void RowsWalk() {
    // Walking past the sandbags at 1.4 m/s with a hand 5 cm in: from the ticks that tell he moves, drawn is real.
    const Set bags = [](Sim& s, Both& b) {
        s.boxes = {Before(s, 0.45f, 0.0f, 28.4f, 1.36f, 0.47f, 101)};
        b.coarse = s.boxes, b.bare = {101};
    };
    const Got past = HandAtSide(bags, 1.2f, 1, 1.4f);
    Report("H1", "walking past sandbags with a hand in them", past.held == 0 && past.fine, "held %d of %d frames", past.held, past.frames);
    // The gun up, its muzzle in them, in a shelf's end and in a row of parked cars.
    const Set shelves = [](Sim& s, Both& b) {
        for (int i = 0; i < 12; ++i)
            s.boxes.push_back(Before(s, 0.45f, 0.0f, 0.65f, 2.16f, 2.57f, 200 + i, -2.0f + 1.0f * i));
        b.coarse = s.boxes;
    };
    const Set cars = [](Sim& s, Both& b) {
        for (int i = 0; i < 4; ++i) {
            Box low = Before(s, 0.45f, 0.25f, 4.67f, 0.95f, 1.90f, 300 + i, 5.2f * i), hull = Before(s, 0.45f, 0.0f, 4.67f, 1.39f, 1.90f, 300 + i, 5.2f * i);
            low.what = hull.what = ground::kMoving;
            s.boxes.push_back(low), b.coarse.push_back(hull);
        }
    };
    const Got bagsGun = GunAtSide(bags, 1.2f, 1, 1.4f), shelfGun = GunAtSide(shelves, 1.3f, 1, 1.4f), shelfHand = HandAtSide(shelves, 1.3f, 1, 1.4f), carGun = GunAtSide(cars, 1.0f, 1, 1.4f), carHand = HandAtSide(cars, 1.0f, 1, 1.4f);
    // (The gun is held as he walks, gunslide.h; the hands, by what tools/solidtest.cpp's H1 says of them.)
    Report("H4", "walking along sandbags, shelves, a row of cars", Held(bagsGun) && shelfGun.fine && shelfGun.held > 0 && Free(shelfHand) && carGun.fine && carGun.held > 0 && Free(carHand),
           "frames held: the gun at sandbags %d, at shelves %d (a hand %d), at cars %d (a hand %d)", bagsGun.held, shelfGun.held, shelfHand.held, carGun.held, carHand.held);
    // A car his hand lies on drives off along itself, or away from him, or comes at him: the arm is never dragged with it.
    {
        float drag = 0.0f;
        int before = 0, after = 0, along = 0;  // (along: its side is still where it was while it goes by, so the hand may lie on that)
        for (const int way : {0, 1, 2}) {
            Sim c = Ready(false);
            Both q;
            q.Join(c);
            cars(c, q);
            c.palm[1][1] = 1.0f, c.palm[1][2] = -0.392f;
            c.Run(1.0f);
            before += c.handMoved[1];
            const float room[3] = {way == 0 ? 6.0f : 0.0f, 0.0f, way == 1 ? -6.0f : way == 2 ? 2.0f : 0.0f}, none[3] = {};
            float to[3], from[3];
            c.ToWorld(room, to), c.ToWorld(none, from);
            for (std::vector<Box>* v : {&c.boxes, &q.coarse})
                for (Box& k : *v)
                    for (int i = 0; i < 3; ++i)
                        k.velocity[i] = to[i] - from[i];
            for (int n = 0; n < 72; ++n) {
                for (size_t k = 0; k < q.coarse.size(); ++k)
                    for (int i = 0; i < 3; ++i)
                        q.coarse[k].at[i] += q.coarse[k].velocity[i] / c.hz;
                c.Frame();
                drag = std::fmax(drag, solid::Length(c.handMove[1]));
                (way == 0 ? along : after) += n > 12 && c.handMoved[1];
            }
            c.after = nullptr;
        }
        Report("H5", "a car that drives off, or at him, with a hand on it", before == 3 && after == 0 && drag <= solid::kHandMost + 0.001f, "held before by %d of 3; the hand moved %.0f mm at the most, held %d frames after a sixth of a second (%d on its side going by)", before, drag * 1000.0f, after, along);
    }
    Sim s = Ready(false);
    Both b;
    b.Join(s);
    kOverpass(s, b);
    s.palm[1][2] = -0.40f, s.palm[1][1] = 0.94f;
    s.Run(0.3f);
    s.palm[1][1] = 0.80f;
    s.palmVelocity[1][1] = 0.0f;
    s.Run(0.6f);
    const auto on = [&] { return s.handMoved[1] || s.world.lift[2] > 0.001f; };
    const bool held = on();
    // (The floor he's on is never let go of, moving or not: solid.h. What walking frees is a wall and a table.)
    s.walk[0] = 1.4f;
    int walking = 0;
    float worst = 0.0f;
    for (int n = 0; n < 72; ++n) {
        s.Frame();
        walking += on();
        worst = std::fmax(worst, 0.84f - (0.80f - 0.015f + s.handMove[1][1] + s.world.lift[2]));
    }
    s.walk[0] = 0.0f;
    s.Run(1.0f);
    const bool again = on();
    // Another level: nothing there any more.
    b.both.Forget();
    b.coarse.clear(), s.boxes.clear();
    s.Run(1.5f);
    Report("H2", "on the overpass's floor: carried walking too; another level", held && walking == 72 && worst < 0.004f && again && !on(), "held %s; walking %d of 72 frames, %.1f mm in at the most; stood again %s; the level gone %s", held ? "yes" : "NO",
           walking, worst * 1000.0f, again ? "yes" : "NO", on() ? "STILL HELD" : "free");
    s.after = nullptr;
    // The same place asked again after Forget: a new verdict, not the old one's.
    allsolid::Both forget;
    int asked = 0;
    bool lone = true;
    const auto one = [&](unsigned long long now) {
        ground::FanAnswer a;
        a.n = 1;
        ground::Segment& g = a.asked[0];
        g.from[1] = 1.0f, g.to[1] = -1.0f, g.flags = 0xB5, g.tag = solid::kFeet;
        float spent = 0.0f;
        const auto cast = [&](const float* from, const float* to, uint32_t flags) {
            allsolid::Met m;
            m.ok = true, ++asked;
            if (!(flags & 1u) || !lone) {
                m.hit.hit = from[1] > 0.0f && to[1] < 0.0f;
                m.hit.along = 0.5f, m.hit.normal[1] = 1.0f, m.hit.what = ground::kGroup, m.hit.entity = 9;
            }
            return m;
        };
        const auto none = [](const ground::SweepHit&) { return false; };
        for (int k = 0; k < 3; ++k) {
            a.hit[0] = ground::SweepHit{}, a.lost[0] = true;
            forget.First(a, spent, 250.0f, 1, now, cast, none);
            if (!forget.Done(0))
                a.lost[0] = false;  // (its own ray: nothing met)
            forget.Run(a, spent, 250.0f, 1, now, cast, none);
        }
        return a.hit[0].hit;
    };
    const bool first = one(1000);
    const int cold = asked;
    asked = 0;
    const bool second = one(1100);
    const int warm = asked;
    lone = false;
    const bool kept = one(1200);
    forget.Forget();
    const bool after = one(1300);
    Report("H3", "a place's verdict kept, and forgotten with the level", first && second && kept && !after && warm == 3 && cold > warm, "%d casts the first time, %d after; forgotten: %s", cold, warm, after ? "STILL there" : "asked anew");
}

// ---- T: the time ----
void RowsTimes() {
    const auto run = [](const Set& set, bool down, Both& b) {
        Sim s = Ready(true);
        s.hands = s.words.hands = true;
        s.hand[0].free = s.hand[1].free = true;
        s.palm[0][0] = -0.2f, s.palm[0][1] = 1.3f, s.palm[0][2] = -0.3f;
        s.parts = true, s.words.floor = true;
        b.Join(s);
        set(s, b);
        if (down)
            s.palm[0][1] = s.palm[1][1] = 0.82f, s.palm[0][2] = s.palm[1][2] = -0.40f;
        b.casts = b.fans = b.own = 0, b.worst = 0.0f, b.most = 0;
        for (int n = 0; n < 720; ++n) {  // (moved about, half a metre and more: new places)
            s.palm[1][0] = 0.2f + 0.25f * std::sin(n * 0.05f), s.palm[0][0] = -0.2f + 0.25f * std::sin(n * 0.04f);
            s.palmVelocity[1][0] = 0.9f * std::cos(n * 0.05f), s.palmVelocity[0][0] = 0.7f * std::cos(n * 0.04f);
            s.Frame();
        }
        s.after = nullptr;
        return static_cast<float>(b.own) / static_cast<float>(b.fans);
    };
    Both air, floor, late;
    const Set open = [](Sim& s, Both& b) { s.boxes = {Before(s, -20.0f, -0.5f, 60.0f, 0.5f, 60.0f, 3)}, b.coarse = s.boxes; };
    const float rays = run(open, false, air), more = static_cast<float>(air.casts) / static_cast<float>(air.fans);
    const float raysFloor = run(kOverpass, true, floor), moreFloor = static_cast<float>(floor.casts) / static_cast<float>(floor.fans);
    late.perCast = 14.0f;
    run(kOverpass, true, late);
    // (A cast begun within the time ends after it: CastFan's own rays always could.)
    Report("T1", "the casts more a frame", more < rays * 0.15f && moreFloor < 12.0f && air.worst <= 250.0f && floor.worst <= 250.0f + 8.3f && late.worst <= 250.0f + 14.0f,
           "in the open %.1f rays a fan and %.1f casts more (%.0f us at 8.3 each, %.0f the worst fan); both hands and the gun on the overpass's floor %.1f and %.1f (%.0f us in all, %.0f the worst); at 14 us a cast %.0f the worst",
           rays, more, more * 8.3f, air.worst, raysFloor, moreFloor, (raysFloor + moreFloor) * 8.3f, floor.worst, late.worst);
    // Held all the while: the gun and both hands on such a floor, lying and stood, still and moved about, at each price of a cast.
    const auto kept = [](bool lying, bool detail, bool about, float per, char* text, size_t size) {
        Sim s = Ready(true);
        s.hands = s.words.hands = true;
        s.hand[0].free = s.hand[1].free = true;
        s.parts = s.haveUnder = s.words.floor = true;
        Both b;
        b.perCast = per;
        b.Join(s);
        const float top = lying ? 1.30f : 0.84f;
        s.boxes = {Before(s, -20.0f, -7.5f, 60.0f, 0.5f, 60.0f, 3)};
        b.coarse = s.boxes;
        const Box pave = Before(s, -5.0f, top - 0.24f, 12.0f, 0.24f, 10.0f, 1173);
        b.coarse.push_back(pave);
        if (detail)
            s.boxes.push_back(pave);
        s.palm[0][0] = -0.2f, s.palm[1][0] = 0.2f;
        s.palm[0][1] = s.palm[1][1] = top - 0.02f, s.palm[0][2] = s.palm[1][2] = -0.40f;
        s.grip[1] = lying ? top - 0.02f : 0.98f;
        s.Run(1.5f);
        int gun = 0, hand[2] = {}, n = 0;
        float deepest = 0.0f;
        for (; n < 720; ++n) {
            if (about) {
                s.palm[1][0] = 0.2f + 0.25f * std::sin(n * 0.05f), s.palm[0][0] = -0.2f + 0.25f * std::sin(n * 0.04f);
                s.palmVelocity[1][0] = 0.9f * std::cos(n * 0.05f), s.palmVelocity[0][0] = 0.7f * std::cos(n * 0.04f);
            }
            s.Frame();
            gun += s.world.lift[0] > 0.001f || s.moved;
            for (int k = 0; k < 2; ++k)
                hand[k] += s.handMoved[k] || s.world.lift[1 + k] > 0.001f;
            deepest = std::fmax(deepest, s.Deepest(pave));
        }
        s.after = nullptr;
        std::snprintf(text, size, " %.0f/%.0f/%.0f%% %.0fmm", gun * 100.0f / n, hand[0] * 100.0f / n, hand[1] * 100.0f / n, deepest * 1000.0f);
        return gun == n && hand[0] == n && hand[1] == n && deepest < 0.01f;
    };
    int k = 2;
    for (const bool lying : {true, false})
        for (const bool about : {false, true}) {
            char all[400] = {}, one[80];
            bool good = true;
            for (const float per : {8.3f, 10.0f, 14.0f}) {
                good = kept(lying, false, about, per, one, sizeof(one)) && good;
                std::strcat(all, one);
            }
            kept(lying, true, about, 14.0f, one, sizeof(one));
            char id[8];
            std::snprintf(id, sizeof(id), "T%d", ++k);
            Report(id, lying ? (about ? "lying on such a floor, the hands sliding" : "lying on such a floor") : (about ? "stood over it, the hands sliding" : "stood over it, the muzzle down"), good,
                   "the gun / the hands held, the gun's deepest part in: at 8.3, 10 and 14 us a cast%s; a floor of the detail's own at 14:%s", all, one);
        }
    Both bad;
    bad.faultAt = 1;
    HandOnTop(
        [&bad](Sim& s, Both& b) {
            kOverpass(s, b);
            b.faultAt = 30;
        },
        0.84f, 1, &bad);
    Report("T2", "a cast that faults ends the fan's second questions", bad.faulted && bad.most >= 1, "%d casts, no more in the fan it came in", bad.casts);
}

// ---- W: the word and the wiring ----
void RowsWord() {
    char text[] = "solidgun 1\r\n  allsolid 2 log\r\nallsolidity 1\r\n# allsolid 0\r\npalmflat 1\r\n";
    const size_t length = std::strlen(text);
    const allsolid::Word w = allsolid::Take(text), none = allsolid::Take(nullptr);
    char off[] = "allsolid 0", alone[] = "allsolid\n";
    const allsolid::Word zero = allsolid::Take(off), on = allsolid::Take(alone);
    Report("W1", "allsolid 0/1/2 [log]", w.level == 2 && w.log && none.level == 1 && !none.log && zero.level == 0 && on.level == 1 && std::strlen(text) == length && !std::strstr(text, "allsolid 2") &&
                                             std::strstr(text, "solidgun 1\r\n") && std::strstr(text, "allsolidity 1") && std::strstr(text, "# allsolid 0") && std::strstr(text, "palmflat 1"),
           "its own line alone, taken out of the text");
    Report("W2", "whose rays", allsolid::kShotFirst == solid::kEye && allsolid::kShotLast == solid::kShoulderGrip && allsolid::kFeetTag == solid::kFeet &&
                                   allsolid::kBand == solid::kFloorBand && allsolid::Wanted(solid::kWorldFlags, solid::kBarrel) &&
                                   allsolid::Wanted(solid::kWorldFlags, solid::kPalm1) && allsolid::Wanted(solid::kWorldFlags, solid::kUnderLast) && allsolid::Wanted(solid::kWorldFlags, solid::kFeet) &&
                                   allsolid::Wanted(palmflat::kRayFlags, palmflat::kFirstTag) && !allsolid::Wanted(solid::kWorldFlags, solid::kEye) && !allsolid::Wanted(solid::kWorldFlags, solid::kHeadMuzzle) &&
                                   !allsolid::Wanted(0x95, solid::kBarrelBody) && !allsolid::Wanted(0x85, solid::kBody0),
           "the gun's, the hands', the floor's and the flat palm's; not the shot's own way, not the rays at soldiers");
    // Off: the answers to the bit, nothing cast.
    Both b;
    b.level = 0;
    Sim s = Ready(false);
    kOverpass(s, b);
    bool same = true;
    s.after = [&](ground::FanAnswer& a, unsigned long long now) {
        const ground::FanAnswer was = a;
        float spent = 0.0f;
        const auto cast = [&](const float*, const float*, uint32_t) { return ++b.casts, allsolid::Met{}; };
        const auto all = [](const ground::SweepHit&) { return true; };
        same = same && b.both.First(a, spent, 250.0f, 0, now, cast, all) == 0;
        for (int i = 0; i < a.n; ++i)
            same = same && !b.both.Done(i);
        b.both.Run(a, spent, 250.0f, 0, now, cast, all);
        same = same && std::memcmp(&was, &a, sizeof(a)) == 0;
    };
    s.palm[1][1] = 0.80f;
    s.Run(1.0f);
    s.after = nullptr;
    Report("W3", "allsolid 0", same && b.casts == 0, "the fan's answers to the bit, %d casts", b.casts);
    std::string ground, skin;
    if (!Slurp("src\\ground.cpp", ground) || !Slurp("src\\skin.cpp", skin)) {
        Report("W4", "the sources read", false, "src\\ground.cpp or skin.cpp NOT FOUND beside the build folder or here");
        return;
    }
    const std::string fan = Body(ground, "void CastFan(uint32_t world, const FanAsked& fan, ground::FanAnswer& out) {"), both = Body(ground, "Cast CastBoth(uint32_t world, const Request& q) {");
    Report("W4", "ground.cpp and skin.cpp",
           InOrder(fan, {"AskBothFirst(world, out, spent, faulted)", "g_both.Done(i)", "CastDrawn(world, q)", "AskBoth(world, out, spent, faulted);", "out.at = GetTickCount64();"}) &&
               Has(both, "const bool loose = q.purpose == kForAsker || q.purpose == kForWay;") && Has(both, "if (!loose || !(q.flags & 1u)") && Has(Body(ground, "void ForgetLocked() {"), "g_bothForget.store(true") &&
               InOrder(Body(skin, "void ReadWeaponSelection() {"), {"ground::ReadBothWord(nullptr);", "ground::ReadBothWord(text);", "for (char* line = text; line && *line;) {"}),
           "after every first answer of the fan; the loose things' rule as it was; forgotten with the level; the word read before the loop");
}

}  // namespace

#ifndef ALLSOLID_WORLD_ONLY  // (tools/solidpropstest.cpp takes this whole file in for its made-up world)
int main() {
    std::printf("allsolidtest: which of a thing's two shapes stops the gun and the hands (src/allsolid.h), in solidtest's made-up world\n");
    RowsProps();
    RowsCar();
    RowsFloor2();
    RowsFalse();
    RowsDefence();
    RowsWalk();
    RowsTimes();
    RowsWord();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
#endif
