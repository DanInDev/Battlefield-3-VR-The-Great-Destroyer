# Multiplayer in VR: the goal and the architecture

The owner, 2026-12-06: "In a perfect world - I build a server and run it on a separate machine with any extra files that we
need. Then I join via this PC, and other users via a browser of some kind can join the server as well. That is our end goal -
and what we should always strive towards. Our ultimate goal is 64 players all in VR - but our first milestone is getting a
squad of VR against bots." Who may join where: `docs/SAFETY.md` rules 1-3 (widened the same day). The launcher that joins:
[LAUNCHER.md](LAUNCHER.md).

## The pieces

```
 dedicated server machine (Windows, BF3 + VU, its own server.key)          players' PCs (BF3 + VU + SteamVR + the together package)
 ┌──────────────────────────────────────────────┐                         ┌──────────────────────────────────────────────┐
 │ vu.exe -server (unlisted in VU's browser)    │◄── UDP 7948, 25200 ────►│ VU client ◄─ bf3vr.dll (together mode)       │
 │   mods: bfvr-sync (poses, checks, pouch),    │                         │   client Lua (bfvr-sync) ◄─HTTP 127.0.0.1─►  │
 │         bots                                 │                         │   the mod's posebridge                       │
 │   bfvr-sync heartbeat every 30 s ───────┐    │                         │                                              │
 │ vr-directory (TCP 47300) ◄──────────────┘    │◄── GET /servers ────────│ launcher: the browser, Join                  │
 └──────────────────────────────────────────────┘                         └──────────────────────────────────────────────┘
```

