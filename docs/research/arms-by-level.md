# The player's arms, level by level

Every first-person arm mesh a campaign level gives the player, what of it the mod draws on the player's own hands, and where it falls short. Read from the game's
files on 2026-12-21; the numbers are checked again by `armlevelstest` (tools\armlevelstest.cpp), which holds the same tables as src\armlevels.h.

## Where each number comes from

- Which meshes exist: `gamesounds --ui arms1p` (every resource of the game with that name). Only seven arm MeshSets exist, all under `characters/arms/`; the many
  other names there (`_desert02`, `_urban`, `_miller`, `_dima` ...) are other textures on the same meshes.
- Which level has which: the level's own bundle listing (`levels_sp_*`), its arms' MeshSets; and the player's kit of that level
  (`gamesounds --dump customizations/ushumansp`), whose first piece of clothing (`Visual`) names the arms worn with it.
- The draws, vertices, bones and their order: `gamesounds --mesh characters/arms/<mesh>`: each section's index count and start (what the mod knows a draw by),
  its vertices, and its palette's list of skeleton bones. The first LOD; every recording of a level played so far drew that one.
- What the mod makes of a draw: the mod's own code run over those sections (`armlevelstest` a2, a4).

## The levels

| Level | Mission | The player's kit wears | Arm mesh | The mod |
|---|---|---|---|---|
| SP_New_York | Semper Fidelis | us_upperbody05(_finale) | black_bare_cuff, then black_bare | the bare arms' way (barestate.h, barehold.h) |
| SP_Earthquake | Operation Swordbreaker | marine_upperbody_01 | bareglove03 | the rows (skin.cpp kArmDraws) |
| SP_Earthquake2 | Uprising | marine_upperbody_earthquake_01 | bareglove03, dirty texture | the rows |
| SP_Jet | Going Hunting | sp_casey_body | femalepilot | none in this file: the seat has a way of its own (below) |
| SP_Bank | Operation Guillotine | marine_upperbody_01 | bareglove03 | the rows |
| SP_Paris | Comrades | rus_upperbody_01 | rus | Dima's way (dimaarms.h) |
| SP_Tank | Thunder Run | sp_us_tankcrew_upperbody01 | bareglove03, Miller's texture | the rows |
| SP_Tank_b | Fear No Evil | the same, then marine_upperbody_01 (kit SP_Valley) | bareglove03 | the rows |
| SP_Sniper | Night Shift | marine_upperbody_01 | bareglove03 | the rows |
| SP_Valley | Rock and a Hard Place | marine_upperbody_01 | bareglove03 | the rows |
| SP_Villa | Kaffarov | sp_rus_dima_fullbody01 (the jump too), then marine_upperbody_01 | rus, then bareglove03 | Dima's way, then the rows |
| SP_Finale | The Great Destroyer | us_upperbody05_finale, us_upperbody05 | black_bare_cuff, then black_bare | the bare arms' way |

`arms1p_femalepilot_mp` (1752 from 0, 10902 from 1752, 7728 from 12654, 4926 from 20382) is in four levels' bundles (Swordbreaker, Guillotine, Fear No Evil, Going
Hunting): it is worn by the helicopters' own pilots, never by the player. `handcuff_object` (3492 from 0, 3492 from 3492) is the chain and its open cuff on the two
bare-arm levels, no arm.

No level gives the player an arm the mod doesn't know, but the pilot's: ten of the twelve levels never needed anything new. The levels not yet played in the
headset (Uprising, Guillotine, Fear No Evil, Night Shift, Kaffarov) wear meshes the mod has drawn elsewhere, to the byte: their arms work from the first second.

## The meshes

Counts are index count @ start index. All base vertex 0.

### arms1p_bareglove03 (the Marines', Miller's, Blackburn's in Uprising and after): gloves, bare forearms with a watch, short sleeves

| Draw | Stride | Vertices | Bones | What |
|---|---|---|---|---|
| 8529 @ 0 | 48 | 2418 | 14 | the chest and both short sleeves |
| 4506 @ 8529 | 48 | 1073 | 17 | the legs |
| 2016 @ 13035 | 48 | 390 | 18 | the bare forearms, elbow to wrist |
| 13755 @ 15051 | 48 | 3304 | 45 | both gloves, the cuffs |
| 21189 @ 28806 | 16 | 3826 | 55 | the body's depth pass |
| 7617 @ 49995 | 16 | 1372 | 39 | the hands' depth pass |

### arms1p_black_bare and arms1p_black_bare_cuff (Blackburn on the train and in New York): bare hands, sleeves rolled above the elbow

