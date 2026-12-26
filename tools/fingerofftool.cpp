// The trigger finger off the trigger, fitted, measured and pictured on every gun (weapon.txt "triggerfinger"; src/fingerpose.h, src/fingerfit.h).
// The game's own right hand on each gun's pistol grip comes from the first frame of its survey recording, as tools/holdpic.cpp reads it; the left hand
// there is that hand mirrored. The index is searched straight along the gun's side, above the guard, with the glove's own skin against the gun:
//   - the skin (every vertex and points between them) in the gun's collision shape (build\guns\<shape>.bin),
//   - the gun's own mesh (points all over its triangles, its trigger and guard too) in the finger's skin, so nothing thin passes through it unseen.
//   fingerofftool <build folder> <out folder> [table|rods] [shape ...]
//     (nothing)  the rows of src/fingeroff.h measured, on the trigger, on the way and off, and pictured: fingers_<shape>.bmp and fingerofftool.txt
//     table      fitted again: fingeroff_rows.txt, the rows to put into src/fingeroff.h (and the same pictures of what was fitted)
//     rods       the running game's own fit (FitRods: a gun with no row) made for each and measured with the glove's skin, beside the row's
// Where the first bone, by the palm, is deeper than a glove's give (the game's own grip presses it in there, deeper still) it's said, and those hands listed.
// fingers_<shape>_arms.bmp: the finger off it with the bare arms (right, left) and Dima's (right, left), and their skin measured, where their meshes are in
// the build folder (gamemesh\arms1p_rus_mesh for his, or the folder FINGEROFF_DIMAS names).
// Each picture, six rows of four tiles (from its left, its right, below, and behind and above on the hand's side): the right hand with the trigger finger
// on, half way and off, then the left hand's three.
// The exit code: how many guns couldn't be done, or lie deeper than they may.
// Built with the project's CMake (fingerofftool).

#define main HoldpicMain
#include "holdpic.cpp"
#undef main

#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <unordered_set>

#include "../src/barehold.h"
#include "../src/fingerfit.h"
#include "../src/fingeroff.h"
#include "../src/fingerpose.h"
#include "dimagloves.h"
#include "handinmesh.h"

