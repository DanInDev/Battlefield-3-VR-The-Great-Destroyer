#pragma once
// Which of a thing's two shapes the gun and the hands are stopped by (weapon.txt "allsolid"; docs/research/solid-world.md, "What is solid"). Pure, header
// only: src/ground.cpp's CastFan runs it on the game's thread, tools/allsolidtest.cpp in a made-up world.
//
// A thing in the game's data has a coarse shape (what soldiers and things run into) and most have a detail one too (what bullets meet). The solid world's
// rays ask for the detail one (flags 0xB5). What the game's own code does with that (read in the running game's image, 2026-12-22):
//   - a static, a breakable or a moving thing (its ray test 005D1BA0): the detail body at +0xA4 where it has one, else the coarse one at +0xA0;
//   - a group of meshes (005D1500, 005CE160): the coarse shapes met first, then for each part met its own detail shape from the table at +0xCC (+0xD0 long),
//     and where that's null the coarse hit itself is the answer (005CE440).
// So what has a coarse shape alone (315 of the 1,393 props: sandbags, the metal shelf, the cafe's counter, boxes, pallets, concrete) is met by the detail ray
// already, from any side and at any height: nothing to add for those, and a coarse face the detail ray does NOT meet belongs to a thing with a finer shape that
// isn't there: a car's window opening, the air round a statue, over a stair's steps, under the lid of an open container. Those must never stop a hand.
// Three things are left, and the second question (the same segment with the coarse shapes) is for them:
//   1. THE FLOOR HE STANDS ON where the detail shapes don't have it at all (Swordbreaker's overpass: the detail ray down finds nothing, the coarse one his
//      floor to the centimetre): a coarse face under his eye that looks up and is the only surface there by the loose things' own rule (coarseshape.h: whose
//      surface the detail rays round it meet; steps under a ramp, a bed under a lid, a bonnet under a hull are its own, and there the detail is right). While
//      his floor is such a one, what lies level with it (kBand) holds the gun and the hands by the same rule. Nothing higher, and nothing at all where his
//      floor is one the detail ray meets: the coarse box round a bollard or a planter has a top in free air, and no ray says it isn't a table;
//   2. a single thing with no detail shape the detail ray passed all the same (the reading above wrong somewhere): its coarse face counts from any side, said
//      in the log once a session. A GROUP can't be told so: which of its parts was met isn't in the hit, so there the log's silence proves nothing;
//   3. "allsolid 2", for a test: any coarse top or side, by the same rule, a side where the thing's top is within 3.5 m over the place.
//
// THE TIME. A fan is 14 to 20 rays at 6 to 14 us each (the game's logs), 250 us at most: two questions for each don't fit. So a ray that such a floor holds is
// asked with the coarse shapes FIRST, and where that place is known already that's its answer: one cast, as a detail floor costs. Its detail is looked at
// too every third fan. A place not known yet that found no time is the first thing asked in one of the next fans; and where the time runs out all the same,
// the next fan begins with what was left out (a ray left out keeps its last answer: solid.h, a tenth of a second).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>

#include "coarseshape.h"
#include "ground.h"

