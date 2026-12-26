// tools/glideworld.h held to its word: every thing's faces look out of it and are joined all round, each way begins and ends in the open within his arm's reach, as fast as it says, the faces
// round a place are all of them, the rays meet what stands first, what moves says how fast. No game, no headset. "glideworldtest list": each place with its ways.
#include <cstdio>

#include "glideworld.h"

namespace {

using namespace glideworld;

int g_failed = 0, g_counted = 0;
void Check(const char* name, bool ok, const std::string& what) {
    ++g_counted, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what.c_str());
}
Near g_near;

float Volume(const World& w, const Thing& t) {
    double v = 0.0;
    for (int i = t.first; i < t.first + t.count; ++i) {
        const Face& f = w.rest[static_cast<size_t>(i)];
        v += static_cast<double>(Dot(Of(f.p[0]), Cross(Of(f.p[1]), Of(f.p[2])))) / 6.0;
    }
    return static_cast<float>(v);
}
int OpenSides(const World& w, const Thing& t) {  // (of a thing alone, joined)
    if (t.count > nearfaces::kFacesMost)
        return -1;
    g_near.count = t.count;
    for (int i = 0; i < t.count; ++i)
        g_near.face[i] = w.rest[static_cast<size_t>(t.first + i)];
    nearfaces::Join(g_near);
    int n = 0;
    for (int i = 0; i < t.count; ++i)
        for (const nearfaces::Edge e : g_near.face[i].edge)
            n += e == nearfaces::kOpen;
    return n;
}

}  // namespace

