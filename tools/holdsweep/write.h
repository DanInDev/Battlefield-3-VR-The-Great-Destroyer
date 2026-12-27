#pragma once
// What's written: the header (src/magposes' own format) and the pictures beside it.
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#include "check.h"
#include "draw.h"
#include "gun.h"
#include "hand.h"

struct Table {
    float hold[12], place[12], whole[handpose::kBones][12];
};

// magfit's own numbers for the header's first line: each of its sets' nearest vertex to the part (and the gun, both), mm, negative in.
inline void FirstLine(const Gun& g, const HandMesh& h, const float (*bones)[12], const float* place, bool both, float* gaps) {
    for (int k = 0; k < 16; ++k)
        gaps[k] = 50.0f;
    std::vector<float> at;
    PoseAll(h, bones, place, at);
    std::vector<float> d(h.v.size(), 0.05f);
    ParallelFor(h.v.size(), [&](size_t i) {
        if (!h.fits[i])
            return;
        for (int w = 0; w < 3; ++w) {
            if (!g.bare[w].Count() || (w && !both))
                continue;
            const float* q = &at[i * 3];
            const bool in = g.surf[w].In(q, 0.0002f);
            const float n = g.bare[w].Nearest(q, in ? 0.2f : 0.05f);
            d[i] = std::min(d[i], in ? -n : n);
        }
    });
    for (size_t i = 0; i < h.v.size(); ++i)
        if (h.fits[i])
            gaps[h.fits[i] - 1] = std::min(gaps[h.fits[i] - 1], d[i] * 1000.0f);
}

inline std::vector<std::string> Wrapped(const std::string& text, size_t width) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string line;
    for (std::string w; in >> w;) {
        if (!line.empty() && line.size() + 1 + w.size() > width)
            out.push_back(line), line.clear();
        line += (line.empty() ? "" : " ") + w;
    }
    if (!line.empty())
        out.push_back(line);
    return out;
}

inline bool WriteTable(const std::string& file, const std::string& holdName, const std::string& fingersName, const std::string& first, const std::string& note, const float* hold,
                       const float (*bones)[12]) {
    FILE* f = nullptr;
    if (fopen_s(&f, file.c_str(), "wb") || !f)
        return false;
    std::fprintf(f, "%s\r\n", first.c_str());
    for (const std::string& line : Wrapped(note, 150))
        std::fprintf(f, "// %s\r\n", line.c_str());
    std::fprintf(f, "inline constexpr float %s[12] = {", holdName.c_str());
    for (int k = 0; k < 12; ++k)
        std::fprintf(f, "%.5ff%s", hold[k], k == 11 ? "};\r\n" : ", ");
    std::fprintf(f, "inline constexpr float %s[handpose::kBones][12] = {\r\n", fingersName.c_str());
    for (int b = 0; b < handpose::kBones; ++b) {
        std::fprintf(f, "    {");
        for (int k = 0; k < 12; ++k)
            std::fprintf(f, "%.5ff%s", bones[b][k], k == 11 ? "},\r\n" : ", ");
    }
    std::fprintf(f, "};\r\n");
    std::fclose(f);
    return true;
}

// The middle of the hand's box, its cuff and sleeve left out (some tables' own forearm bones draw those half a metre long; the mod solves the forearm itself, armik.h).
inline void HandMiddle(const Surface& hand, float* mid) {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (size_t t = 0; t < hand.Count(); ++t)
        if (hand.label[t] != 21)
            for (int k = 0; k < 9; ++k)
                lo[k % 3] = std::min(lo[k % 3], hand.Tri(static_cast<int>(t))[k]), hi[k % 3] = std::max(hi[k % 3], hand.Tri(static_cast<int>(t))[k]);
    for (int i = 0; i < 3; ++i)
        mid[i] = 0.5f * (lo[i] + hi[i]);
}

