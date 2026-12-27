// src/glideride.h (weapon.txt "handglide 1"): a person's hand along, round and into things of exact faces: how deep its skin is, how near it lies, how evenly it goes, what it costs.
// With tools/glideworld.h beside it all of that one's places; without it a box alone.
//   glideridetest                     every place, a line each, then the checks
//   glideridetest <place> [<way>]     that one's ways, a line each; a way's own pictures, one a line
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "glideride.h"
#include "palmskinfile.h"
#if __has_include("glideworld.h")
#include "glideworld.h"

namespace {

using glideworld::Now;
using glideworld::P;
using glideworld::Place;
using glideworld::Reader;
using glideworld::Way;
using glideworld::World;

struct Told {
    std::string name;
    float deep = 0.0f, gap = 0.0f, step = 0.0f, turn = 0.0f, off = 0.0f, back = 0.0f, still = 0.0f, late = 0.0f;
    float deepAt = 0.0f, gapAt = 0.0f, stepAt = 0.0f, turnAt = 0.0f, offAt = 0.0f, backAt = 0.0f;
    double micros = 0.0, worst = 0.0;
    int frames = 0;
};
// How far a place is off the things (under a face: negative), every face looked at.
float Truth(const World& w, const std::vector<int>& near_, P x) {
    float least = 1.0f;
    size_t i = 0;
    while (i < near_.size()) {
        const int thing = w.now[static_cast<size_t>(near_[i])].thing;
        float best = 1.0f, its = 1.0f, square = 0.0f;
        for (; i < near_.size() && w.now[static_cast<size_t>(near_[i])].thing == thing; ++i) {
            const nearfaces::Face& f = w.now[static_cast<size_t>(near_[i])];
            float q[3];
            const float d = nearfaces::Closest(f, x.f(), q);
            if (d > best + 1e-5f)
                continue;
            const float v[3] = {x.x - q[0], x.y - q[1], x.z - q[2]}, h = nearfaces::Dot(f.n, v);
            if (d < best - 1e-5f || std::fabs(h) > square)
                best = d, square = std::fabs(h), its = h < 0.0f ? -d : d;
        }
        least = std::fmin(least, its);
    }
    return least;
}
Told Run(const Place& p, const Way& way, int model, float rate, bool say, bool measure = true) {
    static thread_local nearfaces::Near near_;
    static thread_local palmflat::HandOut out;
    Told o;
    o.name = way.name;
    World world = p.world;
    Reader reader;
    glideride::State s;
    const palmflat::Skin& skin = palmflat::kSkins[model];
    const bool right = model % 2 == 1;
    const float dt = 1.0f / rate;
    LARGE_INTEGER every;
    QueryPerformanceFrequency(&every);
    P was, realWas, lastWay, stillAt;
    float turnWas[12] = {}, realTurnWas[12] = {}, freeFor = 0.0f, stillFrom = -1.0f;
    bool have = false;
    float path = 0.0f;
    P mark, dirWas;
    std::vector<int> close;
    for (float t = 0.0f; t < way.seconds; t += dt) {
        world.At(t);
        Now now;
        way.At(t, now);
        float bones[handpose::kBones][12];
        const palmflat::HandIn in = glideworld::HandOf(world, now, skin, right, dt, bones);
        float real[3], middle[3], drawn[3], radius = nearfaces::kLook;
        solid::Place(in.glove, skin.centre, real);
        std::memcpy(middle, real, sizeof(real));
        if (glideride::Drawn(s, in.origin, drawn)) {
            for (int i = 0; i < 3; ++i)
                middle[i] = 0.5f * (real[i] + drawn[i]);
            radius = std::fmin(radius + 0.5f * solid::Apart(real, drawn), 0.75f);
        }
        reader.Round(world, in.origin, middle, radius, near_);
        LARGE_INTEGER a, b;
        QueryPerformanceCounter(&a);
        const bool its = glideride::Step(s, in, near_, out);
        QueryPerformanceCounter(&b);
        const double micros = static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(every.QuadPart);
        if (s.blocked || s.on)
            o.micros += micros, ++o.frames, o.worst = (std::max)(o.worst, micros);
        if (!its)
            std::printf("%s: not taken at %.2f\n", way.name.c_str(), static_cast<double>(t));
        if (!measure)
            continue;
        float glove[12];
        std::memcpy(glove, out.set ? out.glove : in.glove, sizeof(glove));
        if (!out.set)
            glove[7] += in.lift;
        const float(*fingers)[12] = out.set ? out.bones : in.bones;
        const P base{static_cast<float>(in.origin[0] - world.base[0]), static_cast<float>(in.origin[1] - world.base[1]), static_cast<float>(in.origin[2] - world.base[2])};
        P at;
        solid::Place(glove, skin.centre, at.f());
        at = at + base;
        const P rp = glideworld::Of(real) + base;
        // The faces round it.
        close.clear();
        for (size_t i = 0; i < world.now.size(); ++i) {
            const P &lo = world.low[i], &hi = world.high[i];
            const float r = 0.24f;
            if (lo.x > at.x + r || hi.x < at.x - r || lo.y > at.y + r || hi.y < at.y - r || lo.z > at.z + r || hi.z < at.z - r || !world.Lies(i))
                continue;
            close.push_back(static_cast<int>(i));
        }
        float deepest = 1.0f, nearest = 1.0f;
        for (int i = 0; i < skin.count; ++i) {
            float q[3];
            P x;
            palmflat::Skinned(skin.points[i], fingers, q);
            solid::Place(glove, q, x.f());
            const float d = Truth(world, close, x + base);
            deepest = std::fmin(deepest, d), nearest = std::fmin(nearest, std::fabs(d));
        }
        if (-deepest > o.deep)
            o.deep = -deepest, o.deepAt = t;
        // Is the real palm in: (by the straight way from his shoulder, or by its nearest face)
        std::vector<int> round;
        for (size_t i = 0; i < world.now.size(); ++i) {
            const P &lo = world.low[i], &hi = world.high[i];
            const float r = 0.35f;
            if (lo.x > rp.x + r || hi.x < rp.x - r || lo.y > rp.y + r || hi.y < rp.y - r || lo.z > rp.z + r || hi.z < rp.z - r || !world.Lies(i))
                continue;
            round.push_back(static_cast<int>(i));
        }
        const float in_ = Truth(world, round, rp);
        const float off = glideworld::Length(at - rp);
        if (in_ < -0.01f && nearest > o.gap)
            o.gap = nearest, o.gapAt = t;
        if (off > o.off)
            o.off = off, o.offAt = t;
        const auto apart = [](const float* m, const float* n) {
            float tr = 0.0f;
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    tr += m[i * 4 + j] * n[i * 4 + j];
            return std::acos(solid::Within((tr - 1.0f) * 0.5f, -1.0f, 1.0f)) * 57.29578f;
        };
        float step = 0.0f, turn = 0.0f, going = 0.0f;
        if (have) {
            step = glideworld::Length(at - was), going = glideworld::Length(rp - realWas), turn = apart(glove, turnWas) - apart(in.glove, realTurnWas);
            const bool frees = in_ > 0.0f && !s.blocked;
            freeFor = frees ? freeFor + dt : 0.0f;
            if (const float over = step - 2.5f * going - 0.003f * 72.0f * dt; !frees && s.on && over > o.step)
                o.step = over, o.stepAt = t;
            if (turn > o.turn && going < 0.008f * 72.0f * dt)
                o.turn = turn, o.turnAt = t;
            // To and fro: so far back against the way it went just before, while the real hand didn't turn back.
            const P d = at - was, rd = rp - realWas;
            if (glideworld::Dot(d, dirWas) < 0.0f && glideworld::Dot(rd, dirWas) >= 0.0f && s.on)
                path += glideworld::Length(d);
            else
                path = 0.0f, dirWas = glideworld::Length(d) > 0.0002f ? d : dirWas;
            if (path > o.back)
                o.back = path, o.backAt = t;
        }
        bool held = false;
        for (const auto& k : way.still)
            held = held || (t > k.from + 0.4f && t < k.to);
        if (held) {
            if (stillFrom < 0.0f)
                stillFrom = t, stillAt = at - rp;
            o.still = std::fmax(o.still, glideworld::Length(at - rp - stillAt));
        } else {
            stillFrom = -1.0f;
        }
        if (say)
            std::printf("%.3f real %.3f %.3f %.3f in %.1f | drawn %.3f %.3f %.3f off %.1f | deep %.2f gap %.2f mm | step %.1f of %.1f turn %.1f | n %.2f %.2f %.2f lay %.2f turned %.0f low %.1f slid %.1f give %.2f %.2f %.2f %.2f %.2f %s%s %.0fus\n", static_cast<double>(t), static_cast<double>(rp.x), static_cast<double>(rp.y),
                        static_cast<double>(rp.z), static_cast<double>(-in_ * 100.0f), static_cast<double>(at.x), static_cast<double>(at.y), static_cast<double>(at.z), static_cast<double>(off * 100.0f), static_cast<double>(-deepest * 1000.0f),
                        static_cast<double>(nearest * 1000.0f), static_cast<double>(step * 1000.0f), static_cast<double>(going * 1000.0f), static_cast<double>(turn), static_cast<double>(s.n[0]), static_cast<double>(s.n[1]), static_cast<double>(s.n[2]),
                        static_cast<double>(s.lay), static_cast<double>(palmflat::Degrees(s.off)), static_cast<double>(s.low * 1000.0f), static_cast<double>(s.slid * 100.0f), static_cast<double>(s.give[0]), static_cast<double>(s.give[1]), static_cast<double>(s.give[2]), static_cast<double>(s.give[3]), static_cast<double>(s.give[4]), s.why, s.blocked ? ", held" : "", micros);
        was = at, realWas = rp, have = true;
        std::memcpy(turnWas, glove, sizeof(glove)), std::memcpy(realTurnWas, in.glove, sizeof(glove));
    }
    if (o.frames)
        o.micros /= o.frames;
    return o;
}
void Print(const Told& o, const char* before = "") {
    const auto mm = [](float v) { return static_cast<double>(v * 1000.0f); };
    std::printf("%s deep %4.1f@%.2f gap %5.1f@%.2f step+ %5.1f@%.2f turn %4.1f@%.2f back %4.1f@%.2f still %4.1f off %5.1f@%.2f  %3.0f/%4.0fus  %s\n", before, mm(o.deep), static_cast<double>(o.deepAt), mm(o.gap), static_cast<double>(o.gapAt), mm(o.step),
                static_cast<double>(o.stepAt), static_cast<double>(o.turn), static_cast<double>(o.turnAt), mm(o.back), static_cast<double>(o.backAt), mm(o.still), static_cast<double>(o.off * 100.0f), static_cast<double>(o.offAt), o.micros, o.worst,
                o.name.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    if (palmskinfile::Missing("glideridetest"))
        return palmskinfile::Count("glideridetest", 0, 0), 0;
    int model = 0;
    float rate = 72.0f;
    std::vector<std::string> names, args;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a.rfind("model=", 0) == 0)
            model = std::atoi(a.c_str() + 6);
        else if (a.rfind("rate=", 0) == 0)
            rate = static_cast<float>(std::atof(a.c_str() + 5));
        else
            args.push_back(a);
    }
    if (args.size() > 1) {
        const Place p = glideworld::PlaceNamed(args[0]);
        const size_t k = static_cast<size_t>(std::atoi(args[1].c_str()));
        Print(Run(p, p.ways[k], model, rate, true));
        return 0;
    }
    names = args.empty() ? glideworld::Names() : args;
    int bad = 0, all = 0;
    for (const std::string& name : names) {
        const Place p = glideworld::PlaceNamed(name);
        if (!p.there) {
            std::printf("%s: its triangles aren't here\n", name.c_str());
            continue;
        }
        std::vector<Told> told(p.ways.size());
        std::atomic<size_t> next{0};
        std::vector<std::thread> threads;
        for (int k = 0; k < 6; ++k)
            threads.emplace_back([&] {
                for (size_t i; (i = next++) < p.ways.size();)
                    told[i] = Run(p, p.ways[i], model, rate, false);
            });
        for (std::thread& t : threads)
            t.join();
        Told worst;
        int deep = 0, gaps = 0, steps = 0, turns = 0, backs = 0;
        double sum = 0.0;
        for (size_t i = 0; i < told.size(); ++i) {
            const Told& o = told[i];
            if (!args.empty()) {
                char n[16];
                std::snprintf(n, sizeof(n), "%3d", static_cast<int>(i));
                Print(o, n);
            }
            deep += o.deep > 0.0015f, gaps += o.gap > 0.002f, steps += o.step > 0.0005f, turns += o.turn > 7.5f, backs += o.back > 0.003f;
            bad += o.deep > 0.0015f || o.gap > 0.002f || o.step > 0.0005f, ++all;
            const auto take = [](float& a, float& at, float b, float bt) { if (b > a) a = b, at = bt; };
            take(worst.deep, worst.deepAt, o.deep, static_cast<float>(i)), take(worst.gap, worst.gapAt, o.gap, static_cast<float>(i)), take(worst.step, worst.stepAt, o.step, static_cast<float>(i));
            take(worst.turn, worst.turnAt, o.turn, static_cast<float>(i)), take(worst.back, worst.backAt, o.back, static_cast<float>(i)), take(worst.off, worst.offAt, o.off, static_cast<float>(i));
            worst.still = std::fmax(worst.still, o.still), worst.worst = (std::max)(worst.worst, o.worst), sum += o.micros;
        }
        worst.micros = sum / static_cast<double>(told.size());
        char text[128];
        std::snprintf(text, sizeof(text), "%s: %d ways; deep %d, gap %d, step %d, turn %d, back %d", name.c_str(), static_cast<int>(told.size()), deep, gaps, steps, turns, backs);
        worst.name = text;
        Print(worst);
        std::fflush(stdout);
    }
    std::printf("%d ways, %d not clean\n", all, bad);
    return 0;
}
#else
int main() { return 0; }
#endif
