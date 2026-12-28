# BF3 VR together: the full guide

Several VR players on one **private** Venice Unleashed (VU) server, each seeing the others' head, hands and gun. The short
version is in the [README](../README.md#play-together-multiplayer); this page has every step, how it works, the test bench and
what is still open.

> [!IMPORTANT]
> Only on a server **you host yourself**: started unlisted, with a password, for players who know about the mod. Never on
> public VU servers, never in the retail game's multiplayer. VU's developers are fine with a client mod on such a private
> server (asked 2026-12-01); a mod with engine hooks on anyone else's server is a cheat to everyone else.

## How it works

```
VR player's PC                                   your VU server                        every other player's PC
 bf3vr.dll (together mode)                        bfvr-sync (server Lua)                bfvr-sync (client Lua, sent by VU)
  head, grips and aim from OpenXR                  checks each pose: numbers only,       newest pose per player, smoothed
  -> one line on 127.0.0.1:47290/pose               head within 0.6 m, hands 1.1 m,       -> that player's soldier, every frame:
 bfvr-sync (client Lua) reads it  -----30/s----->   neck angles; hands it on  -------->     head turned, lean, both arms bent
 and sends it to the server                                                                 to the hands, the gun in the right
```

- **The VR mod in together mode.** `injector.exe --together` loads it only into a VU client whose `vu://join` link names a
  server listed in `bf3vr.ini` `[together] servers`. Everything that would change the game for everyone, or that needs the
  campaign's own server, is off there whatever `bf3vr.ini` says: god mode, faster bullets, the recoil-data changes, round
  counts written by hand, pickups by hand, quick-time events (`src/togetherpolicy.h`). The view (two eyes), head movement,
  hands, gun on the controller, scopes and effects work as in the campaign.
- **The pose.** Body frame along the gun's flat aim (the game's aim follows the gun and the game syncs it for every soldier),
  hands measured from the eyes, the head's turn relative to the aim, the lean (`src/posewire.h`, `tools/posewiretest.cpp`).