namespace {

using fingerpose::Off;

// The guns holdpic hasn't: their recordings the same way (the AS Val's of Dima's arms and the M1014's of bare ones given the gloves' records first).
constexpr Gun kMore[] = {
    {"r870", "R870_rest.bin", 12246, 0, "mesh_12246_0_", 3, {}, {}, true},
    {"scarh", "SCARH_partial.bin", 15030, 0, "mesh_15030_0_", 3, {}, {}, true},
    {"asval", "ASVal_partial.bin", 15012, 0, "mesh_15012_0_", 1, {}, {}, true},
    {"m1014", "M1014_partial.bin", 13377, 0, "mesh_13377_0_", 3, {}, {}, true},
};

constexpr int32_t kBareCount = 18108, kBareStart = 16053;  // the bare arms' colour draw (barehold.h)

// A recording without the gloves' records given them, its first few seconds only, into the out folder: the path to read.
std::string WithGloves(const std::string& path, const std::string& outDir, const char* shape) {
    FILE* in = nullptr;
    if (fopen_s(&in, path.c_str(), "rb") || !in)
        return path;
    std::vector<dimagloves::Record> frame;
    const std::string to = outDir + "\\" + shape + "_gloves.bin";
    FILE* out = nullptr;
    if (fopen_s(&out, to.c_str(), "wb") || !out) {
        fclose(in);
        return path;
    }
    dimaarms::Cache cache;
    int missing = 0, made = 0, frames = 0;
    const auto flush = [&] {
        const auto more = dimagloves::Frame(cache, frame, missing);
        size_t next = 0;
        for (size_t i = 0; i < frame.size(); ++i) {
            dimagloves::Write(out, frame[i]);
            for (; next < more.size() && more[next].first == i; ++next, ++made)
                dimagloves::Write(out, more[next].second);
            const dimagloves::Record& r = frame[i];
            if (r.head[0] == kBareCount && r.head[3] == kBareStart && r.head[7] >= barehold::kBareBones) {
                dimagloves::Record g;
                g.bones.assign(static_cast<size_t>(kGloveBones) * 12, 0.0f);
                for (int b = 0; b < kGloveBones; ++b)
                    g.bones[b * 12] = g.bones[b * 12 + 5] = g.bones[b * 12 + 10] = 1.0f;
                barehold::ToGloves(r.bones.data(), g.bones.data());
                const int32_t head[8] = {static_cast<int32_t>(kGlovesCount), r.head[1], r.head[2], static_cast<int32_t>(kGlovesStart), r.head[4], r.head[5], r.head[6], kGloveBones};
                std::memcpy(g.head, head, sizeof(head));
                dimagloves::Write(out, g);
                ++made;
            }
        }
        frame.clear();
        ++frames;
    };
    dimagloves::Record r;
    while (frames < 60 && dimagloves::Read(in, r)) {
        if (!frame.empty() && frame[0].head[1] != r.head[1])
            flush();
        frame.push_back(r);
    }
    if (!frame.empty())
        flush();
    fclose(in), fclose(out);
    return made ? to : path;
}

// ---- The right index's own skin ----
struct Skin {
    std::vector<Vertex> points;    // its vertices and points between them, each a blend of its triangle's (up to four bones: the heaviest kept)
    std::vector<char> last;        // on its last two bones
    // How far its skin lies from its middle line, bone by bone, along it and round it (bind space): a gun's point nearer than that is in it.
    static constexpr int kAlongBins = 8, kRound = 16;
    float middle[3][kAlongBins][2] = {};  // ... the middle of its skin there, off the joints' line (its side, its up)
    float radius[3][kAlongBins][kRound] = {};
    float joints[4][3], axis[3][3], side[3][3], up[3][3], length[3];
    int bone[3] = {-1, -1, -1};    // the glove's bones [bone - 23]
};

bool IsIndex(int b, int& depth) {
    const int r = b - kRightFirst;
    if (r < 0 || r >= kRightBones || handpose::kRightFinger[r] != 1)
        return false;
    depth = handpose::kRightDepth[r];
    return depth >= 1;
}

Skin MakeSkin(const Hand& right) {
    Skin s;
    float all[5][4][3];
    handpose::RightJoints(all);
    std::memcpy(s.joints, all[1], sizeof(s.joints));
    for (int r = 0; r < kRightBones; ++r)
        if (handpose::kRightFinger[r] == 1 && handpose::kRightDepth[r] >= 1)
            s.bone[handpose::kRightDepth[r] - 1] = r;
    for (int j = 0; j < 3; ++j) {
        for (int k = 0; k < 3; ++k)
            s.axis[j][k] = s.joints[j + 1][k] - s.joints[j][k];
        s.length[j] = std::sqrt(Dot(s.axis[j], s.axis[j]));
        Normalize(s.axis[j]);
        float palm[3];
        handpose::PalmNormal(palm);
        palm[0] = -palm[0];
        Cross(s.axis[j], palm, s.side[j]);
        Normalize(s.side[j]);
        Cross(s.side[j], s.axis[j], s.up[j]);
    }
    std::unordered_set<uint64_t> cells;  // (one point in each 1.5 mm)
    std::vector<std::array<float, 2>> rings[3][Skin::kAlongBins];
    // Which of its triangles: every corner most on the index past the knuckle.
    const auto weightOn = [&](const Vertex& v, int& deepest) {
        float w = 0.0f, most = 0.0f;
        for (int k = 0; k < 4; ++k) {
            int depth = 0;
            if (v.weight[k] > 0.0f && IsIndex(v.bone[k], depth)) {
                w += v.weight[k];
                if (v.weight[k] > most)
                    most = v.weight[k], deepest = depth;
            }
        }
        return w;
    };
    for (size_t t = 0; t + 2 < right.tris.size(); t += 3) {
        const Vertex* c[3] = {&right.vertices[right.tris[t]], &right.vertices[right.tris[t + 1]], &right.vertices[right.tris[t + 2]]};
        int depth[3] = {};
        bool on = true;
        for (int k = 0; k < 3; ++k)
            on = on && weightOn(*c[k], depth[k]) > 0.8f;
        if (!on)
            continue;
        constexpr int kCut = 4;
        for (int a = 0; a <= kCut; ++a)
            for (int b = 0; a + b <= kCut; ++b) {
                const float w[3] = {static_cast<float>(a) / kCut, static_cast<float>(b) / kCut, static_cast<float>(kCut - a - b) / kCut};
                Vertex v{};
                std::vector<std::pair<float, int>> bones;
                for (int k = 0; k < 3; ++k) {
                    for (int i = 0; i < 3; ++i)
                        v.p[i] += w[k] * c[k]->p[i];
                    for (int m = 0; m < 4; ++m) {
                        const float share = w[k] * c[k]->weight[m];
                        if (!(share > 0.0f))
                            continue;
                        const auto it = std::find_if(bones.begin(), bones.end(), [&](const auto& x) { return x.second == c[k]->bone[m]; });
                        if (it == bones.end())
                            bones.push_back({share, c[k]->bone[m]});
                        else
                            it->first += share;
                    }
                }
                std::sort(bones.rbegin(), bones.rend());
                float sum = 0.0f;
                for (size_t m = 0; m < bones.size() && m < 4; ++m)
                    v.bone[m] = bones[m].second, v.weight[m] = bones[m].first, sum += bones[m].first;
                for (float& x : v.weight)
                    x /= sum;
                int d = 0;
                weightOn(v, d);
                uint64_t cell = 0;
                for (int i = 0; i < 3; ++i)
                    cell = cell << 20 | static_cast<uint64_t>(static_cast<int>(std::floor(v.p[i] * 667.0f)) + 500000);
                if (cells.insert(cell).second) {
                    s.points.push_back(v);
                    s.last.push_back(d >= 2 ? 1 : 0);
                }
                // Its place along the bone it is most on, for the finger's own thickness below.
                if (d >= 1) {
                    const int j = d - 1;
                    const float q[3] = {v.p[0] - s.joints[j][0], v.p[1] - s.joints[j][1], v.p[2] - s.joints[j][2]};
                    const float along = Dot(q, s.axis[j]) / s.length[j], x = Dot(q, s.side[j]), y = Dot(q, s.up[j]);
                    if (along >= 0.0f && along < 1.0f)
                        rings[j][static_cast<int>(along * Skin::kAlongBins)].push_back({x, y});
                }
            }
    }
    for (int j = 0; j < 3; ++j)
        for (int a = 0; a < Skin::kAlongBins; ++a) {
            float lo[2] = {1.0f, 1.0f}, hi[2] = {-1.0f, -1.0f};
            for (const auto& q : rings[j][a])
                for (int k = 0; k < 2; ++k)
                    lo[k] = std::min(lo[k], q[k]), hi[k] = std::max(hi[k], q[k]);
            for (int k = 0; k < 2; ++k)
                s.middle[j][a][k] = rings[j][a].empty() ? 0.0f : (lo[k] + hi[k]) * 0.5f;
            for (const auto& q : rings[j][a]) {
                const float x = q[0] - s.middle[j][a][0], y = q[1] - s.middle[j][a][1], here = std::sqrt(x * x + y * y);
                float& r = s.radius[j][a][static_cast<int>((std::atan2(y, x) / 6.2831853f + 0.5f) * Skin::kRound) % Skin::kRound];
                r = r == 0.0f ? here : std::min(r, here);  // (the thinnest there: a crease isn't skin all round)
            }
        }
    return s;
}

// The gun's own surface as points (3 mm apart or closer), those within reach of the trigger finger.
std::vector<float> GunPoints(const GunMesh& gun, const float* centre, float reach) {
    std::vector<float> out;
    std::unordered_set<uint64_t> cells;  // (one point in each 3 mm)
    for (size_t t = 0; t + 2 < gun.tris.size(); t += 3) {
        const float* p[3];
        for (int k = 0; k < 3; ++k)
            p[k] = &gun.pos[static_cast<size_t>(gun.tris[t + k]) * 3];
        const float longest = std::max({Distance(p[0], p[1]), Distance(p[1], p[2]), Distance(p[2], p[0])});
        if (Distance(p[0], centre) > reach + longest || longest > 1.0f)
            continue;
        const int cut = std::clamp(static_cast<int>(std::ceil(longest / 0.0025f)), 1, 200);
        for (int a = 0; a <= cut; ++a)
            for (int b = 0; a + b <= cut; ++b) {
                float q[3];
                for (int i = 0; i < 3; ++i)
                    q[i] = (a * p[0][i] + b * p[1][i] + (cut - a - b) * p[2][i]) / cut;
                uint64_t cell = 0;
                for (int i = 0; i < 3; ++i)
                    cell = cell << 20 | static_cast<uint64_t>(std::clamp(static_cast<int>(std::floor(q[i] * 333.0f)) + 500000, 0, 0xFFFFF));
                if (Distance(q, centre) <= reach && cells.insert(cell).second)
                    out.insert(out.end(), q, q + 3);
            }
    }
    return out;
}

// How near the finger is to the gun in a pose of the right hand's table: all of it past the knuckle's own half, and its last two bones. side -1: the gun
// mirrored (the left hand's).
struct Probe {
    const Skin& skin;
    const Shape& shape;
    const std::vector<float>& points;
    float side;
    void operator()(const float bones[kRightBones][12], float& first, float& last) const {
        first = last = 1.0f;
        for (size_t i = 0; i < skin.points.size(); ++i) {
            const Vertex& x = skin.points[i];
            float p[3] = {};
            for (int s = 0; s < 4; ++s) {
                if (x.weight[s] <= 0.0f || x.bone[s] < kRightFirst || x.bone[s] >= kGloveBones)
                    continue;
                float q[3];
                Apply(bones[x.bone[s] - kRightFirst], x.p, q);
                for (int k = 0; k < 3; ++k)
                    p[k] += x.weight[s] * q[k];
            }
            p[0] *= side;
            float d;
            if (!shape.At(p, d))
                continue;
            float& least = skin.last[i] ? last : first;
            least = std::min(least, d);
        }
        // The gun's points in the finger: each into each bone's own space.
        float back[3][12];
        for (int j = 0; j < 3; ++j)
            if (!Invert(bones[skin.bone[j]], back[j]))
                return;
        for (size_t i = 0; i + 2 < points.size(); i += 3) {
            const float g[3] = {points[i] * side, points[i + 1], points[i + 2]};
            for (int j = 0; j < 3; ++j) {
                float q[3];
                Apply(back[j], g, q);
                for (int k = 0; k < 3; ++k)
                    q[k] -= skin.joints[j][k];
                const float along = Dot(q, skin.axis[j]) / skin.length[j];
                if (!(along >= (j == 0 ? 0.3f : 0.0f) && along < 0.9f))
                    continue;
                const int bin = static_cast<int>(along * Skin::kAlongBins);
                const float x = Dot(q, skin.side[j]) - skin.middle[j][bin][0], y = Dot(q, skin.up[j]) - skin.middle[j][bin][1], off = std::sqrt(x * x + y * y);
                if (off > 0.02f)
                    continue;
                const int round = static_cast<int>((std::atan2(y, x) / 6.2831853f + 0.5f) * Skin::kRound) % Skin::kRound;
                const float d = off - skin.radius[j][bin][round];
                float& least = j > 0 ? last : first;
                least = std::min(least, d);
            }
        }
    }
};

constexpr float kDeep = 0.0015f;  // the glove's give: no finger deeper than this in what it holds

// The bare arms' and Dima's hands (handinmesh.h) in the gloves' numbers, so the same tables pose them.
struct Arms {
    const char* name;
    Hand left, right;
    Skin skin;
};
std::vector<Arms> g_arms;

Hand AsHand(const handinmesh::Glove& g, bool right) {
    Hand h;
    h.right = right;
    for (const meshdump::GloveVertex& v : g.v) {  // (a right one is loaded as the left's mirror image)
        Vertex x{};
        int best = 0;
        for (int k = 0; k < 3; ++k)
            x.p[k] = v.pos[k] * (right && k == 0 ? -1.0f : 1.0f);
        for (int s = 0; s < 4; ++s) {
            const int b = v.bone[s] < kBones ? static_cast<int>(v.bone[s]) : 0;
            x.bone[s] = right ? handpose::kRightOfLeft[b] : b, x.weight[s] = v.weight[s];
            best = x.weight[s] > x.weight[best] ? s : best;
        }
        x.raw = 255;
        h.vertices.push_back(x), h.heaviest.push_back(x.bone[best]);
    }
    h.tris.assign(g.tris.begin(), g.tris.end());
    for (size_t t = 0; right && t + 2 < h.tris.size(); t += 3)
        std::swap(h.tris[t + 1], h.tris[t + 2]);
    return h;
}

void LoadArms(const std::string& dir) {
    std::string dimas = dir + "\\gamemesh\\arms1p_rus_mesh";
    if (char* at = nullptr; !_dupenv_s(&at, nullptr, "FINGEROFF_DIMAS") && at)
        dimas = at, std::free(at);
    for (int k = 0; k < 2; ++k) {
        handinmesh::Glove g[2];
        bool ok = true;
        for (int side = 0; side < 2 && ok; ++side)
            ok = k ? handinmesh::LoadDimas(dimas, g[side], side == 1) : handinmesh::LoadBare(dir, g[side], side == 1);
        const char* name = k ? "Dima's" : "bare";
        if (!ok) {
            Say("(No mesh of the %s arms' hands here: not pictured)\n", name);
            continue;
        }
        g_arms.push_back({name, AsHand(g[0], false), AsHand(g[1], true), {}});
        g_arms.back().skin = MakeSkin(g_arms.back().right);
    }
}

struct Done {
    const char* shape = nullptr;
    uint32_t count = 0;
    fingerpose::Way off[2];  // [0 the right hand, 1 the left]
    bool fitted[2];
    float first[2] = {};  // its first bone's own depth off the trigger (metres, negative in it)
};

void Tell(std::string& said, const char* format, ...) {
    char text[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    said += text;
}

int DoGun(std::string& said, const std::string& dir, const std::string& outDir, const Gun& g, const Hand& left, const Hand& right, const Skin& skin, const std::string& mode, Done& row) {
    std::string why, path = dir + "\\survey\\" + g.recording;
    Recorded rec;
    if (!FirstFrame(path, g.count, g.start, rec, why)) {
        rec = {};
        path = WithGloves(path, outDir, g.shape);
        if (!FirstFrame(path, g.count, g.start, rec, why)) {
            Tell(said, "%s: not done: %s (%s)\n", g.shape, why.c_str(), path.c_str());
            return 1;
        }
    }
    GunMesh gun;
    Shape shape;
    float toFrame[12];
    // The bare arms' and Dima's own draws are no part of the gun (holdpic.cpp leaves out the Marines' alone).
    rec.draws.erase(std::remove_if(rec.draws.begin(), rec.draws.end(), [](const Recorded::Draw& d) {
        return (d.count == static_cast<uint32_t>(kBareCount) && d.start == static_cast<uint32_t>(kBareStart)) ||
               std::any_of(std::begin(dimaarms::kDraws), std::end(dimaarms::kDraws), [&](const auto& k) { return k.count == d.count && k.start == d.start; });
    }), rec.draws.end());
    // (Its mesh dump in the build folder, or in one of FINGEROFF_MESHES, folders with a ; between them.)
    bool meshed = LoadGunMesh(dir, g, rec, gun, why);
    if (char* more = nullptr; !meshed && !_dupenv_s(&more, nullptr, "FINGEROFF_MESHES") && more) {
        const std::string all = more;
        std::free(more);
        for (size_t at = 0; at < all.size() && !meshed;) {
            const size_t end = std::min(all.find(';', at), all.size());
            gun = {};
            meshed = LoadGunMesh(all.substr(at, end - at), g, rec, gun, why);
            at = end + 1;
        }
    }
    if (!meshed || !shape.Load(dir + "\\guns\\" + g.shape + ".bin") || !Invert(&rec.gun[static_cast<size_t>(g.frameBone) * 12], toFrame)) {
        Tell(said, "%s: not done: %s\n", g.shape, why.empty() ? "no shape" : why.c_str());
        return 1;
    }
    float grip[kRightBones][12], line[4][3];
    for (int b = 0; b < kRightBones; ++b)
        Compose(toFrame, &rec.gloves[static_cast<size_t>(b + kRightFirst) * 12], grip[b]);
    fingerfit::Line(grip, line);
    float middle[3];
    for (int i = 0; i < 3; ++i)
        middle[i] = (line[0][i] + line[3][i]) * 0.5f;
    const std::vector<float> points = GunPoints(gun, middle, 0.13f);
    Done done;
    done.shape = g.shape, done.count = g.count;
    int bad = 0;
    float ownDeepest[2];
    for (int side = 0; side < 2; ++side) {
        const Probe probe{skin, shape, points, side ? -1.0f : 1.0f};
        const char* hand = side ? "left" : "right";
        float own, ownFirst, ownPad, tip = 0.0f;
        probe(grip, ownFirst, ownPad);
        own = std::min(ownFirst, ownPad);
        const float slack = fingerfit::Slack(ownFirst);
        ownDeepest[side] = own;
        fingerfit::Result r;
        fingerpose::Way way;
        if (mode == "table") {
            r = fingerfit::Fit(grip, probe, 0.0010f, 0.0015f, side ? &done.off[0].off : nullptr);  // (the left's about the right's too: the two alike where they can be)
            float deepest;
            way = fingerfit::FitWay(grip, r.off, probe, own, deepest);
        } else if (mode == "rods") {
            const auto distance = [&](const float* p) {
                float d;
                return shape.At(p, d) ? d : 1.0f;
            };
            const auto began = std::chrono::steady_clock::now();
            r = fingerfit::FitRods(grip, side == 1, distance);
            float past = 0.0f;
            way = fingerfit::RodWay(grip, side == 1, r.off, fingeroff::kRows, g.count, distance, past);
            Tell(said, "%s: %s (%.1f mm past what it may on its way), found in %.1f ms\n", g.shape, r.good && past <= fingerfit::kWayPast ? "taken" : "NOT TAKEN, the finger stays on the trigger", 1000 * past,
                 std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count());
        } else if (const fingeroff::Row* row = fingeroff::Find(g.count)) {
            way = side ? row->left : row->right;
            r.off = way.off;
        } else if (fingeroff::Stays(g.count)) {
            Tell(said, "%s: the game's own finger, always (src/fingeroff.h kStays)\n", g.shape);
            return 0;
        } else {
            Tell(said, "%s: no row in src/fingeroff.h\n", g.shape);
            return 1;
        }
        float bones[kRightBones][12], off[4][3], bent[2], on[2];
        std::memcpy(bones, grip, sizeof(bones));
        fingerpose::RightIndexTable(bones, r.off);
        float first;
        probe(bones, first, r.pad);
        r.clear = std::min(first + slack, r.pad);
        fingerfit::Line(bones, off);
        fingerfit::Bent(off, bent);
        fingerfit::Bent(line, on);
        const float d[3] = {off[3][0] - off[1][0], off[3][1] - off[1][1], off[3][2] - off[1][2]};
        const float along = std::acos(std::clamp(d[2] / std::sqrt(Dot(d, d)), -1.0f, 1.0f)) * 57.29578f;
        tip = (off[2][1] + off[3][1]) / 2 - (line[2][1] + line[3][1]) / 2;
        // On the way: every twentieth, with the pull at nothing.
        float worst = 1.0f, over = 0.0f;
        int worstAt = 0;
        for (int step = 1; step < 20; ++step) {
            float a, l;
            std::memcpy(bones, grip, sizeof(bones));
            fingerpose::RightIndexTable(bones, fingerpose::At(way, step / 20.0f, 0.0f));
            probe(bones, a, l);
            a = std::min(a + slack, l);
            worst = std::min(worst, a);
            if (const float past = fingerfit::Allowed(own, step / 20.0f) - a; past > over)
                over = past, worstAt = step * 5;
        }
        const bool deep = r.clear < -kDeep - 0.0002f || first < std::min(ownFirst, -kDeep) - 0.0002f, deepWay = over > 0.002f;
        const bool firstIn = first < -kDeep - 0.0002f, crooked = !fingerfit::Straight(r.off, bent);
        done.first[side] = first;
        bad += deep || deepWay || crooked ? 1 : 0;
        done.off[side] = way;
        done.fitted[side] = r.clear >= -kDeep - 0.0002f && along < 25.0f && !crooked;
        Tell(said, "%-9s %-5s off {%6.1f %6.1f %6.1f} swing %5.1f | its first bone %5.1f mm from the gun (on the trigger %5.1f), its last two %5.1f | %4.1f deg off the bore, %5.1f mm up | joints %.0f %.0f -> %.0f %.0f | on the "
            "trigger %5.1f | on the way %5.1f (%.1f more than it may, at %d%%)%s%s%s%s\n",
            g.shape, hand, r.off.bend[0], r.off.bend[1], r.off.bend[2], r.off.swing, 1000 * first, 1000 * ownFirst, 1000 * r.pad, along, 1000 * tip, on[0], on[1], bent[0], bent[1], 1000 * own,
            1000 * worst, 1000 * over, worstAt, deep ? "  DEEP" : "", deepWay ? "  DEEP ON THE WAY" : "", crooked ? "  CROOKED" : "", firstIn ? "  (the first bone in it, as the game's grip has it)" : "");
        for (const Arms& a : g_arms) {
            const Probe its{a.skin, shape, points, side ? -1.0f : 1.0f};
            float on1, on2, off1, off2;
            std::memcpy(bones, grip, sizeof(bones));
            fingerpose::RightIndexTable(bones, r.off);
            its(grip, on1, on2), its(bones, off1, off2);
            Tell(said, "          with the %s arms: its first bone %5.1f mm (on the trigger %5.1f), its last two %5.1f\n", a.name, 1000 * off1, 1000 * on1, 1000 * off2);
        }
    }
    row = done;
    if (mode == "rods")
        return bad;
    // The pictures.
    constexpr int kColumns = 4;
    const float centre[3] = {0.0f, line[1][1] - 0.012f, line[1][2] - 0.02f}, scale = kTile / 0.20f;
    const auto picture = [&](Image& img, int row, const Hand& l, const Hand& rt, int side, float share) {
        float table[kRightBones][12], leftTable[kBones][12];
        const Off by = fingerpose::At(done.off[side], share, 0.0f);
        std::memcpy(table, grip, sizeof(table));
        std::vector<float> placed;
        if (side) {
            handpose::RightToLeft(table, leftTable);
            fingerpose::LeftIndexTable(leftTable, by);
            placed = Place(l, leftTable);
        } else {
            fingerpose::RightIndexTable(table, by);
            placed = Place(rt, table);
        }
        const float toward = side ? 1.0f : -1.0f;  // (the hand's own side: the left's +x)
        const View views[kColumns] = {MakeView(-1, 0, 0, 0, 1, 0), MakeView(1, 0, 0, 0, 1, 0), MakeView(0, 1, 0, 0, 0, 1), MakeView(-0.55f * toward, -0.45f, 0.7f, 0, 1, 0)};
        for (int c = 0; c < kColumns; ++c) {
            const int x = c * kTile, y = row * kTile;
            DrawGun(img, x, y, views[c], centre, scale, gun, g.frameBone);
            DrawHand(img, x, y, views[c], centre, scale, side ? l : rt, placed);
        }
    };
    const auto save = [&](Image& img, const char* more) {
        for (int y = 0; y < img.h; ++y)
            for (int x = 0; x < img.w; ++x)
                if ((x % kTile == 0 && x) || (y % kTile == 0 && y))
                    for (int k = 0; k < 3; ++k)
                        img.rgb[(static_cast<size_t>(y) * img.w + x) * 3 + k] = 0.35f;
        img.Save((outDir + "\\fingers_" + g.shape + more + ".bmp").c_str());
    };
    const float shares[3] = {0.0f, 0.5f, 1.0f};
    Image img(kTile * kColumns, kTile * 6);
    for (int side = 0; side < 2; ++side)
        for (int s = 0; s < 3; ++s)
            picture(img, side * 3 + s, left, right, side, shares[s]);
    save(img, "");
    if (!g_arms.empty()) {
        Image arms(kTile * kColumns, kTile * 2 * static_cast<int>(g_arms.size()));
        for (size_t a = 0; a < g_arms.size(); ++a)
            for (int side = 0; side < 2; ++side)
                picture(arms, static_cast<int>(a) * 2 + side, g_arms[a].left, g_arms[a].right, side, 1.0f);
        save(arms, "_arms");
    }
    return bad;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: fingerofftool <build folder> <out folder> [table|rods] [shape ...]\n");
        return 1;
    }
    const std::string dir = argv[1], outDir = argv[2];
    std::vector<std::string> only(argv + 3, argv + argc);
    std::string mode;
    if (!only.empty() && (only[0] == "table" || only[0] == "rods"))
        mode = only[0], only.erase(only.begin());
    std::error_code made;
    std::filesystem::create_directories(outDir, made);
    Hand left, right;
    std::string why;
    if (!LoadGloves(dir, left, right, why)) {
        std::fprintf(stderr, "%s\n", why.c_str());
        return 1;
    }
    LoadArms(dir);
    const Skin skin = MakeSkin(right);
    Say("The trigger finger off the trigger (tools/fingerofftool.cpp%s%s). The index: %zu points of skin; half its thickness (mm, thickest round it) bone by bone along it:", mode.empty() ? "" : ", ",
        mode.c_str(), skin.points.size());
    for (int j = 0; j < 3; ++j) {
        Say(" |");
        for (int a = 0; a < Skin::kAlongBins; a += 2)
            Say(" %.1f-%.1f (%.0f %.0f)", 1000.0f * *std::min_element(skin.radius[j][a], skin.radius[j][a] + Skin::kRound), 1000.0f * *std::max_element(skin.radius[j][a], skin.radius[j][a] + Skin::kRound),
                1000.0f * skin.middle[j][a][0], 1000.0f * skin.middle[j][a][1]);
        Say(" (%.0f long)", 1000.0f * skin.length[j]);
    }
    Say("\nmm from the gun: - in it. On the trigger: the game's own hand there.\n");
    std::vector<Gun> guns(std::begin(kGuns), std::end(kGuns));
    guns.insert(guns.end(), std::begin(kMore), std::end(kMore));
    guns.erase(std::remove_if(guns.begin(), guns.end(), [&](const Gun& g) { return !only.empty() && std::find(only.begin(), only.end(), g.shape) == only.end(); }), guns.end());
    // Four at a time, said in their order.
    std::vector<std::string> said(guns.size());
    std::vector<int> found(guns.size(), 0);
    std::vector<Done> rows(guns.size());
    std::atomic<size_t> next{0};
    std::vector<std::thread> threads;
    for (int k = 0; k < 4; ++k)
        threads.emplace_back([&] {
            for (size_t i; (i = next++) < guns.size();)
                found[i] = DoGun(said[i], dir, outDir, guns[i], left, right, skin, mode, rows[i]);
        });
    for (std::thread& t : threads)
        t.join();
    int bad = 0;
    for (size_t i = 0; i < guns.size(); ++i)
        Say("%s", said[i].c_str()), bad += found[i];
    std::string in;
    for (const Done& d : rows)
        for (int side = 0; d.shape && side < 2; ++side)
            if (d.first[side] < -kDeep - 0.0002f)
                Tell(in, "%s%s %s %.1f", in.empty() ? "" : ", ", d.shape, side ? "left" : "right", -1000 * d.first[side]);
    Say("The first bone stays deeper than %.1f mm off the trigger, less deep than the game's own grip has it (mm): %s\n", 1000 * kDeep, in.empty() ? "none" : in.c_str());
    Say("%zu guns, %d hands or guns not as they should be\n", rows.size(), bad);
    if (mode == "table") {
        FILE* f = nullptr;
        if (!fopen_s(&f, (outDir + "\\fingeroff_rows.txt").c_str(), "wb") && f) {
            for (const Done& d : rows)
                if (d.shape)
            {
                std::fprintf(f, "    {%u,  // %s%s\n", d.count, d.shape, d.fitted[0] && d.fitted[1] ? "" : " (NOT FITTED)");
                for (int side = 0; side < 2; ++side) {
                    const Off* o[3] = {&d.off[side].off, &d.off[side].first, &d.off[side].after};
                    std::fprintf(f, "     {");
                    for (int k = 0; k < 3; ++k)
                        std::fprintf(f, "{{%.1ff, %.1ff, %.1ff}, %.1ff}%s", o[k]->bend[0], o[k]->bend[1], o[k]->bend[2], o[k]->swing, k < 2 ? ", " : side ? "}},\n" : "},\n");
                }
            }
            fclose(f);
        }
    }
    FILE* f = nullptr;
    if (!fopen_s(&f, (outDir + "\\fingerofftool" + (mode.empty() ? "" : "_" + mode) + ".txt").c_str(), "wb") && f) {
        fwrite(g_report.data(), 1, g_report.size(), f);
        fclose(f);
    }
    return bad;
}
