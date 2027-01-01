#include "menuview.h"
#include "posebridge.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

#include "bridgeline.h"
#include "buildinfo.h"
#include "config.h"
#include "gunwire.h"
#include <thread>

#include "input.h"
#include "log.h"
#include "hudparts.h"
#include "vrsettings_draw.h"
#include "objmarks.h"
#include "worldmarks_draw.h"
#include "radar.h"
#include "poserec.h"
#include "overlay.h"
#include "recoilrun.h"
#include "skin.h"
#include "throwwire.h"
#include "copybutton.h"

#include <fstream>
#include <iterator>
#include <vector>

namespace {

std::mutex g_lock;
std::string g_line;
ULONGLONG g_at = 0;
// The last minute of published lines (poserec.h), and a recording being played back instead of the headset's (under g_lock).
poserec::Ring g_ring;
std::vector<poserec::Line> g_replay;
unsigned long long g_replayLoop = 0;
ULONGLONG g_replayFrom = 0;

// A file beside this DLL (the live files' folder).
std::wstring Beside(const wchar_t* name) {
    HMODULE self = nullptr;
    wchar_t path[MAX_PATH]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&Beside), &self) ||
        !GetModuleFileNameW(self, path, MAX_PATH))
        return name;
    std::wstring dir(path);
    const size_t slash = dir.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : dir.substr(0, slash + 1)) + name;
}