namespace allsolid {

inline constexpr int kByDefault = 1;           // 0 the detail shapes alone, as before; 1 the floor he's on too where only the coarse ones have it; 2 any top and side of theirs
inline constexpr float kTopNormal = 0.70f;     // a top: within 45 degrees of level
inline constexpr float kSideTop = 3.5f;        // m: a side's top is this near over the place ("allsolid 2"; the containers are 3.4 high, an unseen wall higher)
inline constexpr float kSpare = 100.0f;        // us left in the fan before another place's looked at (five rays at the least: 40 to 70 us)
inline constexpr unsigned long long kSeenMs = 4000;  // a place's verdict kept
inline constexpr unsigned long long kHeldMs = 250;   // a ray that met such a face is asked again every fan this long
inline constexpr int kDownTurn = 3, kSideTurn = 6;   // ... else, on such a floor, a ray down is asked every third fan (40 ms), one along or up every sixth
inline constexpr int kNetTurn = 12;                  // ... and off it every twelfth, for a thing of the second kind alone
inline constexpr int kLook = 3;                      // a held ray's detail is looked at every third fan
inline constexpr int kWantEvery = 4, kWantRest = 30; // fans between two that begin with a place left out for want of time; and after one it still wasn't enough for
inline constexpr float kOne = 20.0f;                 // us left for one cast
inline constexpr float kBand = 0.35f, kBandFar = 2.5f;  // m: level with his floor, so far across at most (solid.h's kFloorBand)
inline constexpr unsigned long long kFloorMs = 1000; // his floor kept without a word (solid.h's kFloorKept)
// The verdicts kept, by thing, half metre and face. Hands and gun reach 1.2 m round the shoulders: 5 x 5 half metres of a floor and as many of what stands
// on it; at a run (5 m/s for the 4 s, a lane 5 wide) 40 x 5 = 200 are walked over, of which the ones in reach are the newest 50. So 96.
inline constexpr int kPlaces = 96;

// The solid world's rays this is for: the world's, with the detail shapes. Not the shot's own way (solid.h: kEye 1 to kShoulderGrip 5: a bullet starts where
// the game says it can), not the rays at soldiers (without 0x20).
inline constexpr int kShotFirst = 1, kShotLast = 5;
inline constexpr int kFeetTag = 17;  // solid.h: kFeet, his eye's ray down
inline bool Wanted(uint32_t flags, int tag) {
    return (flags & 1u) && (flags & 0x20u) && (tag < kShotFirst || tag > kShotLast);
}

// One cast's answer, as ground.cpp's own hands it over.
struct Met {
    bool ok = false;     // back and sane
    bool fault = false;  // the cast faulted: no more this fan
    ground::SweepHit hit;
};

// What was met, for the log.
struct Said {
    uint32_t floors = 0, sides = 0, bare = 0, passed = 0;  // floors held; sides held; single things with no detail shape the detail ray passed; faces passed by
    uint32_t asked = 0, unasked = 0;                       // the second question asked, and not asked for want of time
    ground::SweepHit last, lastPassed;                     // the last one held, the last passed by
};

class Both {
public:
    void Forget() { *this = Both{}; }
    const Said& Told() const { return m_said; }
    // Whether a coarse top is his floor that only the coarse shapes have, or level with it (only read: groundjudge.inl's).
    bool HisFloor(const ground::SweepHit& b, unsigned long long now) const { return b.normal[1] >= kTopNormal && OnFloor(b, now); }

    // Before the fan's own rays (out.asked filled in, every one lost so far): the ones held by such a floor answered by the coarse shapes, and a place that found
    // no time before. spent, most: the fan's microseconds so far and at the most. cast(from, to, flags) -> Met; bare(hit): whether that thing has no detail
    // shape at all. Back: which ray the fan begins with; Done(i): that one's answered.
    template <class Cast, class Bare>
    int First(ground::FanAnswer& out, float& spent, float most, int level, unsigned long long now, const Cast& cast, const Bare& bare) {
        for (int i = 0; i < ground::kFanMost; ++i)
            m_done[i] = m_coarseIn[i] = false;
        if (level <= 0)
            return 0;
        ++m_fan;
        const int n = std::min(out.n, ground::kFanMost);
        int start = 0;
        for (int i = 0; i < n && m_start; ++i)
            if (out.asked[i].tag == m_start - 1)
                start = i;
        m_start = 0;
        if (m_want && static_cast<int32_t>(m_fan - m_wantAt) >= kWantEvery) {
            const int tag = m_want - 1;
            m_want = 0, m_wantAt = m_fan;
            for (int i = 0; i < n; ++i) {
                const ground::Segment& s = out.asked[i];
                if (s.tag != tag || !Wanted(s.flags, s.tag))
                    continue;
                const Met d = cast(s.from, s.to, s.flags);
                spent += d.hit.micros;
                if (d.fault)
                    return start;
                m_done[i] = true;
                if (!d.ok)
                    break;
                out.hit[i] = d.hit, out.lost[i] = false;
                if (Judge(out, i, spent, most, level, now, cast, bare))
                    return start;
                break;
            }
            if (m_want)
                m_want = 0, m_wantAt = m_fan + kWantRest;
        }
        for (int k = 0; k < n; ++k) {
            const int i = (start + k) % n;
            const ground::Segment& s = out.asked[i];
            if (m_done[i] || !Wanted(s.flags, s.tag) || !Holds(s.tag, now))
                continue;
            if (spent > most - kOne)
                break;
            ++m_said.asked;
            m_coarse[i] = cast(s.from, s.to, s.flags & ~1u);
            m_coarseIn[i] = true;
            spent += m_coarse[i].hit.micros;
            if (m_coarse[i].fault)
                return start;
            const ground::SweepHit& b = m_coarse[i].hit;
            if ((m_fan + s.tag) % static_cast<uint32_t>(kLook) == 0 || !m_coarse[i].ok || !b.hit || !Meets(s, b))
                continue;  // (its detail asked with the others, and the two gone over in Run)
            const Place* p = b.normal[1] >= kTopNormal && (level >= 2 || s.tag == kFeetTag || OnFloor(b, now)) ? Known(b, now) : nullptr;
            if ((p && p->alone) || bare(b)) {
                out.hit[i] = b, out.lost[i] = false, m_done[i] = true;
                Hold(out.hit[i], s.tag, now);
            }
        }
        return start;
    }
    bool Done(int i) const { return m_done[i]; }

