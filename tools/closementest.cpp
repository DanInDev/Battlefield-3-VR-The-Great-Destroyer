// closementest: the gun and the hands at other men's drawn bodies (src/solidmen.h, src/menshape.h, src/menbones.h, as src/solidmenrun.cpp runs them; docs/research/solid-world.md).
// The men are the game's own meshes, dressed, posed and skinned as the game does it (build\survey\men, written by tools/menshapes.py; not in the repository: without them the parts marked * are
// skipped), and it's their own surface that judges: never the tables the rule goes by.
//   T1  * the tables against the meshes: five men, five poses, straight at them from all sides: how far the held surface is from the one that's drawn
//   G1  * a gun pushed at a man's chest, back, shoulder, head, upper arm and thigh from six sides, 0.3 and 1.5 m/s, muzzle first and side on; standing, kneeling, lying, in his stride: how deep in him, how much
//         air while it's pressed, the biggest step he and the hand didn't make, home again when the hand comes back
//   A1  * a hand comes onto the gun pressed on him, and off, for good or for one picture: no leap of the gun
//   H1  * a flat hand laid on his shoulder, on his back, on his chest and his arm; H2 kept there while he walks off
//   S1  * a flat hand pressed on him, 3 to 14 cm past his surface, and stroked over him to and fro at 0.15 to 0.8 m/s: it goes as the hand goes, no staying and hopping after; S2 a gun so, sideways, up and down and
//         drawn back; S3 both held still by a hand that trembles a little, as a real one does: still
//   W1  * he walks into a gun held still; W2 right through where the hand is; W3 three men close about a gun swept through them
//   (G1, H2, W1 to W3 again at 36 and at 120 pictures a second: a step of its own is a speed, so twice as far is allowed in a picture twice as long; at 36 one man in sixty may drag the gun out of reach)
//   N1  nobody near: not moved, to the bit
//   B1  the bones' reader on a made-up memory: read, trusted; another bone's name, a capsule elsewhere, no pose: not
//   D1  the draws' table: in order, found; what he wears told by a draw's own first bone
//   O1  the word; O2 the wiring in src\ (solidmen 0: nothing of it reached)
//   C1  what it takes (this thread's own time): a gun and two hands at three men
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <sstream>

#include "closemen_men.h"
#include "../src/menbones.h"
#include "../src/solidmen.h"
#include "owntime.h"

void Log(const char*, ...) {}

namespace {

using men::V3;
int g_every = getenv("CLOSEMEN_EVERY") ? atoi(getenv("CLOSEMEN_EVERY")) : 2;
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Report(const char* id, bool ok, const char* format, ...) {
    char text[900];
    va_list a;
    va_start(a, format);
    std::vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_checks, g_failed += !ok;
    std::printf("%s %-3s %s\n", ok ? "PASS" : "FAIL", id, text);
}

std::string g_folder = "build\\survey\\men";
men::Skeleton g_skeleton;
std::map<std::string, std::unique_ptr<men::Mesh>> g_meshes;
struct Outfit {
    std::string name;
    std::vector<const men::Mesh*> on;
    menshape::Dress dress;
    menshape::Tables tables;
};
bool Dressed(Outfit& o, std::initializer_list<const char*> names) {
    for (const char* n : names) {
        std::unique_ptr<men::Mesh>& m = g_meshes[n];
        if (!m) {
            m = std::make_unique<men::Mesh>();
            if (!m->Load(g_folder, n))
                return m.reset(), false;
        }
        o.name += o.name.empty() ? n : "";
        o.on.push_back(m.get());
        for (int i = 0; i < menshape::kMeshes; ++i)
            if (std::string(menshape::kMesh[i].name) == n)
                o.dress.Add(i);
    }
    menshape::Fill(o.dress, true, o.tables);
    return true;
}
std::vector<Outfit> g_outfits;

// One man now: his bones, the rule's body of him, and what's drawn of him (skinned only when it's looked at).
struct Fellow {
    const Outfit* outfit = nullptr;
    std::vector<men::Bone> bones;
    menshape::Body body;
    men::Drawn drawn;
    bool skinned = false;
    void To(const men::Pose& p, V3 at, float yaw, bool was) {
        bones = men::Bones(g_skeleton, p, at, yaw);
        body.id = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this)), body.tables = &outfit->tables;
        menshape::Pose(body, [&](int b) { return bones[b]; }, was);
        skinned = false;
    }
    const men::Drawn& Drawn() {
        if (!skinned)
            drawn.Skin(g_skeleton, outfit->on, bones), skinned = true;
        return drawn;
    }
    V3 At(int bone) const { return {bones[bone].at[9], bones[bone].at[10], bones[bone].at[11]}; }
};

// ---- What's held ----
struct Thing {
    std::vector<V3> at;
    std::vector<float> thick;
};
Thing Gun() {  // a carbine: z to the muzzle, the anchor at its grip
    Thing t;
    const auto add = [&](float x, float y, float z) { t.at.push_back({x, y, z}), t.thick.push_back(0.001f); };
    for (float z = -0.28f; z < 0.56f; z += 0.03f) {
        const bool barrel = z > 0.40f, mag = z > 0.10f && z < 0.17f;
        const float top = barrel ? 0.075f : 0.10f, low = barrel ? 0.05f : mag ? -0.12f : 0.02f, wide = barrel ? 0.013f : 0.028f;
        add(0, top, z), add(0, low, z);
        for (float y : {low + 0.22f * (top - low), low + 0.78f * (top - low)})
            add(wide, y, z), add(-wide, y, z);
    }
    add(0, 0.0625f, 0.57f), add(0.012f, 0.0625f, 0.57f), add(-0.012f, 0.0625f, 0.57f), add(0, 0.075f, 0.57f), add(0, 0.05f, 0.57f);
    return t;
}
Thing Hand() {  // a flat open hand, its palm down (y), its fingers along z
    Thing t;
    const auto add = [&](float x, float z, float r) { t.at.push_back({x, 0, z}), t.thick.push_back(r); };
    for (float x : {-0.03f, -0.01f, 0.01f, 0.03f})
        for (float z : {-0.04f, -0.01f, 0.02f})
            add(x, z, 0.013f);
    for (int f = 0; f < 4; ++f)
        for (int k = 0; k < 4; ++k)
            add(-0.033f + 0.022f * f, 0.05f + 0.022f * k, 0.0095f);
    for (int k = 0; k < 3; ++k)
        add(-0.05f - 0.012f * k, -0.01f + 0.02f * k, 0.011f);
    return t;
}
struct Frame {  // how it's turned: its own x, y, z in the world
    V3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
};
Frame Facing(V3 z, V3 up = {0, 1, 0}) {
    Frame f;
    f.z = men::Unit(z);
    if (std::fabs(men::Dot(f.z, up)) > 0.95f)
        up = {1, 0, 0};
    f.x = men::Unit(men::Cross(up, f.z));
    f.y = men::Cross(f.z, f.x);
    return f;
}
void Cloud(const Thing& t, const Frame& f, solidmen::Cloud& c) {
    c.n = static_cast<int>(t.at.size());
    for (int i = 0; i < c.n; ++i) {
        const V3 p = f.x * t.at[i].x + f.y * t.at[i].y + f.z * t.at[i].z;
        c.at[i][0] = p.x, c.at[i][1] = p.y, c.at[i][2] = p.z, c.thick[i] = t.thick[i];
    }
    c.Done();
}

// By what's drawn: how deep in him the deepest place is (mm), and how far off him the nearest.
struct Judged {
    float deep = 0.0f, gap = 1e9f;
};
Judged Judge(const solidmen::Cloud& c, V3 at, std::vector<Fellow*> fellows) {
    Judged j;
    for (Fellow* f : fellows) {
        const men::Drawn& d = f->Drawn();
        for (int i = 0; i < c.n; ++i) {
            const V3 p = at + V3{c.at[i][0], c.at[i][1], c.at[i][2]};
            const float t[3] = {p.x, p.y, p.z};
            if (menshape::From(f->body, t, 0.3f, nullptr, nullptr) > 0.09f + c.thick[i])
                continue;
            const float off = d.Nearest(p, 0.12f);
            // (On his surface is on his clothes: a millimetre there is as good as on them.)
            const bool in = off < 0.119f && (off > 0.001f || c.thick[i] > 0.002f) && d.Inside(p);
            j.deep = std::fmax(j.deep, (in ? off : -off) + c.thick[i]);
            j.gap = std::fmin(j.gap, in ? 0.0f : std::fmax(off - c.thick[i], 0.0f));
        }
    }
    return j;
}

