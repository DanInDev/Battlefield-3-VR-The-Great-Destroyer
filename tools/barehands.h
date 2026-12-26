#pragma once
// Blackburn's bare hands on a gun, offline: their mesh as the train's arms draw it (build\mesh_18108_16053_*: 18108 indices from 16053, vertices 48 bytes from 180096),
// each bone under the gloves' number (src/barehold.h's kBareGlove), placed by a gloves' palette and measured against a gun's shape (src/gunshape.cpp:
// tools/gunshape.exe's field, metres to its surface, negative inside). Header only, reads only (tools/trainpistoltest.cpp).

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "../src/barehold.h"
#include "../src/gunshape.h"
#include "../src/handpose.h"
#include "streetrec.h"

namespace barehands {

constexpr unsigned kCount = 18108, kStart = 16053, kVertices = 180096, kStride = 48;

struct Hand {
    struct Vertex {
        float p[3];
        int bone[4];  // the gloves' (0-22 the left's, 23-44 the right's), -1 none
        float weight[4];
        int main;
    };
    std::vector<Vertex> vertices;
    std::vector<int> triangles;  // three places in vertices each
};

// Both hands (0 the left): every vertex of the draw whose bones are all one hand's. False without the dump.
inline bool Load(const std::string& build, Hand hands[2]) {
    const std::string stem = build + "\\mesh_18108_16053_";
    const std::string ib = streetrec::ReadFile(stem + "ib.bin"), vb = streetrec::ReadFile(stem + "vb0.bin");
    if (ib.size() < (kStart + kCount) * 2u || vb.size() <= kVertices)
        return false;
    std::vector<char> seen(65536, 0);
    std::vector<int> place(65536, -1);  // (a vertex's in its hand: twice its place, one more on the right's)
    for (unsigned i = kStart; i < kStart + kCount; ++i) {
        uint16_t v;
        std::memcpy(&v, ib.data() + i * 2, 2);
        const size_t at = kVertices + static_cast<size_t>(v) * kStride;
        if (seen[v] || at + 16 > vb.size())
            continue;
        seen[v] = 1;
        uint16_t half[3];
        std::memcpy(half, vb.data() + at, 6);
        Hand::Vertex x{};
        for (int k = 0; k < 3; ++k)
            x.p[k] = streetrec::Half(half[k]);
        float sum = 0.0f, most = 0.0f;
        bool left = true, right = true;
        for (int s = 0; s < 4; ++s) {
            const int bone = static_cast<uint8_t>(vb[at + 8 + s]);
            const float w = static_cast<uint8_t>(vb[at + 12 + s]);
            x.bone[s] = w > 0.0f && bone < barehold::kBareBones ? barehold::kBareGlove[bone] : -1;
            x.weight[s] = w;
            if (w <= 0.0f)
                continue;
            sum += w;
            left = left && x.bone[s] >= 0 && x.bone[s] < handpose::kRightFirst;
            right = right && x.bone[s] >= handpose::kRightFirst;
            if (w > most)
                most = w, x.main = x.bone[s];
        }
        if (sum <= 0.0f || left == right)
            continue;
        for (float& w : x.weight)
            w /= sum;
        place[v] = static_cast<int>(hands[right ? 1 : 0].vertices.size()) * 2 + (right ? 1 : 0);
        hands[right ? 1 : 0].vertices.push_back(x);
    }
    for (unsigned i = kStart; i + 2 < kStart + kCount; i += 3) {
        uint16_t v[3];
        std::memcpy(v, ib.data() + i * 2, 6);
        const int a = place[v[0]], b = place[v[1]], c = place[v[2]];
        if (a < 0 || b < 0 || c < 0 || ((a ^ b) & 1) || ((a ^ c) & 1))
            continue;
        for (int k : {a, b, c})
            hands[a & 1].triangles.push_back(k / 2);
    }
    return !hands[0].vertices.empty() && !hands[1].vertices.empty();
}

// Its finger (0 the thumb ... 4 the little finger, -1 the palm and wrist) and how many joints lie between that bone and the palm, by a gloves' bone.
inline int FingerOf(int bone) { return handpose::kRightFinger[(bone >= handpose::kRightFirst ? bone : handpose::kRightOfLeft[bone]) - handpose::kRightFirst]; }
inline int DepthOf(int bone) { return handpose::kRightDepth[(bone >= handpose::kRightFirst ? bone : handpose::kRightOfLeft[bone]) - handpose::kRightFirst]; }

// How deep each part of the hand is: table, that hand's bones (its own first at 0) onto the gun's frame.
struct Depth {
    float finger[5] = {1, 1, 1, 1, 1};     // past its first joint: the least distance (m, negative inside)
    float part[5][4] = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}};  // each by its bone's depth
    float palm = 1.0f;                     // the palm, the wrist and each finger's root
    float tip[2][3] = {};                  // the middle of the thumb's last part, and of the index's
    float at[6][3] = {};                   // where each finger's deepest is, then the palm's
};
inline void Skin(const Hand::Vertex& v, int first, const float (*table)[12], float p[3]) {
    p[0] = p[1] = p[2] = 0.0f;
    for (int s = 0; s < 4; ++s) {
        if (v.bone[s] < 0 || v.weight[s] <= 0.0f)
            continue;
        float q[3];
        streetrec::Apply(table[v.bone[s] - first], v.p, q);
        for (int k = 0; k < 3; ++k)
            p[k] += v.weight[s] * q[k];
    }
}

