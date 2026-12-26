# Small fixes of 2026-12-21

Each is its own small piece with its own word in weapon.txt, off without its line (`src/smallwords.h`), so the owner can look at one at a time. Off, the
game and the hands are exactly as before it. `tools/smallfixestest.cpp` runs what can be run without the game.

## 1. The hands one frame late at a weapon switch (`handswait 1`, `src/switchframe.h`)

**Why.** Neither of the two draws reads an old palette. The rifle's arms (DrawArms) and the launcher-pose guns' (DrawLauncherRig) both draw the hands' targets
made at the end of the picture before (`hands::Update` at the present), and which gun those are made for is known only by what was drawn: the stamps
`g_rifleFrame`, `g_launcherFrame`, `g_heldFrame`. In the first picture that has the new gun, the stamps still said the old one when the targets were made. So
that picture has the new gun at the old one's hold, or where the game has it. Two more things made it worse:

- the stamps were compared by the clock's milliseconds, which stand still for up to 16 ms: launcher to rifle could tie, and the launcher kept the hands for
  one picture more;
- a held gun's draws were left where the game had them for two pictures after the rifle's or the launcher's last one (DrawHeldPart's first check).

The game's own current slot changes at the key, about 0.7 s before the new gun is first drawn (299 switches in the logs), so it can't name the picture.

**The fix.** The new gun waits: in its first picture it is drawn nowhere, so the hands made at that picture's end are its own, and it is first seen in them.
One picture (14 ms) without a gun between two guns, never two in a run. The hands are drawn in it, as the old gun had them and closed on nothing: only the gun waits. (They
can't be freed or left out in that picture: the arms' draws may come before the new gun's first draw, so some passes and one eye would have the old pose and the rest
the new.) A held gun that waited has its rig (its rest, its seats) taken before the hands
are made. The stamps are compared by the pictures' numbers. A gun flying to the hand off the ground, or one through the mod's grenade throw, never waits.

**Log:** `Hands: a switch's first frame: the new gun (...) drawn nowhere for a frame, its hands made for it first (N draws left out, handswait 1)`.

## 2. The hands never left empty when the game refuses a draw (`drawback 1`, `src/drawback.h`, `src/holster.h`)

**Why.** A draw of another gun than the game's own weapon presses that slot's key and waits for the game's slot to change. Refused, the mod waited, pressed
the key again at 0.6 s and gave up at 1.5 s, and the hand stayed empty after that too, with the gun he'd had still at its shoulder. Over the 299 key switches
in the logs that the game took, its slot changed 0.035 to 0.156 s after the key; a refused one's never did.

**The fix.** 0.35 s after the key, the slot read that very frame and still not the one asked for: refused. (The 0.35 s run only while the game could have answered. After a moment in which it takes its
time, which may have eaten the key, the second key goes first and is waited for as long.) The game's weapon is still the gun he hung up, so
it's drawn into the hand that reached, if that hand still squeezes and is empty. No second key. Waited for as before while the game takes its time (its own
reload, the grenade launcher's shot, a take asked, a frozen scene). A holstered gun the game doesn't give back out of its pickup does the same. The double
click in the hand stays (the refusal is felt). If the game did take the key later than any seen, the new gun comes into the hand by the game's own switch,
as with the D-pad.

**Log:** `Holster: the Mk11 not drawn: the game refused key 2 (its weapon still in slot 0 0.35 s after it: no change of weapon allowed now): the M4A1 back in
the left hand (drawback 1)`.

## 3. A magazine whose hand isn't seen (`lostfall 1`, `src/lostfall.h`)

**Why.** Two things, both with the controllers not tracked:

- a magazine in a hand not seen for a second (or let go of meanwhile) was cleared by `pouch.cpp` and `handmag.cpp` with no fall at all;
- what lies or flies is stepped every frame, hands or not, but it is drawn by the gun's own draws, placed from the world by the hands' targets. With neither
  controller seen there are no targets, so nothing loose was drawn: a falling magazine was out of the world, then stood wherever its fall had got to when a
  controller was seen again. (The old note says it "lies on"; by the code it isn't drawn meanwhile.)

**The fix.** The free one (taken fresh or pulled out, never the seated one the hand only holds) falls from where it was last drawn, at no speed of its own, as
a loose thing. And with no hands, the rifle's, the launcher's, the M320's and the held guns' draws still take their way from the world while something lies,
so magazines, cases and shells are drawn on; the gun itself stays as the game draws it then.

**Log:** `Magazine: its hand isn't seen: falling from where it was last drawn (loose) (lostfall 1)`.

## 4. Smoke blocky inside a magnified scope (`scopesmoke 1`, `src/scopesmoke.h`)

**Why.** The scope's picture is a second copy of the game's world renderer, 720 by 720, with settings of its own. One of them, HalfResEnable (+0x197 by the
game's own field table at 0x0243ECD0), has every particle drawn into buffers of half the size each way and laid over the picture after: 360 by 360 stretched
over the whole glass. The eyes' pictures are three times that, so their smoke looks as it always did. Read in the game's code (its image from before the update of
2026-12-10): the dispatch reads the field from the live settings each time it runs (017C230B), and its pass named "worldHalfRes" (017C9C79) draws at the picture's width and
height each shifted right by one (017C9CA8, 017C9CBA), so exactly half each way.

**The fix.** The scope's own copy of that setting is written 0 while the word is on (and put back when it goes off): its smoke is drawn into its picture itself.
The field is read afresh at each dispatch, so nothing has to be made again. (The compare near 0069288E, named here before, is another class's field at the same
offset: BloomQuarterResEnable of the post-process settings.) A write that fails is tried once for that settings object and said once. The log of 2026-11-05 13:37:45 has the same byte
poked to 0 in the scope's settings with no harm. The eyes' setting is never touched.

**The cost.** Up to four times the smoke's pixels, in the scope's small picture alone (at most 0.52 million a layer for 0.13). To be measured before it is on for everybody.

## 5. Dima's glove cuffs with the wrist bent hard (`cuffclose 1`, `src/dimacuff.h`, `src/dimacuffrun.h`)

**Why.** Read from his mesh (arms1p_rus_mesh, the gloves' draw 9684 from 6759): the cuff reaches 43 mm up the forearm from the wrist's joint, and every vertex of
it is weighed 0.70 on the hand's bones and 0.30 on the forearm's last twist bone. The sleeve ends just behind it (its edge 48 mm up) and is all the forearm's, as
are the watch and the wrist's skin. Bent 70 degrees the cuff's edge goes 42 mm off its place on the forearm (30 mm at 40 degrees to a side): the gap. The game's own animations never
bend a wrist so far. No bone can mend it: the palettes are right, the weights aren't made for it.

**The fix.** His gloves' draw, and the two depth passes with the same places, are drawn with a copy of the game's vertices whose cuffs have other weights: the
hand's share falls evenly from the mesh's own at 12 mm on the hand's side of the joint to 0.08 at 43 mm up the forearm. The copy is made by the graphics card
(the game's buffer copied, then 8 bytes a vertex from the mod's table: 647, 231 and 236 of them); the processor reads and writes nothing of the game's. The
edge is then at most 14 mm off its place at 70 degrees and 9 mm at 40, on both hands, and no edge of the cloth is stretched past twice its length
(1.9 at the most; 1.86 today). With the wrist straight not a vertex moves. Every other level's arms are other meshes and are never touched.

**Not proven:** the look. Bending the cloth over 55 mm squeezes the inside of a hard bend to a third of its length (0.46 to 0.60 today), so a crease can show there. `tools/dimacufftest.cpp` runs it on his mesh.

## 6. The Humvee .50's arms at the nose-down stop: `seatfold` can't be the cure

The spike of sleeve at the stop (mounted_gun.md 19) was laid to three draws of the Marines' arms (8529 from 0, 21189 from 28806, 4506 from 8529), and `seatfold 1`
folds those. It was never tried. The owner's play of that seat (bf3vr_1203_2010.log, from 20:33:22, `seatarms 1`) counts them each second: 18 while he
climbs in, then 0 in every seated second, with some 300 of the gunner's views placed in each. The truck's seat is the same (four logs). So the sleeve in the picture is
another draw, and the word changes nothing there. Which one isn't in any log or recording: it takes one `drawscan` at the stop in the running game. Nothing is built for
it here: a fold needs that draw's own bones.

## 7. Swordbreaker: key 2 refused in the opening walk

The level says so itself: `Levels/SP_Earthquake/StagingAreaSquadMovement`, an InputRestriction (576B894C) switched on as the squad's walk starts, forbids
ChangeWeapon (with Fire, Zoom, Reload, Sprint, Jump and more; ThrowGrenade stays allowed) until the waypoint after the briefing, where
`AlleySquadMovement` (DFE10BC2) allows everything again. The same is so in the level's LAV scene, the earthquake's fight, the cellar's fight, the car park's
sniper, the rooftop's RPG and the scenes' input lock. No key press can get through; forcing the slot would break the level's own order.

The mod never took the rifle off his hands: he hung it on its shoulder to have a hand for the Mk11 (a draw is refused while the other hand holds a gun), and
the refused key left both empty. `drawback 1` is the cure: the M4A1 is back in the hand that reached after 0.35 s. Seen in the logs of 2026-12-03 (20:15:20 to
:24) and 2026-12-09 (05:48:21 to :24), the hand empty 1.5 s and more both times.

## 8. Tossed from one hand, caught with the other (`tosscatch 1`, `src/tosscatch.h`)

A grip closing within 12 cm of a loose thing of the player's own in flight takes it at once, in that hand (closed up to 0.12 s early for a grenade, 0.4 s for a
magazine: the belly's own allowance).

- **A magazine** a hand let go of is taken as one from the belly is (the pouch's own reach, `forceInside`), and the one in the air is taken out.
  - Which hand: with the gun held, the hand not on its grip. With the gun in neither hand (put away or lying), either hand, the one nearer to it: so it goes from hand to hand.
  - A magazine in a hand as the gun leaves the hands stays in that hand with the word on (without it, it's let go of), is drawn there, and can be thrown, caught, put back at the
    belly, or pushed home once the gun is back in the other hand. Another gun brought up instead: the M416's falls; a held gun's is gone, as it is without the word.
  - Its rounds are its own (`magrounds 1`): it's caught with those it had when it was let go of, never as a fresh one. Without `magrounds` every magazine is full, as before.
  - One pulled out of the gun isn't caught by a hand at the belly: that hand gets a fresh one.
  - Never one the button threw out. Rockets, shells, 40 mm rounds and cases aren't caught either.
- **A grenade with its pin in.** Until now it went back to the chest the moment it was let go of. Let go of at 0.8 m/s or more, away from the chest, it now flies
  as the mod's own (drawn whole, pin and ring on it, turning with the hand's spin) until a hand catches it; fallen 1.3 m below the neck, or after 3 s, it's back at the chest. The game is told nothing:
  its count never changed. It doesn't bounce or lie. With its pin out it is the game's own throw, as before.

`tools/tosscatchtest.cpp` runs both: the grenade's, and a magazine from hand to hand and home through the real `pouch.cpp`, `handmag.cpp` and `loose.cpp` (m1 to m6). What only the
game can show: how it looks and feels, and the lines in hands.cpp and skin.cpp that feed them.

## 9. The main menu after a mission: its artwork back (`menuflat`, `src/menuflat.h`; on without a line)

Seen 2026-12-22, 14:56 (both eyes): as the game starts, the night city, the tank and the soldiers fill the screen behind the main menu. After EXIT TO MENU both eyes had black there with a few scraps of
light. The headset's view goes to two eyes once a launch, as the first soldier is in, and never went back: the menu's backdrop is a small stage built for its own camera of 25 degrees, and it was drawn as a
level for two eyes of 106.

Now the view goes back to the flat screen in the room, the one the game starts with, about 0.15 s after the menu's world is there: no soldier in this world since it came, the pointer the interface's by the
game's own word (`menustate.h`), and that narrow camera drawing it. Without the camera's reading, by `menustate.h`'s own word, 2.6 s after. The next mission's soldier brings the two eyes back, as the first one
does. Once a visit: F8 pressed there stays as the player has it. A death's screen, a load, a film, a level's opening shot and a long scope are never taken for it (`menunavtest` m13 to m13w).

With it the next mission's loading picture and opening film are on that screen as well, whole, as the first mission's always were. Log: `Mode -> theater (the main menu after a mission, ...)`. Not seen in the
game yet.

## 10. Far things gone for 0.4 s, and one eye without a comrade's mask (`unposed`, `src/unposed.h`, `src/scenefixes.h`)

The attacker by Comrades' lift stands in his T-pose for some pictures before he leaps out, so he is left out till he is posed (chapter "unposed"). He was known by the numbers of his draws alone (how many indices, from
where on, how many bones), anywhere. Other things have the same numbers: vehicles' and men's far shapes. Read in the logs of 47 games from 2026-12-17 to 12-23, each line once: 445 times something 8 to 330 m away was
left out for up to 0.4 s as it came into view, 133 of them in the owner's own two evenings (95 of those the numbers of his trousers); 52 times something nearer. And a comrade's mask in Comrades' lobby was gone in one eye
for a picture: the rule was asked draw by draw, and could answer differently for the second eye.

Now those numbers mean him only with the player within 30 m of that lift and the thing within 9 m of the player, whoever is put beside him as a scene comes is treated as before, and a picture's first answer for a draw holds
for the whole picture. `scenefixtest` u15 (14 things in two places: gone in none of the pictures, 840 by the numbers alone) and u16 (five ways a part could be gone from one eye: none). Not seen in the game yet.

**Seen in the game on build 103 (2026-12-23, 16:57 to 17:01, Comrades from the exits through the lift to the lobby, both eyes filmed at 24 a second, the headset asleep):** the lift's attacker never with spread
arms, his mask on; in the lobby and before it 54 kinds of draw left out in turn, none of them in one eye alone, 0 pictures. One thing left: in the first picture of the scene (16:59:01.5) his head stood there in
its mask with no body under it. The scene's camera comes in the middle of a picture: his body had been asked about before it (and stayed out for that picture, one answer a picture), his head only after. A picture
is as its first draw found it now (`scenefixes.h` SceneIn, `scenefixtest` u17: with the old rule some of him without the rest at three of the five places the camera can come at). Not seen in the game yet.
