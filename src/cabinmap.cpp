// The game's own lists for the map's marks (cabinmap.h): when they are looked at, by which reads, and what the log says of them. What is read is in cabinmen.h.

#include "cabinmap.h"

#include <windows.h>

#include "cabinmen.h"
#include "guardread.h"
#include "log.h"

namespace cabinmap {
namespace {

struct Reader {  // (any address: a list that changes while it is read, a man gone meanwhile)
    bool operator()(uint32_t at, void* out, size_t size) const { return at >= 0x10000 && guardread::Read(at, out, size); }
};

constexpr uint32_t kEveryMs = 100;     // a man runs 60 cm in that: less than a line's width on the map
constexpr uint32_t kSayEveryMs = 20000;
constexpr uint32_t kStaleMs = 400;     // a look older than this says nothing of now

cabinmen::Proof g_proof;
bool g_proved = false, g_there = false;
seatread::TypeCache g_types;
cabinmen::List g_list;
uint32_t g_lookedAt = 0, g_saidAt = 0;
bool g_looked = false, g_said = false;

// One line as the first list comes, and later ones when it has changed: who was found, and why the others have no mark. (To be held against the game's own
// marks over the heads: nametagsrun.cpp's line counts those.)
void Say(uint32_t now) {
    struct Counts {
        int men[3] = {}, vehicles[3] = {};
    } c;
    for (int i = 0; i < g_list.count; ++i)
        ++(g_list.mark[i].vehicle ? c.vehicles : c.men)[g_list.mark[i].kind];
    static Counts s_was;
    if (g_said && (now - g_saidAt < kSayEveryMs || !std::memcmp(&c, &s_was, sizeof(c))))
        return;
    g_said = true, g_saidAt = now, s_was = c;
    char life[24] = "not told";
    if (g_list.life >= 0.0f)
        std::snprintf(life, sizeof(life), "%.0f %%", 100.0f * g_list.life);
    Log("Cabin's map: %d enemies, %d of the squad and %d friends on foot, %d, %d and %d vehicles; %d other players in the game's list, %d of them without a man, %d "
        "dead, %d not in the world, %d of no side, %d with no front, %d not as read; the own side %u, squad %u%s, the own vehicle %08X, its life %s",
        c.men[2], c.men[1], c.men[0], c.vehicles[2], c.vehicles[1], c.vehicles[0], g_list.players, g_list.manless, g_list.dead, g_list.away, g_list.sideless,
        g_list.frontless, g_list.broken, g_list.side, g_list.squad, g_list.squads ? "" : " (squads can't be told: friends)", g_list.vehicle, life);
}

}  // namespace

int Blips(const float* own, const float* ahead, cabin::Blip* out, int most) {
    if (!own || !ahead || !out || most <= 0 || !gamebuild::Known())
        return 0;
    if (!g_proved) {
        g_proof = cabinmen::Prove(Reader{}), g_proved = true;
        if (g_proof.failed)
            Log("Cabin's map: no marks on it: this bf3.exe's code isn't as read for %s", g_proof.failed);
    }
    if (g_proof.failed)
        return 0;
    const uint32_t now = GetTickCount();
    if (!g_looked || now - g_lookedAt >= kEveryMs) {
        g_there = cabinmen::Look(Reader{}, g_proof, g_types, g_list), g_looked = true, g_lookedAt = now;
        if (g_there)
            Say(now);
    }
    return g_there ? cabinmen::Turned(g_list, own, ahead, out, most) : 0;
}

bool OwnLife(float& share) {
    if (!g_there || !g_looked || GetTickCount() - g_lookedAt > kStaleMs || !(g_list.life >= 0.0f))
        return false;
    share = g_list.life;
    return true;
}

}  // namespace cabinmap
