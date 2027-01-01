# Roadmap: the next runs, in order

The only list of what comes next. The issues
hold the detail; this says the order and what each step needs, so a session can pick up the next one without re-reading
everything. Update it when a step is done. How the code is laid out: [ARCHITECTURE.md](ARCHITECTURE.md).

## The owner's order (2026-12-22): this comes first

The owner ranked every open issue on 2026-12-22 and closed the rest (77 as done, 6 dropped: #6, #36, #40, #41, #51, #71).
Work goes down this list, first to last; it overrides the older order below, which stays as history and for each step's
lead. A step that needs the bench or the headset waits, and the next desk step goes on. New issues go in where they fit,
after searching for one that already covers them (CLAUDE.md, "One issue per problem").

| # | Issue | What |
| --- | --- | --- |
| 1 | #134 | Revive leaves the pouch empty (fixed, try it) |
| 2 | #130 | No automatic reload for VR players; B held reloads (#94 and #106 merged here) |
| 3 | #135 | No gadget draw animation in the eyes |
| 4 | #131 | Snappier weapon switching |
| 5 | #126 | Suppression: the look and the gun effect, separately |
| 6 | #124 | Grenades: take, fist, pin, throw distance |
| 7 | #111 | Slow turn with gadgets (fixed, try it) |
| 8 | #129 | Done at the desk (2026-12-27): no kit sweep, every item once put away shows from a run's first spawn (`itemcache.h`): headset row 129 |
| 9 | #17 | Haptics: hits and rumble |
| 10 | #132 | Scout look: only live M-COMs |
| 11 | #133 | Revive marks for medics |
| 12 | #127 | Points stack in a column |
| 13 | #123 | Points reasons cut off |
| 14 | #120 | Either hand takes a grenade |
| 15 | #97 | Full gadget run in VR hands |
| 16 | #38 | Shotguns shell by shell |
| 17 | #115 | Six untried hand reloads |
| 18 | #116 | M416 by its own fit |
| 19 | #117 | MP7 reload by hand |
| 20 | #39 | Launchers and the M320 by hand |
| 21 | #107 | Which weapons work: table and in-game line |
| 22 | #72 | Guns work as in real life |
| 23 | #47 | Rail, barrel, underbarrel parts on the held gun |
| 24 | #49 | Firing states behind the told slots (closed) |
| 25 | #34 | Drawn kick and firing buzz |
| 26 | #23 | Pick up kits and guns by reaching |
| 27 | #43 | Decide: orange-marker removal hides spotted enemies |
| 28 | #26 | In-VR settings panel |
| 29 | #2 | Customize screen mirrors head and hands |
| 30 | #18 | Others see the wrists' real turn |
| 31 | #21 | Fingers for the others |
| 32 | #24 | VR players in vehicles |
| 33 | #9 | Hit boxes against the posed body |
| 34 | #69 | BF3 VR launcher |
| 35 | #125 | Launcher server modifiers |
| 36 | #113 | Bot difficulty in the launcher |
| 37 | #96 | Full weapon and attachment run |
| 38 | #73 | Map the assault rifles |
| 39 | #74 | Map the carbines |
| 40 | #75 | Map the LMGs |
| 41 | #76 | Map the sniper rifles |
| 42 | #77 | Map the shotguns and PDWs |
| 43 | #78 | Map the attachments |
| 44 | #79 | Map the sidearms |
| 45 | #29 | No draw passes the own-palette test (closed) |

**Since then (#136 to #167, not ranked by the owner; this order is Claude's till they say otherwise):**

| Group | Issues | Where it stands |
| --- | --- | --- |
| Shooting | #167, #126, #125, #166 | in `vu/main`, waits for the headset (rows 225, 226) |
| Crashes | #137, #138, #139, #143, #144, #156 | #144 fixed; #137's crash at `+133C137` found and fixed, not seen in the game yet (2027-01-01, [crashes.md](research/crashes.md)); the others seen, causes not all known |
| Guns in the hands | #136 | in `vu/main`, waits for the headset |
| Vehicles, moving and fighting | #140, #141, #142, #145, #146, #148, #151, #155, #157 to #160 | in `vu/main`, waits for the headset (rows 206 to 220) |
| Vehicles, the look and comfort | #147, #149, #150, #152, #153, #161 to #163 | in `vu/main`, waits for the headset |
| Vehicles, still open | #154, #164, #165 | #154's cause not known, a lead in [vu-step.md](research/vu-step.md) that the next bad session's log settles; #164 to verify on the bench (`pilotstick`, written, not run yet); #165 works on the bench (`climbin`, 2026-12-27), waits for the headset (row 233) |

The bench's next steps in order: [the run of 2027-01-01](runs/2027-01-01.md).

What a step needs decides when it can run:

- **desk**: code, tests, docs; no game, no server, no focus. Runs any time, even while the owner plays (builds load the CPU
  for a minute or two; the gate builds into `build-gate\`).
- **bench**: our server and the VU client on this PC, the game window in front. Runs any time, the owner there or not
  ([SAFETY.md](SAFETY.md), rule 9).
- **headset**: the owner in the headset: collected as rows in `docs/HEADSET-CHECKS.md`.
- **owner**: a decision only the owner makes.

# History: the older order (2026-12-05 to 2026-12-16)

Kept for each step's lead; the list above decides.

## 0. Waiting to land

| What | Where | Needs |
| --- | --- | --- |
| The glance HUD: quicker wrist minimap, ammo card at the magazine with grenades, the objectives' markers in the world at the brow | `vu/main` (merged 2026-12-06; bench: `wristtest 2` drew the ammo card and minimap; Damavand Peak Rush: the client Lua's two M-COMs drawn as markers where they lie) | **headset**: rows 53-55. The minimap's corner of the HUD came out empty on the bench 2026-12-06 (Subway and Damavand): the wrist minimap has nothing to show until that is found |
| The HUD by natural movements (#100): the map on the wrist itself, the objectives at the brow found wherever you face, the game's flag icons gone from the view | `vu/main` (2026-12-16; bench: `bench-scenario.ps1 wristmap scout` on Conquest and Rush) | **headset**: rows 86, 87 |
| The rest of the HUD in the world (#100, the owner's table of 2026-12-16): hit marks, points at the muzzle, people at the brow, the use prompt at its object; squad list, kill feed, chat, crosshair, name tags off | `vu/main` (2026-12-17; bench: `bench-scenario.ps1 worldmarks`, the prompt at a Humvee, TOW, kit and M-COM) | **headset**: rows 88-91 |
| Merged 2026-12-06 | `vr/learner-feed` (#36, off without `learnguns 1`), `research/server-grenade` (#62, the lab's Lua and its findings), `vr/mp-actions` (#41, headset row 32) into `vu/main`; their issues stay open as they were | |
| Done 2026-12-06 | all old worktrees removed (only build output in them; `-50`'s uncommitted `fpbatchlog N` saved to `vu/main`, `-41`'s line to `vr/mp-actions`); merged branches deleted | |

## 1. The owner's list from the 2026-12-04 headset test (first)

| # | Issue | What | Needs | Lead |
| --- | --- | --- | --- | --- |
| 1 | #65 **done 2026-12-06** (headset row 36) | The together launch never applies `gamesettings.txt` (AA post blurred the picture) | desk, then bench | `tools/gamesettings.ps1` and `tools/launch_vr.ps1` are the campaign's way; call the same from `together\join.ps1` and `start-test.ps1` before the client starts; test: the profile's `AntiAliasingPost` after a launch |
| 2 | #67 | Letting go never drops the gun: it flies to the sling or holster | #61 first, then desk + bench | **analysed 2026-12-06 (comment on #67):** in together mode `hands.cpp` turns holster.h off, so `grasp`'s `stows` is never set and a let-go goes to `kLoose`. Fix: together let-go sets `HandIn::stows` (to `kStowed`), togetherdraw's `TakeIntoHand` sets `Frame::drawSide`; but `kStowed` is drawn nowhere, so #61 (the gun drawn at the sling) must land first or the gun vanishes |
| 3 | #66 **built 2026-12-16, waits for the headset** (rows 77-79) | The others' view of a VR player: what they hold and how | headset | All in `vu/main`, bfvr-sync 0.2.18 (issue comments have each bench run): the twitch measured and calmed (`tools\twitchcheck.ps1`), the gun on the sling (flag 64), the mirror's stand-in carries your kit and attachments (`mirror kit`), an item in the left hand (flag 128), the left hand seated on the gun (`set gunseat`), the gun, knife (flag 256) and M67 (flag 512) turned as the controller holds them, at the palm (`set held`). Each has an `off` to compare. Next only after the headset: the knife and M67 meshes' axes on remotes (judged from shots only), the pistol's support hand, a possible pop at the seat's 35 cm gate |
| 4 | #35, #54 **built, waits for the headset** | Knife and grenade from the chest as in BF4-VR | headset | rules done (#56, #57, #60); the knife and the M67 drawn on the chest (#55, headset row 71); the throw by hand (row 73), the knife in the VR hand (row 74), the M67 in the hand (da68d87, row 76), both kept through a death (row 75) |
| 5 | #68 | More HUD: kill confirmations first | desk (research), bench | **port BF4-VR's widget approach** (`re/notes/hud.md` there): find BF3's `UIWidgetEntity::isVisible` in `build\bf3_mem.exe` (REA), list the HUD's widget classes, then show or place each element on its own (kill confirmations, objectives) instead of cutting rectangles out of the HUD picture |
| 6 | #17 **done 2026-12-06** | Hover buzz at the body's places: together mode had none (only the campaign's holsters ticked); now one pulse a place (headset row 35) | | |
| 7 | #15 | Sharpness | headset | 72 Hz on the Quest (not 120), AA off (done by hand), `[window] size` 2900; then compare with BF4-VR |

## 2. Measure what the glance HUD guessed

- **The minimap's corner** came out empty on the bench 2026-12-06 (`wristtest 3`'s `hudgrab.bmp`, Subway and Damavand Peak: the squad list
  drawn, the minimap, its team bars and the ammo counter not; `vars.miniMap` on): found on 2026-12-03, gone since. (The objectives' rectangle
  is gone: the brow draws its own markers from the client Lua's objectives, `objmarks.h`.)
- **The magazine's point** (`wristglance::Magazine` offset 12 cm ahead, 3 cm under the grip): from the gun's own magazine bone or
  draw (`magposes.h` has each gun's magazine for the hands), per gun instead of one guess.

## 3. Architecture work (makes everything after easier)

| What | Why | Needs |
| --- | --- | --- |
| Glance panels as OpenXR quad layers | painted into the eyes they are resampled twice; BF4-VR's are sharp quad layers. `xr_runtime.cpp` already submits one quad (the theater); a swapchain per panel, its pose from `wristpanel` Quad | desk, then headset |
| The HUD by widget (see 1.5) | rectangles are guesses per window shape; widgets are exact and per element | desk (REA), bench |
| A recorded controller session for the bench (#25): built 2026-12-16 | the simulated headset plays hands and buttons by script, `bench-scenario.ps1` checks the logs ([TOGETHER.md](TOGETHER.md)); left: a real session recorded (`inputrec 1`), headset row 83 | headset |
| `hands.cpp` and `skin.cpp` by part: the fork's own blocks moved out 2026-12-16 (`src/hands_*.inl`, `src/skin_*.inl`) | 95% of both is the original's, with 117 commits of theirs in four weeks: moving that would make every upstream merge hand work, so it stays. New fork code goes into an `.inl` or, better, an engine-free header with a test | nothing left but that rule |
| A settings panel in VR (#26) | BF4-VR's `ui/settings_panel` + `common/setting_catalog`: every setting live, no ini editing in the headset | desk, bench |

## 3b. Multiplayer: the launcher, the directory, testing with other VR players

The owner's goal (2026-12-06, [MULTIPLAYER.md](MULTIPLAYER.md)): a dedicated server on its own machine, players joining from a
browser; first milestone **M1, a squad of VR players against bots** (#70), the end goal 64 in VR. SAFETY.md rule 2 was widened
for it the same day. [LAUNCHER.md](LAUNCHER.md) is the one-window launcher's plan (#69).

| Done 2026-12-06 (vu/main 81d92b5) | Checked how |
| --- | --- |
| The VR directory `server/vr-directory.ps1` (TCP 47300), the server mod's heartbeat (`vu-server.ps1 directory`), `join.ps1 -Browse` | `tools\vrdirectorytest.ps1` on loopback; **the heartbeat from the real server not yet** |
| The server mod's version in `bf3vr.log` (`/mod/version/`, `kServerModNeeded`) | builds; **not yet seen live** |
| `server\host.ps1` (a session in one command) and `vu-server.ps1 squad` (players on US, fun-bots on RU only), the dedicated machine's setup in MULTIPLAYER.md (vu/main 9d01f9e) | `host.ps1 -Check`; **squad and host not yet run against the server** |
| The pose relay by distance, no bots (`src/relayrules.h`, `rcon bfvr.sync relay`); the M1 session checklist (HEADSET-CHECKS rows 37-44) | `relayruletest` (the Lua's numbers checked); **not yet run on the server** |
| The session report (`Make a report.bat`, `together/session-report.ps1`) | `tools\sessionreporttest.ps1`: nothing private in the zip |
| The gate runs both .ps1 tests | gate green |

Next, in order: (1) **bench**: one run, `server\host.ps1` instead of `start`: it checks the heartbeat (`rcon bfvr.sync directory`
says `ok`), `squad` (fun-bots answers `OK` to each setting, bots only on RU once the client is in) and the version line (`log`
shows "the server runs bfvr-sync 0.2.1"), with the glance HUD's check (section 0). (2) decided 2026-12-06: servers keep their game password
and list as `invite` for now; an open server for anyone with a headset and the game is the end goal, the owner's call later. (3) **desk**: the launcher window (#69 phases 3-6). (4) **owner**: the squad session with the original maintainer
(each sends a session report afterwards).

## 4. The rest of the queue

**Where it stands, 2026-12-16** (the others' view, #66, finished on the monitor): the open `agent-ready` issues below are free to take; nothing of #66 or #54 is
left for the bench. #97 is under way: the defibrillator's paddles (headset row 80), the repair tool (row 92), the medic bag and the ammo box (row 93; 2026-12-18) are in the VR
hands; next the radio beacon and T-UGS (bodies with moving parts, measured in `docs/research/mp-loadouts.md`); the C4's hold still to be read.

`gh issue list -R DanInDev/Battlefield-3-VR-The-Great-Destroyer --label agent-ready`: #33 (Russian arms), #38 (shotguns),
#39 (launchers), #41 (gadgets, knife, spotting from the controllers), #45 (sight rows), #50, #51 (learned guns held: the pistol
glued to the face, seen 2026-12-04). `ready-for-check` issues wait for their headset rows. `/work-queue` runs them unattended.

## Saving usage in a run

- Build and run one test: `tools\make.bat <test>` then `build\<test>.exe`; the full gate only before a commit.
- Read a header's first comment (`grep -m1 '^//' src/*.h`) instead of the file; ARCHITECTURE.md's table says which file.
- Bench checks: one PowerShell call that installs, sets the weapon.txt line, waits and greps the log, rather than step by step.