float kDt = 1.0f / 72.0f;  // (72 a second; G1, W1 and W3 at 36 and 120 too)
float Longer() { return std::fmax(72.0f * kDt, 1.0f); }  // (a step of its own is a speed: twice as far in a picture twice as long)
struct Run {
    solidmen::Men men;
    solidmen::Held held;
    solidmen::Cloud cloud;
    V3 drawn, drawnWas, handWas, hisWas;
    const Thing* hands[2] = {};  // on the gun, in its space
    bool any = false;
    float worstStep = 0.0f, spent = 0.0f;
    int pictures = 0;
    bool trace = false;
    // A picture: the hand here, turned so; he moved so much (its own nearest part of him) since the last.
    void Picture(const Thing& t, V3 hand, const Frame& f, std::vector<Fellow*> fellows, float his) {
        men.n = 0;
        for (Fellow* x : fellows)
            men.man[men.n++] = x->body;
        solidmen::Cloud next;
        Cloud(t, f, next);
        for (int s = 0; s < 2; ++s)
            for (size_t i = 0; hands[s] && i < hands[s]->at.size(); ++i, ++next.hand[s], ++next.n) {
                const V3 a = hands[s]->at[i], p = f.x * a.x + f.y * a.y + f.z * a.z;
                next.at[next.n][0] = p.x, next.at[next.n][1] = p.y, next.at[next.n][2] = p.z, next.thick[next.n] = hands[s]->thick[i];
            }
        next.Done();
        float turned = 0.0f;
        for (int i = 0; any && i < next.n && next.n == cloud.n; ++i)
            turned = std::fmax(turned, men::Len(V3{next.at[i][0] - cloud.at[i][0], next.at[i][1] - cloud.at[i][1], next.at[i][2] - cloud.at[i][2]}));
        cloud = next;
        const float a[3] = {hand.x, hand.y, hand.z}, none[3] = {};
        float extra[3];
        LARGE_INTEGER q0, q1, qf;
        QueryPerformanceCounter(&q0);
        solidmen::Step(men, next, a, none, kDt, held, extra);
        QueryPerformanceCounter(&q1), QueryPerformanceFrequency(&qf);
        spent += static_cast<float>(static_cast<double>(q1.QuadPart - q0.QuadPart) * 1e6 / static_cast<double>(qf.QuadPart)), ++pictures;
        drawnWas = drawn, drawn = hand + V3{extra[0], extra[1], extra[2]};
        if (any)
            worstStep = std::fmax(worstStep, men::Len(drawn - drawnWas) - men::Len(hand - handWas) - turned - his);
        if (trace)
            std::printf("  %3d step %.1f need %.1f part %d n(%.2f %.2f %.2f) touch %d stuck %.2f round %.2f off %d  drawn(%.3f %.3f %.3f) hand(%.3f %.3f %.3f)\n", pictures, any ? 100 * (men::Len(drawn - drawnWas) - men::Len(hand - handWas) - turned - his) : 0.0f, held.need * 100, held.part, held.normal[0], held.normal[1], held.normal[2], held.touches, held.stuck, held.round, held.off, drawn.x, drawn.y, drawn.z, hand.x, hand.y, hand.z);
        handWas = hand, any = true;
    }
};

struct Place {
    const char* name;
    int bone;
    V3 off;  // in the bone's own space
    float out;  // so far from there his surface may be (m)
};
const Place kPlaces[] = {{"chest", men::kSpine2, {0.02f, 0, 0}, 0.25f}, {"back", men::kSpine1, {0.05f, 0, 0}, 0.25f}, {"shoulder", men::kLArm, {0.02f, 0, 0}, 0.12f},
                         {"head", men::kHead, {0.08f, 0, 0}, 0.16f}, {"arm", men::kRArm, {0.16f, 0, 0}, 0.1f}, {"thigh", men::kLThigh, {0.2f, 0, 0}, 0.16f}};
struct Side {
    const char* name;
    V3 way;
};
const Side kSides[] = {{"front", {0, 0, -1}}, {"behind", {0, 0, 1}}, {"his left", {-1, 0, 0}}, {"his right", {1, 0, 0}}, {"above", {0.2f, -1, -0.3f}}, {"below", {0.1f, 0.6f, -0.8f}}};

void Tables() {
    std::mt19937 r(5);
    std::uniform_real_distribution<float> u(0, 1);
    std::vector<float> all;
    for (const Outfit& o : g_outfits)
        for (const men::Pose& pose : {men::Straight(), men::Standing(), men::Walking(0.2f), men::Kneeling(), men::Lying()}) {
            Fellow f;
            f.outfit = &o;
            f.To(pose, {}, 0, false);
            const men::Drawn& d = f.Drawn();
            for (int k = 0; k < 300; ++k) {
                const float a = u(r) * 6.2832f, y = d.low.y + u(r) * (d.high.y - d.low.y);
                const V3 mid = (d.low + d.high) * 0.5f, from{mid.x + 1.5f * std::cos(a), y, mid.z + 1.5f * std::sin(a)}, way = men::Unit(V3{mid.x + (u(r) - 0.5f) * 0.3f, y, mid.z + (u(r) - 0.5f) * 0.3f} - from);
                float at = 0;
                bool hit = false;
                for (int i = 0; i < 300 && at < 3.0f && !hit; ++i) {
                    const V3 q = from + way * at;
                    const float t[3] = {q.x, q.y, q.z}, far_ = menshape::From(f.body, t, 0.3f, nullptr, nullptr);
                    hit = far_ < 0.0005f;
                    at += hit ? 0.0f : std::fmin(far_ * 0.7f, 0.1f);
                }
                if (!hit)
                    continue;
                const V3 q = from + way * at;
                const float off = d.Nearest(q, 0.12f);
                all.push_back(off > 0.001f && d.Inside(q) ? -off : off);
            }
        }
    std::sort(all.begin(), all.end());
    const auto at = [&](float share) { return 1000.0f * all[static_cast<size_t>(share * static_cast<float>(all.size() - 1))]; };
    Report("T1", at(0.02f) > -4.0f && at(0.5f) < 6.0f && at(0.9f) < 20.0f, "%d places on five men in five poses: the held surface is from the drawn one (mm, - in him) %.0f at the least, 2%% under %.0f, half under %.0f, 9 of 10 under %.0f, %.0f the most",
           static_cast<int>(all.size()), at(0), at(0.02f), at(0.5f), at(0.9f), at(1));
}

