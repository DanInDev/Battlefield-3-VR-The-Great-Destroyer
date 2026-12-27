# Dima's arms: the player's own hands as Dima (Comrades, Kaffarov's start)

2026-12-03, lane-dima-1203. Read from the game's own files only; **nothing here has been run in the game yet** (section 7 is the check).
Code: `src/dimaarms.h` (the tables and the pure parts), `src/skin.cpp` (`DrawDimaArms`, the capture in `DrawWithPalette`, the word),
`src/hands.cpp` (the machete as his knife for empty hands). Test: `tools/dimaarmstest.cpp`.

## 1. Why

The owner's order: every on-foot mission playable with the player's own tracked hands, "no matter what". On Comrades and on Kaffarov
from the plane to the pool the player is Dima, and the mod's arm tables (`skin.cpp`'s `kArmDraws`) knew only the Marines' gloves and
Blackburn's bare arms. So on those levels every arm draw went to the game: the game's own flat arm at the view, no gun in the player's
hands (docs/research/missions/comrades.md section 1, item 1; kaffarov.md item 1).

Now (weapon.txt `dimaarms`, **on by default**; `dimaarms 0` gives the game's own arms back) Dima's arms are drawn by the Marines' own
rows, so everything the mod does with the Marines' hands it does with his: free hands, the wrists and forearms solved from the hands
and never stretched, the game's hold on a held gun learned, the fitted hands on the guns, the magazine and handle by hand, the hands
folded away when a controller is lost, empty hands, the game's own arms in its scenes (each eye's), the grenade throw's hands.

## 2. Which mesh, which draws (how each was told)

| What | How it was told | Evidence |
| --- | --- | --- |
| Comrades draws `characters/arms/arms1p_ru/arms1p_rus_mesh` | Comrades' kit `SP_Dima_Sp_06` wears the visual unlock `RUS_UpperBody_01`, which links that mesh | `gamesounds --dump sp_dima` and `--dump upperbody` |
| Kaffarov (Dima's part) draws the same mesh | its three kits (`SP_Dima_Sp_10`, `_HALO`, `_Sniper`) wear `SP_RUS_Dima_Fullbody01`, which links the same mesh with its variation `arms1p_rus_dima` (textures only: the same sections) | `gamesounds --dump fullbody01` |
| A draw's key is a section of the mesh's first LOD (index count, first index, base vertex 0) | `gamesounds --mesh` on the Marines' `arms1p_bareglove03_mesh` gives every key `kArmDraws` has, found in the game in October (8529/0, 4506/8529, 2016/13035, 13755/15051, 21189/28806, 7617/49995), and on Blackburn's two meshes both of `barestate.h`'s states | the method gives the game's draws on both meshes measured in play |
| Dima's seven draws | the same tool on his mesh | `dimaarms.h` `kDraws` |
| No other draw has his keys | all 6309 MeshSets of the game read (every LOD): his keys are in his mesh alone | `dimaarmstest --meshsets <folder>` d10 |

His seven draws:

| Key | What | Palette (skeleton bones) |
| --- | --- | --- |
| 6759 from 0 | the chest's plastic (one bone, the spine) | 6 |
| 9684 from 6759 | the gloves: palms, the fingers' roots, wrists | 42: both hands but four fingertips, the forearms' 47-49 and 120-122 |
| 4890 from 16443 | the bare fingers | 29 |
| 6039 from 21333 | the legs | 17 |
| 3882 from 27372 | the sleeves, shoulder to wrist | 20 |
| 22194 from 31254 | the body's depth pass (the left arm and hand whole) | 53 |
| 9060 from 53448 | the hands' depth pass (the right arm and hand whole) | 38 |

The Marines' arms are split otherwise (gloves whole, bare forearms, short sleeves with the chest); his fingers are bare and his
sleeves reach the gloves.

## 3. One skeleton: the bones are what every Marines' map was matched by

Each section lists the first-person skeleton's bones its palette holds (the MeshSet's section, its list at +0x28; `gamesounds --mesh`
now writes it as dump.txt's last line, `skeleton <count> <bones>`). The Marines', Blackburn's and Dima's meshes number the skeleton alike:

- Every map the Marines' rows were given by matching vertices in October (`kGloveDepthLeft`, `kBodyDepthLeft`, `kForearmLeft`,
  `kForearmRight`, handpose.h's `kGloveDepthRight` and `kBodyDepthRight`) is the bone lists matched bone for bone, and every forearm map
  (`kGlovesForearm`, `kGloveDepthForearm`, `kBareForearm`, `kSleevesForearm`, `kBodyDepthForearm`) gives each bone the same part of the
  solved arm in every row: 216 entries, none different (dimaarmstest d3). Each row's '-' roles are exactly its entries no vertex uses (d8).
- In the game's recordings a bone's matrix is the same in every draw of a frame, and both eyes' alike (the gloves and their depth pass,
  1007 frames of `build\survey\s2_knife_allrec14.bin`, the two draws of each frame: bit for bit).
