# Night Shift (SP_Sniper): what the mod does for it

## The overwatch's first signal waits for the game's own zoom (`src/snipezoom.h`, `snipezoom`)

The level's infrared signal is sent only once the game itself has its M40A5 zoomed (its own aim down the sight, the right mouse button) within about 5
degrees of the place. With free hands the left trigger no longer pressed that button (a scope is looked through by holding the gun up), so the level stood
still there. With the M40A5 the game's weapon, and no other:

- the gun the game's own ("m40a5 0"): the trigger of the hand that doesn't fire holds the game's zoom;
- the gun the mod's own (its body 14127/0 in a hand, noted by hands.cpp each frame): nothing the player does zooms it; the game's zoom is pressed for the
  infrared signal alone, as a last resort (the next section). An eye counts as at its night scope's eyepiece, (0, 0.1035, 0.3983) on its frame, within 3 cm
  of the scope's line and 15 behind the lens, and no longer past 4.5 and 20.

It's let go for a reload (X or R; the data's HoldOffReloadUntilZoomRelease: zoomed, the game never starts one) till its rounds are in, when the magazine is
shot empty, in scripted scenes, fights and seats, from the pause menu's Escape till it's asked for anew, with a grenade's ring in that hand and with the gun
put away. The bolt works zoomed (UnZoomOnBoltAction false), so it's kept through the shots. Lines: "Input: the M40A5's zoom pressed (...)", "... let go (why)".
With nobody in the headset a film's left trigger does the same. `tools/snipezoomtest.cpp`, `tools/inputrulestest.cpp` 22.

## The M40A5 in the hands, and what its scope shows (`src/m40a5rows.h`, `m40a5`; `src/signalscope.h`)
With "m40a5 1" (the default) the rifle is one of the mod's own guns: in both hands on the game's own palms, its night scope's glass with a picture of its own
(8.51 times, the game's zoomed cross; warm men bright when `thermal` is on), its kick, its bullets from the silencer's front along the scope's line at 550 m/s.
The player brings an eye to the glass; nothing is pressed. Its bolt and its magazine are worked by hand (m40a5-bolt.md; `bolt40 0`: the game's own). Every number is from the game's files (mesh,
blueprint, IdlePose, ZoomPose); none is measured in play.

The game's zoom isn't used for it: it takes the rifle and both hands off the picture, turns the whole view thermal and magnifies nothing in the headset. The
level asks for it in one place, the LookAtTriggerEntityData 85E7DE4C at Cole's infrared light (-268.181 66.1761 122.821): FOV 5, the M40A5, ZoomLevel 1,
Delay 0. So from the overwatch (within 45 m of -191 105 190), while an eye is at the scope, that check's ZoomLevel is written 0, as the level's other look-at
checks have it, and 1 again as the eye leaves. It's found by its transform, FOV, weapon pointer, ZoomLevel, both distances and its two flags together, exactly
one place in the game's read-write memory, or nothing is written (looked for at most 6 times, 10 s apart, on a thread of its own at the lowest priority).
The search takes its turn with the guns' own scans (`skin::Scans`).

If it isn't found (1.5 s on the light) or the scope has stayed on the light 4 s, the game's zoom is pressed 0.7 s (its transition takes 0.2): three times so,
then every 12 s for as long as the scope stays there, soon again once the light has been left 10 s. It can't know whether the level is asking yet: the check's
Enabled is false till the four lamps are out and the Ospreys down, and nothing the mod reads tells that. So a last press never comes. Two of the lamps
(656D8BC5, C0E8DDAB) hang 1 to 2.7 and 4.2 degrees from the light seen from the nest: with the look nearer a lamp than the light the wait is 12 s from the
first, and no press comes within 5 s of a shot. Lines: "Signal: ...". "snipezoom 2" is a test's eye always at the scope of an M40A5 in a hand; "snipezoom 0" turns all of it off.

NOT run in the game yet: the held rifle's look, its scope's picture, the check's place in memory and whether the level takes a ZoomLevel of 0 there.

## Its numbers

The kit's M40A5 is silenced and flies at 550 m/s, the plain one at 490 (`bulletspeed.h`, and `recoilguns.h`'s `AlsoFlies` for the row found by its numbers).

## The guard on the stairs and the car

- The guard's prompt is on the game's Fire for 3 s, the knife put into the hand 0.5 s in. The trigger answers it on its own frame, a fresh squeeze of either
  grip too, one held already after 0.15 s, and since 2026-12-21 a stab with no word asking for it (`src/stabprompt.h`); a stab counts only once the
  knife has been up 0.5 s. The same at Uprising's bazaar door. `knifeprompt 0`: the trigger alone; `knifeswing 0` written: no stab, the trigger and the grips.
- The car is up for 2.13 s and the game selects the MP7 about 17 m before. With a gun or the knife in the hand the MP7 is in the right hand and pointing on
  the next frame (`holstertest` KN1 to KN3), the mod's own gun since its default is on. With empty hands (the last gun put away) the holsters' rule
  kept it at its holster till a hand drew it; since 2026-12-21 this one comes into a hand too: the one he last held a gun with, the other if that one isn't
  seen or has something in it (`src/scriptgun.h`, `scriptgun 0`: as before).

## Its MP7's long magazine: street-guns.md 4.13 (`mp7x`).

## Not in it
The rifle's bolt and magazine by hand (turnbolts.h has their places, no fitted hands); its hull on the ground without its silencer and scope; its kick is
design 6's placeholder (its clip says about 5 cm back at the peak).
