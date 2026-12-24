// src/gunslots.h without the game (issue #30): the client Lua's GET /gun/slots/<current>/<names> as the VR mod reads it.
//   s1 the bench's US Assault: slot 0 in the hands, the M16A4 and the M1911 in slots 0 and 1, gadgets in 2 and 5, the rest empty
//   s2 "none" (no soldier): current -1, every name empty
//   s3 fewer than ten names: the rest empty; one name alone
//   s4 a name longer than the room: cut, ended
//   s5 broken lines refused, "none" left: no slash, a slot past 9 or below -1, eleven names, a control letter (DEL, a tab) inside a name,
//      no number, nothing at all (a space ends the request's path: s6)
//   s6 the request line's end: the path stops at its space (" HTTP/1.1") or a line's end
//   s7 percent-encoded as VU's HTTP client sends it (%7C for '|'); a broken escape, or one that makes a space or a control letter, refused
//   s9 GET /gun/serials/: which weapon each slot holds, ten numbers
//   s10 the server mod's version the same in mod.json, its server part and its client part (the client's stood at 0.2.24 for nine versions)
// The exit code is the failures.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/gunslots.h"

namespace {

int g_failures = 0;
void Check(bool ok, const char* id, const char* what) {
    std::printf("%-3s %s  %s\n", id, ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}

std::string VersionIn(const char* file, const char* before, char end) {  // what stands between them, "" if it isn't there
    const std::string path = std::string(__FILE__);
    const std::string root = path.substr(0, path.find_last_of("\\/") + 1) + "../server/mods/bfvr-sync/";
    std::ifstream in(root + file, std::ios::binary);
    const std::string all{std::istreambuf_iterator<char>(in), {}};
    const size_t at = all.find(before);
    if (at == std::string::npos)
        return "";
    const size_t from = at + std::strlen(before), to = all.find(end, from);
    return to == std::string::npos ? "" : all.substr(from, to - from);
}

bool AllEmpty(const gunslots::Slots& s, int from) {
    for (int i = from; i < gunslots::kSlots; ++i)
        if (s.name[i][0])
            return false;
    return true;
}

}  // namespace

int main() {
    using gunslots::Parse;
    using gunslots::Slots;
    {
        Slots s;
        const bool ok = Parse("0/Weapons/M16A4/M16A4|Weapons/M1911/M1911_Tactical|Weapons/Gadgets/Medikit/Medikit|||Weapons/Gadgets/Defibrillator/Defibrillator||||", s);
        Check(ok && s.current == 0 && !std::strcmp(s.name[0], "Weapons/M16A4/M16A4") && !std::strcmp(s.name[1], "Weapons/M1911/M1911_Tactical") &&
                  !std::strcmp(s.name[2], "Weapons/Gadgets/Medikit/Medikit") && !s.name[3][0] && !s.name[4][0] &&
                  !std::strcmp(s.name[5], "Weapons/Gadgets/Defibrillator/Defibrillator") && AllEmpty(s, 6),
              "s1", "US Assault: slot 0 in the hands, the M16A4 in 0, the M1911 in 1, gadgets in 2 and 5, the rest empty");
    }
    {
        Slots s;
        s.current = 4;
        const bool ok = Parse("none", s);
        Check(ok && s.current == -1 && AllEmpty(s, 0), "s2", "\"none\": no slot in the hands, every name empty");
    }
    {
        Slots s;
        const bool a = Parse("1/Weapons/M249/M249|Weapons/Glock17/Glock17", s);
        const bool aOk = a && s.current == 1 && !std::strcmp(s.name[0], "Weapons/M249/M249") && !std::strcmp(s.name[1], "Weapons/Glock17/Glock17") &&
                         AllEmpty(s, 2);
        const bool b = Parse("-1/", s);
        Check(aOk && b && s.current == -1 && AllEmpty(s, 0), "s3", "two names: the rest empty; \"-1/\": none in the hands, no names");
    }
    {
        Slots s;
        const std::string longName(100, 'x');
        const bool ok = Parse(("0/" + longName + "|Weapons/M9/M9").c_str(), s);
        Check(ok && std::strlen(s.name[0]) == gunslots::kName - 1 && !std::strcmp(s.name[1], "Weapons/M9/M9"), "s4",
              "a 100-letter name cut to 47 and ended, the next name whole");
    }
    {
        const char* broken[] = {"0Weapons/M16A4/M16A4", "10/Weapons/M16A4/M16A4", "-2/x", "0/a|b|c|d|e|f|g|h|i|j|k", "0/Weapons/M16\x7F" "A4", "0/Wea\tpons",
                                "/Weapons/M16A4/M16A4", "", "x/y", "123/a"};
        int refused = 0, leftNone = 0;
        for (const char* text : broken) {
            Slots s;
            s.current = 3;
            std::strcpy(s.name[0], "left over");
            refused += !Parse(text, s);
            leftNone += s.current == -1 && AllEmpty(s, 0);
        }
        char said[96];
        std::snprintf(said, sizeof(said), "broken lines refused, \"none\" left: %d and %d of 10", refused, leftNone);
        Check(refused == 10 && leftNone == 10, "s5", said);
        Slots s;
        Check(!Parse(nullptr, s) && s.current == -1, "s5b", "no text: refused");
    }
    {
        Slots s;
        const bool a = Parse("0/Weapons/M16A4/M16A4|Weapons/M9/M9 HTTP/1.1\r\nHost: 127.0.0.1", s);
        const bool aOk = a && !std::strcmp(s.name[1], "Weapons/M9/M9") && AllEmpty(s, 2);
        const bool b = Parse("none HTTP/1.1", s);
        Check(aOk && b && s.current == -1, "s6", "the path stops at the request line's space");
    }
    {
        // s7: as VU's Net:GetHTTPAsync sends it (the bench, 2026-12-02: the separators came as %7C and the whole line read as one name).
        Slots s;
        const bool a = Parse("0/Weapons/M16A4/M16A4%7CWeapons/M1911/M1911%7c%7C%7C%7CWeapons/Gadgets/Medikit/Medikit%7C%7C%7C%7C HTTP/1.1", s);
        const bool aOk = a && s.current == 0 && !std::strcmp(s.name[0], "Weapons/M16A4/M16A4") && !std::strcmp(s.name[1], "Weapons/M1911/M1911") &&
                         !s.name[2][0] && !std::strcmp(s.name[5], "Weapons/Gadgets/Medikit/Medikit") && AllEmpty(s, 6);
        int refused = 0;
        for (const char* text : {"0/a%7", "0/a%zz", "0/a%20b", "0/a%0Ab", "0/a%7Fb"})
            refused += !Parse(text, s);
        char said[160];
        std::snprintf(said, sizeof(said), "percent-encoded: %%7C and %%7c as '|', the names whole (%s); a broken or a space/control escape refused: %d of 5",
                      aOk ? "yes" : "NO", refused);
        Check(aOk && refused == 5, "s7", said);
    }
    {
        // s8 (#116): the M416's magazine from the pouch on a server waits for the same gun in the hands 1.5 s, by the told slot and its name.
        gunslots::Steady s;
        const bool nothing = !s.For(5000, 1500);
        s.See(0, "Weapons/M416/M416", 10000);
        const bool early = !s.For(11499, 1500), due = s.For(11500, 1500);
        s.See(0, "Weapons/M416/M416", 12000);
        const bool same = s.For(12000, 1500);
        s.See(1, "Weapons/M9/M9", 12100);
        s.See(0, "Weapons/M416/M416", 12200);
        const bool back = !s.For(13000, 1500) && s.For(13700, 1500);
        s.See(0, "Weapons/M4A1/M4A1", 14000);
        const bool other = !s.For(14100, 1500);
        s.See(-1, nullptr, 16000);
        const bool none = !s.For(99999, 1500);
        const std::string longName(100, 'x');
        s.See(0, longName.c_str(), 20000);
        s.See(0, longName.c_str(), 21000);
        const bool cut = s.For(21500, 1500);
        Check(nothing && early && due && same && back && other && none && cut, "s8",
              "the gun in the hands steady 1.5 s by slot and name; a switch, another gun in the slot or none starts it again; a cut name stays the same");
    }
    {
        gunslots::Serials n;
        const bool ok = gunslots::ParseSerials("0.7.4294967295.0.0.0.0.0.0.12 HTTP/1.1", n) && n.of[0] == 0 && n.of[1] == 7 && n.of[2] == 4294967295u && n.of[9] == 12;
        int refused = 0;
        for (const char* bad : {"", "1.2.3", "0.0.0.0.0.0.0.0.0.4294967296", "0.0.0.0.0.0.0.0.0.0.0", "0.0.0.0.0.0.0.0.0.x", "0..0.0.0.0.0.0.0.0", "-1.0.0.0.0.0.0.0.0.0"})
            refused += !gunslots::ParseSerials(bad, n) && n.of[1] == 0;
        Check(ok && refused == 7 && !gunslots::ParseSerials(nullptr, n), "s9", "which weapon each slot holds: ten numbers; anything else refused, none kept");
    }
    {
        const std::string mod = VersionIn("mod.json", "\"Version\": \"", '"'), server = VersionIn("ext/Server/__init__.lua", "local MOD_VERSION = '", '\''),
                          client = VersionIn("ext/Client/__init__.lua", "local MOD_VERSION = '", '\'');
        Check(!mod.empty() && mod == server && mod == client, "s10", ("the server mod's version: mod.json " + mod + ", its server part " + server + ", its client part " + client).c_str());
    }
    std::printf("%d failed\n", g_failures);
    return g_failures;
}