| Draw, no cuff | Draw, cuffed | Stride | Vertices | Bones | What |
|---|---|---|---|---|---|
| 7545 @ 0 | 7545 @ 5604 | 48 | 1750 | 14 | the legs |
| 5604 @ 7545 | 5604 @ 0 | 48 | 1242 | 13 | the torso and both rolled sleeves |
| 222 @ 13149 | 222 @ 13149 | 48 | 92 | 7 | a strip of cloth over the shoulders |
| - | 2682 @ 13371 | 48 | 668 | 4 | the cuff round the right wrist |
| 18108 @ 13371 | 18108 @ 16053 | 48 | 3408 | 52 | both bare arms, fingertips to past the elbow |
| 23664 @ 31479 | 26346 @ 34161 | 16 | 4098 / 4573 | 57 | the body's depth pass |
| 7815 @ 55143 | 7815 @ 60507 | 16 | 1316 | 21 | the right hand's depth pass |

### arms1p_rus (Dima): gloves, long sleeves

| Draw | Stride | Vertices | Bones | What |
|---|---|---|---|---|
| 6759 @ 0 | 48 | 1928 | 1 | the vest |
| 9684 @ 6759 | 48 | 2192 | 42 | the gloves, the wrists |
| 4890 @ 16443 | 48 | 1044 | 29 | the bare fingers |
| 6039 @ 21333 | 48 | 1536 | 17 | the legs |
| 3882 @ 27372 | 48 | 748 | 20 | the sleeves |
| 22194 @ 31254 | 16 | 4212 | 53 | the body's depth pass |
| 9060 @ 53448 | 16 | 1626 | 38 | the hands' depth pass |

### arms1p_femalepilot (Going Hunting): gloves, a flight suit's long sleeves

| Draw | Stride | Vertices | Bones | What |
|---|---|---|---|---|
| 15939 @ 0 | 48 | 3297 | 28 | the suit's body and legs |
| 18390 @ 15939 | 48 | 3800 | 55 | both sleeves and gloves, shoulder to fingertips, one draw |
| 9822 @ 34329 | 48 | 2556 | 8 | the harness |
| 37773 @ 44151 | 16 | 6666 | 55 | the body's depth pass |
| 6378 @ 81924 | 16 | 1185 | 41 | the hands' depth pass |

Its vertices are laid out otherwise than the others': the normal 16 bytes in and the place on the texture 32 (the others' 20 and 36). Nothing in the mod reads those
in the game; a tool that draws the mesh has to.

## The bones

Every mesh numbers one first-person skeleton alike, and its bind pose is one: skeleton bone 50 is the left palm in all of them. What differs is only the order the
bones come in within a draw's palette. The left arm: 44 (and 80, 81) the collar, 45 and 46 the upper arm, 47 and 77 the forearm's elbow end, 48 and 49 its two twist
bones, 50 the hand, 51 to 74 the palm and fingers. The right: 117, 118 and 119, 120 and 150, 121 and 122, 123, 124 to 147. (`armlevels::PartOf`.)

So a hold fitted on the Marines' gloves puts every other mesh's finger bones in the same places; there is no finger or thumb in another order and none missing, and
no joint is anywhere else. What does differ is the flesh round them. Against the Marines' gloves (`armlevelstest fingers`; the middle vertex of each finger bone's own,
its distance from the finger's joint line):

| Mesh | Thickness, on average | From | To | Finger's length, the most |
|---|---|---|---|---|
| Blackburn's bare hands | 3.4 mm thinner | 5.1 thinner (the middle, ring and little fingers, their middle and last joints) | the same | 4.7 mm shorter (the left ring finger) |
| Dima's | 1.7 mm thinner | 5.5 thinner (the last joints, bare through the glove; the palm side is the glove's) | 1.4 thicker (the left ring finger's middle) | 2.9 mm shorter (the thumbs) |
| The pilot's | 0.3 mm thinner | 2.3 thinner | 2.4 thicker (the left middle finger's knuckle) | 2.5 mm longer |

What that means for the holds: on Blackburn's bare hands no finger is thicker than the glove's, so a hold clean on the Marines' stays clean, but a finger fitted to touch
stands 3 to 5 mm off what it holds. On Dima's nearly every joint is thinner; the left ring finger's middle, 1.4 mm thicker, is the one place a hold clean on the gloves could
go deeper. These are each joint's middle, not a check of any one hold. The holds themselves are not changed here.

## The recognition, mesh by mesh (what the mod's own code makes of each)

- Marines': all 6 draws by the rows; every wrist bend (60 degrees each way, 30 across, 80 of twist) without a seam opening; the longest an edge grows 14.5 mm at the
  wrist.
- Blackburn's: all 13 draws by barestate.h; barehold.h's tables name the same skeleton bones as the files; seams closed, 8.8 mm at the wrist. **Fell short in one
  way:** see below.