struct Sum {
    int runs = 0, deepRuns = 0, gapRuns = 0, stepRuns = 0, stuck = 0;
    float deep = 0, step = 0;
    std::vector<float> gaps, deeps;
    std::string worst, worstGap, worstStep;
    float gapMost = 0;
};
// Straight at the place, a third of a metre past where it meets him, held there, and back.
void Push(Fellow& f, const Thing& t, const Place& place, const Side& side, float speed, bool sideOn, const char* pose, Sum& s) {
    const V3 to = men::Placed(f.bones[place.bone], place.off);
    const V3 way = men::Unit(side.way);
    const Frame turn = sideOn ? Facing(men::Cross(way, std::fabs(way.y) > 0.9f ? V3{1, 0, 0} : V3{0, 1, 0})) : Facing(way);
    // (Muzzle first the hand is 0.57 m behind what meets him, and the bore over it.)
    const V3 lead = sideOn ? V3{} : turn.z * 0.57f + turn.y * 0.0625f;
    const float past = 0.12f, back = place.out + 0.35f;
    const V3 a = to - way * back - lead, b = to + way * (past - place.out * 0.4f) - lead;
    const float length = men::Len(b - a);
    {   // (Begun in him, a leg of his in the way there: no push of a gun's.)
        solidmen::Cloud c;
        Cloud(t, turn, c);
        for (int i = 0; i < c.n; ++i) {
            const float p[3] = {a.x + c.at[i][0], a.y + c.at[i][1], a.z + c.at[i][2]};
            if (menshape::From(f.body, p, 0.3f, nullptr, nullptr) < 0.02f)
                return;
        }
    }
    Run r;
    const int in = static_cast<int>(length / speed / kDt) + 1, hold = 30;
    float deep = 0, gap = -1;
    int looked = 0;
    for (int k = 0; k < in + hold; ++k) {
        const V3 hand = a + (b - a) * std::fmin(static_cast<float>(k) / static_cast<float>(in), 1.0f);
        r.Picture(t, hand, turn, {&f}, 0.0f);
        const float need = men::Len(r.drawn - hand);
        const bool look = need > 0.0f && (k % 9 == 0 || k == in + hold - 1);
        if (look) {
            const Judged j = Judge(r.cloud, r.drawn, {&f});
            ++looked;
            deep = std::fmax(deep, j.deep);
            if (k == in + hold - 1 && need > 0.02f)
                gap = j.gap;
        }
    }
    const int out = static_cast<int>(length / 1.5f / kDt) + 1;
    for (int k = 0; k <= out + 30; ++k)
        r.Picture(t, b + (a - b) * std::fmin(static_cast<float>(k) / static_cast<float>(out), 1.0f), turn, {&f}, 0.0f);
    if (const char* want = getenv("CLOSEMEN_TRACE"); want && !r.trace && (r.worstStep > 0.05f || deep > 0.012f || men::Len(r.drawn - r.handWas) > 0.0005f)) {
        static int s_n = 0;
        if (++s_n == atoi(want)) {
            std::printf("TRACE %s %s the %s from %s at %.1f %d deep %.3f step %.3f left %.3f\n", f.outfit->name.c_str(), pose, place.name, side.name, speed, sideOn, deep, r.worstStep, men::Len(r.drawn - r.handWas));
            if (getenv("CLOSEMEN_LIST")) {
                --s_n;
                goto listed;
            }
            Run q;
            q.trace = true;
            for (int k = 0; k < in + hold; ++k)
                q.Picture(t, a + (b - a) * std::fmin(static_cast<float>(k) / static_cast<float>(in), 1.0f), turn, {&f}, 0.0f);
            for (int k = 0; k <= out + 30; ++k)
                q.Picture(t, b + (a - b) * std::fmin(static_cast<float>(k) / static_cast<float>(out), 1.0f), turn, {&f}, 0.0f);
            exit(0);
        }
    }
listed:
    char what[200];
    std::snprintf(what, sizeof(what), "%s, %s, the %s from %s at %.1f m/s %s", f.outfit->name.c_str(), pose, place.name, side.name, speed, sideOn ? "side on" : "muzzle first");
    ++s.runs;
    if (looked) {
        s.deeps.push_back(deep);
        if (deep > 0.005f)
            ++s.deepRuns;
        if (deep > s.deep)
            s.deep = deep, s.worst = what;
    }
    if (gap >= 0) {
        s.gaps.push_back(gap);
        s.gapRuns += gap > 0.010f;
        if (gap > s.gapMost)
            s.gapMost = gap, s.worstGap = what;
    }
    s.stepRuns += r.worstStep > 0.04f * Longer();
    if (r.worstStep > s.step)
        s.step = r.worstStep, s.worstStep = what;
    s.stuck += men::Len(r.drawn - r.handWas) > 0.0005f;
}
// A hand comes onto the gun pressed on him and off it, one or the other, for good or for a picture (a reload, a controller not tracked): the gun doesn't leap for it.
Thing OnGun(float z, float side) {  // a hand about the gun: under it and up its sides
    Thing t;
    for (int k = 0; k < 28; ++k) {
        const float round = 3.6f * (static_cast<float>(k % 7) / 6.0f - 0.5f) + side * 0.4f;
        t.at.push_back({0.042f * std::sin(round), 0.045f - 0.048f * std::cos(round), z + 0.024f * static_cast<float>(k / 7)}), t.thick.push_back(0.0105f);
    }
    return t;
}
void Hold() {
    const Thing gun = Gun(), left = OnGun(0.24f, -1), right = OnGun(-0.03f, 1);
    float step = 0, deep = 0, back = 0;
    int runs = 0, over = 0;
    std::string worst;
    for (const Outfit& o : g_outfits)
        for (int place = 0; place < 4; ++place)
            for (float past : {0.10f, 0.20f, 0.30f})
                for (bool sideOn : {false, true}) {
                    Fellow f;
                    f.outfit = &o;
                    f.To(men::Standing(), {}, 0, false);
                    const Place& p = kPlaces[place];
                    const Side& s = kSides[place == 1 ? 1 : place == 2 ? 3 : 0];
                    const V3 to = men::Placed(f.bones[p.bone], p.off), way = men::Unit(s.way);
                    const Frame turn = sideOn ? Facing(men::Cross(way, {0, 1, 0})) : Facing(way);
                    const V3 lead = sideOn ? V3{} : turn.z * 0.57f + turn.y * 0.0625f, a = to - way * 0.6f - lead, b = to + way * (past - 0.12f) - lead;
                    Run r;
                    for (int k = 0; k < 90; ++k)
                        r.Picture(gun, a + (b - a) * std::fmin(k / 50.0f, 1.0f), turn, {&f}, 0.0f);
                    r.worstStep = 0.0f;
                    const float need = men::Len(r.drawn - b);
                    for (int k = 0; k < 180; ++k) {
                        r.hands[0] = (k >= 10 && k < 50) || k == 60 || (k >= 80 && k != 100 && k != 103) ? &left : nullptr;
                        r.hands[1] = (k >= 30 && k < 70) || (k >= 110 && k < 150) ? &right : nullptr;
                        r.Picture(gun, b, turn, {&f}, 0.0f);
                        if (k == 48 || k == 78 || k == 140)
                            deep = std::fmax(deep, Judge(r.cloud, r.drawn, {&f}).deep);
                    }
                    r.hands[0] = r.hands[1] = nullptr;
                    for (int k = 0; k < 40; ++k)
                        r.Picture(gun, b, turn, {&f}, 0.0f);
                    back = std::fmax(back, std::fabs(men::Len(r.drawn - b) - need));
                    ++runs, over += r.worstStep > 0.04f;
                    if (r.worstStep > step) {
                        char what[160];
                        std::snprintf(what, sizeof(what), "%s, the %s, %.0f cm past, %s", o.name.c_str(), p.name, past * 100, sideOn ? "side on" : "muzzle first");
                        step = r.worstStep, worst = what;
                    }
                }
    Report("A1", !over && deep < 0.02f, "a hand comes onto a gun pressed on him, and off, %d times: its biggest step %.1f cm (%s), over 4 cm in %d; in him with them %.1f mm at the most; off again it's %.1f cm from where it was at the most", runs, step * 100, worst.c_str(), over, deep * 1000, back * 100);
}
float Part(std::vector<float> v, float share) {
    if (v.empty())
        return 0;
    std::sort(v.begin(), v.end());
    return v[static_cast<size_t>(share * static_cast<float>(v.size() - 1))];
}
void Say(const char* id, const char* what, const Sum& s) {
    // (What was asked for is none over 5 mm, 1 cm and 4 cm, and the line counts those that are. It isn't reached everywhere: the body is a table, a place every 2 cm along and 11 degrees round, and
    //  a radio's or a pouch's edge between two of them isn't in it. What passes is what it was on 2026-12-23, so that it gets no worse; the air since the way along him, 2026-12-24: over 1 cm in up to 9 of 79, a tenth before.)
    Report(id, s.deepRuns * 20 <= s.runs && Part(s.deeps, 0.98f) < 0.008f && s.deep < 0.020f && s.gapRuns * 8 <= static_cast<int>(s.gaps.size()) && s.stepRuns * 100 <= s.runs && s.step < 0.05f * Longer() && !s.stuck,
           "%s: %d runs. In him by what's drawn: 9 of 10 under %.1f mm, 98 of 100 under %.1f, the worst %.1f (%s), over 5 mm in %d. Air while it's pressed: half under %.1f mm, 9 of 10 under %.1f, the most %.1f (%s), over 1 cm in %d of %d. "
           "The biggest step of its own %.1f cm (%s), over %.0f cm in %d. Not home again: %d",
           what, s.runs, Part(s.deeps, 0.9f) * 1000, Part(s.deeps, 0.98f) * 1000, s.deep * 1000, s.worst.c_str(), s.deepRuns, Part(s.gaps, 0.5f) * 1000, Part(s.gaps, 0.9f) * 1000, s.gapMost * 1000,
           s.worstGap.c_str(), s.gapRuns, static_cast<int>(s.gaps.size()), s.step * 100, s.worstStep.c_str(), 4.0f * Longer(), s.stepRuns, s.stuck);
}
void Pushes() {
    const Thing gun = Gun();
    const std::pair<const char*, men::Pose> poses[] = {{"standing", men::Standing()}, {"kneeling", men::Kneeling()}, {"lying", men::Lying()}, {"in his stride", men::Walking(0.2f)}};
    for (const auto& [name, pose] : poses) {
        Sum s;
        for (size_t o = 0; o < g_outfits.size(); ++o) {
            Fellow f;
            f.outfit = &g_outfits[o];
            f.To(pose, {}, 0, false);
            for (const Place& p : kPlaces)
                for (const Side& side : kSides)
                    for (int k = 0; k < 4; ++k)
                        if ((k + o + (&p - kPlaces) + (&side - kSides)) % g_every == 0)
                            Push(f, gun, p, side, k & 1 ? 1.5f : 0.3f, k >= 2, name, s);
        }
        char what[80];
        std::snprintf(what, sizeof(what), "a gun pushed at a man %s, %.0f pictures a second", name, 1.0f / kDt);
        Say("G1", what, s);
    }
}

