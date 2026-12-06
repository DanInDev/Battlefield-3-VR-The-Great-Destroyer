# The BF3 VR launcher: campaign and together in one place (design, 2026-12-06)

The owner, 2026-12-06: "the BF3 VR launcher, Venice Unleashed merged / server browser". This is how it would work, what the
safety rules allow as they stand, and how we test with other VR players. The first slice is built; the phases at the end
are the issues. (Phases 1 and 3 started 2026-12-06: "Built" below.)

## What exists today

| Piece | Where | What it does |
| --- | --- | --- |
| Campaign start | `Start BF3 VR.bat` → `tools/launch_vr.ps1` (774 lines) | checks, the game's graphics (`gamesettings.ps1`), sounds on first start, injector, Battlelog's campaign |
| Together join | `Join BF3 VR.bat` → `together/join.ps1` | a pasted `vu://join/<guid>/<password>` link: the server into `bf3vr.ini [together] servers`, graphics (#65), SteamVR, injector `--together`, the VU client with the link |
| Hosting | `server/vu-server.ps1` | setup, start (unlisted, passworded), bots, the bfvr-sync mod, rcon, `invite` (the link into `invite.txt`) |
| Owner's test start | `%LOCALAPPDATA%\bf3vr-together\start-test.ps1` | the server if down, SteamVR, `vu-server.ps1 join -Mod` |
| BF4-VR's launcher | `..\..\bf4-vr\src\launcher` (C++, ~2900 lines: install, update, play mode, VR setup, settings view, theme) | the model to port: a real window instead of scripts |

## How it would work

One window (a port of BF4-VR's launcher, x86 or x64, no game code in it), three pages:

1. **Campaign**: what `launch_vr.ps1` does today, behind a Play button (the script stays as the engine until the port has
   each step).
2. **Together**: the servers this player may join, each with a Join button:
   - **Hosted here**: our own server (`vu-server.ps1`): Start / Stop / Bots / Copy invite. Status from RCON on this PC
     (players, VR players from `bfvr.sync stats`, the map).
   - **Invited**: servers whose invite link the player pasted or clicked (`vu://join` links handed out by their hosts).
     The link's password is kept with Windows' per-user encryption (DPAPI), never in `bf3vr.ini`, never shown again,
     never logged (SAFETY 3). Join = what `join.ps1` does now: the server added to `[together] servers`, the graphics, SteamVR,
     injector, the client with the link.
   - A server's live state (map, players, VR players) needs an answer from it before joining. Unlisted VU servers aren't in
     VU's own browser; RCON needs the host's admin password. So the server mod would tell it: bfvr-sync answers a small
     status request from clients that know the server (see "Status without RCON" below), or the host's launcher publishes it.
3. **Settings**: `bf3vr.ini` and the live switches with explanations (BF4-VR's settings view and its catalog; #26 is the
   in-headset half).

What it never does: list or join public VU servers or official BF3 multiplayer, weaken the injector's or the DLL's guards
(`campaign.h`, `together.h`: the mod loads only for a server in `[together] servers`), or show, print or upload a password.

### Status without RCON (research)

- **Option A, nothing outside:** "Invited" servers show their last-known state only (when this player last joined).
  Simple, needs no service, but no live list.
- **Option B, the host's server says it:** VeniceEXT server Lua can make outbound HTTP (`Net:GetHTTPAsync`). bfvr-sync could
  post a heartbeat (server name, GUID, map, players, VR players: no password, no IPs) to a small directory the group shares;
  each launcher reads the directory and shows the servers of hosts who invited this player. Needs a hosted directory (a
  service or a repository file) and decides who may see what: **an owner's decision** (below).

## The safety rule (decided 2026-12-06)

The owner chose option B and widened `docs/SAFETY.md` rule 2: servers that run bfvr-sync, ours (this PC or a dedicated machine)
and other hosts' that invited us or are in the VR directory; never official multiplayer, never a VU server without bfvr-sync.
The architecture (dedicated server, directory, milestones) is [MULTIPLAYER.md](MULTIPLAYER.md).

## Testing with other VR players

VU runs one client per PC (TOGETHER.md), so a second VR player is a second PC or a friend. In order, each step's checks
written down before it, results collected as now (`rcon bfvr.sync report` / `stats` on the host, each player's
`bf3vr.log` and `injector-together.log`):

1. **Alone, as now:** our server with peaceful bots; `stand on` / `mirror me` shows our own pose on a body (rows 6, 19).
2. **One friend without VR** (the package, no headset needed to join: the mod stays asleep without a VR runtime? to check):
   they report what they see of the VR player: head, lean, hands, gun, the jitter, hit boxes (#9: a shot at the drawn body
   lands?). Cheapest real test: no second headset.
3. **One friend in VR on the same network or through the forwarded ports (UDP 7948, 25200):** both see each other; the
   pose's delay (`stats`: pose age); reload by hand on both; hits buzz both; a round's end. The host's upload carries both
   poses (30 a second each, small).
4. **Three or four VR players:** the server's checks hold (head 0.6 m, hands 1.1 m), its frame time with N posed soldiers,
   bandwidth; bots off.
5. **A friend hosting** (only after the rule above is widened): the owner joins with an invite.

What to build for these tests (desk work, no game needed):

- **A session report** for players: one button (or `Make a report.bat` for together) that zips `bf3vr.log`,
  `injector-together.log`, `bf3vr.ini` with the `servers` line kept but nothing secret (no join link: `vrserver.txt` and VU's
  own logs carry the password and are never included), the mod's version; and on the host, `rcon bfvr.sync report` and
  `stats` added. Each test's zips under one session name.
- **A checklist per step** in `docs/HEADSET-CHECKS.md`, each row "do X, the other player says Y".
- **The package for friends** (`tools/package-together.ps1`, #6) built from the same commit as the host's mod, with the
  version both sides print, so a mismatch is seen at once (the pose line's version is `posewire.h`'s).

## Built (2026-12-06, vu/main)

`bf3vr_launcher.exe` (`src/launcher/`, in the together package): BF4-VR's launcher window and theme (`theme.cpp` ported as is, no
wallpaper: its own gradient), three pages:

- **Campaign:** the mod's build (bf3vr.dll's commit), SteamVR, the game; Start runs `Start BF3 VR.bat` beside it (greyed without).
- **Together:** the VR directory's servers (WinHTTP off the window's thread, `serverlist.h`) and the invites the player added (DPAPI,
  `invites.cpp`, `%LOCALAPPDATA%\bf3vr\invites.dat`): Join runs `join.ps1 -Link` beside it in its own console (an open server by its
  GUID, an invited one with its kept link; an invite-only one without a link says to ask the host). Forget drops an invite.
