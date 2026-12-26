# The player's own hands in the jet's back seat

Going Hunting (Levels/SP_Jet). The player sits in entry 1 of `vehicles/f18_sp03/f16_sp_ride_Mesh`; for the bombing run the game moves him to entry 2 (the
pod). His own tracked hands are shown everywhere but in the game's scripted scenes; in this seat there were none: in flight nothing was seen, on the deck the
pilot's own glove lay on the left console, in the scripted shots her arms and legs were drawn right.

Code: `src/pilotarms.h` (her draws and their bones), `src/seathands.h` (hands onto any first-person arm mesh: for the tank's seat too), `src/jethands.h` and
`src/jethands.cpp` (when, weapon.txt, the lines), `DrawPilotArms` and one route in `src/skin.cpp`, `SeatHandsStep` and `JetHands` in `src/hands.cpp`,
`pouch::BodyOnly`. Tests: `tools/pilotarmstest.cpp`.

## 1. The game does draw her arms in free flight

`build\logs\bf3vr_1218_jetv1_pilot.log`, 13:02:49 to 13:03:01, weapon.txt `fpbatchlog 1`, the back seat, the player's own camera, no scripted shot:

- four uploads of first-person per-view constants (352 bytes) a frame, two an eye; the field of view already the picture's (105.9 degrees), so the FOV fix
  has nothing to widen there and its count ("first-person views a frame") says 0;
- five draws, each as often as the others, each for each eye, every frame, stencil reference 2, the per-view block bound to each the one uploaded last on that
  thread:

| Draw (index count / first index, base 0) | Pass | What | Bones |
|---|---|---|---|
| 37773 / 44151 | depth | the body with the left arm and hand | 55 |
| 6378 / 81924 | depth | the rest of both hands, the right arm | 41 |
| 15939 / 0 | colour | the legs, the chest | 28 |
| 18390 / 15939 | colour | the sleeves and both gloves | 55 |
| 9822 / 34329 | colour | the harness | 8 |

They are the five sections of the first LOD of `characters/arms/arms1p_femalepilot/arms1p_femalepilot_mesh`, no more and no fewer (`gamesounds --mesh`).

Why they weren't seen isn't proven. The batches' origin stood 3 m from the camera and jumped with the jet (95 m/s): bones made for an earlier origin than the
view's land metres behind the head. It doesn't matter for what is built: her bones aren't used.

So no draw has to be made up and none kept from before (the two ways planned first): a checkpoint loaded straight into flight has them like any other run.

**They are drawn wherever the head looks** (played on 2026-12-21 from the dogfight's checkpoint, `jethandslog 1`: the head straight ahead, 45, 90 and 150 degrees
left, 90 and 150 right, 60 up, 40 down: ten draws a frame each second, half for each eye, none missing). So the mod never has to draw them itself there.

## 2. What each bone is drawn by

All first-person arm meshes number one skeleton alike (docs/research/dima-arms.md, section 3) and share one bind pose, so a bone's number says how it is drawn,
whichever mesh it is in: `seathands::PartOf`, checked entry by entry against the roles and forearm maps `skin.cpp` has for the Marines' six rows (`p2`).

- a hand's bone: the glove at its controller times the bent finger (`handpose::Pose`, `PoseRight`), the same as empty hands on foot;
- the forearm's bones 47, 48, 49, 77 and 120, 121, 122, 150: the arm solved from the hand (`armik.h`);
- 45, 46, 118, 119 the upper arm, 44 and 117 the collar;
- the body's (6 to 9, 14 to 18, 21, 29 to 33, 36), and on this mesh 80 and 81, the neck and the head (the suit's collar, 1.55 m up in the middle): on one point
  between the shoulders, so their triangles have no area. (On the Russian arms 80 goes with the left collar: `dimaarms.h`. Here it's the neck.)

Her gloves' fingertips lie where the Marines' do in the bind pose, within 4 mm (`p12`; the finger roots' vertices' middles differ by up to 16 mm, all of it
between the back and the palm: the Marines' glove has pads on its knuckles), so the mod's finger poses fit hers as they are. Her sleeves are whole from the
wrist to the shoulder: `pilotarmstest --dump <folder>` draws the posed arms from the head, the side and above, beside the Marines' on the same hands.

## 3. Where they are drawn

The hands are made in the head's space. A draw's bones are wanted in the batch's own space. The draw's view says where that is: its camera's rows R (right, up, back)
and eye E, read back from the 352 bytes (`viewturn::ReadPerView`). For the picture's eye at x along the right from the middle of the head:

    head's space to the draw's = [ R's rows as columns | E - x * right ]

The view then undoes exactly that, so a hand lands at the controller whatever the view's turn or place: whether both eyes' views stand in one place or each in its
own, whether the view looks along the head or, as here, along the seat's gimbal (`camera.cpp` leaves the weapon camera's rows alone in a jet seat), and however
the batch's origin jumps. `p5` puts it through the draw's own view-projection for 48 views an eye.

Which eye a draw is for: `eyeorder::Eye`, by the eye pictures already put on the window.

**The head turning.** The hands are measured from the head the next picture's view build is taken to have; a picture drawn from another build after all (one
missed, the views built twice, one drawn again) needs `camera::HandsOffDrawn`'s correction, as the guns do. That needs the picture's build known, and on foot its
first upload tells it. In this seat it didn't: a picture begins with her depth view (`f4N20N65N4f8N2...` an eye, `bf3vr_1218_1006_jet_study.log`, 09:57:10), whose
rows are the seat's gimbal's and fit no build's turned camera, and the first main view comes after her two depth draws. So in such a picture the left eye's depth
was drawn without the correction and its colour, and all of the right eye, with it: at 120 degrees a second some 12 mm apart at 40 cm, the colour failing against its
own depth. Two things now:

- `camera.cpp` keeps each build's game camera as the game made it too, and in the jet an upload with those rows names the build (`OfBuild`). The game makes the
  first-person views from that very camera (0.00 degrees apart as uploaded in every line of the body lock's in the logs of 2026-12-18 and 21), and in flight two
  builds one after the other have it alike to that measure in 0.04% and 1.1% of cases (21,703 and 14,197 pairs, `jetflight\v2_flight_1221.log` and `v3`), so her first
  view tells the build before her first draw. Read from scripted shots' uploads, where that measure was taken; in free flight the log's count shows it (below).
- `jethands::Place` takes the correction (and whether the picture is a shot's) once, at her first draw of a picture, for all ten: whatever is known when, never one
  pass on one pair of hands and the next on another. Not known by then: that picture's hands whole, a head's step late.

`p13` runs the module's own `Place` through 200 pictures with the head turning at 120 degrees a second, 90 of them drawn from another build than their hands were
made for: 0.02 mm the most off. The per-second line says "of the pictures N known by her first draw, M put right for another head": N should be all of them.

Her view's rows are the seat's, not the head's: whatever her shaders light by the view's rows would be off by the head's turn in the seat. With the head near
straight ahead the light is right (grey by day, red in the missile warning's, darker low in the cockpit); with the head turned 90 degrees it hasn't been looked at.

## 4. When

| The picture | Her draws |
|---|---|
| the player's own camera, a hand seen | on the player's hands |
| ... one hand not seen | that hand and its arm folded away |
| ... neither seen | not drawn |
| the game's scripted camera (`camera::DrawnScripted`, `input::InCutscene`) | the game's |
| the mod's hands off (F8), `jethands 0` | the game's |
| the pod seat | the game's (nothing of them is in that picture) |

The hands go on being made through a scripted shot, so the first free picture after it has them. Whether a picture is a shot's is its own view build's to say, known by
her first view (section 3): by the newest build's (`camera::BodyTurnWanted`, still asked where the picture's own isn't known) the hands had gone one picture
before the cut whenever the shot's first cameras were built before the last free picture was drawn (`p14`).

**The deck's prompts** (both runs of 2026-12-18 from the mission's start, `bf3vr_1218_jetv1.log` and `bf3vr_1218_jetv1_pilot.log`, their "QTE: the game awaits" and "Views:
the game draws from a scripted camera" lines): each of the three E prompts in the seat goes to the game's scripted camera at once (3.5 s, 3.2 s, then the launch and the
climb, 112 s), so what she does with her hands there is the game's own, shown whole. Between them the camera is the player's (12:49:11 to 12:49:14, 12:49:18 to
12:50:13, 12:50:16 to 12:50:41): the player's hands. Only the two prompts for the trigger in the last of these (12:50:23, 12:50:28) are answered through the player's own camera:
if the game moves her hands for them, the player's cover it. Not seen yet.

With the mod's hands off (F8) the log says so: "Jet hands: off (the mod's hands are off: the game's arms there)". A mesh dump of her draws ("dump 18390 15939") works
with the hands on too: the dump's check comes first.

## 5. weapon.txt

- `jethands 1` (the default, no line needed), `jethands 0`: the game's arms as before;
- `jethands 2`: a test, both hands held still 40 cm ahead of the head with no controller read;
- `jetwhole 1` (the default, no line needed): her whole body in the seat with those arms on it (chapter 10); `jetwhole 0`: her arms alone, as before;
- `jethandslog 1`: a line a second: what became of her draws, how many for each eye and section, where the head looks, where each eye sees each palm.

## 6. For the tank's seat

`seathands.h` knows nothing of the jet: give it the seat's draws (their bones from `gamesounds --mesh`), the hands from `SeatHandsStep` and the draw's view.
What is the jet's own is `pilotarms.h`'s table and `jethands.h`'s rule for when.

## 7. Seen in the game (2026-12-21, the dogfight's checkpoint loaded straight into flight, no headset, the stand-in's controllers)

- both gloves whole with their thumbs up, the sleeves whole to the shoulders, no hole between depth and colour, nothing doubled; each palm 0.064 m apart in the two
  eyes and alike in height and depth;
- the scripted shot at the checkpoint's start: the game's arms, then the player's hands as soon as a controller is tracked, no wrong frame;
- the graphics card's frame the same with `jethands 0` and `1` within the scene's own swings (12 to 15 ms).

Not looked at yet: the head turning while it's filmed (section 3), the last picture before a shot and the first of it, the deck before the catapult, the pod seat and
back, the light with the head turned well away, a headset with real controllers.

## 9. Her body in the game's own shots, and her sleeves over the stick (`jetbody`, src/pilotbody.h; 2026-12-23)

In the jet the body is a picture round one place: the eye of who sits upright. In the shots the game plays by itself (the climb in, the takeoff, a dogfight's start, the way home) a head bent 17 cm down
comes into it: the vest torn open right before the eyes, three times of three. So:

- `pilotbody.h` has her outside as rings of points in her own bind pose (from `arms1p_femalepilot_mesh`), carried by the shot's own bones. Each picture and for each eye by itself: how far ahead along the
  look the nearest of her is. Under 8.5 cm her body is folded away onto her shoulders (`Why::kAtBody`), her arms stay; it comes back after 0.4 s farther than 12 cm. The collar's own rings are open at the
  throat and don't count there.
- The same fold in the seat's own pictures (his own hands): 24 points of the sleeves hang partly on the chest's bone 9; folded to one place far from the shoulders they were torn into a strip across the seat
  as an arm reached for the stick. Now every bone of the trunk goes onto the line between the two shoulders' ends.
- `jetbody 0`: as before. With `jethandslog 1` the log says once a second `in the game's own shot her body comes to N cm ahead of the eyes in the picture (under 8.5 it's left out)`.
- Offline: `pilotarmstest` p10, p11. **Not seen in the game yet.** Left: on the walk over the deck one sees through her open collar onto the deck for some 8 s (the mesh is open there).

## 10. Her whole body in the player's own pictures (`jetwhole`, src/jetwhole.h; 2026-12-23)

Before, two sleeves on the player's hands were all of her there; the cockpit's own mesh has an empty seat (no legs of its own to be doubled).

- **Where she sits.** Her cockpit clip (CockpitTakeoff1p) poses the whole body, and through all of its 620 pictures the hips, legs, spine and shoulders are still. Its bones with the clip's
  AITrajectory are the jet mesh's own frame (x to her left, y up, z to the nose): her eye (0, 1.465, 3.172) is the seat's, her hips 73 cm under it. `tools/ant/pilotseat.py` writes the 20 bones to
  `src/jetwholepose.h`. They go into the head's space by where the headset's room stands in the jet (`jetgripsrun::RoomShift`, noted with each picture's eye) and from there into the draw's as the
  hands do: fixed to the jet as a hand on a grab handle is, whatever the head, the roll and the draws' origin do.
- **Her trunk follows the head.** The spine from the hips to the neck turns by where the player's neck (7.5 cm under and 8 cm behind the eyes) is against hers: to 45 degrees ahead, 14 back, 26 to a
  side. Lower than that, it shortens (to half; to 0.74 only, as at first, it sank 20 cm into her hips with the head 40 cm down, and the straps round her thighs folded over themselves), then sinks; then it sinks on till no point of her outside (`pilotbody.h`'s rings, its front too) is within 12.5 cm of an eye. A function of the head alone: no
  state, so nothing blinks. The legs never move. Only with an eye still within 7.5 cm would she be left out, her arms as before; over the whole seat's room (26,460 heads) that never happens.
- **Her arms.** The solved forearms and gloves aren't touched. The upper arm turns about the elbow it had to her shoulder's joint. That elbow is solved from the mod's own guess of the player's body, which
  turns with his head (pouch.cpp: at once past 35 degrees, all the way at 5 degrees a second), and hers doesn't: looking 90 degrees aside the elbow can be 4 cm from her joint. Her shoulder gives up to
  6 cm (turned less far, the sleeve isn't pinched at a sharp elbow), then the upper arm is as much shorter as the elbow is nearer (seen along itself, or behind the vest; held at 0.75 as at first its
  top stood out behind the vest as a stump, 8 to 20 cm off), never longer. Only an elbow farther from her than an arm is long takes the sleeve's top out of her armhole: mostly the left hand on the
  right handle with the head turned far right, up to 23 cm, on the side he looks away from. The collar's bone goes with the arm's end.
- **The open rings.** The mesh is open at the throat, both armholes and both sleeves' tops; the flat game never looks into them. `tools/ant/pilotlids.py` closes each with the least area of triangles over
  its own points (81 in all, 71 triangles, `src/jetwholelids.h`), drawn right after the draw that has the ring with the same bones: in the suit's and the sleeves' colour from a buffer the card fills with those points out of the game's own (`src/jetwholefill.h`; the mod holds only their numbers; their
  places on the texture drawn together inside one triangle of the cloth beside), in the body's depth draw from that draw's own, so each colour has its depth (`src/jetwholedraw.h`).
- **Controllers.** One not seen: that arm is gone from her shoulder on. None: her body alone. A hand seen with no arm solved from it (`arms.txt` "off"): her arms alone, as before.
- **Shots.** In the game's own shots nothing is changed (chapter 9). In the takeoff's shot, for as long as the hands stay the player's, her body is what the game sent for that very picture's depth draw, the
  arms joined to its shoulders; with an eye right at it, her arms alone (decided once a picture, for both eyes).
- `jetwhole 0`: as before. The log says once as she's first drawn how far her hips and collar are from the eyes and each shoulder from its elbow, and why she isn't drawn if she isn't.
- Offline: `jetwholetest` (`--look`: her real mesh so in the cockpit's from both eyes and from beside; red is a back face, what one would look into; `--near`: the mesh's own nearest point ahead of an eye),
  `pilotarmstest` p16 to p18. **Seen in the game on 2026-12-23** in the seat, through the takeoff and in the air, both eyes. Not looked at yet: after a checkpoint is loaded again, and its cost in the game.
- Left: at a sharply bent elbow a sliver of the sleeve can show its inside (some 50 of 410,000 points of a picture at the worst; turning the upper arm about itself to the elbow's hinge doesn't help).
