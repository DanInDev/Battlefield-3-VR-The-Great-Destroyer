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
2. **Multiplayer** (called Together until 2027-01-01): the servers this player may join, each with a Join button:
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

`bf3vr_launcher.exe` (`src/launcher/`, in the together package): BF4-VR's launcher window and theme (`theme.cpp` ported; the owner's
wallpaper and icon since, below), three pages:

- **Campaign:** the mod's build (bf3vr.dll's commit), SteamVR, the game; Start runs `Start BF3 VR.bat` beside it (greyed without).
- **Multiplayer:** the VR directory's servers (WinHTTP off the window's thread, `serverlist.h`) and the invites the player added (DPAPI,
  `invites.cpp`, `%LOCALAPPDATA%\bf3vr\invites.dat`): Join runs `join.ps1 -Link` beside it in its own console (an open server by its
  GUID, an invited one with its kept link; an invite-only one without a link says to ask the host). Forget drops an invite.
- **Settings:** the directory's address (`directory=` under `[together]`), open bf3vr.ini, the folder, Make a report (a settings
  view since, below).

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
- Buttons: **Start session** runs `server\host.ps1` in its own window (directory, server, tickets, squad, heartbeat); **New round** and
  **Stop** (both asked first) run `vu-server.ps1` hidden and show its last line; **Copy invite** builds `vu://join/...` with
  vu-server.ps1 invite's checks and puts it on the clipboard, never on screen; **Folder** (the instance); **Bots: <difficulty>** (#113)
  steps through peaceful, easy, medium, hard and extreme (`server\bot-difficulty.txt`), set at once with `vu-server.ps1 difficulty` while
  the server answers, and passed to the next Start (`host.ps1 -Difficulty`) either way; it shows the instance's remembered one. The scripts are found beside the
  launcher (`server\`) or in the repository when the launcher runs from `build\`; the together package has them since 2027-01-01.
- **The game** (2027-01-01): **map**, **mode**, **tickets** and **number of bots**, each a menu, set with `vu-server.ps1 game`, which keeps them on
  the instance (MapList.txt's first line, `Admin\bfvr-game.txt`) and sets a running server: the map, the mode and the tickets
  (`vars.gameModeCounter`, percent) from its next round, the bots at once (`squad`; `vars.maxPlayers` raised to hold them and four more).
- **Game password** (2027-01-01): a checkbox, on by default, and under it a box to type one, Set and New random one. The launcher itself writes it
  into Startup.txt and sets a running server over RCON first (never shown, never on a command line). Ticked off, after a warning in the owner's
  words, Startup.txt says `vars.gamePassword ""`: the server starts without one, its link is the GUID alone and the VR directory lists it open.
  Ticked on again it gets the password typed in the box, else a new random one.
- **Game rules** (2027-01-01, the owner; `--page rules`): `[host]`'s health, recoil, suppression and spread, moved here from the Settings page, in the same
  list and editor.
- **Advanced** (2027-01-01, `--page advanced`): the **server folder** (`[host] instance=`, which every
  script the launcher runs now gets as `-InstancePath`); the **ports** (`vu-server.ps1 game ports`, kept in bfvr-game.txt: `-listen`,
  `-mHarmonyPort`, `-RemoteAdminPort`, the last always on 127.0.0.1). Folder and ports only while the server is stopped.
- **Number of bots** (2027-01-01): 0 to 120; the server takes 127 players, bots included (`vars.maxPlayers 128`: InvalidMaxPlayerCount), and
  `start` raises Startup.txt's `vars.maxPlayers` to hold them before the level loads, when fun-bots reads it. Up to 24 are all the players'
  enemies, more are shared out over both teams (fun-bots `fixed_number`, its `MaxBotsPerTeam*` raised to 64). Measured on the owner's PC with the
  simulated headset on Operation Metro, Conquest Large, `vu.FpsMa` (the server runs at 30): the lowest seen with 32 bots 36, 48 bots 29, 64
  bots 36, 80 bots 29 (it swings with how much they fight), 100 and 120 bots about 17, half speed. So the menu marks more than 64 "may lag". `vu.FpsMa` is a slow average: wait 20 s before reading it.
  The maps and modes of **The game** are those fun-bots has paths for (`mapfiles\<level>_<mode>.map`, `hostgame.h`), an expansion's only when installed.
Checked: `launcherhosttest` 11/11 (Startup.txt read as vu-server.ps1 does, packets, MD5 login, serverInfo, the status and heartbeat
lines, the password comparison, the invite's checks, a whole session against a fake RCON server on loopback with an event acknowledged and a
wrong password refused); `--page host --shot` against this PC's real instance (stopped: server.key present, Start enabled) and against a
fake instance with a fake RCON server on 47200 (running, passworded / no password). Not checked: the buttons by real clicks (the owner's
focus), `bfvr.sync status` on the real server (it needs the server restarted with 0.2.2: `vu-server.ps1 mod bfvr-sync`), and VU's
serverInfo word order beyond BF3's (the uptime and password flag come after the team scores).

**The Settings page as a settings view (2026-12-06, `launcher/settings`):** BF4-VR's settings view (#26) as the model, built with the
launcher's own controls (BF4-VR draws its in-VR panel; BF3 VR has none to reuse):
- a list of 36 player settings from `bf3vr.ini` in five groups (View, Controls, Desktop window, Campaign world, Multiplayer), each with its
  value; the mod's own default muted when the file hasn't the key, a change not saved yet in the accent with a dot;
- the picked one on the right: its name, `[section] key` and range, what it does (from `src/config.h`'s comments), its value as the kind
  takes it (a number typed or stepped with - and +, a switch, a choice that goes round, the directory's address), "Use the mod's default",
  and where the value comes from (bf3vr.ini, bf3vr.player.ini, the default, changed);
- Save reads the file again and changes only the changed keys' lines (every comment and other key kept; a missing key added at the end of
  its section), written through a temporary file; Undo drops the changes. `[stereo] game_vertical_fov` and `render_fov` are saved into
  `bf3vr.player.ini` too when it holds them, since that file goes over `bf3vr.ini` (config.cpp) and the change would never take otherwise;
- the developer's keys (camera and aim pointers, `[fov]`, `[god]`, `dev_keys`) stay in the file and off the page; the VR directory's
  address is now one of the settings, and saving it makes the Multiplayer page ask the new one.
The catalog and the in-place editing are `settingsfile.h`, checked by `launchersettingstest` (15/15: read as Windows reads it, a value
changed with every other byte kept, a missing key or section added, ranges, steps, shown values, every key one `config.cpp` reads, the
shipped `release/settings/bf3vr.ini` accepted and saved unchanged byte for byte). The launcher's new `--change <section> <key> <value>`
and `--save` (before `--shot`) drive the page off-screen without a click: renders of the page, of three changes pending, of a refused value
("Screen distance: 0.5 to 20."), and saves into a copy of the shipped file (`git diff` shows only the changed lines; `pickups=2` added
under `[world]`) and into a `bf3vr.player.ini` holding the FOV (both files took it). Not checked: the controls by real clicks and typing
(the owner's focus), and the game reading a file the page saved (it reads it with `GetPrivateProfileString`, as the test reads it).

**The owner's art (2026-12-06, `launcher/art`):** the owner's own BF3 VR pictures, made for the launcher, in `src/launcher/art/` and
embedded by `launcher.rc` (nothing read from outside the exe):
- `wallpaper.jpg` (1672x941, the soldier walking out of the rain; from the owner's PNG at JPEG quality 88) covers the page band behind
  every page, dimmed to about half its brightness at the top and less toward the bottom and the sides (`theme::draw_wallpaper`). BF4-VR's
  `decode_wallpaper` and `cut_wallpaper` (its `theme.cpp`) were already in the port; its cut now covers the whole band, and the Campaign
  page's key art (`draw_art`) lights its own part of the same crop with BF4-VR's title shading, so the two line up. The panels are smoked
  glass over it (their colour at 72%, `draw_panel`); the captions and the owner-drawn buttons fill from the window's painted picture (a
  pattern brush aligned to each control), so the wallpaper runs on behind their words; the server table, the settings list and the edit
  boxes stay solid. Without the resource the old look comes back (the gradient, solid panels).
- `launcher.ico` from the owner's rounded-square picture (the black outside the corners made transparent; 16, 24, 32, 48, 64 and 256 px):
  the exe's icon in Explorer, the title bar's and the taskbar's (`WM_SETICON`), the header's brand mark, and a **tray icon**: a click shows
  or hides the window, its menu "Show/Hide the launcher" and "Exit"; put back when Explorer restarts; none for `--shot`.
- The gate's forbidden-files rule (`tools/agent/common.ps1`) refuses PNG and JPEG outside `pictures/` and `docs/img/` (screenshots);
  `src/launcher/art/` is the third place allowed, for the pictures `launcher.rc` embeds.
Checked: `--shot` of the four pages (the text, the table and the settings list read over the picture; the key art lines up with the
page round it). Not checked: the tray icon's clicks and menu (the owner's desktop), the icon at each size in Explorer and the taskbar.

**Phase 6, option A, and the host's own directory (2026-12-14, `m1/first-bench`):**
- An invite keeps its server's **last-known state**: each time the directory lists an invited server, its line (map, mode, version, players,
  VR players, bots) and the time are kept with the invite (`invites::Remember`; saved only when the line changed or 10 minutes passed). The
  invites file is version 2 (the same DPAPI blob, the state after the name); version 1 files still read. An invite the directory doesn't
  list shows its last map, mode and version in the table (its old counts stay "-", they would read as live) and "Not in the directory now
  · last seen 3 h ago with N players (M in VR)" under it.
- With no `[together] directory=`, the Multiplayer page uses the directory **this PC's own server reports to** (`url=` of
  `<instance>\Admin\bfvr-directory.txt`, `serverlist::HostDirectory`): the first M1 bench run showed "No directory" on the PC running one.
Checked: `launcherlisttest` l11-l13 (the url= read; remembered, saved, read back, kept through Put, the step; a version 1 file; the table's
last-known cells and "ago"); `--page together --shot` against the live server and directory: "1 server · now", the row BF3 VR, Operation
Metro, Team Deathmatch, 1/12, 1 VR, 9 bots, Invite only, 0.2.3. Not checked: an invite added and the directory then losing it, live (it
would write into the owner's own invites file).

Next in it: the campaign package's copy; each script step moved into the launcher itself.

**The Weapons page (#107, 2026-12-25):** a tab with every gun by its class and how it reloads on our servers, and beside it how a reload by hand goes. It is built from
`src/gunstatus.h`, the same table that writes [WEAPONS.md](WEAPONS.md) (which has the notes too), so the two can't differ. `--page weapons --shot` pictures it.
Its tab is hidden for now (the owner, 2027-01-01).

**Setup in three steps (2027-01-01, the owner: "I want to make the setup WAY shorter for new players"):**
- **The header** (the owner, 2027-01-01): Setup is an icon after the tabs, a green checkmark when the PC has everything and a red X when not (looked at every 2 s;
  what it means shows when pointed at). Campaign is first and greyed: a click names the original mod and offers its page; `--page campaign` still shows ours.
- **Setup:** the first page until the PC has all it needs and a server of its own (`ready.h`): Battlefield 3 (its registry folder, and its settings file: started
  once), Venice Unleashed, the game activated (EA's licence file for a content id of BF3's own installerdata.xml), SteamVR (Steam's registry), the mod's files (an
  `injector.exe` taken by an antivirus told apart). Each missing one has a button: VU's own guide, its activation, Steam, Windows Security's page. Nothing is changed
  for the player there. VU's sign-in can't be seen from outside: the row only says it.
- **The Host page's big button** is the next step: **Set up server** (`vu-server.ps1 easy`: the key picked once, the instance, fun-bots fetched, bfvr-sync), **Start
  session**, **Join in VR** (this PC's own server, no link to paste). `host.ps1` saves the server's ID itself and puts a newer bfvr-sync into the instance first.
- **The installer** (`tools/installer/bf3vr.iss`, Inno Setup 6): for this Windows user, no administrator rights; the player's own files written only when missing, so
  an update keeps them and uninstalling leaves them.
- **Updates** (`update.h`): **Check for updates** asks GitHub's list of this fork's releases, only when pressed; the newest `v<version>-multiplayer` against
  `BF3VR_VERSION`; its `BF3-VR-Setup.exe` only from our own release downloads and only with the SHA-256 GitHub lists, then run over this copy.
- Signing: [CODE-SIGNING.md](CODE-SIGNING.md).
Checked: `launcherreadytest`, `vuservertest` 14-17; install, update over changed settings and uninstall in a scratch folder; Set up server and Check for updates pressed
in a real window (window messages) on a scratch instance with the real download; the server's ID from the running server the same as the one once copied by hand.
Not checked: a PC without the things (only made-up facts), the key's file picker, the Activate button, Join in VR from the button, and an update found and
installed (no newer release exists).

## Phases (issues)
1. Together session report and version check (desk) - first, it is needed by every test with others.
2. Test step 2 with a friend without VR (owner: who, when; the invite is the owner's to hand out).
3. The launcher window: port BF4-VR's shell (install, play, settings) with the Campaign page driving `launch_vr.ps1` (desk).
4. Together page, "Hosted here" (desk, then the bench: our server only).
5. Together page, "Invited" with DPAPI-kept links (desk).
6. Status for invited servers: Option A first; Option B only after the owner's decision on the rule and a directory.
