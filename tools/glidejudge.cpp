// The judge of the free hand's rules: every place of tools/glideworld.h with every way that fits it, both hands, the three models, drawn by weapon.txt "handglide" 0 (today's), 1 or 2
// (tools/gliderun.h) and measured by the whole skin against the exact faces (tools/glidemeasure.h, the measures stand at its top).
//   glidejudge [-way 0|1|2] [-place <part of a name>] [-only <part of a way's name>] [-full] [-rates] [-csv <file>] [-list] [-quick] [-nocost] [-threads n]
//   glidejudge -self      the judge itself: a perfect plate on a box is clean, and each fault put into it is found with its number
// 0 only when nothing is over a measure and no place was left out; 2 when nothing was judged. -full: all six hands on every way (else two, one of each side, the models in turn). -quick: every fifth way. -rates: every run at 36 and 144 a second too (else one in sixteen).

#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

#include "gliderun.h"

namespace {

using namespace gliderun;
using namespace glidemeasure;

struct Task {
    int place, way, skin;
    bool rates;  // ... at 36 and 144 a second too
    Result result, other[2] = {};  // at 72; at 36 and at 144
    float apart = 0.0f, apartAt = 0.0f;  // the pictures at another rate, how far from these (metres)
};
struct Options {
    int way = 1, threads = 0;
    std::string place, only, csv;
    bool full = false, rates = false, list = false, self = false, quick = false, cost = true;
};
inline constexpr float kRates = 0.005f;
inline constexpr int kOther[2] = {36, 144};

std::vector<Place> g_places;

void Do(Task& t, int way) {
    const Place& p = g_places[static_cast<size_t>(t.place)];
    const Way& w = p.ways[static_cast<size_t>(t.way)];
    auto rule = Make(way);
    const Run run = Go(p, w, *rule, t.skin, 72.0f);
    t.result = run.result;
    if (!t.rates)
        return;
    for (int q = 0; q < 2; ++q) {
        const int rate = kOther[q];
        auto other = Make(way);
        const Run o = Go(p, w, *other, t.skin, static_cast<float>(rate));
        t.other[q] = o.result;
        for (size_t i = 0; i < run.trace.size(); i += 2) {
            const size_t j = rate == 36 ? i / 2 : i * 2;
            if (j >= o.trace.size())
                break;
            // (Against its way within a 36th of a second of then: the same move a picture sooner or later is the same way.)
            const size_t few = rate == 36 ? 1 : 4, from = j > few ? j - few : 0, to = (std::min)(o.trace.size() - 1, j + few);
            float l = Length(run.trace[i] - o.trace[from]);
            for (size_t k = from; k < to; ++k) {
                const P a = o.trace[k], d = o.trace[k + 1] - a;
                const float long2 = Dot(d, d);
                l = std::fmin(l, Length(run.trace[i] - (a + d * (long2 > 1e-12f ? solid::Within(Dot(run.trace[i] - a, d) / long2, 0.0f, 1.0f) : 0.0f))));
            }
            if (l > t.apart)
                t.apart = l, t.apartAt = static_cast<float>(i) / 72.0f;
        }
    }
}

const char* HandName(int skin) {
    static const char* const names[6] = {"Marine left", "Marine right", "Dima left", "Dima right", "bare left", "bare right"};
    return names[skin];
}

int Judge_(const Options& o) {
    std::string left;  // places that aren't here
    for (const std::string& name : Names())
        if (o.place.empty() || name.find(o.place) != std::string::npos) {
            Place p = PlaceNamed(name);
            if (!p.there)
                std::printf("(%s isn't here: %s)\n", name.c_str(), p.from.c_str()), left += (left.empty() ? "" : ", ") + name;
            else
                g_places.push_back(std::move(p));
        }
    std::vector<Task> tasks;
    int count = 0;
    for (size_t i = 0; i < g_places.size(); ++i)
        for (size_t j = 0; j < g_places[i].ways.size(); ++j) {
            if (!o.only.empty() && g_places[i].ways[j].name.find(o.only) == std::string::npos)
                continue;
            if (o.quick && (j + i) % 5)
                continue;
            ++count;
            if (o.list)
                std::printf("%s | %s\n", g_places[i].name.c_str(), g_places[i].ways[j].name.c_str());
            for (int s = 0; s < 6; ++s) {
                const int m = static_cast<int>(j) % 3;
                if (o.full || s == m * 2 || s == ((m + 1) % 3) * 2 + 1)
                    tasks.push_back({static_cast<int>(i), static_cast<int>(j), s, o.rates || (i + j) % 16 == (s == m * 2 ? 0u : 8u) && (s == m * 2 || s == ((m + 1) % 3) * 2 + 1)});  // (a sample, as many left hands as right)
            }
        }
    if (o.list) {
        std::printf("%d ways\n", count);
        return 0;
    }
    if (tasks.empty()) {
        std::printf("NOTHING JUDGED: no way of any place here is called that (-list: all of them)\n");
        return 2;
    }
    const double began = Seconds();
    std::atomic<size_t> next{0};
    std::vector<std::thread> threads;
    const int many = o.threads > 0 ? o.threads : (std::max)(1, static_cast<int>(std::thread::hardware_concurrency()) * 3 / 4);
    for (int k = 0; k < many; ++k)
        threads.emplace_back([&] {
            for (size_t i; (i = next.fetch_add(1)) < tasks.size();)
                Do(tasks[i], o.way);
        });
    for (std::thread& t : threads)
        t.join();
    std::FILE* csv = o.csv.empty() ? nullptr : std::fopen(o.csv.c_str(), "wb");
    if (csv) {
        std::fprintf(csv, "place;way;hand;pictures;held;bad;deepest mm;gap mm;turn;step mm;away mm;unknown;rates mm");
        for (const char* n : kName)
            std::fprintf(csv, ";%s;at;pictures", n);
        std::fprintf(csv, "\n");
        for (const Task& t : tasks) {
            const Result& r = t.result;
            std::fprintf(csv, "%s;%s;%s;%d;%d;%.1f;%.2f;%.2f;%.1f;%.1f;%.1f;%d;%.1f", g_places[static_cast<size_t>(t.place)].name.c_str(), g_places[static_cast<size_t>(t.place)].ways[static_cast<size_t>(t.way)].name.c_str(), HandName(t.skin), r.pictures, r.held,
                         static_cast<double>(r.Bad()), static_cast<double>(r.deepest * 1000), static_cast<double>(r.gap * 1000), static_cast<double>(r.turnMost), static_cast<double>(r.stepMost * 1000), static_cast<double>(r.awayMost * 1000), r.unknown, static_cast<double>(t.apart * 1000));
            for (const Fault& f : r.of)
                std::fprintf(csv, ";%.2f;%.2f;%d", static_cast<double>(f.worst), static_cast<double>(f.at), f.pictures);
            std::fprintf(csv, "\n");
        }
        std::fclose(csv);
    }

    std::printf("\nhandglide %d: %zu runs of %d ways at %zu places, %.0f s with %d threads\n", o.way, tasks.size(), count, g_places.size(), Seconds() - began, many);
    std::printf("%-32s %5s %6s | runs over the measure, and the worst of it\n%-32s %5s %6s", "", "", "", "place", "runs", "clean");
    static const char* const head[kWhats] = {"deep mm", "thru", "gap mm", "fing mm", "step mm", "turn", "fro mm", "late mm", "l.turn", "away mm", "side", "arm", "still", "st.turn", "fold mm", "jerk", "sideway", "restless", "stands", "off him"};
    for (const char* h : head)
        std::printf(" %9s", h);
    std::printf(" %8s\n", "rates mm");
    int clean = 0, late = 0, sampled = 0;
    std::array<int, kWhats> over{};
    std::array<float, kWhats> most{};
    float ratesMost = 0.0f;
    long long unknown = 0, pictures = 0;
    for (size_t i = 0; i < g_places.size(); ++i) {
        int runs = 0, fine = 0;
        std::array<int, kWhats> n{};
        std::array<float, kWhats> m{};
        float apart = 0.0f;
        for (const Task& t : tasks) {
            if (t.place != static_cast<int>(i))
                continue;
            ++runs, fine += t.result.Clean() && t.other[0].Clean() && t.other[1].Clean() && t.apart <= kRates;
            apart = std::fmax(apart, t.apart), sampled += t.rates, late += t.apart > kRates;
            unknown += t.result.unknown, pictures += t.result.pictures;
            for (size_t k = 0; k < kWhats; ++k)
                if (t.result.of[k].pictures)
                    ++n[k], m[k] = std::fmax(m[k], t.result.of[k].worst);
        }
        if (!runs)
            continue;
        clean += fine, ratesMost = std::fmax(ratesMost, apart);
        std::printf("%-32s %5d %6d", g_places[i].name.c_str(), runs, fine);
        for (size_t k = 0; k < kWhats; ++k) {
            over[k] += n[k], most[k] = std::fmax(most[k], m[k]);
            if (n[k])
                std::printf(" %3d %5.*f", n[k], m[k] < 99.0f && k != kThrough ? 1 : 0, static_cast<double>(m[k]));
            else
                std::printf(" %9s", ".");
        }
        std::printf(" %8.1f\n", static_cast<double>(apart * 1000.0f));
    }
    std::printf("%-32s %5zu %6d", "ALL", tasks.size(), clean);
    for (size_t k = 0; k < kWhats; ++k)
        std::printf(" %3d %5.*f", over[k], most[k] < 99.0f && k != kThrough ? 1 : 0, static_cast<double>(most[k]));
    std::printf(" %8.1f (%d of %d over 5)\n", static_cast<double>(ratesMost * 1000.0f), late, sampled);
    for (int q = 0; q < 2 && sampled; ++q) {
        int fine = 0;
        std::array<int, kWhats> n{}, seen{};
        std::array<float, kWhats> m{};
        for (const Task& t : tasks) {
            fine += t.rates && t.other[q].Clean();
            for (size_t k = 0; k < kWhats; ++k)
                if (t.other[q].of[k].pictures)
                    ++n[k], m[k] = std::fmax(m[k], t.other[q].of[k].worst);
        }
        std::printf("%-32s %5d %6d", Say("a sample at ", static_cast<float>(kOther[q]), " a second").c_str(), sampled, fine);
        for (size_t k = 0; k < kWhats; ++k)
            if (n[k])
                std::printf(" %3d %5.*f", n[k], m[k] < 99.0f && k != kThrough ? 1 : 0, static_cast<double>(m[k]));
            else
                std::printf(" %9s", ".");
        std::printf("\n");
    }
    // (What to choose between two rules by: a tenth of a millimetre over the measure isn't seen, these are.)
    std::array<int, kWhats> plain{};
    int plainRuns = 0;
    for (const Task& t : tasks) {
        plainRuns += t.result.Plain();
        for (size_t k = 0; k < kWhats; ++k)
            plain[k] += t.result.Plain(k);
    }
    std::printf("PLAIN TO SEE in %d of %zu runs:", plainRuns, tasks.size());
    for (size_t k = 0; k < kWhats; ++k)
        std::printf(" %s %d%s", kName[k], plain[k], k + 1 < kWhats ? "," : "\n");
    for (int q = 0; q < 2 && sampled; ++q) {
        int runs = 0, only = 0;
        for (const Task& t : tasks)
            runs += t.other[q].Plain(), only += t.other[q].Plain() && !t.result.Plain();
        std::printf("... at %d a second in %d of %d runs, %d of them not at 72\n", kOther[q], runs, sampled, only);
    }
    if (unknown)
        std::printf("left to the rules before it (Step false) in %lld of %lld pictures\n", unknown, pictures);

    struct Judged {
        const Task* task;
        const Result* result;
        int rate;
    };
    std::vector<Judged> order;
    for (const Task& t : tasks) {
        if (!t.result.Clean())
            order.push_back({&t, &t.result, 72});
        for (int q = 0; q < 2; ++q)
            if (!t.other[q].Clean())
                order.push_back({&t, &t.other[q], kOther[q]});
    }
    std::sort(order.begin(), order.end(), [](const Judged& a, const Judged& b) { return a.result->Bad() > b.result->Bad(); });
    std::printf("\nthe worst ten ways (each once):\n");
    std::vector<std::pair<int, int>> said;
    for (const Judged& j : order) {
        const Task* t = j.task;
        if (std::find(said.begin(), said.end(), std::make_pair(t->place, t->way)) != said.end())
            continue;
        said.push_back({t->place, t->way});
        const Place& p = g_places[static_cast<size_t>(t->place)];
        std::printf("%2zu. %s | %s | %s (%d)%s\n", said.size(), p.name.c_str(), p.ways[static_cast<size_t>(t->way)].name.c_str(), HandName(t->skin), t->skin, j.rate == 72 ? "" : Say(" at ", static_cast<float>(j.rate), " a second").c_str());
        for (size_t k = 0; k < kWhats; ++k)
            if (const Fault& f = j.result->of[k]; f.pictures)
                std::printf("      %-11s %7.1f %-3s (at most %.1f there) at %.2f s, %d pictures\n", kName[k], static_cast<double>(f.worst), kUnit[k], static_cast<double>(f.limit), static_cast<double>(f.at), f.pictures);
        if (said.size() >= 10)
            break;
    }
    bool dear = false;
    if (o.cost && o.way >= 0) {
        // Its cost: alone on one thread, each way twice, each picture's lesser time (what else the machine did in one of them isn't the rule's).
        double sum = 0.0, sumFree = 0.0;
        int n = 0, nFree = 0;
        std::vector<float> all;
        std::string where;
        float worst = 0.0f;
        const size_t every = (std::max)(static_cast<size_t>(1), tasks.size() / 40);
        for (size_t i = 0; i < tasks.size(); i += every) {
            const Place& p = g_places[static_cast<size_t>(tasks[i].place)];
            const Way& w = p.ways[static_cast<size_t>(tasks[i].way)];
            auto a = Make(o.way), b = Make(o.way), c = Make(o.way);
            const Run x = Go(p, w, *a, tasks[i].skin, 72.0f, false), y = Go(p, w, *b, tasks[i].skin, 72.0f, false), z = Go(p, w, *c, tasks[i].skin, 72.0f, false);
            for (size_t k = 2; k < x.micros.size(); ++k) {
                const float us = std::fmin(std::fabs(x.micros[k]), std::fmin(std::fabs(y.micros[k]), std::fabs(z.micros[k])));
                if (x.micros[k] < 0.0f) {
                    sumFree += static_cast<double>(us), ++nFree;
                    continue;
                }
                sum += static_cast<double>(us), ++n, all.push_back(us);
                if (us > worst)
                    worst = us, where = p.name + " | " + w.name + Say(" at ", static_cast<float>(k) / 72.0f, " s");
            }
        }
        std::sort(all.begin(), all.end());
        const double mean = n ? sum / n : 0.0;
        std::printf("\ncost (one hand, one thread, the least of three): %.0f us a picture with something near, 99 of 100 under %.0f, the worst %.0f (%s); nothing near %.1f us\n", mean, n ? static_cast<double>(all[all.size() * 99 / 100]) : 0.0, static_cast<double>(worst),
                    where.c_str(), nFree ? sumFree / nFree : 0.0);
        dear = mean > 60.0 || worst > 150.0f;
    }
    const bool good = order.empty() && late == 0 && !dear && left.empty();
    std::printf("%s%s%s\n", good ? "ALL WITHIN THE MEASURES" : order.empty() && late == 0 && !dear ? "What was judged is within the measures" : "NOT within the measures", left.empty() ? "" : "; NOT JUDGED, not here: ", left.c_str());
    return good ? 0 : 1;
}

// ---- The judge judged ----
// A hand that's drawn right by plain knowledge of the box it is on (its top, and past its edge the open): as tracked, but lifted straight up so that its lowest skin is on the top. With a fault.
struct Plate : Rule {
    enum Kind { kRight, kIn, kHover, kLeap, kShake, kLater, kThroughIt, kSwing, kOff, kTurns, kFoldsUp, kPoints, kFlaps, kStandsUp, kFloats, kSticks } kind = kRight;
    float size = 0.0f, top = 0.24f;
    int picture = 0;
    std::deque<std::array<float, 12>> was;
    void Picture(const World& w, palmflat::HandIn in, bool, palmflat::HandOut& out) override {
        std::memcpy(out.glove, in.glove, sizeof(out.glove)), std::memcpy(out.bones, in.bones, sizeof(out.bones));
        out.set = true;
        const float h = top + static_cast<float>(w.base[1] - in.origin[1]);
        ++picture;
        if (kind == kFlaps && picture >= 60)
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < 3; ++i)
                    out.bones[palmflat::TheRig().bone[1][k]][i * 4 + 3] -= in.skin->down[i] * size * 0.5f * (1.0f + std::sin(static_cast<float>(picture) / 72.0f * 6.2831853f * 4.0f));
        if ((kind == kPoints || kind == kStandsUp) && picture >= 150 && picture < 180) {
            // (About its root and the way out of the palm; or the line it bends about.)
            const palmflat::Rig& rig = palmflat::TheRig();
            const P at = Of(rig.joint[4][0]), about = kind == kPoints ? Of(in.skin->down) : Of(rig.bend[4]);
            for (int k = 1; k < 4; ++k) {
                float* b = out.bones[rig.bone[4][k]];
                P c[4];
                for (int j = 0; j < 4; ++j)
                    c[j] = {b[j], b[4 + j], b[8 + j]};
                for (int j = 0; j < 4; ++j) {
                    const P v = j == 3 ? at + About(c[j] - at, about, size) : About(c[j], about, size);
                    for (int i = 0; i < 3; ++i)
                        b[i * 4 + j] = v[i];
                }
            }
        }
        if (kind == kFoldsUp && picture >= 150 && picture < 153)  // (its index off the hand's back, three pictures long)
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < 3; ++i)
                    out.bones[palmflat::TheRig().bone[1][k]][i * 4 + 3] -= in.skin->down[i] * size;
        if (kind == kThroughIt)
            return;  // (as tracked, through everything)
        if (kind == kOff)
            out.glove[3] += picture > 150 && picture < 230 ? size : 0.0f;
        if (kind == kLater) {
            std::array<float, 12> g;
            std::memcpy(g.data(), in.glove, 48);
            was.push_back(g);
            if (was.size() > static_cast<size_t>(size / in.dt))
                std::memcpy(out.glove, was.front().data(), 48), was.pop_front();
        }
        if (kind == kTurns && picture >= 150) {
            const float a = size * kDeg, c = std::cos(a), s = std::sin(a);  // (about up, round the palm's middle)
            float m[3], x[3], g[12];
            solid::Place(out.glove, in.skin->centre, m);
            std::memcpy(g, out.glove, 48);
            for (int j = 0; j < 4; ++j)
                out.glove[j] = c * g[j] + s * g[8 + j], out.glove[8 + j] = -s * g[j] + c * g[8 + j];
            solid::Place(out.glove, in.skin->centre, x);
            for (int i = 0; i < 3; ++i)
                out.glove[i * 4 + 3] += m[i] - x[i];
        }
        float low = 9.0f;
        for (int i = 0; i < in.skin->count; ++i) {
            float q[3], x[3];
            palmflat::Skinned(in.skin->points[i], out.bones, q);
            solid::Place(out.glove, q, x);
            low = std::fmin(low, x[1]);
        }
        const bool on = low < h + 0.0003f;
        if (on)
            out.glove[7] += h + 0.0003f - low;
        // (Over the lid though the real palm is out of it already and near; still on it until that one is so far off.)
        float palm[3];
        solid::Place(in.glove, in.skin->centre, palm);
        if (kind == kFloats && palm[1] > h && palm[1] < h + 0.04f)
            out.glove[7] += size;
        if (kind == kSticks && !on && palm[1] < h + size)
            out.glove[7] += h + 0.0003f - low;
        if (on && kind == kIn)
            out.glove[7] -= size;
        if (on && kind == kHover)
            out.glove[7] += size;
        if (kind == kLeap && picture == 150)
            out.glove[3] += size;
        if (kind == kShake && on)
            out.glove[3] += picture & 1 ? size * 0.5f : -size * 0.5f;
        if (kind == kSwing && on)
            out.glove[3] += size * std::sin(static_cast<float>(picture) / 72.0f * 6.2831853f * 4.0f);
    }
};

