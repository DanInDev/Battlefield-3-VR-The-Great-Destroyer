# The BF3 VR launcher: campaign and together in one place (design, 2026-12-06)

The owner, 2026-12-06: "the BF3 VR launcher, Venice Unleashed merged / server browser". This is how it would work, what the
safety rules allow as they stand, and how we test with other VR players. Nothing here is built yet; the phases at the end
are the issues.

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

## What the safety rules say today (the decision)

`docs/SAFETY.md` 2: "Our server is unlisted and passworded ... Never a public VU server, never official BF3 multiplayer, never
someone else's server." So as written:

- Hosting and friends joining **our** server: allowed. That is the "Hosted here" page plus the friends' package.
- The owner joining **a friend's** server running bfvr-sync: not allowed yet. A server browser of the group's servers needs
  this rule widened by the owner, for example: "a private, passworded VU server whose host runs bfvr-sync and invited you".
  The DLL's guard would stay as it is (the server must be in `[together] servers`, which only an invite adds).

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

## Phases (issues)

1. Together session report and version check (desk) - first, it is needed by every test with others.
2. Test step 2 with a friend without VR (owner: who, when; the invite is the owner's to hand out).
3. The launcher window: port BF4-VR's shell (install, play, settings) with the Campaign page driving `launch_vr.ps1` (desk).
4. Together page, "Hosted here" (desk, then the bench: our server only).
5. Together page, "Invited" with DPAPI-kept links (desk).
6. Status for invited servers: Option A first; Option B only after the owner's decision on the rule and a directory.