// A placed hand as a thing another hand may stand in: how far a point is from it, by its nearest vertex and the way that faces (negative inside it).
class Solid {
public:
    void Make(const Hand& hand, int side, const float (*table)[12]) {
        const size_t n = hand.vertices.size();
        at_.assign(n * 3, 0.0f), way_.assign(n * 3, 0.0f), cells_.assign(kSide * kSide * kSide, {});
        for (size_t i = 0; i < n; ++i)
            Skin(hand.vertices[i], side == 1 ? handpose::kRightFirst : 0, table, &at_[i * 3]);
        for (size_t t = 0; t + 2 < hand.triangles.size(); t += 3) {
            const float *a = &at_[hand.triangles[t] * 3], *b = &at_[hand.triangles[t + 1] * 3], *c = &at_[hand.triangles[t + 2] * 3];
            const float u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
            const float m[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
            for (int k = 0; k < 3; ++k)
                for (int j = 0; j < 3; ++j)
                    way_[hand.triangles[t + k] * 3 + j] += m[j];
        }
        float middle[3] = {}, out = 0.0f;  // (which way its triangles wind: away from its middle)
        for (size_t i = 0; i < n * 3; ++i)
            middle[i % 3] += at_[i] / static_cast<float>(n);
        for (size_t i = 0; i < n * 3; ++i)
            out += (at_[i] - middle[i % 3]) * way_[i];
        for (size_t i = 0; i < n; ++i) {
            float* w = &way_[i * 3];
            const float l = std::sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) * (out < 0.0f ? -1.0f : 1.0f);
            for (int k = 0; k < 3; ++k)
                w[k] = l != 0.0f ? w[k] / l : 0.0f;
            int c[3];
            if (Cell(&at_[i * 3], c))
                cells_[(c[0] * kSide + c[1]) * kSide + c[2]].push_back(static_cast<int>(i));
        }
    }
    float Distance(const float p[3]) const {
        int c[3];
        if (!Cell(p, c))
            return 1.0f;
        float best = 1.0f;
        int which = -1;
        for (int x = c[0] - 1; x <= c[0] + 1; ++x)
            for (int y = c[1] - 1; y <= c[1] + 1; ++y)
                for (int z = c[2] - 1; z <= c[2] + 1; ++z) {
                    if (x < 0 || y < 0 || z < 0 || x >= kSide || y >= kSide || z >= kSide)
                        continue;
                    for (int i : cells_[(x * kSide + y) * kSide + z]) {
                        const float d[3] = {p[0] - at_[i * 3], p[1] - at_[i * 3 + 1], p[2] - at_[i * 3 + 2]};
                        const float l = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
                        if (l < best)
                            best = l, which = i;
                    }
                }
        if (which < 0)
            return 1.0f;
        const float *q = &at_[which * 3], *w = &way_[which * 3];
        return (p[0] - q[0]) * w[0] + (p[1] - q[1]) * w[1] + (p[2] - q[2]) * w[2] < 0.0f ? -std::sqrt(best) : std::sqrt(best);
    }

private:
    static constexpr int kSide = 32;         // cells of 12 mm, 38 cm of them about the gun's frame
    static bool Cell(const float p[3], int c[3]) {
        for (int k = 0; k < 3; ++k) {
            c[k] = static_cast<int>(std::floor(p[k] / 0.012f)) + kSide / 2;
            if (c[k] < 0 || c[k] >= kSide)
                return false;
        }
        return true;
    }
    std::vector<float> at_, way_;
    std::vector<std::vector<int>> cells_;
};
inline float DepthIn(const Solid& other, const Hand& hand, int side, const float (*table)[12], int only = -1) {
    float least = 1.0f;
    for (const Hand::Vertex& v : hand.vertices) {
        const int finger = FingerOf(v.main);
        if (only >= 0 && finger != only)
            continue;
        float p[3];
        Skin(v, side == 1 ? handpose::kRightFirst : 0, table, p);
        const float d = other.Distance(p);
        least = d < least ? d : least;
    }
    return least;
}

inline Depth Measure(const Hand& hand, int side, const float (*table)[12], int only = -1) {
    Depth d;
    const int first = side == 1 ? handpose::kRightFirst : 0;
    int tips[2] = {};
    for (const Hand::Vertex& v : hand.vertices) {
        const int finger = FingerOf(v.main), depth = finger < 0 ? 0 : DepthOf(v.main);
        if (only >= 0 && finger != only)
            continue;
        float p[3], away;
        Skin(v, first, table, p);
        if ((finger == 0 || finger == 1) && depth == 3) {
            for (int k = 0; k < 3; ++k)
                d.tip[finger][k] += p[k];
            ++tips[finger];
        }
        if (!gunshape::Distance(p, away))
            continue;
        if (finger >= 0 && away < d.part[finger][depth & 3])
            d.part[finger][depth & 3] = away;
        float& least = finger >= 0 && depth >= 1 ? d.finger[finger] : d.palm;
        if (away < least) {
            least = away;
            std::memcpy(d.at[finger >= 0 && depth >= 1 ? finger : 5], p, sizeof(p));
        }
    }
    for (int f = 0; f < 2; ++f)
        for (float& t : d.tip[f])
            t /= static_cast<float>(tips[f] ? tips[f] : 1);
    return d;
}

}  // namespace barehands
