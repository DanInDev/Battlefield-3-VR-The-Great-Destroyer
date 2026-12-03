# Headset checks for VR together

Everything below works on the monitor (bench runs on our own server, 2026-12-01) and waits for a check in the headset. One
sitting covers it: our server with bots, SteamVR with the Quest, `server\vu-server.ps1 join -Mod <the together folder>` (or the
package's `Join BF3 VR.bat`). Note the result on the issue named.

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 1 | The picture | Both eyes sharp, head tracking, the world at life size; the flat screen on the deploy screen | #1 |
| 2 | Spawning by hand | On the flat screen a white cross follows the right controller; its trigger clicks: pick a spawn point, change kit and weapon, DEPLOY; the VR view comes back as you spawn | #1, #8 |
| 3 | Right B held 0.7 s | Switches the flat screen and the VR view (both ways) | #1 |
| 4 | A death | The death camera and the deploy screen on the flat screen, no clicks needed to get there | #1 |
| 5 | The round's end | The scoreboard on the flat screen by itself, the VR view again after the next spawn | #7 |
| 6 | Your own pose on a body | `rcon bfvr.sync stand on 2.5 0.7`, then `rcon bfvr.sync mirror <your soldier name>`: VR_Stand turns its head with yours, leans with you, holds its hands and rifle where your controllers are | (the sync mod) |
| 7 | The customize screen | On CUSTOMIZE the soldier on the right moves as your mirror image (head, lean, hands, rifle) | #2 |
| 8 | Reloading | Empty the gun: it stays empty, the game doesn't reload by itself. Drop the magazine (X), push a fresh one home: the gun fills at once, no reload animation. X held: full after the gun's reload time (~2 s). The count on the screen follows each | #4, #10 |
| 9 | Picking up a kit | X held at a dropped kit (the game's HOLD [R]) | #4 |
| 10 | Comfort | Frame rate in the headset with bots around; anything drawn in one eye only | |

Logs for a report: `bf3vr.log` and `injector-together.log` in the together folder; `rcon bfvr.sync report` for the sync mod.

## First headset test, 2026-12-01: results

| What | Result | Issue |
| --- | --- | --- |
| Start with one click | The test shortcut didn't start the client from the owner's click (from a run by Claude it did); the game window then wasn't in front, so the mod's key presses went nowhere | #13 |
| Picture | Works, head tracking fine; doesn't look good (BF3 already on Ultra; ~45 game frames a second with the server and bots on the same PC) | #15 |
| Own hands and gun | **Not working:** no arms or hands follow the controllers, the game's gun sits fixed in the view. The campaign's camera pointer lands on garbage in multiplayer; the FOV is 62 in the game, 75 in bf3vr.ini | #11 |
| What others see (stand-in mirrored) | Hand positions follow well; **jitters in the headset only**, the whole body and the left arm, even standing still. The suppression blur looked one-eyed. Lead: Depth 3D's made eye | #14 |
| Menus | Cut off at the sides (square picture); the owner wants our own VR way to use them instead of the mouse pointer | #12 |
| Reload, X held | **Works:** the server filled the gun after the reload time (31 with a round chambered, 30 from empty); an emptied gun stayed empty | #10 |
| Magazine by hand | Not testable: no hands (#11) | #10 |

**After the bench work (f231702), to check at the next headset test:**

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 11 | Your own hands and gun | The arms and gun follow the controllers as in the campaign, the gun not stuck in the view | #11 |
| 12 | The stand-in still, and being shot at | No jitter on the mirrored body; the suppression blur in both eyes | #14 |
| 13 | The menus | Soldier pick, deploy and customize on a 16:9 screen, nothing cut at the sides; the VR view back on spawn | #12 |
| 15 | A magazine by hand | The belly gives a magazine, the gun fills when it's pushed home; with the pouch empty the belly gives none | #10 |
| 16 | Feeling it | A hit taken buzzes both hands; a grenade or explosion within ~5 m rumbles | #17 |
| 17 | The focus | Click SteamVR's desktop view: red bands at the top and bottom; click into the game: gone | #13 |
| 18 | After playing | `rcon bfvr.sync stats`: which pose limits clamped (head, hands, angles) and the largest values: for tuning | #14 |
| 19 | Your wrists for the others | With `mirror me`: hold the gun normally for a few seconds, then cant it and turn your left hand off the gun: the stand-in's gun cants with yours, its left hand turns as yours | #18 |
| 14 | Frame rate | Outdoors with bots (true per-eye views cost about twice Depth 3D's): note whether it stutters | #15 |
| 20 | Your hands and the M16A4 | As US Assault (the default M16A4): your gloved hands follow the controllers and the rifle sits in the right hand, the left can take its handguard. If not, `weapon.txt owntrace 5` and send the `Own trace` lines | #29, #11 |
| 21 | Switching guns | As US Assault: the pistol (2) and back to the rifle (1), then a gadget (4) and back. The mod now knows the slots in multiplayer: nothing is drawn where it shouldn't be (no second rifle at a holster, nothing left floating). Send `Ammo:` lines if something is | #30 |
| 22 | A belt gun's box | As US Support (the M249, its 200-round belt): fire a few, take the box out (the gun must not fire: no round stays), put a box in: the count on screen 200. Empty it, X held: 200 again after the reload time | #37 |
| 23 | A grenade from B | On a server: tap the right B: a grenade flies where you look, nothing else happens (no crouch, no view switch); hold B 0.7 s: the flat screen as before, no grenade. Say if the tap is easy to hit by accident | #40 |
| 25 | The gun steers the aim on a server | On our server, hold the gun off your head's line (point it 20-30 degrees left of where you look) and fire at a wall: the hits land where the gun points, not where you look. If they land where you look, send `log 'Aim:' 20` (the look angles found or not) and the `Weapon camera (together)` lines | #32 |
| 26 | A laser's dot and the ACOG's reticle | On our server as Recon (the SVD and its G17C pistol carry a laser): the laser's red dot stays at the laser on the gun, it doesn't jump into the sight. As Assault (the M16A4 with its ACOG), and in the campaign with the M416's ACOG: the reticle in the glass as before | #46 |
| 24 | Frame memory in a crowd | A round on our server with bots near you: scope in and out with a magnified optic for a minute. No crash; if the scope's picture drops out for a moment, the log says `Scope view: left out of N frames` at that time. Send the `Frame memory (together)` lines | #31 |
| 27 | Drawing from the body | Set `[together] holsters=1` (and `height=` your height in metres) in the together folder's `bf3vr.ini`. On our server as US Assault, rifle in hand: let go, reach to the right hip and squeeze: the pistol comes up (log `Together draw: the sidearm (right hip): key 2 held ... switched`). Squeeze at the sling (in front of the belly, right): the rifle. Over the right shoulder: the medic bag; over the left: the defibrillator; as Engineer the right shoulder gives the SMAW. At the left chest: nothing, the log says the knife's key isn't known. A squeeze at a place never taps E (stand by a vehicle and squeeze at the hip: no entering). Tell me whether each place is where you'd reach for it, too high, low or far | #57, #35 |
| 30 | The primary on the sling | With `[together] holsters=1` as in row 27. On our server as US Support, M249 in hand (held by the mod's hands a moment, so its draws are kept): press 2 (or reach to the right hip) for the pistol, then look down: the M249 hangs at the sling's place below your chest on the gun side, barrel down, its top facing ahead, and moves with you as you turn (the body follows the head past 35 degrees). Does it sit where you'd reach for it, is it lit like the room (not black), and does it clip your view when you look straight down? Press 1: it leaves the sling as it comes back to the hand, never two. Log: `Sling: the primary ... hung at the sling`, then once a second `drawn at the sling in the second: passes left N, right N`. (The bench drew it at 210-225 passes an eye a second; its look in the headset is the open part, #55) | #55 |

**Next session (owner, 2026-12-01): the test bench first** (#16), so these can be seen and fixed without the headset: both eyes on
the monitor (`depth3d.txt save N`, eye_both.bmp), a mirrored stand-in with a fake pose, headless frames. Then #11, #14, #15, #12, #13.