- **Settings:** the directory's address (`directory=` under `[together]`), open bf3vr.ini, the folder, Make a report.

Checked: `launcherlisttest` (7/7: the list, links, names, DPAPI with nothing in plain text); `bf3vr_launcher.exe --page together --shot
x.bmp` draws the window off-screen, never activated (used against a live directory on 127.0.0.1: two servers listed as their lines).
Not checked: a click on Join, Add or Start in the real window (needs the owner's focus), the campaign package carrying it.

**The Together page as a server browser (2026-12-06, `launcher/browser`):** the list became a table, as a game's server browser:
- columns Server, Map, Mode, Players, VR, Bots, Access, Version, sorted by a click on any header (again: the other way);
- a search box (every word in the name, map or mode, the level's own name too) and a "VR only" toggle;
- the selected server's details on two lines under it; a double-click or Enter joins;
- the directory asked again when its answer is over 15 s old while the page is open; the status line says how many and how old.
The directory's servers and the invites are merged in `serverlist.h` (`Merge`, `Cell`, `Less`, `Matches`), checked by `launcherlisttest`
l8-l10 (10/10). The dark list theme draws its column dividers down the empty space under the rows: that space is painted over in the
list's post-paint. Seen in `--shot` renders against a directory on 127.0.0.1 with three servers (sorted by players, the toggle, the
status line, nothing cut). Not checked: sorting, the search and the toggle by real clicks and keys (the owner's focus).

**The Host page, "Hosted here" (2026-12-06, `launcher/host`):** a fourth tab for the server on this PC (vu-server.ps1's instance,
Documents\Battlefield 3\Server, or `[host] instance=` in bf3vr.ini), read every 3 s while shown, off the window's thread:
- STATE (not set up / stopped / starting / running with its name and uptime), GAME (map, mode, humans, VR players, bots, of max; the
  server mod's version), SAFETY (the live game password compared with Startup.txt's, never shown: as in Startup.txt, another, or none,
  red unless the directory lists the server open), VR DIRECTORY (the heartbeat's line made short), INSTANCE (and what's missing in it).
- Read over RCON on 127.0.0.1:47200 by the launcher itself (`hosting.h`/`hosting.cpp`: the packet, the hashed login, serverInfo), not
  a PowerShell per look. The humans, bots and VR count come from a new **`bfvr.sync status`** (bfvr-sync **0.2.2**); an older server mod
  shows serverInfo's total only.
- Buttons: **Start session** runs `server\host.ps1 -Bots 8` in its own window (directory, server, squad, heartbeat); **Squad vs bots**
  and **Stop server** (asked first) run `vu-server.ps1` hidden and show its last line; **Copy invite link** builds `vu://join/...` with
  vu-server.ps1 invite's checks and puts it on the clipboard, never on screen; **Open the instance**. The scripts are found beside the
  launcher (`server\`) or in the repository when the launcher runs from `build\`; the joiners' package has none, so its Host page says so.
Checked: `launcherhosttest` 11/11 (Startup.txt read as vu-server.ps1 does, packets, MD5 login, serverInfo, the status and heartbeat
lines, the password comparison, the invite's checks, a whole session against a fake RCON server on loopback with an event acknowledged and a
wrong password refused); `--page host --shot` against this PC's real instance (stopped: server.key present, Start enabled) and against a
fake instance with a fake RCON server on 47200 (running, passworded / no password). Not checked: the buttons by real clicks (the owner's
focus), `bfvr.sync status` on the real server (it needs the server restarted with 0.2.2: `vu-server.ps1 mod bfvr-sync`), and VU's
serverInfo word order beyond BF3's (the uptime and password flag come after the team scores).

Next in it: the
campaign package's copy; an icon; the settings view as BF4-VR's (#26); each script step moved into the launcher itself.

## Phases (issues)
1. Together session report and version check (desk) - first, it is needed by every test with others.
2. Test step 2 with a friend without VR (owner: who, when; the invite is the owner's to hand out).
3. The launcher window: port BF4-VR's shell (install, play, settings) with the Campaign page driving `launch_vr.ps1` (desk).
4. Together page, "Hosted here" (desk, then the bench: our server only).
5. Together page, "Invited" with DPAPI-kept links (desk).
6. Status for invited servers: Option A first; Option B only after the owner's decision on the rule and a directory.