- His fingers lie where the Marines' gloved ones do in the bind space: each finger bone's vertices' weighted middle 2 to 11 mm from the
  Marines' (6 mm the median; his bare fingers a little thinner); the wrists' and forearms' bones weigh other strips of each glove (up to
  37 mm apart, which says nothing of the bones). So the hands fitted on the Marines' gloves fit his (d8).

## 4. How his draws are drawn

Each of his skeleton bones is drawn by **one** entry of **one** Marines' row (`dimaarms::SourceOf`), the same in every draw of his:

| His bones | Drawn by | Why |
| --- | --- | --- |
| the hand's 45 (with the left forearm's 47, 48, 49 and the right's 121, 122, as the gloves have them) | the gloves' row (13755/15051), the same entry | the hands, the game's hold, the fitted hands, the trigger finger |
| 120 (the right forearm's own bone), 77 and 150 (the elbows' helpers) | the bare forearms' row (2016/13035) | drawn with the hand when an arm isn't solved, as the left's 47 in the gloves |
| 44, 117 (collars), 45, 46, 118, 119 (upper arms) | the chest and sleeves' row (8529/0) | folded into the forearm when an arm isn't solved, as the Marines' sleeves |
| 80 (2 vertices on the left collar; a bone no Marines' mesh uses) | the left collar's entry | rides the collar |
| 6, 7, 9, 14-18, 21, 29-33, 36 (spine, hips, chest, legs) | the spine's entry ('c') | folded away as the Marines' body is |

A palette entry is the move from the bind space to where the bone is drawn, so a vertex drawn by another bone's entry goes rigidly where
that bone goes (bone 80 with the collar, the body's with the folded chest). Entries no vertex uses stay as the game sends them.

A draw of his (`DrawDimaArms`, with free hands on): its own bones are noted (`dimaarms::Cache`: this frame's, the same in every draw of
it); for each Marines' row it needs (`RowsOf`: the gloves' for the hands, the bare forearms' for 77, 120, 150, the chest and sleeves'
for the rest) a palette is made from his bones (`RowPalette`: this draw's own, the others as noted, this frame's, or the frame before's
for a bone not drawn yet this frame) and drawn **the Marines' own way** (`DrawLauncherRig`, else `DrawArms`) with its palette taken
instead of drawn (`t_capture`); the moved entries are put back in his draw's order (`FromRows`) and his draw is drawn so. A row not drawn
the mod's way (the hands off, no gun or knife or throw to place them by) leaves the whole draw to the game, as on the Marines' levels;
before every row's bones have been seen once the game draws it.

Only a row made of this frame's bones teaches the Marines' way anything (the game's hold judged, its offsets on the gun or the rig, the
game's right hand for the knife): one with a bone of the frame before is placed by what's known, nothing learned from it
(`t_noLearn`), so a bone of the frame before is never taken against this frame's gun. The gloves' row is noted as the gloves' draw is:
the arms the mod can draw at the controllers (empty hands' gate, `skin::MarineGlovesLately`), the game's own right hand (the knife's
pair), the arms drawn through the mod's grenade throw.

Every other level's draws are none of his (d6, d10), so nothing of the Marines' or Blackburn's levels changes: their draws take the
same path as before; the capture and `t_noLearn` are off for them; the one log count touched (`g_notJudged` in `KeepForLater`) only
skips the gloves' row kept twice in one view by two of his draws.

## 5. The machete, his knife

**Since (2026-12-09 to 12-16):** its draws were seen in the game as its files have them, its hold measured, and it's built to be held in either hand with a
fist of its own, off for players till the owner has approved its pictures: `docs/research/knife.md` section 9. With no `machetehand` line in weapon.txt, or
`machetehand 0`, it's still as below.

His melee weapon on both levels is the machete (`U_Machete` in every Dima kit). Empty hands came only with the knife up, so his hands
could never be his own with nothing in them. Now, while his arms are drawn (`skin::DimaArmsLately`, false with `dimaarms 0`), the machete counts as the knife
for empty hands (hands.cpp `EmptyHandsRead`): both gloves the player's own at their controllers, the arms solved, and the machete's
draws (3990/0 and its depth pass 3990/3990, **from its files, never seen drawn**) noted as the knife's and left out while the hands are
the player's (`MacheteOnDima`). It is never drawn **in** a hand: its hold on the game's palm isn't measured (knifehand.h refuses
unmeasured draws), which needs `knifehold` with the machete up (docs/research/knife.md's way). If its keys were wrong its draws would
never be noted, empty hands would never come on with it, and the game's own arm and machete would stay, as before.

## 6. What is not certain without the game

1. **That the game draws his sections with these keys** (base vertex 0). The method gives the right keys on the two meshes measured
   in play; his were never recorded. First line to look for: `Dima's arms: the last 10 s, N of his draws drawn by the Marines' rows`.
2. **The fitted hands on his bare fingers.** The Marines' fits slim the gloved fingers (handpose "slim" 0.88) and widen the palm; on
   bare fingertips that may look thin. Nothing changed for it: look at the both-eye pictures of the hands on the AKS-74u.
3. **The seams.** His sleeves end at his gloves' cuffs, the Marines' bare forearm doesn't exist on him: where the solved forearm
   meets the glove (47, 48, 49 and 120, 121, 122 drawn by the gloves' and the bare forearms' rows, as on the Marines) a gap or a crease
   may show at the wrist.
4. **Bones 80 and 9** (2 and 1 vertices): ridden on the collar and folded with the body. A small spike at the left shoulder would be them.
5. **The machete's draws** (above). Settled 2026-12-09: both seen drawn, with these keys (`docs/research/knife.md` 9.1).
6. **The draws' order in a frame**: any order works (d7), and nothing is learned from a bone of the frame before.
7. **The cost**: up to 14 Marines' rows made per eye a frame (each a copy of the hands' targets and 60 bones): microseconds, never seen.
8. **Unused palette entries** (the draws' `Empty` lists): never noted nor taken into a row (d7b), so whatever the game leaves in
   them is never learned as a bone.
9. **Kaffarov's seats** (the helicopter): his body in a seat isn't folded per eye as the Marines' is in the Humvee's gunner seat
   (`SeatFoldDraw` knows the Marines' body draws only). Comrades has no seat.

## 7. The in-game check (nobody in the headset; `dimaarms` with no line)

Comrades from **REPLAY MISSIONS** (Comrades, its start), weapon.txt the hand-over lines with `forceheadless 1`, `standin 1 0 0`,
`viewlog 20`, `heldlog 1`.

1. **The ride** (the car through the tunnel): scripted, the game's arms and body, each eye's own as approved on 2026-11-01; no
   `Dima's arms` count while it runs (free hands asleep in a scene). Both-eye pictures of the dashboard and Dima's hands at it.
2. **The gate's wire cut** (Use at the gate): the game's own arms and machete through its 4.6 s, each eye's; the hands back the same
   frame it ends (the owner's rule of 2026-12-03).
3. **The parking deck** (play):
   - the log: `Dima's arms: the last 10 s, N of his draws drawn by the Marines' rows (your own hands), M as the game sent them` with N
     in the thousands, M near 0 while a held gun or empty hands are on; `Hands: the game's hold on its gun learned` once with the
     AKS-74u; no `Hands: ... learned` again while still.
   - **with the AS Val** (the gun in hand from the start): no held row yet, so the game's own gun and his arms as the game sends them
     (M high): expected till the AS Val has its row.
   - **with the AKS-74u** (key 2): the same, its PK-A's picture.
   - **empty, the machete up** (the knife key): `Empty hands: on: the knife up ...`, both hands at the controllers, no machete at the
     view; the knife key again or a gun's key: the gun back in the hands.
   - with the AKS-74u and empty: the shake file and the burst file (scar-h.md 11.1 step 3), `burstnow 4 9` twice; **pass** in every
     picture: the hands at the controllers' places and at the gun's own depth (`tools\disparity.ps1` on each pair: the right fist
     against the pistol grip, the left hand against the handguard, `-Range 300`, within 24 px; never 0 px), the wrists bending with the
     controllers, the sleeves whole to the shoulders, no spike at the left shoulder (bones 80, 9), no seam open at the wrists, no
     game arm left at the view, 72 frames a second in the quiet seconds.
4. **Both eyes, each of the three** (the left and the right picture of the same frame, `tools\disparity.ps1`): his hands empty (no
   gun, no machete), the machete up (the knife key), the AKS-74u. The same hands, sleeves and gun in both, at one depth.
5. `dimaarms 0` in weapon.txt: within a second `Dima's arms: the game's own on his levels, as before (weapon.txt dimaarms 0)` and the
   game's arms back; the machete up then: the game's own arm and machete, **no** `Empty hands: on: the knife up` line (it is the
   knife only while his arms are drawn); the line taken away: his own again.

Any failure: the pictures and lines go into this section, and `dimaarms 0` for players till fixed.

## 8. Tests (`tools/dimaarmstest.cpp`)

d1 the tables; d2 the Marines' rows' palettes against `kArmDraws`; d3 the skeleton as every map's match (216 entries); d4 one source a
bone that moves it; d5 the rows each draw needs; d6 no other draw taken (the 33 recordings of the gloved levels, the mod's other
tables); d7 a frame's rows made in any order, fresh or not, put back; d7b entries no vertex uses never noted nor taken; d8 the game's files (his mesh, the Marines', the fingers' bind
places; SKIP without `build\gamemesh\arms1p_rus_mesh` and `arms1p_bareglove03_mesh`: `gamesounds --mesh <name> --out
build\gamemesh\<name>`); d9 the wiring in src; d10 every MeshSet of the game (with `--meshsets`, the folder `gamesounds --ui _mesh`
writes).

## 9. His sleeves closed at the shoulder (weapon.txt `dimasleeve`, 1 by default since 2026-12-22)

2026-12-16, lane-dimasleeves-1216. Built and tested from his own mesh and the game's recorded poses. Filmed in the game since by the lane that
plays the mission, each time with nobody in the headset:

- the first build (03dfb30) at 08:54 (`build\survey\dima_sleeve_fixed_1216`: the head level, 45, 60 and 80 degrees down, word 0 and 1): the ends
  closed, no points, a pale sliver and a black corner on the lower end (the ends' cloth, below, is what came of that);
- the first build through the mission: the gate's wire cut (09:42, `wire_cut_LEFT.png` there) and the lift (11:05) have the sleeve whole and out of
  view at the picture's edge: no end in view;
- this build in the ending (11:56:18.5 to 19.9, `build\survey\ending_body_1216`): his left sleeve's end in view in the game's own pose, closed, plain
  cloth with its weave, no pale or black patch on it. At 11:56:18.8 a thin dark line, 1 to 5 pixels, runs down beside the edge: drawn from the same eye
  (found from the sleeve's outline, 3.6 pixels off) it's a dark band on the end's own triangles, seen edge on there, not a slit;
- this build in the railing fight (13:19:53.5 to 54.5, 11 s into it): the game's camera stands behind his shoulder there and his RIGHT sleeve's end is in
  view from close by, partly within the flat game's own picture. Closed, nothing seen through it, but cut off with sharp corners: the game's own pose has the
  collar across the arm. `dimasleeve 2` (below) is for that.

**Not seen in the game yet**: this build's ends with the player's own hands (the head down, a hand far ahead), the wire cut's end in view, and `dimasleeve 2`.
Code: `src/dimasleeve.h` (the triangles, their cloth and the collar's rule), `src/skin.cpp` (`DrawSleeveEnd`, `DrawDimaArms`, the end of `DrawIndexed`).
Test: `tools/dimasleevetest.cpp`, drawing with `tools/dimaview.h`.

**What was wrong.** His sleeves' draw (3882 from 27372) ends at each shoulder in an open ring of 7 points, and no other draw of his closes
it. In the headset it comes into view: looking down 45 degrees or more at a gun held as ever, and with a hand held far ahead at any
pitch (`build\survey\dima_sleeve_1216`). Back faces aren't drawn, so the floor shows through the ring, and half of the sleeve is missing.
With the shoulder brought 12 to 26 cm along (a hand past the arm's reach), hands.cpp draws the collar bone's cloth in on the joint: his
ring hangs on two bones, the collar's (its top and back) and the upper arm's (its front and underside), so half of it went to a point and
half stayed: the long ragged points.

**What `dimasleeve 1` does.**

1. *The ends.* Ten triangles over the two rings, of the rings' own points, drawn right after his sleeves with the same bones and
   state. Closed whatever the bones do, so there's no limit at which anything changes. The game draws his depth first (the left sleeve and
   part of the right in the body's depth pass, the rest of the right in the hands'), so each depth pass gets the same triangles from its own
   copies of the points: eight in the body's, two in the hands'.
2. *The collar* (only in the draws the mod places). Its cloth goes with the upper arm, as one piece from the elbow to the end, and brought far
   along it shrinks to 0.3 of its size together with the ring, not to 0.03 alone: a rounded end. Only the 77 vertices on the collar's bones
   move, all of them the sleeves', none more than 13.7 cm down the arm from the joint (the elbow is at 30 cm).

**The ends' cloth** (`kEndPoints`). On the texture (`characters/arms/arms1p_ru/textures/arms1p_ru_dima_c`, read with `gamesounds --ui`) the rings
run along the upper edge of the sleeve's piece, and the white rim of his watch and a black gap come a few texels over that edge. Drawn with the
mesh's own places there, the first build's triangles had white and black patches, 54 square centimetres on the mesh at rest, and the weave in
streaks: the pale sliver and the black corner at the sleeve's lower end in the 08:54 pictures. Another choice of triangles doesn't help (tried: all
of them inside the sleeve's piece, the white patch was larger): each has an edge of the ring. So the colour's triangles have 14 points of their
own: every byte the mesh's, but for the places on the texture, which lie flat in the middle of the upper arm's panel at the cloth's own scale.

The LEFT sleeve's own cloth has the same on it right at its ring, 16 square centimetres on three of its triangles, today as well; with the collar whole
the black one is a corner in view. Its 15 triangles at those points (`kEdge`) are drawn once more over themselves with the end: the same places,
bones and order, so the same depth, and the six points of the ring 6 to 24 texels (of 2,048) further in on the texture. The right sleeve has neither.
With the game's texture (`dimasleevetest ... texture <file>`, z11) nothing but cloth is left on either end, nor anything else within 5 texels of it.
Over 6,861 views of the short grid the white and the black together fill 4,563 pixels of his sleeves today, 22,239 with the first build, 246 now, in no
view more than today (what's left is the game's own cloth at the wrist with the hand right under the eyes). Drawn again at the same depth the
edge covers the first only if the colour pass lets an equal depth through; it does: the first build's ends lay on the depth pass's own copies of them and were seen.

**Why this way.** The ends alone close the hole, but leave the collar turned with the chest: on an arm held far ahead the end is a slab across
the arm, and in 142 of the fine grid's 95,877 views it folds through the sleeve and shows its inside again. Keeping the whole collar at
the body instead would stretch the cloth between it and an arm brought 40 cm along. The chest's own draw (6759 from 0) is his rig only, pouches,
straps and the headset's cord in 47 separate pieces: there's no cloth in it to draw a shoulder from.

**What the test measures** (`dimasleevetest <build\survey> grid`): his mesh posed as hands.cpp poses it, each arm, the hand from 18 to 83 cm
from the shoulder all round (27 cm past the arm's reach), three turns of the shoulder, the head level to 85 degrees down and 40 degrees to each
side, both eyes: 24,544 of 95,877 views see into a sleeve as it is today, none with the fix (views with the eye inside the arm are left out:
2,907). The ring never reaches further from the joint than on the mesh. A hand carried out a millimetre at a time moves a point of the ring by a
millimetre at most.

**In the game's own pose** (the wire cut, the machete cut, every scripted scene; the hands off): the game's matrices aren't touched. The same
triangles close the ring after the game's own draws, with its bones. In 246 recorded poses of the game's (five guns' carries and reloads and
the ending's), each shoulder looked at from 14 sides: 3,336 of 6,888 looks see into a sleeve today, none with the ends. What it can't
change there: the sleeve still stops where the game's cloth stops, so an arm whose shoulder lies in view ends in a closed cloth end in
mid-air (so the ending's film has it for a second and a half). No recording of the wire cut's own matrices exists, so that scene itself isn't proven.

**What `dimasleeve 2` does besides** (1 is as it was filmed, nothing of this in it): the collar's cloth goes with the upper arm in the draws the game poses too.
`CollarsInScene` (skin.cpp) takes the bones the game sent for that very draw, sets the collar's in the mod's own copy of them, binds that copy for the draw and its
ends and the game's again after; the game's buffer is never written. His three draws with the sleeves carry these bones alike to the bit (5,582 recorded pictures), so
the depth passes and the colour stay one. On the mesh at rest the ends lie 62 and 57 degrees off square to the arm; in 747 recorded poses the chest's collar turns
them up to 43 degrees from that (558 of 1,494 ends by 15 and more, or folded: the ring's points at 0.41 to 1.16 of their distance from the joint), and the end is a
slab across the arm; with the arm they stay within 3 degrees and 0.92 to 1.00, the taper the ends have in the player's own hands. So a scene that takes the arms over
doesn't change their shape either. Where that draw's bones aren't known it's drawn as sent, and counted. The pictures: `dimasleevetest <build\survey> texture <file>
draw <folder>`, `dimasleeve_scene_*` (as today, 1, 2).

**The lines**: `Dima's sleeves: closed at the shoulder, ...` when the word is read, and every 10 s `Dima's sleeves: the last 10 s, their shoulder
ends closed after N of his draws in your own hands' pose and M in the game's (dimasleeve 1, or dimabody 1 with his body left out)`. N counts three
draws an eye a frame (about 4,300 in 10 s at 72 frames a second), M the same in a scene. With 2 also `... the collar's cloth with the upper arm in K of the
game's own draws of him, L left as sent, their bones not known`: K as M, L must be 0.

**To see in the game**, `dimasleeve 1`, then `dimasleeve 0`, both eyes each time: a gun held as ever with the head 45, 60 and 80 degrees down (the
AS Val, the M1014's shells, the PKP): plain cloth to the end, no pale or black spot at its lower corner; the stand-in's left hand 0.80 m ahead with the
head level, 45 and 80 down; the gate's wire cut; Vladimir's death (about 20 s after it begins his left sleeve's end comes into view, open today). Then
`dimasleeve 2` beside 1 in the railing fight (11 to 12 s in), Vladimir's death and the ending: the sleeve narrowing to its end instead of cut off with corners, the
hands, the forearms and everything else of him as with 1.

## 10. His own body in the ending (weapon.txt `dimabody`, 1 by default since 2026-12-22)

2026-12-16, the same lane. Code: `src/dimabody.h` (the rule and what stays of each draw), `src/skin.cpp` (`LockBody` notes the game's
camera, `DimaBodyOut`, the end of `DrawIndexed`, `LogDimaBody`). Test: `tools/dimabodytest.cpp`, its poses in `tools/dimabodytest_poses.inc`.

Filmed in the game the same day by the lane that plays the mission, b078d7d with the word on, the head level (`build\survey\ending_body_1216`, the log
`build\logs\bf3vr_1216_1200_ending_dimabody_loadeye.log`). The ending: left out from 11:56:17.822, the camera 4 cm behind his chest's middle, to 11:56:29.484,
when the picture has long been black; the cords, the box, the strap, the pouches and the boot are gone from both eyes, the raised arm after the flash is there.
The platform's fight: it came on there too, for 40 of its 1,045 pictures, so the fight was taken out of the rule (below), and played again by the same lane (13:31 to
13:39, that lane's addition to the rule in it, see below; log `build\logs\bf3vr_1216_1340_ending_arms_rule_then_crash.log`): four fights, his body left out of none of
their pictures, kept in 35, 35, 36 and 35 that would have been without it, and in the fourth one's ending left out from 13:39:04.324 as before, the camera 5 cm behind.
**Not seen in the game yet**: the ending with the head down or turned, and with the word on the car's ride, the machete, the wire, the lift and Vladimir's death.

**What was wrong.** Thrown down by the platform's blast, from 07:14:34.4 to the fade-out: cords, a little box, a strap, pouches, a pale panel with seams
before both eyes (`build\survey\ending_1216`).

**What the pieces are.** His real mesh, posed by the matrices recorded in those seconds, drawn from where the eyes were (measured on the pictures
themselves by the platform's edge stones, 19 pictures, to 1 to 3 cm) lies on the recorded pictures piece by piece, in both eyes:

| Piece | Draw | Bones |
|---|---|---|
| pouches, cords, the little box, the upright strap, flat panels | his chest's gear, 6759 from 0 | the spine (6), all of it |
| the pale panel with seams | his LEFT sleeve's open shoulder end, 3882 from 27372 | 44, 45, 46 |
| the boot and the trousers at the left edge, about 14:35 | his legs, 6039 from 21333 | the legs' |

The gear is the front of his chest alone, a shell open at the back. He lies on it, his chest 52 to 70 degrees below level, and the game's camera stands
at his neck, 14 to 25 cm behind the shell's middle, over it: it looks into it. Back faces aren't drawn, so the shell is gone and what stands out of it hangs
in the air. The flat game's picture (55 degrees tall) ends above most of it; the headset's goes on to 50 degrees down.

**What `dimabody 1` does.** In a scripted picture where his chest faces 45 degrees or more below level and the game's own camera is at his neck and 4 cm
or more behind the shell's middle, the gear's and the legs' draws are left out, and their 4,266 triangles out of the body's depth pass (what's drawn of it: 453
from 0, 8163 from 1212, 780 from 18132). The arms stay as the game has them, their shoulder ends closed (also with `dimasleeve 0`). No matrix
changes. It goes by the game's camera, not by the head, one word for a whole picture, both eyes; it ends at 2 cm before the middle or 30 degrees, so it
can't flicker at a limit. In the recording it comes on once, at 14:34.32, in the one picture between the throw and the pieces with nothing of his body in it,
and stays to the fade-out.

**His arms with it** (`dimabody.h` `StepArms`, the same word). With his body out, what was left in the ending was his left sleeve alone, its closed shoulder end at the
picture's edge: a piece of cloth that's nobody's. From the picture his body goes from till the black his left palm is 72 to 124 degrees from where the game's camera looks,
the right one 116 or more, and the headset's picture ends 50 degrees off. So with his body left out and neither palm within 70 degrees of that camera's way (back within
62) nothing of him is drawn at all, his depth neither; a hand before the camera brings both arms back. Only ever with his body out, so never in play, never in a fist
fight's run, and by the game's camera again, not by the head. The palms' places come from the two bones of the body's depth pass (50, and 125 for the right), within 5 mm of the
gloves' own points. Filmed on 2026-12-16 at 13:39 (`build\logs\bf3vr_1216_1340_ending_arms_rule_then_crash.log`), the head level: gone from 13:39:04.324, nothing of him in
either eye till the black, the raised arm before it as it was.

**What it takes besides.** The boot, and the tips of the strap and the top of the pouches, which for about a second (14:35) stand in the flat
game's picture too. The left sleeve with its closed end at the bottom edge for that second, then a thin strip of it, go by the arms' rule above.

**Where it doesn't.** In play: no scripted camera, and his chest faces 25 degrees ABOVE level in every recording. In Comrades' other scenes by their
films: in the car's ride he sits (his own knees in view: they stay), at the machete, the gas mask, the railing, the wire he stands or stoops, by the lift
he leans back, in Vladimir's death he lies on his BACK (his own boot in view at 06:56:16.6 to 19.6: it stays).
None of those scenes has his bones recorded together with its camera, so this is how they look, not a measurement: the log says it for each.

Four of them have been played with the word on (the same lane's runs of 13:01, 13:07, 13:19 and 13:31 to 13:39, this rule with that lane's addition to it, his arms left
out along with his body where no hand of his is before the camera; logs `build\logs\bf3vr_1216_1320_scene_start_railing.log` and `..._1340_...`), his body left out of none
of their pictures:

| Scene | Pictures of him | The camera before his chest's middle | His chest below level |
|---|---|---|---|
| the breach door | 194 (and 196, not known) | 21 to 24 cm | -37 to -19 degrees |
| the gas mask | 398 and 377, not known | | |
| the railing | 1,019 | -20 to 24 cm | -13 to 36 degrees |
| the platform's fight, three times | 1,590, 1,601, 1,638 | -15 to 32 cm | -84 to 85 degrees, kept in 35, 35, 36 |

The railing is the nearest but the fight: the camera goes behind his chest there, but he never lies down as far as the rule's 45 degrees. "Not known" is the line's `(the
camera or his spine never known)`: there the arms' space's origin has left his feet, the eye 3.6 m under it, and (by the code, not logged) his bones are then further
than 5 m from it, which `PlayersOwn` takes for another soldier's. So in such a scene the rule knows nothing and his body stays as the game draws it. In the ending the
eye is 1.5 m up in that space, as in play. In the first run's film (a picture each half second) nothing hangs loose at the breach or the mask; the flat olive piece at
the bottom edge 1.9 s into the breach is the game's own, there for 0.3 s without the words too (08:19:45, before they were made).

**The platform's fight** has him face down on the ground too. With the word on (11:55:34.594 to 35.364) his chest faced 67 degrees below level and the camera stood
5 cm behind its middle, from 5 ms after the fight's E: his body was left out of 40 pictures. With the head level that changed nothing to be seen: the same moment in the
film of the run before, without the word (11:21:01.4 to 02.2, 34 min 33.15 s earlier by the E, the mouse button and the Space of both), has only his hands in it as well.
But that scene is right as the game has it, so it stays the game's: while a fist fight runs (`input::QteFightLive`: a prompt up, or one within the last 6 s with the
fight's triggers still live) his body is never left out. The run outlasts those pictures by 5.2 s and is over 24.6 s before the ending's first. Why that and not "any quick-time
trigger live": a fight its level never stops leaves its six live (the corridor's), and then the ending would keep its pieces. With `qte` other than 2,
`qtefight 0` or the game not in front the fight isn't known, and it's those 40 pictures again.

**The lines.** `Dima's body: his chest's gear and his legs left out of a scripted picture ...` when the word is read; `Dima's body: his gear and legs left out from
here (dimabody 1): his chest facing N degrees below level, the game's camera -N cm before its middle ...` and `drawn whole again from here` at each change;
at each scene's end `Dima's body: a scripted scene over (dimabody 1): in its N pictures with him the game's camera from A to B cm before his chest's middle,
his chest facing C to D degrees below level; his gear and legs left out of M of them, changed K times, his arms with them out of A; kept in F more for a fist fight's run`. For the arms `Dima's body: no hand of his
before the camera: his arms left out with it from here, nothing of him drawn (dimabody 1): the nearer of his palms N degrees from where the game's camera looks`, and `his
arms drawn again from here`.

**What the test measures** (`dimabodytest <build\survey>`): b1 to b12, among them (b12: the arms' rule, by the recorded ending and by hands put anywhere): 120 looks from the ending's recorded moments (level, turned, down, leant
10 cm), 417,142 pixels of gear and legs today, none with the word, the arms' to the pixel as they were; a depth under every pixel of colour and none
without one; the whole recording, one change; 35,000 places of the camera about him standing as recorded in play, and sitting, leaning back, on his back and stooping as the films
have him (those made after the films, not recorded): left out at none; the fight by its own log's times: left out of none of its pictures, the ending as it was.

**To see in the game**: the ending with `dimabody 1`, the head level, down 35 and turned; then the mission's other scenes with it on (the car, the
machete, the wire, the lift, Vladimir's death): each "scene over" line must say left out of 0.
