#pragma once
// landing.h's keeper round loose::Step: the things out in the world handed to it, what it says put where it says, the ground about each given to loose's
// step. No game calls: landingrun.cpp runs it in the game, tools/landingtest.cpp in made-up worlds.

#include "landing.h"
#include "loose.h"

namespace landing {

class Stepper {
public:
    Keeper keeper;
    Put puts[Keeper::kPuts];
    int put = 0;
    bool walls = true;  // weapon.txt "loosewalls": what isn't a floor stops them too

    // Each frame first: whether "landing" is on. The frame is one kept from frame to frame (hands.cpp's), so what Before put into it last is taken out: off,
    // the things ask for the ground as they did before all this, and nothing kept of them is left.
    bool Switch(bool on, loose::Frame& f) {
        f.about = nullptr, f.aboutUser = nullptr;
        if (!on && on_)
            Clear();
        return on_ = on;
    }
    // Before loose::Step: eye, the head as drawn, and body, the soldier's own eye, in the world. floor: the ground under a place of the world. What's put
    // somewhere else this frame: puts[0..put).
    void Before(loose::Frame& f, const float* eye, const float* body, const Rays& rays, FloorFn floor, void* user) {
        Gather(f);
        floor_ = floor, user_ = user;
        put = keeper.Before(rays, things_, count_, Load(eye), Load(body), hand_, f.dt, puts, Keeper::kPuts);
        for (int i = 0; i < put; ++i) {
            const Put& p = puts[i];
            const V on = p.point - origin_;
            const float point[3] = {on.x, on.y, on.z}, normal[3] = {p.normal.x, p.normal.y, p.normal.z};
            loose::PutOn(p.id, f, point, normal, p.keepSpeed, p.bounces, p.eased);
        }
        f.about = &About, f.aboutUser = this;
    }
    // After it: the rays for the next frame.
    void After(loose::Frame& f, const Rays& rays) {
        Gather(f);
        keeper.After(rays, things_, count_, hand_);
    }
    void Clear() { keeper.Clear(), put = 0; }

private:
    void Gather(const loose::Frame& f) {
        origin_ = {static_cast<float>(f.origin[0]), static_cast<float>(f.origin[1]), static_cast<float>(f.origin[2])};
        count_ = loose::Movers(f, movers_, loose::kAll);
        for (int i = 0; i < count_; ++i) {
            const loose::Mover& m = movers_[i];
            Thing& t = things_[i];
            t = Thing{};
            t.slot = m.slot, t.id = m.id, t.casing = m.casing, t.inGun = m.inGun, t.resting = m.resting, t.trusted = m.trusted;
            t.middle = Load(m.middle) + origin_, t.velocity = Load(m.velocity), t.half = m.half;
            t.ends[0] = Load(m.ends[0]) + origin_, t.ends[1] = Load(m.ends[1]) + origin_;
            t.sides[0] = Load(m.sides[0]) + origin_, t.sides[1] = Load(m.sides[1]) + origin_;
            t.age = m.age, t.sinceTouch = m.sinceTouch;
        }
        for (int s = 0; s < 2; ++s) {
            hand_[s] = nullptr;
            if (!f.hands[s].tracked)
                continue;
            const float *r = f.roomToArms, *h = f.hands[s].room;
            for (int k = 0; k < 3; ++k)
                (&at_[s].x)[k] = r[k * 4] * h[3] + r[k * 4 + 1] * h[7] + r[k * 4 + 2] * h[11] + r[k * 4 + 3];
            at_[s] = at_[s] + origin_;
            if (Fine(at_[s]))
                hand_[s] = &at_[s];
        }
    }
    static int About(void* user, int id, const float* at, loose::Plane* planes, int most) {
        auto& me = *static_cast<Stepper*>(user);
        Side sides[loose::kPlanes];
        const int n = me.keeper.About(id, Load(at) + me.origin_, me.floor_, me.user_, me.walls, sides, std::min(most, loose::kPlanes));
        for (int i = 0; i < n; ++i) {
            loose::Plane& p = planes[i];
            p = loose::Plane{};
            Store(sides[i].point - me.origin_, p.point);
            Store(sides[i].normal, p.normal);
            p.surface = loose::kDirt;  // (as the ground's own planes: hands.cpp SoldierFloor)
            p.firm = sides[i].firm, p.reach = sides[i].reach;
            Store(sides[i].toward, p.toward);
        }
        return n;
    }

    static_assert(loose::kAll <= Keeper::kMost);
    bool on_ = true;
    loose::Mover movers_[loose::kAll];
    Thing things_[loose::kAll];
    int count_ = 0;
    V origin_, at_[2];
    const V* hand_[2] = {};
    FloorFn floor_ = nullptr;
    void* user_ = nullptr;
};

}  // namespace landing