- Both also posed whole by skin.cpp's own rows (the role strings, the left hand's, the right hand's and the forearms' maps, read from its text; Dima's through
  dimaarms.h's sources): all 13 draws, the depth passes and the body with them, 25,669 vertices, each where the skeleton's own numbers put it (`armlevelstest` a11).
- Dima's: all 7 by dimaarms.h; at one place inside the left wrist two layers part 4.5 mm with the hand bent 60 degrees, the game's own weights. It is where the watch's
  strap, which stays with the forearm, meets the skin, which goes with the hand: from the worst of 216 places all round, 30 cm off, a gap of 11 square millimetres shows
  there bent, 2 straight (a12; close up in `dima_wrist.png`). The mesh has it so itself, so it is left as it is.
- The pilot's: none of its 5 draws by any of the three. Posed by the same bones it comes out whole (seams closed, 12.2 mm at the wrist), so nothing in it stands in the
  way. Its hands in the jet's back seat are the work of another file (pilotarms.h, jethands); on foot the level is a scripted walk of about 70 s in which the
  game's own arms play, and there are no guns.

## Full arms on the bare-arm levels

On Semper Fidelis and The Great Destroyer the arms are bare to above the elbow by the game's own design, and the sleeves are there: rolled up, in the torso's own draw
(5604 indices). They have been drawn on the player's arms since 2026-11-18, so the arm is whole up to the shoulder while the hand is within the arm's reach. Beyond it
(the shoulder has to be brought along more than 12 cm: a hand held far ahead, an arm raised) the sleeve was taken off and a capped forearm was left, cut at the elbow.

No other mesh is needed for full arms: a matching one doesn't exist (the Marines' short sleeves are of another uniform and end over other bones' cloth; the pilot's and
Dima's have gloves in the same draw or another colour), and Blackburn's own sleeve is the right one. What was wrong was only that it was taken off.

`weapon.txt "armsall 1"` keeps it on: past the 12 cm, within a fifth of a second, the sleeve lets go of the chest and closes behind the arm's own armpit, the shoulder round
over it (src\armlevels.h); it goes back on the chest within 10 cm. By time and not by distance: tied to the distance, a hand held out where the shoulder is brought along 14 cm had
the cloth flap up to nine times as far as the hand swayed; now 0.9 mm a frame for a sway of 5 mm. Only a hand flung out (2 m/s) is followed by the distance: the end then
closes in two or three frames, up to 19 cm in one.

It is left out, the forearm alone as with the word off, while an eye is within 14 cm of that upper arm's line (back beyond 17): a hand reached up or across the face brings the
upper arm onto the line of sight, and the sleeve covered up to 87% of an eye's picture. With that the word adds 22% at the most (`armlevelstest` a10, `cover` for the table). The torso has no back: its cloth ends in an open edge down behind each armpit, and closing it on the middle of that edge is what shuts it. Off by default until it has been filmed. Within 12 cm nothing changes, to the bit.

What can't be had from the game's files: a longer bare upper arm. The bare arms' own mesh ends just past the elbow, under the rolled sleeve, so without the sleeve
there is nothing to draw above it.

## The pictures

`armlevelstest draw <folder>` (with `textures <folder>` of `gamesounds --ui arms1p`'s bitmaps for the skins): one sheet a level, both arms as the mod poses them, above
from the eyes, looking down, from the side and from ahead, below the hand's back, palm, side and tips; and the sleeve beyond the reach, the word off above and on below
(`armsall_*`); Blackburn's handcuffed arms (`_cuffed`), Dima's sleeves with `dimasleeve 1` (`dimasleeve.png`) and his left wrist close (`dima_wrist.png`). All looked at on
2026-12-22. Every hand, wrist, watch, cuff and forearm is whole on every mesh. Two things stand out, both at the shoulder's end and both
known:

- Dima's sleeves end in open, pointed cloth at the shoulders (Comrades, Kaffarov's first half). `dimasleeve 1` (src\dimasleeve.h) closes them, round and in his own
  cloth from every side (`dimasleeve.png`: 0 above, 1 below); the level's sheets don't have it on, and it is still off without its line. The pilot's suit ends the same way; the mod doesn't draw it on foot.
- With `armsall 1` the end of Blackburn's cloth hangs a little ragged behind the arm for the fifth of a second it takes to let go; then it is closed and round.

## Not done here

- The body in a seat (`seatfold`) knows the Marines' body draws only. No level seats a player who wears Dima's or the bare arms with a gun, so nothing shows.
- The holds one by one on Blackburn's and Dima's hands: lane fits-1221's own tool (tools\holdsweep.cpp there) measures every hold on all three meshes' skins, both hands.
- Grenades, magazines and guns held in Blackburn's bare hands use the holds fitted on the gloves (3 to 5 mm off, above).
