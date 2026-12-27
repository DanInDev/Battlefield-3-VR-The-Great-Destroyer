#pragma once
// One hand through one way of tools/glideworld.h, drawn by one of the rules: weapon.txt "handglide 0" (src/palmflat.h with palmslide.h by its rays, answered a picture late), 1 (src/glideride.h),
// 2 (src/glidewhole.h), called as src/palmflatrun.cpp calls them; judged by tools/glidemeasure.h. For tools/glidejudge.cpp and tools/glideview.cpp. Header only.

#include <chrono>
#include <deque>
#include <memory>

#include "glideride.h"
#include "glidewhole.h"
#include "glidemeasure.h"

namespace gliderun {

using namespace glideworld;
using glidemeasure::Drawn;

inline double Seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Rule {
    bool known = true;       // false: it left the hand to the rules before it
    double micros = 0.0;     // the rule's own time this picture
    int faces = 0;
    virtual ~Rule() = default;
    virtual void Picture(const World& w, palmflat::HandIn in, bool right, palmflat::HandOut& out) = 0;
    virtual std::string Said() const { return {}; }
};

// Today's: as tools/palmworld.h's Player asks it, its rays cast on the same faces and answered so many pictures later.
struct Today : Rule {
    struct Flying {
        ground::Segment asked;
        ground::SweepHit hit;
        unsigned long long at = 0;
        int left = 1, solidRay = -1;
    };
    palmflat::Hand hand;
    std::deque<Flying> flying;
    solid::Ray seen[2];
    int late = 1, rays = 4;

