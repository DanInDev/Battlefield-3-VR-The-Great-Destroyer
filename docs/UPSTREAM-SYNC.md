# Upstream syncs: what came in, and which side each mode follows

The original repository (criminalvictory, `main` here) is a campaign mod; this fork adds BF3 multiplayer through Venice Unleashed
(together mode). Where both did the same thing, the rule is: **the campaign as the original has it, together mode as this fork has
it.** The switch is `src/togetherpolicy.h` (`On(Feature)`), so one place says what runs where. This file holds the decisions of each
sync, newest first, and what the next one should know.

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
2. **A merge without a conflict is not a merge without a fault**: look at every table both sides append to (`kNames`, `kGuns`,
   `kRows` and `recoilguns::Default()`, `kRound`, the `kOptIn` and gun-kind numbers) and at every new feature that writes to the game
   or sends a key: it needs a line in `togetherpolicy.h`, or it runs on a server too.
3. `build/port/*` conflicts as "deleted by us": `git rm --cached` again.
4. Many tests read source text: a line both sides changed needs its test's string changed with it.