// GET /record/save, /replay/start, /replay/stop (issue #66, #25): the body says what was done. Under g_lock.
std::string Recording(const char* request) {
    char said[200];
    if (std::strncmp(request, "GET /record/save", 16) == 0) {
        if (g_ring.Size() == 0)
            return "nothing to save: no pose published in the last minute (no headset session)";
        const std::string text = g_ring.Dump();
        std::ofstream file(Beside(L"poserec.txt"), std::ios::binary | std::ios::trunc);
        if (!file || !file.write(text.data(), static_cast<std::streamsize>(text.size())))
            return "poserec.txt couldn't be written";
        std::snprintf(said, sizeof(said), "saved %zu poses over %.1f s into poserec.txt", g_ring.Size(), g_ring.SpanMs() / 1000.0);
    } else if (std::strncmp(request, "GET /replay/start", 17) == 0) {
        std::ifstream file(Beside(L"poserec.txt"), std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        std::vector<poserec::Line> lines;
        std::string why;
        if (!file.is_open())
            return "no poserec.txt beside the DLL";
        if (!poserec::Read(text, lines, &why))
            return "poserec.txt not played: " + why;
        g_replay = std::move(lines);
        g_replayLoop = poserec::LoopMs(g_replay);
        g_replayFrom = GetTickCount64();
        std::snprintf(said, sizeof(said), "playing poserec.txt: %zu poses, a %.1f s loop, served as this player's pose", g_replay.size(),
                      g_replayLoop / 1000.0);
    } else {
        const bool was = !g_replay.empty();
        g_replay.clear();
        std::snprintf(said, sizeof(said), was ? "replay stopped: the headset's pose again" : "no replay running");
    }
    Log("Pose bridge: %s", said);
    return said;
}
std::atomic<unsigned> g_served{0};
std::atomic<bool> g_started{false};
std::atomic<bool> g_roundOver{false};
std::atomic<bool> g_seated{false};  // (GET /pose/seat: the player in a vehicle's seat, #24)
std::atomic<bool> g_pointsShown{true};  // (bfvr.sync points: GET /hud/points/<1|0>)
std::atomic<unsigned> g_magOuts{0}, g_magIns{0}, g_reloads{0}, g_shells{0}, g_glIns{0}, g_glOuts{0}, g_glMagIns{0}, g_glMagOuts[2]{};  // (shells #38; the M320's rounds #39)
copybutton::Button g_copy;  // (the settings panel's button; under g_copyLock)
std::mutex g_copyLock;
// The grenade's throw (#54): its line under g_lock, the server's answer (the seq answered, and whether written).
throwwire::Throw g_throw;
unsigned g_throwSeq = 0;
std::atomic<unsigned> g_throwAnswered{0};
std::atomic<bool> g_throwWritten{false};
std::atomic<ULONGLONG> g_polledAt{0};
std::atomic<bool> g_menuOpen{false}, g_screensTold{false};  // (GET /ui/screen/...: menuview.h, #102)
// The gun in hand's counts as the client Lua last told them (GET /ammo/state/...): loaded, spare, magazine size; -1 none.
// The oldest server mod this DLL works with (major, minor): 0.2 tells the grenades in /ammo/state and the directory's heartbeat.
constexpr int kServerModNeeded[2] = {0, 2};
std::atomic<int> g_srvVersion{0};  // the server's: major * 1000000 + minor * 1000 + patch; 0 not told
std::atomic<int> g_srvLoaded{-1}, g_srvSpare{-1}, g_srvCapacity{-1}, g_srvGrenades{-1};
std::atomic<bool> g_srvStraight{false};  // the gun in hand has its Straight Pull Bolt (#76)
std::atomic<int> g_launcherLoaded{-1}, g_launcherSpare{-1}, g_launcherHolds{-1};  // the launcher under the rifle (GET /ammo/launcher/..., #78); -1 none
// The soldier's slots as the client Lua last told them (GET /gun/slots/...; issue #30).
std::mutex g_slotsLock;
gunslots::Slots g_slots;
gunslots::Serials g_serials;  // (GET /gun/serials/...: which weapon each slot holds, #72)
bool g_slotsTold = false;
// The round's objectives as the client Lua last told them (GET /objectives/...: the scout's look's markers, objmarks.h).
std::mutex g_objLock;
objmarks::Round g_objectives;
ULONGLONG g_objAt = 0;
// The player's teammates as the client Lua last told them (GET /mates/...: the wrist minimap, radar.h); under g_objLock.
radar::Mates g_mates;
ULONGLONG g_matesAt = 0;

void Answer(SOCKET client) {
    // The request's first line is enough (GET /pose, /round/..., /ammo/tap from the Lua): read until the headers end or it's full.
    char request[bridgeline::kMost];
    int got = 0;
    DWORD timeout = 500;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
    while (got < static_cast<int>(sizeof(request)) - 1) {
        const int n = recv(client, request + got, static_cast<int>(sizeof(request)) - 1 - got, 0);
        if (n <= 0)
            break;
        got += n;
        request[got] = 0;
        if (std::strstr(request, "\r\n\r\n"))
            break;
    }
    request[got] = 0;
    if (bridgeline::Cut(request, static_cast<size_t>(got))) {
        static bool s_said = false;  // (this server's one thread)
        if (!std::exchange(s_said, true))
            Log("Pose bridge: a line of the client Lua's too long to read (over %u characters), not used: \"%.60s\" (said once)", static_cast<unsigned>(bridgeline::kMost), request);
        request[0] = 0;
    }
    std::string body;
    int status = 404;
    // The round's state from the server mod (issue #7): GET /round/over or /round/start.
    if (std::strncmp(request, "GET /round/over", 15) == 0 || std::strncmp(request, "GET /round/start", 16) == 0) {
        const bool over = request[11] == 'o';
        if (g_roundOver.exchange(over) != over)
            Log("Pose bridge: the server mod says the round %s", over ? "is over (the flat screen)" : "has started");
        status = 200;
        body = over ? "over" : "start";
    } else if (std::strncmp(request, "GET /ui/screen/", 15) == 0) {
        // The game's screen that came up, from the client Lua (hudelements.lua, issue #102).
        char name[64] = {};
        sscanf_s(request + 15, "%63[A-Za-z0-9_]", name, static_cast<unsigned>(sizeof(name)));
        g_screensTold = true;
        const menuview::Screen kind = menuview::Of(name);
        if (kind != menuview::Screen::kOther && g_menuOpen.exchange(kind == menuview::Screen::kMenu) != (kind == menuview::Screen::kMenu))
            Log("Pose bridge: the game's menu %s (its screen %s)", kind == menuview::Screen::kMenu ? "is up" : "is closed", name);
        status = 200;
        body = "ok";
    } else if (std::strncmp(request, "GET /ammo/tap", 13) == 0) {
        // The server mod couldn't set the gun's rounds (its reload off, or the gun's magazine not known there): the game's own reload.
        input::TapGameReload();
        Log("Pose bridge: the server mod hands the magazine back to the game's own reload (R tapped)");
        status = 200;
        body = "tap";
    } else if (std::strncmp(request, "GET /ammo/state/", 16) == 0) {
        // The gun in hand's counts (the client's loaded, the server's spare and magazine size), or "none" with no gun; a fourth number the hand
        // grenades left (the magazine glance's card, 2026-12-05; a Lua from before tells three: not told); a fifth 1 with a
        // Straight Pull Bolt on it (#76).
        int loaded = -1, spare = -1, capacity = -1, grenades = -1, straight = 0;
        const int read = std::sscanf(request + 16, "%d/%d/%d/%d/%d", &loaded, &spare, &capacity, &grenades, &straight);
        if (read < 3 || loaded < 0 || spare < 0 || capacity < 1)
            loaded = spare = capacity = -1;
        if (read < 4 || grenades < 0 || grenades > 99)
            grenades = -1;
        const bool changed = g_srvSpare.load() != spare || g_srvCapacity.load() != capacity || g_srvGrenades.load() != grenades;
        g_srvLoaded = loaded, g_srvSpare = spare, g_srvCapacity = capacity, g_srvGrenades = grenades;
        if (const bool now = read >= 5 && straight == 1 && capacity > 0; g_srvStraight.exchange(now) != now)
            Log("Pose bridge: the gun in hand %s", now ? "has a straight pull bolt" : "has no straight pull bolt");
        static ULONGLONG s_said = 0;
        if (changed && GetTickCount64() - s_said > 1000) {
            s_said = GetTickCount64();
            if (capacity > 0)
                Log("Pose bridge: the gun's counts from the server mod: %d loaded, %d spare, a magazine holds %d, %d grenades%s", loaded, spare,
                    capacity, grenades, grenades < 0 ? " (not told)" : "");
            else
                Log("Pose bridge: no gun's counts from the server mod (no gun in hand, or not a magazine gun)");
        }
        status = 200;
        body = "state";
    } else if (std::strncmp(request, "GET /ammo/launcher/", 19) == 0) {
        // The launcher under the rifle (#78): its rounds, the spare ones, how many it holds; or "none".
        int loaded = -1, spare = -1, holds = -1;
        if (std::sscanf(request + 19, "%d/%d/%d", &loaded, &spare, &holds) != 3 || loaded < 0 || spare < 0 || holds < 1)
            loaded = spare = holds = -1;
        const bool changed = g_launcherLoaded.exchange(loaded) != loaded;
        g_launcherSpare = spare, g_launcherHolds = holds;
        if (changed && holds > 0)
            Log("Pose bridge: the launcher under the rifle: %d loaded, %d spare, it holds %d", loaded, spare, holds);
        else if (changed)
            Log("Pose bridge: no launcher under the rifle now");
        status = 200;
        body = "launcher";
    } else if (std::strncmp(request, "GET /objectives/", 16) == 0) {
        // The round's objectives (Conquest's flags, Rush's M-COMs) from the client Lua, told every 2 s on a change; logged when their count, the
        // counts seen or our team change.
        objmarks::Round round;
        const bool ok = objmarks::Parse(request + 16, round);
        bool changed = false;
        if (ok) {
            std::lock_guard<std::mutex> hold(g_objLock);
            changed = !g_objAt || g_objectives.count != round.count || g_objectives.flagsSeen != round.flagsSeen ||
                      g_objectives.mcomsSeen != round.mcomsSeen || g_objectives.myTeam != round.myTeam;
            g_objectives = round;
            g_objAt = GetTickCount64();
        }
        if (ok && changed) {
            char list[900] = "";
            size_t used = 0;
            for (int i = 0; i < round.count && used + 96 < sizeof(list); ++i) {
                const objmarks::Objective& o = round.item[i];
                used += std::snprintf(list + used, sizeof(list) - used, "%s%s %c team %d%s at (%.0f, %.0f, %.0f)%s%s", i ? "; " : "", o.kind == 'M' ? "M-COM" : "flag",
                                      o.label, o.team, o.state == 'c' ? " held" : o.state == 'x' ? " changing hands" : "", o.pos[0], o.pos[1], o.pos[2],
                                      o.tag[0] ? " id " : "", o.tag);
            }
            Log("Pose bridge: the round's objectives from the client Lua: %d (capture points seen %d, M-COM stations %d; we are team %d)%s%s", round.count,
                round.flagsSeen, round.mcomsSeen, round.myTeam, round.count ? ": " : "", list);
        }
        if (!ok) {
            static ULONGLONG s_said = 0;
            if (GetTickCount64() - s_said > 5000) {
                s_said = GetTickCount64();
                char shown[161] = {};
                std::strncpy(shown, request + 16, 160);
                if (char* cut = std::strpbrk(shown, " \r\n"))
                    *cut = 0;
                Log("Pose bridge: the client Lua's objectives couldn't be read: \"%s\"", shown);
            }
        }
        status = ok ? 200 : 400;
        body = ok ? "objectives" : "bad";
    } else if (std::strncmp(request, "GET /mates/", 11) == 0) {
        // The living teammates (the wrist minimap, radar.h), told every 0.5 s on a change; their count logged when it changes.
        radar::Mates mates;
        const bool ok = radar::ParseMates(request + 11, mates);
        int before = -1;
        if (ok) {
            std::lock_guard<std::mutex> hold(g_objLock);
            before = g_matesAt ? g_mates.count : -1;
            g_mates = mates;
            g_matesAt = GetTickCount64();
        }
        if (ok && before != mates.count) {
            int squad = 0;
            for (int i = 0; i < mates.count; ++i)
                squad += mates.item[i].kind == 'S';
            Log("Pose bridge: the teammates from the client Lua: %d living (%d of them our squad)", mates.count, squad);
        }
        if (!ok) {
            static ULONGLONG s_said = 0;
            if (GetTickCount64() - s_said > 5000) {
                s_said = GetTickCount64();
                char shown[161] = {};
                std::strncpy(shown, request + 11, 160);
                if (char* cut = std::strpbrk(shown, " \r\n"))
                    *cut = 0;
                Log("Pose bridge: the client Lua's teammates line couldn't be read: \"%s\"", shown);
            }
        }
        status = ok ? 200 : 400;
        body = ok ? "mates" : "bad";
    } else if (worldmarks::Answer(request, status, body)) {
        // (people, hits, points and the prompt: worldmarks.h)
    } else if (std::strncmp(request, "GET /gun/slots/", 15) == 0) {
        // The soldier's slots from the client Lua (its own soldier's weaponsComponent): the slot in the hands and each slot's name.
        gunslots::Slots slots;
        const bool ok = gunslots::Parse(request + 15, slots);
        {
            std::lock_guard<std::mutex> hold(g_slotsLock);
            g_slots = slots;
            g_slotsTold = ok;
        }
        if (!ok) {
            static ULONGLONG s_said = 0;
            if (GetTickCount64() - s_said > 5000) {
                s_said = GetTickCount64();
                Log("Pose bridge: the client Lua's slots couldn't be read (a broken line): none taken");
            }
        }
        status = ok ? 200 : 400;
        body = ok ? "slots" : "bad";
    } else if (std::strncmp(request, "GET /gun/serials/", 17) == 0) {
        gunslots::Serials serials;
        const bool ok = gunslots::ParseSerials(request + 17, serials);
        {
            std::lock_guard<std::mutex> hold(g_slotsLock);
            g_serials = serials;
        }
        status = ok ? 200 : 400;
        body = ok ? "serials" : "bad";
    } else if (std::strncmp(request, "GET /mod/version/", 17) == 0) {
        // The server's bfvr-sync version, as its client Lua (downloaded from that server) tells it (docs/MULTIPLAYER.md: the same build on
        // every side). Logged on a change, with this DLL's commit; one older than kServerModNeeded is said loudly: its pose line or paths
        // may not match this DLL's.
        char version[17] = {};
        int n = 0;
        for (const char* c = request + 17; *c && n < 16 && ((*c >= '0' && *c <= '9') || *c == '.'); ++c)
            version[n++] = *c;
        static std::mutex s_versionLock;
        static std::string s_version;
        std::lock_guard<std::mutex> hold(s_versionLock);
        if (n > 0 && s_version != version) {
            s_version = version;
            int major = 0, minor = 0, patch = 0;
            std::sscanf(version, "%d.%d.%d", &major, &minor, &patch);
            g_srvVersion.store(major * 1000000 + minor * 1000 + patch, std::memory_order_relaxed);
            const bool old = major * 1000 + minor < kServerModNeeded[0] * 1000 + kServerModNeeded[1];
            Log("Pose bridge: the server runs bfvr-sync %s; this mod is %s%s", version, BF3VR_BUILD_TEXT,
                old ? " -- OLDER THAN THIS MOD NEEDS: ask the host to update the server's bfvr-sync (server\\vu-server.ps1 mod bfvr-sync)" : "");
        }
        status = n > 0 ? 200 : 400;
        body = n > 0 ? "version" : "bad";
    } else if (std::strncmp(request, "GET /recoil/", 12) == 0) {
        // The server's recoil multiplier (bfvr-sync 0.2.11, the host's launcher): told on joining, each spawn, every 30 s and at once on a change.
        char* end = nullptr;
        const float scale = std::strtof(request + 12, &end);
        const bool ok = end && end != request + 12 && (*end == ' ' || *end == '\0') && scale >= 0.0f && scale <= 3.0f;
        if (ok)
            recoilrun::SetServerScale(scale);
        status = ok ? 200 : 400;
        body = ok ? "recoil" : "bad";
    } else if (std::strncmp(request, "GET /feel/", 10) == 0) {
        // (bfvr-sync 0.2.43, the host's: how much of the drawn kick moves the shots, how much of the suppression's blur is drawn; told as the recoil is)
        float aim = -1.0f, blur = -1.0f;
        const bool ok = std::sscanf(request + 10, "%f/%f", &aim, &blur) == 2 && aim >= 0.0f && aim <= 1.0f && blur >= 0.0f && blur <= 1.0f;
        if (ok) {
            recoilrun::SetAimShare(aim);
            overlay::SetServerBlur(blur);
        }
        status = ok ? 200 : 400;
        body = ok ? "feel" : "bad";
    } else if (std::strncmp(request, "GET /gunmods/", 13) == 0) {
        // The attachments' part in the recoil of the gun in hand (bfvr-sync 0.2.37, #78): its size and its sideways part, on a change.
        float mag = 0.0f, side = 0.0f;
        const bool ok = std::sscanf(request + 13, "%f/%f", &mag, &side) == 2 && mag >= 0.0f && mag <= 3.0f && side >= 0.0f && side <= 3.0f;
        if (ok)
            recoilrun::SetGunMods(mag, side);
        status = ok ? 200 : 400;
        body = ok ? "gunmods" : "bad";
    } else if (std::strncmp(request, "GET /hud/without", 16) == 0) {
        // The HUD's own parts this player has by a gesture instead (objmarks.h kWithout): the client Lua takes them off the game's screens as they
        // come up (hudelements.lua).
        status = 200;
        body = hudparts::Without(objmarks::Without(vrsettings::On("panelgesture"), config::Get().togetherScoutLook), vrsettings::On);
        static std::string s_said;  // (this server's one thread)
        if (std::exchange(s_said, body) != body)
            Log("Pose bridge: the client Lua asked which parts of the game's HUD to leave out: %s", body.c_str());
    } else if (std::strncmp(request, "GET /copy/state/", 16) == 0) {
        const int said = copybutton::StateIn(request);
        if (said >= 0) {
            std::lock_guard<std::mutex> hold(g_copyLock);
            if (g_copy.state != said || g_copy.asked)
                Log("Copy of you: the server says %s", copybutton::kSays[said]);
            g_copy.Told(said);
        }
        status = said >= 0 ? 200 : 400;
        body = said >= 0 ? "copy" : "bad";
    } else if (std::strncmp(request, "GET /copy ", 10) == 0) {
        const int metres = vrsettings::Value("panelcopyfar", 4);
        const bool fire = vrsettings::On("panelcopyshoot");
        std::lock_guard<std::mutex> hold(g_copyLock);
        status = 200;
        body = copybutton::Line(g_copy, metres, fire);
    } else if (std::strncmp(request, "GET /look/flares", 16) == 0) {
        // Whether this player wants the game's lens flares and its lights' glare drawn (#166): the client Lua takes them out of the game's data (glare.lua).
        const bool flare = vrsettings::On("panelflare"), glare = vrsettings::On("panelglare");
        status = 200;
        body = std::string("flares ") + (flare ? "1 " : "0 ") + (glare ? "1" : "0");
        static std::atomic<bool> s_said{false};
        if (!s_said.exchange(true))
            Log("Pose bridge: the client Lua asked for the flares: lens flares %s, flashlights' and lasers' glare %s", flare ? "drawn" : "left out", glare ? "drawn" : "left out");
    } else if (std::strncmp(request, "GET /hud/points/", 16) == 0) {
        // The server's points switch (bfvr-sync 0.2.14, issue #68): told on joining, each spawn, every 30 s and at once on a change.
        const char v = request[16];
        const bool ok = (v == '0' || v == '1') && (request[17] == ' ' || request[17] == '\0');
        if (ok && g_pointsShown.exchange(v == '1') != (v == '1'))
            Log("Pose bridge: the server %s the game's points and kill messages in the eyes (bfvr.sync points)", v == '1' ? "shows" : "leaves out");
        status = ok ? 200 : 400;
        body = ok ? "points" : "bad";
    } else if (std::strncmp(request, "GET /throwready/", 16) == 0) {
        // (#54: the client Lua's answer for a throw: GET /throwready/<seq>/<1|0>, 1 our server wrote it into the M67's shot)
        unsigned seq = 0;
        int written = 0;
        if (std::sscanf(request + 16, "%u/%d", &seq, &written) == 2 && seq) {
            g_throwWritten.store(written == 1);
            g_throwAnswered.store(seq);
        }
        status = 200;
        body = "throwready";
    } else if (std::strncmp(request, "GET /hit/", 9) == 0) {
        // A hit taken, as the client Lua's health watch saw it (its damage in whole points): a pulse in both hands.
        const int damage = std::atoi(request + 9);
        if (damage > 0 && damage <= 1000) {
            input::HitPulse(static_cast<float>(damage));
            static ULONGLONG s_said = 0;
            if (GetTickCount64() - s_said > 2000) {
                s_said = GetTickCount64();
                Log("Pose bridge: a hit of %d taken (the server mod's health watch): a pulse in both hands", damage);
            }
        }
        status = 200;
        body = "hit";
    } else if (std::strncmp(request, "GET /gun HTTP", 13) == 0 || std::strcmp(request, "GET /gun") == 0) {
        // Where the drawn gun is against the game's own (gunwire.h, #78): asked each frame while the gun carries a light or a laser.
        float delta[16], own[12];
        char line[256];
        if (skin::GunDeltaWorld(delta) && skin::GameGunBody(own) && gunwire::Format(line, sizeof(line), delta, own)) {
            body = line;
            status = 200;
        } else {
            status = 503;
        }
    } else if (std::strncmp(request, "GET /pose", 9) == 0) {
        g_polledAt.store(GetTickCount64());
        const bool seated = std::strncmp(request, "GET /pose/seat", 14) == 0;
        if (g_seated.exchange(seated) != seated)
            Log("Pose bridge: %s", seated ? "in a vehicle's seat: the head's turn sent as the picture shows it" : "out of the seat: the head's turn sent from the aim");
        std::lock_guard<std::mutex> hold(g_lock);
        const bool replaying = !g_replay.empty();
        if (replaying || (!g_line.empty() && GetTickCount64() - g_at < 500)) {
            char counts[256];
            int n = std::snprintf(counts, sizeof(counts), "\nammo %u %u %u %u %u %u %u %u %u\n", g_magOuts.load(), g_magIns.load(), g_reloads.load(),
                                  g_shells.load(), g_glIns.load(), g_glOuts.load(), g_glMagOuts[0].load(), g_glMagOuts[1].load(), g_glMagIns.load());
            if (n <= 0 || !throwwire::Format(counts + n, sizeof(counts) - n, g_throwSeq, g_throw))
                counts[n > 0 ? n - 1 : 0] = 0;  // (the throw's line only when it fits: the ammo line's as before)
            body = (replaying ? g_replay[poserec::At(g_replay, GetTickCount64() - g_replayFrom, g_replayLoop)].text : g_line) + counts;
            status = 200;
        } else {
            status = 503;
            // (no pose: no headset session, the bench. The throw's line still goes, alone, so a throw reaches our server without a pose, #54)
            char line[96];
            if (throwwire::Format(line, sizeof(line), g_throwSeq, g_throw))
                body = line;
        }
    } else if (std::strncmp(request, "GET /record/save", 16) == 0 || std::strncmp(request, "GET /replay/", 12) == 0) {
        std::lock_guard<std::mutex> hold(g_lock);
        body = Recording(request);
        status = 200;
    }
    char head[160];
    const int headLength = std::snprintf(head, sizeof(head),
                                         "HTTP/1.1 %d %s\r\nContent-Type: text/plain\r\nContent-Length: %u\r\nConnection: close\r\n\r\n", status,
                                         status == 200 ? "OK" : status == 503 ? "No pose" : "Not Found", static_cast<unsigned>(body.size()));
    send(client, head, headLength, 0);
    if (!body.empty())
        send(client, body.data(), static_cast<int>(body.size()), 0);
    shutdown(client, SD_SEND);
    closesocket(client);
    if (status == 200)
        ++g_served;
}

void Serve(unsigned short port) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        Log("Pose bridge: Winsock didn't start: the others won't see this player's head and hands");
        return;
    }
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_port = htons(port);
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // this PC alone
    if (listener == INVALID_SOCKET || bind(listener, reinterpret_cast<sockaddr*>(&at), sizeof(at)) != 0 || listen(listener, 4) != 0) {
        Log("Pose bridge: 127.0.0.1:%u can't be listened on (%d; another program has it?): the others won't see this player's head and hands",
            port, WSAGetLastError());
        if (listener != INVALID_SOCKET)
            closesocket(listener);
        return;
    }
    Log("Pose bridge: serving this player's pose on 127.0.0.1:%u/pose for the server mod (bfvr-sync)", port);
    for (;;) {
        SOCKET client = accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET)
            continue;
        Answer(client);
    }
}

}  // namespace