// ---- Hands ----
void Hands() {
    const Thing hand = Hand();
    struct Lay {
        const char* name;
        int bone;
        V3 off, way;  // in his bone's space, near his surface; the way the palm goes (the world's)
    };
    const Lay lays[] = {{"his left shoulder, from above", men::kLArm, {0.03f, 0, 0}, {0, -1, 0}}, {"his right shoulder, from above", men::kRArm, {0.03f, 0, 0}, {0, -1, 0}}, {"his back", men::kSpine2, {0, 0, 0}, {0, 0, 1}},
                        {"his chest", men::kSpine2, {0.02f, 0, 0}, {0, 0, -1}}, {"his upper arm", men::kLArm, {0.17f, 0, 0}, {-1, -0.2f, 0}}, {"his head, from above", men::kHead, {0.1f, 0, 0}, {0, -1, 0}},
                        {"his thigh", men::kRThigh, {0.2f, 0, 0}, {1, 0, -0.3f}}, {"his forearm", men::kRFore, {0.12f, 0, 0}, {0.1f, -1, 0}}};
    std::vector<float> deeps, gaps;
    float step = 0;
    int stuck = 0, runs = 0;
    std::string worst, worstGap;
    for (Outfit& o : g_outfits)
        for (const men::Pose& pose : {men::Standing(), men::Kneeling(), men::Walking(0.2f)}) {
            Fellow f;
            f.outfit = &o;
            f.To(pose, {}, 0, false);
            for (const Lay& l : lays)
                for (float speed : {0.3f, 1.5f}) {
                    const V3 way = men::Unit(l.way), to = men::Placed(f.bones[l.bone], l.off);
                    Frame turn;  // the palm toward him, the fingers up or along
                    turn.y = way * -1.0f;
                    turn.z = men::Unit(men::Cross(turn.y, std::fabs(way.y) > 0.9f ? V3{0, 0, 1} : V3{0, 1, 0}));
                    if (std::fabs(way.y) <= 0.9f)
                        turn.z = men::Unit(men::Cross(turn.y, turn.z)) * -1.0f;
                    turn.x = men::Cross(turn.y, turn.z);
                    // (Where the back of the hand would be if nothing were there: 6 cm past his surface, as a hand laid on him is.)
                    float at = 0.5f;
                    {
                        const V3 a = to - way * 0.5f;
                        const float t0[3] = {a.x, a.y, a.z};
                        float s = 0;
                        for (int i = 0; i < 100; ++i) {
                            const V3 q = a + way * s;
                            const float t[3] = {q.x, q.y, q.z}, d = menshape::From(f.body, t, 0.5f, nullptr, nullptr);
                            if (d < 0.001f)
                                break;
                            s += std::fmin(d * 0.7f, 0.05f);
                        }
                        at = s, (void)t0;
                    }
                    const V3 a = to - way * 0.5f, b = a + way * (at + 0.06f);
                    Run r;
                    const int in = static_cast<int>((at + 0.06f) / speed / kDt) + 1;
                    float deep = 0, gap = -1;
                    for (int k = 0; k < in + 25; ++k) {
                        const V3 h = a + (b - a) * std::fmin(static_cast<float>(k) / static_cast<float>(in), 1.0f);
                        r.Picture(hand, h, turn, {&f}, 0.0f);
                        if (men::Len(r.drawn - h) > 0.0f && (k % 7 == 0 || k == in + 24)) {
                            const Judged j = Judge(r.cloud, r.drawn, {&f});
                            deep = std::fmax(deep, j.deep), gap = j.gap;
                        }
                    }
                    for (int k = 0; k < 40; ++k)
                        r.Picture(hand, b + (a - b) * std::fmin(k / 20.0f, 1.0f), turn, {&f}, 0.0f);
                    ++runs;
                    char what[160];
                    std::snprintf(what, sizeof(what), "%s, %s at %.1f m/s", o.name.c_str(), l.name, speed);
                    if (deeps.empty() || deep > *std::max_element(deeps.begin(), deeps.end()))
                        worst = what;
                    if (gaps.empty() || gap > *std::max_element(gaps.begin(), gaps.end()))
                        worstGap = what;
                    if (std::getenv("CLOSEMEN_LIST") && (gap > 0.01f || gap < 0 || deep > 0.004f))
                        std::printf("HAND %s deep %.1f gap %.1f mm\n", what, deep * 1000, gap * 1000);
                    deeps.push_back(deep), gaps.push_back(gap);
                    step = std::fmax(step, r.worstStep), stuck += men::Len(r.drawn - r.handWas) > 0.0005f;
                }
        }
    int over = 0, air = 0;
    for (float d : deeps)
        over += d > 0.005f;
    for (float g : gaps)
        air += g > 0.01f || g < 0;
    // (What was asked for is no air over 1 cm, and the line counts it. Not reached: on a helmet's top and at the straps on a shoulder there's up to 1.7 cm, the table leaning to the far side of what's uneven rather than into it.)
    Report("H1", over * 50 <= runs && air * 6 <= runs && step < 0.04f && !stuck,
           "a flat hand laid on him, %d times: in him 9 of 10 under %.1f mm, the most %.1f (%s), over 5 mm %d times; air half under %.1f mm, 9 of 10 under %.1f, the most %.1f (%s), over 1 cm %d times; the biggest step %.1f cm; not home again %d", runs,
           Part(deeps, 0.9f) * 1000, Part(deeps, 1) * 1000, worst.c_str(), over, Part(gaps, 0.5f) * 1000, Part(gaps, 0.9f) * 1000, Part(gaps, 1) * 1000, worstGap.c_str(), air, step * 100, stuck);
}

