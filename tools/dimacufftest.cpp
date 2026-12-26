// Dima's cuffs kept on his forearms (src/dimacuff.h, weapon.txt "cuffclose 1") without the game, on his own mesh (build\gamemesh\arms1p_rus_mesh: gamesounds
// --mesh; SKIP without it). PASS, FAIL or SKIP with the numbers; the exit code is the number failed.
//   c1  the tables: every number a vertex of its draw, in order, once; the palette entries its draw's, the weights 255 together; the draw's strides and counts
//   c2  the rule: each one's share on the hand is the mesh's own times what the rule leaves (within 1.5 of 255), only a cuff's vertex (never the wrist's skin or a strap on
//       the forearm, all or mostly the forearm's), all of its bones that side's
//   c3  no seam: the same place on the mesh has the same share on the hand, within each draw and between the colour and its depth passes; every place of the colour's in one of them
//   c4  the wrist bent (70 degrees each way across, 40 each way to the sides): how far the cuff's edge goes off where it lies on the forearm: today and with
//       the word; no edge of the cuff's triangles stretched past twice its length
//   c5  the wrist straight: not a vertex moved (every bone in one frame)
//   c6  the wiring in src\skin.cpp: worn only through the word, round his draw alone

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/dimacuff.h"
#include "dimaview.h"

namespace {

using dimaview::Section;
int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
std::string Above() {
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self, n < MAX_PATH ? n : 0);
    for (int i = 0; i < 2; ++i)
        dir.resize(std::min(dir.find_last_of("\\/"), dir.size()));
    return dir + "\\";
}

constexpr int kDraws[3] = {dimaarms::kGloves, dimacuff::kBodyDepthDraw, dimacuff::kHandsDepthDraw};
Section g_draw[3];
bool LoadMesh() {
    for (const std::string& folder : {Above() + "build\\gamemesh\\arms1p_rus_mesh", std::string("build\\gamemesh\\arms1p_rus_mesh")}) {
        bool all = true;
        for (int d = 0; d < 3 && all; ++d)
            all = dimaview::Load(folder, dimaarms::kDraws[kDraws[d]].count, dimaarms::kDraws[kDraws[d]].start, g_draw[d]);
        if (all)
            return true;
    }
    return false;
}

bool Forearms(int bone) { return (bone >= 47 && bone <= 49) || (bone >= 120 && bone <= 122); }
constexpr float kWrist[3] = {0.5089f, 1.1207f, 0.1609f}, kElbow[3] = {0.3728f, 1.2601f, -0.0125f};
// How far a place is past the wrist's joint toward the hand, along the forearm (m); side: 1 the left arm (x over 0), -1 the right.
float Along(const float* p, float side) {
    float a[3] = {(kWrist[0] - kElbow[0]) * side, kWrist[1] - kElbow[1], kWrist[2] - kElbow[2]};
    const float l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    return ((p[0] - kWrist[0] * side) * a[0] + (p[1] - kWrist[1]) * a[1] + (p[2] - kWrist[2]) * a[2]) / l;
}
float OnHand(const Section& s, const uint8_t* bone, const uint8_t* weight) {
    float h = 0;
    for (int k = 0; k < 4; ++k)
        if (weight[k] && !Forearms(s.skeleton[bone[k]]))
            h += weight[k] / 255.0f;
    return h;
}
std::array<int, 3> Key(const float* p) {
    return {static_cast<int>(std::lround(p[0] * 1e4f)), static_cast<int>(std::lround(p[1] * 1e4f)), static_cast<int>(std::lround(p[2] * 1e4f))};
}
Section Patched(int d) {
    Section s = g_draw[d];
    const dimacuff::Patch p = dimacuff::For(kDraws[d]);
    for (int i = 0; i < p.count; ++i) {
        std::memcpy(s.v[p.v[i].at].bone, p.v[i].bone, 4);
        std::memcpy(s.v[p.v[i].at].weight, p.v[i].weight, 4);
    }
    return s;
}
// The forearms' bones where they are, the hand's turned about the wrist's joint.
std::vector<float> Bent(const Section& s, const float axis[3], float degrees) {
    std::vector<float> p(s.skeleton.size() * 12, 0.0f);
    for (size_t b = 0; b < s.skeleton.size(); ++b) {
        float* m = &p[b * 12];
        m[0] = m[5] = m[10] = 1.0f;
        const int bone = s.skeleton[b];
        const bool left = bone >= 50 && bone <= 74, right = bone >= 123 && bone <= 147;
        if (!left && !right)
            continue;
        const float side = left ? 1.0f : -1.0f, x = axis[0] * side, y = axis[1], z = axis[2];
        const float c = std::cos(degrees * 0.0174533f), n = std::sin(degrees * 0.0174533f), C = 1 - c;
        const float r[9] = {c + x * x * C, x * y * C - z * n, x * z * C + y * n, y * x * C + z * n, c + y * y * C, y * z * C - x * n, z * x * C - y * n, z * y * C + x * n, c + z * z * C};
        const float w[3] = {kWrist[0] * side, kWrist[1], kWrist[2]};
        for (int i = 0; i < 3; ++i) {
            m[i * 4 + 3] = w[i];
            for (int j = 0; j < 3; ++j)
                m[i * 4 + j] = r[i * 3 + j], m[i * 4 + 3] -= r[i * 3 + j] * w[j];
        }
    }
    return p;
}

