// bfvr-sync's leveldata.lua, autoreload.lua, suppression.lua and gunfeel.lua (#139, #167) run in VU's own Lua (client\vubin\lua.dll) against a made-up game whose data is
// freed as a level ends: a reference still alive then, whoever holds it, is what crashed the server and the client (veniceext.dll+72E1F4). SKIPs
// without VU on this PC. The made-up game is only as true as its order of events: Level:Destroy, the data freed, Level:LoadResources, the partitions,
// Level:Loaded; and a round of the same map either loads its data anew or keeps it.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>

namespace {

int g_checks = 0, g_failed = 0;

void Check(bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
}

std::string ReadText(const char* path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

struct Case {
    const char* what;
    const char* lua;  // returns true, or anything else (told)
};

// The game: Ref is a script's reference to a piece of data; faults counts what would have crashed.
const char* const kGame = R"lua(
faults, heap, subs = 0, {}, {}
local Refs = { __gc = function(r) if r.d.freed then faults = faults + 1 end end }
Refs.__index = function(r, k)
    local d = rawget(r, 'd')
    if d.freed then faults = faults + 1; error('freed data read') end
    if k == 'Is' then return function(_, t) return d.type == t end end
    if k == 'MakeWritable' then return function() end end
    local v = d[k]
    if type(v) == 'table' and v.type then return ref(v) end
    return v
end
Refs.__newindex = function(r, k, v)
    local d = rawget(r, 'd')
    if d.freed then faults = faults + 1; error('freed data written') end
    d[k] = v
end
function ref(d) return setmetatable({ d = d }, Refs) end
local function cast(r) return ref(rawget(r, 'd')) end
FiringFunctionData, SoldierWeaponData, WeaponFiringData, GunSwayData = cast, cast, cast, cast
Events = { Subscribe = function(_, name, f) subs[name] = subs[name] or {}; table.insert(subs[name], f) end }
function fire(name, ...) for _, f in ipairs(subs[name] or {}) do f(...) end end
ResourceManager = { FindInstanceByGuid = function(_, p, i)
    local d = heap[p] and heap[p][i]
    return d and ref(d) or nil
end }
EntryInputActionEnum = { EIAReload = 1 }
local function sway()
    local d = { minAngleModifier = 1.5, maxAngleModifier = 0, increasePerShotModifier = 0.1, decreasePerSecondModifier = 1 }
    return { dispersionMod = d, recoilMagnitudeMod = 1, recoilAngleMod = 1.5, lagYawMod = 0, lagPitchMod = 0 }
end
local function scatter(a) return { minAngle = a, maxAngle = a * 2, increasePerShot = a / 10, decreasePerSecond = 5 } end
local function stance()
    local function kick(u) return { recoilAmplitudeMax = u * 10, recoilAmplitudeIncPerShot = u, horizontalRecoilAmplitudeIncPerShotMin = -u,
        horizontalRecoilAmplitudeIncPerShotMax = u, horizontalRecoilAmplitudeMax = u * 3, recoilAmplitudeDecreaseFactor = 9 } end
    return { noZoom = { recoil = kick(0.4), baseValue = scatter(2.5), moving = scatter(3), jumping = scatter(5) },
             zoom = { recoil = kick(0.2), baseValue = scatter(0.2), moving = scatter(1) } }
end
local function load(p, name)
    local shot = { type = 'FiringFunctionData', instanceGuid = p .. 'f', fireLogic = { alwaysAutoReload = true } }
    local firing = { type = 'WeaponFiringData', instanceGuid = p .. 'w', primaryFire = shot }
    local gun = { type = 'SoldierWeaponData', instanceGuid = p .. 'g', weaponFiring = firing }
    local s = { type = 'GunSwayData', instanceGuid = p .. 's', suppressionModifierUnzoomed = sway(), suppressionModifierZoomed = sway(),
        stand = stance(), crouch = stance(), prone = stance() }
    heap[p] = { [p .. 'f'] = shot, [p .. 'w'] = firing, [p .. 'g'] = gun, [p .. 's'] = s }
    local list = {}
    for _, d in pairs(heap[p]) do list[#list + 1] = ref(d) end
    fire('Partition:Loaded', { guid = p, name = name, instances = list })
end
function begin(level, guns) fire('Level:LoadResources', level); for _, g in ipairs(guns or {}) do load(g, 'weapons/' .. g .. '/' .. g) end; fire('Level:Loaded') end
function finish(keep)
    fire('Level:Destroy')
    if not keep then for _, p in pairs(heap) do for _, d in pairs(p) do d.freed = true end end; heap = {} end
end
function sweep() collectgarbage(); collectgarbage() end
local modules = {}
function require(name)
    local short = string.match(name, '([^/]+)$')
    if modules[short] == nil then modules[short] = _G['source_' .. short]() end
    return modules[short]
end
)lua";

const Case kCases[] = {
    {"1 another map: nothing held, nothing freed late", "begin('A', {'m16', 'm4'}); finish(); begin('B', {'ak'}); sweep(); return faults == 0 or faults .. ' faults'"},
    {"2 and the new map's guns are switched off", "begin('A', {'m16', 'm4'}); finish(); begin('B', {'ak'}); return heap.ak.akf.fireLogic.alwaysAutoReload == false and A.seen == 1 or A.seen"},
    {"3 the same map with its data loaded anew: nothing held, and off again",
     "begin('A', {'m16'}); finish(); begin('A', {'m16'}); sweep(); return faults == 0 and heap.m16.m16f.fireLogic.alwaysAutoReload == false or faults"},
    {"4 the same map with its data kept: 'on' still puts the game's own back",
     "begin('A', {'m16', 'm4'}); finish(true); begin('A'); local n = A.Set(false); sweep(); return faults == 0 and n == 2 and heap.m4.m4f.fireLogic.alwaysAutoReload == true or n"},
    {"5 and the suppression rule still reaches the guns",
     "begin('A', {'m16'}); finish(true); begin('A'); S.wanted = 0; S.Step(true); sweep(); "
     "return faults == 0 and S.failed == 0 and heap.m16.m16s.suppressionModifierZoomed.dispersionMod.minAngleModifier == 0 or S.failed"},
    {"6 the same map without a gun it had: a lookup that finds nothing, no fault",
     "begin('A', {'m16', 'm4'}); finish(); begin('A', {'m16'}); local n = A.Set(false); sweep(); return faults == 0 and n == 1 and L.lost > 0 or n .. ' ' .. faults"},
    {"7 a rule changed between the levels touches nothing", "begin('A', {'m16'}); finish(); A.Set(false); S.wanted = 0; S.Step(true); sweep(); return faults == 0 or faults"},
    {"7a a rule changed there is written once the same map's next round is there, no resources loaded in between",
     "begin('A', {'m16'}); finish(true); A.Set(false); S.wanted = 0; S.Step(true); fire('Level:Loaded'); S.Step(true); sweep(); "
     "return faults == 0 and S.failed == 0 and heap.m16.m16f.fireLogic.alwaysAutoReload == true and heap.m16.m16s.suppressionModifierZoomed.dispersionMod.minAngleModifier == 0"},
    {"9 the game's own recoil and hip spread out of a VR player's guns (#167): the climb 0, the hip's scatter the sights', the jump's left",
     "begin('A', {'m16'}); F.wanted.kick, F.wanted.spread = 0, 0; F.Step(true); local s = heap.m16.m16s.stand; local n = s.noZoom; "
     "return faults == 0 and F.failed == 0 and n.recoil.recoilAmplitudeIncPerShot == 0 and s.zoom.recoil.horizontalRecoilAmplitudeIncPerShotMax == 0 and "
     "n.recoil.recoilAmplitudeDecreaseFactor == 9 and n.baseValue.minAngle == 0.2 and n.moving.maxAngle == 2 and n.jumping.minAngle == 5 and "
     "heap.m16.m16s.prone.noZoom.baseValue.minAngle == 0.2 or F.Report()"},
    {"9a half of each, then the game's again to the bit, and nothing for a player without VR",
     "begin('A', {'m16'}); local s = heap.m16.m16s.stand; F.wanted.kick, F.wanted.spread = 0.5, 0.5; F.Step(false); local plain = s.noZoom.recoil.recoilAmplitudeIncPerShot; "
     "F.Step(true); local half, wide = s.noZoom.recoil.recoilAmplitudeIncPerShot, s.noZoom.baseValue.minAngle; F.wanted.kick, F.wanted.spread = 1, 1; F.Step(true); "
     "return plain == 0.4 and half == 0.2 and math.abs(wide - 1.35) < 1e-9 and s.noZoom.recoil.recoilAmplitudeIncPerShot == 0.4 and s.noZoom.baseValue.minAngle == 2.5 "
     "and s.zoom.baseValue.minAngle == 0.2 or F.Report()"},
    {"9b the next map's guns too, and the same map's next round, nothing held",
     "begin('A', {'m16'}); F.wanted.kick, F.wanted.spread = 0, 0; F.Step(true); finish(); begin('B', {'ak'}); local next = heap.ak.aks.stand.noZoom.recoil.recoilAmplitudeIncPerShot; "
     "finish(true); begin('B'); F.wanted.kick = 1; F.Step(true); sweep(); "
     "return faults == 0 and next == 0 and F.failed == 0 and heap.ak.aks.stand.noZoom.recoil.recoilAmplitudeIncPerShot == 0.4 or F.Report()"},
    {"8 ten rounds of two maps", "for i = 1, 10 do begin(i % 2 == 0 and 'A' or 'B', {'m16', 'm4'}); finish() end; sweep(); return faults == 0 and L.drops == 10 or faults"},
};

}  // namespace

int main() {
    const std::string mod = "server\\mods\\bfvr-sync\\ext\\";
    const std::string level = ReadText((mod + "Shared\\leveldata.lua").c_str()), reload = ReadText((mod + "Shared\\autoreload.lua").c_str()),
                      suppression = ReadText((mod + "Client\\suppression.lua").c_str()),
                      feel = ReadText((mod + "Client\\gunfeel.lua").c_str());
    const auto last = [](const std::string& text) {
        const size_t at = text.rfind("require('__shared/leveldata').Listen()");
        return at != std::string::npos && text.find("Subscribe(", at) == std::string::npos && text.find("\nrequire(", at + 1) == std::string::npos;
    };
    Check(!level.empty() && last(ReadText((mod + "Server\\__init__.lua").c_str())) && last(ReadText((mod + "Client\\__init__.lua").c_str())),
          "0 both sides listen for the level's end, after every other handler");

    // The mod's other scripts keep some in tables of their own: each field given a piece of data (by its type's cast, or by the names the firing data's
    // parts go by) must be let go of in that script's own Level:Destroy.
    std::string held;
    int fields = 0;
    std::error_code none;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(mod, none)) {
        const std::string text = ReadText(entry.path().string().c_str());
        const size_t from = text.find("Subscribe('Level:Destroy', function()"), to = from == std::string::npos ? from : text.find("\nend)", from);
        const std::string ending = from == std::string::npos ? "" : text.substr(from, to - from);
        static const std::regex cast(R"((\w+\.\w+)\s*=\s*\w+(?:Data|Blueprint|Asset)\()"), named(R"(\b((?:throw|bag|lab)\.(?:firing|shot|logic|deploy|projectile|data))\b)");
        for (const std::regex* rule : {&cast, &named})
            for (std::sregex_iterator it(text.begin(), text.end(), *rule), end; it != end; ++it) {
                ++fields;
                if (!std::regex_search(ending, std::regex("\\b" + std::regex_replace((*it)[1].str(), std::regex("\\."), "\\.") + "\\b[^=~\\n]*=[^=\\n]*\\bnil\\b")) &&
                    held.find((*it)[1].str()) == std::string::npos)
                    held += " " + entry.path().filename().string() + ": " + (*it)[1].str();
            }
    }
    Check(fields > 20 && held.empty(), "0a every piece of data kept in a script's own table is let go of as the level ends");
    if (!held.empty())
        printf("     %s\n", held.c_str());

