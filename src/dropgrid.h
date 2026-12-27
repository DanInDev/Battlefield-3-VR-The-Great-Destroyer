#pragma once
// The proof, in any level at any place, that what is let go of lands on what is there: weapon.txt "dropgrid N" (another number each time). 24 magazines of
// the gun in hand round the soldier, 0.4 to 2.5 m off, one after another: a third let go of at a hand's height in the open, a third from 5 to 40 cm UNDER
// the surface there (as a hand of a player lying prone is), a third thrown at 3 to 6 m/s at the nearest walls and at what stands higher than his floor.
// Each, once it lies, looked at by rays of its own, not by what landing.h believed of it:
//   from the eye to it, and down from 30 cm over it: a face its middle is behind of. Which way did it get there? The way it went was kept (every few
//     centimetres, from the eye on): where that last crossed the face's plane, a short ray through it. The face is there: it FELL THROUGH it, thin floor or
//     thick, thrown or let go of. It isn't: it went over or round it, and lies behind or under it by an open way (counted as lying, and how many said);
//   back from it to the eye: nothing met, or the very face the eye's ray met: it's INSIDE that;
//   down from its middle and its two ends: what it lies on, how deep it's in that; nothing within 4 cm of its underside: HANGING.
// One line at the end, one for each bad one. Pure: landingrun.cpp gives it the game's rays and magazines, tools/landingtest.cpp a made-up world's.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "landing.h"

namespace landing {

class Grid {
public:
    static constexpr int kMany = 24;
    static constexpr int kAtOnce = 7;       // lying and falling at once (loose keeps ten, and his own are among them)
    static constexpr float kEvery = 0.25f;  // s from one to the next
    static constexpr float kLongest = 9.0f; // s: still moving then, looked at as it is

    struct Hooks {
        void* user = nullptr;
        // A magazine let go of with its middle there at that speed: its id, 0 none.
        int (*lay)(void* user, V middle, V velocity, float turn, int n) = nullptr;
        void (*remove)(void* user, int id) = nullptr;
        // How far its lowest point is under this plane, m (below 0: over it).
        float (*into)(void* user, int id, V point, V normal) = nullptr;
        const char* (*kind)(int kind) = nullptr;
        void (*say)(void* user, const char* line) = nullptr;
    };
    struct Totals {
        int let = 0, lying = 0, fell = 0, inside = 0, hanging = 0, moving = 0, lost = 0, unseen = 0;
        float deepest = 0.0f;
    };

    bool Running() const { return stage_ != Stage::kIdle; }
    const Totals& totals() const { return totals_; }

    // eye: the soldier's own; floorY: his feet's height; ahead: the way he looks (across).
    void Begin(int number, V eye, float floorY, V ahead, const char* stance) {
        *this = Grid{};
        number_ = number, eye_ = eye, floorY_ = floorY, stance_ = stance;
        ahead.y = 0.0f;
        ahead_ = Len(ahead) > 0.01f ? Unit(ahead) : V{0.0f, 0.0f, 1.0f};
        stage_ = Stage::kLook;
        for (int i = 0; i < kMany; ++i) {
            One& o = one_[i];
            o.way = i % 3;
            const float x = static_cast<float>(i) / static_cast<float>(kMany - 1);
            const V dir = Round(2.39996f * static_cast<float>(i));
            const float hand = std::max(eye.y - 0.35f, floorY + std::min(0.2f, 0.7f * (eye.y - floorY)));
            const V at = eye + dir * (0.4f + 2.1f * x);
            o.place = {at.x, hand, at.z};
            o.ask[0].Set(eye, o.place);
        }
        for (int i = 0; i < kRound; ++i)
            wall_[i].Set(eye + V{0.0f, -0.05f, 0.0f}, eye + V{0.0f, -0.05f, 0.0f} + Round(6.2831853f * static_cast<float>(i) / kRound) * 7.0f);
    }
    void Stop(const Hooks& h) {
        for (One& o : one_)
            if (o.id)
                h.remove(h.user, o.id), o.id = 0;
        stage_ = Stage::kIdle;
    }