// The pictures of a table: the six views (each hand, at at=), and the cuts through its closest contacts (or cut=).
inline void Pictures(const Gun& g, const std::vector<const HandMesh*>& hands, const Table& t, const std::vector<Pose>& poses, const Checked& c, bool right, float mirror, const Words& w,
                     const std::string& base, const std::string& title) {
    std::vector<size_t> at;
    for (const std::string& one : SplitAt(w.Get("at", "first"), ','))
        for (size_t i = 0; i < poses.size(); ++i)
            if (poses[i].name == one || (one == "first" && i == 0) || (one == "last" && i + 1 == poses.size())) {
                at.push_back(i);
                break;
            }
    if (at.empty())
        at.push_back(0);
    for (size_t h = 0; h < hands.size(); ++h)
        for (size_t k = 0; k < at.size(); ++k)
            for (int side = 0; side < (right ? 2 : 1); ++side) {  // picshands=marine-L,dima-R,...: whose; all: every one
                if (!poses[at[k]].Of(side) || !hands[h]->Of(side))
                    continue;
                const std::string whose = w.Get("picshands", w.Get("side") == "right" ? "marine-R" : "marine-L");
                if (whose != "all" && whose.find(hands[h]->name) == std::string::npos)
                    continue;
                Scene s;
                MakeScene(g, *hands[h], t.whole, t.place, poses[at[k]], side, mirror, s);
                float mid[3];
                const std::vector<float> n = Numbers(w.Get("centre"));
                if (n.size() == 3)
                    std::memcpy(mid, n.data(), 12);
                else
                    HandMiddle(s.handOn, mid);
                const std::string name = hands[h]->name + (side ? "_right" : "") + (at.size() > 1 ? "_" + poses[at[k]].name : "");
                SaveViews(s, mid, w.Num("span", 0.26f), 520, title + ", " + hands[h]->name + (side ? ", the right hand" : "") + ", " + poses[at[k]].name, base + "_" + name + ".bmp");
            }
    // The cuts: the deepest places, one for each part of a finger and what it's nearest to.
    std::vector<Spot> cuts;
    const std::vector<std::string> asked = w.All("cut");
    if (asked.empty())
        for (const Spot& s : c.spots) {
            bool seen = false;
            for (const Spot& e : cuts)
                seen = seen || (FingerOfSet(e.set) == FingerOfSet(s.set) && e.what == s.what && e.label == s.label && (FingerOfSet(s.set) < 0 || std::abs(e.set - s.set) <= 1)) ||
                       std::hypot(std::hypot(e.at[0] - s.at[0], e.at[1] - s.at[1]), e.at[2] - s.at[2]) < 0.006f;
            if (!seen && s.d > 0.0002f && cuts.size() < static_cast<size_t>(w.Num("cuts", 6)))
                cuts.push_back(s);
        }
    std::vector<Image> tiles;
    auto tile = [&](size_t hand, int pose, int side, int axis, const float* at3, float half, const std::string& caption) {
        Scene s;
        MakeScene(g, *hands[hand], t.whole, t.place, poses[static_cast<size_t>(pose)], side, mirror, s);
        tiles.push_back(CutOf(s, axis, at3, half, 520, caption));
    };
    for (const Spot& s : cuts) {
        PosedHand posed;
        BuildPosed(*hands[static_cast<size_t>(s.hand)], t.whole, t.place, posed);
        // Across the finger: the axis nearest its way there.
        float mids[kSets][3] = {}, count[kSets] = {};
        const HandMesh& m = *hands[static_cast<size_t>(s.hand)];
        for (size_t i = 0; i < m.v.size(); ++i) {
            const int set = m.setOf[i];
            for (int k = 0; k < 3; ++k)
                mids[set][k] += posed.at[i * 3 + static_cast<size_t>(k)];
            ++count[set];
        }
        for (int set = 0; set < kSets; ++set)
            for (float& x : mids[set])
                x /= std::max(count[set], 1.0f);
        float way[3] = {0, 0, 1};
        if (FingerOfSet(s.set) >= 0) {
            const int part = (s.set - 1) % 4, a = part == 0 ? s.set : s.set - 1, b = a + 1;
            Sub(mids[b], mids[a], way);
            meshdump::Normalize(way);
        }
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (std::fabs(way[k]) > std::fabs(way[axis]))
                axis = k;
        char words[160];
        std::snprintf(words, sizeof(words), "%s%s %s %s %s %.2f %s", m.name.c_str(), s.side ? " right" : "", kSetName[s.set], s.reverse ? "has in it" : "into", kWhat[s.what], s.d * 1000.0f,
                      poses[static_cast<size_t>(s.pose)].name.c_str());
        tile(static_cast<size_t>(s.hand), s.pose, s.side, axis, s.at, w.Num("half", 0.035f), words);
    }
    for (const std::string& one : asked) {  // cut=<axis>:<x> <y> <z> <half>[:<pose name>[:<hand>[:right]]]
        const std::vector<std::string> bits = SplitAt(one, ':');
        const std::vector<float> n = Numbers(bits.size() > 1 ? bits[1] : "");
        if (n.size() < 3)
            continue;
        int pose = 0;
        for (size_t i = 0; bits.size() > 2 && i < poses.size(); ++i)
            if (poses[i].name == bits[2])
                pose = static_cast<int>(i);
        const size_t hand = bits.size() > 3 && bits[3] == "dima" && hands.size() > 1 ? 1 : 0;
        tile(hand, pose, bits.size() > 4 ? 1 : 0, bits[0][0] - 'x', n.data(), n.size() > 3 ? n[3] : 0.035f, hands[hand]->name + (bits.size() > 4 ? " right " : " ") + poses[static_cast<size_t>(pose)].name);
    }
    auto save = [&](const std::string& name) {
        if (tiles.empty())
            return;
        const int per = 3, rows = (static_cast<int>(tiles.size()) + per - 1) / per, size = tiles[0].w;
        Image sheet((size + 8) * per, (size + 8) * rows);
        for (size_t i = 0; i < tiles.size(); ++i)
            sheet.Blit(tiles[i], static_cast<int>(i % per) * (size + 8), static_cast<int>(i / per) * (size + 8));
        sheet.Save(base + name);
        tiles.clear();
    };
    save("_cuts.bmp");
    for (const std::string& one : w.All("look")) {  // look=<round, 0 from behind, 90 from its right> <up, degrees>[ <span m>[ <x> <y> <z>]][:<pose name>[:<hand>[:right]]]
        const std::vector<std::string> bits = SplitAt(one, ':');
        const std::vector<float> n = Numbers(bits.empty() ? "" : bits[0]);
        if (n.size() < 2)
            continue;
        size_t pose = at[0];
        for (size_t i = 0; bits.size() > 1 && i < poses.size(); ++i)
            if (poses[i].name == bits[1])
                pose = i;
        const size_t hand = bits.size() > 2 && bits[2] == "dima" && hands.size() > 1 ? 1 : 0;
        Scene s;
        MakeScene(g, *hands[hand], t.whole, t.place, poses[pose], bits.size() > 3 ? 1 : 0, mirror, s);
        float mid[3], middle[3];
        HandMiddle(s.handOn, middle);
        for (int i = 0; i < 3; ++i)
            mid[i] = n.size() >= 6 ? n[3 + static_cast<size_t>(i)] : middle[i];
        const float a = n[0] * 0.01745329f, u = n[1] * 0.01745329f, fwd[3] = {-std::sin(a) * std::cos(u), std::sin(u), -std::cos(a) * std::cos(u)}, right0[3] = {-std::cos(a), 0.0f, std::sin(a)};
        float up[3];
        Cross3(fwd, right0, up);
        char words[96];
        std::snprintf(words, sizeof(words), "%s%s, %s, %g round, %g up", hands[hand]->name.c_str(), bits.size() > 3 ? " right" : "", poses[pose].name.c_str(), n[0], n[1]);
        tiles.push_back(ViewOf(s, right0, up, mid, n.size() > 2 ? n[2] : w.Num("span", 0.26f), 520, words));
    }
    save("_look.bmp");
}
