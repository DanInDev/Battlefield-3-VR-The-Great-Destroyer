# Architecture: how the mod is put together

A map for the next session (2026-12-05): what runs where, which files belong to which part, and the pattern every new feature
follows. History and the together work's state are in [HANDOVER.md](HANDOVER.md); open work is in [ROADMAP.md](ROADMAP.md).
BF4-VR's own map is `..\..\bf4-vr\docs\architecture\overview.md`; the two mods differ mainly in how the eyes are drawn (below).

## In one picture

```
bf3.exe (the campaign) or the VU client (together)
   │  injector.exe starts the game and loads bf3vr.dll (dllmain.cpp: campaign.h / together.h decide whether it may run at all)
   ▼
d3d11_hook ── Present ──► xr_runtime (OpenXR: session, both eyes' poses, the frame, layers)
   │                         │  each frame: head and controller poses ──► input (controllers → keys, pad, haptics)
   │                         │                                         ──► hands (free hands: gun and gloves at the controllers)
   │                         │                                         ──► headmove / viewturn / camera (the eyes' cameras)
   │                         ▼
   │                      views (per-eye cameras via the game's split screen: SplitScreenTestViewCount)
   │                         │  the game draws both eyes side by side into its own back buffer
   │                         ▼
   ├── overlay (the HUD drawn per eye; hudgrab: a corner of it into a picture of our own)
   ├── wristdraw (glance panels painted into both eyes' halves before the copy)
   └── xr_runtime: the back buffer's halves → the headset (projection layer), or the flat "theater" quad for menus
            
together mode only:
   posebridge (HTTP on 127.0.0.1:47290) ◄──► client Lua (server/mods/bfvr-sync/ext/Client) ◄─NetEvent─► server Lua (ext/Server)
   GET /pose 30/s (posewire.h's line)          poses other VR players' soldiers                 checks, relays, the pouch, RCON bfvr.sync
   /ammo/state, /gun/slots, /hit, /round       tells counts, slots, hits, the round
   remotepose.cpp: the poses the client Lua writes (tagged scale 1.0001) kept through the game's animation (hook 0x00520740, #66)
```

**The one big difference from BF4-VR.** BF4-VR renders each eye with its own camera and hands the runtime separate layers: the
world as a projection layer, and the HUD, scope lens, reticle, held grenade and panels as quad layers the compositor draws sharp
(`bf4-vr src/xr/theater.cpp`, `src/stereo/hud_capture.cpp`). Here both eyes come out of one back buffer through the game's split
screen, and everything we add (wrist panels, HUD grabs) is painted *into* that picture first, so it is resampled once more on its
way to the headset. A panel that must be crisp (text, the minimap) would gain from becoming its own quad layer in `xr_runtime.cpp`
(it already builds one quad, the theater screen: `BuildTheater`). See ROADMAP "Architecture work".

## Threads

| Thread | Where | What |
| --- | --- | --- |
| Game's main thread | `skin.cpp` (weapon.txt re-read), `hands.cpp` Update, `input.cpp` Sync (inside the XR frame) | game state reads, hands, keys sent |
| Render thread | `d3d11_hook.cpp` Present → `xr_runtime.cpp` OnPresent, `overlay.cpp`, `wristdraw.cpp` Present | eyes, HUD per eye, panels, the headset's frame |
| Pose bridge | `posebridge.cpp` (its own thread, together only) | answers the client Lua |
| The animation's copy | `remotepose.cpp` (the game's animation workers, together only) | puts the tagged bones back over the animation, under a mutex |
| Scans | `scanthread.h`, `finder.cpp` | memory searches off the frame |

Data between threads goes through atomics or a small mutex per value (see `posebridge.cpp` g_srv*, `wristdraw.cpp` g_head), never
a shared lock across subsystems.

## The parts, by file

About 230 files in `src/`; each header's first comment says what it is. Grouped:

| Part | Files | Notes |
| --- | --- | --- |
| Start, safety | `dllmain.cpp`, `campaign.h`, `together.h`, `togetherpolicy.h`, `conflicts.h`, `crash.h`, `launchreport.*`, `gamebase.h` | `togetherpolicy` decides which features run on a server (no god mode, no data changes) |
| Settings, live files | `config.*` (bf3vr.ini), `skin.cpp` (weapon.txt, 180+ commands, re-read on change), `weaponwords.h`, `freetune.*` (freehands.txt) | a new bench/test switch is a weapon.txt line in `skin.cpp`; a player setting is a bf3vr.ini line |
| OpenXR, frame | `xr_runtime.*`, `xrpick.h`, `xrprofiles.h`, `spacechange.h`, `tracking.h`, `edgefill.*` | session states, layers, recenter |
| Eyes, camera | `views.*`, `camera.*`, `viewturn.h`, `headmove.*`, `fov.*`, `aim.*`, `aimrules.h`, `aimmemory.h`, `weaponcam.h`, `sceneview.h`, `depth3d.*` | per-eye cameras through the split screen; aim from the gun |
| Picture, effects | `overlay.*` (eyes on the window, HUD per eye), `eyefx.h`, `effects.*`, `markers.*`, `markermath.h`, `skyrays.*`, `postpin.*`, `shaders.*`, `scopeview.*`, `scopezoom.*`, `scopegov.h`, `scopemarks.h`, `acog.h`, `framemem.*`, `gputime.*`, `perfinfo.*`, `streamview.*`, `window.*` | |
| HUD and glance panels | `hudgrab.h`, `wristglance.h`, `browglance.h`, `glancefade.h`, `objmarks.h`, `worldmarks.*` (+ `textpic.h`), `wristpanel.*`, `wristview.h`, `wristdraw.*` | engine-free rules + two adapters (`wristdraw`, `worldmarks.cpp`) |
| Input, haptics | `input.*`, `inputrules.h`, `keybind.*`, `keybindfile.h`, `heldkeys.h`, `pad.*`, `globalpad.h`, `stance.h`, `ejectkey.h`, `menupointer.h` | controllers become the game's keys and pad |
| Hands and the held gun | `hands.*` (the hub, ~11k lines), `grasp.h`, `workhand.h`, `steer.h`, `armik.h`, `handpose.*`, `heldpalms.h`, `collide.*`, `stretch.h`, `gunprofile.h`, `gunlearn.*`, `gunshape.*`, `shapemake.*`, `shaperecipes.h`, `barehold.h`, `barestate.h` | |
| Reloads by hand | `reload.*`, `ammo.*`, `ammozone.h`, `pouch.*`, `handmag.*`, `magposes.h`, `seatrest.h`, `pistol*.h/.cpp`, `rocket*`, `at4shot.h`, `flap.*`, `m320*`, `shell*`, `shotgunammo.h`, `tubeask.h`, `lidride.h`, `handleruns.h`, `*rows.h` | per-gun rows measured from the game (docs/research) |
| Things in the world | `loose.*`, `ground.*`, `stood.h`, `bodyfit.h`, `gunbody.h`, `gunbodies.h`, `gunhost.*`, `hostrules.h`, `pickups.*`, `pickrules.h`, `pickparts*`, `casings.*`, `magsound.h`, `sounds.*`, `footsteps.*`, `bodies.*` | `gunhost` re-issues a gun's kept draws elsewhere (BF4-VR's `extra_mesh`) |
| Recoil, firing | `recoil.h`, `recoilguns.h`, `recoilrun.*`, `shotcount.h`, `swayown.h`, `bulletspeed.h` | |
| Campaign scripts | `qte*.h/.cpp`, `usepoint.h`, `mountgun.h`, `mountseat.*`, `seatread.h`, `poseread.h`, `god.*` | |
| Vehicles | `cockpit.h`, `input_cockpit.inl`, `mountseat.*` | driving and flying by hand, off by default: [VEHICLES.md](VEHICLES.md) |
| Together (server play) | `posewire.h`, `posebridge.*`, `gunslots.h`, `bodyzones.h`, `drawrules.h`, `togetherdraw.*`, `holster.h`, `grenadehands.h` | with `server/mods/bfvr-sync` (Lua) and `server/vu-server.ps1` |
| Research probes | `fpbatch*`, `finder.*`, `scanthread.h`, `freetest.h`, `freeplaces.*`, `heldtest.h`, `headtest.*` | off unless a weapon.txt line says so |

## How a feature is built here (the pattern)

