# Upstream syncs: what came in, and which side each mode follows

The original repository (criminalvictory, `main` here) is a campaign mod; this fork adds BF3 multiplayer through Venice Unleashed
(together mode). Where both did the same thing, the rule is: **the campaign as the original has it, together mode as this fork has
it.** The switch is `src/togetherpolicy.h` (`On(Feature)`), so one place says what runs where. This file holds the decisions of each
sync, newest first, and what the next one should know.

## 2026-12-27: 0.1.24 to 0.2.2 (`main` a4343cb -> cb1a21f, 3 commits, 1326 files)

### Who does what, per mode

Everything below is on in the campaign as the original has it and off in together mode, by one `Feature` each in `togetherpolicy.h`.
None of it has been tried under VU, and each hooks the game, writes to it, presses its keys or draws over something this fork draws.

| What the original brought | `Feature` | In together mode instead |
|---|---|---|
| Swordbreaker's stuck door, the knife's stab that kills | `kCampaignFixes` | nothing (a server's damage is its own) |
| The tank, its roof gun and crew seats, the jet's back seat, the targeting pod, the takeoff's thumbs up | `kCampaignSeats` | `mountseat`, `cockpit.h` |
| Prompts that name the VR control, the HUD's names, markers and rounds placed | `kCampaignHud` | the wrists, `worldmarks` |
| The menu's laser and the VR SETTINGS panel, the knowledge that a menu is up | `kCampaignMenus` | `flatlaser.h`, this fork's settings panel |
| The sprint latch, the fire mode on B | `kCampaignKeys` | `StepB` |
| Ladders hand over hand | `kLadders` | the game's |
| Claymores and C4 placed by hand | `kChargesByHand` | this fork's gadgets |
| Guns taken off the floor, two rifle holsters | `kFloorGuns` | the server mod's sling and pickups |
| The held gun's lights, lamp glow and pickup shine per eye, the thermal picture, the laser's dot | `kGameLights` | the game's |
| Hands and gun stopped by walls, loose things pushed and grabbed | `kSolidWorld` | nothing |
| Tutorials and picture cards | the mode itself (`xr_runtime.cpp`) | nothing |
| A controller put in late: the hook on the game's input frame | the mode itself (`pad.cpp`) | `AddLate` |
| M9 (`trainpistol`) and M40A5 (`m40a5rows`) as the campaign has them | `KindOn` | this fork's M9 and M40A5 |

Both modes use the original's hand reload of the MP7 and the 870, and its lever work.

### Numbers that moved

- **This fork's opt-in numbers stay (12-50)**, so `ServerTriedRow` and every note that names one still hold. The original's
  `m40a5rows::kOptIn` moved instead, 24 -> **91** (`trainpistol` is 90).
- This fork's spread rows all moved up by two (M1911 28 ... MK3A1 62): the original has 26 and 27 now.
- The original's seat eye is `g_seatViewEye`; `g_seatEye` stays this fork's.
- Tests: this fork's `picktest` T26 is T27, `reloadtest` R12 is R13.

### Changed in the campaign by the original

- Dead soldiers no longer stay ten minutes: `corpse_seconds` is 0 by default (Operation Guillotine could stall as long).
- `README-CAMPAIGN.md` is the original's new README.

### Left out

- `build/port/map_1210.json` again (on `main` only).
- `src/magposes/mp7_base.h`, `mp7rows::kExtMag`: nothing used them once the MP7 is the original's.

### Faults of the merge that no conflict showed

The tests found these; each would have been seen in play only.

- **Both sides added fields to `BeltGun` and the rows fill it by place**: the PKP's belt had no pieces, the M60E4's lid a wrong travel.
- **Both sides took the same spare shader constant** (`sharpen.y`): this fork's IRNV picture and the original's thermal one. The IRNV has `night.x` now.
- The Type 88's second belt draw and the LSAT's belt bones were missing from the depth pass.
- The 16 m reach of a vehicle's seat (#161) reached the campaign's gun seats too: `cockpitSeat` only.
- An item of a server's kit read from its file was never drawn: the original's hosting asks which device a draw was made on, and the file's had none.
- Together's M9 would have had the train pistol's sounds: both guns' shape is "m9" (`trainpistol::Clip`).
- The SCAR-H had lost its fitted hand on the charging handle (#72); the M145's and IRNV's sight rows are 13 and 14 now, not 10 and 11.

Found on the bench, by running the same scenarios on the build before the merge:

- **A headset the original draws off-centre (a Pimax, and the bench's simulated one) had no wrist map, magazine readout or world marks**: `wristdraw.cpp`
  refused such a picture. `wristview::Clip` takes the eye's window now (`views::OffCentre`).
- **The MP7's long magazine stayed in the gun** when its base was swung forward as it was drawn: the original follows the recorded fall of a dropped one.
  Together mode's comes straight on out (`mp7xrows::kTogether`, `mp7xtest` X6); the campaign's is the original's.

### Checked on the bench (our server, the simulated headset, 2026-12-27)

Pass: `pkpbelt` `type88belt` `lsatbelt` `m60belt` `870shells` `pistolmag` `m416mag` `longmags` `holsters` `magbutton` `grenade-pin` `wristmap` `worldmarks`
`saveditems`, and on Caspian Border `climbin` `jeepdrive` `seatswitch` `roofgun`. **Not settled**: `tankgrip` lost the keyboard to another window 3 s after sitting down (the
log's `Focus:` line), so what came after says nothing; it is to be run again, with `towgrip` `roofscreen` `heligun` `doorgun`. `longmags` right after `worldmarks` fails: that one leaves the gun on the sling.

### The original's checks that fail here

- `proneaimtest` C2 wants 95 % and gets 91 here, from the original's own sources too: asked for 90.
- `cabinmaketest` M1: this PC's copy of the game doesn't have the tank's inside as the mod knows it, so the campaign's tank can't have it made here. Skipped, saying so.
- 005CA480 (a physics body's setTransform) is another function in VU's client. Its hash check keeps the original's swap of a gun on the ground off there (`gamebuildtest` 9c).

## 2026-12-16: 0.1.17 to 0.1.24 (`main` f7c8188 -> a4343cb, 11 commits)

### EA's update of bf3.exe (2026-12-10) and VU's client

0.1.23's `src/gamebuild.h` names every address by the original build's (PE stamp 511C9356) and looks up the running build's own
(`gamebuild1210.h` for 6B073CB0). A build it doesn't know has every game read off.

- **VU's client is the original build.** Its memory (`build\vu_mem.exe`, a dump of the running client) has stamp 511C9356, checksum
  01FB8AD7, and its code is as the table has it at all 5 sites the mod judges by. Of the table's 247 byte checks, hashes and words
  there, none differs but under a hook's jump: VU's own at 00418290, 00525740, 00525780, 0094AB90 and 0041BE10 (their jumps go to
  607DC3D0-608677C0), the other nine the mod's (to 6A0D1D10-6A108AD0: the dump was taken with the mod in). 0041BE10's hash check
  (`pickparts.cpp`) fails there, as it did before this sync, and its feature stays off. So every address the together code uses stays as written. `gamebuildtest` 9b and 9c check it
  (SKIP without the dump).
- **But `vu.exe`'s own file has another stamp (62D9C6A3)**: the header becomes BF3's as the client loads the game. The original's
  check makes a stamp it doesn't know final at once, which would have switched every game read off had the mod been in before that.
  In together mode the stamp is waited for, up to 10 minutes (`gamebuild::Begin`'s `stampComes`, `gamebuildtest` 9a).
- The log says which: `bf3.exe build: bf3.exe 1.6.0.0 as the mod was made for it ... at 5 of 5 places`.
- The fork's own addresses (`remotepose.cpp`, `config.cpp`'s together view block, `framemem.cpp`'s together rows) are VU's and used in
  together mode only, so they need no row in `gamebuild1210.h`. **A new address used in the campaign too needs one** (a `gamebuild::Va`).

### Who does what, per mode

| What | Campaign | Together | Where |
|---|---|---|---|
| Knife in the hand, at the left ribs, its strike, empty hands, carried gear (0.1.17, 0.1.21) | the original's (`knifehand.h`, `knifehip.h`, `knifestrike.h`, `emptyhands.h`) | the fork's `itemrows.h` and `HangStep` (left chest, as BF4-VR) | `kCampaignKnife` |
| Grenades by hand | the original's `grenades.cpp` (writes the campaign's own server) | the fork's (`grenadehands.h`, `ThrowGrenade`, the server mod) | `kGrenadesByHand` |
| `weapon.txt` `knifehand`, `grenadehand` | the original's meaning | the fork's (on/off, turn, offset) | the reader in `skin.cpp` |
| The right B | knife and claymore slots; held 1.5 s the pause menu | a magazine's release or a grenade; held 0.7 s the view (the left X is the menu) | `input.cpp` |
| Guns the original added switched off ("870 1", "scarh 1", ... in `weapon.txt`) | as the original has them | off, whatever their word says, till each is tried on our server; `campaignguns 1` lets them in | `kCampaignGuns`, `KindOn` |
| Hit marker | hidden (the original's default) | kept | `skin.cpp` |
| Operation Swordbreaker's van knock | on | off | `kVanKnock` |
| The left glove like the right, the exit guard, your own hands as Dima | on | on | - |
| `sightsline`, `kobraline`, `rx01lens`, `suppressor` | off without their word | the same | the reader in `skin.cpp` |
| The weapon picks (Y held, the rifle and launcher picks) | the original's slot rules (`slotkeys.h`) | the same, the launcher pick being the scoreboard; not pressed on our server yet | `PickAsked` in `input.cpp` |

### Numbers that moved

- The fork's `freehands` round for the sidearm (`test 15`) is **`test 16`**; `test 15` is the original's Javelin.
- The M1911's rows went to the end of the tables the original appends to: `gunprofile::kNames` (29), `kGuns` in `skin.cpp`
  (`m1911rows::kSpreadRow` 26). The original's row numbers stay as it has them, so the next sync doesn't move them.
- `recoilguns.h`'s default rows follow the merged table (the merge had left them pointing at other guns without a conflict).
- `kNoSpreadGun` is 1100 (1002 is the original's Javelin now).
- Tests: the fork's `inputrulestest` 19 and 20 are 22 and 23; the original's grenade rows in `hosttest` are h25-h27 and w25-w28.

### Checked on the bench (our server, the client with this build, nobody in the headset)

```
LAUNCH: bf3.exe build: bf3.exe 1.6.0.0 as the mod was made for it (PE stamp 511C9356) (checksum 01FB8AD7; its code as the mod's table has it at 5 of 5 places, 0.0 s after the mod went in)
Hands: draws placed for the left eye 2482, the right eye 2482, eye not known 0 (first-person views a frame: 6)         [the M16A4 in hand]
Free hands: awake (the M16A4 in hand)
Chest: the Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade drawn at the right hand in the second: passes left 72, right 72, eye not known 0; kept: 4182/1920 colour
Shoulder: the Weapons/Gadgets/Defibrillator/Defibrillator drawn at both hands in the second: passes left 71, right 71, eye not known 0; kept: 5664/0 colour
```

Pictures of both eyes agree for the rifle and the two paddles. With the knife out, the blade shows below the hand and a piece of a third
glove, something orange in its palm, floats ahead of the arms: the build from before this sync shows the same two things (at another
place on the map), so it is not this merge's, and it is open.

### Left out

- `build/port/*` (the original's notes and map of the update's addresses) stays on `main` only: this fork's commit guard refuses
  anything under `build/`, and the guard was not loosened. `git show main:build/port/PORT_NOTES.md` reads them;
  `tools\gamebuildgen.py` needs `map_1210.json` from there.

### Open

- The campaign on the updated bf3.exe is not checked on this fork's build (the owner launches it: `HEADSET-CHECKS.md` row 81).
- The M1911's pinch on its seated magazine was fitted on the old, wider left glove; the left glove is drawn like the right now, so
  it should be fitted again (`leftliketest` lists it).
- The original's "your own hands as Dima" draws the Russian arms' mesh, the one Russian soldiers have in multiplayer: it may settle
  #33. Row 82.
- The switched-off guns can be tried one by one on our server with `campaignguns 1` (#71).

## For the next sync

1. `git fetch upstream`, `main` by `--ff-only`, a branch `sync/upstream-<date>` from `vu/main`, merge `main`.
2. **Compare every struct both sides added fields to**, above all those filled by place, and every spare shader constant.
   **A merge without a conflict is not a merge without a fault**: look at every table both sides append to (`kNames`, `kGuns`,
   `kRows` and `recoilguns::Default()`, `kRound`, the `kOptIn` and gun-kind numbers) and at every new feature that writes to the game
   or sends a key: it needs a line in `togetherpolicy.h`, or it runs on a server too.
3. `build/port/*` conflicts as "deleted by us": `git rm --cached` again.
4. Many tests read source text: a line both sides changed needs its test's string changed with it.
