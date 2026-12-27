# An empty gun's dry click, the gear's rustle, the charging handle's clacks

The owner's survey, certified: "an empty gun clicks, the vest rustles, the charging handle clacks". Built 2026-12-21 (`src/gearrules.h` the rules,
`src/gearsounds.cpp` the game's side, `tools/gearsoundstest.cpp`), off by default (`gearrules::kOnByDefault`) but for the dry click,
on since 2026-12-21 evening (`gearrules::kDryOnByDefault`: the owner asked for it on every empty gun, with a tap in the hand: levers.md). In the game that evening
(Comrades' garage, by the log): four fresh pulls on the empty AS Val, four clicks, none for the pull that fired the last round; six reaches of six said, a slow
drift silent; nothing in the pause menu; the AKS-74u's fresh magazine touching the old one its own knock. Every sound is cut from the
player's own copy of the game by `tools/gamesounds.cpp`; nothing is recorded or shipped.

## The words (weapon.txt)

| Line | What |
|---|---|
| `drysound 1 1.0` | a fresh pull on an empty gun clicks (on without a line; 0: off); the number after it its volume, 0-3 |
| `gearsound 1 1.0` | the vest and the sleeves as the body and the hands move, the game's aiming sound as the sights come to the eye |
| `leversound 1 1.0` | a handle let go of short of chambering springs home with a clack (silent before); a magazine's soft touch its own gun's; the volume of every handle's and bolt's clip |
| `gearlog 1` | each rustle said, and each kept quiet with why |

## What the game's data has

Every handheld gun's sound graph read (the M416's, the AN-94's, the M320's) has one handling switch ("ActionType"), its levels beside the waves:

| Slot | Wave | Level | Speed | Here |
|---|---|---|---|---|
| 0 | generic_deploy_wave | 0.37 | 1-1.2 | `take.wav` already, at the clips' own level |
| 1 | zoom_iron_sight_wave (8 takes) | 0.18: 6.3 dB under it | 1.6 | `aim_v0`-`aim_v7`, -6.3 dB |
| 2 | trigger_click_wave (1 take) | 0.13: 9.1 dB under it | 1 | `dry`, -9.1 dB (the M320's own `dry_m320` stays as it was) |

One dry click for every gun: the data has no other. The vest: `clothes_vest_runjogg_wave` (24 takes), the layer of the soldier's own steps: `rustle_v0-7`. The
sleeves: `clothes_movement_wave` (21 takes; the data's one player of it is the disarming of a charge in multiplayer, its bytes in the base game's files on every
player's disk): `sleeve_v0-7`. Both are
recorded far under the guns (the sleeves' loudest 10 ms -13 to -35 dB, half of them with a buckle's knock): the eight evenest takes of each, each turned up to
-20 dB at its loudest. The vest's pose change is the holsters' put-away already (`stow`), so nothing here uses it.

## When

- **Dry click**: once a pull, only a pull that has fired nothing (`g_pullSent`), at the trigger's own refusal (`input.cpp` FireButton): nothing chambered, the
  bolt caught back, the belt not laid, the magazine run down to the mod's hidden round, a launcher with nothing in it, the train pistol with nothing for the
  pull to send home. A magazine out with a round still chambered isn't empty: it fires (`racklive`, levers.md), then clicks. The M320, the M1014 and the 870 have clicked since they were built.
- **Gear**, at most one a frame, five in seven seconds, never the same take twice running, level and speed a little different each time:
  - an empty hand arriving (over 0.3 m/s) at a shoulder, the back, the ribs, a chest or the belly from 8 cm outside all of them (-12 dB, a fast one up to 5 dB louder: the put-away's own loudness, none louder);
  - the neck point leaning 13 cm or the body turning 40 degrees ahead of where it was half a second ago (-13 dB); up and down alone is the game's crouch;
  - a hand, a gun in it or not, 32 cm ahead of where it was (-16 dB), once in 2 s; an empty one 0.3 s later, unless it arrives at a place first;
  - the sights at the eye with the gun held by its grip, once a raise, a second apart.
- **The M320's and the shotguns' own clicks** (`dry_m320`, `dry_m1014`, `dry_r870`: the same cut) play at the clip's own level with `drysound 0`, and at every
  other gun's level and volume with it on (`gearrules::DryGain`, in `sounds.cpp`).
- **The short clack**: none from a bolt caught back (nothing springs home). The M1014's handle has it too, let go of short of racking with its bolt closed.
- **Not doubled**: the body's and the swings' wait while the stick walks (the game plays its vest at each step), for 1.5 s after a change of stance or a jump, and for
  0.4 s after a clip of the mod's own; nothing at all sprinting.
- **Nowhere but on foot in play**: no cutscene, scripted turn, quick-time event, vehicle's or gun's seat, film, loading screen or pause.

## Where the clips come from, how loud and on which output (2026-12-22)

- **Made inside the mod** at every start (`src/soundmake.cpp`; the table of cuts still `tools/gamesounds.cpp`'s, the waves' places `src/soundaddr.h`): the shared
  ones and the held gun's first, the rest behind, all in memory (8 MB). No program is started for them. Asked for before it's there, a clip is waited for 80 ms
  at the most (`src/soundwait.h`). There's no other way (`soundsinside`
  is a word no more).
- **Kept for the next start** (`src/soundkeep.h`) where `src/soundsdir.h` finds a folder to write, each clip checked at every start by the list `sounds.idx`; one that
  isn't this version's is made again. A clip put there by hand by a table's name moves to `replaced` (a second one as `bolt (2).wav`) and isn't played.
- **How loud** (`src/handlevels.h`): each kind (magazines, handles, bolts, latches) turned up to its kind's level by its loudest 50 ms, 12 dB at the most, its peak
  under -4 dB, and never turned up over the loudest moment of its own gun's reloads (a borrowed one: of the gun it's lent to). The train pistol's and the
  launcher's rocket's clips stand 1 to 3.4 dB over that as they were cut, at the level the older recordings of the game had. The game's own sound volume (its settings' GstAudio.Volume)
  goes on all of them, straight (0.25 is a quarter) until the game's own curve is measured. `handsounds 1.0` (0 to 3) is the volume of all of them, on top of
  `leversound`'s and `drysound`'s; `handsounds 1.0 0` leaves the levels as they were.