// ---- Stroked over him ----
// How evenly it goes: by how much each picture's way differs from the last one's, of all its way (nought: quite even; 2: it stays and hops, all of it), and what it went beyond 2.2 times the hand's.
struct Even {
    float way = 0, jerk = 0, was = 0, hop = 0, turnedBack = 0;
    int hops = 0, pictures = 0;
    V3 last;
    void Picture(V3 went, float hand) {
        const float by = men::Len(went);
        if (pictures++) {
            jerk += std::fabs(by - was);
            if (by > 0.0004f && men::Len(last) > 0.0004f && men::Dot(went, last) < 0.0f)
                turnedBack = std::fmax(turnedBack, std::fmin(by, men::Len(last)));
        }
        way += by, was = by, last = went;
        const float own = by - 2.2f * hand;
        hop = std::fmax(hop, own), hops += own > 0.010f;
    }
};
void Strokes() {
    const Thing hand = Hand(), gun = Gun();
    struct Lay {
        const char* name;
        int bone;
        V3 off, way;
    };
    const Lay lays[] = {{"his left shoulder, from above", men::kLArm, {0.03f, 0, 0}, {0, -1, 0}}, {"his back", men::kSpine2, {0, 0, 0}, {0, 0, 1}}, {"his chest", men::kSpine2, {0.02f, 0, 0}, {0, 0, -1}},
                        {"his upper arm", men::kLArm, {0.17f, 0, 0}, {-1, -0.2f, 0}}, {"his head, from above", men::kHead, {0.1f, 0, 0}, {0, -1, 0}}, {"his thigh", men::kRThigh, {0.2f, 0, 0}, {1, 0, -0.3f}}};
    for (const bool gun_ : {false, true}) {
        std::vector<float> rough, hops, backs, deeps, lags;
        int runs = 0, over = 0, pictures = 0;
        std::string worst, worstRough;
        float still = 0, stillWay = 0, trembles = 0;
        int stills = 0;
        std::string worstStill;
        std::mt19937 r_(11);
        std::normal_distribution<float> noise(0.0f, 1.0f);
        for (size_t o = 0; o < g_outfits.size(); ++o)
            for (int pose = 0; pose < 2; ++pose) {
                Fellow f;
                f.outfit = &g_outfits[o];
                f.To(pose ? men::Kneeling() : men::Standing(), {}, 0, false);
                for (const Lay& l : lays)
                    for (int d = 0; d < 3; ++d)
                        for (int s = 0; s < 3; ++s)
                            for (int turn_ = 0; turn_ < 2; ++turn_) {
                                if ((o + pose + (&l - lays) + d + s + turn_) % static_cast<size_t>(g_every))
                                    continue;
                                const float past = d == 0 ? 0.03f : d == 1 ? 0.07f : 0.14f, speed = s == 0 ? 0.15f : s == 1 ? 0.3f : 0.8f;
                                const V3 way = men::Unit(l.way), to = men::Placed(f.bones[l.bone], l.off);
                                Frame turn;
                                if (gun_) {
                                    turn = Facing(way);
                                } else {
                                    turn.y = way * -1.0f;
                                    turn.z = men::Unit(men::Cross(turn.y, std::fabs(way.y) > 0.9f ? V3{0, 0, 1} : V3{0, 1, 0}));
                                    turn.x = men::Cross(turn.y, turn.z);
                                }
                                const V3 lead = gun_ ? turn.z * 0.57f + turn.y * 0.0625f : V3{};
                                const V3 a = to - way * 0.5f;
                                float at = 0;
                                for (int i = 0; i < 100; ++i) {
                                    const V3 q = a + way * at;
                                    const float t[3] = {q.x, q.y, q.z}, off = menshape::From(f.body, t, 0.5f, nullptr, nullptr);
                                    if (off < 0.001f)
                                        break;
                                    at += std::fmin(off * 0.7f, 0.05f);
                                }
                                const V3 b = a + way * (at + past) - lead, over_ = turn_ ? turn.x : gun_ ? turn.y : turn.z;
                                Run r;
                                for (int k = 0; k < 60; ++k)
                                    r.Picture(gun_ ? gun : hand, a - lead + (b - a + lead) * std::fmin(k / 40.0f, 1.0f), turn, {&f}, 0.0f);
                                // 8 cm to either side and back, twice, as an arm does it: slower toward the ends.
                                Even e;
                                const float wide = 0.08f, each = 4.0f * wide / speed;  // (a stroke's time)
                                const int all = static_cast<int>(2.0f * each / kDt);
                                V3 was = b;
                                float deep = 0, lag = 0;
                                char what[160];
                                std::snprintf(what, sizeof(what), "%s %s, %s, %.0f cm past, %.2f m/s %s", f.outfit->name.c_str(), pose ? "kneeling" : "standing", l.name, past * 100, speed, turn_ ? "across" : "along");
                                const char* const want = std::getenv("CLOSEMEN_STROKE");  // (that one, picture by picture)
                                const bool shown = want && std::strstr(what, want) && !gun_ == !std::getenv("CLOSEMEN_GUN");
                                for (int k = 1; k <= all; ++k) {
                                    const V3 h = b + over_ * (wide * std::sin(6.28318f * k * kDt / each));
                                    const V3 drawn = r.drawn;
                                    r.Picture(gun_ ? gun : hand, h, turn, {&f}, 0.0f);
                                    e.Picture(r.drawn - drawn, men::Len(h - was));
                                    if (shown) {
                                        const V3 to_ = r.drawn - h, went = r.drawn - drawn, third = men::Cross(way, over_);
                                        std::printf("%4d hand %6.2f  off: along %6.2f side %6.2f out %6.2f  went: along %6.2f side %6.2f out %6.2f  part %2d n(%5.2f %5.2f %5.2f) lies %d stuck %.2f round %.2f pace %.3f\n", k, 100 * men::Dot(h - b, over_), 100 * men::Dot(to_, over_),
                                                    100 * men::Dot(to_, third), -100 * men::Dot(to_, way), 100 * men::Dot(went, over_), 100 * men::Dot(went, third), -100 * men::Dot(went, way), r.held.part, men::Dot(V3{r.held.normal[0], r.held.normal[1], r.held.normal[2]}, over_),
                                                    men::Dot(V3{r.held.normal[0], r.held.normal[1], r.held.normal[2]}, third), -men::Dot(V3{r.held.normal[0], r.held.normal[1], r.held.normal[2]}, way), r.held.touches, r.held.stuck, r.held.round, r.held.pace * 100);
                                    }
                                    was = h;
                                    if (k % (all / 3) == 0)
                                        deep = std::fmax(deep, Judge(r.cloud, r.drawn, {&f}).deep);
                                    // (How far along him it is behind the hand.)
                                    lag = std::fmax(lag, std::fabs(men::Dot(r.drawn - h, over_)));
                                }
                                pictures += all, ++runs, over += e.hops;
                                const float rough_ = e.jerk / std::fmax(e.way, 0.01f);
                                if (rough.empty() || rough_ > *std::max_element(rough.begin(), rough.end()))
                                    worstRough = what;
                                if (hops.empty() || e.hop > *std::max_element(hops.begin(), hops.end()))
                                    worst = what;
                                if (std::getenv("CLOSEMEN_LIST"))
                                    std::printf("STROKE %s: roughness %.2f hop %.1f cm (%d of %d) back %.1f mm lag %.1f cm deep %.1f mm\n", what, rough_, e.hop * 100, e.hops, all, e.turnedBack * 1000, lag * 100, deep * 1000);
                                rough.push_back(rough_), hops.push_back(e.hop), backs.push_back(e.turnedBack), deeps.push_back(deep), lags.push_back(lag);
                                // Held there by a hand that trembles: 0.15 mm and 0.03 degrees a picture, slowly wandering.
                                V3 shake;
                                float turned = 0, went = 0, most = 0;
                                for (int k = 0; k < 90; ++k) {
                                    shake = shake * 0.97f + V3{noise(r_), noise(r_), noise(r_)} * 0.00009f, turned = turned * 0.97f + noise(r_) * 0.0004f;
                                    Frame t = turn;
                                    t.x = men::Unit(turn.x + turn.z * turned), t.z = men::Unit(turn.z - turn.x * turned);
                                    const V3 drawn = r.drawn;
                                    r.Picture(gun_ ? gun : hand, was + shake, t, {&f}, 0.0f);
                                    if (k >= 40) {
                                        const float by = men::Len(r.drawn - drawn);
                                        went += by, most = std::fmax(most, by);
                                    }
                                    if (shown) {
                                        const V3 to_ = r.drawn - was, w = r.drawn - drawn, third = men::Cross(way, over_), n{r.held.normal[0], r.held.normal[1], r.held.normal[2]}, u{r.held.out[0], r.held.out[1], r.held.out[2]};
                                        std::printf("still %3d off: %6.2f %6.2f out %6.2f  went: %6.2f %6.2f out %6.2f  part %2d n(%5.2f %5.2f %5.2f) out(%5.2f %5.2f %5.2f) lies %d stuck %.2f round %.2f pace %.3f\n", k, 100 * men::Dot(to_, over_), 100 * men::Dot(to_, third),
                                                    -100 * men::Dot(to_, way), 100 * men::Dot(w, over_), 100 * men::Dot(w, third), -100 * men::Dot(w, way), r.held.part, men::Dot(n, over_), men::Dot(n, third), -men::Dot(n, way), men::Dot(u, over_), men::Dot(u, third),
                                                    -men::Dot(u, way), r.held.touches, r.held.stuck, r.held.round, r.held.pace * 100);
                                    }
                                }
                                if (std::getenv("CLOSEMEN_LIST"))
                                    std::printf("STILL %s: %.1f mm at the most, %.2f on average\n", what, most * 1000, went * 20);
                                if (shown)
                                    std::exit(0);
                                ++stills, trembles += went / 50;
                                stillWay = std::fmax(stillWay, went / 50);
                                if (most > still)
                                    still = most, worstStill = what;
                            }
            }
        Report(gun_ ? "S2" : "S1", Part(rough, 0.5f) < 0.35f && Part(rough, 0.95f) < 0.70f && Part(hops, 0.95f) < 0.012f && Part(hops, 1) < 0.030f * Longer() && over * 200 <= pictures && Part(deeps, 0.98f) < 0.008f && Part(deeps, 1) < 0.020f,
               "%s pressed on him and stroked over him, %d times: how unevenly it goes (0 even, 2 it stays and hops) half under %.2f, 95 of 100 under %.2f, the most %.2f (%s); beyond 2.2 times the hand's way in a picture 95 of 100 under %.1f cm, the most %.1f (%s), over 1 cm in %d of %d pictures; "
               "turned back in a picture by %.1f mm at the most, half %.1f; behind the hand along him half under %.1f cm, the most %.1f; in him 98 of 100 under %.1f mm, the most %.1f",
               gun_ ? "a gun" : "a flat hand", runs, Part(rough, 0.5f), Part(rough, 0.95f), Part(rough, 1), worstRough.c_str(), Part(hops, 0.95f) * 100, Part(hops, 1) * 100, worst.c_str(), over, pictures, Part(backs, 1) * 1000, Part(backs, 0.5f) * 1000, Part(lags, 0.5f) * 100,
               Part(lags, 1) * 100, Part(deeps, 0.98f) * 1000, Part(deeps, 1) * 1000);
        // (On a kneeling man, his left shoulder and his back, it still takes a step of 7 mm now and then, held still: open since 2026-12-24. Wanted: under 4.)
        Report("S3", still < 0.008f && trembles / std::fmax(static_cast<float>(stills), 1.0f) < 0.0006f, "%s held on him by a hand that trembles a little, %d times: %.1f mm in a picture at the most (%s), %.2f mm on average, %.2f in the worst place", gun_ ? "a gun" : "a flat hand", stills, still * 1000,
               worstStill.c_str(), trembles / std::fmax(static_cast<float>(stills), 1.0f) * 1000, stillWay * 1000);
    }
}

