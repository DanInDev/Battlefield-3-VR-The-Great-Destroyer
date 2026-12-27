# Small gun details: magazines keep their rounds, the chamber check, the fire selector

Built 2026-12-21, every one **off** till it has been tried in the headset. The plan was written on paper on 2026-11-13; this is that plan as it stands in
today's code. weapon.txt words (each alone on a line, `0` or no line is as before):

| Word | What it does |
|---|---|
| `magrounds 1` | A magazine keeps its own rounds: a half one stays half. |
| `chambercheck 1` | The charging handle eased back shows the round in the chamber; let go, it goes forward again with it. |
| `fireselect 1` | **B tapped** (right controller) changes the gun's fire mode, by the game's own key. |

Code: `src/magrounds.h`, `src/chamberround.h`, `src/fireselect.h` (rules without the game), `src/gundetail.cpp` (the words, what the drawing is told), small
calls in ammo.cpp, hands.cpp, skin.cpp and input.cpp. Test: `tools/gundetailtest.cpp`. Each default is one constant, `kOnByDefault`, in its header.

## 1. Magazines keep their rounds

The game has two numbers for a gun: the rounds loaded and the spare ones. They stay the truth. A magazine out of the gun has its rounds in the **spare**
count, as before this word, so a death, a checkpoint, a save or a change of gun with one in the hand loses nothing and adds nothing. The mod only
remembers how that spare count is made up.

| What the hand does | Before | `magrounds 1` |
|---|---|---|
| Pulls a half magazine out, pushes it back | full again | the same half |
| Takes one at the belly | as full as the spare rounds make it | a full one while there is one; else the fullest part-used one, or what's left over |
| Puts a part-used one back at the belly | its rounds loose again | kept as it is (8 at most), taken last |
| Lets it fall, knocks it out with a fresh one, drops it by the button | its rounds loose again | the same: loose again |
| The magazine of a gun run dry | drawn with rounds at its top | drawn empty, in the hand and on the ground |

