// A magazine let fall on what the game's physics doesn't know: tools/landingtest.cpp taken in whole, its main left out, its made-up game's rays asked of solidprops.h's things too
// (tools/solidpropstest.cpp's: PropsCast). A crate, a turned one, a barrel, a pile of three, a heap of rubble: it lies on top, as on the game's own.
#define main landingtest_main
#include "landingtest.cpp"
#undef main

struct WantedBox {
    float at[3], half[3], axis[3][3];
    int kind;  // 0 a box, 1 a barrel standing, 2 a heap
};
void PropsWorld(const WantedBox* boxes, int n);  // solidpropstest.cpp: these alone are there
bool PropsCast(const float* from, const float* to, float& along, float* point, float* normal);  // nearer than along: true

int MagazinesOnProps(int& checks) {
    const auto scene = [](const char* name, const char* what, const std::vector<Box>& boxes, const std::vector<int>& kinds, bool deep) {
        std::vector<WantedBox> wanted;
        Scene s{name, what, World{}};
        for (size_t i = 0; i < boxes.size(); ++i) {
            const Box& b = boxes[i];
            WantedBox g{};
            landing::Store(b.middle + kAway, g.at), landing::Store(b.half, g.half);
            landing::Store(b.X(), g.axis[0]), landing::Store(b.Y(), g.axis[1]), landing::Store(b.Z(), g.axis[2]);
            g.kind = kinds[i];
            wanted.push_back(g);
            if (deep) {  // (no ray of the game's meets it; how deep the magazine is in it is measured all the same)
                Box d = b;
                d.shapes = 0;
                s.world.boxes.push_back(d);
            }
        }
        PropsWorld(wanted.data(), static_cast<int>(wanted.size()));
        s.world.also = [](V from, V to, landing::Met& out) {
            float a[3], b[3], point[3], normal[3], along = out.hit ? out.along : 1.0f;
            landing::Store(from, a), landing::Store(to, b);
            if (!PropsCast(a, b, along, point, normal))
                return;
            out = landing::Met{};
            out.hit = true, out.along = along, out.point = landing::Load(point), out.normal = landing::Load(normal);
        };
        return s;
    };
    const auto over = [](Scene& s, float top, float z) {
        for (float up : {0.05f, 0.25f, 0.6f})
            for (float aside : {-0.06f, 0.05f})
                s.drops.push_back(At(standing, {aside, top + up, z}, {}, up * 7.0f, 1.3f));
    };
    {
        Scene s = scene("p1", "a magazine let go of over a crate the physics doesn't know: on its top", {MakeBox({0.0f, 0.35f, 0.7f}, {0.4f, 0.35f, 0.3f})}, {0}, true);
        over(s, 0.7f, 0.7f);
        s.there = [](V m) { return m.y > 0.7f && m.y < 0.82f; };
        Play(s);
    }
    {
        Scene s = scene("p2", "the same over one turned 30 degrees and leaning 6", {MakeBox({0.0f, 0.35f, 0.7f}, {0.4f, 0.35f, 0.3f}, 0.5236f, 0.105f)}, {0}, true);
        over(s, 0.72f, 0.7f);
        s.there = [](V m) { return m.y > 0.6f && m.y < 0.85f; };
        Play(s);
    }
    {
        Scene s = scene("p3", "the same over a barrel standing", {MakeBox({0.0f, 0.5f, 0.7f}, {0.31f, 0.5f, 0.31f})}, {1}, true);
        over(s, 1.0f, 0.7f);
        s.there = [](V m) { return m.y > 1.0f && m.y < 1.12f; };
        Play(s);
    }
    {
        Scene s = scene("p4", "the same over a pile of three",
                        {MakeBox({-0.32f, 0.25f, 0.7f}, {0.3f, 0.25f, 0.3f}), MakeBox({0.32f, 0.25f, 0.7f}, {0.3f, 0.25f, 0.3f}), MakeBox({0.0f, 0.75f, 0.7f}, {0.3f, 0.25f, 0.3f}, 0.35f)},
                        {0, 0, 0}, true);
        over(s, 1.0f, 0.7f);
        s.there = [](V m) { return m.y > 1.0f && m.y < 1.12f; };
        Play(s);
    }
    {
        Scene s = scene("p5", "the same over a heap of rubble: on it, not through it to the ground", {MakeBox({0.0f, 0.25f, 0.9f}, {1.2f, 0.25f, 2.4f})}, {2}, false);
        over(s, 0.6f, 0.9f);
        // (How deep it is in a heap can't be told by a box: its middle over the heap straight under it, by the length of a magazine at the most.)
        int runs = 0, bad = 0, rests = 0;
        float lowest = 1e9f, highest = -1e9f;
        for (float fps : {40.0f, 72.0f, 120.0f})
            for (int late : {1, 2, 6})
                for (const Drop& d : s.drops) {
                    const Outcome o = RunOne(s.world, d, {fps, late, 0.0f, 0}, 5.0f);
                    float from[3], to[3], point[3], normal[3], along = 1.0f;
                    landing::Store(o.middle + kAway + V{0.0f, 1.0f, 0.0f}, from), landing::Store(o.middle + kAway - V{0.0f, 2.0f, 0.0f}, to);
                    const float under = PropsCast(from, to, along, point, normal) ? point[1] - kAway.y : 0.0f, over_ = o.middle.y - under;
                    ++runs, rests += o.rest, lowest = std::min(lowest, over_), highest = std::max(highest, over_);
                    bad += o.gone || !(over_ > -0.01f && over_ < 0.2f);
                }
        Check(!bad && rests > runs * 9 / 10, "%s %s: %d runs, %d wrong, %d at rest, its middle %.1f to %.1f cm over the heap straight under it", s.name, s.what, runs, bad, rests, lowest * 100.0f, highest * 100.0f);
    }
    checks = g_checks;
    return g_failures;
}