    char* local = nullptr;
    size_t length = 0;
    _dupenv_s(&local, &length, "LOCALAPPDATA");
    const std::string folder = std::string(local ? local : "") + "\\VeniceUnleashed\\client\\vubin";
    free(local);
    SetDllDirectoryA(folder.c_str());
    HMODULE lua = LoadLibraryA((folder + "\\lua.dll").c_str());
    if (!lua) {
        printf("SKIP  1-9 VU's lua.dll isn't on this PC\n%d checks, %d failed\n", g_checks, g_failed);
        return g_failed != 0;
    }
    auto newState = reinterpret_cast<void*(__cdecl*)()>(GetProcAddress(lua, "?luaL_newstate@@YAPAUlua_State@@XZ"));
    auto libs = reinterpret_cast<void(__cdecl*)(void*)>(GetProcAddress(lua, "?luaL_openlibs@@YAXPAUlua_State@@@Z"));
    auto load = reinterpret_cast<int(__cdecl*)(void*, const char*, size_t, const char*, const char*)>(GetProcAddress(lua, "?luaL_loadbufferx@@YAHPAUlua_State@@PBDI11@Z"));
    auto call = reinterpret_cast<int(__cdecl*)(void*, int, int, int, intptr_t, void*)>(GetProcAddress(lua, "?lua_pcallk@@YAHPAUlua_State@@HHHHP6AH0HH@Z@Z"));
    auto text = reinterpret_cast<const char*(__cdecl*)(void*, int, size_t*)>(GetProcAddress(lua, "?lua_tolstring@@YAPBDPAUlua_State@@HPAI@Z"));
    if (!newState || !libs || !load || !call || !text) {
        Check(false, "VU's lua.dll has the functions this test calls");
        return 1;
    }
    const auto run = [&](const Case& c, bool listen) {
        void* state = newState();
        libs(state);
        const std::string chunk = std::string(kGame) + "function source_leveldata()\n" + level + "\nend\nfunction source_autoreload()\n" + reload +
                                  "\nend\nfunction source_suppression()\n" + suppression + "\nend\nfunction source_gunfeel()\n" + feel +
                                  "\nend\nA, S, L, F = require('__shared/autoreload'), require('suppression'), require('__shared/leveldata'), require('gunfeel')\n" +
                                  (listen ? "L.Listen()\n" : "") + "return tostring((function()\n" + c.lua + "\nend)())";
        const bool ran = load(state, chunk.data(), chunk.size(), "=leveldata", nullptr) == 0 && call(state, 0, 1, 0, 0, nullptr) == 0;
        const char* said = text(state, -1, nullptr);
        return std::string(ran ? "" : "error: ") + (said ? said : "nothing");
    };
    for (const Case& c : kCases) {
        const std::string said = run(c, true);
        Check(said == "true", c.what);
        if (said != "true")
            printf("      %s\n", said.c_str());
    }
    const std::string without = run(kCases[0], false);
    Check(without.find(" faults") != std::string::npos, "9 without the letting go the first check fails: the made-up game sees the crash");
    printf("      %s\n%d checks, %d failed\n", without.c_str(), g_checks, g_failed);
    return g_failed != 0;
}