int main(int argc, char** argv) {
    const bool list = argc > 1 && std::strcmp(argv[1], "list") == 0;
    int places = 0, ways = 0, gone = 0, triangles = 0;
    std::string open, inside, begins, reach, fast, leaps;
    float seconds = 0.0f;
    for (const std::string& name : Names()) {
        const Place p = PlaceNamed(name);
        if (!p.there) {
            std::printf("skip  %s: its triangles aren't in build\\survey\\cars (%s)\n", name.c_str(), p.from.c_str());
            ++gone;
            continue;
        }
        ++places, ways += static_cast<int>(p.ways.size()), triangles += static_cast<int>(p.world.rest.size());
        for (const Thing& t : p.world.things)
            if (t.closed) {
                if (!(Volume(p.world, t) > 0.0f))
                    inside += name + "/" + t.name + " ";
                if (const int n = OpenSides(p.world, t); n > 0)
                    open += name + "/" + t.name + "(" + std::to_string(n) + ") ";
            }
        if (list)
            std::printf("%s: %d triangles, %d things\n", name.c_str(), static_cast<int>(p.world.rest.size()), static_cast<int>(p.world.things.size()));
        for (const Way& way : p.ways) {
            World w = p.world;
            Now n, was;
            float longest = 0.0f, most = 0.0f, step = 0.0f;
            for (float t = 0.0f; t <= way.seconds; t += 0.004f) {
                was = n;
                way.At(t, n);
                longest = std::fmax(longest, Length(n.palm - n.shoulder));
                if (t > 0.0f)
                    most = std::fmax(most, Length((n.palm - n.body) - (was.palm - was.body)) / 0.004f), step = std::fmax(step, Length(n.palm - was.palm));
            }
            seconds += way.seconds;
            for (const float t : {0.0f, way.seconds}) {
                w.At(t);
                way.At(t, n);
                // (Beside or behind something as he walked past it: then his hand's way ends there.)
                if (First(w, n.shoulder, n.palm) >= 0 && !(way.walks && t > 0.0f))
                    begins += name + "/" + way.name + (t > 0.0f ? " (its end); " : "; ") + (list ? Say("", n.palm.x, " ") + Say("", n.palm.y, " ") + Say("", n.palm.z, ", ") + Say("", n.shoulder.x, " ") + Say("", n.shoulder.y, " ") + Say("", n.shoulder.z, " ") : "");
            }
            if (longest > 0.721f)
                reach += name + "/" + way.name + Say(" ", longest, "; ");
            if (most > way.speed * 1.35f + 0.08f)
                fast += name + "/" + way.name + Say(" ", most, "; ");
            if (step > 0.02f)
                leaps += name + "/" + way.name + "; ";
            if (list)
                std::printf("    %-110s %5.1f s, %.2f m/s, arm %.2f m\n", way.name.c_str(), static_cast<double>(way.seconds), static_cast<double>(most), static_cast<double>(longest));
        }
    }
    char text[256];
    std::snprintf(text, sizeof(text), "%d places (%d not here), %d ways, %.0f seconds, %d triangles", places, gone, ways, static_cast<double>(seconds), triangles);
    Check("P1", places + gone == static_cast<int>(Names().size()) && places >= 40 && ways > 500, text);
    Check("P2", inside.empty(), "every closed thing's faces look out of it " + inside);
    Check("P3", open.empty(), "... and are joined all round " + open);
    Check("P4", begins.empty(), "each way begins and ends in the open, nothing between his shoulder and his hand " + begins);
    Check("P5", reach.empty(), "... and never further from his shoulder than 0.72 m " + reach);
    Check("P6", fast.empty() && leaps.empty(), "... as fast as it says, without a leap " + fast + leaps);

    // What's read round a place: all of it there is, by the plain way, and the same thing left as it is.
    {
        const Place p = PlaceNamed("rubble");
        World w = p.world;
        Reader r;
        int wrong = 0, again = 0, read = 0;
        Dice d(3);
        unsigned was = 0;
        for (int i = 0; i < 200; ++i) {
            const int origin[3] = {w.base[0] + i % 3 - 1, w.base[1], w.base[2] + (i / 7) % 2};
            const P m{d.Even(-0.5f, 0.5f), d.Even(-0.1f, 0.5f), d.Even(-0.2f, 1.0f)};
            const P asked = m - P{static_cast<float>(origin[0] - w.base[0]), 0.0f, static_cast<float>(origin[2] - w.base[2])};
            r.Round(w, origin, asked.f(), 0.25f, g_near);
            read += g_near.serial != was, was = g_near.serial;
            r.Round(w, origin, asked.f(), 0.25f, g_near);
            again += g_near.serial != was;
            int in = 0;
            for (const Face& f : w.now) {
                float at[3];
                in += nearfaces::Closest(f, m.f(), at) <= 0.25f;
            }
            int have = 0;
            for (int k = 0; k < g_near.count; ++k) {
                float at[3];
                have += nearfaces::Closest(g_near.face[k], asked.f(), at) <= 0.25f;
            }
            wrong += have != in || !g_near.whole;
        }
        std::snprintf(text, sizeof(text), "200 places in the rubble: every face within the radius there (%d wrong), read anew %d times, never for the same place (%d)", wrong, read, again);
        Check("R1", wrong == 0 && again == 0 && read > 100, text);
    }
    // The rays, and what moves.
    {
        World w;
        w.Add(Moved(Box({0.2f, 0.2f, 0.2f}), {0, 0, 1.0f}), "a box");
        const int k = w.Add(Moved(Box({0.1f, 0.1f, 0.1f}), {0, 0, 0.4f}), "before it", ground::kMoving);
        w.things[static_cast<size_t>(k)].move = [](float t, float* m) { Still(m), m[3] = 0.5f * t; };
        w.things[static_cast<size_t>(k)].gone = 3.0f;
        ground::SweepHit a, b, c;
        const float from[3] = {0, 0, 0}, to[3] = {0, 0, 2};
        w.At(0.0f), Cast(w, from, to, a);
        const P going = Of(w.now[static_cast<size_t>(w.things[1].first)].v);
        w.At(1.0f), Cast(w, from, to, b);
        const float back[3] = {0.5f, 0, -1}, on[3] = {0.5f, 0, 2};
        ground::SweepHit moved, none;
        Cast(w, back, on, moved);
        w.At(3.5f);
        Cast(w, back, on, none);
        const float in[3] = {0, 0, 1.0f};
        const bool left = Cast(w, in, to, c);
        Check("C1", a.hit && std::fabs(a.point[2] - 0.3f) < 1e-4f && a.normal[2] < -0.99f && a.entity == 2 && b.hit && std::fabs(b.point[2] - 0.8f) < 1e-4f && moved.hit && moved.entity == 2 && !none.hit && !left && std::fabs(going.x - 0.5f) < 0.01f,
              "a ray meets what stands first, from its front alone; what moves has gone on and says how fast; what's gone isn't met");
    }
    std::printf("glideworldtest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed != 0;
}
