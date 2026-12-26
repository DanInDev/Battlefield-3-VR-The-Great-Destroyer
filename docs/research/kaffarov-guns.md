# Kaffarov: the light button, a script's kit, its sights, the last run

From the game's files and the mod's code alone (2026-12-21). **Nothing here has run in the game.** Every part is off without its line in `weapon.txt`:

| Word | What it does | Where |
| --- | --- | --- |
| `lightbutton 1` | the free hand's trigger at the held gun's light or laser sends the game's own key for them | `src/lightbutton.h`, `src/lighthands.inl` |
| `lightbutton 2` | that, and a quick tap of the front hand's trigger wherever it holds the gun | the same |
| `lightclick 0` | the press without the mod's own click (with `lightbutton` on the mod plays it) | the same |
| `lightbuttontest N` | N presses, 1.5 s apart, with nobody in the headset (`standin 1`) | the same |
| `kitshoulders 1` | a script's kit onto the shoulders, the gun it hands over in the hand at once | `src/kitshoulders.h`, `src/holster.h` |
| `rx01guns 1` | the RX01's glass and dot on the SCAR-H and the M27 IAR | `src/moresights.h` |
| `m145sight 1` | the M145 as a scope with its cross | the same |
| `irnvsight 1` | the IRNV on dropped guns; on without it too while `thermal` is, as it is with no line | the same |
| `sprintlatch 1` | one click of the left stick keeps the sprint till the stick eases back | `src/sprintlatch.h` |
| `sprintlatchtest N` | the left stick forward for N s with one 0.1 s click, with nobody in the headset (`standin 1`) | the same |
| `fightguard 1` | the wrong quick-time keys held back between a fist fight's prompts too | `src/fightgap.h` |

## The light and laser button

**Why there is one.** The case's kit has a light on both guns and a laser on both; the basement is dark and the game says "TOGGLE FLASHLIGHT" with the letter T.
The mod sent T from nowhere. `ConceptToggleWeaponLight` is the game's action (default key T, 0x14); the player's own key for it is read as every other's
is (`src/keybind.h`).

**The controls already taken**, on every controller there is (Quest 3 and 2, Index, Steam Frame): A the magazine's catch, B its hold the pause menu and
its tap the fire mode, X the reload, Y use and the weapon change, the right stick's click the jump and the left's the sprint, both sticks, both grips
(gun, front, magazine, handle, doors, ladders, holsters, the scripted moments' keys), the trigger of the hand on the pistol grip.

**What is free:** the trigger of a hand that holds nothing, but for one use of it: beside the gun it takes the gun's own handle or magazine, as the grip
does (next paragraph). So: the free hand reaches the light where it sits on the gun, its grip open, and pulls its
trigger, as one presses a real one's cap. Within 11 cm of the module's box, either hand, whichever holds the gun. A pull that comes with a closing grip is
a hand taking hold of the gun: 120 ms are waited for that. A pull 11 to 30 cm off does nothing and is said in the log, to tune by.

**Whose a pull is.** `src/handmag.h` lets a free hand's trigger take the bolt handle (within 12 cm), the seated magazine (9), a belt (9) and a lid (11);
the M1014's handle too (7). Those reaches cross the light's. The share of the light's reach the gun's own parts had, and have now (`lightbuttontest` L3, a hand
turned as over the handle): AKS-74u 29 and 19 %, G36C 26 and 12, P90 24 and 14, G3A3 19 and 10, AS Val 19 and 14, AEK-971, UMP-45, Saiga 12K, F2000, AK-74M and
AN-94 16 to 18 and 10 to 13, SG 553 13 and 9, RPK-74M and PKP 4 to 6 and 3 to 4, MP7 and M249 none. So a pull belongs to the nearer of the two, decided as it
passes 0.40 and kept till it is let go: the light's only when its box is 2 cm nearer than the gun's own part. Where each gun's own fitted hand lies on its handle, the handle wins: 64 hands on 17
guns, the G36C's both swung out with its handle and with it still folded. At each module's front end the light wins, on the same guns. The other gets no pull at all, so one pull never does both. The grip takes the handle and the magazine as ever, and with `lightbutton 0` nothing of this runs.

**Where the modules are.** Four meshes hang on the game's guns: `Flashlight_1p` (2058/0), the pistols' tactical light (1161/0), the pointer (2940/0), the
pistols' laser (1158/0). Their sockets are in each gun's blueprint, all on `Wep_Root`, the bone the mod holds a gun by. `lightbuttontest` stands each
module on its gun: its foot is within 5.7 mm of the gun's surface on all 25 guns with a shape, and all 11 campaign lasers' beams (`src/laserrows.h`, read
from the game) start inside the module placed here.

**The click.** With `lightbutton` on the mod plays the game's own switch by the hand that pressed (`lightswitch`, 0.19 s, the game's wave whole, cut by
`tools/gamesounds.cpp`). Every gun's own sound graph has that switch too (`handling` slot 5), so the game may click by itself on its key: if two are heard,
`lightclick 0`, and that becomes the default.

