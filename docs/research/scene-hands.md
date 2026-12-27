# His hands, his neck and what he holds in the game's scenes

Read on 2026-12-23 from the game's own files: the 140 first-person clips of the campaign's scenes (30 pictures a second), the clips of the men in them, and the meshes of the hands, the toy, the injector and the
dying man. And from two evenings' logs of the day before. What is proven here is proven on that data and by the offline tests; none of it had been seen in the running game when this was written.

The words, each on without a line in weapon.txt, 0 the old way: `scenehold`, `scenefocus`, `sceneneck` (2: see below), `scenestab`.

## 1. Arms at work are never left out (`scenehold`, src/scenehold.h)

`scenearms` leaves his arms out of a scene's picture where nobody was to see them: at rest, in a gun's hold without a gun, or both off the flat game's 55 degree picture. The third took the arms from under a toy
and off a rope. What the clips say: hands that only hang are open (second nearest fingertip 15 to 18 cm from the palm's middle) and nearly still; hands at work are closed (7.7 to 10.5 cm on the ropes) or on the
move. So off the screen they now stay while

- a thing known by its own mesh is his (the toy, the injector), to the end of that camera. The toy only from the picture on in which its middle is within 25 cm of one of his palms: at Fear No Evil's end
  Solomon holds the very same mesh up, 2.5 m from the player's tied hands, and there the arms stay out. Its place is the first three rows of its draw's own constants (the mod's copy of them), beside the scene's
  camera as the palms are; where they aren't (the game may send it by DrawIndexedInstanced, not known yet) the card is asked, four times a scene at the most. The log says by which call and how far off, or that
  it isn't his;
- a hand is closed: under 12.5 cm;
- a hand is on its way: over 25 cm a second for a twelfth of a second, and a quarter of a second after (by the clock, at any headset's rate), once a hand has closed or a thing was held in that camera's run. Open hands that only swing or push stay out as they were:
  the walk on the carrier (99 % of it off the screen, never a hand closed), the van's push.

The other two reasons are as they were. Anything else that rides with an open, still hand is only named in the log at the scene's end ("a thing rode with his right palm: N indices from M"): a rigid mesh whose
middle keeps its place in a palm, to 2 cm within 15, while that palm goes 6 cm. `scenehold 2` keeps the arms for it as well, for a look: it isn't the default, for what's tied to a prisoner's hands rides with
them too. Such a thing by DrawIndexedInstanced isn't seen.

Every scene of the two logs that had pictures without his arms, and what the rule makes of it. "Certain": the clip is known by its length and content. "By length": the likeliest clip. "By the rule": no clip found, so only what the
rule asks is said.

| Time | Length | Left out then | Now |
|---|---|---|---|
| 17:42:51, 18:14:00 | 100 s, the car ride | 5232 of 7195, 5217 of 7176 | by the rule: out while they hang open, in while one is closed and as it moves after that |
| 17:44:33, 18:14:15, 18:15:59 | 4.3 s | 115 of 308 | by the rule: in while a hand is closed and as it moves after that, else out |
| 17:58:43, 18:20:20 | 2.9 s | 172 of 210 | by the rule: the same |
| 17:58:54, 18:20:31 | 6.0 s, the stumble (by length) | 12, 7 | in throughout: both hands closed |
| 17:59:47, 18:20:59 | 14.3 s, the stairs' or the sluice's fight (by length) | 179, 181 of 1030 | in from the first closed hand on, which is most of it |
| 18:06:57 | 7.4 s, a gun drawn | 0 | the same |
| 18:10:35, 18:35:12 | 54.4 s, the archway | 2413 of 3917 | by the rule: his hands at work stay, hanging ones go |
| 18:15:43, 18:28:04 | 8.3 s | 547, 475 of 598 | by the rule |
| 18:36:16 | 21.6 s, the metro's fight (by length) | 66 of 1556 | in from the first closed hand on |
| 18:36:52 | 35.6 s, the ending | 2252 of 2517 | by the rule; Dima's body has a rule of its own there |
| 18:38:53 | 94.8 s, the toy dinosaur (certain) | 5616 of 6828 | in while the toy is drawn, to the camera's end |
| 18:42:30 | 3.4 s | 0 | the same |
| 19:08:41 | 6.3 s | 101 of 453 | by the rule |
| 19:09:49, 19:10:12 | 2.6 s | 27, 31 of 187 | as before, or nearly: gun to driver's seat and back (by length), open hands but for a few pictures |
| 19:11:10 | 6.0 s | 36 of 430 | by the rule |
| 19:17:18, 19:18:43, 21:48:34 | 2.6 s | 9, 14, 13 | the same two clips |
| 21:51:32 | 18.2 s | 27 of 1277 | by the rule |
| 21:54:14 | 4.5 s | 181 of 322 | by the rule |
| 21:55:48 | 92.7 s, the execution (certain) | 6602 of 6628 | out as before but for about 1 %: tied hands, open (16 to 18 cm) and at most 9 cm a second |
| 21:56:33 | 16.2 s | 1140 of 1165 | by the rule |
| 22:02:00 | 13.8 s, the rope (certain) | 858 of 983 | in throughout: the right hand is never opener than 9.3 cm |
| 22:02:57 | 16.3 s | 55 of 1171 | by the rule |
| 22:04:15 | 11.1 s, the kill with the knife (by length) | 70 of 803 | in nearly throughout: a hand closed in nine pictures of ten |
| 22:18:30 | 29.2 s | 70 of 2091 | by the rule |
| 22:37:36 | 1.4 s | 26 of 101 | by the rule; the gas mask's end pose is open, and goes up to a quarter of a second later |
| 22:47:19 | 82.8 s, the dying man (certain) | 266 of 5956 | in from the injector's first picture to the camera's end |

At a scene's end the log says how many pictures were off the screen, how many of those his hands were at work in, and why.

## 2. The focus on the toy (`scenefocus`, src/scenefocus.h)

The scene's own settings (level data `ve_sp_tank_dof_01`): focus distance 0, both scales 0, an amount to add of 50, faded by a track from 1 to 0.2 in 6.66 s and to 0 at 14.5 s. So the flat game has no focus there: a man waking up,
everything alike out of focus, the toy too. The headset takes the same numbers, each eye over its own picture; there's no fault to repair. The rule goes further than the flat game: while the toy is in the picture the blur is left off
what's nearer than 0.75 m and is the game's own from 1.6 m on. Its shader's depth is in metres (every shader of the game's that makes that texture divides the camera's near constant by the depth's distance to one).
After 14.5 s there's no blur in either. The logs name the shader once a session only, before this scene, so that it's this one that draws the scene's blur is read from the level's data, not seen.

## 3. The rope: his own neck before his eyes (`sceneneck`, src/sceneneck.h)

He goes down head first, the game's camera straight down for seven seconds, his body behind and above it. The headset's picture leaves a scene's pitch and roll out and keeps the way it faces; as he turns over at the edge the camera is
upside down for half a second, and that way came out half a turn wrong. By the clip: 7.2 seconds on end with the root of his neck straight ahead, 20 cm off, then a jump at the bottom. Now 0.2 s, and behind him for good from the picture
he's over the edge.

- The camera's own way doesn't count while it's upside down. Of the clips this changes the rope, 30 of 1617 pictures of the metro's fight (a whip of 156 degrees in it goes), the car's roof (178 degrees), one rat clip that is failed, some failed
  branches and 33 pictures of the helicopter's fight.
- With the neck as high as the eye or higher, the camera steeper than 60 degrees and the neck before the beam, straight ahead is brought round. The rope, three ropes in the lift's shaft of another mission, 16 s near the end of the last fight;
  no other clip.
- There the head's own way is taken off (a quarter of a second in and out) and his chest and legs aren't drawn, in colour or depth, both eyes alike (the word for a whole picture at a time): his arms alone to the shoulder.

In the other scenes with his body in them the head's way stays, but past 4 cm towards the root of the neck less and less, never 8 (no dead stop). As a scene ends what was held back is given back over a quarter of a second. That's less than was asked for: with the head's way taken off in all of them the picture would follow no lean at all in
the car's ride and the other scenes that are right today. `sceneneck 2` does it, for a look.

## 4. The adrenaline shot (`scenestab`, src/scenestab.h)

The clips of the player, the kneeling marine, the dying man and the injector in one frame, his chest's mesh on his bones: the injector's end stops 7.2 to 9.0 cm short of the chest during the whole press (pictures 334 to 418 of 2484), and the
glove's edge 13 to 14 cm. The gap is the game's own. The flat picture looks down along the injector and hides it. So the arms and the injector are moved together along the injector by that gap, eased over 0.2 s, legs and hips left where they
are; the glove stays 4 cm clear. The thump is the game's own knock of a plastic thing, lower; the buzz 0.06 s in the left hand.

## 5. The kneeling marine's hand

His clip has it so. His right hand lies on the chest from picture 650 to the end (22:46:18 on): fingertips' joints 0.2 to 1.2 cm from the skin, the palm's bones 2.2 to 3.8 cm over it, which is a palm's thickness; the fingers nearly side by side (3 to
16 degrees between the first and the last), unmoving. Before that, from 370 to 640 (22:46:08 to 22:46:18), it stands 6 to 21 cm over the chest, and his left hand 20 cm off with the fingers apart (up to 40 degrees). Man and marine are both things of the world, drawn by the same cameras: nothing
of the mod's lies between them, so there's nothing of the mod's to put right, and the cure of 4 doesn't touch it.

## 6. The knife that waits for its cue (`sceneknife`, src/sceneknife.h)

- **Seen** (2026-12-23, builds 65 and 88): in Fear No Evil's last scene a knife hangs in the air at the prisoner's right hip, 83 to 90 cm over the floor, 20 to 38 cm beside him, from the scene's first pictures on; some 65 seconds in, the
  killer's hand closes on it and draws it. It's the game's own: its clip has the knife wait there, past the edge of the flat picture. A head turned to the right finds it.
- **Now** it's left out, its shadow with it, from the scene's first picture until it has gone 3 cm or turned 6 degrees from where it first stood, and drawn from then to the scene's end. The space's origin going on by whole metres is no way of
  the knife's. A knife whose place can't be read for half a second is drawn as the game has it: nothing is left out that isn't known to hang.
- **Known by itself**: `animations/characters/sp/sp_tankb/killingmiller/knife_weapon_mesh`, 4380 indices from 0 (its colour) and from 4380 (its depth), in buffers of 17520 and 82576 bytes. The player's own knife has the same 4380 indices
  (`weapons/knife/knife_1p_mesh`), in buffers of 24600 and 111344. No other of the game's 4125 meshes has all four numbers.
- **Seen in the game (build 94, 2026-12-23): it hung there all the same.** In the scene's first picture it isn't where it waits yet (11 cm off); that place was taken for its waiting place, so it had "moved" two
  pictures later. Since then where it waits is where it has come to rest: under 4 mm from one picture to the next for thirty in a row. One that never rests in its first three seconds is in a hand already (a
  scene come into late) and is drawn.
- `sceneknifetest`: 10 checks (b1 with the first picture off, b5). **That not seen in the game yet**: the log says "Scene knife: the killer's knife waits ... at rest there after N pictures" and, as his hand has
  it, "moved after ... s" (some 60).

## 7. The stump of a sleeve where an arm is left out; a scene seen aside

- **Seen** (2026-12-23, build 88, a head turned to the right in Fear No Evil's last scene): his arms are left out, but at both shoulders a hollow piece of sleeve stands out, up to 24 cm long. In every scene that leaves them
  out, on every level with the Marines' or Dima's arms.
- **Why**: `hangarms.h` took the bones 45 and 118 for the collars, which stay the chest's. They are the upper arms' own first bones; the collars are 44 and 117 (`armlevels.h` PartOf, arms-by-level.md). The upper half of the
  upper arm's cloth stayed as the scene has it. `hangarmstest` f3 holds the numbers against armlevels.h's now, and f1 what each draw is left with.
- **A scene turned aside**: whoever took the headset off with the head turned and put it on again with a scene going on saw that scene aside by as much, to its end (the fall from the tank filmed 95 degrees to the left): scenes are
  counted only while frames are asked for. After more than a second without, the scene takes its straight ahead again from the head as it comes back, as with a recenter (`xr_runtime.cpp` RenderFrame).
- **Not seen in the game yet**, both.

## 8. The bag over his head (`scenebag`, src/scenebag.h, scenebagdraw.cpp, scenebagrun.cpp)

- **Seen** (2026-12-23, build 88, Fear No Evil's last scene, its first three seconds): the bag he's under is a cloth held before the face, not a bag: the whole room with the man in white in it stands over its upper edge (14
  degrees up) and past its sides (45 to 53), from the first light on. On a flat screen it fills the picture nearly whole.
- **What it is**: `objects/sandbags/sandbags_single_mesh`, a loose sandbag, 56 x 43 x 15 cm, drawn by 420 indices from 0 (colour) and from 420 (depth), with buffers of 1680 and 3872 bytes; far off 144 from 0 and from 144, 576
  and 1440. By its own track it's still at (295.672 300.774 -1812.133) for 3 s, goes up by 1.007 m in the fourth and is gone. His eyes are at (295.83 300.91 -1812.13): 19 to 48 cm from it.
- **The repair** (on without a line; `scenebag 0` the game's way): from the bag's first draw at that place with his eyes within 0.9 m of it, everything farther than some 60 cm from an eye is black in that eye's picture: a mask
  of it from the eye's own depth as its picture goes out (`gripicon::AlsoEyes`, the second of its two places), black laid over both eyes' pictures once the second is on the window, under the HUD and the subtitles. The
  farthest of the depths round a pixel counts, so that no bright line stands along the cloth's edge. Whatever way he turns his head: with the bag out of his view its own time goes on.
- **As it's pulled off** the light comes in from below: what's lower than the bag's lower edge is seen, twelve degrees soft to each side, the dark goes up with it and is gone 3.7 s into the scene. The bag's place is read from
  its own draw, so a halt of the game doesn't open it early. An eye with no mask yet (the scene's first picture) is black whole.
- **The log**: "Scene bag: the bag is over his head, 21 cm from the middle of his eyes ..." and "Scene bag: gone after 3.7 s, ... cm up: N pictures of it, its own place read in N of them ...".
- `scenebagtest`: 11 checks (r the rules, d the drawing on the software device: 28 million pixels by the rule, w the wiring). **Not seen in the game yet.**

## 9. The knife by the scene's time, the bag's dark after the right eye's own blur (2026-12-23, evening)

The run of 15:23 to 15:37 (build 99, answers_scenes2.md) showed both of 6 and 8 half right:

- **The knife** (`sceneknife.h`): left out till it moved, so the man's fist held nothing from 63 to 81.5 s (his hand is at it from 60 s on, closed by 65, and holds it still where it hangs), and after a halt of
  a second the scene had it 13 and 29 cm off for a few pictures: taken for the hand, it hung there again. Now by the scene's own time: drawn from 60.3 s after the scene's first picture on (`kTaken`). His hand
  has just come over it then and the scene's camera turns away from both till 60.8 s. The scene goes by the clock through a halt (63.17 and 63.16 s in two runs, one with a halt of 1.1 s before); the pause
  menu's time doesn't count. Its own way counts only as a fallback, half a second of it in a row.
- **The bag's dark** (`scenebag.h`): right in the left eye, in the right eye the room stood round the cloth. It was laid as the right eye's picture came onto the window, and the second view's own depth of
  field is drawn after that (`overlay.cpp`, viewPass). Now, if the first view drew passes of its own this picture, the right half waits till the second view has drawn its (`LayBagRest`), at the latest for the
  first piece of the HUD. A picture that goes out without it is counted and said in the "gone after" line.

`sceneknifetest` b1, b2, b6, b7; `overlaytest` o47.

**Seen in the game on build 103 (2026-12-23, 16:39 to 16:44, the whole scene from the last stand on, both eyes filmed, S\army\k2fne95\film_k103).** The bag: dark all round the cloth in both eyes from the
first picture till it is pulled off (258 halves laid in 129 pictures, the right eye's never late), the room whole in both the picture after. The knife: nowhere at 40 and 58 s, in the fist from 62.4 s on through
81, no gap; but it came 1.7 s too early, hanging in the air 10 cm beside his open hand: 60.3 s was read off a film in which it wasn't drawn. `kTaken` is 62.15 s since: the ring of its handle in the hollow of
his closing hand. The two runs laid side by side (15:35 and 16:42) are within 0.05 s of each other at every moment, though one of them was halted sixteen times: the scene goes by the clock. The later moment
isn't seen in the game yet.