    // Once a frame, before the things are stepped. things: those there are, their places now.
    void Step(const Hooks& h, const Rays& rays, const Thing* things, int n, float dt) {
        if (stage_ == Stage::kIdle)
            return;
        time_ += dt;
        if (stage_ == Stage::kLook) {
            if (!Look(rays, dt)) {
                if (time_ > 6.0f) {
                    Say(h, "Drop grid %d: no rays answered here in 6 s (the ground's rays off, or this level's world not found): nothing let go of", number_);
                    stage_ = Stage::kIdle;
                }
                return;
            }
            Aim();
            stage_ = Stage::kDrop;
            begun_ = time_;
        }
        int out = 0, left = 0;
        for (int i = 0; i < kMany; ++i) {
            One& o = one_[i];
            if (o.state == State::kFalling || o.state == State::kAsked)
                ++out, Watch(h, rays, o, i, things, n, dt);
            left += o.state != State::kDone;
        }
        since_ += dt;
        if (next_ < kMany && out < kAtOnce && since_ >= kEvery) {
            One& o = one_[next_];
            since_ = 0.0f;
            o.id = h.lay(h.user, o.start, o.velocity, 1.7f * static_cast<float>(next_), next_);
            if (o.id) {
                o.state = State::kFalling, ++totals_.let;
                o.Went(eye_);
                if (o.way != 2)
                    o.apart = 0.0f, o.Went(o.place);  // (in the open there, as the eye saw)
                if (o.way == 1)
                    o.fromEye.Set(eye_, o.start);
                o.apart = 0.0f, o.Went(o.start), o.apart = 0.05f;
            } else if (++refused_ > 12) {
                Say(h, "Drop grid %d: no magazine could be let go of (no gun with a magazine drawn in the hand, or no room among what lies): stopped after %d", number_, totals_.let);
                Stop(h);
                return;
            } else {
                --next_;
            }
            ++next_;
        }
        if (!left)
            Tell(h);
    }

private:
    static constexpr int kRound = 16, kPath = 48;
    static constexpr float kBehind = 0.005f;  // m its middle is behind a face, to be behind it at all
    enum class Stage : uint8_t { kIdle, kLook, kDrop };
    enum class State : uint8_t { kWaiting, kFalling, kAsked, kDone };
    struct One {
        int way = 0;               // 0 in the open, 1 under the surface, 2 thrown
        State state = State::kWaiting;
        V place;                   // a hand's height there, in the open
        bool floor = false;        // the surface under it: where it must not come under
        V on, normal;
        int kind = 0;
        V start, velocity;
        int id = 0;
        float age = 0.0f, still = 0.0f, half = 0.1f;
        V middle, ends[2];
        Ask fromEye;               // one let go of under a surface: whether the eye sees that place all the same (under a desk's front edge)
        Ask ask[12];               // 0 the eye's, 1 back to it, 2 from over it, 3 its middle down, 4 5 its ends down, 6 to 9 round its middle down; then
                                   // 10 11 through the faces the eye's and the one from over it met, where it went past them
        bool downAsked = false, crossAsked = false;
        V path[kPath];             // the way it went, from the eye on
        int steps = 0;
        float apart = 0.05f;       // m from one of them to the next
        void Went(V at) {
            if (steps && Len(at - path[steps - 1]) < apart)
                return;
            if (steps == kPath) {  // (a long way: every second one of them let go of)
                steps = 0;
                for (int i = 0; i < kPath; i += 2)
                    path[steps++] = path[i];
                apart *= 2.0f;
            }
            path[steps++] = at;
        }
        // Where it last went from before a face to behind it (its middle behind it now). False: never, it was behind it all its way.
        bool Crossed(const Met& face, V& at) const {
            const V n = Unit(face.normal);
            V after = middle;
            for (int i = steps - 1; i >= 0; --i) {
                const float a = Dot(path[i] - face.point, n), b = Dot(after - face.point, n);
                if (a > 0.0f && b <= 0.0f) {
                    at = path[i] + (after - path[i]) * (a / (a - b));
                    return true;
                }
                after = path[i];
            }
            return false;
        }
    };