    // The fan's answers gone over once they're all back.
    template <class Cast, class Bare>
    void Run(ground::FanAnswer& out, float& spent, float most, int level, unsigned long long now, const Cast& cast, const Bare& bare) {
        if (level <= 0)
            return;
        const int n = std::min(out.n, ground::kFanMost);
        for (int i = 0; i < n && spent > most; ++i)
            if (out.lost[i] && !m_done[i]) {  // (left out: the next fan begins with it, by its tag: an asker that turns its order the same way changes nothing)
                m_start = out.asked[i].tag + 1;
                break;
            }
        for (int pass = 0; pass < 2; ++pass)  // (what holds something first)
            for (int i = 0; i < n; ++i) {
                const ground::Segment& s = out.asked[i];
                if (m_done[i] || out.lost[i] || !Wanted(s.flags, s.tag))
                    continue;
                const bool holds = Holds(s.tag, now);
                if (pass == 0 && !holds)
                    continue;
                m_done[i] = true;
                if (!holds) {
                    const bool floor = level >= 2 || s.tag == kFeetTag || Coarse(now);
                    const float down = s.to[1] - s.from[1];
                    const int turn = !floor ? kNetTurn : down < -0.1f * Length(s) ? kDownTurn : kSideTurn;
                    if ((m_fan + s.tag) % static_cast<uint32_t>(turn) != 0)
                        continue;
                }
                if (Judge(out, i, spent, most, level, now, cast, bare))
                    return;
            }
    }

private:
    struct Place {
        uint32_t entity = 0;
        int cell[3] = {};
        int face = 0;
        bool alone = false;
        unsigned long long at = 0;
    };

    static float Length(const ground::Segment& s) {
        const float way[3] = {s.to[0] - s.from[0], s.to[1] - s.from[1], s.to[2] - s.from[2]};
        return std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
    }
    // (Not from behind: from inside of it.)
    static bool Meets(const ground::Segment& s, const ground::SweepHit& b) {
        return (s.to[0] - s.from[0]) * b.normal[0] + (s.to[1] - s.from[1]) * b.normal[1] + (s.to[2] - s.from[2]) * b.normal[2] < 0.0f;
    }
    bool Holds(int tag, unsigned long long now) const { return m_held[tag] && now - m_held[tag] < kHeldMs; }
    // His floor one the coarse shapes alone have, lately; and whether a coarse top is level with it.
    bool Coarse(unsigned long long now) const { return m_floorAt && now - m_floorAt < kFloorMs; }
    bool OnFloor(const ground::SweepHit& b, unsigned long long now) const {
        if (!Coarse(now))
            return false;
        const float dx = b.point[0] - m_floor.point[0], dz = b.point[2] - m_floor.point[2];
        const float y = m_floor.point[1] - (m_floor.normal[0] * dx + m_floor.normal[2] * dz) / m_floor.normal[1];
        return dx * dx + dz * dz <= kBandFar * kBandFar && std::fabs(b.point[1] - y) <= kBand;
    }
    void Hold(ground::SweepHit& h, int tag, unsigned long long now) {
        h.coarse = true;
        m_held[tag] = now;
        m_said.last = h;
        if (tag == kFeetTag && h.normal[1] >= kTopNormal)
            m_floor = h, m_floorAt = now;
    }