The glance HUD (vr/glance-huds) is the newest full example; copy its shape.

1. **The rules alone, as a header with no game calls:** `src/<name>.h` (`wristglance.h`, `browglance.h`, `drawrules.h`,
   `grenadehands.h`). Poses in OpenXR's axes, metres, seconds.
2. **A test program for it:** `tools/<name>test.cpp`, added to `CMakeLists.txt` with a comment saying what it checks. It prints
   PASS/FAIL per check and returns the number failed; the gate runs it. Write the check first where possible.
3. **One adapter that ties it to the game:** `src/<name>.cpp` or a few lines in an existing hub (`wristdraw.cpp`, `togetherdraw.cpp`).
   It logs each state change once (`Log("Wrist: the objectives shown ...")`) so the bench and the owner's logs show it.
4. **A switch:** a player setting in `release/settings/bf3vr.ini` + `config.cpp` (default: nothing changes), together-only under
   `[together]`; a bench/test switch as a weapon.txt line in `skin.cpp` (listed in its comment block near "standin 1").
5. **A bench mode** so the monitor can show it with no headset (`wristtest N`, `drawtest N`, `stand`, `fake`), and its expected log line.
6. **A row in `docs/HEADSET-CHECKS.md`**: "try X, tell me how it feels", with what the log should say.
7. Server-side data: the client Lua tells the DLL over `posebridge` (a new `GET /<what>/...` path, parsed tolerant of an older Lua);
   the pose line itself only changes together with `posewire.h` and its test.

## Where to look for how BF4-VR does it

| Here | BF4-VR (`..\..\bf4-vr\src`) | State |
| --- | --- | --- |
| `wristglance.h` | `input/gestures.*` (forearm_glance) | ported, tuned quicker (QuickWrist) |
| `wristpanel.*`, `wristdraw.*` | `ui/magazine_label.*`, `ui/vector_art.*`, `xr/theater.cpp` (body HUD) | ported; BF4 draws them as quad layers |
| magazine glance (vr/glance-huds) | the mag check in `input/gestures.cpp` (tilt the gun to see ammo) | our own rule; compare in the headset |
| HUD elements (#68) | `ui/hud_widgets.*`, `ui/hud_widget_table.*`, `re/notes/hud.md`: one hook on `UIWidgetEntity::isVisible` (vtable slot 30) hides or keeps each widget class | **not ported**: the way to kill confirmations and objectives by element instead of rectangles |
| `bodyzones.h`, `togetherdraw.*`, `holster.h` | `weapon/holsters.*`, `weapon/sling_primary.*`, `weapon/body_rig.*` | ported (#56, #57) |
| `grenadehands.h` | `weapon/grenade_hands.*`, `ui/held_grenade.*` | rules ported (#60); drawing (#54) open |
| `gunhost.*` | `stereo/extra_mesh.*` | hosting at body places (#61) |
| `itemcache.*`, `gunhostdisk.h` + `gunhost_disk.inl`, `shadercode.*` | none | each kit item saved once put away, on the body from the next run's first spawn (#129; `docs/research/saved-items.md`) |
| `kitsweep.h` (`hands_hangs.inl` KitSweepStep, skin's `SweepMute`) | `stereo/extra_mesh.*` (the item captured its first time out, its root hidden) | every kit item kept at a life's start, hidden, so each body place is drawn from the first spawn (2026-12-21); off by default since 2026-12-27 (#129): an item hangs there once it has been drawn |
| `kitsweep.h` (`hands_hangs.inl` KitSweepStep, skin's `SweepMute`) | `stereo/extra_mesh.*` (the item captured its first time out, its root hidden) | every kit item kept at a life's start, hidden, so each body place is drawn from the first spawn (2026-12-21); off by default since 2026-12-27 (#129): an item hangs there once it has been drawn |
| free hands' flight to the hand | `weapon/free_hands.*`, `weapon/magazine_flight.*` | #67: the same flight back to the sling |
| `menupointer.h` | `input/pointer.*` | ported |
| settings panel (#26) | `ui/settings_panel.*`, `common/setting_catalog.*`, `common/settings_store.*` | not ported |
| fingers for the others (#21) | `body/finger_pose.*`, `input/fingers.*` | not ported |