void Tables() {
    bool ok = true;
    int counts[3] = {};
    for (int d = 0; d < 3; ++d) {
        const dimacuff::Patch p = dimacuff::For(kDraws[d]);
        counts[d] = p.count;
        ok = ok && p.count > 0 && p.stride == static_cast<uint32_t>(g_draw[d].stride) && p.vertices == g_draw[d].v.size();
        for (int i = 0; i < p.count; ++i) {
            int sum = 0;
            ok = ok && p.v[i].at < p.vertices && (i == 0 || p.v[i].at > p.v[i - 1].at) && g_draw[d].used[p.v[i].at];
            for (int k = 0; k < 4; ++k)
                sum += p.v[i].weight[k], ok = ok && p.v[i].bone[k] < g_draw[d].skeleton.size();
            ok = ok && sum == 255;
        }
    }
    for (int d = 0; d < dimaarms::kDrawCount; ++d)
        if (d != kDraws[0] && d != kDraws[1] && d != kDraws[2])
            ok = ok && dimacuff::For(d).count == 0;
    Report("c1", "the tables are his draws' vertices", ok, "%d in the gloves, %d and %d in their depth passes", counts[0], counts[1], counts[2]);
}
void Rule() {
    float worst = 0;
    int wrong = 0;
    for (int d = 0; d < 3; ++d) {
        const dimacuff::Patch p = dimacuff::For(kDraws[d]);
        for (int i = 0; i < p.count; ++i) {
            const dimaview::Vertex& v = g_draw[d].v[p.v[i].at];
            const float side = v.p[0] > 0 ? 1.0f : -1.0f, was = OnHand(g_draw[d], v.bone, v.weight), is = OnHand(g_draw[d], p.v[i].bone, p.v[i].weight);
            const float t = std::clamp((dimacuff::kFrom - Along(v.p, side)) / dimacuff::kOver, 0.0f, 1.0f);
            worst = std::max(worst, std::fabs(is - (was * (1 - t) + dimacuff::kLast * t)) * 255.0f);
            wrong += was < 0.6f || is > was + 0.005f;
            for (int k = 0; k < 4; ++k)
                wrong += p.v[i].weight[k] && (g_draw[d].skeleton[p.v[i].bone[k]] >= 117) != (side < 0);
        }
    }
    Report("c2", "each share is the rule's, on a cuff alone, that side's bones", worst <= 1.5f && wrong == 0, "the furthest %.2f of 255 off; %d wrong", worst, wrong);
}
void Seams() {
    std::map<std::array<int, 3>, std::pair<float, int>> at;
    float worst = 0;
    int only = 0, places = 0;
    for (int d = 0; d < 3; ++d) {
        const Section s = Patched(d);
        const dimacuff::Patch p = dimacuff::For(kDraws[d]);
        for (int i = 0; i < p.count; ++i) {
            const dimaview::Vertex& v = s.v[p.v[i].at];
            const float h = OnHand(s, v.bone, v.weight);
            auto [it, fresh] = at.try_emplace(Key(v.p), h, 0);
            worst = std::max(worst, std::fabs(it->second.first - h));
            it->second.second |= 1 << d;
        }
        // (A vertex of the draw at one of those places left out of the table has another share there: a seam.)
        for (size_t i = 0; i < s.v.size(); ++i)
            if (s.used[i])
                if (auto it = at.find(Key(s.v[i].p)); it != at.end() && OnHand(g_draw[d], g_draw[d].v[i].bone, g_draw[d].v[i].weight) >= 0.6f)
                    worst = std::max(worst, std::fabs(it->second.first - OnHand(s, s.v[i].bone, s.v[i].weight)));
    }
    for (const auto& [k, v] : at)
        ++places, only += !(v.second & 1) || !(v.second & 6);
    Report("c3", "no seam opens, the depth is the colour's", worst < 0.012f && only == 0, "%d places; the most two shares at one differ %.4f; in the colour or the depth alone %d", places, worst,
           only);
}
void Bend() {
    const float across[3] = {0.633f, -0.380f, -0.675f}, aside[3] = {-0.639f, -0.748f, -0.179f};
    const Section& was = g_draw[0];
    const Section is = Patched(0);
    const std::vector<float> rest = Bent(was, across, 0);
    std::vector<float> r, a, b;
    dimaview::Skin(was, rest.data(), r);
    float off[2] = {}, bestShare = 1.0f, stretch[2] = {}, straight = 0;
    for (int way = 0; way < 4; ++way) {
        const std::vector<float> pal = Bent(was, way < 2 ? across : aside, way < 2 ? (way ? -70.0f : 70.0f) : way == 2 ? 40.0f : -40.0f);
        dimaview::Skin(was, pal.data(), a);
        dimaview::Skin(is, pal.data(), b);
        float o[2] = {};
        const dimacuff::Patch p = dimacuff::For(dimaarms::kGloves);
        std::vector<uint8_t> in(was.v.size(), 0);
        for (int i = 0; i < p.count; ++i) {
            const int v = p.v[i].at;
            in[v] = 1;
            if (Along(was.v[v].p, was.v[v].p[0] > 0 ? 1.0f : -1.0f) > -0.028f)
                continue;
            for (int k = 0; k < 2; ++k) {
                const std::vector<float>& q = k ? b : a;
                o[k] = std::max(o[k], std::sqrt((q[v * 3] - r[v * 3]) * (q[v * 3] - r[v * 3]) + (q[v * 3 + 1] - r[v * 3 + 1]) * (q[v * 3 + 1] - r[v * 3 + 1]) +
                                                (q[v * 3 + 2] - r[v * 3 + 2]) * (q[v * 3 + 2] - r[v * 3 + 2])));
            }
        }
        off[0] = std::max(off[0], o[0]), off[1] = std::max(off[1], o[1]);
        bestShare = std::min(bestShare, 1.0f - o[1] / o[0]);
        for (size_t t = 0; t + 2 < was.index.size(); t += 3)
            for (int e = 0; e < 3; ++e) {
                const int i = was.index[t + e], j = was.index[t + (e + 1) % 3];
                if (!in[i] && !in[j])
                    continue;
                auto length = [&](const std::vector<float>& q) {
                    return std::sqrt((q[i * 3] - q[j * 3]) * (q[i * 3] - q[j * 3]) + (q[i * 3 + 1] - q[j * 3 + 1]) * (q[i * 3 + 1] - q[j * 3 + 1]) +
                                     (q[i * 3 + 2] - q[j * 3 + 2]) * (q[i * 3 + 2] - q[j * 3 + 2]));
                };
                if (const float l = length(r); l > 0.004f)
                    stretch[0] = std::max(stretch[0], length(a) / l), stretch[1] = std::max(stretch[1], length(b) / l);
            }
    }
    Report("c4", "the wrist bent hard: the cuff's edge stays by the forearm", off[1] < 0.016f && bestShare > 0.6f && stretch[1] < 2.0f,
           "off its place at most %.1f mm today, %.1f with the word (at least %.0f%% less each way); an edge stretched at most %.2f today, %.2f with it", off[0] * 1000, off[1] * 1000, bestShare * 100,
           stretch[0], stretch[1]);
    for (int d = 0; d < 3; ++d) {
        const std::vector<float> still = Bent(g_draw[d], across, 0);
        dimaview::Skin(g_draw[d], still.data(), a);
        dimaview::Skin(Patched(d), still.data(), b);
        for (size_t i = 0; i < a.size(); ++i)
            straight = std::max(straight, std::fabs(a[i] - b[i]));
    }
    Report("c5", "the wrist straight: nothing moves", straight < 1e-5f, "at most %.6f m", straight);
}
void Wiring() {
    std::string text;
    for (const std::string& path : {Above() + "src\\skin.cpp", std::string("src\\skin.cpp")}) {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            continue;
        std::stringstream s;
        s << f.rdbuf();
        text = s.str();
        break;
    }
    if (text.empty()) {
        std::printf("c6   SKIP  the wiring | no src\\skin.cpp\n");
        ++g_skipped;
        return;
    }
    const size_t from = text.find("bool DrawDimaArms("), worn = text.find("const dimacuff::Worn cuffs(smallwords::On(smallwords::kCuffClose), ctx, d, base,"),
                 drawn = text.find("DrawWithPalette(which, ctx, count, start, base, u.resource, t_dima.data()");
    const bool once = worn != std::string::npos && text.find("dimacuff::Worn", worn + 30) == std::string::npos;
    Report("c6", "worn through the word alone, round his own draw", from < worn && worn < drawn && drawn != std::string::npos && once, "at %zu, %zu, %zu", from, worn, drawn);
}

}  // namespace

int main() {
    if (LoadMesh()) {
        Tables();
        Rule();
        Seams();
        Bend();
    } else {
        std::printf("c1   SKIP  c1 to c5 | no build\\gamemesh\\arms1p_rus_mesh (gamesounds --mesh)\n");
        g_skipped += 5;
    }
    Wiring();
    std::printf("dimacufftest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
