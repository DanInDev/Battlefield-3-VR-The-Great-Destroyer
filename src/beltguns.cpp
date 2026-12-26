#include "beltguns.h"

#include <atomic>
#include <cstring>

#include "emptymag.h"
#include "handmag.h"
#include "lidmounts.h"
#include "lidsign.h"
#include "log.h"

namespace {
std::atomic<bool> g_lidRides{lidmounts::kOnByDefault}, g_emptyStays{emptymag::kOnByDefault}, g_lidSign{lidsign::kOnByDefault};
lidsign::Seen g_lid;  // (the render thread's)
}  // namespace

namespace beltguns {

void ReadWords(char* text) {
    bool rides = lidmounts::kOnByDefault, stays = emptymag::kOnByDefault, sign = lidsign::kOnByDefault;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (lidmounts::Line(line, rides) || emptymag::Line(line, stays) || lidsign::Line(line, sign))
            std::memset(line, ' ', n && line[n - 1] == '\r' ? n - 1 : n);
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    static bool s_said = false;
    if (g_lidRides.exchange(rides, std::memory_order_relaxed) != rides || !s_said)
        Log("Belt guns: what hangs on a feed cover %s", rides ? "goes up with it on the PKP, the M249 and the M240 (the PKP's rear sight, any sight: weapon.txt lidrides 1, the default)"
                                                              : "as before (weapon.txt lidrides 0): the PKP's rear sight and sights on the PKP and the M240 stay where the shut cover had them");
    if (g_emptyStays.exchange(stays, std::memory_order_relaxed) != stays || !s_said)
        Log("Magazines: an empty one pulled off by hand %s", stays ? "goes home again only once it has been 25 cm off (weapon.txt emptystays 1, the default)"
                                                                   : "goes home again from near the well, as before (weapon.txt emptystays 0)");
    if (g_lidSign.exchange(sign, std::memory_order_relaxed) != sign || !s_said)
        Log("Belt guns: a box taken hold of or brought to one with its feed cover shut: %s", sign ? "\"LIFT THE LID\" by the cover, till it has been lifted once (weapon.txt lidsign 1, the default; tips 0: none)"
                                                                               : "nothing said, as before (weapon.txt lidsign 0)");
    s_said = true;
}

bool EmptyStays() { return g_emptyStays.load(std::memory_order_relaxed); }
void SayStays(const char* who) { Log("%s: an empty one, near the well again before it was %.0f cm off: it stays in the hand (let go of it falls)", who, emptymag::kAway * 100.0f); }

void SeeLid(const handmag::Frame& f, const handmag::Result& r) {
    g_lid = {};
    const handmag::BeltGun* const belt = f.gun ? f.gun->belt : nullptr;
    if (!belt || !(belt->lidOpen > 0.0f) || !f.gunTracked || !g_lidSign.load(std::memory_order_relaxed))
        return;
    g_lid.belt = true, g_lid.up = r.lid > 0.5f * belt->lidOpen;
    g_lid.boxNear = r.mag && r.holding && !r.hideSeated && lidsign::Apart(f.gunPose, r.magPose, f.gun->top) < lidsign::kNear;
    g_lid.boxTried = r.lidFirst && f.spare, g_lid.dry = f.dry;  // (with no rounds left for it another box is no help)
    lidsign::PlaceOf(f.gunPose, belt->lidGrab, g_lid.at);
}
lidsign::Seen TakeLid() {
    const lidsign::Seen s = g_lid;
    g_lid = {};
    return s;
}

bool LidRides() { return g_lidRides.load(std::memory_order_relaxed); }
bool LidRides(unsigned body) { return LidRides() && lidmounts::GunOf(body); }

bool OnLid(unsigned body, unsigned count, unsigned start, const float* lidOnFrame, const float* boneOnFrame, bool first) {
    if (!LidRides())
        return false;
    const lidmounts::Mount* const m = lidmounts::On(body, lidOnFrame, boneOnFrame);
    const bool leaf = first && !m && lidmounts::Leaf(body, count, start);
    if (!m && !leaf)
        return false;
    // (Each draw once a launch: the render thread's alone, under the hands' lock.)
    static unsigned s_said[24][3] = {};
    static int s_count = 0;
    for (int i = 0; i < s_count; ++i)
        if (s_said[i][0] == body && s_said[i][1] == count && s_said[i][2] == start)
            return m != nullptr;
    if (s_count < 24) {
        s_said[s_count][0] = body, s_said[s_count][1] = count, s_said[s_count++][2] = start;
        const char* const gun = lidmounts::GunOf(body)->name;
        if (m) {
            Log("Belt guns: the %s's feed cover up by hand: draw %u/%u goes up with it (%s, on the cover %.4f %.4f %.4f)", gun, count, start, m->what, m->at[0], m->at[1], m->at[2]);
        } else {
            const float off = lidmounts::OffOf(lidmounts::kPkpMounts[0], lidOnFrame, boneOnFrame);
            if (off < 100.0f)
                Log("Belt guns: the PKP's rear sight (draw %u/%u) is %.1f mm off its place on the cover: left where the game has it", count, start, off * 1000.0f);
            else
                Log("Belt guns: the PKP's rear sight (draw %u/%u) isn't turned as the cover: left where the game has it", count, start);
        }
    }
    return m != nullptr;
}

}  // namespace beltguns