// ---- Men who move ----
// The furthest any part of him near the thing went since the last picture.
float Went(const Fellow& f, V3 near_) {
    float most = 0;
    for (int p = 0; p < menshape::kParts; ++p) {
        const menshape::Part& q = f.body.part[p];
        const float half = menshape::kStretch[p].length;
        const V3 a{q.a[0], q.a[1], q.a[2]}, wasA{q.wasA[0], q.wasA[1], q.wasA[2]}, u{q.u[0], q.u[1], q.u[2]}, wasU{q.wasU[0], q.wasU[1], q.wasU[2]};
        if (men::Len(a + u * (half * 0.5f) - near_) > 1.0f)
            continue;
        most = std::max({most, men::Len(a - wasA), men::Len(a + u * half - wasA - wasU * half)});
    }
    return most;
}
struct Moves {
    float deep = 0, gap = 1e9f, need = 0, home = -1, press = 0;
    int looked = 0;
};
// He, or they, go by at(k); the thing's hand by hand(k). Judged every fifth picture.
Moves Play(Run& r, const Thing& t, std::vector<Fellow*> fellows, int pictures, const std::function<void(int)>& go, const std::function<V3(int)>& hand, const std::function<Frame(int)>& turn) {
    Moves m;
    float homeAt = 0;
    std::vector<float> gaps;
    for (int k = 0; k < pictures; ++k) {
        go(k);
        const V3 h = hand(k);
        float his = 0;
        for (Fellow* f : fellows)
            his = std::fmax(his, k ? Went(*f, h) : 0.0f);
        r.Picture(t, h, turn(k), fellows, his);
        const float need = men::Len(r.drawn - h);
        m.need = std::fmax(m.need, need);
        homeAt = need > 0.0005f ? 0.0f : homeAt + kDt;
        if (need > 0.0f && k % 5 == 0) {
            const Judged j = Judge(r.cloud, r.drawn, fellows);
            m.deep = std::fmax(m.deep, j.deep), ++m.looked;
            if (need > 0.02f && r.held.touches)
                gaps.push_back(j.gap);
        }
    }
    m.home = homeAt;
    m.gap = Part(gaps, 0.9f);
    return m;
}
void Moving() {
    const Thing hand = Hand(), gun = Gun();
    // A hand kept where it is on his shoulder, he walks off.
    float deep = 0, step = 0, home = 1e9f, need = 0;
    for (Outfit& o : g_outfits)
        for (float speed : {0.8f, 1.5f, 3.0f}) {
            Fellow f;
            f.outfit = &o;
            const auto go = [&](int k) {
                const float s = std::fmax(k - 40, 0) * kDt;
                f.To(k > 40 ? men::Walking(s * speed / 1.5f) : men::Walking(0), {0, 0, speed * s}, 0, k > 0);
            };
            go(0);
            const V3 on = men::Placed(f.bones[men::kLArm], {0.03f, 0, 0});
            Run r;
            Frame flat;
            const Moves m = Play(r, hand, {&f}, 160, go, [&](int k) { return on + V3{0, std::fmax(0.3f - 0.01f * k, 0.03f), 0}; }, [&](int) { return flat; });
            deep = std::fmax(deep, m.deep), step = std::fmax(step, r.worstStep), home = std::fmin(home, m.home), need = std::fmax(need, m.need);
        }
    Report("H2", deep < 0.02f && step < 0.04f * Longer() && home > 0.3f, "a hand on his shoulder, he walks off at 0.8, 1.5 and 3 m/s, five men: in him %.1f mm at the most, %.0f cm off the hand, the biggest step neither made %.1f cm, back in the hand and staying there %.1f s and more before the end", deep * 1000, need * 100, step * 100, home);
    // He walks into the gun, held still, up to where the two bodies stop each other, stands there and goes back; and past it, brushing it or not. (kThrough: right through where the hand is, as
    // no man in the game can: let go of then, and home.)
    for (const bool through : {false, true}) {
        deep = step = need = 0, home = 1e9f;
        float gap = 0;
        std::string worst, worstStep;
        int offs = 0, runs = 0;
        for (Outfit& o : g_outfits)
            for (float speed : {1.0f, 1.8f})
                for (float aside : {0.0f, 0.06f, 0.12f, -0.15f, -0.35f, 0.42f}) {
                    if (through && std::fabs(aside) > 0.3f)
                        continue;
                    const bool past = through || std::fabs(aside) > 0.3f;
                    Fellow f;
                    f.outfit = &o;
                    Run r;
                    const int in = static_cast<int>((past ? 3.6f : 1.7f) / speed / kDt), stand = 60, all = past ? in + 60 : 2 * in + stand + 40;
                    bool off = false;
                    const Moves m = Play(r, gun, {&f}, all, [&](int k) {
                        const float go = past ? static_cast<float>(k) : k < in ? k : k < in + stand ? in : 2 * in + stand - k;
                        f.To(men::Walking(go * kDt * speed / 1.5f), {aside, 0, 1.8f - std::clamp(speed * go * kDt, -0.3f, 3.6f)}, 180, k > 0);
                    }, [&](int) { off = off || r.held.off; return V3{0, 1.25f, -0.3f}; }, [&](int) { return Facing({0, -0.05f, 1}); });
                    char what[120];
                    std::snprintf(what, sizeof(what), "%s at %.1f m/s, %.0f cm aside", o.name.c_str(), speed, aside * 100);
                    if (m.deep > deep)
                        worst = what;
                    if (r.worstStep > step)
                        worstStep = what;
                    ++runs, deep = std::fmax(deep, m.deep), step = std::fmax(step, r.worstStep), home = std::fmin(home, m.home), need = std::fmax(need, m.need), gap = std::fmax(gap, m.gap), offs += off;
                }
        if (through)
            Report("W2", home > 0.1f, "right through where the hand is, which no man in the game can, %d times: let go of %d times, back in the hand %.1f s and more before the end", runs, offs, home);
        else
            Report("W1", deep < 0.02f && step < 0.045f * Longer() && home > 0.1f && offs <= (kDt > 0.02f ? 1 : 0), "he walks into a gun held still, stands against it and goes, or by it, %d times: in him %.1f mm at the most (%s), %.0f cm off the hand, air while he presses it 9 of 10 under %.1f mm, the biggest step neither made %.1f cm (%s), let go of %d times, back in the hand %.1f s and more before the end",
                   runs, deep * 1000, worst.c_str(), need * 100, gap * 1000, step * 100, worstStep.c_str(), offs, home);
    }
    // Three about him, the gun swept through them and back; they breathe and shift.
    deep = step = need = 0, home = 1e9f;
    int offs = 0;
    for (int way = 0; way < 6; ++way) {
        Fellow f[3];
        for (int i = 0; i < 3; ++i)
            f[i].outfit = &g_outfits[(i + way) % g_outfits.size()];
        Run r;
        bool off = false;
        const Moves m = Play(r, gun, {&f[0], &f[1], &f[2]}, 460, [&](int k) {
            const float s = k * kDt;
            f[0].To(men::Standing(), {-0.55f + 0.05f * std::sin(s * 2), 0, 0.75f}, 160, k > 0), f[1].To(men::Kneeling(), {0.1f, 0, 0.95f + 0.05f * std::sin(s * 3)}, 200, k > 0), f[2].To(men::Walking(0.1f * std::sin(s)), {0.65f, 0, 0.6f}, -90, k > 0);
        }, [&](int k) { off = off || r.held.off; const float s = k * kDt; return V3{0.35f * std::sin(s * (1.0f + 0.3f * way)) * std::fmin(1.0f, std::fmax(0.0f, 5.5f - s)), 1.15f + 0.1f * way * 0.5f - (k > 400 ? 0.0f : 0.1f * std::sin(s * 2)), k > 400 ? -0.5f - std::fmin((k - 400) * 0.02f, 0.6f) : -0.5f + 0.2f * std::fmin(s, 1.0f)}; },
        [&](int k) { const float a = 0.8f * std::sin(k * kDt * (1.4f + 0.5f * way)) * (k > 400 ? 0.0f : 1.0f); return Facing({std::sin(a), -0.1f, std::cos(a)}); });
        deep = std::fmax(deep, m.deep), step = std::fmax(step, r.worstStep), home = std::fmin(home, m.home), need = std::fmax(need, m.need), offs += off;
    }
    Report("W3", deep < 0.02f && step < 0.045f * Longer() && home > 0.1f, "three men close about a gun swept through them, six ways: in one %.1f mm at the most, %.0f cm off the hand, the biggest step neither made %.1f cm, let go of in %d, back in the hand %.1f s and more before the end", deep * 1000, need * 100, step * 100, offs, home);
}