- The round a gun keeps with its magazine out is the gun's, never the magazine's.
- Forgotten (their rounds loose, so the belly makes full ones again): a new life or a checkpoint, the game's own reload, a gun swapped or taken up again,
  spare rounds given by a crate or a script (or god mode's 300). Rounds taken away by the game: the emptiest go till the rest fit.
- Loaded + spare never changes but by a shot: 200,000 random steps in the test.
- Not touched: the train pistol (its magazine only ever falls out, so none comes back part used), the shotguns' shells, the launchers.
- Loading a magazine with a round in the chamber gives 30 + 1, all of them to fire since `racklive` (levers.md). Nothing more is ever written than today.

**The owner's to decide:** the text he agreed to on 2026-11-05 said of a magazine left on the floor "they're gone". Built so that nothing is lost, as the
total was to stay the game's own. Losing them would be one line (the spare count less those rounds at the let-go).

## 2. The chamber check

- The handle 5 mm back or more: a cartridge at the port, drawn back with the handle, gone home with it. With the chamber empty (run dry, the bolt locked
  back) none. One line in the log as the handle goes home.
- This word touches no count. Drawn all the way to its end, a loaded gun's handle throws the round out, lost: `racklive`, levers.md.
- The cartridge is the gun's own. The two rounds at a magazine's top are a draw of their own of 312 indices, two runs (126 the lower, 186 the upper), in the
  colour pass and in the depth pass. The upper one's run is drawn once more, alone, at the port. The AEK-971's is 318, its upper one first.
- **15 guns have a round of their own**, each held to its mesh by the test: M416, M16A4, M4A1, Mk11, AN-94, AK-74M, AKS-74u, RPK-74M, AEK-971, KH2002,
  AS Val, SCAR-H, SG 553, G36C and F2000. Not the G3A3, the P90, the M249, the M240 and the PKP (no rounds draw of their own), nor the UMP-45 and the MP7
  (theirs is one piece, no single cartridge in it): there the log line alone.
- **It lies on the bore's line**, 33 mm in front of the port's middle (45 on the SCAR-H and the AKS-74u). The bore is the middle of the barrel's front end
  in each gun's mesh, 2026-12-22. The first build had it at the port's own height, 4 to 28 mm off that line.
- **Only seven ports are holes in the game's mesh.** On the others the shut bolt or the cover is part of the body, across the port, and doesn't move with
  the handle. Counted by rays through the depth pass's triangles, the handle and the round 10, 20, 30 and 45 mm back, seen level from the right (1), from
  the right and a little above (2) and from well above (3), how much of the round's near side is seen:

| Gun | (1) | (2) | (3) | Drawn |
|---|---|---|---|---|
| M416 | 96 to 100% | 96 to 100% | 38% | yes |
| Mk11 | 66 to 78% | 91 to 100% | 27% | yes |
| G36C | 96 to 100% | 88 to 92% | 0 | yes |
| AS Val | 16% | 70 to 73% | 73 to 100% | yes |
| KH2002 (4 mm toward the port) | 79 to 100% | 59 to 68% | 0 | yes |
| SCAR-H (4 mm toward the port) | 25 to 85% | 8 to 41% | 0 | yes |
| AKS-74u | 0 | 0 | 36 to 70% | yes |
| AK-74M | 0 | 9% | 0 to 17% | no |
| M16A4, M4A1, AN-94, RPK-74M, AEK-971, SG 553, F2000 | 0 | 0 | 0 | no |

- On those eight the log line says "not drawn: the game's own mesh has this port shut". A round moved out to where it would be seen would lie on the
  outside of a shut bolt. Showing it there needs an opened port (the body's own triangles over it left out), a piece of work of its own per gun.
- **Nobody has looked at it in the game yet.** `chamberplace X Y Z` moves it (mm: left, up, forward), and shows it on the eight as well;
  `chambertest N` holds a held gun's handle N mm back for a film (the M416: `pull N`). What is right goes into the row.

## 3. The fire selector: B, tapped

Every control in use, right hand and left, on Quest: A the magazine, B held 1.5 s the pause menu, the right stick's click the jump, its flicks the stance,
X/Y the left hand's, both grips and triggers the hands'. Left free on every controller: **B, tapped**.

- Let go within half a second: one press of the game's fire-mode key (V, or the player's own key for it, read from the game's settings as every key is).
  Held 0.7 s or 1.5 s it is the claymore's or the pause menu's, never this.
- `slotkeys 1` (off by default) already has B's tap for the knife: it keeps it, and the log says so at the tap.
- It works for a gun in a hand (the first two slots), not put away nor on the ground, not in a scripted moment, a quick-time event, a fist fight or a gun's
  seat. A gun with one mode only (Mk11, SVD, the machine guns, the pistols): nothing is sent, and the log says why.
- The game changes its own mode, shows it and plays its click. The mod keeps nothing of it.
- With the gun in the left hand it is the right hand's B all the same.
- The Vive wands and Windows Mixed Reality controllers have no B: no selector there.

Modes, from the game's data (weapons-catalog.md, 4.10): auto and single on most; 2-round burst, auto and single on the AN-94; auto, single and 3-round burst
on the AEK-971; 3-round burst and single on the KH2002.

## 4. Not built

- A full draw of the handle on a loaded gun throwing its round out, lost: built 2026-12-21 on the owner's word (levers.md).
- Taking up a magazine that lies on the ground; 31 rounds with a full magazine on a loaded chamber as the game itself counts them.
- The stock to the shoulder, and use by reaching (doors open by a free hand's grip already: door-click.md).

## 5. Seen in the game (2026-12-21, Comrades' garage, the AS Val, a pretend headset, nobody in it)

- **The fire mode works**: each press of V changed it (7, 1, 7, 1, 7 rounds a pull of 0.42 s), the HUD's sign with it, kept over a change of gun and back.
- **A half magazine out**: 8 rounds back to the spare ones, 1 left in the chamber, the hand's magazine known to have 8; let go of, they were loose at the
  belly again (576 spare); none lost.
- **The handle eased back**: 20 mm and home, 21 loaded before and after, the log's line said. The picture didn't show the port.
- In the stand-in an empty magazine wasn't drawn in the hand while the game did its own reload: its hidden last round had been fired by the mouse, past the
  mod's stop. With the pretend trigger held, 6 magazines run dry never fired it.

## 6. Still to see in the game

1. `magrounds 1`, any rifle: fire half, pull the magazine, push the same one back: the HUD's number as before (the pretend hand never got it to the well).
   Put it at the belly, take another: full. An empty one: no rounds at its top.
2. `chambercheck 1`, `chambertest 20` (the M416: `pull 20`): a still of the port of the M416, Mk11, G36C, AS Val, KH2002, SCAR-H and AKS-74u from the
   right and a little above (the AKS-74u from well above), then `chamberplace` if it's not right. No gun looked at yet.
3. `fireselect 1` with a real B, and the order of the modes on the AN-94, AEK-971 and KH2002 (their bursts at a magazine's end too).