    // One ray's two answers gone over, its detail's back: the coarse one asked if it isn't, and put in the other's place where it counts. A fault: true.
    template <class Cast, class Bare>
    bool Judge(ground::FanAnswer& out, int i, float& spent, float most, int level, unsigned long long now, const Cast& cast, const Bare& bare) {
        const ground::Segment& s = out.asked[i];
        ground::SweepHit& h = out.hit[i];
        const bool holds = Holds(s.tag, now), wants = holds || s.tag == kFeetTag || Coarse(now);
        const auto unasked = [&] {
            ++m_said.unasked;
            if (wants && !m_want)
                m_want = s.tag + 1;
            if (holds)
                out.lost[i] = true;  // (its last answer stays till the next: never let go of and taken again for want of time)
        };
        if (h.hit && h.along * Length(s) < 0.02f)
            return false;  // (nothing's met before that)
        float micros = 0.0f;
        if (!m_coarseIn[i]) {
            if (spent > most - kOne) {
                unasked();
                return false;
            }
            ++m_said.asked;
            m_coarse[i] = cast(s.from, s.to, s.flags & ~1u);
            micros = m_coarse[i].hit.micros;
        }
        m_noTime = false;
        const Met& b = m_coarse[i];
        bool fault = b.fault;
        if (!fault && b.ok && b.hit.hit && Counts(s, h, b.hit, level, now, cast, bare, micros, most - spent, fault)) {
            const float whole = h.micros;
            h = b.hit;
            h.micros = whole;
            Hold(h, s.tag, now);
        } else if (m_noTime) {
            unasked();  // (a place not looked at yet, and no time for it in this fan)
        } else if (!fault) {
            m_held[s.tag] = 0;
            if (s.tag == kFeetTag && h.hit)
                m_floorAt = 0;  // (the detail has his floor)
        }
        h.micros += micros;
        spent += micros;
        return fault;
    }

    template <class Cast, class Bare>
    bool Counts(const ground::Segment& s, const ground::SweepHit& h, const ground::SweepHit& b, int level, unsigned long long now, const Cast& cast, const Bare& bare, float& micros,
                float left, bool& fault) {
        if (!b.entity || (b.what != ground::kStatic && b.what != ground::kGroup && b.what != ground::kBreakable && b.what != ground::kMoving))
            return false;
        const coarseshape::Hit coarse = HitOf(b);
        if (!coarseshape::Worth(HitOf(h), coarse, s.from, s.to, -1.01f))
            return false;  // (met from inside of it; or the detail's own surface nearer, or right behind)
        if (bare(b)) {
            ++m_said.bare;
            return true;
        }
        if (b.what == ground::kMoving)
            return false;  // (a thing that moves has its detail)
        const bool top = b.normal[1] >= kTopNormal;
        if (level < 2 && !(top && (s.tag == kFeetTag || OnFloor(b, now)))) {
            ++m_said.passed;
            m_said.lastPassed = b;
            return false;
        }
        const bool alone = Alone(b, coarse, top, s.flags, now, cast, micros, left, fault);
        if (!alone || fault)
            return false;
        ++(top ? m_said.floors : m_said.sides);
        return true;
    }

    static coarseshape::Hit HitOf(const ground::SweepHit& h) {
        coarseshape::Hit c;
        c.hit = h.hit, c.along = h.along, c.entity = h.entity;
        std::copy(h.point, h.point + 3, c.point), std::copy(h.normal, h.normal + 3, c.normal);
        c.single = h.what == ground::kStatic || h.what == ground::kMoving || h.what == ground::kBreakable;
        c.drawn = c.single || h.what == ground::kGroup;
        return c;
    }
    static int CellOf(float v) { return static_cast<int>(std::clamp(std::floor(v * 2.0f), -1e8f, 1e8f)); }
    struct Spot {
        int cell[3], face;
    };
    static Spot SpotOf(const ground::SweepHit& b) {
        const float* n = b.normal;
        const int big = std::fabs(n[0]) >= std::fabs(n[2]) ? 0 : 2;
        return {{CellOf(b.point[0]), CellOf(b.point[1]), CellOf(b.point[2])}, n[1] >= kTopNormal ? 2 : n[1] < -0.7f ? -2 : n[big] < 0.0f ? -1 - big : 1 + big};
    }
    // The verdict kept for the half metre round it, or null.
    const Place* Known(const ground::SweepHit& b, unsigned long long now) const {
        const Spot at = SpotOf(b);
        for (const Place& p : m_places)
            if (p.at && p.entity == b.entity && p.face == at.face && std::equal(at.cell, at.cell + 3, p.cell) && now - p.at < kSeenMs)
                return &p;
        return nullptr;
    }