namespace posebridge {

void Start(unsigned short port) {
    if (g_started.exchange(true))
        return;
    std::thread(Serve, port).detach();
}

void Publish(const char* line, int length) {
    std::lock_guard<std::mutex> hold(g_lock);
    g_line.assign(line, static_cast<size_t>(length));
    g_at = GetTickCount64();
    g_ring.Push(g_at, g_line);
}

unsigned Served() { return g_served.load(); }

void NoteMagazine(bool in) {
    ++(in ? g_magIns : g_magOuts);
}

unsigned MagazinesOut() {
    return g_magOuts.load();
}

void NoteReload() {
    ++g_reloads;
}

void NoteShell() {
    ++g_shells;
}

void NoteUnderbarrel(bool in) {
    ++(in ? g_glIns : g_glOuts);
}

bool LauncherMagazineCounted() {
    return g_srvVersion.load(std::memory_order_relaxed) >= 2038;  // 0.2.38
}

void NoteLauncherMagazine(bool in, int chambered) {
    ++(in ? g_glMagIns : g_glMagOuts[chambered > 0 ? 1 : 0]);
}

bool ServerLauncher(int& loaded, int& spare, int& holds) {
    holds = g_launcherHolds.load();
    loaded = g_launcherLoaded.load();
    spare = g_launcherSpare.load();
    return holds > 0 && loaded >= 0 && spare >= 0 && PolledWithin(3000);
}

bool Seated() {
    return g_seated.load(std::memory_order_relaxed);
}

unsigned NoteThrow(float velocityLeft, float velocityUp, float velocityForward, float offsetLeft, float offsetUp, float offsetForward, int what) {
    std::lock_guard<std::mutex> hold(g_lock);
    g_throw = throwwire::Throw{{velocityLeft, velocityUp, velocityForward}, {offsetLeft, offsetUp, offsetForward}, what};
    return ++g_throwSeq;
}

unsigned ThrowAnswer(bool* written) {
    if (written)
        *written = g_throwWritten.load();
    return g_throwAnswered.load();
}

bool ServerAmmo(int& loaded, int& spare, int& capacity) {
    capacity = g_srvCapacity.load();
    loaded = g_srvLoaded.load();
    spare = g_srvSpare.load();
    return capacity > 0 && loaded >= 0 && spare >= 0 && PolledWithin(3000);
}

bool ServerAmmoTold(int& loaded, int& spare, int& capacity) {
    capacity = g_srvCapacity.load();
    loaded = g_srvLoaded.load();
    spare = g_srvSpare.load();
    return capacity > 0 && loaded >= 0 && spare >= 0;
}

int ServerGrenades() { return g_srvGrenades.load(); }
bool ServerStraightPull() { return g_srvStraight.load(); }

uint32_t GunSerial(int slot) {
    std::lock_guard<std::mutex> hold(g_slotsLock);
    return slot >= 0 && slot < gunslots::kSlots ? g_serials.of[slot] : 0u;
}

bool GunSlots(gunslots::Slots& out) {
    std::lock_guard<std::mutex> hold(g_slotsLock);
    out = g_slots;
    return g_slotsTold && PolledWithin(3000);
}

bool GunSlotsTold(gunslots::Slots& out) {
    std::lock_guard<std::mutex> hold(g_slotsLock);
    out = g_slots;
    return g_slotsTold;
}

bool PolledWithin(unsigned ms) {
    const ULONGLONG at = g_polledAt.load();
    return at && GetTickCount64() - at < ms;
}

bool RoundOver() { return g_roundOver.load(); }
bool MenuOpen() { return g_menuOpen.load(); }
bool ScreensTold() { return g_screensTold.load(); }

void CopyClicked() {
    std::lock_guard<std::mutex> hold(g_copyLock);
    g_copy.Ask(g_copy.NextHow(), GetTickCount64());
    Log("Copy of you: %s asked for", copybutton::kSays[g_copy.how]);
}
void CopyAgain() {
    std::lock_guard<std::mutex> hold(g_copyLock);
    if (g_copy.On())
        g_copy.Ask(g_copy.asked || g_copy.state == copybutton::kWaiting ? g_copy.how : g_copy.state, GetTickCount64());
}
int CopyShown() {
    std::lock_guard<std::mutex> hold(g_copyLock);
    return g_copy.Shown(GetTickCount64());
}

bool PointsShown() { return g_pointsShown.load() && vrsettings::On("panelpoints"); }

bool Objectives(objmarks::Round& out, unsigned maxAgeMs) {
    std::lock_guard<std::mutex> hold(g_objLock);
    if (!g_objAt || GetTickCount64() - g_objAt > maxAgeMs)
        return false;
    out = g_objectives;
    return true;
}

bool Mates(radar::Mates& out, unsigned maxAgeMs) {
    std::lock_guard<std::mutex> hold(g_objLock);
    if (!g_matesAt || GetTickCount64() - g_matesAt > maxAgeMs)
        return false;
    out = g_mates;
    return true;
}

}  // namespace posebridge