**The 870 MCS** has the light its carriers drop with it (the game's `AI_Torch`), whose socket says it isn't hidden by the light key (`docs/research/r870.md`):
the key may turn the laser alone there, or nothing. The key is sent all the same till someone has looked.

**One key for both.** The game has one action, for light and laser together. What it does on a gun with both (Kaffarov's AEK-971 and Saiga 12K) is the
game's: not known from the files.

## A script's kit

What the files say this level gives, and what `kitshoulders 1` makes of it (`tools/kitshoulderstest.cpp`, one row each):

| When | The game | In the hand | Right shoulder | Left shoulder |
| --- | --- | --- | --- | --- |
| before the jump | PP-2000, forced | PP-2000 | the PP-2000's | free |
| the case | AEK-971 in slot 0, Saiga 12K in slot 1 | AEK-971 | the AEK-971's | the Saiga 12K |
| the car, 123.4 to 126.3 s | MP-443 in slot 9, then the AEK-971 again | the same | kept | kept |
| the pool house | M82A3 in slot 0, the AEK-971 gone | M82A3 | the M82A3's | the Saiga 12K |
| the pool | nothing | empty | none | none |
| Blackburn | M416 | M416 | the M416's | none |

- "In the hand" is the hand the player last held a gun by its pistol grip with (`holster.h`'s `KitSide`), the right till he has held one; the other if that
  one is untracked or full and the other is free. So a left-handed player gets the script's gun in his left.
- A gun put away as the script comes: the new one is in the hand all the same.
- A gun the player hung on the other shoulder stays there; the kit's takes the free one. Never two guns on one shoulder: with none free the new gun has
  none, and is in the hand.
- A gun the *game* gives back (after the roof gun's AT4) goes to its shoulder as before, never into a hand by itself.
- The other missions' swaps are rows too (M1 to M9). 4166 random gifts, switches and put-aways: always in the hand, never two on a shoulder.
- Without the word: the new gun is in the hand and on no shoulder, till a hand puts it on one. With it put away by the game's switch it is nowhere.

## The sights

**How each number was worked out.** The glass, the body and the marks are the sights' own meshes (`src/moresightmodels.h`, written by
`tools/moresights.py` from `gamesounds --mesh` dumps). The zoomed eye behind the marks is a sum (`tools/zoomeye.h`): the gun's own zoomed eye, moved by the
two offsets its blueprint gives for the sight; it had ten known sights right to 0.6 mm. The marks' slopes come from the zoom's field of view and the sight's
`ZoomRenderFov`, the way the baked rows of `src/rx01.h` do it.

| Sight | On | Zoomed eye behind it | In the mod |
| --- | --- | --- | --- |
| RX01 | SCAR-H | 36.0 cm | a window at 1x, its dot 4.49 mrad; the line 0.05 degrees up |
| RX01 | M27 IAR | 46.3 cm | the same, 3.50 mrad; 0.77 degrees up |
| M145 | USAS-12, RPK-74M, G3A3 | 23.8 to 24.7 cm, one row (2.9 % off at most) | a scope with a picture of its own at 2.95x (55 to 20 degrees), 14.2 mm eyepiece, its black cross and figures |
| IRNV | DAO-12, USAS-12, RPK-74M; any other but the three below | 21.9, 40.9, 69.1 cm | a closed tube with a screen: its own picture at the game's 1.43x (55 to 40 degrees), 12.4 mm, a red dot |

- **The IRNV has a picture although it hardly magnifies.** The rule is a picture for magnified scopes and a plain window for the rest. The IRNV is a closed
  tube whose back is a screen: a window through it would show the inside of a box round a square hole. The Javelin's sight, at the same 1.43, is done so too.
- **Never on the M40A5 and the M82A3.** The two carry the same mesh as a scope of 8.5x with a thermal picture: rows of their own, the guns' lanes'.
- **Never on the M60E4 and the Type 88 either:** the belt fed guns' lane has their M145 and the Type 88's IRNV in its own table (`src/beltsights.h`), under
  those guns' own words. Two rows of one sight on one gun would take each other's draws, so the rows here leave both guns to it (`kM145NotOn`, `kIrnvNotOn`).
- **The IRNV's night picture** is `thermal` (docs/research/thermal.md; on with no line), which goes by the sight's body and puts this row on by itself; without it the world as it is.
- **Its dot's red is a guess:** the shader is the RX01's dot's, and the RX01's is red.
- **The M145 can only be seen on a gun the mod holds:** the RPK-74M's drops today.
- An RX01 row for either gun in `src/rx01.h` (the guns' lanes) goes before the one here.

## The last run

From where the 8.0 s start to the helicopter's zone is about 31 m in a straight line: 3.9 m/s at least. The mod holds the game's sprint key only while the
left stick is held in, so a thumb that slips under the push walks. `sprintlatch 1`: a click with the stick forward past half (the game's own bound for a
sprint) keeps the key down till the stick has been under half for 0.15 s, a trigger is pulled, or the player crouches, sits or is taken by a scene. A
second click changes nothing, so holding the button in all the way works as it always did.

Everything let go of (another window in front, the headset off, the game not in front) ends it too, so no run waits for the player to come back.

`sprintlatchtest N` makes the run with nobody in the headset: the stick all the way forward for N seconds (30 at most) and its button in for 0.1 s, 0.3 s
into it, through the same rule and the same senders. With `sprintlatch 0` it shows the walk that one click gave before.

What else could lose it, by the code: nothing of the mod's. No hand on a wall, door or gun lets the sprint's key go; only the other window in front does
(`ReleaseAll`), and a crouch by the head (Left Ctrl).

## The fights

The guard (`src/qtefight.h`, `GuardKey`) holds back every quick-time key but the awaited one **from the frame the prompt is read open**, not from the
scene's start. Between prompts all twelve of the fight's gates are shut and a press goes nowhere. What is left is a key that goes down in the frame or two
before the mod reads the prompt open: the game takes it at its next tick, with the prompt up, and a one-press fight is lost. With the fight's prefab
simulated (`tools/qtetest.cpp` 25f), a 0.1 s pull of the wrong trigger within 70 ms of the opening loses some of the runs.

`fightguard 1` (`src/fightgap.h`) closes it: the same six keys are held back between a running fight's prompts too, from the frame its triggers are live
and its fail gate reads open. A key another trigger awaits goes; a release always goes; a key held back and still held as a prompt that awaits that very key
opens is pressed then, so a trigger pulled a little early answers. Never outside a scripted moment or a fight's own run, never after the fight is won or lost,
never more than a minute without a prompt. In 25f's runs none is lost with it.

## Left for the game

- **The foregrip on the AEK-971 and the SCAR-H.** `src/foregrips.h` has rows for the SG 553, the G36C and the AK-74M alone: on others the glove is drawn round
  the post while the hand is asked for at the bare fore-end, 4 to 8 cm off. A row needs the foregrip's place on the gun, which the first-person animation
  sets (bone 17) and no file of ours has right (the blueprints' is 2 to 6 cm off). On the three known guns the palm stands at x 0.040, y -0.047 and 0.80 m
  ahead of the foregrip's bone, to 4 mm: one recording with it on gives the row.
- **The Saiga 12K's two magazines** (its light and its laser each bring one, in one place): both are moved alike by the code; only a film shows.
- **The gun learner** (`src/gunlearn.cpp`) isn't wired in: with the fifteen new guns' rows every gun this level can give has one, so it would have nothing to do here.

## When this meets the other lanes

- **The prompts' words** (`src/controlwords.h`, another lane's; not on this branch) have the light's key as "on no control", so the basement's "TOGGLE
  FLASHLIGHT" would say NOT IN VR with the button on, or not be shown at all (tips once each: a tip that asks only for a key on no control is left out, and
  these lines bring this one back by themselves). Four lines there: `struct Has` gets `bool light = false;  // lightbutton on`; `OnAction`, before its
  last `return c;`: `if (action == kWeaponLight && p == Place::kFoot && has.light) return kFreeTrigger;`; in `controlwords.cpp`, `HasNow` a third bit
  (`(v & 4) != 0`) and `OnFrame`'s `g_has.store(...)` the same bit from `lightbutton::Mode() > 0`; and one test row, both ways. `kFreeTrigger` is a control
  of its own, its word something like "FREE HAND TRIGGER": plain `kTrigger` says the gun's trigger, and a player who reads that at the light fires.
- `keybindtest` 1b: the settings file in the test has the fire mode's lines on the joined branch and none for the light: 17 from the file, 6 the game's own.
- `kHeldSights` and its names end in the M145 and the IRNV here; a row another lane adds goes before or after them, the names in the same order.
- The thermal lane's `thermalview::Mark` and this branch's `zoomLens.magnified` line stand side by side in `DrawHeldPart`: both stay. Its `irnvsight.h` leaves the
  row on dropped guns to others: this is that row, with each gun's own dot from the game's mesh in place of its round one.
- A light's or a laser's place for a gun not here yet: one line in `src/lightbutton.h`'s table, from its blueprint's sockets.