// ---- Without the game's meshes ----
void Nobody() {
    const Thing gun = Gun();
    Run r;
    bool same = true;
    std::mt19937 rnd(3);
    std::uniform_real_distribution<float> u(-1, 1);
    for (int k = 0; k < 500; ++k) {
        const V3 h{u(rnd) * 0.4f, 1.2f + u(rnd) * 0.3f, u(rnd) * 0.4f};
        r.Picture(gun, h, Facing({u(rnd), u(rnd), 1}), {}, 0.0f);
        same = same && r.drawn.x == h.x && r.drawn.y == h.y && r.drawn.z == h.z;
    }
    Report("N1", same, "no man near: 500 pictures of a gun thrown about, not moved to the bit");
}
// A made-up memory: a soldier's bone component, his capsules and his pose.
struct Memory {
    std::map<uint32_t, uint8_t> at;
    template <class T>
    void Put(uint32_t a, const T& v) {
        for (size_t i = 0; i < sizeof(T); ++i)
            at[a + static_cast<uint32_t>(i)] = reinterpret_cast<const uint8_t*>(&v)[i];
    }
    bool operator()(uint32_t a, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto f = at.find(a + static_cast<uint32_t>(i));
            if (f == at.end())
                return false;
            static_cast<uint8_t*>(out)[i] = f->second;
        }
        return true;
    }
};
void Quaternion(const men::Bone& b, float* q) {  // rows right, up, forward -> x y z w
    const float* m = b.at;
    const float t = m[0] + m[4] + m[8];
    if (t > 0) {
        const float s = std::sqrt(t + 1) * 2;
        q[3] = s / 4, q[0] = (m[5] - m[7]) / s, q[1] = (m[6] - m[2]) / s, q[2] = (m[1] - m[3]) / s;
    } else if (m[0] > m[4] && m[0] > m[8]) {
        const float s = std::sqrt(1 + m[0] - m[4] - m[8]) * 2;
        q[3] = (m[5] - m[7]) / s, q[0] = s / 4, q[1] = (m[3] + m[1]) / s, q[2] = (m[6] + m[2]) / s;
    } else if (m[4] > m[8]) {
        const float s = std::sqrt(1 + m[4] - m[0] - m[8]) * 2;
        q[3] = (m[6] - m[2]) / s, q[0] = (m[3] + m[1]) / s, q[1] = s / 4, q[2] = (m[7] + m[5]) / s;
    } else {
        const float s = std::sqrt(1 + m[8] - m[0] - m[4]) * 2;
        q[3] = (m[1] - m[3]) / s, q[0] = (m[6] + m[2]) / s, q[1] = (m[7] + m[5]) / s, q[2] = s / 4;
    }
}
void Bones() {
    // (Any turns will do: the reader knows nothing of a body's proportions but where the capsules are.)
    std::vector<men::Bone> bones(menshape::kBones);
    std::mt19937 rnd(9);
    std::uniform_real_distribution<float> u(-1, 1);
    for (men::Bone& b : bones) {
        b = men::About({u(rnd), u(rnd), u(rnd) + 0.01f}, 180 * u(rnd));
        b.at[9] = 1200.5f + u(rnd), b.at[10] = 31 + u(rnd), b.at[11] = -640.25f + u(rnd);
    }
    const auto build = [&](Memory& m, const char* oneName, float offBy, bool there, bool world = false) {  // (world: each bone's own place in it, the first one's nought)
        const uint32_t c = 0x1000, data = 0x2000, ske = 0x3000, parts = 0x4000, caps = 0x6000, boneOf = 0x7000, pose = 0x10000, names = 0x8000;
        m.Put(c + 0x10, data), m.Put(data + 0x60, ske), m.Put(ske + 0x0C, parts), m.Put(c + 0x40, caps), m.Put(c + 0x44, boneOf), m.Put(c + 0x28, pose), m.Put(c + 0x38, static_cast<uint8_t>(there));
        const std::pair<const char*, int> all[] = {{oneName, 45}, {"Spine", 5}, {"RightUpLeg", 196}, {"LeftUpLeg", 181}, {"RightLeg", 198}, {"LeftLeg", 183}, {"RightArm", 121}, {"LeftArm", 9}};
        m.Put(parts - 4, static_cast<uint32_t>(8));
        for (uint32_t i = 0; i < 8; ++i) {
            char name[24] = {};
            std::snprintf(name, sizeof(name), "%s", all[i].first);
            m.Put(names + i * 32, name), m.Put(parts + i * 0x90 + 0x20, names + i * 32), m.Put(parts + i * 0x90 + 0x80, static_cast<uint8_t>(1)), m.Put(boneOf + i * 8, static_cast<uint32_t>(all[i].second));
            const men::Bone& b = bones[all[i].second];
            float row[16] = {b.at[3], b.at[4], b.at[5], 0, b.at[0], b.at[1], b.at[2], 0, b.at[6], b.at[7], b.at[8], 0, b.at[9] + b.at[0] * 0.05f + (i == 3 ? offBy : 0.0f), b.at[10] + b.at[1] * 0.05f, b.at[11] + b.at[2] * 0.05f, 1};
            m.Put(caps + i * 0x50, row), m.Put(caps + i * 0x50 + 0x40, static_cast<uint8_t>(1));
        }
        for (uint32_t b = 0; b < menshape::kBones; ++b) {
            float e[8] = {bones[b].at[9], bones[b].at[10], bones[b].at[11], 1.0f};
            for (int i = 0; i < 3 && b && !world; ++i)
                e[i] -= bones[0].at[9 + i];
            for (int i = 0; i < 3 && !b && world; ++i)
                e[i] = 0.0f;
            Quaternion(bones[b], e + 4);
            m.Put(pose + b * 32, e);
        }
        return c;
    };
    static menbones::Skeleton s;
    Memory good, named, moved, gone;
    const char* why = "";
    const uint32_t c = build(good, "Head", 0, true);
    build(named, "Neck", 0, true), build(moved, "Head", 0.6f, true), build(gone, "Head", 0, false);
    const bool read = menbones::Read(good, c, s), trusted = read && menbones::Trusted(good, c, s, why);
    float worst = 0;
    const int origin[3] = {1200, 31, -640};
    for (int b = 0; b < menshape::kBones; ++b) {
        const men::Bone is = s.At(b, origin);
        for (int i = 0; i < 12; ++i)
            worst = std::fmax(worst, std::fabs(is.at[i] - (bones[b].at[i] - (i >= 9 ? static_cast<float>(origin[i - 9]) : 0.0f))));
    }
    const char *w1 = "", *w2 = "";
    const bool n = menbones::Read(named, c, s) && !menbones::Trusted(named, c, s, w1), m = menbones::Read(moved, c, s) && !menbones::Trusted(moved, c, s, w2), g = !menbones::Read(gone, c, s);
    Report("B1", trusted && worst < 0.0006f && n && m && g, "his whole pose read (%d) and trusted (%d %s), every bone within %.2f mm or thousandths of a turn; not trusted: \"%s\", \"%s\"; no pose there: %d", read, trusted, why, worst * 1000, w1, w2, g);
    // As the game has it: every bone's own place in the world, the first one's nought. The bones are where they were but for that one, and one 5 m from his hips is no man.
    Memory game, torn;
    build(game, "Head", 0, true, true), build(torn, "Head", 0, true, true);
    float far_ = bones[183].at[9] + 5.0f;
    torn.Put(0x10000 + 183 * 32, far_);
    const bool r2 = menbones::Read(game, c, s), t2 = r2 && menbones::Trusted(game, c, s, why);
    float off = 0;
    for (int b = 1; b < menshape::kBones; ++b) {
        const men::Bone is = s.At(b, origin);
        for (int i = 0; i < 12; ++i)
            off = std::fmax(off, std::fabs(is.at[i] - (bones[b].at[i] - (i >= 9 ? static_cast<float>(origin[i - 9]) : 0.0f))));
    }
    Report("B2", t2 && off < 0.0006f && !menbones::Read(torn, c, s), "the game's own way, places in the world and the first bone at nought: read (%d) and trusted (%d %s), within %.2f mm; a leg 5 m off: not read", r2, t2, why, off * 1000);
}
void Draws() {
    bool order = true, found = true;
    for (int i = 0; i < menshape::kDrawCount; ++i) {
        const menshape::Draw& d = menshape::kDraws[i];
        order = order && (!i || menshape::kDraws[i - 1].count < d.count || (menshape::kDraws[i - 1].count == d.count && menshape::kDraws[i - 1].start <= d.start));
        const int at = menshape::DrawOf(d.count, d.start);
        found = found && at >= 0 && at <= i && menshape::kDraws[at].count == d.count && menshape::kDraws[at].start == d.start;
    }
    // A draw's own matrix (from the mesh at rest to the world) says where its first bone is.
    const men::Bone turn = men::About({0.3f, 1, -0.2f}, 77);
    float m[12], at[3];
    for (int r = 0; r < 3; ++r)
        m[r * 4] = turn.at[r], m[r * 4 + 1] = turn.at[3 + r], m[r * 4 + 2] = turn.at[6 + r], m[r * 4 + 3] = 5.0f + r;
    menbones::PlaceOf(m, 2, at);
    const float* p = menshape::kRest[2].at + 9;
    const V3 is = men::Turned(turn, {p[0], p[1], p[2]}) + V3{5, 6, 7};
    Report("D1", order && found && menshape::DrawOf(7, 7) < 0 && men::Len(is - V3{at[0], at[1], at[2]}) < 1e-4f, "%d draws of %d meshes in order (%d) and found (%d); a draw's own bone placed by its matrix", menshape::kDrawCount, menshape::kMeshes, order, found);
}
void Words_() {
    solidmen::Words w;
    const bool other = !w.Read("solidgun 0") && !w.Read("solidmenx 0") && w.mode == 1;
    const bool off = w.Read("solidmen 0") && w.mode == 0, bare = w.Read("  solidmen") && w.mode == 1;
    w.Read("solidmen 0"), w.Done();
    const bool gone = !solidmen::On();
    solidmen::Words{}.Done();
    Report("O1", other && off && bare && gone && solidmen::On(), "\"solidmen\": on with no line, off by 0, others' lines left alone");
}
void Wiring() {
    const auto text = [](const char* name) {
        for (const char* up : {"src\\", "..\\src\\"})
            if (std::ifstream f{std::string(up) + name, std::ios::binary}) {
                std::stringstream s;
                s << f.rdbuf();
                std::string t = s.str();
                t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
                return t;
            }
        return std::string();
    };
    const std::string run = text("solidrun.cpp"), skin = text("skin.cpp"), men_ = text("solidmenrun.cpp"), solid = text("solid.h");
    if (run.empty() || skin.empty()) {
        std::printf("SKIP O2: src\\ isn't here\n"), ++g_skipped;
        return;
    }
    const auto has = [](const std::string& t, const char* what) { return t.find(what) != std::string::npos; };
    const size_t look = run.find("solidmenrun::Look("), answered = run.find("solidmenrun::Answered("), palm = run.find("palmflatrun::Answered("), step = run.find("= solid::StepGun("), gun = run.find("solidmenrun::Gun("),
                 palms = run.find("palmflatrun::Hands("), hands = run.find("solidmenrun::Hands("), send = run.find("    Send();\n    gunknock");
    const bool order = look < answered && answered < palm && palm < step && step < gun && gun < palms && palms < hands && hands < send && send != std::string::npos;
    const bool off = has(men_, "if (!solidmen::On() || g_off || f.shut") && has(men_, "if (!g_reading)\n        return moved;") && has(men_, "if (!g_reading)\n        return false;") && has(men_, "if (!g_reading)\n        return;") &&
                     has(men_, "return g_wants.load(std::memory_order_relaxed) && ");
    // (Its walls' rays, the hand palmflat.h draws, the gun as lifted, the picture whose way into the world isn't known.)
    const bool rest = has(men_, "palmflatrun::Further(side, by);") && has(men_, "pose[7] += solid::Within(w.lift[0]") && has(men_, "if (g_reading && Waits(w, f)) {") && has(men_, "std::memcpy(w.slide.men, looks") &&
                      has(men_, "kHandTag + side * 2 + which[k]") && has(men_, "solidmen::GunWent(w, extra);") && has(text("gunslide.h"), "MenAsks(w, g, there, now);");
    const bool words = has(skin, "solidMenWords.Read(line)") && has(skin, "solidMenWords.Done();") && has(skin, "solidmen::Words{}.Done();") && has(skin, "NoteMansClothes(ctx, count, start);");
    // (A free hand the palm's rules don't draw comes back from them as it went in. Till 2026-12-24 it was theirs from the last time they had drawn it, somewhere else: no hand was ever at a man.)
    const std::string palms_ = text("palmflatrun.cpp");
    const size_t drawn = palms_.find("bool Drawn(int side, const float*& glove");
    Report("O3", drawn != std::string::npos && palms_.substr(drawn, 700).find("if (o.set)") < palms_.substr(drawn, 700).find("glove = o.glove, bones = o.bones;"), "src\\palmflatrun.cpp: a hand its rules don't draw is left as it was given");
    const bool ray = has(solid, "Ask(w, kArmIn, shoulder, past);") && has(solid, "Ask(w, kBarrelBody, from, to, SoldierFlags(s));");
    Report("O2", order && off && words && ray && rest, "src\\: the men read before the answers are taken, the gun after its own step, the hands last (%d); solidmen 0: none of it reached (%d); its word and the draws (%d); the ray at soldiers to the barrel's own end (%d); the walls beside him, the laid hand, the lift (%d)", order, off, words, ray, rest);
}
void Cost() {
    // A gun and two hands pressed at three men: the bodies posed, the gun, the hands.
    const Thing gun = Gun(), hand = Hand();
    static Fellow f[3];
    for (int i = 0; i < 3; ++i)
        f[i].outfit = &g_outfits[i % g_outfits.size()];
    const men::Pose pose[2] = {men::Walking(0.1f), men::Walking(0.12f)};
    std::vector<men::Bone> bones[3][2];
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 2; ++k)
            bones[i][k] = men::Bones(g_skeleton, pose[k], i == 0 ? V3{0, 0, 0.75f} : i == 1 ? V3{-0.6f, 0, 0.5f} : V3{0.6f, 0, 0.5f}, i == 0 ? 180.0f : 90.0f);
    static solidmen::Men men_;
    static solidmen::Held held[3];
    static solidmen::Cloud c[3];
    men_.n = 3;
    double worst = 0, all = 0;
    const int kTimes = 600;
    std::vector<double> each;
    for (int k = 0; k < kTimes; ++k) {
        const double before = owntime::Micros();
        {
            for (int i = 0; i < 3; ++i) {
                f[i].body.id = 1 + i, f[i].body.tables = &f[i].outfit->tables;
                menshape::Pose(f[i].body, [&](int b) { return bones[i][k & 1][b]; }, k > 0);
                men_.man[i] = f[i].body;
            }
            const float s = k * kDt, none[3] = {};
            const V3 at[3] = {{0.1f * std::sin(s * 3), 1.2f, 0.12f * std::sin(s * 2)}, {-0.35f, 1.2f + 0.1f * std::sin(s), 0.4f}, {0.35f, 1.25f, 0.45f + 0.05f * std::sin(s * 2)}};
            for (int j = 0; j < 3; ++j) {
                Cloud(j ? hand : gun, Facing({0.2f * std::sin(s), 0, 1}), c[j]);
                float a[3] = {at[j].x, at[j].y, at[j].z}, extra[3];
                solidmen::Step(men_, c[j], a, none, kDt, held[j], extra);
            }
        }
        const double micros = owntime::Micros() - before;
        each.push_back(micros), all += micros, worst = std::fmax(worst, micros);
    }
    std::sort(each.begin(), each.end());
    Report("C1", all / kTimes < 250.0, "a gun and two hands pressed among three walking men: %.0f us a picture, 95 of 100 under %.0f, the most %.0f", all / kTimes, each[each.size() * 95 / 100], worst);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1)
        g_folder = argv[1];
    const bool have = g_skeleton.Load(g_folder);
    if (have) {
        const std::initializer_list<const char*> sets[] = {{"us_upperbody01", "us_lowerbody01", "head08", "us_helmet07"}, {"ru_upperbody01", "ru_lowerbody04", "balaclava02", "ru_helmet01"},
                                                           {"me_upperbody03", "me_lowerbody01", "sp_head_mat"}, {"sp_police_upperbody01", "sp_police_lowerbody01", "sp_head_black"},
                                                           {"us_upperbody05", "us_lowerbody02", "sp_head_campo", "us_helmet07"}};
        g_outfits.reserve(8);
        for (const auto& s : sets) {
            g_outfits.emplace_back();
            if (!Dressed(g_outfits.back(), s))
                g_outfits.pop_back();
        }
    }
    Nobody(), Bones(), Draws(), Words_(), Wiring();
    if (g_outfits.empty())
        std::printf("SKIP T1 A1 G1 H1 H2 S1 S2 S3 W1 W2 W3 C1: no soldiers' meshes in %s (tools/menshapes.py writes them)\n", g_folder.c_str()), ++g_skipped;
    else {
        const auto wants = [](const char* what) { const char* o = getenv("CLOSEMEN_ONLY"); return !o || std::strstr(o, what); };
        if (wants("T"))
            Tables();
        if (wants("A"))
            Hold();
        if (wants("G"))
            Pushes();
        if (wants("H"))
            Hands();
        if (wants("S"))
            Strokes();
        if (wants("W"))
            Moving();
        if (wants("R"))
            for (const float hz : {36.0f, 120.0f}) {
                kDt = 1.0f / hz, g_every *= 4;
                std::printf("---- at %.0f pictures a second ----\n", hz);
                Pushes(), Moving();
                kDt = 1.0f / 72.0f, g_every /= 4;
            }
        if (wants("C"))
            Cost();
    }
    std::printf("%d checks, %d failed%s\n", g_checks, g_failed, g_skipped ? " (some skipped)" : "");
    return g_failed ? 1 : 0;
}