- **The server** (`server/vu-server.ps1`) runs on any Windows machine with BF3 and VU: this PC today, a separate machine for
  the goal. Its own `server.key` (one per machine, the owner's from veniceunleashed.net/keys), ports UDP 7948 and 25200
  forwarded, RCON (TCP 47200) kept to the LAN.
- **bfvr-sync** (server mod) relays poses, checks them, keeps the VR players' pouch, and (new) tells the directory the server is
  up: name, GUID, map, mode, players, VR players, bots, the mod's version, open or by invite. No password, no address.
- **The VR directory** (`server/vr-directory.ps1`, TCP 47300): a list kept in memory of the servers heard from in the last
  90 s, served as JSON. It runs beside the server on the dedicated machine at first; the same two paths can move to a hosted
  service later (an account the owner would create) so the list survives the machine being off.
- **The launcher** reads the directory and joins: an open server with `vu://join/<guid>`, an invite-only one with the link
  its host gave. Joining adds the server to `[together] servers`, the only way the mod loads (SAFETY 1). Until the launcher
  window exists, `together\join.ps1 -Browse` lists the directory in the console.

### The directory's two paths

| Request | From | Answer |
| --- | --- | --- |
| `GET /heartbeat?guid=..&name=..&map=..&mode=..&players=..&max=..&vr=..&bots=..&version=..&join=open\|invite&token=..` | bfvr-sync every 30 s (`Net:GetHTTPAsync`) | `ok`, or `refused <why>` |
| `GET /servers` | launchers, anyone | `{"servers":[{guid,name,map,mode,players,max,vr,bots,version,join,age}]}`, newest first |

- A server's first heartbeat claims its GUID with the host's token (a secret in the server's own config, never in the
  repository); a heartbeat for that GUID with another token is refused until the entry expires (90 s silent).
- Names and words are cut to 40 characters of letters, digits, spaces and `-_.()`; at most 64 servers; one heartbeat a GUID
  per 5 s. No IP address is kept or served.

## Milestones

| | Goal | What it needs | Measure |
| --- | --- | --- | --- |
| M0 (now) | One VR player on our server with bots | done on the monitor; headset rows 1-36 | |
| **M1** | **A squad of VR players (up to 4) against bots, on a dedicated server, found through the directory** | the server on its own machine (setup notes for a fresh machine); the directory and the heartbeat; `join.ps1 -Browse`; the session report and version check (LAUNCHER.md test tools); bots on the other team only; a test with 2, then 3-4 VR players (the original maintainer among them) | pose delay (`stats`), the server's frame time, its upload, each client's cost of posing others (`report`) |
| M2 | Two squads (8 VR) and bots | the launcher window with the browser; fingers and wrists for others (#18, #21) | the same, at 8 |
| M3 | 32 VR | **interest management**: each pose at full rate only to players near or in view, a few a second beyond; a binary pose (~40 bytes, not ~150 of text) | |
| M4 | 64 VR | the server's own rate and the clients' posing measured and cut where they bind | |

**Why M3 needs interest management.** The server sends each pose to every other player: N × (N - 1) × 30 a second. At ~150
bytes a pose (today's text line) that is 54 KB/s for 4 players but 18 MB/s (145 Mbit/s up) for 64. Binary poses of ~40 bytes
at an average of 10 a second each pair: 1.6 MB/s for 64, a dedicated line can carry it. M1 measures the real overhead of
VU's NetEvents before anything is cut.

## Testing with others (the original maintainer included)

- **Same build on both sides:** the together package (`tools/package-together.ps1`) from one commit. `bf3vr.log`'s first line
  names the DLL's commit; the client Lua (downloaded from the server, so the server's version) tells the DLL `GET /mod/version/<v>`
  every 30 s, and the log says "the server runs bfvr-sync 0.2.0; this mod is <commit>" on a change, loudly when the server's
  mod is older than `kServerModNeeded` in `src/posebridge.cpp` (built 2026-12-06; not yet seen live). Raise `MOD_VERSION` in
  both Lua parts and `mod.json` together, and `kServerModNeeded` when the DLL starts needing the new server side.
- **A session report** from each player: `Make a report.bat` in the package (`together/session-report.ps1`, cleaning with the campaign report's `RepPrivate` plus the together rules) zips `bf3vr.log`, the
  launcher logs and the settings into `reports\` beside it, with join links, server GUIDs (cut to 4 characters), passwords and
  tokens, IP addresses (loopback kept) and the Windows user name taken out, and a last check that leaves a file out rather
  than leak; `vrserver.txt` and VU's own logs never go in. The host adds `-Server <path>\server\vu-server.ps1`: `bfvr.sync
  report`, `stats` and `directory` go into `about.txt`, cleaned the same way. Players send the zip themselves; filed under one
  session on an issue. `tools\sessionreporttest.ps1` checks the cleaning on made-up logs.
- **A checklist per session** in `docs/HEADSET-CHECKS.md` ("do X, the other player says Y"): see each other's head, hands,
  gun; fire at each other's drawn body (#9); reload by hand; a hit buzzes; a round ends; then 3-4 players against bots.
- The original maintainer's repository stays read-only for us (CLAUDE.md): a session with them is arranged by the owner;
  their findings come back through the owner or our issues.

## Running the directory (M1, built 2026-12-06)

On the server machine (or this PC to try it):

1. `server\vr-directory.ps1` (TCP 47300; leave it running; forward TCP 47300 too for players outside the network). Windows asks
   once whether to let it through the firewall. `tools\vrdirectorytest.ps1` checks it on 127.0.0.1 alone.
2. `server\vu-server.ps1 start`, then `server\vu-server.ps1 directory`: the first time it makes
   `<instance>\Admin\bfvr-directory.txt` (`url=`, `join=open|invite`, `name=`, and a token kept there). Set `url=` to the
   directory's address as the server reaches it (`http://127.0.0.1:47300` on the same machine), run `directory` again:
   `bfvr.sync directory` answers with the heartbeats sent and the last answer (`ok`). `join=open` needs the server to run
   without `vars.gamePassword`.
3. Players: `together\join.ps1 -Browse -Directory http://<server's address>:47300` (or `directory=` under `[together]` in their
   `bf3vr.ini`): the list, a number, joined. `-ListOnly` only lists.

Not yet checked live: the heartbeat from the real server (VU's `Net:GetHTTPAsync` on the server side, `SharedUtils:GetLevelName`
and `GetCurrentGameMode` there): the first bench run with the server up says it in `rcon bfvr.sync directory`.
