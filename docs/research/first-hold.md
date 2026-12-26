# The hands on a gun from its first picture, the first time in a start too (`firstrest`)

On for everyone without a line; weapon.txt `firstrest 0` puts everything back as it was. Read live. `src/firstrest.h` (pure), `src/firstrestrun.h` (the file, its threads), `src/firstrestrig.inl` (skin.cpp's part of it, in a file of its own),
`src/firstholds.inc` (the set that comes with the mod), hooks in `src/skin.cpp`; `tools/firstholds.py` makes the set, `tools/firstresttest.cpp` tries all of it without the game.
**Tried offline only: not seen in the running game yet** (what to look at: the end of this page).

## What was wrong

Every gun but the M416 is held by where the game's own arms rest on it (`RigSet`, skin.cpp: each bone of the hands on the gun's frame). That was learnt anew in every start: till the game's
hands had come up to the gun the first time, the player's gloves weren't on it (an open hand or a fist under the grip), then they slid on. The second draw of the same gun was right from its first picture.
In the last 160 kept logs: 342 first draws in 108 logs; the gloves on the gun after 0.4 s in the middle case, 1.2 s in one of ten, over 100 s in a few; the rest
itself kept after 2.2 s (one of ten: 4.0 s).

## What happens now, at a gun's first draw in a start

1. the hold learnt **on these arms** in an earlier start (the file); else
2. the mod's own for that gun; else
3. a guess: the nearest known gun's fingers, each hand put where the gun's row has the game's palm (a pistol: none, as before).