- **On everyone's screen.** Only `SetLocalTransform` shows on a soldier being drawn. The skeleton's root carries the world
  transform, so the chain of local transforms gives world positions; the arms are bent by two-bone IK through their roll
  bones, the gun bone (`Wep_Root`, under `Spine2`) moves with the right hand, and the hands keep their animated turn so the
  gun points where the game aims (the VR gun's direction). A lean turns the lower spine first.
- **Cost.** About 0.32 ms of Lua a frame for each VR player within 30 m (full detail; was 0.83 before the in-place maths,
  issue #5); beyond 30 m only the head turns (~0.05 ms); beyond 80 m, dead or in a vehicle: the game's own pose.
  In a seat the client tries the head alone (clamped to yaw 1.2, pitch 0.8, roll 0.4 rad; `set seats off` skips it), but a seated
  soldier's skeleton can't be reached: on the bench (2026-12-14, Seine Crossing, VR_Stand in a jeep's driver seat by `stand seat 0`)
  every read of its ragdoll (`GetLocalTransform`, `GetInterpolatedWorldTransform`, `GetActiveWorldTransform`) gave nil, so the report
  says `seat:no pose` and nothing is written. The seated body is animated elsewhere (#24: where).
- Players without the VR mod see the VR players too (VU sends them the client script).

## Host your own server

Everything runs from `server\` in this repository, in PowerShell.

1. **Venice Unleashed** installed (veniceunleashed.net), signed in once. **Activate BF3 for VU** once: EA app running and
   signed in, then the Start menu's *Activate BF3*.
2. **A server key**: log in on https://veniceunleashed.net/keys and create one; it downloads as `server.key`. Its ID is the
   server's GUID.
3. **Set up the server folder** (default `Documents\Battlefield 3\Server`):
   ```powershell
   server\vu-server.ps1 setup -KeyPath $env:USERPROFILE\Downloads\server.key
   ```
   It copies `server\instance-template`, writes a random game password and RCON password into `Admin\Startup.txt` and copies
   the key. The key and the passwords never go into the repository or a log.
4. **The sync mod**:
   ```powershell
   server\vu-server.ps1 mod bfvr-sync
   ```
5. **Start** (Windows asks about the firewall the first time: allow *Private* networks only):
   ```powershell
   server\vu-server.ps1 start
   server\vu-server.ps1 status
   ```
   `status` checks the running server's password against `Startup.txt` (never printed). The first start prints
   `Server GUID: <32 hex digits>` in the server window: save those digits as `server-guid.txt` in the server folder.
6. **Invite**: `server\vu-server.ps1 invite` writes the join link (`vu://join/<guid>/<password>`) to `invite.txt` in the server
   folder. It holds the password: send it privately, never post it.
7. **Friends outside your network**: forward UDP 7948 and 25200 on your router to the server PC.
8. **Stop**: `server\vu-server.ps1 stop` (close the clients first).

To play in VR on the server PC as well: build or unzip the together package (below) and run its `Join BF3 VR.bat` with your
own invite link, or `server\vu-server.ps1 join -Mod <the package folder>`.

### Bots

[fun-bots](https://github.com/Joe91/fun-bots) fills the server with bots that also see the VR players' poses.

1. Download its release source zip (3.6.0:
   https://github.com/Joe91/fun-bots/archive/refs/tags/V3.6.0-release.zip) and unpack it into `<server folder>\Admin\Mods\`,
   renamed to `fun-bots` (so `Admin\Mods\fun-bots\mod.json` exists). Its `fun-bots-helper` folder isn't needed.
2. `server\vu-server.ps1 bots`, then restart the server.

Bots spawn once a player has joined; don't spawn them by hand on an empty server (that crashed it here). Settings go through
RCON, for example `server\vu-server.ps1 rcon funbots.config.BotsAttackPlayers false`. `funbots.config.UseVehicles false` keeps the bots out of the vehicles, so the bench can sit in them (then a fresh round). They last until the server stops (fun-bots
saves none set over RCON). **All players on one team against bots:** `server\vu-server.ps1 squad [<bots, 8>]` after each start
(`off` for fun-bots' defaults), or `server\host.ps1`, which does it (docs/MULTIPLAYER.md "A dedicated server machine").
**The bots' difficulty** (#113): `server\vu-server.ps1 difficulty peaceful|easy|medium|hard|extreme` sets all 17 fun-bots settings of
`server\bot-difficulty.txt` (peaceful: they never attack the player; easy: the owner's nerf; medium: fun-bots' own), remembers the level in
`<instance>\Admin\bfvr-bot-difficulty.txt` and sets it again after `rcon modList.ReloadExtensions` and at each `host.ps1` start.

**A full server** (the owner's headset session, 2026-12-14, Damavand Peak Rush): `rcon vars.maxPlayers 32`, then
`funbots.config.BotTeam 0`, `SpawnInBothTeams true`, `SpawnMode keep_playercount`, `InitNumberOfBots 30` (and
`BotsAttackPlayers false`, `ShootBackIfHit false` to test in peace), then `rcon mapList.runNextRound`: fun-bots reads the player
limit only when a level loads, so before the restart it kept to the old 12. Bots on both teams, 30 of them, the VR player and
VR_Stand in the two slots left. The VU client started by `vu-server.ps1 join` quit once right away (no log, the mod never
loaded); the same command again worked.

## Each VR player

1. Battlefield 3 (EA app or Steam), VU installed and signed in once, SteamVR with the headset.
2. The together package: `build\bf3vr-together.zip`, made by `tools\package-together.ps1` after `build.bat`. Unzip it
   anywhere (not into the game's folder).
3. Double-click **`Join BF3 VR.bat`** and paste the host's link. It adds the server to `bf3vr.ini` `[together] servers`
   (never the password), starts SteamVR, the injector in together mode and VU with the link. Close VU first if it's open: a
   link handed to a running client loses its password.
4. Pick your soldier, deploy. Logs for a report: `injector-together.log` and `bf3vr.log` beside the bat.

**Reloading** is done by your hands and set by the server (issue #10). The mod writes no round counts on a server; it tells the
server mod, which sets them on your soldier:

- **Magazine out** (X tapped, pulled, or knocked out by a fresh one): its rounds go back to your pouch, the chambered one stays.
- **Magazine in** (pushed home): the gun fills at once, as full as the game's own reload fills it (31 with a round chambered on
  the M16A4, 30 from empty), never more. An "in" sooner than 0.8 s after the "out" waits till then.
- **The pouch:** while you play in VR the server keeps your spare rounds (the game's count shows 0 spare). With none in the gun,
  the game never reloads by itself when the magazine runs dry: an empty gun stays empty until your hand reloads it. Ammo boxes
  and kits fill the pouch, up to what the gun came with. Take the headset off (no poses for 5 s) and the rounds go back into
  the gun's own count.
- **X held** reloads from the pouch after the gun's own reload time (read from its data: 1.8 s with rounds left, 2.4 s from
  empty on the M16A4). At a dropped kit or gun it is the game's own pickup (HOLD [R]).
- Without the server mod, or with `ammo off` on the server, a magazine pushed home taps the game's own reload (R) instead.
- The server tells your VR mod your gun's spare rounds and magazine size, the client Lua its loaded count: the belly gives a
  magazine only while there are rounds for one, and an emptied gun's bolt stays back.

**Feeling it** (issue #17): a hit taken buzzes both hands, harder for more damage (the client Lua watches your soldier's health);
the game's own rumble (explosions near) goes to the controllers, its heavy motor in the left hand, its light one in the right.
`weapon.txt` `hitpulse 0` and `gamerumble 0` turn them off.

**After a death** the headset shows the flat screen (the death camera, then the deploy screen) and goes back to the VR view
as you spawn. On the flat screen the **right controller points the game's cursor** and its **trigger clicks**: spawn point,
kit, weapons, DEPLOY. The pointer moves the cursor only while the game's window is in front and the controller moves. **The
right B held 0.7 s** switches the flat screen and the VR view by hand (as F8 does), for any menu the death switch doesn't catch:
the scoreboard, the round's end, VU's own screens. (Issue #1; the switch is checked on the monitor, the pointer is waiting for a headset check.)
**The right B tapped** with no gun in a hand does nothing (the game's quick throw till 2026-12-28). A grenade is always thrown by hand, as in BF4-VR:
taken at the right chest, its pin pulled (by the other hand, the teeth, or hooked on the hand on the gun), let go in the throw (`grenadehands.h`). On a
server the mod never presses the game's grenade key, and the trigger never throws the game's own grenade (`inputrulestest` 22b).

**Multiplayer's own actions** (issue #41, `src/mpactions.h`, `mpactionstest`): the pick input (Touch's left menu button, Index's
left trackpad press) held is **the scoreboard** (Tab; on a server its key 4 was the second gadget, not the campaign's launcher). **No button
switches weapons** with `[together] holsters=1` (#95, the owner's rule of 2026-12-14; `mpactions::PickByButton`): the rifle's pick and Y held pick
nothing, and the log says to reach for the item at its place on the body; with the holsters off they pick as in the campaign. The
**free left hand held out ahead and its trigger pulled** taps Q: **spot**. A **fast jab of the gun hand forward** taps F: **the quick
knife** (BF4-VR's `melee_gesture`, ported). Their keys follow the player's own bindings (`keybind.h`: ConceptScoreboard,
ConceptCommMenu1, ConceptMeleeAttack, BF3's names from `re/dumps/typeinfo-511c9356.json`). Multiplayer's number keys, read back on the
server (2026-12-03, US Support): 1 the primary, 2 the sidearm, 3 gadget 1, 4 gadget 2, **5 the M67 held**, **6 the knife**, 7 and 8
nothing; the left chest's draw presses 6 (`drawrules.h`). On the bench `weapon.txt` `mpkeys N` sends each as the controllers would
(1 the scoreboard 3 s, 2 spot, 3 the quick knife, 6 the knife). Seen there: the scoreboard is one wide picture cut between the eyes;
the knife swings within 1.5 s.

**Guns the mod has never seen** (issue #36): `weapon.txt` `learnguns 1` hands the learner (`src/gunlearn.cpp`, built into the
DLL now, off without the line) each first-person draw with the player's own palette while no gun the mod knows is drawn: it
finds the gun's body, reads its mesh back once and learns its frame bone and body ("Held gun: draw N from S's mesh read: frame
bone ..., its body ... m long"), then its depth pass ("... depth pass found"); refused meshes go into `heldguns.txt` beside the
DLL. On the bench (2026-12-02) the G36C's body was read: frame bone 0, 0.74 m long; its EoTech (9384/0, a held sight: left out of the feed since) and a 2178-index part refused as no gun. A colour draw
is one with render targets, a pixel shader and a colour write mask: multiplayer's depth pass has the first two bound (it was taken
for a body till the mask was asked). Its depth pass is still not found in multiplayer ("21105's depth pass isn't found yet": the
hunt looks for a depth draw whose palette holds the body's frame matrix; #51). A gun is "learned" (the line "a new gun
learned ... the hands hold it now", saved) only once the game's palms on it are known too, and those come from the hands' own
rig: with nobody in the headset that line never comes (#51). `learnguns test <count>` (a known gun, its colour draw's index
count, the M16A4's 17013) runs the same steps on a known gun and checks the result against its row once it's learned, which
likewise needs the hands. **Passes on the plain bench (2026-12-20)** with `standin 1` + `benchhands 1` and a bare M16A4 (`rcon bfvr.sync give <me>
Weapons/M16A4/U_M16A4 0`): frame, depth, palms 0 and 1 mm, body, in three runs out of three. The kit's M16A4 carries a foregrip, and the game's left hand
then sits 40 mm from the table's row (every run): give the bare gun before checking against a row. On the sim bench the palms never come (no game hands
read). The palms reach the learner whenever the rest is known and the hands are at it now (skin.cpp's NoteHeldPalms), not only at the moment it's taken:
before, a gun learned after its rest was taken waited for the hands to leave it and come back. The body's hull points are compared within the fit's own
merge (15 mm, `gunlearn::SameBody`): the learned M16A4's are 11.7 mm from its table's in every run, the same hull picked a little differently.

**The customize screen's soldier mirrors you** (issue #2): on the deploy screen's CUSTOMIZE tab the soldier on the right turns
its head, leans and moves its hands and rifle as your mirror image (your right hand is its left). It is a soldier entity no
player owns, staged below the level; the client poses it with your own pose while you have no soldier. `set preview off`
switches it off. Checked on the monitor with the test poses; in the headset the pose also goes out on the flat screen.

**Settings for a server** (`bf3vr.ini` `[together]`; the package's needs none changed):

| Key | Default | What |
| --- | --- | --- |
| `servers` | (the join script adds yours) | the servers the mod goes into a VU client for; any other, it stays out |
| `pose_port` | 47290 | the port on 127.0.0.1 the pose, the counts and the hits go over between the mod and the client Lua |
| `first_person_fov` | 55 | the FOV multiplayer draws your arms and gun at (the world's is 48.5): the mod finds them by it (issue #11) |
| `wrist_panels` | 1 | the HUD by gesture: the wrist map, the ammo in a magazine you hold, the objectives at the brow; 0 the game's own HUD |
| `holsters` | 1 | 1: a grip pressed at the sling, the right hip, the left chest or a shoulder draws what the kit carries there by its key 1-4 (issue #57; the knife's key isn't known yet, the rifle doesn't hang on the sling yet) |
| `height` | 0 | your height in metres: the body's places and their reach fitted to it; 0 a 1.78 m body |
| `camera_base`, `camera_offsets` | `1F84D78`, `50` | the render camera, the engine's own view block; `[camera]` is the campaign's and isn't used on a server |

Live (`weapon.txt` beside the DLL): `menuwide 0` leaves the flat screen square, `hitpulse 0` and `gamerumble 0` take the hit pulse
and the game's rumble out.

## The simulated headset (no headset needed, #25)

`tools/simxr` is an OpenXR runtime of our own: a headset and two Touch controllers moved by a script. The client started on it has a real VR session, so
the hands follow the controllers, squeezes, holsters and buzzes work, and both eyes' pictures can be saved as they are handed to the headset. It is for
the bench only and is in no package. What it can't tell: comfort, scale, how anything feels.

```powershell
tools\together-bench.ps1 install -Sim           # this build into build\simbench (its own install, the settings copied from the together one)
tools\together-bench.ps1 start -Sim             # the server, the client on the simulated headset, deployed
tools\together-bench.ps1 sim '0 right 0.2 -0.2 -0.4 0 0 0 over 0.5' '+0.6 right squeeze 1' '+0.5 save held'
tools\together-bench.ps1 delay 100 -Sim         # every packet of the client's waits 100 ms on its way out: a server far away (0: none)
tools\bench-scenario.ps1 all                    # every check in tools\scenarios, pass or fail (list: their titles)
```

`-Sim` goes with every other action too (`key 4 -Sim`, `log -Sim`). The script's format is at the top of `tools/simxr/simtrack.h`; `build\simbench\simxr.log`
has what was played, each buzz and a line a second on the frames, and says REFUSED for an OpenXR call the mod makes wrongly.

**Recording a real session:** `weapon.txt` `inputrec 1` in the headset writes the head, hands and buttons into `inputrec.txt` beside the DLL, in the same
format; `inputrec 0` ends it. `tools\together-bench.ps1 sim <that file>` does it all again on the bench. The world isn't recorded: start from the same
place with the same kit. (`poses save` is another thing: the pose the other players get, not the controllers.)

## Test bench (no headset needed)

`tools\together-bench.ps1` (issue #16) runs the VR mod in a VU client on our server from the monitor, as BF4-VR's pipe does:

```powershell
tools\together-bench.ps1 install                 # this build into the test install (%LOCALAPPDATA%\bf3vr-together)
tools\together-bench.ps1 start                   # server, client with the mod, soldier, deploy
tools\together-bench.ps1 click 0.30 0.51         # a click at fractions of the client window (menus; several pairs: one after another)
tools\together-bench.ps1 wheel 0.30 0.51 -3      # the mouse wheel there: a menu's list scrolled 3 notches down
tools\together-bench.ps1 key 2 4 1               # the game's keys in the client window: the sidearm, gadget 2, the rifle again (#44)
tools\together-bench.ps1 set 'streamview 0'      # the game window shows both eyes side by side
tools\together-bench.ps1 stand                   # VR_Stand ahead, mirroring you (a made-up pose with nobody in the headset)
tools\together-bench.ps1 shot <file.png>         # the window as it is: both eyes, for a left/right and frame-to-frame look
tools\together-bench.ps1 log 'FOV|Hands' 20      # the mod's log without the per-second timing lines
tools\together-bench.ps1 status                  # client, player, gun and pouch, stand-in, the camera and hands lines
```

`set` writes a line into the mod's live `weapon.txt` (its 180-odd test commands are listed in `src/skin.cpp` near "standin 1");
`depth` does the same for `depth3d.txt`. `burst` saves frames in a row, but only from the headset's frame loop: it needs SteamVR
with the headset connected (lying idle is enough). The bench clicks and takes the focus whenever it's run (no owner guard since 2026-12-06: the owner stops it if it's in the way).

The menus' buttons as fractions of the 16:9 window (CUSTOMIZE, each kit's LOADOUT and ACCESSORIES, every list's arrows, the kit
icons) are in `docs/research/mp-loadouts.md`. `rcon admin.killPlayer <me>` brings the deploy screen back for the next kit. On
TDM the bots end the round in about 20 min: the level reloads (a black window for ~40 s) and a `deploy` meanwhile fails with
"Not deployed after 4 clicks"; wait for the deploy screen and deploy again (2026-12-02).

### A bot that copies you

To see on your own how the others see you: on our server (bfvr-sync 0.2.45 or newer), deployed, in the headset or on the bench.

**In the headset:** open the menu (left Y), VR SETTINGS at the top right, the page TEST. "Copy of you" goes OFF, FACING, BESIDE with each click and shows what the
server answered ("WHEN YOU SPAWN" on the deploy screen, "IN USE" when another player has it, "NO ANSWER" without bfvr-sync 0.2.45); below it, how many metres
away and whether it shoots too. It is never on by itself in the next game. `rcon bfvr.sync mirror button off` takes the button from everyone on the server.

**From the desktop:**

```powershell
tools\mirror-bot.ps1                  # the copy 4 m in front, face to face; run again: gone
tools\mirror-bot.ps1 beside           # ahead and to your left, facing and walking your way: your own back, side and gun
tools\mirror-bot.ps1 facing 40        # as somebody 40 m away sees you, your pose sent as seldom as to them
tools\mirror-bot.ps1 status           # how far off your path it is, and which of your buttons the server sees
```

Your pose goes from your headset to the server and back by the same relay another player gets it by, thinned by distance like theirs. The copy's
walk is made on the server from where your soldier went, so its legs follow a moment later than a real player's would.

| Copied | How |
| --- | --- |
| Head, lean, both hands, fingers, the gun's aim and roll, the magazine in the hand | your real pose, through the relay |
| Weapon in hand and attachments | `mirror kit`, five times a second |
| Walking, its direction and speed, turning | the copy walks your path (`ext/Server/mirrorbody.lua`, `mirrorbodytest`) |
| Crouch and prone | the game's own pose (a real crouch of yours shows only as the game's, `docs/research/others-view.md`) |
| Jump, sprint, fire, aim | your buttons, as the server sees them: `mirror body` counts each. It shoots only while you are the one human on the server |

Bench, 2026-12-27 (sim headset, MP_Subway, `tools/scenarios/mirrorbot.txt`, 11 of 11): it stayed within 0.16 m of the player's path with its legs stepping,
turned with them, shot (200 to 196 rounds), jumped and crouched. Not tried there: sprinting, aiming through the sight, "WHEN YOU SPAWN", and any of it in a real headset
(`docs/HEADSET-CHECKS.md`, row 230).

**The stand-in's body.** The engine doesn't step a player without a connection: its `EntryInput` does nothing until the server mod calls
`soldier:SingleStepEntry(player.controlledEntryId)` every tick (`UpdatePass_PostFrame`), as fun-bots does for its bots. Without it no walk, turn, jump or shot,
however the player or the soldier is made (some 15 ways tried); `stand move` never moved it before 0.2.45 for that reason. `stand drive` in a vehicle
hasn't been tried again since.

Behind a wall for a second it gives up and goes on from where it stands. In a vehicle it waits. After your next spawn it stands in front of you
again. What it can't show: a real internet connection (`together-bench.ps1 delay` holds the bench's own packets back).

RCON commands of the server mod (`server\vu-server.ps1 rcon bfvr.sync ...`):

| Command | What it does |
| --- | --- |
| `stand on 2.5 0.7 [turn]` / `stand off` | VR_Stand: a still soldier made by the server, 2.5 m in front of the first player and 0.7 m to their left; `turn` (0.2.18, degrees) spawns it turned from facing them: `stand on 1.3 0 90` stands it side on, to judge what it holds by its pitch (a thing pointed at the camera foreshortens to a vertical line) |
| `points on\|off` (default on) | the game's points and kill messages in the VR players' eyes: off, every VR client leaves the middle below the crosshair out of its HUD (#68; that rectangle not measured yet, `src/hudsafe.h` kPoints). No word: what it is; with no word it also says the last six scores, each with its reason (`measuring=` the game's StatEvent, `sid=` its name: 0 a kill, 50 a headshot, 57 a spot; #104) |
| `kits` | (0.2.47) the dropped kits lying now, each with its distance from the first human, its age and its place, and the last players the game says took one. To try a pickup: `bfvr.grenade put <me> <x> <y> <z>` onto a fresh one, then hold. (`bring` and a kill leaves the kit metres off, out of reach.) |
| `bring [metres, 4]` / `kills` | bench aids for #68: the nearest living enemy moved in front of the first human and held there 6 s; the server's last six kills (killer, victim, weapon). A kill on the bench since 2026-12-16: `bring 4`, the gun 9 degrees down, 4 or 5 single shots (fun-bots cuts the M16 to 25 a hit); `tools/scenarios/worldmarks.txt` does it. Not our stand-in: it takes no damage |
| `mirror <player name>` / `mirror off` / `mirror kit` | that player's poses also shown on VR_Stand: check your own head, hands and gun in the headset. Since 0.2.15 VR_Stand also carries that player's weapons (from their loadout) and holds the one in their hands, so the others' view of the pistol, knife, grenade and gadgets can be checked too; since 0.2.16 with each gun's attachments from that player's loadout (`player.weaponUnlocks`; a gun given by RCON isn't in it), kept through every switch; `mirror kit` says what the copy last did, `mirror probe <player>` what VU shows of a player's unlocks |
| `mirror me [facing\|beside] [metres]` / `mirror body` / `mirror fire on\|off` / `mirror button on\|off` | (0.2.45) the first human copied whole, VR_Stand's body too (above, "A bot that copies you"); how that goes; whether it shoots when you do (default on). `mirror off` then removes the stand-in. A plain `mirror <player name>` leaves its body still, as before |
| `fake sweep\|reach\|up\|side\|look\|down\|leanleft\|leanright\|twist\|cant\|leftitem\|knifeup\|knifeside\|grenade\|leftgrenade\|off` (`leftitem`: the weapon in hand carried in the left hand, flag 128; 0.2.18 with the stand-in holding that item: `knifeup` the knife at the controller, flag 256, blade 45 degrees up, `knifeside` level with the wrist rolled 90, `grenade` the M67 in the right, flag 512, `leftgrenade` in the left with its controller tipped forward) | every client makes up its own pose instead of the VR mod's (`twist`: the left hand turned 90 degrees, `cant`: the gun 30, issue #18; the fingers, issue #21: `fist` and `open` the free left hand, `ready` and `trigger` the gun held with the finger off or pulled, `flex` opening and closing) |
| `set wrists on\|off` | the wrists' turns sent to the others (default on) |
| `set held on\|off` | (0.2.18, default on) what a VR player holds turned as their controller is: the gun along the ray with the wrist's roll (not the animation's roll kept), the knife (flag 256) as the game's hand holds it, the blade out past the little finger (along the ray before 0.2.21, #119) and the M67 (flag 512) upright in the hand, both at the hand's palm, as the player's own view draws them (`itemrows.h`); an M67 in the left by the left controller's own aim. The report's `held:` line: the drawn weapon bone against the frame written, and where it points. Off: the gun's forward turned to the aim alone, the items where the animation holds them |
| `set gunseat on\|off` | (0.2.17, default on) a VR player's left hand on the gun (flag 16) drawn where the game's own animation grips that gun (its handguard, or the foregrip when fitted), carried with the gun, instead of at the controller's place; only when that seat is within 35 cm of it (not during the animation's reload). The report's pose shows `+seat<N>cm` (how far the controller's place was) or `+free<N>cm`. Bench 2026-12-16, `fake ready`: the M16A4 with a foregrip 7-8 cm, the M1911 14 cm |
| `stand seat [n] [near\|me\|-] [kind]` / `stand unseat [me]` / `stand beside me [kind]` / `stand drive <throttle> <steer> [s]` | VR_Stand (`me`: the human) into seat n (0 the driver) of the nearest vehicle, or the nearest whose kind has that word (`growler`, `vdv`; a word nothing matches lists the level's vehicles). `near` moves the human 4 m beside it. Use an open vehicle: a tank's crew is never drawn and has no skeleton. Conquest maps: `mapList.add MP_007 ConquestSmall0 1`, `runNextRound`; `beside`: the human put 4 m beside it first, from far off the client often misses the seat; `drive`: VR_Stand at a wheel drives |
| `set seats on\|off` | a seated VR player's head posed (default on; nothing shows yet, #24) |
| `set fingers on\|off` | the fingers (grip and trigger) sent and shown (default on, #21) |
| `set bones on` | the report lists the finger bones under each hand, VR_Stand's finger axes measured and the bends it holds now (#21) |
| `set aim on` (default) / `off` | the drawn gun turned to point exactly where the VR player's right controller points (the pose line's flag 32), the right hand and a left hand on the gun with it; `off`: the animation's aim, as before 0.2.8. Fakes `point` / `pointdown` hold the gun 30 degrees up / down, `sweep` nods it 20; judge it side on (a gun pointed at the camera foreshortens to a vertical line) |
| `set elbows on` (default) / `off` | (0.2.46) a VR player's elbows hang down and a little out, as arms do, the shoulders turn at most 15 degrees off square, and the torso and shoulders follow the soldier's own animation through the calm's lag. `off`: as the animation has them, the rifle hold's raised elbows and all. `set motion on` adds an `arms` part to the report: how far out each elbow is (0 straight down), its shake in mm a frame, how far the shoulders are off square |
| `set calm <0..1>` (default 0.6), `set calm 0` | how much of another soldier's own animation (breathing, idle sway, the walk's bob) reaches the VR pose: the eye the hands are placed from and the head's animated turn follow it through a lag of calm x 0.25 s. On the bench the shake was already ~0.2 mm with the stand-in still or walking, so its effect waits for the headset (row 60) |
| `rcon bfvr.sync stand move still\|sway\|crouch\|walk [aim degrees]` | (really moves it since 0.2.45) the stand-in's own animation made busy: steps left and right every 1.5 s, crouches every 2 s, or both; its game aim's pitch |
| `rcon bfvr.sync shots on`, fire, `rcon bfvr.sync shots` | the human's last 12 hits: which way each round flew and where its hole is, in degrees right and up of the vehicle they sit in (of the world on foot). Rounds into the sky leave none, far hits come in late. `shots off` stops it |
| `rcon bfvr.sync recoil <0..3>`, `rcon bfvr.sync recoilaim <0..1>` | the kick VR players see on their guns (1 the mod's own), and how much of it moves their shots (1, the default: they go where the kicked barrel points; 0: where the hands hold the gun) |
| `rcon bfvr.sync suppression <0..1>`, `rcon bfvr.sync suppressblur <0..1>` | what being shot at does to a VR player: the scatter on their shots, the same for every gun (1 a degree on top of the gun's own, fully suppressed; 0.2 the default), and how much of the game's blur is drawn (0, the default, none) |
| `rcon bfvr.sync gamekick <0..1>`, `rcon bfvr.sync spread <0..1>` | what is left of the game's own recoil and of its hip spread on a VR player's gun (#167; 0 none, the default; 1 the game's). Without a number: what they are, and what each VR player's client wrote |
| `set interp auto` (default), `set interp <ms>`, `set interp off` | how others' poses are shown: `auto` plays them back about 90 ms late, moving straight between the two received poses about that time (snapshot interpolation; the delay follows the arrivals' spacing plus three times their jitter, drifting at most 2% of a frame); a number fixes the delay; `off` eases toward the newest pose as before 0.2.7 |
| `set motion on` | the report's `motion:` line per posed player: the shown right hand's speed, how much it changes frame to frame (bench 2026-12-14, `fake sweep` on the mirrored VR_Stand: easing 33-40%, `auto` 3-4%, a fixed 100 ms 3%), how late it is shown and how often no next pose had come |
| `set check on` | the clients report how far the hands ended from their targets (median and 90th percentile over every frame), the frame order (`frame order`: update passes, `o`/`x` whether VR_Stand's hand is ours or the animation's, `W` our write, `E`/`F` the frame's start and end), and `getters`: per pose store of the ragdoll, how often VR_Stand's right hand popped (away one frame and back) / moved / frames, read at the frame's end |
| `set passes 5` (default), `set passes 2+5`, `set passes sim`, `... +9` | the update passes the poses are written in (any separator; a later pass in the same frame writes the same pose again); `sim` only in pass 2 of a simulation frame; `9` is `Client:PostFrameUpdate`. None of them stopped the arms' phasing (2026-12-14): the VR mod does that now, see the note below the table |
| `set tag 1.0001` (default), `set tag 1` | the scale the poses are written with: 1.0001 tags them for the VR mod to keep through the game's animation (`remotepose.cpp`); 1 leaves simulation frames to the animation (the A/B for the bench) |
| `set mark <bone>`, `set mark off` | research: a marker translation (12.3456 -7.6543 3.1416) written into that bone of VR_Stand in every pass, for the VR mod's `posescan` |
| `set mags on\|off` | (0.2.44, default on) the drawn gun's magazine carried in the VR player's hand while they reload, gone while it's out and in neither hand. Fakes: `mag`, `magout`; `rightfist`, `rightopen` the free right hand with the gun on the sling. `set bones on` lists the bones under the gun too |
| `set settle on\|off` | (0.2.44, default on) after a spawn or a change of gun a VR player's arms wait for the gun to sit still in the hand before they're posed; the report says `hands wait` |
| `set closeRate <n>` (default 60) | poses a second, at most, with another VR player within 12 m; never more than the server steps, so 30 unless it runs with `vu-server.ps1 -Hz 60` |
| `set stress on` | each client puts its own pose on every soldier in range (the cost of many VR players) |
| `set fast on\|off`, `set full <m>` | the optimised posing (default on); full detail within that many metres (default 30) |
| `report`, `stats` | each client's bridge, sends, receives, what it shows and its cost; the server's counts |
| `set scan on` | the report lists every soldier entity the client has and whose it is (how the customize screen's soldier was found) |
| `set preview on\|off` | the customize screen's soldier mirroring this player (default on) |
| `ammo` | the reload by hand: on or off, the pouch on or off, counts and the last thing it did |
| `ammo <player>` | that player's gun as the server has it: loaded/spare, magazine size, pouch, VR or not, the reload times |
| `ammo <player> out\|in\|reload` | a magazine out or in, or X held, for that player, as their VR mod would send it |
| `ammo <player> fill [N]` | N rounds (1) into what that player holds: a placed gadget isn't refilled by a new give (a bench command) |
| `ammo <player> shell` | one shell into a tube shotgun (870 MCS, M1014, DAO-12; the SPAS-12's name a guess): one more loaded, one less spare, never past the tube; anything else refused with a word (#38) |
| `ammo <player> glin\|glout` | a round into or out of the grenade launcher under the rifle (M320, GP-30), found among the soldier's weapons whatever is in the hands (#39); a launcher's or the M320's own `out`/`in` takes and loads its one round |
| `give <player> <unlock path> [slot]` | that gun into the slot and in the hands (`Weapons/Remington870/U_870`, `Weapons/M1014/U_M1014`, `Weapons/M16A4/U_M16A4`, `Weapons/SMAW/U_SMAW`, `Weapons/RPG7/U_RPG7`, `Weapons/Gadgets/M320/U_M320_HE`), a bench test |
| `kit <player> <slot>=<unlock path>[+<part>...] ...` | those weapons and no others, the first in the hands. `give` leaves the rest: with the medic's bag still in slot 4, a launcher under a rifle can't be put in the hands (they share key 3), a bench test (#78) |
| `ammo on\|off`, `ammo pouch on\|off` | the server's reload by hand (off: the game's own reload), the VR players' pouch (off: the game reloads an empty gun by itself) |
| `hurt <player> [points]` | that player's soldier loses that much health (never below 1): the hit pulse's test |
| `set magazine out\|in\|reload\|shell\|glin\|glout` | every client sends a magazine out or in (X held), or a shell, as its VR mod would (the client Lua's path) |

**Why others' arms and gun phase in and out (#66, bench of 2026-12-14).** A VR player's arms are written into the soldier's
local pose (`SetLocalTransform`) every frame. On one frame in four (the simulation frames, ~30 Hz at 118 fps) the animation puts
its own arms back between update passes 1 and 2. On those frames the drawn pose is built from the animation's arms before any
Lua hook runs again: posing in pass 2, in every pass, or at `Client:PostFrameUpdate` kept the local pose ours at the frame's end,
yet the active and interpolated world stores (`getters` under `set check on`) still popped on those frames, 50-60 of 240, and
none with the posing off. The video agreed: still pose, the stand-in's figure popping 1.3-2.3% of its pixels a frame posed,
0.1-0.3% unposed, the pops on the arms and gun. Writing the world stores ourselves (parent world x local, which rebuilds the
engine's own to 0.5 cm unposed) cleared the store's pops but not the picture's. `GetRenderTransform` is no per-bone store: it
gives the same matrix (the soldier's) for every bone, and writing it per bone tore the mesh into spikes. The VU API has no hook
between the animation and the pose's build (its docs list no animation event or switch), so the fix is native.

**Fixed natively (VR mod `src/remotepose.cpp`, bfvr-sync 0.2.10).** The animation's last step for one character is `0x00520740`
(VU's `vu.exe` is BF3's image at 0x400000): it copies the blended animation into the character's local pose, `[pose object +
0xFC]`, one QuatTransform (translation + scale, rotation; 0x20 bytes) per bone, `byte [job + 0x24]` bones (213 for a soldier).
Found with a marker Lua wrote into a bone (`set mark <bone>`, the VR mod's `posescan x y z`) and a write watch on it
(`posewatch <hex>`): its store at 0x005207CD was the game's only writer. bfvr-sync writes its bones with a scale of 1.0001 (`set
tag 1` turns it off); the hook remembers the tagged bones before the copy and puts back the ones the animation overwrote
(tagged 1.0002, so Lua reads them as its own and the hook never takes them for a fresh write; what isn't written again for 250 ms
goes back to the animation). Bench, still pose, 4 runs each: the figure's pops 0.57-0.90% of its pixels a frame untagged,
0.00-0.01% tagged (frames with a pop: 47-57 against 0), the same as an unposed stand-in; a sweeping pose 0.62-0.70% against
0.01-0.02%, moving smoothly. The world store's hand popped 3 frames of 139 (54 before). `remotepose 0` in `weapon.txt` turns it off.

**In a vehicle's seat (#24, bfvr-sync 0.2.39).** The head alone is posed; the hands stay the seat's (the wheel, the gun). Both ends work in the soldier's own
transform axes (`S.seatFrame`), which tilt with the vehicle and turn and rise with a gunner's gun. The sender's client asks for `/pose/seat` while it sits in one; the VR
mod answers with the look the picture shows in the game's world (flag 1024) and the Lua tells it in those axes (`Q.lookFromSeat`). The receiver puts the head along
them and turns it from there. Nothing else will do as the reference: the mod steers the game's camera after the head; the room's forward was 30 degrees off the driver's
seat; the animated head looks up with a gunner's gun, and a passenger's looks about by itself, 35 degrees aside. Measured on Caspian Border, 2026-12-25, driver, passenger
and gunner, the gun raised 44 degrees too: drawn from the body, within 0.4 degrees of the player's look; a 57.3 degree look drawn at 56.6-57.1. On the flat screen the
seat's own look is sent. Getting in or out, a soldier is left alone till the animation has replaced our bones (`S.headIsAnimated`).
The note of 2026-12-14 that a seated soldier's bones can't be read was true only of the tanks it was tried in: the game doesn't draw a closed vehicle's crew. Nor does it
animate a soldier out of view, so keep the seat in the picture when measuring.

The VR mod's pose endpoint answers `503` until a headset pose is there (`curl http://127.0.0.1:47290/pose`).

## Open

The checks that need the headset, in one list: [HEADSET-CHECKS.md](HEADSET-CHECKS.md).

- Tested on the monitor with the stand-in, made-up poses and the VR mod in a VU client (two eyes, the endpoint); the headset
  checks are still to come: the picture, controllers, your own pose mirrored onto VR_Stand, reloads with X.
- Two real VR players at once (VU runs one client per PC: a second PC or a friend).
- The lean is sent flat only (a real crouch presses the game's crouch, which everyone sees); fingers and the hands' own turn
  are not sent.
- Ammo and pickups by hand through the game's own input on a server.
- A headset's picture is wider than BF3's own 90-degree FOV setting (~106 degrees): inherent to VR; the players on your
  server know about it.
