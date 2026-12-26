# A gun's handles felt in the hands, the round they throw out, the one in the chamber, the empty trigger's tap

The owner, 2026-12-21: a quick vibration as a lever reaches its end and another as it's let go of; the click of an empty gun with a light tap in the hand; a
handle drawn on a loaded gun throws a bullet out of its side, wasted; a full magazine taken out always leaves that one bullet in the chamber.

`src/leverfeel.h` the rules (header only), `src/leverfeelrun.cpp` the game's side, `tools/leverfeeltest.cpp`. weapon.txt:

| Line | What |
|---|---|
| `leverbuzz 1 1.0` | the pulses and the trigger's tap; on without a line; the number after it their strength, 0.1-2. 0: the shotguns' own as they were, nothing else |
| `racklive 1` | the round thrown out, and the one in the chamber fired with the magazine out; on without a line. 0: as before |

## 1. The count

What fires is the mod's count less one: the round a gun keeps so that the game never reloads it by itself. With `racklive`, on a gun that keeps a round in its
chamber: 1 (that one) + 1 or 0 (the chamber's) + the magazine's.

- **The magazine out** leaves 2: the chamber's round fires, then the trigger clicks. Before, 1 stayed and nothing fired with the magazine out, so the round
  that was said to be in the chamber never could.
- **A fresh one in** on an empty chamber needs the handle, as ever; on a loaded chamber it is 30 + 1, 31 shots.
- **The handle at its real end** (within 3 percent of its travel, not the half way that chambers) on a loaded chamber: the count one less at once, the game's
  own with it, the spare ones as they were. Let go of, or eased home by the hand, the next is fed, either way only drawn at least half its way since it was last
  home (a quarter's pull, to look into the chamber, feeds none). Once a pull; short of the end nothing. A gun run dry has nothing to throw, so a reload that
  needs the pull wastes nothing.
- An empty magazine in a gun that catches its bolt back (the M416, the M16A4, the M4A1): the last round thrown out, the bolt stays back as after the last
  shot. No magazine in: it goes home on nothing, and then its release does nothing; the handle feeds the next. The MP7 alike: a fresh magazine chambers a
  round by itself only in one run dry with its magazine in.
- The M416, every held gun with its magazine by hand, the train pistol's slide (all three grips: it threw a round at the let-go before, now as it reaches its
  end) and the M1014's handle. The 870's double stroke has thrown its live shell out since it was built.
- Only the gun this frame's look at the counts had in the hands, and by its name the one drawn: nothing is taken in the frame a gun changes.
- After a checkpoint the game brings back the count as the mod wrote it, its hidden round in it. It used to get another each time (32, 33, 34 ...). It stops at a
  full magazine, the chamber's and the hidden one; a checkpoint can still give one round. Nor does its magazine grow: a count one or two over the gun's own is
  the mod's come back, by a checkpoint or as the gun is taken up again, and says nothing of how much a magazine holds (`GameMost`). A magazine more than two
  over what the table has is still learned from its count, and a checkpoint can still add to that one.
- The game's number on the screen stays one above what fires with the hidden round in, as before.
- The first magazine of a gun met with the game's own full count, 31, fires all 31: the one it keeps comes from the spare ones on top, as an open bolt's always
  has. So too after the game's own reload (X held) on a round still in the chamber. With none spare, 30. The train pistol's first still fires one less.

### Which guns fire from an open bolt

Nothing is in their chamber till the trigger is pulled: nothing thrown out, nothing kept. By the game's own data, each gun's `Ammo.MagazineCapacity`: the
magazine and one more for a gun the game chambers (31, 21, 26, 46, 16 ...), the box alone for the rest.

| | |
|---|---|
| Open bolt (100) | M249, M240B, PKP, Type 88, M60E4 |
| Closed bolt (N + 1) | everything else, the RPK-74M and the M27 IAR (46) with them |

The real guns are the same (the .44 Magnum, a revolver, has no hand reload here). A gun given its magazine by hand later is known by its own number.

## 2. The round as it flies

Its gun's own top cartridge (chamberround.h's rows, 15 guns), out of the port at the side the gun throws its cases, 1.5 m/s to the right, 0.8 up, a little back;
it falls and lies as the magazines do (loose.h, its real length and weight by caliber), with the game's own brass landing. Counted, lost and felt but not drawn: the UMP-45, the
MP7, the P90, the G3A3, the Saiga 12K, the M98B and the M9, whose meshes have no single cartridge in one stretch (the UMP-45's and the Saiga's are welded into one
piece; the MP7's two are apart, but each in two stretches of the draw and raked 14 degrees: two draws and a turn, not built). It is drawn with its gun's own draws, so it isn't seen while another
gun is in the hands, as a dropped magazine isn't.

`src/casings.cpp` (the mod's own spent cases) counts shots by the same falling count and doesn't ask `TakeThrown`. It isn't in the build: no CMakeLists line, nobody
calls it. Whoever puts it in must tell it, by `ammo::CountWrites` as recoilrun.cpp does: `TakeThrown` answers once, and effects.cpp has that answer.

## 3. The pulses

The controllers have one motor each and a new pulse ends the one before, so a frame sends one a hand, the strongest. By the gun's weight empty (gunbodies.h):
the M9 0.6, a rifle of 3.4 kg 1, the PKP 1.24.

| When | The hand on it | The gun's hand |
|---|---|---|
| At its real end | 0.70, 25 ms | 0.35, 20 ms |
| Let go of | 0.35, 15 ms | |
| Home by its spring, as drawn | | 0.80, 25 to 45 ms |
| Home, its bolt still caught back | | 0.32, 18 ms |
| Eased home by the hand | | 0.12, 15 ms |
| A bolt's release slapped or pressed (M416, M16A4, M4A1) | 0.45, 20 ms | the slam |
| The M1014's release, the M320's latch | 0.45, 20 ms | |
| A lid at the top; shut | 0.50, 25 ms | shut: 0.60, 30 ms |
| The 870's fore-end back; home | 0.60, 30 ms | 0.35, 25 ms; 0.65, 35 ms |
| The M320's barrel at its stop; shut, the SMAW's rocket locked | 0.45, 20 ms | 0.35, 20 ms; 0.65, 35 ms |
| **An empty trigger** (not by weight) | | **0.28, 18 ms** |

- The end is told again only once the handle has been back inside 60 percent of its way.
- Never over recoil's own pulse still running in that hand, never to a controller not seen, never in a scene, a fight, a seat or a pause: said in the log.
- The sound with the pulse (`src/handlesound.h`). A handle's clip is a stretch of the game's own reload with one loud hit in it, 48 to 240 ms in for a lever,
  24 to 178 for a bolt. It used to start at 2 cm of the pull and at the let-go, its hit wherever that fell. Now it's cut in two at the hit: what's before it as the
  handle starts back, the hit at the handle's stop, with the pulse; and let go of, the bolt's hit as the handle is home, 60 ms on, with the slam. A pull that
  stops short has no stop to hear. The M416 and every gun with its magazine by hand. As they were: the pistol's slide and the M1014's handle (their hits within 30
  ms of home already), the 870's, a slapped release, the soft clack of a short pull. `leverbuzz 0`: every clip whole, at the times it had.
- The tap: over the 0.12 of a handle eased home and longer than it, two thirds of the lightest gun's stop, two fifths of a rifle's, under a shot's least of 0.67.
  With every dry click, once a pull, either hand; the tube shotguns click at every pull with nothing in the chamber, shells up the tube or none (before: once a
  cocked hammer). Not with the action off home, nor the 870 with a fired hull not pumped out and shells up its tube.
- No mounted gun's handle is drawn by a hand in this mod, and no bolt is turned by one yet: nothing there.

Every event is one line in the log with its place, hands and numbers; "Controllers: buzz pulses in the last 1.0 s" counts what was asked for and sent.

## 4. Not proven

Everything here is offline: `tools/leverfeeltest.cpp` (every handle's travel at three frame rates, every hand-reloaded gun's chamber, 200,000 random steps, ten
checkpoints, the clips cut at their hits), `tools/reloadtest.cpp` r12 (the M416's bolt). In the game: that the game fires the one round with its magazine out; the
thrown round's look; the cut clips by ear; how it all feels.