It's put in as the rest, so the first draw goes the way every later one always went. When the game's own arms have rested on the gun for 0.7 s, theirs is the rest, exactly as before; the
hands go there in 0.2 s if any point of them is over half a millimetre off, and it's kept for the next start.
The rest is taken again every 1.5 s, as before, but the file is written again only when a point of the hands is over a centimetre off the hold kept, or a magazine's seat is new or 3 mm off: the game's idle breathes
1 to 7 mm. A rest with the sights up (the game's field of view under its 55 degrees) isn't kept: the G3A3's hands lie 27 and 36 mm off then.

**A foregrip** (foregrips.h) is a draw of its own, after the gun's first and before the gloves' colour. Seen, the hold with one is taken in that same picture; a hold learnt with one on a gun that has
none goes over to the one without in 0.2 s, after two pictures. One learnt with a foregrip as it is now goes first, then the mod's own as it is now, then one learnt the other way (4 to 8 cm off for the left hand).

**`firstrest 0` with a gun in hand**: the hold given stays till the game's hands are next at rest, wherever that is, then theirs is taken, as before.

A hold is taken (from the file, and into it) only if both palms are where that gun's row has them: 3 cm for the right, 9 for the left, 30 for a gun whose row is only a stand-in.
So a rest learnt 2 m off the gun (it happens: the M1014's in one log) or another gun's under the same index count never comes back in the next start.

In the same way a hold given isn't left for the game's hands standing still somewhere else (a scene's end: the AS Val's of 2026-12-22 01:52, "still on it for 300 ms ... away from
where they rest on it", a fist beside the grip): it stays till they rest where the row has them.

**Arms.** All first-person arms are of one skeleton (dima-arms.md, barehold.h), so a hold is 52 bones on the gun's frame, whoever's arms. Measured: the palms of the AKS-74u and others
are the same to 1 mm in the logs of different levels; the PKP's hold on Dima's arms against the Marines' 2.8 mm at the worst point; two reloads of one gun 1 to 4.6 mm. That's why the mod's own set
serves every level's arms. A hold LEARNT on others' arms is all the same never used: the file keeps each gun for each of the three (the Marines', Dima's, Blackburn's bare ones).
Whose arms they are is known at the arms' first draw on the gun; the few draws before it have the mod's own. The same within a start: a rest seen on Dima's arms isn't the Marines' after a level's change;
theirs is asked for as at a first draw. Only where neither the file nor the mod's set has one (the Javelin, the M98B, the SMAW) the one seen in this start stays: it is the game's own, and better than a guess.
A rest also has the bones of the arms' draws not seen on the gun yet (Dima's have three of the Marines' six), so no pass of the new arms follows the game's raise while another is on the rest.

**The M416** has code of its own (its hold "learned" after a second of the game's hands at rest: 70 times in 66 logs, 1 s and more each; till then the gloves followed the game's raise). It's given
the mod's own at its first draw as well (`GiveFirstRifle`). If the game is seen to hold it otherwise for a second (another front), the game's hold is learnt as before. Nothing of it goes into the file.

## The file

`build\firstrest.bin` beside the DLL, or `%LOCALAPPDATA%\BF3 VR\firstrest.bin` where that can't be written. Head: `BF3VRFR`, version 1, bytes an entry, how many, a sum over all that follows.
An entry (2704 bytes): the gun, whose arms, a foregrip or not, the 52 bones, up to four magazine seats. 96 at most (260 KB): the one longest not held goes.
Read once at the start and written after a change, both on threads of their own; written whole beside it and renamed into place. Empty, cut, one bit wrong, another
version, another file: not used, said once, written anew. There but not to be opened (a virus scanner has it: tried for 2 s): left alone in that start, nothing written over it.
Nothing is written before it has been read. Deleting it is a new player's first start.

## The set that comes with the mod

    python tools/firstholds.py "<build/survey>" [firstrest_<level>.bin ...] > src/firstholds.inc        (and --compare: how far apart two recordings of one gun are)

A `firstrest.bin` from a game sitting gives the guns no recording has; with `--compare` it says how far each hold in it, and whose arms it's from, is from the recording's.

From the recordings of the guns' own reloads: one whole picture of the game's with both palms at rest, the one nearest all the others; nothing averaged.

**Covered (31 holds, 28 guns), on every level's arms:** M416 (hand on the handguard), RPK, AN-94, AEK-971, AK-74M (and with a foregrip), G3A3, KH2002, M16A4, M4A1, M240, Stinger, AKS-74u, UMP-45, M1014,
Mk11, M249, PKP, AT4, Saiga 12K, 870 MCS, SCAR-H, the M320 alone, AS Val, F2000, SG 553 (and with a foregrip), MP7, G36C (and with a foregrip), P90.

**Not covered:**
| what | why | till then |
|---|---|---|
| Javelin (22698), M98B (17274) | no recording with gloves | a guess at the first draw ever; learnt, then known from the file |
| SMAW | no recording; its frame is told by its tube's rear, seen only with it | nothing at the first draw ever, as before; then the file |
| the train's M9 (11970) | no recording | as before at the first draw ever; then the file |
| the AN-94's foregrip (left palm 4 cm to the side in some logs) | not in foregrips.h | its left hand starts on the hold without one, then goes over in 0.2 s |
| a hold on Dima's or the bare arms of its own | the recordings are mostly the Marines' gloves | the same hold (above: 3 mm at the worst measured) |
To cover the Javelin, the M98B and the M9: hold the gun 4 s in the game, close it, and give tools/firstholds.py the `firstrest.bin`. The SMAW stays the file's: its frame needs its tube's rear too.
A gun with no row in kHeldKinds isn't held by the mod at all (the game draws it), so there's nothing to give it.

## What else is learnt only the first time (the last 250 kept logs, or as said)

| what | where | how long, how often | now |
|---|---|---|---|
| where the game's arms rest on a gun (the gloves' hold) | skin.cpp `TakeFrameOfRig`, rigsettle.h | 0.4 s till the gloves are on it in the middle case, 1.2 s in one of ten; the rest kept after 2.2 s; 342 first draws in 108 of 160 logs | cured: the file, the mod's own set, a guess |
| the left hand not drawn till it comes to the gun | `RigLeftAway` | 16 in 8 logs | cured with it |
| the M416's hold | `HoldIsNormal`, `g_holdSettled` | a second at rest at least; 70 in 66 of 388 logs, none in the last 250 | cured: the mod's own set |
| the right hand's hold for a left glove on the pistol grip | hands.cpp, `RigRestRight` | 479 in 191 logs learnt; 11 times in 10 logs a left glove had to stay free till then | cured with the first row |
| the 870's shells by hand wait for its palms | ammo.cpp | 6 in 5 logs | cured with the first row (its palms known) |
| the palms of a gun whose row has none measured (`palmsLearned`: Javelin, M98B, the M320 alone) | heldpalms.h, `s_learnedRest` | till its first rest, some 2 s | cured by the file; the M320's by the set too |
| a magazine's seat on a gun | seatrest.h, `g_heldSeats` | taken 0.5 s after the draw (one of ten: 1.0 s; the longest 13.9): 1182 seats in 109 of 160 logs; a magazine in the hand not drawn for it: 2 in 1 log | cured by the file, from the second start on. Not in the mod's own set yet, so not in the first start ever. Proposal: tools/firstholds.py to take them from the same pictures |
| the SMAW's frame (its tube's rear) | `g_launcherRear` | 5 in 5 logs | cured by the file, from the second start on |
| the game's left hand on the launcher under the M416 | `build\m320grip.bin` | read in 21 logs, learnt in none | already in a file of its own |
| bare hands' hold on the pistol | `PistolLearning`, `g_barePistolHand` | not looked for in its first second in hand, then the first good pair; 10 lines in 5 logs, the fitted hold after 5 s in none | as before. Proposal: `g_barePistolHand` and `g_barePistolLeft` into the same file, as an entry of the pistol's; needs the pistol's level in the game to try |
| the pistol's magazine seat | `g_havePistolSeat` | 5 in 5 logs, 0.00 mm from the recordings' it has till then | nothing to cure |
| the M416's magazine's seat | `g_magSeat` | every frame it's drawn, from its first | nothing to cure |
| the grenade in the hand, a run's first | m67prime.h | made ready before it 55 times in 29 logs, taken before that never | already cured (`grenadewarm`) |
| a gun's parts drawn apart (irons, rails, bipods) told by the gun drawn with them | skin.cpp's part tables | its first draw | nothing to cure |

## Tried

`firstresttest`: skin.cpp's own steps (firstrestrig.inl as it is) through a start, a level's change to other arms, a gun only the file knows, foregrips, the word off with a gun in hand and the sights up;
and through every picture of the AS Val's and the Mk11's recordings (their rest, their reload, their rest): with it the hands drawn are on the grips in every picture and the file is written once.
RigFor, PlaceOnRig and TakeFrameOfRig themselves are skin.cpp's and stand in small in the test. Also: the file bit for bit, every damaged form, others' arms, another gun under the same number, a full table, a foregrip, two starts through real files, the word off, the guess, the way
onto the learnt hold without a step, the time a draw spends, the wiring. The first draw of the AS Val and the Mk11 is simulated: the recording's own hands, brought up from 40 cm below in the time
the logs give (0.45 and 0.57 s); its counts of late pictures are the simulation's, not the game's.

## In the game

The steps are in the lane's questions file. What passes: with the file deleted, and again in the next start, a gun's right hand is round its grip and its left on its front from the
first picture the gun is in, and nothing slides after. The log: `First hold: 15012: its hands known from its first picture (with the mod; ...)`, then after about a second
`First hold: 15012: the game's own hands at rest on it (...): kept for the next start (N mm from the hold given ...)`; in the next start `First hold: N holds read from ...` and `(learnt here before; ...)`.
