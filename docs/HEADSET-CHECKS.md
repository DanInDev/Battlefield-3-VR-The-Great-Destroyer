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
| 27 | Drawing from the body | Set `[together] holsters=1` (and `height=` your height in metres) in the together folder's `bf3vr.ini`. On our server as US Assault, rifle in hand: let go, reach to the right hip and squeeze: the pistol comes up (log `Together draw: the sidearm (right hip): key 2 held ... switched`). Squeeze at the sling (in front of the belly, right): the rifle. Over the right shoulder: the medic bag; over the left: the defibrillator; as Engineer the right shoulder gives the SMAW. At the left chest: nothing, the log says the knife's key isn't known. A squeeze at a place never taps E (stand by a vehicle and squeeze at the hip: no entering). Tell me whether each place is where you'd reach for it, too high, low or far. (The bench, 2026-12-03, `drawtest`: a made-up press at each place switched within 0.25 s: the M249, the M1911, the ammo bag, C4. The ammo bag then went back to the gun in hand by itself after 0.8 s: in the headset, does it stay in the hand to throw?) | #57, #35 |
| 28 | The ammo counter on the right wrist | Set `[together] wrist_panels=1` in the together folder's `bf3vr.ini`. On our server, gun in hand: turn the inside of your right wrist towards your face and look at it, as at a watch: after a quarter of a second a dark card shows on the forearm with the rounds loaded big and the magazines left over the magazine's size under it (the M249: `200` over `2/200`; key 2's pistol: `9` over `8/9`). Fire a few rounds: the big number counts down. Lower the arm or look away: it goes after a third of a second; aiming and firing never show it. Does it sit on your forearm, readable and steady as you move the arm and head (not swimming a frame behind)? Is the palm's side right, or does it show on the back of the hand (SteamVR's bindings: one sign to flip)? (#22) |
| 29 | The minimap on the left wrist | With `[together] wrist_panels=1` as in row 28: the minimap is gone from the HUD's bottom-left corner (the squad list beside it stays). Turn the inside of your left wrist towards your face and look at it: after a quarter of a second the game's own minimap, see-through as in the corner, shows on the forearm, about 12 cm wide, and turns as you turn. Lower the arm: it goes; with the rifle held two-handed (left hand on the handguard) it never pops up. Is it readable (it is drawn 512 px wide from a corner about 345x276 px of the game's window), the right way round, and does the corner it was cut from look clean (nothing left of the map's frame)? On a headset whose eyes aren't square the corner is worked out from the height (measured at 4800x2400 only): does anything of the map get cut, or the squad list show on the wrist? | #53 |
| 30 | The primary on the sling | With `[together] holsters=1` as in row 27. On our server as US Support, M249 in hand (held by the mod's hands a moment, so its draws are kept): press 2 (or reach to the right hip) for the pistol, then look down: the M249 hangs at the sling's place below your chest on the gun side, barrel down, its top facing ahead, and moves with you as you turn (the body follows the head past 35 degrees). Does it sit where you'd reach for it, is it lit like the room (not black), and does it clip your view when you look straight down? Press 1: it leaves the sling as it comes back to the hand, never two. Log: `Sling: the primary ... hung at the sling`, then once a second `drawn at the sling in the second: passes left N, right N`. (The bench drew it at 210-225 passes an eye a second; its look in the headset is the open part, #55) | #55 |
| 31 | The kick and the buzz on a server | On our server with the M249 or the M16A4 held by the mod's hands: single shots, then a burst. Each round kicks the gun in your hands and buzzes the trigger hand, as in the campaign (log once a second while firing: `Recoil: N rounds in the last second (the M249 ...) ... its rounds counted in slot 0`). Is the kick's size and its settling right for a server's gun? A pistol the hands don't hold yet (the M1911) doesn't kick: #51 | #34 |

**Next session (owner, 2026-12-01): the test bench first** (#16), so these can be seen and fixed without the headset: both eyes on
the monitor (`depth3d.txt save N`, eye_both.bmp), a mirrored stand-in with a fake pose, headless frames. Then #11, #14, #15, #12, #13.

## Second headset test, 2026-12-04: results (vu/main 3adec31, then vr/focus-buzz)

| What | Result | Issue |
| --- | --- | --- |
| Picture (row 1) | Much sharper than 12-01, still blurry next to BF4-VR. Found after: BF3's profile had `AntiAliasingPost 3` (blurs the whole image) and MSAA 2, because the together launch never applies `gamesettings.txt`; both set to 0 by hand. `[window] size` 2400 to 2900 (the headset asks 2900x3104). Steam Link ran the Quest at 120 Hz: most frames late | #15, #65 |
| Hands and M16A4 (rows 11, 20) | **Works flawlessly:** hands follow, the ACOG looks great, the reload sounds right, the gun can be picked up off the ground again | #11, #29 |
| Switching guns (row 21) | Works; the pistol (M1911) is stuck to the face as on the desktop | #51 |
| Vibration | None at first: SteamVR took every 29 ms pulse without an error, none was felt over Steam Link. With every pulse at least 50 ms (`buzzmin`, now the default) and an 80 ms test pulse: felt. Holster pulses doubled (`holsters.txt buzz 2`), to judge | #17 |
| The "crash" | SteamVR shut down after the Steam Link stream dropped (the Meta button left Steam Link); the game closed with it. Before that, the SteamVR dashboard kept the foreground: no walking (W/A/S/D went nowhere), the gun fired on by itself | #13 |
| Focus back after the dashboard | **Works** (vr/focus-buzz): `Focus: the game's window brought back to the front` the moment the session was focused again | #13 |
| The mirror (row 19) | Arm and head follow; the hands' turn doesn't, so the gun doesn't either; it jerks all the time as if hit or firing | #18, #66 |
| Scope at 2900 per eye | 36-43 frames a second scoped in (before the MSAA was turned off) | #15 |
| Not reached | Rows 27-31 (holsters, sling, wrist panels, kick), 23, 25, 8/15, 22, 26, 16 | |

### 2026-12-06 (vu/main)

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 35 | Feeling the body's places | `[together] holsters=1`. Move the right hand slowly over the sling, the right hip, the left chest and each shoulder (the left hand over the shoulders): one short buzz as the hand comes into each, none while it stays, no buzzing on an edge. Strong enough? Log: `Together draw: the right hand came into ...: a pulse` | #17 |
| 36 | The picture after a together start | Start with the "BF3 VR test" shortcut: the window says `Battlefield 3's graphics already as gamesettings.txt says` (or what it set). MSAA, post AA and motion blur stay off; the field of view stays yours | #65 |
| 45 | The game's menu on the left X | In play, press the left X: the game's menu (Escape) opens and the view goes to the flat screen; the right trigger clicks its items. Press X again: the menu closes and you're back in the headset's view. On the deploy screen after a death X is only Escape. X no longer drops the magazine or reloads: tap B with a gun in hand to drop its magazine (a B tap with your hands free of the gun throws a grenade; `[together] x_menu=0` brings the old X and B back). Log: `Input: the left X: the game's menu (Escape), the flat screen switched` | owner 2026-12-06 |
| 46 | Light and laser by the off hand | A gun with a tactical light or laser (the M416 with a flashlight). Hold it with both hands, the support hand on the handguard: a short pull of the support hand's trigger switches the light on, another off. A pull held over half a second, a grab of the charging handle, or one hand alone switches nothing. If nothing switches, the game's key isn't T: set `light_key` in `bf3vr.ini`. Log: `Input: the left trigger with the gun in both hands: the light or laser switched (key 14)` | owner 2026-12-06 |
| 47 | The pistols | Draw the M1911 (key 2 or its holster): it should sit in your gun hand now and follow the controller (its own row since 2026-12-06), the sights 1.3 cm above the bore. Hold it with both hands, the off hand cupped under the gun hand: does it stay steady, or does it twist when your hands move apart? Shoot at a wall: do the hits land on the sights? Let go of it: does it drop and lie flat? The magazine, the slide and the trigger are still the game's (R reloads). The other pistols (M9, G17C, MP443) still stay at the face | #51, #79 |
| 48 | The real gun's rules beside the mod's count (#72) | Nothing to feel: play as usual on our server with the M16A3 and, if you can, an AK (Russian side). Empty a magazine, reload by hand (B, a fresh one, the catch or a rack), then a tactical reload with rounds left. Afterwards `bf3vr.log`'s `Gunmech:` lines say what the real gun's rules did at each step and where they part from the mod's count ("apart after ..."): those parts are what wiring the rules into the count will change. On the bench the count isn't read (the server mod asks only a VR player's), so only this session shows them. | #72 |
| 49 | The M1911's magazine and slide by hand | Draw the M1911 and empty it. The slide should stay open on its stop. Press B: the magazine drops free. Take a fresh one from the pouch and bring it up to the grip: near the grip's bottom it should go home by itself, along the grip's slant (16 degrees), not straight up the gun. Then either slap the slide stop on the left above the trigger, or rack the slide from its rear (grip it, pull it back, let go): it goes home and the gun fires again. Also try a magazine change with rounds left, and pulling the magazine out by hand from under the grip. Say how the hand looks on the small magazine (fitted now: row 50), whether the slide's pull feels long enough, and whether the thin strip on top of the slide stays behind when the slide moves. | #79 |
| 50 | The M1911's own sounds and the hand on its magazine | Draw the M1911, empty it, reload by hand as in row 49. Listen: the magazine out, the fresh one going in and the slide going home are the M1911's own (cut from its reload), not the rifle's; pulling the slide back makes no sound of its own (the game has none for a pistol), the slide going home does. Look at the hand holding the fresh magazine: a fist round its lower half, the thumb lying along its back, the top free to go up the grip first, no finger floating off it or sunk into it. Fire a few: the slide's kick back looks as long as the slide's pull by hand (45.6 mm, measured from the game firing). | #79 |
| 51 | The M1911's slide stop by B or the trigger | Empty the M1911: the slide stays open. Put a fresh magazine in, then tap the right B: the slide goes home with its own sound, no grenade thrown, the magazine stays in. Empty it again, a fresh magazine, and this time pull the trigger: the slide goes home and nothing fires; let go and pull again: it fires. With the empty magazine still in, B drops the magazine as before. | #79 |
| 52 | The M1911's hands on its slide and magazine | Draw the M1911. Rack the slide with the left hand from above: the hand closes over the rear of the slide, the fingers down its right side and the thumb down the left, and stays on it as you pull it back (not sliding off downward). Then reach under the grip and squeeze on the bit of magazine sticking out: thumb and index pinch it, the hand drawn under the grip, not inside it. Pull it down: the pinch rides it out of the grip, then it settles into the hand with the index straight up its front, as the train pistol's. Bring a fresh one to the grip: as it's caught the hand turns under it onto the flat of the palm, then pushes it home with the palm under the floorplate, the fingers as the train pistol's (the slide and carry too: the same finger positions as the M9). Is the 0.15 s it all takes too quick? Does reaching it there feel natural, and is the take point (under the grip) right? Also with the right hand. | #79 |

### M1: the squad session with other VR players (#70; docs/MULTIPLAYER.md)

The host runs `server\host.ps1` (the directory, the server, `squad`, the heartbeat); each player joins with the invite link or
`Join BF3 VR.bat` / `join.ps1 -Browse`. Every row is "do X, the other player says Y". After the session each player runs `Make a
report.bat` and sends the zip to the host; the host adds `-Server`. File them on #70 under the session's date.

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 37 | Same build | Each player's `bf3vr.log` has `the server runs bfvr-sync 0.2.2` and no `OLDER THAN THIS MOD NEEDS`; the first lines name the same commit | #70 |
| 38 | One team, bots on the other | Every human spawns on US; fun-bots only on RU (`rcon funbots.config.BotTeam` says 2); a player who picks RU is moved back | #70 |
| 39 | See each other | Stand 2 m apart: each sees the other's head turn, both hands move, the gun in the hand it's held in; wave, point, crouch | #9, #18 |
| 40 | Far away | Walk 50 m apart, then 120 m: the other's body still moves (slower is fine: 10 and 3 updates a second there); `rcon bfvr.sync relay` shows thinned counts | #70 |
| 41 | Fire and hits | Shoot bots side by side; a hit on a bot buzzes; bots shoot back and the hit buzz comes | #9 |
| 42 | Reload by hand | Each reloads by hand while the other watches: the magazine is seen out and in | #10 |
| 43 | A round's end | Play a round out: both see the end, and both are still in VR after the next round loads | #7 |
| 44 | Four players | With 3-4 VR players: everyone sees everyone; `rcon bfvr.sync stats` shows few clamped poses; the server's frame rate holds | #70 |

### The glance HUD (vr/glance-huds, 2026-12-05): the owner's three gestures

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 53 | The minimap, quicker | `[together] wrist_panels=1`. Turn the inside of your left wrist up and glance at it, the head only a little down: the minimap shows within a tenth of a second (BF4-VR's waits a quarter, and wants the head 25 degrees down and the wrist straight in the look; this one takes the head 10 degrees down, the wrist up to 30 degrees off the look and turned up to 55 degrees). It stays while the wrist stays roughly in view, gone a quarter second after. Bracing the rifle's handguard never shows it. Too eager or still finicky? | #53, #58 |
| 54 | The ammo card at the magazine | Rifle in hand: turn the gun on its side or tip it across your chest and look at its magazine: after about a tenth of a second a small card (8.5 cm) floats just in front of the magazine: the rounds big, the magazines left over the magazine's size, and under them a grenade mark with the grenades left (green; red at 0). Aiming down the sights never shows it, nor the low ready. Does it sit on the magazine (the guess: 12 cm ahead of the grip, 3 cm under), or off to one side? Is the grenade count right (it needs the updated server mod: the log's `Pose bridge: the gun's counts ... N grenades`) | #22, #59 |
| 55 | The objectives at the brow | Put either hand up flat to your eyebrow, as when looking out over a distance: after 0.15 s a panel shows about 65 cm ahead, slightly up, moving with your head; hand down: gone after a third of a second. **Its picture is a guess**: the HUD's bottom-left corner (the minimap with the team bars and the Conquest flags or Rush M-COMs above it), not measured, because our server only runs Team Deathmatch. On a Conquest or Rush map: are the flags / M-COMs in it? If not, `weapon.txt wristtest 5` on the bench writes `hudgrab.bmp` to measure, and `browrect x0 y0 x1 y1` moves it live. Does a salute with the gun hand (pistol) trigger by mistake while aiming high? | |

Owner's wishes from this test: dropping the gun should never happen (it goes to the sling, flying there as a picked-up gun flies to the
hand, #67); the knife and grenades from the chest as in BF4-VR (#35, #54); more of the game's HUD, kill confirmations first (#68).
