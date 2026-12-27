#pragma once
// Where the index goes off the trigger on a gun, found from the game's own right hand on its pistol grip and the gun's collision shape: straight along the
// gun's side, above the trigger guard where the gun lets it, resting on it, never in it. tools/fingerofftool.cpp fits every gun there's a recording of with the
// glove's own skin and writes src/fingeroff.h; a gun without a row there is fitted once in the game with the finger as three rounded rods (fingerfollow.cpp),
// the same search, a little further off the gun. The left hand's: the same hand mirrored, so the same search on the gun mirrored (the caller's distance).
// Pure: no game calls.

#include <cmath>
#include <cstring>

#include "fingerpose.h"

namespace fingerfit {

// A posed index's middle line on the gun: its knuckle, middle and last joint, its tip (metres, the gun's model space).
inline void Line(const float right[handpose::kRightBones][12], float out[4][3]) {
    float joints[5][4][3];
    handpose::RightJoints(joints);
    for (int j = 0; j < 4; ++j) {
        const int depth = j < 3 ? j + 1 : 3;
        for (int b = 0; b < handpose::kRightBones; ++b) {
            if (handpose::kRightFinger[b] != 1 || handpose::kRightDepth[b] != depth)
                continue;
            for (int i = 0; i < 3; ++i)
                out[j][i] = right[b][i * 4] * joints[1][j][0] + right[b][i * 4 + 1] * joints[1][j][1] + right[b][i * 4 + 2] * joints[1][j][2] + right[b][i * 4 + 3];
        }
    }
}

// How far the middle and last joints are bent in a pose (degrees; 0 straight), from the line's own corners.
inline void Bent(const float line[4][3], float out[2]) {
    for (int j = 0; j < 2; ++j) {
        float a[3], b[3], aa = 0, bb = 0, ab = 0;
        for (int i = 0; i < 3; ++i) {
            a[i] = line[j + 1][i] - line[j][i], b[i] = line[j + 2][i] - line[j + 1][i];
            aa += a[i] * a[i], bb += b[i] * b[i], ab += a[i] * b[i];
        }
        const float c = ab / std::sqrt(aa * bb + 1e-12f);
        out[j] = std::acos(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c) * 57.29578f;
    }
}

struct Result {
    fingerpose::Off off;
    float clear = 0.0f;    // the finger's nearest to the gun, all of it, its first bone's less Slack (metres, negative in it)
    float pad = 0.0f;      // ... its last two bones'
    float along = 90.0f;   // degrees its last two bones' line lies off the bore
    float above = 0.0f;    // metres its tip's middle is above where it was round the trigger
    float cost = 1e30f;
    float raw = 0.0f;      // its first bone's own nearest, Slack left out
    float bent[2] = {};    // its middle and last joint, degrees
    bool good = false;     // nothing past deepest, within 25 degrees of the bore, resting within 12 mm, and looking straight (Straight)
};

// Straight along the gun to look at: the knuckle not thrown back past kBack, neither joint left curled past kCurled (the M249's first fit had 55 back and
// 24 and 13 left: the finger out to the side of the fist and round again, as if broken).
constexpr float kBack = -31.0f, kCurled = 16.0f;
inline bool Straight(const fingerpose::Off& off, const float bent[2]) { return off.bend[0] >= kBack && bent[0] <= kCurled && bent[1] <= kCurled; }

// probe(bones, first, last): the least distance from the gun of the index's skin in that pose, of its first bone (past the knuckle's own half) and of its
// last two. deepest: how far in it may be (metres, 0.001: a glove's give is 0.0015), its first bone no further than the game's own grip has it already
// (Slack: that hand is the gun's own, pressed on it there); rest: how near its last bones should lie; from: a pose to look about as well (the other hand's).
inline float Slack(float ownFirst) { return ownFirst < -0.0015f ? -0.0015f - ownFirst : 0.0f; }

template <class Probe>
Result Fit(const float grip[handpose::kRightBones][12], Probe&& probe, float deepest, float rest, const fingerpose::Off* from = nullptr) {
    using fingerpose::Off;
    float gripLine[4][3], gripBent[2];
    Line(grip, gripLine);
    Bent(gripLine, gripBent);
    float ownFirst, ownLast;
    probe(grip, ownFirst, ownLast);
    const float slack = Slack(ownFirst);
    Result best;
    const auto judge = [&](const Off& off) {
        float bones[handpose::kRightBones][12], line[4][3], bent[2];
        std::memcpy(bones, grip, sizeof(bones));
        fingerpose::RightIndexTable(bones, off);
        Line(bones, line);
        Bent(line, bent);
        Result r;
        r.off = off;
        const float d[3] = {line[3][0] - line[1][0], line[3][1] - line[1][1], line[3][2] - line[1][2]};
        const float n = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + 1e-9f;
        r.along = std::acos(d[2] / n > 1.0f ? 1.0f : d[2] / n < -1.0f ? -1.0f : d[2] / n) * 57.29578f;
        r.above = (line[2][1] + line[3][1]) / 2 - (gripLine[2][1] + gripLine[3][1]) / 2;
        // What the hand can do and looks right: neither joint bent back past straight nor much curled, the knuckle neither.
        const float mid = gripBent[0] + off.bend[1], last = gripBent[1] + off.bend[2];
        float cost = 0.0f;
        const auto over = [](float v) { return v > 0.0f ? v : 0.0f; };
        cost += 4.0f * over(kBack + 1.0f - off.bend[0]);                    // (thrown back out of the fist)
        cost += 4.0f * (over(5.0f - mid) + over(3.0f - last));             // (bent back)
        cost += 0.35f * (over(mid - 12.0f) + over(last - 8.0f));           // (still curled)
        cost += 0.02f * (std::fabs(off.swing) + std::fabs(off.bend[0]));   // (no further from the game's own knuckle than it needs)
        cost += 3.0f * over(std::fabs(off.swing) - 28.0f);
        cost += 0.6f * over(r.along - 4.0f) + 1.5f * over(r.along - 12.0f);
        cost += 1.4f * over(14.0f - 1000.0f * r.above);                     // (out of the guard, along the frame above it)
        cost += 0.25f * over(1000.0f * r.above - 30.0f);
        float first;
        probe(bones, first, r.pad);
        r.raw = first, r.bent[0] = bent[0], r.bent[1] = bent[1];
        r.clear = r.pad < first + slack ? r.pad : first + slack;
        cost += 0.8f * over(1000.0f * (-0.0015f - first));                  // (its first bone out of the gun too as far as the knuckle can lift it)
        cost += 1.2f * over(1000.0f * (r.pad - rest));                      // (resting on the gun, not hovering by it)
        const float in = over(1000.0f * (-deepest - r.clear));
        cost += in > 0.0f ? 30.0f + 40.0f * in : 0.0f;
        r.cost = std::isfinite(cost) ? cost : 1e30f;
        if (r.cost < best.cost)
            best = r;
        return r.cost;
    };
    // The middle and last joints nearly straight, the knuckle and the swing all over; then each a little about the best, finer and finer.
    for (int m = 0; m < 3; ++m)
        for (float knuckle = -70.0f; knuckle <= 20.0f; knuckle += 5.0f)
            for (float swing = -20.0f; swing <= 28.0f; swing += 4.0f)
                judge({{knuckle, 8.0f + 8.0f * m - gripBent[0], 6.0f + 3.0f * m - gripBent[1]}, swing});
    const auto finer = [&] {
        for (float step = 4.0f; step > 0.2f; step *= 0.5f)
            for (int round = 0; round < 12; ++round) {
                const float was = best.cost;
                const Off at = best.off;
                for (int k = 0; k < 4; ++k)
                    for (float sign = -1.0f; sign <= 1.0f; sign += 2.0f) {
                        Off off = best.off;
                        (k < 3 ? off.bend[k] : off.swing) += sign * step;
                        judge(off);
                    }
                // (The knuckle and the swing together: along the gun's side.)
                for (float a = -1.0f; a <= 1.0f; a += 2.0f)
                    for (float b = -1.0f; b <= 1.0f; b += 2.0f)
                        judge({{at.bend[0] + a * step, at.bend[1], at.bend[2]}, at.swing + b * step});
                if (!(best.cost < was))
                    break;
            }
    };
    finer();
    if (from) {
        const Result own = best;
        best = {};
        judge(*from);
        finer();
        if (own.cost < best.cost)
            best = own;
    }
    best.good = best.clear >= -deepest - 0.0005f && best.along <= 25.0f && best.pad <= 0.012f && Straight(best.off, best.bent);
    return best;
}

// How deep the finger may be in the gun at a share of its way off the trigger: as the game's own grip has it at first (own, metres, negative), no more than
// a glove's give once it's out of the guard.
inline float Allowed(float own, float share) {
    constexpr float kGive = -0.0015f;
    const float t = share < 0.4f ? share / 0.4f : 1.0f;
    return own < kGive ? own + (kGive - own) * t : kGive;
}

// The way off the trigger to where it lies (off): the two points its curve is drawn towards, searched so that no part of the finger goes deeper into the
// gun on the way than Allowed (allowed: the game's own grip's depth, metres, negative) at any sixteenth of it, and the
// tip's way short. worst: the deepest it still goes.
template <class Probe>
fingerpose::Way FitWay(const float grip[handpose::kRightBones][12], const fingerpose::Off& off, Probe&& probe, float allowed, float& worst) {
    using fingerpose::Way;
    float ownFirst, ownLast;
    probe(grip, ownFirst, ownLast);
    const float slack = Slack(ownFirst);
    float bestDeep = -1.0f;
    const auto judge = [&](const Way& w, float limit, float& deepest) {
        float cost = 0.0f, tip[3] = {};
        deepest = 1.0f;
        for (int step = 0; step <= 16; ++step) {
            float bones[handpose::kRightBones][12], line[4][3];
            std::memcpy(bones, grip, sizeof(bones));
            fingerpose::RightIndexTable(bones, fingerpose::At(w, step / 16.0f, 0.0f));
            Line(bones, line);
            if (step) {
                float d = 0.0f;
                for (int i = 0; i < 3; ++i)
                    d += (line[3][i] - tip[i]) * (line[3][i] - tip[i]);
                cost += 0.04f * 1000.0f * std::sqrt(d) + 0.004f * 1e6f * d / 10.0f;  // (a short way, and an even one)
            }
            std::memcpy(tip, line[3], sizeof(tip));
            if (step == 0 || step == 16)
                continue;
            float all, last;
            probe(bones, all, last);
            all = last < all + slack ? last : all + slack;
            deepest = all < deepest ? all : deepest;
            if (const float most = Allowed(allowed, step / 16.0f); all < most)
                cost += 1000.0f * (most - all) * (1.0f + 200.0f * (most - all));
            if (cost > limit)
                return cost;
        }
        for (const fingerpose::Off* o : {&w.first, &w.after}) {
            const auto over = [](float v) { return v > 0.0f ? v : 0.0f; };
            cost += 0.3f * (over(-75.0f - o->bend[0]) + over(-85.0f - o->bend[1]) + over(-70.0f - o->bend[2]) + over(o->bend[0] - 25.0f) + over(o->bend[1] - 25.0f) + over(o->bend[2] - 25.0f));
            cost += 0.3f * over(std::fabs(o->swing) - 25.0f);
        }
        return cost;
    };
    Way best{off};
    float deepest, cost = judge(best, 1e30f, bestDeep);
    const auto at = [](Way& w, int k) -> float& {
        fingerpose::Off& o = k < 4 ? w.first : w.after;
        return k % 4 < 3 ? o.bend[k % 4] : o.swing;
    };
    // From a few starts, one number at a time, finer and finer.
    Way starts[18] = {best, {off, {{-30.0f, -5.0f, -5.0f}, 0.0f}, {{-60.0f, -45.0f, -40.0f}, 5.0f}}, {off, {{0.0f, -40.0f, -30.0f}, 0.0f}, {{-60.0f, -60.0f, -50.0f}, 5.0f}},
                           {off, {{-36.0f, -4.0f, 20.0f}, 6.0f}, {{-52.0f, 6.0f, -11.0f}, 7.0f}}, {off, {{-32.0f, 21.0f, -17.0f}, 0.0f}, {{-28.0f, -7.0f, -19.0f}, 10.0f}},
                           {off, {{-51.0f, 25.0f, -12.0f}, 1.5f}, {{-60.0f, 9.0f, -20.0f}, 5.0f}}};
    // (And a dozen thrown anywhere a finger can go: a guard close round it has only one way out.)
    unsigned seed = 1221;
    const auto any = [&](float low, float high) {
        seed = seed * 1103515245u + 12345u;
        return low + (high - low) * static_cast<float>(seed >> 16 & 0x7FFF) / 32767.0f;
    };
    for (int i = 6; i < 18; ++i) {
        starts[i] = {off};
        for (fingerpose::Off* o : {&starts[i].first, &starts[i].after})
            *o = {{any(-60.0f, 25.0f), any(-60.0f, 25.0f), any(-50.0f, 25.0f)}, any(-20.0f, 20.0f)};
    }
    for (const Way& start : starts) {
        Way mine = start;
        float mineDeep, mineCost = judge(mine, 1e30f, mineDeep);
        for (float step = 24.0f; step > 1.0f; step *= 0.5f)
            for (int round = 0; round < 6; ++round) {
                const float was = mineCost;
                for (int k = 0; k < 8; ++k)
                    for (float sign = -1.0f; sign <= 1.0f; sign += 2.0f) {
                        Way w = mine;
                        at(w, k) += sign * step;
                        if (const float c = judge(w, mineCost, deepest); c < mineCost)
                            mine = w, mineCost = c, mineDeep = deepest;
                    }
                if (!(mineCost < was - 0.01f))
                    break;
            }
        if (mineCost < cost)
            best = mine, cost = mineCost, bestDeep = mineDeep;
    }
    worst = bestDeep;
    return best;
}

// The finger as three rounded rods round its middle line, for a gun with no fitted row: its knuckle's, middle's and tip's half thickness (metres, the
// glove's own skin at its thickest: tools/fingerofftool.cpp prints them). distance(p): metres from the gun at p, large off its shape's grid.
constexpr float kRod[4] = {0.0150f, 0.0138f, 0.0125f, 0.0080f};
template <class Distance>
void Rods(const float bones[handpose::kRightBones][12], Distance&& distance, float& first, float& last) {
    float line[4][3];
    Line(bones, line);
    first = last = 1.0f;
    constexpr int kSteps = 6;
    for (int j = 0; j < 3; ++j)
        for (int s = j == 0 ? kSteps / 2 : 0; s <= kSteps; ++s) {  // (the knuckle's own half is the palm's: where the game has it, whatever the finger does)
            float t = static_cast<float>(s) / kSteps, p[3];
            if (j == 2)
                t *= 0.72f;  // (the tip's round end past there)
            for (int i = 0; i < 3; ++i)
                p[i] = line[j][i] + (line[j + 1][i] - line[j][i]) * t;
            const float d = distance(p) - (kRod[j] + (kRod[j + 1] - kRod[j]) * t);
            float& least = j > 0 ? last : first;
            least = d < least ? d : least;
        }
}

// The whole of it for the running game: the off pose from the grip and the shape alone. A little further off the gun than the tool's (3 mm: the rods are
// rounder than the glove). left: for the left hand, the same grip mirrored.
template <class Distance>
Result FitRods(const float grip[handpose::kRightBones][12], bool left, Distance&& distance) {
    const auto probe = [&](const float bones[handpose::kRightBones][12], float& first, float& last) {
        Rods(bones, [&](const float* p) {
            const float q[3] = {left ? -p[0] : p[0], p[1], p[2]};
            return distance(q);
        }, first, last);
    };
    return Fit(grip, probe, 0.0f, 0.003f);
}

// How much deeper than Allowed the finger may still go on a way made in the game: more, and the finger stays on the trigger (the game's own hand).
constexpr float kWayPast = 0.0025f;

// Its way there for a gun with no fitted one: the fitted gun's (rows, skip left out: a check's own) whose way goes least into this gun, by the same rods.
// (A search of its own would hold a frame up: 54 ways of 15 steps don't.) past: how much deeper than it may it still goes (metres).
template <class Rows, class Distance>
fingerpose::Way RodWay(const float grip[handpose::kRightBones][12], bool left, const fingerpose::Off& off, const Rows& rows, uint32_t skip, Distance&& distance, float& past) {
    const auto into = [&](const fingerpose::Way& w, float limit, float& most) {
        float sum = 0.0f;
        most = 0.0f;
        for (int step = 1; step < 16 && sum < limit; ++step) {
            float bones[handpose::kRightBones][12], first, last;
            std::memcpy(bones, grip, sizeof(float) * 12 * handpose::kRightBones);
            fingerpose::RightIndexTable(bones, fingerpose::At(w, step / 16.0f, 0.0f));
            Rods(bones, [&](const float* p) {
                const float q[3] = {left ? -p[0] : p[0], p[1], p[2]};
                return distance(q);
            }, first, last);
            // (The last two bones: the first is the grip's own. Out of the guard by the way's second quarter, where the game's hand has it round the trigger.)
            const float in = Allowed(-0.012f, step / 16.0f) - last;
            sum += in > 0.0f ? in * in : 0.0f;
            most = in > most ? in : most;
        }
        return sum;
    };
    fingerpose::Way best{off};
    float least = into(best, 1.0f, past);
    for (const auto& r : rows)
        for (const fingerpose::Way* w : {&r.right, &r.left}) {
            if (r.count == skip)
                continue;
            const fingerpose::Way mine{off, w->first, w->after};
            float most;
            if (const float sum = into(mine, least, most); sum < least)
                best = mine, least = sum, past = most;
        }
    return best;
}

}  // namespace fingerfit