    V Round(float angle) const {
        const V side{-ahead_.z, 0.0f, ahead_.x};
        return ahead_ * std::cos(angle) + side * std::sin(angle);
    }
    static void Say(const Hooks& h, const char* format, ...) {
        char line[700];
        va_list args;
        va_start(args, format);
        std::vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        h.say(h.user, line);
    }
    // The places looked at: each in the open as far as the eye sees, and the surface under it; the walls round.
    bool Look(const Rays& rays, float dt) {
        bool all = true;
        for (One& o : one_) {
            if (!o.ask[0].Step(rays, dt)) {
                all = false;
                continue;
            }
            if (!o.downAsked) {
                o.downAsked = true;
                if (o.ask[0].met.hit) {
                    const float seen = Len(o.place - eye_) * o.ask[0].met.along;
                    o.place = eye_ + Unit(o.place - eye_) * std::max(seen - 0.12f, 0.05f);
                }
                o.ask[3].Set(o.place, o.place - V{0.0f, 4.0f, 0.0f});
            }
            if (!o.ask[3].Step(rays, dt)) {
                all = false;
                continue;
            }
            const Met& m = o.ask[3].met;
            o.floor = m.hit && m.normal.y > 0.2f, o.on = m.point, o.normal = m.normal, o.kind = m.kind;
        }
        for (Ask& w : wall_)
            all &= w.Step(rays, dt);
        if (!all)
            return false;
        // What a ray begun inside something does: not known of the game's, told here (landing.h needs none of it).
        for (const One& o : one_)
            if (o.floor && !inner_[0].wanted && Len(o.on - o.place) > 0.05f)
                inner_[0].Set(o.on - o.normal * 0.10f, o.on + o.normal * 0.10f), inner_[1].Set(o.on - o.normal * 0.03f, o.on - o.normal * 0.60f);
        for (Ask& a : inner_)
            all &= a.Step(rays, dt);
        return all;
    }
    // Where each is let go of, and how fast.
    void Aim() {
        const Ask* walls[kRound];
        int many = 0;
        for (const Ask& w : wall_)
            if (w.met.hit)
                walls[many++] = &w;
        std::sort(walls, walls + many, [](const Ask* a, const Ask* b) { return a->met.along < b->met.along; });
        const One* tops[kMany];
        int high = 0;
        for (const One& o : one_)
            if (o.floor && o.on.y > floorY_ + 0.15f && Len(o.on - eye_) > 0.6f)
                tops[high++] = &o;
        std::sort(tops, tops + high, [](const One* a, const One* b) { return a->on.y > b->on.y; });
        int thrown = 0, under = 0;
        for (int i = 0; i < kMany; ++i) {
            One& o = one_[i];
            o.start = o.place, o.velocity = {};
            if (o.way == 1 && o.floor) {
                o.start = o.on - o.normal * (0.05f + 0.05f * static_cast<float>(under++ % 8));
            } else if (o.way == 2) {
                const int k = thrown++;
                const float speed = 3.0f + 3.0f * static_cast<float>(k) / 7.0f;
                const bool top = high > 0 && (k % 3 == 2 || !many);
                V to = eye_ + Round(0.7854f * static_cast<float>(k)) * 3.0f;
                if (top)
                    to = tops[(k / 3) % high]->on;
                else if (many)
                    to = walls[(k - k / 3) % std::min(many, 5)]->met.point;
                V from = eye_ + Unit(to - eye_) * std::min(0.35f, 0.4f * Len(to - eye_));
                from.y -= std::min(0.15f, 0.3f * (eye_.y - floorY_));
                o.start = from;
                const float s = Len(to - from) / speed;  // (so that it gets there: its fall on the way made up for, a second of it at most)
                o.velocity = Unit(to - from) * speed + V{0.0f, 0.5f * 9.81f * std::min(s, 0.6f), 0.0f};
            }
        }
        walls_ = many, tops_ = high;
    }
    void Watch(const Hooks& h, const Rays& rays, One& o, int i, const Thing* things, int n, float dt) {
        o.age += dt;
        const Thing* t = nullptr;
        for (int k = 0; k < n; ++k)
            if (things[k].id == o.id)
                t = &things[k];
        if (!t && o.age > 0.2f) {
            ++totals_.fell;
            Bad(h, o, i, "is gone: nothing under it for 5 s");
            o.state = State::kDone, o.id = 0;
            return;
        }
        if (o.state == State::kFalling && t) {
            o.Went(t->middle);
            o.still = t->resting ? o.still + dt : 0.0f;
            if (o.still < 0.25f && o.age < kLongest)
                return;
            totals_.moving += !t->resting;
            o.middle = t->middle, o.ends[0] = t->ends[0], o.ends[1] = t->ends[1], o.half = t->half;
            o.ask[0].Set(eye_, o.middle);
            o.ask[1].Set(o.middle, eye_);
            // (From over it, or from over the surface it was let go of at, or his own floor's where it's far under that.)
            float over = o.middle.y + 0.30f;
            if (o.way != 2 && o.floor)
                over = std::max(over, o.on.y + 0.05f);
            if (o.middle.y < floorY_ - 0.02f)
                over = std::max(over, floorY_ + 0.05f);
            o.ask[2].Set({o.middle.x, over, o.middle.z}, o.middle - V{0.0f, 0.6f, 0.0f});
            o.ask[3].Set(o.middle, o.middle - V{0.0f, 0.6f, 0.0f});
            for (int e = 0; e < 2; ++e) {
                const V in = o.middle + (o.ends[e] - o.middle) * 0.9f;
                o.ask[4 + e].Set(in + V{0.0f, 0.03f, 0.0f}, in - V{0.0f, 0.4f, 0.0f});
            }
            for (int r = 0; r < 4; ++r) {
                const V in = o.middle + V{r == 0 ? 0.05f : r == 1 ? -0.05f : 0.0f, 0.03f, r == 2 ? 0.05f : r == 3 ? -0.05f : 0.0f};
                o.ask[6 + r].Set(in, in - V{0.0f, 0.4f, 0.0f});
            }
            o.state = State::kAsked;
        }
        if (o.state != State::kAsked)
            return;
        bool all = true;
        for (Ask& a : o.ask)
            all &= a.Step(rays, dt);
        all &= o.fromEye.Step(rays, dt);
        if (all && !o.crossAsked) {
            o.crossAsked = true;
            if (o.fromEye.back && !o.fromEye.met.hit && o.steps > 1)
                o.path[1] = eye_;  // (seen there: in the open by the eye's own line, not through the surface over it)
            for (int k = 0; k < 2; ++k) {
                const Met& face = o.ask[k == 0 ? 0 : 2].met;
                V at;
                if (!face.hit || Dot(o.middle - face.point, Unit(face.normal)) > -kBehind || !o.Crossed(face, at))
                    continue;
                o.ask[10 + k].Set(at + Unit(face.normal) * 0.04f, at - Unit(face.normal) * 0.04f);
                all &= o.ask[10 + k].Step(rays, dt);
            }
        }
        if (all)
            Judge(h, o, i);
        else if (o.age > kLongest + 4.0f)
            ++totals_.lost, Done(h, o);
    }
    void Done(const Hooks& h, One& o) {
        if (o.id)
            h.remove(h.user, o.id);
        o.id = 0, o.state = State::kDone;
    }
    void Bad(const Hooks& h, const One& o, int i, const char* what) {
        static const char* const kWays[] = {"let go of in the open", "let go of under the surface", "thrown"};
        Say(h, "Drop grid %d: magazine %d (%s at %.2f %.2f %.2f; the surface there %s%.2f, %s) %s; now at %.2f %.2f %.2f", number_, i + 1, kWays[o.way], o.start.x, o.start.y,
            o.start.z, o.floor ? "at y " : "not known, y ", o.floor ? o.on.y : 0.0f, o.floor ? h.kind(o.kind) : "nothing", what, o.middle.x, o.middle.y, o.middle.z);
    }
    void Judge(const Hooks& h, One& o, int i) {
        const Met &eye = o.ask[0].met, &back = o.ask[1].met, &over = o.ask[2].met;
        const bool seen = !eye.hit || Dot(o.middle - eye.point, Unit(eye.normal)) > -kBehind;
        char what[200];
        for (int k = 1; k >= 0; --k) {
            if (!o.ask[10 + k].wanted || !o.ask[10 + k].met.hit)
                continue;
            const Met& face = k == 0 ? eye : over;
            const float deep = Dot(face.point - o.middle, Unit(face.normal)) * 100.0f;
            if (face.normal.y > 0.5f)
                std::snprintf(what, sizeof(what), "FELL THROUGH: %.0f cm under %s over it (material %d)", deep, h.kind(face.kind), face.material);
            else
                std::snprintf(what, sizeof(what), "WENT THROUGH: %.0f cm behind %s's side (material %d)", deep, h.kind(face.kind), face.material);
            ++totals_.fell;
            Bad(h, o, i, what);
            Done(h, o);
            return;
        }
        if (!seen) {
            // (The same face at the same place; an edge the line only cuts has two faces near each other, each its own way.)
            const bool inside = !back.hit || (Len(back.point - eye.point) < 0.008f && std::fabs(Dot(Unit(back.normal), Unit(eye.normal))) > 0.9f);
            if (inside) {
                std::snprintf(what, sizeof(what), "is INSIDE %s (material %d), %.0f cm behind its face", h.kind(eye.kind), eye.material, Len(o.middle - eye.point) * 100.0f);
                ++totals_.inside;
                Bad(h, o, i, what);
                Done(h, o);
                return;
            }
            ++totals_.unseen;
        }
        // What it lies on: the nearest to its underside of what's under its middle and its ends.
        float best = -1e9f;
        const Met* on = nullptr;
        for (int k = 3; k < 6; ++k) {
            const Met& m = o.ask[k].met;
            if (!m.hit || m.normal.y < 0.15f)
                continue;
            // (An end's own height over what's under it, for an end's: the plane doesn't go on under the rest of it.)
            const float in = k == 3 ? h.into(h.user, o.id, m.point, m.normal) : -std::max(Dot(o.middle + (o.ends[k - 4] - o.middle) * 0.9f - m.point, m.normal) - 0.03f, 0.0f);
            if (!on || (best < -0.04f && in > best))
                best = in, on = &m;
        }
        for (int k = 6; k < 10 && best < -0.04f; ++k) {  // (over an edge: just beside its middle, then)
            const Met& m = o.ask[k].met;
            const float in = m.hit && m.normal.y > 0.15f ? h.into(h.user, o.id, m.point, m.normal) : -1e9f;
            if (in > best && in < 0.03f)
                best = in, on = &m;
        }
        if (!on || best < -0.04f) {
            std::snprintf(what, sizeof(what), "is HANGING: %s", on ? "" : "nothing within 40 cm under it");
            if (on)
                std::snprintf(what, sizeof(what), "is HANGING %.0f cm over %s", -best * 100.0f, h.kind(on->kind));
            ++totals_.hanging;
            Bad(h, o, i, what);
        } else {
            totals_.deepest = std::max(totals_.deepest, best);
            ++totals_.lying;
            coarse_ += on->coarse;
            bool told = false;
            for (int k = 0; k < kindsSeen_ && !told; ++k)
                if (kinds_[k] == on->kind)
                    ++counts_[k], told = true;
            if (!told && kindsSeen_ < 10)
                kinds_[kindsSeen_] = on->kind, counts_[kindsSeen_++] = 1;
            if (best > 0.03f) {
                std::snprintf(what, sizeof(what), "lies %.1f cm into %s (material %d)", best * 100.0f, h.kind(on->kind), on->material);
                Bad(h, o, i, what);
            }
        }
        Done(h, o);
    }
    void Tell(const Hooks& h) {
        char on[300] = "";
        int at = 0;
        for (int k = 0; k < kindsSeen_ && at < 260; ++k)
            at += std::snprintf(on + at, sizeof(on) - static_cast<size_t>(at), "%s%s %d", k ? ", " : "", h.kind(kinds_[k]), counts_[k]);
        const Totals& t = totals_;
        char more[200] = "";
        at = 0;
        if (t.moving)
            at += std::snprintf(more + at, sizeof(more) - static_cast<size_t>(at), "; %d still moving after %.0f s", t.moving, static_cast<double>(kLongest));
        if (t.lost)
            at += std::snprintf(more + at, sizeof(more) - static_cast<size_t>(at), "; %d not told (its rays lost)", t.lost);
        if (t.unseen)
            at += std::snprintf(more + at, sizeof(more) - static_cast<size_t>(at), "; %d of them behind or under something, by an open way", t.unseen);
        if (coarse_)
            std::snprintf(more + at, sizeof(more) - static_cast<size_t>(at), "; %d on what only the coarse shapes have", coarse_);
        Say(h, "Drop grid %d: %d let go of (%s, eye %.2f m over his feet, at %.2f %.2f %.2f; %d walls within 7 m, %d tops): %d lying on what is there, %d fell through, %d inside "
               "something, %d hanging; the deepest %.1f cm; on: %s%s; %.0f s", number_, t.let, stance_, eye_.y - floorY_, eye_.x, eye_.y, eye_.z, walls_, tops_, t.lying, t.fell, t.inside,
            t.hanging, t.deepest * 100.0f, on[0] ? on : "nothing", more, time_ - begun_);
        if (inner_[0].wanted) {
            const Met &up = inner_[0].met, &down = inner_[1].met;
            Say(h, "Drop grid %d: a ray begun 10 cm under the surface (%s) going up %s; one begun 3 cm under it going down %s", number_, h.kind(one_[0].kind),
                !up.hit ? "met nothing" : Dot(up.normal, up.point - inner_[0].from) > 0.0f ? "met the surface from behind, its normal out" : "met the surface from behind, its normal turned to the ray",
                !down.hit ? "met nothing within 60 cm" : Dot(down.normal, down.point - inner_[1].from) > 0.0f ? "met its underside, the normal out" : "met another face under it");
        }
        stage_ = Stage::kIdle;
    }

    Stage stage_ = Stage::kIdle;
    int number_ = 0, next_ = 0, refused_ = 0, walls_ = 0, tops_ = 0, coarse_ = 0;
    V eye_, ahead_;
    float floorY_ = 0.0f, time_ = 0.0f, begun_ = 0.0f, since_ = 1.0f;
    const char* stance_ = "";
    One one_[kMany];
    Ask wall_[kRound], inner_[2];
    int kinds_[10] = {}, counts_[10] = {}, kindsSeen_ = 0;
    Totals totals_;
};

}  // namespace landing