- **Where they play** (`src/soundroute.h`): where the game's own sound does, after it when it moves and when it moves back, within 6 s or so. Only a move there and back
  between two looks (5 s) with Windows' default unchanged can't be seen: a minute then.
- **Which gun has which**: `tools/soundneeds.h`, held against the table and the sources by `soundneedstest`; the sheet by `soundsheet <picture.png>`. A new clip or a
  new gun needs its line there. `handlevelstest --wave <gun>/<wave>` prints a wave of the game's by numbers, to choose a cut.
- **After a new cut of a wave that isn't in `src/soundaddr.h`** (most reload waves are): `gamesounds --game <folder> --addresses <file>` and put the file in its place;
  `soundsinsidetest` I2 fails until then.
- The M9's slide drawn back (`pistol_slide_back`, 2026-12-22; silent before): no pistol of the game's draws its slide in any of its reloads, so it has a light
  handle's, the AS Val's: 0.14 s, a scrape rising to its stop, loudest at 5 to 10 kHz as the M9's own slide is. The scrape as the slide leaves home (8 mm),
  the stop at the slide's own end; let go of, the M9's own slide home, as before. (The M9's own deploy, looked at first, is a dull knock at 1 to 2.5 kHz.)

## Where to hook on

`src/gearsounds.h` has every event in one place: `RefusedPull` and `PistolDryPull` (the dry pull, the click decided in `Dry`), `LeverLet` (a held gun's handle let go
of, how far drawn and whether it chambers; the M416's in `Frame`). The handle reaching its back end has no event here.

## Not done, not proven

- A pause is told by the gun and hands bit for bit still for 0.25 s (`skin::GamePaused`) or, with no gun drawn, by the menu's blur: both eyes' pictures onto the
  window from one half an eye square (`overlay::LastFrameBlurred`, read in Comrades on 2026-12-16; watched only with one of the words on). The blur alone, with no
  gun drawn, is tried offline (overlaytest o33b), not in the game.
- With recoil off (`recoil.txt`) the sights at the eye aren't known: no aiming sound, said once in the log; the other rustles as ever.
- The body's rustle and its keeping quiet while walking haven't been seen in the game. Both follow the body in the room (the headset, the hands): the stick alone
  moves neither, so walking and turning by the stick says nothing at all. To see it: `gearlog 1`, the stick held forward and the headset moved 30 cm sideways in
  half a second: "Gear sounds: the body turned or leant: kept quiet, the game rustles by itself (walking, a stance's change, a jump)"; the same standing still for a
  second plays "rustle_v...".
- Scenes, seats and the jet haven't been tried, nor the charging handle's short clack. The levels are the owner's to judge.
- A handle drawn back on an empty magazine of a gun whose bolt stays caught (the M4 family) keeps today's sounds: its pull, nothing as it's let go.
- A "real gun" mode (a hammer falls once, a bolt caught back never clicks) isn't built: every fresh pull clicks.
- The hand's rustle at the belly inside each gun's own reload is 25 dB and more under its other sounds: not cut.
- The player's own louder footsteps wait for the owner's word.