    // Whether the coarse face is the only surface there: kept by the half metre.
    template <class Cast>
    bool Alone(const ground::SweepHit& b, const coarseshape::Hit& coarse, bool top, uint32_t flags, unsigned long long now, const Cast& cast, float& micros, float left, bool& fault) {
        const float* n = b.normal;
        if (const Place* p = Known(b, now))
            return p->alone;
        if (micros > left - kSpare) {  // (not begun: the next fans' first thing)
            m_noTime = true;
            return false;
        }
        bool stop = false;
        const auto ask = [&](const float* from, const float* to, bool detail) {
            coarseshape::Hit none;
            none.stop = true;
            if (micros > left - kOne) {  // (no time for it: not told, not kept, asked again the next time)
                m_noTime = true;
                return none;
            }
            const Met c = cast(from, to, detail ? flags : flags & ~1u);
            micros += c.hit.micros;
            fault = fault || c.fault;
            return c.ok ? HitOf(c.hit) : none;
        };
        bool alone = coarseshape::Alone(coarse, ask, stop);
        if (!top && alone && !stop) {  // (a side: its top, from over it and 5 cm in)
            const float to[3] = {b.point[0] - n[0] * 0.05f, b.point[1] - 0.05f, b.point[2] - n[2] * 0.05f}, from[3] = {to[0], b.point[1] + kSideTop, to[2]};
            const coarseshape::Hit c = ask(from, to, false);
            stop = c.stop;
            alone = c.hit && c.normal[1] >= 0.5f && c.entity == b.entity;
        }
        if (fault || stop)
            return false;
        const Spot at = SpotOf(b);
        Place& p = *std::min_element(m_places, m_places + kPlaces, [](const Place& x, const Place& y) { return x.at < y.at; });
        p.entity = b.entity, p.face = at.face, p.at = now ? now : 1, p.alone = alone;
        std::copy(at.cell, at.cell + 3, p.cell);
        return p.alone;
    }

    Place m_places[kPlaces];
    unsigned long long m_held[256] = {};  // by tag: when it last met one that counts (0: not)
    uint32_t m_fan = 0, m_wantAt = 0;
    int m_want = 0, m_start = 0;          // the tag (and 1) of a place left out for want of time; of the ray the next fan begins with
    bool m_noTime = false;
    bool m_done[ground::kFanMost] = {}, m_coarseIn[ground::kFanMost] = {};  // this fan's: answered; the coarse shapes asked
    Met m_coarse[ground::kFanMost];
    ground::SweepHit m_floor;             // his floor, where the coarse shapes alone have it, and when it was last met
    unsigned long long m_floorAt = 0;
    Said m_said;
};

// ---- The word: "allsolid 0/1/2 [log]", only where it starts its line; without its line, the default ----
struct Word {
    int level = kByDefault;
    bool log = false;
};
inline bool Taken(const char* line, const char** rest = nullptr) {
    if (!line)
        return false;
    while (*line == ' ' || *line == '\t')
        ++line;
    if (std::strncmp(line, "allsolid", 8) != 0 || (line[8] != 0 && line[8] != ' ' && line[8] != '\t' && line[8] != '\r' && line[8] != '\n'))
        return false;
    if (rest)
        *rest = line + 8;
    return true;
}
// Its lines blanked in the text, so no other reader sees them (text may be null: no file).
inline Word Take(char* text) {
    Word w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const char* rest = nullptr;
        if (Taken(line, &rest)) {
            w.level = 1, w.log = false;  // (the word alone: on)
            for (; *rest && *rest != '\n'; ++rest) {
                if (*rest >= '0' && *rest <= '2')
                    w.level = *rest - '0';
                if (std::strncmp(rest, "log", 3) == 0)
                    w.log = true;
            }
            for (char* c = line; *c && *c != '\n' && *c != '\r'; ++c)
                *c = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return w;
}

}  // namespace allsolid
