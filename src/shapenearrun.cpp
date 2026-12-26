#include "shapenearrun.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

#include "camera.h"
#include "gamebuild.h"
#include "ground.h"
#include "log.h"
#include "seenplacesdesk.h"
#include "shapenear.h"
#include "shapeprops.h"
#include "solidpropsrun.h"
#include "unseenwall.h"

namespace shapenearrun {

namespace {

static_assert(static_cast<int>(shapenear::kTerrain) == ground::kTerrain && static_cast<int>(shapenear::kStatic) == ground::kStatic && static_cast<int>(shapenear::kGroup) == ground::kGroup &&
              static_cast<int>(shapenear::kMoving) == ground::kMoving && static_cast<int>(shapenear::kBreakable) == ground::kBreakable);

// The game's own, by their addresses in the original build (src/ground.cpp's: the world, and each physics entity by its vtable).
constexpr gamebuild::Va kWorldAt = 0x023813A0;
constexpr gamebuild::Va kTerrain = 0x02082470, kStill = 0x02082810, kGroup = 0x020842D8, kMoving = 0x020841B8, kBreakable = 0x020810B8;
constexpr gamebuild::Va kWater = 0x02082678, kTrigger = 0x020822A8, kCharacter = 0x0207FBD8, kBody = 0x02082910;

struct GameRead {
    bool operator()(uint32_t at, void* out, size_t size) const { return camera::SafeRead(at, out, size); }
    double Us() const {
        static const double s_each = [] {
            LARGE_INTEGER f;
            QueryPerformanceFrequency(&f);
            return 1e6 / static_cast<double>(f.QuadPart);
        }();
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        return static_cast<double>(t.QuadPart) * s_each;
    }
};
using Finder = shapenear::Finder<GameRead>;

std::atomic<int> g_way{shapenear::kByDefault};
std::atomic<bool> g_log{false}, g_seen{false};

// hands::Update's thread alone from here.
std::unique_ptr<Finder> g_finder;

// The parts of the last few groups that are walls nobody sees, by their members' names (unseenwall.h): what those are made of has their material too, most of them.
struct Named {
    uint32_t entity = 0;
    ULONGLONG at = 0;
    bool single = false, done = false;
    uint32_t members = 0, count = 0, next = 0, reached = 0;  // a group's, a few read a time
    int n = 0;
    unseenwall::Range range[unseenwall::Group::kRanges];
};
Named g_named[16];

bool U32(uint32_t at, uint32_t& out) {
    return shapenear::Fine(at) && camera::SafeRead(at, &out, sizeof(out));
}
bool NameOfProp(uint32_t prop, char (&name)[96]) {
    uint32_t mesh = 0, at = 0;
    std::memset(name, 0, sizeof(name));
    if (!U32(prop + unseenwall::kPropsMesh, mesh) || !U32(mesh + unseenwall::kMeshsName, at) || at < 0x10000)
        return false;
    if (!camera::SafeRead(at, name, sizeof(name) - 1))
        for (size_t i = 0; i + 1 < sizeof(name) && camera::SafeRead(at + i, name + i, 1) && name[i]; ++i) {
        }
    return name[0] != 0;
}
// `most`: how many of a group's members are read now at the most (done: all of them have been).
const Named& NamedOf(uint32_t entity, bool group, uint32_t most) {
    Named* to = &g_named[0];  // (its own, else the oldest's)
    for (Named& n : g_named)
        if (n.entity == entity) {
            to = &n;
            break;
        } else if (n.at < to->at) {
            to = &n;
        }
    Named& n = *to;
    const ULONGLONG now = GetTickCount64();
    char name[96];
    if (n.entity != entity || now - n.at >= 5000) {
        n = Named{};
        n.entity = entity, n.at = now, n.done = true;
        uint32_t owner = 0, back = 0, data = 0;
        if (!U32(entity + unseenwall::kOwner, owner) || !U32(owner + unseenwall::kOwner, back) || back != entity || !U32(owner + unseenwall::kOwnersData, data))
            return n;
        if (!group) {
            n.single = NameOfProp(data, name) && unseenwall::Name(name);
            return n;
        }
        if (!U32(data + unseenwall::kMembers, n.members) || !U32(n.members - 4, n.count) || n.count > static_cast<uint32_t>(unseenwall::kMembersMost))
            return n;
        n.done = false;
    }
    for (; !n.done && most; --most) {
        uint32_t m[unseenwall::kMember / 4];
        const uint32_t i = n.next++;
        if (i >= n.count || !camera::SafeRead(n.members + i * unseenwall::kMember, m, sizeof(m))) {
            n.done = true;
            break;
        }
        const uint32_t first = m[unseenwall::kMembersFirst / 4], last = m[unseenwall::kMembersLast / 4];
        if (first == unseenwall::kNoPart || last == unseenwall::kNoPart)
            continue;
        if (first != n.reached || last < first) {  // (they don't follow each other: these are not the parts' numbers)
            n.n = 0, n.done = true;
            break;
        }
        n.reached = last + 1;
        if (NameOfProp(m[unseenwall::kMembersProp / 4], name) && unseenwall::Name(name) && n.n < unseenwall::Group::kRanges)
            n.range[n.n++] = {static_cast<int>(first), static_cast<int>(last)};
    }
    return n;
}
bool NamesKnown(uint32_t entity, uint8_t kind) {
    return kind != shapenear::kGroup || NamedOf(entity, true, 4).done;
}
bool NeverSeen(uint32_t entity, uint8_t kind, int part) {
    const bool group = kind == shapenear::kGroup;
    const Named& n = NamedOf(entity, group, 0xFFFFFFFFu);
    if (!group)
        return n.single;
    for (int i = 0; i < n.n; ++i)
        if (part >= n.range[i].first && part <= n.range[i].last)
            return true;
    return false;
}

// What the game's physics doesn't know (solidprops.h; weapon.txt "solidprops"), looked for once a picture round the hands: a finder of its own, for ground.cpp's goes with the rays asked for on
// the game's thread.
std::unique_ptr<solidprops::Finder<GameRead>> g_props;
shapeprops::Him g_him;  // where he is himself, and his hands (shapeprops.h: a piece he's in isn't there for them)
ULONGLONG g_himAt[2] = {};
shapeprops::In g_in;
void Props(const float* round, double now) {
    static double s_at = 0.0;
    static std::vector<Finder::Given> s_given;
    if (!solidpropsrun::g_on.load(std::memory_order_relaxed)) {
        if (g_props)
            g_props.reset(), g_finder->Props(nullptr, 0, shapeprops::Of);
        return;
    }
    if (g_props && now - s_at < 4000.0)
        return;  // (the other hand's, the same picture)
    s_at = now;
    if (!g_props)
        g_props = std::make_unique<solidprops::Finder<GameRead>>(GameRead{});
    uint32_t world = 0, lists = 0, manager = 0;
    if (!camera::SafeRead(kWorldAt, &world, 4) || !U32(world + 0x844, lists))
        return;
    if (const uint32_t at = solidpropsrun::ManagerAt(); !at || !camera::SafeRead(at, &manager, 4))
        manager = 0;
    g_props->Step(lists, manager, round, GetTickCount64());
    constexpr float kReach = 3.0f;
    const float lo[3] = {round[0] - kReach, round[1] - kReach, round[2] - kReach}, hi[3] = {round[0] + kReach, round[1] + kReach, round[2] + kReach};
    s_given.clear();
    const ULONGLONG ms = GetTickCount64();
    for (int s = 0; s < 2; ++s)
        g_him.have[s] = g_himAt[s] && ms - g_himAt[s] < 200;
    static int s_in = 0;
    int in = 0;
    for (int i = 0; i < g_props->Things(); ++i) {
        const solidprops::Thing& t = g_props->At(i);
        if (!solidprops::Beside(t, lo, hi) || !g_props->Lies(t))
            continue;
        Finder::Given g;
        g.id = static_cast<uint64_t>(t.of) << 16 | t.sub, g.kind = t.part;
        if (g_in.Is(g.id, t, g_him, ms)) {
            ++in;
            continue;
        }
        std::memcpy(g.at.m, t.place.m, sizeof(g.at.m));
        s_given.push_back(g);
    }
    g_finder->Props(s_given.data(), static_cast<int>(s_given.size()), shapeprops::Of);
    static ULONGLONG s_inSaid = 0;
    if (in != s_in && ms - s_inSaid > 1000)
        Log(in ? "Shapes near: he's in %d of the pieces the game's physics doesn't know: not there for his hands till he's out" : "Shapes near: out of them again: all there for his hands", in), s_inSaid = ms;
    s_in = in;
}

const char* KindText(uint8_t kind) {
    return kind == shapenear::kTerrain ? "the terrain" : kind == shapenear::kStatic ? "a static mesh" : kind == shapenear::kGroup ? "a group of meshes" : kind == shapenear::kMoving ? "something that moves" :
           kind == shapenear::kBreakable ? "something breakable" : "something";
}

// ---- what the rays know and these faces don't: near it the hand has its rays ----
// A floor only the coarse shapes have (allsolid.h: Swordbreaker's overpass), as the rays last met it. The faces are the detail shapes', and don't have it.
struct Coarse {
    uint32_t entity = 0;
    float at[3] = {}, n[3] = {};
    ULONGLONG met = 0, looked = 0;
    bool have = false;  // (its faces are here all the same: the thing has no other shape)
};
Coarse g_coarse[12];
constexpr ULONGLONG kCoarseFor = 1000;                  // ms (allsolid.h keeps his floor as long)
constexpr float kFloorFar = 2.5f, kSideFar = 0.6f;     // m along it from where it was met: a floor's (allsolid.h's kBandFar); any other's
void CoarseMet(const ground::SweepHit& h, ULONGLONG now) {
    Coarse* to = &g_coarse[0];
    for (Coarse& c : g_coarse) {
        if (c.entity == h.entity && nearfaces::Dot(c.n, h.normal) > 0.95f && now - c.met < kCoarseFor) {
            const float d[3] = {h.point[0] - c.at[0], h.point[1] - c.at[1], h.point[2] - c.at[2]};
            if (nearfaces::Dot(d, d) < 0.5f * 0.5f) {
                to = &c;
                break;
            }
        }
        if (c.met < to->met)
            to = &c;
    }
    if (to->entity != h.entity)
        *to = Coarse{};
    to->entity = h.entity, to->met = now;
    std::memcpy(to->at, h.point, 12), std::memcpy(to->n, h.normal, 12);
    if (now - to->looked > 300 && g_finder && g_finder->Ready())
        to->looked = now, to->have = g_finder->Nearest(h.point, 0.03f).off < 0.02f;
}
bool CoarseNear(const float* x, float radius, ULONGLONG now) {
    for (const Coarse& c : g_coarse) {
        if (!c.entity || c.have || now - c.met >= kCoarseFor)
            continue;
        const float d[3] = {x[0] - c.at[0], x[1] - c.at[1], x[2] - c.at[2]}, off = nearfaces::Dot(d, c.n), along = std::sqrt(std::fmax(nearfaces::Dot(d, d) - off * off, 0.0f));
        if (std::fabs(off) < radius && along < radius + (c.n[1] > 0.7f ? kFloorFar : kSideFar))
            return true;
    }
    return false;
}

int g_faces[2] = {-1, -1};
bool g_whole[2] = {};
const char* g_byRays[2] = {"", ""};  // why a hand hasn't these faces ("": it has)
double g_others = 0.0;               // us: solidprops' things looked for
void SayRays(int side, const char* why, ULONGLONG now) {
    static ULONGLONG s_said[2] = {};
    if (why == g_byRays[side])
        return;
    g_byRays[side] = why;
    if (now - s_said[side] < (g_log.load(std::memory_order_relaxed) ? 500u : 5000u))
        return;
    s_said[side] = now;
    const char* const which = side == 0 ? "left" : "right";
    if (*why)
        Log("Shapes near: the %s hand goes by its rays: %s", which, why);
    else
        Log("Shapes near: the %s hand goes by the faces round it", which);
}
void Say(ULONGLONG now) {
    static ULONGLONG s_at = 0;
    static unsigned s_rounds = 0, s_gathers = 0, s_moves = 0;
    static double s_us = 0.0;
    for (shapenear::Unread& u : g_finder->Unreads()) {
        if (u.said)
            continue;
        u.said = true;
        char name[96] = "";
        unseenwall::Walls<GameRead> names{GameRead{}};
        names.NameOf(u.entity, u.kind == shapenear::kGroup, u.part, name);
        Log("Shapes near: a shape of the kind %u (vtable %08X) can't be read: %s %08X part %d %s; the hand has its rays there", u.type, u.vtable, KindText(u.kind), u.entity, u.part, name);
    }
    if (!g_log.load(std::memory_order_relaxed) || now - s_at < 1000)
        return;
    s_at = now;
    for (shapenear::Unread& u : g_finder->Strangers())
        if (!u.said) {
            u.said = true;
            Log("Shapes near: in the game's lists and not known: vtable %08X (%08X), %u times; left out", u.vtable, u.entity, u.times);
        }
    const Finder::Told& t = g_finder->Tell();
    const unsigned rounds = t.rounds - s_rounds;
    char hand[2][64] = {"not asked", "not asked"};
    for (int i = 0; i < 2; ++i)
        if (g_faces[i] >= 0) {
            const Finder::Side& s = g_finder->At(i);
            snprintf(hand[i], sizeof(hand[i]), "%d faces of %d things out to %.0f cm%s%s", g_faces[i], s.things, s.wide * 100.0f, g_whole[i] ? "" : ", NOT all of them", *g_byRays[i] ? ", by its rays" : "");
        }
    Log("Shapes near: left %s; right %s; %.1f us a time (%.0f the most; again %.0f, lists %.0f, building %.0f, queue %.0f, a shape %.0f, gathering %.0f), the mod's own things %.1f more; gathered %u of %u times, carried %u; known: "
        "%d things, %d pieces, %d shapes, %.1f MB, %d waiting",
        hand[0], hand[1], rounds ? (t.us - s_us) / rounds : 0.0, t.most, t.part[0], t.part[1], t.part[2], t.part[3], t.part[4], t.part[5], rounds ? g_others / rounds : 0.0, t.gathers - s_gathers, rounds, t.moves - s_moves,
        t.things, t.pieces, t.meshes, static_cast<double>(t.bytes) / 1048576.0, t.waiting);
    g_finder->Rest();
    g_others = 0.0;
    s_rounds = t.rounds, s_gathers = t.gathers, s_moves = t.moves, s_us = t.us;
    g_faces[0] = g_faces[1] = -1;
}

// ---- "shapenear 2": the rays' own answers against the faces ----
struct Miss {
    float off = 0.0f, at[3] = {};
    ground::SweepHit hit;
    Finder::Hit face;
    int tag = 0;
};
struct Proof {
    int asked = 0, five = 0, twenty = 0, waiting = 0, away = 0, coarse = 0, coarseFive = 0, times = 0;  // away: too far from the hands to be known here; times: the pictures
    int kind[10] = {}, kindFive[10] = {};
    int lines = 0, before = 0;  // whole lines looked along; how many go through a face more than 5 mm before what they met
    double us = 0.0;
    Miss worst[3], early;
};
Proof g_proof;
double g_roundAt = 0.0;
nearfaces::Near g_own;

const char* NameOf(uint32_t entity, bool group, int part, char (&name)[96]) {
    unseenwall::Walls<GameRead> names{GameRead{}};
    names.NameOf(entity, group, part, name);
    return name[0] ? name : "no name";
}
void SayMiss(const char* how, const Miss& m) {
    char name[96] = "", other[96] = "";
    const bool ours = m.face.entity == m.hit.entity;
    NameOf(m.hit.entity, m.hit.what == ground::kGroup, ours ? m.face.part : -1, name);
    if (!ours && m.face.entity && !m.face.given)
        NameOf(m.face.entity, m.face.kind == shapenear::kGroup, m.face.part, other);
    Log("Shapes near: %s %.1f cm at (%.2f %.2f %.2f), ray %d: it met %s %08X %s, material %d; the nearest face is %s %08X part %d %s, shape kind %u, material %d%s", how, m.off * 100.0f, m.at[0], m.at[1], m.at[2], m.tag,
        KindText(static_cast<uint8_t>(m.hit.what)), m.hit.entity, name, m.hit.material, m.face.given ? "the mod's own" : m.face.entity ? (ours ? "its own" : KindText(m.face.kind)) : "none", m.face.entity, m.face.part,
        other, m.face.type, m.face.material, m.face.moving ? ", it moves" : "");
}
void SayProof(ULONGLONG now) {
    static ULONGLONG s_at = 0;
    if (now - s_at < 1000)
        return;
    s_at = now;
    const Proof& p = g_proof;
    if (p.asked || p.waiting) {
        char kinds[160] = "";
        size_t n = 0;
        static const char* const kShort[10] = {"", "terrain", "static", "groups", "moving", "breakable", "", "", "", "the mod's own"};
        for (int k = 0; k < 10; ++k)
            if (p.kind[k])
                n += static_cast<size_t>(snprintf(kinds + n, sizeof(kinds) - n, " %s %d of %d,", kShort[k], p.kindFive[k], p.kind[k]));
        Log("Shapes near, the proof: %d of %d rays' places within 5 mm of a face (%.1f %%), %d within 2 cm;%s %d not decoded yet, %d too far off; %d of %d on what only the coarse shapes have (the hand has its rays there); of %d lines %d go "
            "through a face before what they met; %.0f us a picture, %d pictures",
            p.five, p.asked, p.asked ? 100.0 * p.five / p.asked : 0.0, p.twenty, kinds, p.waiting, p.away, p.coarseFive, p.coarse, p.lines, p.before, p.us / std::max(p.times, 1), p.times);
        for (const Miss& m : p.worst)
            if (m.off > 0.005f)
                SayMiss("a miss of", m);
        if (p.before)
            SayMiss("a face before it by", p.early);
    }
    g_proof = Proof{};
}

}  // namespace

void Answered(const ground::FanAnswer& a) {
    if (!On() || !a.n)
        return;
    for (int i = 0; i < a.n && g_finder; ++i)
        if (!a.lost[i] && a.hit[i].hit && a.hit[i].coarse)
            CoarseMet(a.hit[i], GetTickCount64());
    if (g_way.load(std::memory_order_relaxed) != 2)
        return;
    const double began = GameRead{}.Us();
    if (began - g_roundAt > 100000.0) {  // (no rule asks for faces: looked for here, where the first ray begins)
        const float* f = a.asked[0].from;
        int origin[3];
        float mid[3];
        for (int i = 0; i < 3; ++i)
            origin[i] = static_cast<int>(f[i]), mid[i] = f[i] - static_cast<float>(origin[i]);
        const double was = g_roundAt;
        Round(0, origin, mid, nearfaces::kLook, g_own);
        g_roundAt = was;
    }
    if (!g_finder || !g_finder->Ready())
        return;
    static int s_turn = 0;
    int left = ground::kFanMost, lines = 6;
    for (int k = 0; k < a.n && left > 0; ++k) {
        const int i = (s_turn + k) % a.n;
        const ground::SweepHit& h = a.hit[i];
        if (a.lost[i] || !h.hit || h.what > ground::kBreakable || h.what == ground::kUnknown)
            continue;
        if (h.coarse) {
            ++g_proof.coarse, g_proof.coarseFive += g_finder->Nearest(h.point, 0.05f).off < 0.005f;
            continue;
        }
        bool close = false;
        for (int s = 0; s < 2; ++s) {
            const Finder::Side& side = g_finder->At(s);
            const float d[3] = {h.point[0] - side.middle[0], h.point[1] - side.middle[1], h.point[2] - side.middle[2]};
            close = close || (side.asked && nearfaces::Dot(d, d) < 1.5f * 1.5f);
        }
        if (!close) {
            ++g_proof.away;
            continue;
        }
        --left;
        const Finder::Hit f = g_finder->Nearest(h.point, 0.30f);
        if (!f.whole) {
            ++g_proof.waiting;
            continue;
        }
        const int kind = h.entity ? static_cast<int>(h.what) : 9;
        ++g_proof.asked, g_proof.five += f.off < 0.005f, g_proof.twenty += f.off < 0.02f, ++g_proof.kind[kind], g_proof.kindFive[kind] += f.off < 0.005f;
        Miss m;
        m.off = f.off, m.hit = h, m.face = f, m.tag = a.asked[i].tag;
        std::memcpy(m.at, h.point, sizeof(m.at));
        for (Miss& w : g_proof.worst) {  // (one thing once)
            if (w.off > 0.0f && w.hit.entity == h.entity && w.face.part == f.part && w.off >= m.off)
                break;
            if (m.off > w.off)
                std::swap(w, m);
            if (m.off <= 0.0f || (m.hit.entity == h.entity && m.face.part == f.part))
                break;
        }
        if (lines-- > 0) {
            const float* from = a.asked[i].from;
            const float w[3] = {h.point[0] - from[0], h.point[1] - from[1], h.point[2] - from[2]}, l = std::sqrt(nearfaces::Dot(w, w));
            if (l < 0.02f || l > 1.5f)
                continue;
            const Finder::Hit e = g_finder->Line(from, h.point);
            ++g_proof.lines;
            if (e.entity && (1.0f - e.off) * l > 0.005f) {
                ++g_proof.before;
                if ((1.0f - e.off) * l > g_proof.early.off) {
                    g_proof.early.off = (1.0f - e.off) * l, g_proof.early.hit = h, g_proof.early.face = e, g_proof.early.tag = a.asked[i].tag;
                    for (int c = 0; c < 3; ++c)
                        g_proof.early.at[c] = from[c] + w[c] * e.off;
                }
            }
        }
    }
    ++s_turn, ++g_proof.times;
    g_proof.us += GameRead{}.Us() - began;
    SayProof(GetTickCount64());
}

void ReadWords(const char* text) {
    const shapenear::Word w = shapenear::ReadWord(text);
    g_log.store(w.log, std::memory_order_relaxed);
    if (g_seen.exchange(w.seen) != w.seen)
        Log("Shapes near: where a ray was let through because nothing is drawn, a hand %s", w.seen ? "goes by its rays (weapon.txt shapenear 1 seen)" : "goes by the faces round it all the same");
    if (g_way.exchange(w.way) != w.way)
        Log("Shapes near: the faces round the hands %s (weapon.txt shapenear %d)", w.way == 2 ? "are read from the game's own shapes, and held against the rays" : w.way ? "are read from the game's own shapes" : "are not read", w.way);
}

bool Taken(const char* line) {
    return shapenear::Taken(line);
}

bool On() {
    return g_way.load(std::memory_order_relaxed) != 0;
}

void His(int side, const float* shoulder, const float* palm, const int origin[3]) {
    for (int i = 0; i < 3; ++i)
        g_him.shoulder[side & 1][i] = shoulder[i] + static_cast<float>(origin[i]), g_him.palm[side & 1][i] = palm[i] + static_cast<float>(origin[i]);
    g_himAt[side & 1] = GetTickCount64();
}
bool Anew(int side) {
    return g_in.Anew(side & 1);
}

bool Round(int side, const int origin[3], const float middle[3], float radius, nearfaces::Near& s) {
    if (!On()) {
        g_finder.reset(), g_props.reset();
        return false;
    }
    if (!g_finder) {
        shapenear::Where where;
        where.world = kWorldAt, where.terrain = kTerrain, where.still = kStill, where.group = kGroup, where.moving = kMoving, where.breakable = kBreakable;
        where.others[0] = kWater, where.others[1] = kTrigger, where.others[2] = kCharacter, where.others[3] = kBody;
        g_finder = std::make_unique<Finder>(GameRead{}, where);
        g_finder->NameBy(NeverSeen, NamesKnown);
        Log("Shapes near: begun (the world's at %08X)", where.world);
    }
    const ULONGLONG now = GetTickCount64();
    const float at[3] = {middle[0] + origin[0], middle[1] + origin[1], middle[2] + origin[2]};
    const double began = GameRead{}.Us();
    Props(at, began);
    g_roundAt = GameRead{}.Us(), g_others += g_roundAt - began;
    const char* why = "";
    if (!g_finder->Round(side, origin, middle, radius, s, now))
        why = s.have ? g_finder->At(side).why : "no world";
    else if (CoarseNear(at, radius, now))
        why = "a floor only the coarse shapes have";
    else if (g_seen.load(std::memory_order_relaxed) && seenplaces::OpenNear(at, radius))
        why = "a shape nothing is drawn of";
    SayRays(side & 1, why, now);
    g_faces[side & 1] = s.have ? s.count : -1, g_whole[side & 1] = s.whole;
    Say(now);
    return !*why;
}

}  // namespace shapenearrun
