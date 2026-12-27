# The grip icon: the game's blue prompt with a controller in it, and [GRIP]

Built 2026-12-21/22: `src/gripicon.h` (the rules, pure), `src/gripiconart.h` (the picture, made by code), `src/gripicondraw.cpp` (the drawing on the card),
`src/gripicon_run.cpp` (the game's side), test `tools/gripicontest.cpp`. The look is the owner's choice of 2026-12-21, variant 2 of the drawings: the glowing
ring, the controller large inside it with its grip lit and a small arrow beside it, [GRIP] under the ring. **None of it has run in the game yet.**

## The words (weapon.txt)

| Word | With no line | What it does |
|---|---|---|
| `gripicon N [size]` | **2** | 0: the game's own prompts, nothing drawn, nothing hooked for it. 1 or 2: on. The second number its size, 0.7 to 2 (1) |
| `gunsign 1` | **0** | the sign over a gun on the ground too. 0: neither the mod's nor the game's own there; a grip takes the gun as ever |
| `gripiconlog 1` | 0 | each prompt said as it comes, and what the drawing costs the processor every 500 pictures |

With it on and the eyes drawn, a prompt left to the game (below) reads GRIP or TRIGGER, as `gripprompts 1` has it. A `gripprompts 0` written in weapon.txt
stands: the icon draws its own prompts, and whatever is left to the game keeps the game's keys. On one flat picture (no headset) nothing of it shows.

## What is the mod's, what stays the game's

| Prompt | Icon | How the game's own goes |
|---|---|---|
| A use point on E or R (a door, a breach, the AT4, a vehicle's way in) | [GRIP], once | its tag isn't drawn at all: ring, box and words. A tag not asked for in a picture is taken off by the game itself |
| A gun on the ground | **none** (`gunsign 1`: [GRIP]: a hand takes it at the squeeze, the hold is the button's) | the same: no ring, box or words |
| A launcher the level lays out for him (Javelin, SMAW, AT4, Stinger, by the prompt's own name) | [GRIP] | the same |
| A use point on Fire (the knife's stab, the trains' FIRE) | the same controller, its trigger lit, [TRIGGER] | the same |
| A jump prompt the grips answer (`jumpgrips`: the window, the train) | [GRIP], once | the same |
| A quick-time event with the game's clip | [GRIP], [HOLD GRIP] or [TAP GRIP], 1.2 m before the eyes | the clip gets its own "Reset": it hides itself |
| A quick-time event with no clip (the scripted singles below) | the same | there is nothing to hide |
| SPACE shown by the clip with nothing awaited that a grip answers (play's own Jump: the jump onto the train) | none | stays: a grip there presses nothing |
| Every other control (a jump by the stick, a crouch, A, B, X, Y) | none | stays as `controlwords` words it |

The words beside a prompt (BREACH, TO PICK UP M416) stand under the bracketed word: the game's own text in the game's own language, asked of its own table
of words once as the prompt comes, drawn in a font of the PC's (Bahnschrift, else Segoe UI, else Arial; the letters of GRIP, TRIGGER, HOLD and TAP are the
mod's own shapes and need none). The game's HOLD or PRESS isn't drawn for them, so it never stands twice.

## The view stays empty

The owner, 2026-12-22: "the only ones that should ever stay is like a QuickTime event, or like if you need to open a door", "I don't want a grip to pick up gun
icon to always appear". So:

- One sign at a time, never two. Of several asked for at once: the one nearest to where he is turned (the one up keeps its place by 8 degrees), and the next
  only once the last has faded. None of them while a quick-time event's icon is up.
- A use point's shows from 2 m along the ground (once up, till 2.3 m), or when the game has asked for it 5 s and he came no nearer (he may not be able to). A
  vehicle's and a launcher's as soon as the game asks: a vehicle's place may be its middle.
- Only while he is turned to it: 30 degrees sideways (once up, 36), up and down counted by half, less sideways for a thing near underfoot. So a door's handle
  40 degrees under his eyes at arm's length keeps its sign, and a door he has turned from loses it. Nearer than 0.8 m it is more, up to 50 degrees at arm's length
  (0.4 m aside): the wire's prompt stands above its box, 35 and 44 degrees off for who looks straight at the box from 0.45 m. Nothing is slid to the picture's edge.
- The gun's sign is asked in one place, `SignOverGun` in `gripicon_run.cpp`: whoever keeps what the player has been taught (`taught.h`, when it's there) answers it
  there. The mission's launchers and everything else on this page don't ask it.
- With the headset off (one flat picture) the game's own sign over a gun stays.

A prompt stays the game's, reading GRIP, when its place can't be read, when the icon's shaders or textures couldn't be made, when the last picture wasn't
two eyes', or when a menu is over the picture: the log says which, once each. Never two rings: a prompt is either taken whole or left whole.

A level gone from under a quick-time event's icon (a checkpoint loaded, a death, a film: half a second with no two eyes' pictures, or without the soldier
he had while it was up) takes the icon with it: the game's clip gets its "Reset" only as its next event begins.

## Its draws and the mod's own hook

`overlay::Draw` sees every small draw onto the window: an unblended one over all of it is an eye's picture (counted), a blended one after both is a piece of the
HUD (copied into the right eye). The mod's own draws at the Present look the same to it, so from `overlay::FinishFrame` to `NewFrame`, and round the masks as an
eye's picture goes out, they are passed by (`t_reissuing`). Before that the orange markers' two draws were counted as two more eyes' pictures, so the icon
never showed with the HUD up, and the left eye's icon was copied into the right eye. `tools/gripiconframetest.cpp` runs whole frames behind a hooked Draw.

## Where and how big

- At the use point's own place, worked out as the game's tag does it (the point's matrix, the offset in its axes, the height over it). Each eye draws it through
  its own camera as that eye's picture was built, so it stands at its true distance. It faces the middle of the eyes and stays upright.
- The ring is 11 cm across, held between 3.4 and 7 degrees of view (never under 2.2 whatever the size word).
- Hands and gun in front of it hide it: as each eye's picture goes onto the window, that eye's depth and stencil are read. What has the first person's mark
  (32, as depth3d.cpp's "mask 32") and is nearer than the icon is kept over it, and whatever is nearer than 25 cm, marked or not. (The first person is drawn at its
  true distance, z = 1.000003 w - 0.06 in the logs of 2026-12-22, not squeezed within 25 cm: by the distance alone the icon lay over the sleeve on the handguard.)
  Walls don't hide it (the game's own prompt isn't hidden by them either). No depth found: drawn over the hands,
  said in the log.
- A quick-time event's stands 1.2 m ahead in the middle of the picture and turns with the head, both eyes at that distance.
- Prompts fade in over 0.23 s and out over 0.18 s. A quick-time event's is at half on its first picture and whole within 50 ms.

## The three kinds

- **Once**: [GRIP], one arrow, the lit grip pulsing gently once a second.
- **Hold**: [HOLD GRIP], the ring filling white clockwise from the top with the share the game gives (0093AF20's word 5). Only a use point has one (008412C0 over its
  hold's length 0084CAD0), and those are the game's own: no grip answers a use point's hold (usepoint.h). A quick-time event's
  "hold" has [HOLD GRIP]. For a gun on the ground the caller (0093EECC to 0093F4AB) passes 0 all through, seen so in the sitting of 2026-12-22.
- **Tap**: [TAP GRIP], two arrows, the grip blinking 3.5 times a second and rings going outward in the same rhythm. Each press the game's own input shows
  makes the icon jump brighter.

One key after another: the icon stays for a quarter of a second after a prompt ends, its grip dark; the next prompt within that time lights the grip again
after 0.13 s, so a new squeeze is asked for without a blink. The end flashes (0.45 s, a ring of light); a miss dims and goes (0.3 s).

## Every quick-time event of the campaign

From the game's data (which triggers and fights each level has), the mod's logs of 2026-11-18 to 2026-12-21 (what the game was seen to await) and
`great-destroyer.md`. "Seen" is a log's line; "data" is the level's file alone.

### The fist fights (one prefab, `QuickTimePrefab`: its clip says start or mash)

| Level | Scene | The game asks | Kind | Icon | Known from |
|---|---|---|---|---|---|
| Operation Swordbreaker | the cellar fight | Space, Space, Space | once each | [GRIP] | seen 2026-12-09 |
| Operation Swordbreaker | the parking lot's sniper | E, left mouse | once each | [GRIP] | seen 2026-12-09 |
| Uprising | the meat market (the rat) | left mouse, left mouse | once each | [GRIP] | seen 2026-12-02 |
| Operation Guillotine | the bathroom | E, left mouse | once each | [GRIP] | seen 2026-12-09 |
| Comrades | the chase | E | once | [GRIP] | seen 2026-12-16 |
| Comrades | the corridor (sluice) | E | once | [GRIP] | seen 2026-12-16 |
| Comrades | the stairs | E, left mouse, Space | once each | [GRIP] | seen 2026-12-16 |
| Kaffarov | the rail | not seen: the animation says it | once or tap, by the clip | [GRIP] or [TAP GRIP] | data |
| Kaffarov | the helicopter | not seen | by the clip | the same | data |
| Kaffarov | Blackburn, the ending | not seen | by the clip | the same | data |
| The Great Destroyer | the interrogation | Space, E | once each | [GRIP] | seen 2026-11-18 |
| The Great Destroyer | Solomon on the train | right mouse, Space | by the clip | the same | data |
| The Great Destroyer | the last fight | Space, E, left mouse, E, then Space ten times | once each, the last tap | [GRIP], then [TAP GRIP] | data |

No log has a fight's mash yet: every one seen was a press.

### The scripted moments with one key (no clip of the game's in the data)

| Level | Scene | The game asks | Kind | Icon | Known from |
|---|---|---|---|---|---|
| Operation Guillotine | the blocked door (after BREACH) | E again and again: its releases counted, the fifth or sixth ends it | tap | [TAP GRIP] from its first picture | seen: 6 presses, 0.88 s |
| Operation Guillotine | the descent on the rope | Space five times, 4 s apart, then left mouse | once each | [GRIP] | seen 2026-12-09 |
| Uprising | the van (twice) | E again and again, "REPEAT [E]" in the corner | tap | [TAP GRIP] from its first picture | seen: 4 or 5 presses |
| Comrades | the gas mask | E for 5.5 s; the presses change nothing (40 or 38 of them, or a player's own tapping: 5.52 s each time) | once, then nothing | [GRIP] by the game's own clip, done 0.4 s after the squeeze; then no sign for the 5.2 s the game still waits, a grip kept squeezed (2026-12-22) | seen 2026-12-16, 12-17, 12-21, 12-22 |
| Semper Fidelis | the train: the kick | left mouse | once | [GRIP] | seen |
| Semper Fidelis | the train: hanging | Space | once | [GRIP] | seen: 0.31 s |
| Semper Fidelis | the train: dangling | Space again and again | once, a tap 0.35 s after a press that didn't end it | [GRIP], then [TAP GRIP] | seen: about 30 presses, 4.7 s |
| The Great Destroyer | the train: the same three | the same | the same | the same | data |

A scripted moment's icon comes up when a quick-time action is awaited in a scripted moment, or young in play (the same rule by which a grip's squeeze answers it),
with no clip and no prompt of the world up. It goes when the game awaits it no more, or after 20 s with no press that counted (a trigger the level left live).
Play's own Fire, Jump and Interact never raise it.

### Do real taps count?

`gripicontest` g11 runs a grip squeezed and let go through the mod's own step (`qte::Step2`, with `finale::StepCarry` where `mashcarry` is on), the game's input
read 30 times a second:

- A fight's ten presses: done at every pace from 1.5 to 8 taps a second, by the left grip, the right, or both in turn, never later than ten of the player's
  own taps would take; and with the grip simply held (the mod taps for him every 130 ms).
- The door's and the van's: a release must follow its press within 0.2 s. A squeeze is turned into taps of 70 ms, so each counts whatever the player's own.
- Without `mashcarry` a mash still ends, slower.
- A single event that wants its key tapped goes on tapping for 0.9 s after a let-go as well (2026-12-22): Semper Fidelis' hanging from the train was lost at 1.8 and 2 squeezes a second,
  7 tries of 7 ("missed ... 3 presses counted", 1.2 to 1.6 s in: the game wants about six presses a second), and after the fourth he falls. Won at 3.3 a second (25 presses in 4.68 s) and
  with the grip held (31). g11: squeezed once a second it now gets as many presses as held. Not yet run in the game.

So [TAP GRIP] is true for whoever taps, and whoever holds isn't failed.

### Is the same thing said twice?

- The world's prompts and the clip: no. Theirs aren't drawn.
- The van's "REPEAT [E]" is a tip in the picture's corner, not a prompt: it stays, its box reading GRIP, and its word is REPEAT, not TAP. The icon stands in the
  middle. Leaving the corner's out would mean hiding a tip's whole row.

## The picture

The words, the game's words under them and the arrow have a dark (`#050a10`) close round each letter, under everything else: on a wall of any colour they read as
on a dark one (4.7 to 1 at the least against what is right round them on white, beige, sky blue, sand and snow; 1.6 without it), and a dark ground's picture is as
it was drawn, within 4 of 255.

Made once at the start on a thread of its own, about the size of one 512 by 512 texture for each of the ring, the controller, the grip lit and dark, the arrow and
the trigger, and one for each of the bracketed words: shapes in code, the glows blurred as the drawing's filters do it. No file, nothing of the game's art. The
moving parts (the pulse, the rings, the filling ring, the flash) are the pixel shader's. One draw for each icon and eye, four samples a pixel.

## Log lines

All begin "Grip icon:". On or off with its size; its picture and shaders made, or why not; the game's table of words not as read; each prompt as it comes with
its place, words and kind; a quick-time event up, wanted anew, done, missed, over, with its presses counted; the first icon drawn, how far and how many degrees
across, and whether the hands are kept over it (said again when that changes); a prompt left to the game because its place can't be read (once); a gun on the ground left without a sign (once).

## Not known without the game

- Whether the eye's depth is the texture last cleared at the eye's size (the log's line says found or not).
- Whether the first person's mark is still in the eye's stencil as that eye's picture goes out (else the 25 cm alone).
- Whether one short squeeze is enough for the gas mask.
- Whether anything but the train's jump shows SPACE by the clip with nothing the grips answer awaited (the log says each time).
- Whether a fight's mash is said by the clip as `;mash` from its first text.
- Whether the level's own launchers come as a gun's prompt with their name in it (the Javelin's is `ID_P_WNAME_Javelin` in the tips). A gun's name is the prompt's
  word 3 and its picture's file word 4 (0076C140's two answers, 0093F1DC). Word 4 was taken for the name till the sitting showed a file's path under the ring: no
  launcher could be told by it, `KeepsSign` neither.
- How the icon looks in the headset at the garage door, over snow and in the dark.

## An event's sign and his own hands (2026-12-22, from the pictures of day-2's rest, build 47)

In a quick-time event the sign stands straight before the eyes, 0.55 m off. On the train (the hanging, its last 0.35 s) and in the metro's fight (one picture) his own hand passed nearer than that, 0.35 to
0.43 m off, and the sign was painted on its back in both eyes: the eyes saw a sign behind the hand, drawn on it. The mask that keeps his hands over a sign goes by the first person's mark in the eye's depth
picture or by 0.25 m; in a scripted scene his arms carry no such mark by then. Hiding everything nearer than the sign isn't the way: the attacker's face and arms would hide a key that must never be out of
sight. So the sign goes before the hand: the mod reads his hands' bones from the scene's own draws already ("scenearms", hangarmsrun.h), and the nearest finger, palm or forearm under the sign's place says how
far off the sign stands: 2 cm before it, never nearer than 0.30 m, as large to the eyes wherever; nearer within a few pictures, back in half a second (gripicon.h Before, hangarms.h Under). The event's line in
the log says it: "...; before his own hands, 0.32 m off at the nearest". Tested outside the game (hangarmstest u1, gripicontest g7b); not yet seen in the game.

## A camera's zoom (2026-12-23)

The jet's pod, the drone's camera and the tank's sight enlarge the picture; a sign placed in the world grew with it (Going Hunting's blue button at 5 degrees: five times). `views::BuiltCameras` says how wide the
picture is shown and how wide it's drawn (`shownFov`, `eyeShare`); `gripicon.h` TimesOf and OnEnlarged make the sign as much smaller, so that it keeps its size and its place in the picture at every step
(`gripicontest` g8z). Not seen in the game yet.
