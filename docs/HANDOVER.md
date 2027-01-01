# Handover: VR together (BF3 multiplayer through Venice Unleashed)

How the together work's pieces fit and what was learned building them. Not here: the rules ([SAFETY.md](SAFETY.md)), what to do next
([ROADMAP.md](ROADMAP.md)), hosting and the bench ([TOGETHER.md](TOGETHER.md)), what waits for the headset ([HEADSET-CHECKS.md](HEADSET-CHECKS.md)).

## Ground rules (the owner's)

[SAFETY.md](SAFETY.md) has them, and is the only place that does. How work is done and merged: `CLAUDE.md`.

## Where things are

| What | Where |
| --- | --- |
| The mod (C++20, x86) | `src/`; together mode: `together.h` (the guard), `togetherpolicy.h` (what runs on a server), `posewire.h` (the pose line, pure, tested), `posebridge.cpp` (127.0.0.1:47290) |
| Server mod (VeniceEXT Lua) | `server/mods/bfvr-sync/ext/Server/__init__.lua` (relay, checks, pouch, round, RCON `bfvr.sync`) and `ext/Client/__init__.lua` + `skeleton.lua` + `qmath.lua` (bridge, posing, health watch, counts) |
| Server script | `server/vu-server.ps1` (setup, start, stop, status, mod, rcon, join, invite); the instance is `Documents\Battlefield 3\Server` |
| Test install | `%LOCALAPPDATA%\bf3vr-together` (DLL, injector, `bf3vr.ini`, `weapon.txt`, logs `bf3vr.log`, `injector-together.log`); owner's desktop shortcuts "BF3 VR test" (`start-test.ps1`) and "BF3 VR mirror me" (`mirror-me.ps1`) |
| Friend package | `tools\package-together.ps1` -> `build\bf3vr-multiplayer.zip` (`together\join.ps1`, `Join BF3 VR.bat`, README) |
| Bench | `tools\together-bench.ps1` (TOGETHER.md "Test bench") |
| Tests | `tools\gate.ps1` runs them all; `tools\make.bat <name>` builds one into `build\`; what each checks is above it in `CMakeLists.txt` |

## How the pieces talk

```
VR mod (DLL, together mode)  --GET /pose (30/s), second line "ammo outs ins reloads"-->  client Lua  --NetEvent-->  server Lua
                             <--GET /round/over|start, /ammo/tap, /ammo/state/L/S/C/G, /hit/D, /gun/slots/C/names--  client Lua  <--NetEvent--  server Lua
```

- Pose line: `seq ms head(3) yaw pitch roll left(3) right(3) flags [leftTurn(4) cant(4)] [leftGrip leftTrigger rightGrip rightTrigger]`;
  flags 1 left, 2 right, 4 turns follow, 8 fingers follow (0..1, #21; the server sends identity turns before them), 16 the left hand on the gun, 32 the aim's pitch follows, last (radians, up positive; the turns' eight and the fingers' four places always written before it, identity and zeros when their flags are clear): the others' drawn gun points where the right controller points (bfvr-sync 0.2.8);
  2048 / 4096 a magazine in the left / right hand, 8192 the gun's own out of it (0.2.44, `docs/research/others-view.md`).
  Body frame: the gun's flat aim; hands relative to the eyes; turns in the right aim's frame (OpenXR x right, y up, z back).
- Server: checks (head 0.6 m, hands 1.1 m, angles), relays `bfvr:sync:from` to everyone else (and to `VR_Stand` with `mirror`).
- Client: poses every other VR player's soldier with `SetLocalTransform` (the only setter that shows) in update pass 5.
- Reload: `bfvr:sync:ammo out|in|reload` -> the server sets `primaryAmmo`/`secondaryAmmo` (writable there; read-only on the
  client). VR players' spare rounds live in a server pouch, so the game never auto-reloads an empty gun.

## What was learned (keep it)

- **Camera in multiplayer:** the campaign's `[camera]` pointer (Cheat Engine, `1EE8D14,738,30`) lands on garbage in a VU level.
  Together mode uses the engine's own view block, `[bf3.exe+1F84D78]+50` (the GameRenderer's view params; bf3-vr
  `re/notes/camera.md`); `config.cpp` does it whatever the ini says. The block's first-person view (+0x900) is unbuilt in
  multiplayer (identity projection; its 70 is a constructor default).
- **First-person FOV:** the game draws the arms and gun at 55 (its first-person batches say so: `weapon.txt fpbatchlog 1`), the
  world at 48.5 in multiplayer. The mod's first-person match uses `[together] first_person_fov` (55). A square 60-degree projection
  in the 64 KB constant ring is something else (lights?): never widen it.
- **Stereo:** with the camera found the game draws true per-eye views (4800x2400); the first headset test ran degraded (Depth 3D),
  likely the cause of the stand-in's jitter and the one-eyed suppression blur (#14, to confirm).
- **Ammo:** `ammo::Get` reads the server soldier, off on a server; together mode answers from the server's counts with loaded
  **+1** (the campaign keeps a hidden round; everything reading it takes 1 as empty). BF3 auto-reloads the moment a magazine runs
  dry, without a further pull (hence the pouch). Its own reload fills 30 from empty, 31 with a round chambered (M16A4,
  `magazineCapacity` 31).
- **Menus:** BF3's deploy screen reads neither the pad (the mod's virtual controller 0) nor the arrow keys: mouse only. Told 16:9
  (`window.cpp SetMenuShape`) it shows whole.
- **Rumble:** BF3 made no `XInputSetState` call while firing or when hit (BF4-VR found the same: firing never rumbles). Hits come
  from the client Lua's health watch instead.
- **VU:** one client per PC; `modList.ReloadExtensions` restarts the round (everyone back to the deploy screen); the server-made
  stand-in (`stand on`) took no damage in a bench test, spawned exactly as fun-bots spawns its bots (#9).

## Pitfalls that cost time

- **Backslashes through the shell:** a `python - <<'EOF'` heredoc or `python -c` in this Bash tool turns `\\` into `\`, so Windows
  paths and escapes became tabs, backspaces and vertical tabs in .md, .ps1 and .lua files. Use the edit tools for any text with a
  backslash; after bulk edits check files for control characters.
- **Bench clicks:** positions are fractions of the client window, measured per window shape (square before, 16:9 menus now: the
  soldier card 338/1296, 390/759; DEPLOY 1336/1920, 771/1080).
- **Bench without a headset:** no OpenXR session, so no controllers: hands aren't placed, bursts (`burstnow`) save nothing,
  `input::Sync`/`FeelGame` don't run. Use `streamview 0` + `shot` (both eyes in the window), the made-up poses (`fake ...`) on the
  stand-in, and log lines that run outside `Sync`.
- **Focus tests:** don't open Notepad (Windows 11 restored the owner's own tabs, one unsaved); use another window of our own.
- `givegun`-style tools from BF4-VR don't exist here; GD's live file is `weapon.txt` beside the DLL (180-odd commands, listed in
  `src/skin.cpp` near "standin 1").