    void Ask(const World& w, const palmflat::HandIn& in, Flying c, const float* from, const float* to) {
        float a[3], b[3];
        for (int i = 0; i < 3; ++i)
            a[i] = from[i] - static_cast<float>(w.base[i]), b[i] = to[i] - static_cast<float>(w.base[i]);
        if (Cast(w, a, b, c.hit))
            for (int i = 0; i < 3; ++i)
                c.hit.point[i] += static_cast<float>(w.base[i]);
        c.at = in.now, c.left = late;
        flying.push_back(c);
    }
    void Picture(const World& w, palmflat::HandIn in, bool right, palmflat::HandOut& out) override {
        const auto less = [&](const float* p, float* o) {
            for (int i = 0; i < 3; ++i)
                o[i] = p[i] - static_cast<float>(in.origin[i]);
        };
        for (auto it = flying.begin(); it != flying.end();) {
            if (--it->left > 0) {
                ++it;
                continue;
            }
            if (it->solidRay >= 0) {
                solid::Ray& r = seen[it->solidRay];
                r = solid::Ray{};
                r.have = true, r.at = it->at;
                std::memcpy(r.from, it->asked.from, 12);
                float way[3];
                palmflat::Less(it->asked.to, it->asked.from, way);
                if (it->hit.hit && solid::Stops(it->hit.what, it->hit.normal, way)) {
                    r.hit = true, r.what = it->hit.what, r.material = it->hit.material;
                    std::memcpy(r.point, it->hit.point, 12), std::memcpy(r.normal, it->hit.normal, 12);
                }
            } else {
                palmflat::Answer(hand, right ? 1 : 0, it->asked, it->hit, false, it->at);
            }
            it = flying.erase(it);
        }
        for (int k = 0; k < 2; ++k)
            if (seen[k].have && in.now <= seen[k].at + 100) {
                in.seen[k] = seen[k];
                less(seen[k].from, in.seen[k].from), less(seen[k].point, in.seen[k].point);
            }
        const double t0 = Seconds();
        palmflat::Frame(hand, in, out);
        ground::Segment ask[ground::kFanMost];
        const int n = palmflat::Ask(hand, in, right ? 1 : 0, ask, 0, ground::kFanMost, palmflat::Rays(hand, in, false));
        micros = (Seconds() - t0) * 1e6;
        for (int i = 0; i < n; ++i) {
            Flying c;
            c.asked = ask[i];
            Ask(w, in, c, ask[i].from, ask[i].to);
        }
        // (The solid world's own two: from the shoulder through the palm, and where it's going. palmworld.h's Player.)
        float palm[3], way[3], onward = 0.0f;
        solid::Place(in.glove, in.skin->centre, palm);
        palm[1] += in.lift;
        palmflat::Less(palm, in.shoulder, way);
        const float l = std::fmax(solid::Length(way), 1e-6f);
        for (float& v : way)
            v /= l;
        for (int i = 0; i < in.skin->count; i += 3) {
            float q[3], x[3], d[3];
            palmflat::Skinned(in.skin->points[i], in.bones, q);
            solid::Place(in.glove, q, x);
            palmflat::Less(x, palm, d);
            onward = std::fmax(onward, solid::Dot(d, way));
        }
        onward = std::fmin(onward + solid::kHandPast, 0.30f);
        const float speed = solid::Length(in.velocity), reach = std::fmin(speed * in.dt * solid::kLeadFrames, 2.0f * solid::kLeadMost) + std::fmax(onward, solid::kHandPast);
        for (int k = 0; k < 2; ++k) {
            if (k == 1 && !(speed > 0.1f))
                continue;
            Flying c;
            c.solidRay = k;
            for (int i = 0; i < 3; ++i) {
                c.asked.from[i] = (k == 0 ? in.shoulder[i] : palm[i]) + static_cast<float>(in.origin[i]);
                c.asked.to[i] = palm[i] + (k == 0 ? way[i] * onward : in.velocity[i] / speed * reach) + static_cast<float>(in.origin[i]);
            }
            Ask(w, in, c, c.asked.from, c.asked.to);
        }
    }
    std::string Said() const override { return hand.why; }
};

// The one rule's: palmflatrun.cpp's Glides(), the faces read by glideworld's Reader.
template <class State, bool (*Step)(State&, const palmflat::HandIn&, const Near&, palmflat::HandOut&), bool (*DrawnAt)(const State&, const int*, float*), void (*Forget)(State&), void (*Say)(const State&, char*, size_t)>
struct Glide : Rule {
    State state{};
    Near faces;
    Reader reader;
    void Picture(const World& w, palmflat::HandIn in, bool, palmflat::HandOut& out) override {
        float real[3], drawn[3], middle[3];
        solid::Place(in.glove, in.skin->centre, real);
        real[1] += in.lift;
        const bool apart = DrawnAt(state, in.origin, drawn);
        float off = 0.0f;
        for (int i = 0; i < 3; ++i) {
            middle[i] = apart ? 0.5f * (real[i] + drawn[i]) : real[i];
            off += apart ? (real[i] - drawn[i]) * (real[i] - drawn[i]) : 0.0f;
        }
        const float radius = std::fmin(nearfaces::kLook + 0.5f * std::sqrt(off), 0.75f);
        reader.Round(w, in.origin, middle, radius, faces);
        this->faces_(faces.count);
        const double t0 = Seconds();
        known = Step(state, in, faces, out);
        micros = (Seconds() - t0) * 1e6;
    }
    void faces_(int n) { Rule::faces = n; }
    std::string Said() const override {
        char text[512] = {};
        Say(state, text, sizeof(text));
        return text;
    }
};
using Ride = Glide<glideride::State, glideride::Step, glideride::Drawn, glideride::Forget, glideride::Say>;
using Whole = Glide<glidewhole::State, glidewhole::Step, glidewhole::Drawn, glidewhole::Forget, glidewhole::Say>;

inline std::unique_ptr<Rule> Make(int way) {
    if (way == 1)
        return std::make_unique<Ride>();
    if (way == 2)
        return std::make_unique<Whole>();
    return std::make_unique<Today>();
}

struct Shot {   // a picture of it, for tools/glideview.cpp
    float t = 0.0f;
    P real, drawn, shoulder;
    std::vector<P> skin, realSkin;
    std::string said;
    float deep = 0.0f, gap = 0.0f;
    bool held = false;
};
struct Run {
    glidemeasure::Result result;
    std::vector<P> trace;       // where the palm was drawn, each picture
    std::vector<P> realTrace;
    std::vector<float> micros;  // each picture's, with something near (else less than none)
    std::vector<Shot> shots;
};
// `rule` through `way` of `place`, so many pictures a second. shots: each picture whole.
inline Run Go(const Place& place, const Way& way, Rule& rule, int skin, float rate, bool judged = true, bool shots = false) {
    Run run;
    World w = place.world;
    const palmflat::Skin& s = palmflat::kSkins[skin];
    const bool right = (skin & 1) != 0;
    auto judge = std::make_unique<glidemeasure::Judge>();
    judge->Begin(w, s, way, 1.0f / rate);
    float bones[handpose::kBones][12];
    for (int k = 0;; ++k) {
        const float t = static_cast<float>(k) / rate;
        if (t > way.seconds)
            break;
        w.At(t);
        Now now;
        way.At(t, now);
        const palmflat::HandIn in = HandOf(w, now, s, right, 1.0f / rate, bones);
        palmflat::HandOut out;
        rule.Picture(w, in, right, out);
        run.result.unknown += !rule.known;
        Drawn d;
        std::memcpy(d.glove, out.set ? out.glove : in.glove, sizeof(d.glove));
        std::memcpy(d.bones, out.set ? out.bones : in.bones, sizeof(d.bones));
        if (!out.set)
            d.glove[7] += in.lift;  // (the solid world's own, as hands.cpp puts it to a hand nobody else draws)
        run.micros.push_back(static_cast<float>(rule.faces || !dynamic_cast<Today*>(&rule) ? (rule.faces ? rule.micros : -rule.micros) : rule.micros));
        if (judged)
            judge->Picture(t, in, now, d);
        float at[3], re[3];
        solid::Place(d.glove, s.centre, at), solid::Place(in.glove, s.centre, re);
        const P less{static_cast<float>(in.origin[0] - w.base[0]), static_cast<float>(in.origin[1] - w.base[1]), static_cast<float>(in.origin[2] - w.base[2])};
        run.trace.push_back(Of(at) + less), run.realTrace.push_back(Of(re) + less);
        if (shots) {
            Shot q;
            q.t = t, q.real = run.realTrace.back(), q.drawn = run.trace.back(), q.shoulder = now.shoulder;
            if (judged)
                q.skin.assign(judge->last.skin, judge->last.skin + s.count), q.realSkin.assign(judge->before.skin, judge->before.skin + s.count), q.deep = judge->deepNow, q.gap = judge->gapNow, q.held = judge->heldNow;
            q.said = rule.Said();
            run.shots.push_back(std::move(q));
        }
    }
    const int unknown = run.result.unknown;
    if (judged)
        run.result = judge->result, run.result.unknown = unknown;
    return run;
}

}  // namespace gliderun
