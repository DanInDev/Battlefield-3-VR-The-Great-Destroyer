// The server's pose relay thinned by distance (src/relayrules.h; docs/MULTIPLAYER.md "Scaling to 64"), and the server mod's Lua kept on the same
// numbers (server/mods/bfvr-sync/ext/Server/__init__.lua, read from the project's folder as the gate runs it).
//   r1 bots and the sender get nothing; a receiver with no soldier and one within kClose get every pose; to kNear all of a 30 a second client's,
//      half of a 60 a second one's
//   r2 between kNear and kFar one every kMidEvery s, past kFar one every kFarEvery s; the first pose to anyone at once; a few ms early still goes
//   r3 the poses a second at each distance from a 30 a second client: 30, 10, 3
//   r4 the budget: the plain relay's 18 MB/s at 64 VR players, and what thinning saves with a Conquest field's spread
//   r5 the Lua's RELAY_* numbers are the header's; its relay skips bots (onlineId ~= 0) and keeps the per-pair time
// The exit code is the failures.

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/relayrules.h"

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const std::string& what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
    if (!ok)
        ++g_failures;
}

std::string Fmt(const char* format, double a, double b = 0.0, double c = 0.0) {
    char text[200];
    std::snprintf(text, sizeof(text), format, a, b, c);
    return text;
}

// "local NAME = <number>" in the Lua: its number, NAN when it isn't there.
double LuaNumber(const std::string& lua, const char* name) {
    const std::string key = std::string("local ") + name + " = ";
    const size_t at = lua.find(key);
    if (at == std::string::npos)
        return NAN;
    return std::strtod(lua.c_str() + at + key.size(), nullptr);
}

}  // namespace

int main() {
    using namespace relayrules;

    Check(!Due(true, false, 5.0f, -1.0f) && !Due(false, true, 5.0f, -1.0f) && Due(false, false, -1.0f, 0.0f) && Due(false, false, 11.0f, 0.0f) &&
              Due(false, false, kClose, 0.0f) && Due(false, false, kNear, 0.0278f) && !Due(false, false, 29.0f, 0.0167f),
          "r1", "a bot and the sender: none; no soldier, 11 m and 12 m: every pose (0 s since the last); 30 m: one 28 ms later, not one 17 ms later");

    Check(!Due(false, false, 31.0f, 0.05f) && Due(false, false, 31.0f, 0.1f) && Due(false, false, 31.0f, 0.095f) && !Due(false, false, 150.0f, 0.2f) &&
              Due(false, false, 150.0f, 0.33f) && Due(false, false, 150.0f, -1.0f) && Due(false, false, kFar, 0.1f),
          "r2", "31 m: not after 0.05 s, after 0.1 s (and 5 ms early); 150 m: not after 0.2 s, after 0.33 s; the first at once; 100 m is mid");

    Check(PerSecond(10.0f) == 30.0f && std::fabs(PerSecond(50.0f) - 10.0f) < 0.01f && std::fabs(PerSecond(200.0f) - 1.0f / kFarEvery) < 0.01f,
          "r3", Fmt("poses a second: %.1f within 30 m, %.1f at 50 m, %.1f at 200 m", PerSecond(10.0f), PerSecond(50.0f), PerSecond(200.0f)));

    // 64 players all near: 64 x 63 x 30 x 150 B = 18.1 MB/s (MULTIPLAYER.md's sum). A Conquest Large field: a squad's 4 near each, a quarter of the
    // rest mid, the rest far (a guess until M3 measures it): 4/63 near.
    const float plain = Budget(64, 1.0f, 0.0f), spread = Budget(64, 4.0f / 63.0f, 0.25f), squad = Budget(4, 1.0f, 0.0f);
    Check(std::fabs(plain - 18144000.0f) < 1000.0f && spread < plain / 4.0f && std::fabs(squad - 54000.0f) < 1.0f && Budget(1, 1.0f, 0.0f) == 0.0f,
          "r4", Fmt("64 VR all near %.1f MB/s; spread over a Conquest map %.2f MB/s; M1's squad of 4 %.0f kB/s", plain / 1e6, spread / 1e6, squad / 1e3));

    std::ifstream file("server\\mods\\bfvr-sync\\ext\\Server\\__init__.lua", std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    const std::string lua = text.str();
    const double nearM = LuaNumber(lua, "RELAY_NEAR"), farM = LuaNumber(lua, "RELAY_FAR"), mid = LuaNumber(lua, "RELAY_MID_EVERY"),
                 farEvery = LuaNumber(lua, "RELAY_FAR_EVERY"), slack = LuaNumber(lua, "RELAY_SLACK"), closeM = LuaNumber(lua, "RELAY_CLOSE"), nearEvery = LuaNumber(lua, "RELAY_NEAR_EVERY");
    const bool same = closeM == kClose && std::fabs(nearEvery - kNearEvery) < 1e-6 && nearM == kNear && farM == kFar && std::fabs(mid - kMidEvery) < 1e-6 && std::fabs(farEvery - kFarEvery) < 1e-6 &&
                      std::fabs(slack - kSlack) < 1e-6;
    const bool skipsBots = lua.find("if other.onlineId ~= 0 then") != std::string::npos;
    const bool perPair = lua.find("sent[other.id] = now") != std::string::npos;
    Check(!lua.empty() && same && skipsBots && perPair, "r5",
          lua.empty() ? std::string("the Lua not read (run from the project's folder)")
                      : Fmt("the Lua: near %.0f, far %.0f, mid every %.2f", nearM, farM, mid) + Fmt(", far every %.2f, slack %.2f", farEvery, slack) +
                            (skipsBots ? "; bots skipped" : "; NO bot skip") + (perPair ? "; per pair" : "; NO per-pair time"));

    std::printf("%s: %d failed\n", g_failures ? "FAIL" : "PASS", g_failures);
    return g_failures;
}
