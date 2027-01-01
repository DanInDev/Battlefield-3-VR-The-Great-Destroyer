# BF3 VR (Great Destroyer fork): notes for agents

The owner's fork of **BF3 VR: The Great Destroyer** (criminalvictory's campaign VR mod, MIT) that adds **VR together**: BF3
multiplayer in VR on our own Venice Unleashed (VU) server, other players seeing a VR player's head, hands and gun. Plans
and open work live in **this fork's GitHub issues** (DanInDev/Battlefield-3-VR-The-Great-Destroyer); verified facts live in
`docs/`. Read those instead of reconstructing history. The method is bf4-vr's (`..\..\bf4-vr\CLAUDE.md`), fitted here.

## Start here

- `docs/ROADMAP.md` for what to do next (in order, and what each step needs: desk, bench, headset, owner), and
  `docs/ARCHITECTURE.md` for how the code is laid out (the parts by file, the pattern a feature follows, BF4-VR's matching files).
- `docs/HANDOVER.md` for how the together pieces talk and what was learned; `docs/TOGETHER.md` (hosting, the test bench) and `docs/HEADSET-CHECKS.md` (what waits for the headset).
- `README.md` the together package for players; `README-CAMPAIGN.md` and `CHANGELOG.md` the original campaign mod's.
- `docs/research/` the engine and weapon notes (one file per gun or system); `CMakeLists.txt`'s comment above each test
  says what it checks.
- `docs/MULTIPLAYER.md` the dedicated server, the VR directory and the milestones (M1 is #70); `docs/LAUNCHER.md` the BF3 VR
  launcher (`src/launcher/`, #69).
- **Every weapon as the real one:** the mapping issues carry it (the general mechanics #72; the guns by class #73-#77; attachments #78;
  sidearms #79; every gun with every attachment #96; gadgets #97). The verified half goes into `docs/research/mp-weapons.md`; which gun works how is
  `docs/WEAPONS.md`, where its rounds go `docs/research/shot-lines.md`. BF4-VR's `docs/tasks/all-weapons.md` is the model (five properties per gun).
- **One home per topic**, the others link to it: rules `docs/SAFETY.md`; order of work `docs/ROADMAP.md`; controls the README's table; defaults
  `release/settings/bf3vr.ini`; setting up to play `docs/SETUP.md` (new users: keep it this short; hosting goes in `docs/HOSTING.md`); RCON words and the bench `docs/TOGETHER.md`. `tools/docscheck.ps1` (in the gate) finds dead links and doubled rows.
- `docs/SAFETY.md` is binding: the campaign and VU servers running bfvr-sync only (ours, or another host's that invited us
  or listed it in our VR directory; widened by the owner 2026-12-06), never official multiplayer; nothing while Battlefield 6 /
  EasyAntiCheat runs; the server key, passwords and join link are never printed; no dumps, screenshots or logs committed.
- **The original repository** (`upstream`, criminalvictory) is the campaign mod's home. Its code may be reused (MIT, and its
  maintainer welcomes it); this fork never writes to it: no push, issue, comment or pull request there unless the owner
  sends it. `gh` is set to this fork (`gh repo set-default`); keep `-R DanInDev/...` on anything that writes.
- **BF4-VR** (`..\..\bf4-vr`) is the sibling mod on the same engine generation: its notes (`re/notes/`, `docs/architecture/`)
  and tools are the reference for anything Frostbite. Copying between the two is fine; credit the file and function.
- **Overlord** is the quality reference for skeleton and weapon handling. GPLv3: study the design, never copy its code.
- **Reverse engineering:** the decrypted image is `build\bf3_mem.exe` (git-ignored). REA (MCP tools `mcp__rea__*`, skill
  `reverse-engineer-anything`) drives Ghidra on it; the full analysis is slow, so open it once per session. The memory
  tools in `tools\` (`peek`, `watch`, `findcode`, `fields`, `owner` ...) read the running game. Same rules as all tools: never
  while Battlefield 6 / EasyAntiCheat games run.

## Loop

```powershell
build.bat                                   # bf3vr.dll + injector.exe into build\ (x86 Release); tools\make.bat <targets> builds a few
tools\gate.ps1                              # the gate (build-gate\, the tests something changed for; -All: every one): green before anything is called done
tools\together-bench.ps1 install            # this build into the together test install (%LOCALAPPDATA%\bf3vr-together)
tools\together-bench.ps1 start              # our server (peaceful bots), the client joined with the mod, deployed
tools\together-bench.ps1 status | log | shot <file.png> | set '<weapon.txt line>' | rcon <words>
tools\selftest.ps1                          # the campaign's never-break checks (campaign running in stereo; tools\resume.ps1)
```

Live files sit beside the DLL: `bf3vr.ini` (settings, template `release/settings/bf3vr.ini`), `weapon.txt` (180-odd live
commands, listed in `src/skin.cpp` near "standin 1"), `depth3d.txt`, `freehands.txt`. Logs: `bf3vr.log`,
`injector-together.log`, `rcon bfvr.sync report`. A headset test needs the owner, who does one when the work can't move
any further without it: keep going on everything else, and collect the requests in `docs/HEADSET-CHECKS.md`.

## Done means verified

- Nothing is "done" without `tools\gate.ps1` green (the build warning-free, every test something changed for, no forbidden files; `-All` before a release) and, for
  behaviour in the game, the live check with its raw output (a test's lines, a bench `status`/`log` line, an RCON answer, a
  `shot`). State what was not checked.
- Write the check before the change where possible: a test program (`tools/<name>test.cpp`, added to `CMakeLists.txt`
  with its comment) or the bench command and expected value.
- What only the headset can judge ends at "ready for your check", with a row in `docs/HEADSET-CHECKS.md`.
- A dead end, a misleading tool or a new address is written down when it happens (`docs/research/`, `docs/TOGETHER.md`,
  "Tool pitfalls" below), so the next session does not repeat it.

## Branches (the owner, 2026-12-01: this fork is the BF3 home)

- **`dev`** is the working branch (the owner, 2026-12-28, as in bf4-vr): every task branches from it and merges back into it.
  Pull requests on this fork target `dev`.
- **`vu/main`** (the fork's default) holds releases only: what players read and download the server scripts from. It changes only at a
  release: `git switch vu/main`, `git merge --ff-only dev`, a tag `vx.y.z-multiplayer` (the first release was `v0.1.0-together`) on it, push both, `BF3-VR-Setup.exe` and the zip from
  `tools\package-together.ps1 -Installer` tested in the game and put on the Releases page under those names (the launcher's update looks for that one).
  `BF3VR_VERSION` in `CMakeLists.txt` is the tag's version: raise it in `dev` first. Nothing is committed on it directly.
- **`main`** mirrors the original's `main` and moves only by `git merge --ff-only upstream/main`
  (`tools/agent/pre-command.ps1` refuses anything else). The original's new work reaches us by merging `main` into
  `dev` on a branch `sync/upstream-<date>`, `tools\gate.ps1 -All` green there, then into `dev` (as "Merge main (a17eb6f ...)" did).
  `docs/UPSTREAM-SYNC.md` says which side each mode follows (the campaign the original's, together mode the fork's) and what to
  check in the next one.
  Check `git fetch upstream` at a session's start and say what is new.
- **Consolidate at a session's start** (the owner, 2026-12-18; always, without asking): `hobby\bf3-vr` should hold only this
  checkout (beside its own `CLAUDE.md` and `.claude`). For every other folder there (task worktrees such as `bf3-vr-<task>`, empty folders, loose notes): if its work is
  merged into `dev` (`git merge-base --is-ancestor <its head> dev`) and it has no uncommitted change, remove it
  (`git worktree remove --force`, then `git worktree prune`). If it isn't merged, merge it (its own branch, the gate green)
  or, when it's a dead end, keep its history as a local `archive/<name>` branch, then remove it. Loose notes already on an
  issue or in a commit go; others go into the issue they belong to first. The local `archive/*` branches (the old RE repo,
  the original author's notes pack of 2026-11-13) are never pushed.
- **Releases** (a together package, #6) and anything sent to the original repository need the owner's go.

## Unattended runs

`docs/UNATTENDED.md` is the method; `/work-queue` runs it over the issues labelled `agent-ready`. Between
`tools\agent\run.ps1 start` and `stop` the hooks in `.claude/settings.json` refuse pushes, work on `main`, `vu/main` and `dev`,
opening or closing issues, upstream, packaging and the server's setup, and a turn cannot end with the gate red. One
issue per branch; green branches are collected on `night/<date>`; three failed attempts park an issue as `agent-blocked`
with what was tried. State lives in issues and files, never only in the conversation. The hooks load only in a session
opened in this folder.

## Conventions

- **The fork's own code stays out of the original's big files:** `hands.cpp` and `skin.cpp` are 95% the original's and change there daily. A new block of
  ours goes into an engine-free header with a test, or, where it needs their state, into `src/hands_<part>.inl` / `src/skin_<part>.inl` included where it
  would have stood (2026-12-16). Never move the original's own code: each upstream merge would then be hand work.
- C++20, MSVC, x86 (`build.bat`; `x64` only on request), the original's style: 4 spaces, comments that say why and what
  was measured. Keep the original's files recognisable so upstream merges stay easy: new together code in its own files
  (`together*.h`, `posewire.h`, `posebridge.cpp`, `menupointer.h` ...), a small call in the shared ones.
- Every engine address is verified (bytes against `build\bf3_mem.exe`, ideally in a test that SKIPs without it) before it
  is hooked, with the evidence in `docs/research/`.
- Server side: VeniceEXT Lua in `server/mods/bfvr-sync`; its pose line must stay in step with `src/posewire.h`
  (`posewiretest`).
- Commit messages say what changed and why, in a sentence (see `git log`); they end with the session's `Co-Authored-By:` line.

## Working with the owner

- **Claude is the only maintainer of this fork** (the owner, 2026-12-06, as in bf4-vr since 2026-11-20; "the only maintainer", 2026-12-18): the together work,
  the launcher, the weapons and whatever else the fork carries. It decides the architecture and how things are set up, and
  works through the open issues on its own, in the order `docs/ROADMAP.md` gives (the owner's ranked list of 2026-12-22 first).
  **Life-like over easy:** never settle for a shortcut that costs VR immersion; judge features against native VR shooters.
  Each gun works as the real one does (where the game's own model differs, as the drawn gun does), and every gun, attachment
  and gadget that has a feature in reality gets it, to the same bar (gate, monitor check, verifier, headset row): the
  checklist was #71
  (dropped 2026-12-22); the mapping issues #73-#79 and #96 carry it.
- **One issue per problem** (the owner, 2026-12-22): before opening an issue, search the open and the closed issues
  (`gh issue list --state all --search "<words>"`) for one that already covers the problem or the feature, and add to that
  one (a comment, and reopen it if it was closed) instead. A new issue only when nothing fits; then it names the nearest ones.
  Duplicates found later are merged into one and the others closed with a pointer (#94 and #106 into #130, 2026-12-22).
- **Working on its own, the night included** (the owner, 2026-12-06): when the owner is away or asleep, Claude keeps going:
  desk work (code, test programs, research, docs) and bench work any time. The bench has no owner guard any more (the owner,
  2026-12-06: "Remove the guard - as said you are welcome to run it yourself if it is bothersome I will stop it"): it clicks,
  presses keys and takes the focus whenever it's run, and the owner stops it if it's in the way. An "owner idle 0 s" reading is
  no reason to stop or wait. Headset rows collected for the next session. A long unattended stretch runs
  under `docs/UNATTENDED.md` (`/work-queue`). It never waits on the owner while other work can move, and every stop leaves
  its state in the issue (what was done, the raw check, what is next).
- **Claude is the main worker on this repository** (the owner, 2026-12-06): one branch per task, from `dev`; it decides
  when to merge into `dev` and push `dev` and its branches to `origin`, without asking: the gate green, the monitor
  check done, and what only the headset can judge named in `docs/HEADSET-CHECKS.md`. After a merge, delete the branch
  locally and on GitHub, and say what was merged in the report. Unattended runs keep their own rules (no pushes or merges
  into `dev` during a run; the report lists what to merge). Still the owner's: releases (#6), anything sent upstream,
  `docs/SAFETY.md`, and the owner's own installs and settings.
- A new player-facing setting gets its line in `release/settings/bf3vr.ini` and its read in `src/config.cpp`, with a
  default that changes nothing for a player who never sets it; together-only settings go under `[together]`.
- New logic that needs no game gets a test program; each feature that needs the headset gets a row in
  `docs/HEADSET-CHECKS.md`; post monitor results on its issue.
- Headset sessions (the owner, 2026-12-02): the owner tests when nothing else can move without the headset, so never stop
  or wait for one while other work can go on. No limit on the number of checks: list every open row of
  `docs/HEADSET-CHECKS.md`, foundations first (the rows others depend on, such as the hands following the controllers),
  each "try X, tell me how it feels".
- Report in plain language: what changed, what was verified on the monitor, what still needs the headset.
- A sudden regression with no code change: diff the live `bf3vr.ini` against its dated backups beside it first.

## Token economy (the owner, 2026-12-06)

One long session (944 calls, 2026-12-06) spent about a third on the instructions re-read each call, a third on whole files
read and carried along, and a fifth on subagents, most of that on repeat verifier rounds. The rules that follow from it:

- **Read the part, not the file.** `src/skin.cpp` (~19,100 lines), `src/hands.cpp` (~13,400), `tools/holstertest.cpp`
  (~9,300) and the other big tests are never read whole: Grep for the symbol, then Read with `offset`/`limit` around it.
  Whole reads only for files under a few hundred lines. Don't re-read a file just edited to check it.
- **Who uses it, where is it:** `python tools\cxx.py refs|def|callers <name>` asks clangd (1-3 s once indexed; the first run about half a minute), and
  finds every use and no comment. graphify was tried on `src` the same day (2026-12-16) and left: it missed both calls of `skin::SetHang` from
  `hands.cpp` and all of `itemrows::PartInHand`.
- **Fewer, bigger steps.** Chain what doesn't need a look in between into one command (the bench's wait, click, sleep and
  log read; build, gate and commit). Cut log reads down: `Select-String ... | Select-Object -Last N`, lines trimmed.
- **One verifier per issue.** After a REJECT, fix it and send the same verifier the fix (SendMessage: the commit range and
  its numbered problems) to re-check only those points. A fresh verifier only when the fix reaches beyond the rejected points.
  The verifier runs on Sonnet (its frontmatter, a trial from 2026-12-06): if it misses something a review later finds, note it
  on the issue and in this list, and put it back on the session's model.
- **Subagents for breadth only.** A survey agent gets a narrow question and answers with the conclusion, not file dumps;
  anything a few Grep/Read calls settle is done inline.
- **Connectors:** the owner turned off the ones this work never uses (mail, Drive, meetings, Microsoft docs, 2026-12-06).
  Don't ask for them back unless a task needs one.

## Testing without a headset

- **The simulated headset first** (#25, `docs/TOGETHER.md`): `tools\together-bench.ps1 start -Sim`, then `sim '<line>'` moves the head, hands and
  buttons by script and `tools\bench-scenario.ps1 all` runs the written checks. New behaviour behind the controllers gets a scenario in `tools/scenarios`.
- Without `-Sim` there is no OpenXR session on the bench: no controllers, so hands aren't placed, `burstnow` saves nothing and
  `input::Sync`/`FeelGame` don't run (#25). Use `set 'streamview 0'` + `shot` (both eyes in the window), the stand-in's
  made-up poses (`stand on`, `fake ...`) and log lines that run outside `Sync`.
- The campaign: Battlelog's PLAY CAMPAIGN, then `tools\resume.ps1`; `weapon.txt` `standin 1` holds the rifle while the
  controllers sleep. `tools\selftest.ps1` puts back what it changed; anything you set by hand, put back yourself.
- BF3 and BF4 cannot run at the same time on this PC.

## Tool pitfalls

- **Backslashes through the shell:** a `python - <<'EOF'` heredoc or `python -c` in the Bash tool turns `\\` into `\`, so
  Windows paths and escapes became tabs, backspaces and vertical tabs in .md, .ps1, .lua and .cpp files. Use the edit tools
  for any text with a backslash; after bulk edits check files for control characters.
- **gh picks the original repository** when no default is set (the `upstream` remote): `gh issue list` showed criminalvictory's
  issues (2026-12-01). The default is set to this fork now; `tools\check-env.ps1` says if it is lost.
- **Bench clicks:** positions are fractions of the client window, measured per window shape (16:9 menus: the soldier card
  338/1296, 390/759; DEPLOY 1336/1920, 771/1080). (The owner guard that made clicks wait ~25 s is
  gone, 2026-12-06.)
- **Focus tests:** don't open Notepad (Windows 11 restored the owner's own tabs, one unsaved); use another window of our own.
- **A gun given bare can miss parts** (2026-12-23): some magazines and sights are meshes that come with an accessory. `bfvr.sync give` needs
  `Weapons/Common/NoPrimaryAccessory`, `NoSecondaryAccessory` or `NoOptics` for them (`docs/research/own-magazines.md`).
- **Reinstalling bfvr-sync or reloading extensions with a client connected** drops that client: do it before joining.
- `givegun`-style tools from BF4-VR don't exist here; the live file is `weapon.txt`.
- 2026-12-02: after the checkout moved (`hobby\bf3-vr-gd` to `hobby\bf3-vr\bf3-vr-gd`) `build.bat` failed ("CMakeCache.txt directory
  ... is different"). Remove only the generated `build\CMakeCache.txt`, `build\CMakeFiles\` and `build\_deps\*-subbuild\`;
  the dumps and recordings in `build\` stay.
- Tests whose data only the original author's PC has (mesh dumps, gun shapes, `bodytest_points.bin`) SKIP here, naming the
  file (#27); `tools\gate-known.txt` is empty. A test that fails only on this PC gets a line there with its issue, never a
  quiet pass. A timing check measures against this PC's own speed, not a fixed time (aimsweeptest 22).
- The command permission check sometimes returns no verdict; the same command usually passes on a retry.
- Windows PowerShell 5.1: `[string](Get-Content <empty file> -Raw)` stays `$null`; use `"$(...)"` before `.Trim()`.
- `drawscan` logged nothing on the bench before 2026-12-02 (#29): the mod kept only 288 bytes of each palette without hands
  active, and the scan wanted all 4096. It read as "no palette is the player's own". Fixed (the scan keeps whole palettes);
  `owntrace N` says what the own-palette test sees at each arms and gun draw.
- From PowerShell, `cmd /c build.bat` in a worktree (or after `Set-Location`) found no build.bat: call it by its full path.
- The run hooks match words anywhere in a command: a `gh issue comment` whose text named the server's mod list was refused
  (2026-12-02). Write a comment or issue body to a file first and pass `--body-file`.
- Two versions of `together-bench.ps1` (two worktrees) in one PowerShell process clash on their `Bench` type: run the second
  in its own `powershell -File`.
- 2026-12-02: "Could not bring the client to the front" from `together-bench.ps1 start`/`pick`: another program held the
  foreground (the owner's own game) and Windows refuses `SetForegroundWindow` from a background process. "Owner idle" counts
  only mouse and keyboard, so a gamepad player reads as away. The bench
  takes the focus without asking now (the owner, 2026-12-06); if Windows still refuses it, the owner's program is in front: say so.
- `small` is a Windows macro (`#define small char`, rpcndr.h through d3d11.h): a variable named `small` gave "type 'char' unexpected" (#59,
  2026-12-02). Like `near`/`far`, don't use it as a name in anything that may include windows.h or d3d11.h.
- The bench's `shot` is too slow for anything under a second (a knife swing): `burstnow` saves nothing with no session. Grab the screen
  in a loop from one PowerShell process instead (the window's rectangle from the log's `Window: fitted ... WxH at (X, Y)`, DPI-aware).
- 2026-12-06: the bench client runs at ~7 fps (the stream view and HUD cost ~150 ms a frame), so `key`'s 80 ms press fell between frames:
  `key 2` never drew the pistol while `f` sometimes did. `key` now holds 400 ms. A script of your own that presses keys must pick the client by
  its window title (`Battlefield 3 - Venice*`): the server's console is a `vu.exe` window too, and the first one found took the keys.
- PowerShell 5.1's `Set-Content -Encoding utf8` writes a BOM: a commit message file made so starts the subject with one. Write it from the Bash tool (`printf ... > file`) or with the Write tool.
- 2026-12-03 (#62): on our VU server started **`-Headless`**, server Lua made no entity (not even an explosion) and `TraverseAllEntities` saw none; started windowed (`vu-server.ps1 start`) with no player, after serverInfo said `AcceptingPlayers`, it made grenades and saw 2770 entities. Server Lua that makes or finds entities: run the server windowed. Commands sent before the level loaded (`ConnectedToBackend`) also find nothing. Writing `PhysicsEntity(e).velocity` on a made `ServerGrenadeEntity` crashed the server twice (the first crash was put down to a hot reload; that command pushed too). The server keeps no log of Lua's `print`: answer through RCON.
- 2026-12-14 (#66): `rcon modList.ReloadExtensions` (to load an edited bfvr-sync) kills the bench soldier, drops VR_Stand and resets fun-bots: bots
  spawned on both teams after it. Run `vu-server.ps1 squad 8` again, deploy, then `stand on` and `mirror <name>`.
- 2026-12-14: the bench's focus was refused with **`SearchHost`** (Windows' Start/Search panel) in front while the owner used the PC; an Alt tap
  doesn't get past it. Nothing to do but wait for the panel to close.
- 2026-12-14: RCON `serverInfo` names the map list's map, not the level running: after `mapList.clear`/`add`/`runNextRound` it said MP_Subway while
  the client still played Seine Crossing (the client's objectives line and its position told). A second `runNextRound` changed the level.
- 2026-12-14: our server crashed ("VU Error" window, a dump in `%LOCALAPPDATA%\VeniceUnleashed\dumps`) as the bench client left and rejoined,
  its soldier last holding a gun given with attachments by `bfvr.sync give`; the cause not proven. `vu-server.ps1 stop`, `start`, then the bench's.
- 2026-12-26 (#139): a dump in VU's `dumps` may be the client's or the server's; one was put down to the server for a night. `python tools\crashdump.py`
  says whose each is and its fault; with the start of a dump's name, its registers and stack, and the other threads in the same calls (#137's race was seen only there).
  What the dumps told: `docs/research/crashes.md`.
- 2027-01-01: `build\bf3_mem.exe` was never on this PC, so 29 tests skipped their checks of the game's code. `tools\vuimagecheck.ps1` (in the gate) runs them on `build\vu_mem.exe`, the client this
  fork runs in; where VU has changed the code is in `tools\vuimage-known.txt`. A new hook of ours: look there first whether VU has one at that place.
- 2026-12-14 (#66): a twitch of the others' arms shows only in frames next to each other: `shot`, PrintWindow grabs and the Lua's own reads
  (it reads back what it wrote) all looked steady while the owner saw it. `tools\twitchcheck.ps1` records the left eye at 60 fps (ffmpeg
  gdigrab) and `tools\pops.py` scores the frames that jump away and come back. Frame the stand-in whole (a close crop is mostly the viewer's
  own drift) and compare several runs each: one setting scored 0.12% and 0.38%.
- 2026-12-14 (#66): `twitchcheck.ps1` leaves the last setting in place: a run ending in `apply off` left the next runs measuring an unposed
  stand-in (all zeros). Put `apply on` back. A `modList.ReloadExtensions` killed both soldiers up to a minute after the bench had deployed
  again: wait ~70 s after a reload before deploying. A round's end moved the server to the map list's next level (MP_Subway).
- 2026-12-27 (#21): a server-made player ignores its `EntryInput` until its soldier gets `SingleStepEntry(player.controlledEntryId)` every tick (docs/TOGETHER.md, "The
  stand-in's body"). Never give another mod's player an `EntryInput` of ours: after `modList.ReloadExtensions` the server crashed, most likely on the freed object.
- 2026-12-14 (#95): on the bench the stand-in's right hand counts as the hand's own controller (its tracking flags are its own, never refreshed without
  a session), so with together holsters it "lets go" about a second after every key switch and the gun goes to its place. To hold a gun for longer, run
  `freehands.txt` `test 11` (a test hand that squeezes). The body places sit below the game camera's view on the bench: judge them by the log's
  `drawn at the sling/hip in the second: passes ...`, not by `shot`.
- 2026-12-15 (#54): Git Bash's `sed -i` rewrote `src/input.cpp` with LF endings: m1911test's check 12 (it finds `"    if (b.grenade)\r\n"` in the
  source) failed in the gate. Edit with python keeping the file's own line ending, or check `grep -c $'\r$'` after a sed.
- 2026-12-15 (#54): RCON answers come back joined on one line through `together-bench.ps1 rcon`: a per-line filter of `bfvr.grenade track`
  hid every path line. Match the joined text with a regex. In VU Lua, `MakeWritable` is the data container's (`WeaponFiringData`), not a struct's
  inside it (`ShotConfigData`: nil). `bfvr.grenade find` before anyone had spawned found the unlock but read no shot: find again after a spawn.
- 2026-12-14 (#66): VU's client `vu.exe` is BF3's own image at 0x400000 (the log's `bf3.exe+X` offsets and engine addresses hold there).
  `tools\dumpimage.ps1 -Process vu -Out build\vu_mem.exe` (32-bit PowerShell) dumps it for dumpbin. To find where the game keeps something
  of another soldier's: write a marker from Lua, `posescan x y z` in weapon.txt to find it, `posewatch <hex>` for its writers.
- 2026-12-16 (#55): the bench's **G key throws** an M67 (hold and release), it doesn't just draw it: after two presses the kit had none left and
  key 5 drew nothing. Draw it with key 5 and refill with `rcon bfvr.sync give <me> Weapons/M67/U_M67 6`. On the bench the stand-in holds the rifle,
  so the hands' targets always have `gun` set; the arms' look with a knife or grenade in hand needs the headset.
- 2026-12-16 (#25): a trigger pull or key that does nothing on the bench: look for `Focus: the game's window is not in front` in `bf3vr.log` first. The
  controllers still move the hands then, so only the shot is missing. `bench-scenario.ps1` says so beside a failed check.
- 2026-12-16: our server crashed on its own after 40 minutes (a dump in VU's `dumps`, a "VU Error" window left), cause not looked into. The next `start` waited
  3 minutes and gave up; `vu-server.ps1 start` alone a moment later worked.
- 2026-12-16 (#100): **Conquest's round restarts about 30 s after the first player joins** an empty server, and puts everyone back on the deploy screen: pictures and scenarios
  run then show only the menu. `together-bench.ps1 deploy -Sim` a second time and it holds. `together-bench.ps1 start` right after `vu-server.ps1 start` fails: wait till
  `vu-server.ps1 rcon bfvr.sync stats` answers `seen=`. In PowerShell a helper function named `R` runs `Invoke-History` instead (an alias).
- 2026-12-16 (#100): `modList.ReloadExtensions` with the client connected froze the client: stop the client, reload, start it. Red bands at the picture's top and bottom are the
  mod's "window not in front" warning, and shots don't go out then. `vars.roundStartPlayerCount` above 1 restarts a one-player Team Deathmatch over and over ("too few players").
- 2026-12-17 (#100): `bring` on sloping ground leaves the bot hanging from its parachute and the shots pass under it: stand on level ground. On Conquest it took a bot sitting in a vehicle and
  said "moved" though nothing stood there (fixed the same day). A prompt or a use key tried in
  Conquest's first 40 s fails (the round is restarting).
- 2026-12-20: **a reload by hand checked end to end on a server** (the server's count too) needs the sim bench: the plain bench sends no pose, and the
  magazine counts ride the pose reply (posebridge's `GET /pose`, only with a pose under 500 ms old), so the server never hears the hand's magazine
  there. `heldtest N`'s scripted left hand needs the stand-in (`input::StandInLeftPose`), which steps in only while the controllers aren't tracked: on the
  sim bench `set 'standin 1' '<gun word> 1'`, `sim '0 left lost' '0 right lost'`, give the gun, `rcon bfvr.sync ammo <me> empty` for a dry one, then
  `heldtest 1`. `install -Sim` writes a fresh `weapon.txt`: set its lines again after each. The sim trigger doesn't fire the M60E4 or the F2000 (the count
  stays): empty a gun with `ammo <me> empty`. With `ammo off` a VR soldier's `out` is ignored (`tap (off on this server)`).
- 2026-12-20: one client crash, C0000005 reading 0 at `vu.exe+D8C3E2` (stack `vu.exe+D978DC`, `+C69399`, `+CC96C4`), a moment after the F2000 was given
  with both sim controllers lost and the stand-in on ("Launcher: the game's arms at rest on it: kept"). The same steps after a restart didn't crash.
  Not looked into; if it comes again, note what was given and held.
- 2026-12-20 (#33): to play the Russian side on the bench, `admin.movePlayer <me> 2 0 true` answers OK but fun-bots' squad setting (`BotTeam 2`) moves the
  human straight back to US. Set `funbots.config.BotTeam 1` first, move, `deploy -Sim`; put `BotTeam 2` back and move to 1 after.
- 2026-12-21: `bench-scenario.ps1` splatted a lone quoted word of a `bench` line letter by letter (`bench set "lyinghost 0"` wrote weapon.txt one letter a line);
  fixed. A scenario's checks count from its last `bench`, `rcon` or `sim` line, and `bench deploy` returns only once the life has begun: check what happens at a
  spawn right after the deploy, with no `mark` or `sim` line between (`tools/scenarios/kitsweep.txt`).
- 2026-12-22 (#76): on the sim bench `together-bench.ps1 set|sim|key` need `-Sim` too: without it `set` wrote the plain install's `weapon.txt` and the sim
  client ran on with an empty one. A gun's own reload is recorded on the plain bench (on the sim bench R and B are the server's refill: no animation).
- 2026-12-21 (#110): `tools\make.bat <test>` leaves the old exe in `build\` when the compile fails, so a broken test (a merge's missing `}`) ran as
  the old one and passed. Delete `build\<test>.exe` before building one alone; the gate builds fresh (`build-gate\`) and caught it.
- 2026-12-24 (#138): the client crashed twice in VU's own Lua engine, C0000005 reading 0 at `veniceext.dll+C0CF34`, 3.5 and 5.8 minutes after its start, on the sim bench. A
  VU method was called with something that isn't its object first; which script did it isn't known. The crash log now has a line `CRASH? VU's Lua: <file>:<line> ...`: read it.
- 2026-12-24 (#9): `bfvr.sync ammo <player> fill` without a number loads one round. With a single bot on the server the game starts no life. A mod reload switches
  the stand-in and its mirror off, and fun-bots' RCON settings back. With `zoom 1` the sim's aim follows the head, not the hand.
- 2026-12-24 (#137): a crash whose bad pointer is a round number read as a float (`BCF5C28F` = -0.03, `3CF5C28F` = +0.03) is a number the mod wrote: look for that number
  in `src/` and for the address in `bf3vr.log`. And don't edit `src/` while the gate runs: many tests read the sources as they are at that moment.
- 2026-12-25 (#24): our server crashed three times that evening (`c00001a5` in `vu.exe`) as a Caspian Border round that someone had joined ended or restarted; the client once at the
  same moment. A script reload isn't the cause (the third had none), and the same changes with nobody joined went fine. Cause not known (#139). It leaves a "VU Error" window (a second
  `vu.exe`), and the next start hangs at 0 s of processor time till that one is closed. After a session on a vehicle map, restart the server rather than change its map.
- 2026-12-25 (#24): after `mapList.runNextRound` the server answers from the old level for some seconds: stop the client first, wait till `serverInfo` names the new map,
  then start it. Windows' `LiveKernelEvent 141` lines beside a crash are old reports sent again every few hours, not the graphics card. A seated soldier has a skeleton
  only in an open vehicle and is animated only while in view. `fake <pose>` shows on VR_Stand only with `mirror <me>` on: read the report's `shown=` before believing a zero.