int g_failed = 0, g_counted = 0;
void Check(const char* name, bool ok, const std::string& what) {
    ++g_counted, g_failed += !ok;
    std::printf("%s %s: %s\n", ok ? "ok  " : "FAIL", name, what.c_str());
}
std::string Faults(const Result& r) {
    std::string s;
    char text[120];
    for (size_t k = 0; k < kWhats; ++k)
        if (r.of[k].pictures) {
            std::snprintf(text, sizeof(text), "%s %.1f %s in %d pictures; ", kName[k], static_cast<double>(r.of[k].worst), kUnit[k], r.of[k].pictures);
            s += text;
        }
    return s.empty() ? "clean" : s;
}

int Self() {
    Place box = PlaceNamed("box"), board = PlaceNamed("board 2");
    // A way with the palm down on the lid, 5 cm deep to and fro, held, drawn up and away.
    const P f{0, -1, 0}, g{0, 0, 1};
    const auto on = [&](float x, float y, float hold = 0.0f, float speed = 0.35f) { return Key{{x, y, -0.05f}, f, g, speed, hold}; };
    const Way way = Go("the plate's", {on(-0.15f, 0.42f), on(-0.15f, 0.19f, 0.2f), on(0.15f, 0.19f, 1.4f), on(-0.10f, 0.19f, 0.2f), on(-0.10f, 0.50f, 0.6f, 0.8f)}, {0.05f, 0.62f, -0.40f});
    const auto with = [&](Plate::Kind kind, float size, const Place& p, const Way& w, float top = 0.24f, int skin = 0, float rate = 72.0f) {
        Plate r;
        r.kind = kind, r.size = size, r.top = top;
        return Go(p, w, r, skin, rate).result;
    };
    for (int s = 0; s < 6; ++s) {
        const Result r = with(Plate::kRight, 0, box, way, 0.24f, s);
        Check("S1", r.Clean() && r.held > 200 && r.deepest < 0.0001f, std::string("a perfect plate on a box, ") + HandName(s) + ": " + Faults(r) + " (held " + std::to_string(r.held) + " of " + std::to_string(r.pictures) + ")");
    }
    for (const float rate : {36.0f, 144.0f})
        Check("S2", with(Plate::kRight, 0, box, way, 0.24f, 1, rate).Clean(), Say("... at ", rate, " pictures a second: ") + Faults(with(Plate::kRight, 0, box, way, 0.24f, 1, rate)));
    for (const float in : {0.001f, 0.002f, 0.005f}) {
        const Result r = with(Plate::kIn, in + 0.0003f, box, way);
        Check("S3", in < 0.0015f ? r.Clean() && std::fabs(r.deepest - in) < 0.0002f : r.of[kDeep].pictures > 200 && std::fabs(r.of[kDeep].worst - in * 1000.0f) < 0.2f, Say("put ", in * 1000.0f, " mm in: ") + Faults(r));
    }
    {
        const Result r = with(Plate::kHover, 0.0037f, box, way);
        Check("S4", r.of[kGapped].pictures > 200 && std::fabs(r.of[kGapped].worst - 4.0f) < 0.4f && !r.of[kDeep].pictures, "hovering 4 mm: " + Faults(r));
    }
    {
        const Result r = with(Plate::kLeap, 0.03f, box, way);
        Check("S5", r.of[kStep].pictures >= 1 && r.of[kStep].worst > 28.0f && r.of[kFro].pictures > 0, "leaping 3 cm and back: " + Faults(r));
    }
    {
        const Result r = with(Plate::kShake, 0.010f, box, way), q = with(Plate::kShake, 0.006f, box, way);
        Check("S6", r.of[kStep].pictures > 50 && r.of[kStillAt].pictures && r.of[kFro].pictures > 50 && q.of[kStillAt].pictures && q.of[kFro].pictures, "shaking by 1 cm: " + Faults(r) + " by 6 mm: " + Faults(q));
    }
    {
        const Result r = with(Plate::kLater, 0.20f, box, way);
        Check("S7", r.of[kLate].pictures > 3 && r.of[kLate].worst > 20.0f, "late by 0.2 s: " + Faults(r));
    }
    {
        const Result r = with(Plate::kSwing, 0.008f, box, way);
        Check("S8", r.of[kFro].pictures > 100, "swinging 16 mm to and fro four times a second: " + Faults(r));
    }
    {
        const Result r = with(Plate::kOff, 0.14f, box, way);
        Check("S9", r.of[kAway].pictures > 30 && r.of[kStep].pictures >= 1, "14 cm off to the side for a second: " + Faults(r));
    }
    {
        const Result r = with(Plate::kTurns, 12.0f, box, way);
        Check("S10", r.of[kTurn].pictures == 1 && std::fabs(r.of[kTurn].worst - 12.0f) < 1.0f && r.of[kLateTurn].pictures > 5, "turned by 12 degrees in one picture, and kept so: " + Faults(r));
    }
    {
        const Result r = with(Plate::kFoldsUp, 0.04f, box, way), small = with(Plate::kFoldsUp, 0.01f, box, way);
        Check("S14", r.of[kFolds].pictures > 3 && r.of[kFolds].worst > 30.0f && !small.of[kFolds].pictures, "a finger 4 cm up and down again within three pictures: " + Faults(r) + " (by 1 cm: " + Faults(small) + ")");
    }
    {
        const Result r = with(Plate::kPoints, 45.0f, box, way);
        Check("S15", r.of[kSideways].pictures > 20 && r.of[kSideways].worst > 40.0f && r.of[kSideways].worst < 50.0f && r.of[kJerks].pictures == 2, "a little finger 45 degrees out to the side for a while: " + Faults(r));
    }
    {
        const Result r = with(Plate::kFlaps, 0.03f, box, way);
        Check("S16", r.of[kRestless].pictures >= 1 && r.of[kFolds].pictures > 100, "an index up and down by 3 cm four times a second, he holding still: " + Faults(r));
    }
    {
        const Result r = with(Plate::kStandsUp, -60.0f, box, way), small = with(Plate::kStandsUp, -20.0f, box, way);
        Check("S17", r.of[kStands].pictures > 20 && std::fabs(r.of[kStands].worst - 60.0f) < 3.0f && !small.of[kStands].pictures, "a little finger up by 60 degrees at its knuckle for a while: " + Faults(r) + " (by 20: " + Faults(small) + ")");
    }
    {  // (Slid from 8 mm in to 2 cm over it; lifted off slowly.)
        const Way out = Go("slowly out of it", {on(-0.15f, 0.42f), on(-0.15f, 0.232f), on(0.15f, 0.26f, 0.4f, 0.08f), on(0.15f, 0.50f)}, {0.05f, 0.62f, -0.40f}),
                  off = Go("lifted slowly", {on(0.0f, 0.42f), on(0.0f, 0.22f, 0.3f), on(0.0f, 0.312f, 0.4f, 0.05f), on(0.0f, 0.50f)}, {0.05f, 0.62f, -0.40f});
        for (int s = 0; s < 6; ++s) {
            const Result a = with(Plate::kRight, 0, box, out, 0.24f, s), b = with(Plate::kRight, 0, box, off, 0.24f, s);
            Check("S18", a.Clean() && b.Clean(), std::string("a perfect plate slid slowly out of it, and lifted off, ") + HandName(s) + ": " + Faults(a) + ", " + Faults(b));
        }
        for (const float over : {0.01f, 0.02f, 0.03f}) {
            const Result r = with(Plate::kFloats, over, box, out);
            Check("S18", r.of[kOffHim].pictures > 50 && std::fabs(r.of[kOffHim].worst - over * 1000.0f) < 2.0f, Say("... drawn ", over * 1000.0f, " mm over where the real hand is, just out of it: ") + Faults(r));
        }
        const Result r = with(Plate::kSticks, 0.075f, box, off);
        Check("S18", r.of[kOffHim].pictures > 20 && r.of[kOffHim].worst > 25.0f, "still on it as the real one is lifted 3 cm off it, slowly: " + Faults(r));
    }
    {  // What may move is measured to and fro too, by itself: standing still, and gliding to and fro under the hand.
        Place still = box, glides = box;
        still.world.things[0].move = [](float, float* m) { Still(m); };
        glides.world.things[0].move = [](float t, float* m) { Still(m), m[3] = 0.03f * std::sin(t * 6.0f); };
        const Result r = with(Plate::kSwing, 0.008f, still, way), good = with(Plate::kRight, 0, still, way), under = with(Plate::kRight, 0, glides, way);
        Check("S19", r.of[kFro].pictures > 100 && good.Clean() && !under.of[kFro].pictures, "swinging 16 mm on something that could move: " + Faults(r) + " (right on it: " + Faults(good) + "; as it glides to and fro under the hand: " + Faults(under) + ")");
    }
    {  // The other rates are judged as this one is; nothing judged isn't good.
        g_places.assign(1, box);
        Task t{0, 0, 1, true};
        Do(t, 0);
        g_places.clear();
        Check("S20", t.other[0].pictures * 2 > t.result.pictures - 4 && t.other[1].pictures > t.result.pictures * 2 - 4 && t.result.pictures > 100, "judged at 72, 36 and 144 a second: " + std::to_string(t.result.pictures) + ", " + std::to_string(t.other[0].pictures) + ", " + std::to_string(t.other[1].pictures) + " pictures");
        Options none;
        none.place = "nosuchplace";
        Check("S21", Judge_(none) == 2, "a place there isn't: 2, not 0");
    }
    // Through a board: down through it, held under it, up again; fast enough that no picture has it in the board; and a hand stuck in it, as deep out as in.
    for (const float speed : {0.35f, 3.0f}) {
        const auto at = [&](float y, float hold) { return Key{{0, y, 0.30f}, f, g, speed, hold}; };
        const Way down = Go("down through it", {at(0.20f, 0.0f), at(-0.20f, 0.8f), at(0.20f, 0.0f)}, {0.05f, 0.45f, 0.0f});
        const Result r = with(Plate::kThroughIt, 0, board, down);
        Check("S11", r.of[kThrough].pictures >= 2, Say("through a board of 2 cm at ", speed, " m/s: ") + Faults(r));
    }
    {
        const auto at = [&](float y, float hold) { return Key{{0, y, 0.30f}, {0, 0.1f, 1}, {0.1f, 1, 0}, 0.35f, hold}; };
        const Way up = Go("fingers up through it", {at(-0.25f, 0.0f), at(-0.05f, 0.8f), at(-0.25f, 0.0f)}, {0.05f, 0.10f, -0.25f});
        const Result r = with(Plate::kThroughIt, 0, board, up);
        Check("S12", r.of[kDeep].pictures > 50 && !r.of[kThrough].pictures && r.of[kDeep].worst > 15.0f, "its fingers stuck up through the board, the palm under it: " + Faults(r));
    }
    // The real hand under a shell with nothing behind it, the drawn one on it: right; the drawn one with it under the shell: through.
    if (const Place car = PlaceNamed("car"); car.there) {
        const Way* w = nullptr;
        for (const Way& k : car.ways)
            if (!w && k.name.find("pressed") != std::string::npos)
                w = &k;
        const Result r = with(Plate::kThroughIt, 0, car, *w);
        Check("S13", r.of[kThrough].pictures >= 1 && r.of[kDeep].pictures > 100, "as tracked 3 cm through a car's bonnet: " + Faults(r));
    } else {
        std::printf("skip  S13: the car isn't here\n");
    }
    // Today's hand where it went wrong in the game on 2026-12-23: it does here too. The car's bonnet (19:23: off it, 20 cm and more from where it belongs); the crate from over its lid back in
    // through its front (19:15: the glove in the crate, then a leap); low into the front of a crate that stands askew, near its left side (19:41, there with other rules: round to that side).
    // Straight into the middle of a crate's front it was never seen to go wrong with these rules, and doesn't here: said, not asked for.
    const auto todays = [&](const char* place, const char* ways, bool wanted, const auto& wrong) {
        const Place p = PlaceNamed(place);
        if (!p.there) {
            std::printf("skip  S22: %s isn't here\n", place);
            return;
        }
        for (const Way& k : p.ways)
            if (k.name.find(ways) == 0) {
                Today r;
                const Result q = Go(p, k, r, 0, 72.0f).result;
                const std::string what = "today's hand, " + p.name + ", " + k.name + ": " + Faults(q);
                if (wanted)
                    Check("S22", wrong(q), what);
                else
                    std::printf("      (%s)\n", what.c_str());
            }
    };
    todays("car", "the bonnet 5 cm deep, over its edge, down the side, back", true, [](const Result& r) { return r.Plain(kStep) && (r.Plain(kFro) || r.Plain(kDeep)); });
    todays("crate", "onto the lid, over the edge, back in through the front", true, [](const Result& r) { return r.Plain(kDeep) && r.Plain(kStep); });
    todays("crate askew", "low into its front, 12 cm over the ground, 5 cm", true, [](const Result& r) { return r.Plain(kStep) && r.awayMost > 0.05f; });
    todays("crate", "straight into its front", false, [](const Result&) { return true; });
    std::printf("glidejudge -self: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed != 0;
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "-way")
            o.way = std::atoi(next().c_str());
        else if (a == "-place")
            o.place = next();
        else if (a == "-only")
            o.only = next();
        else if (a == "-csv")
            o.csv = next();
        else if (a == "-threads")
            o.threads = std::atoi(next().c_str());
        else if (a == "-full")
            o.full = true;
        else if (a == "-rates")
            o.rates = true;
        else if (a == "-list")
            o.list = true;
        else if (a == "-self")
            o.self = true;
        else if (a == "-quick")
            o.quick = true;
        else if (a == "-nocost")
            o.cost = false;
        else {
            std::printf("glidejudge: what's %s? (see the top of tools\\glidejudge.cpp)\n", a.c_str());
            return 2;
        }
    }
    if (palmskinfile::Missing("glidejudge"))
        return 2;
    palmflat::TheRig();
    return o.self ? Self() : Judge_(o);
}
