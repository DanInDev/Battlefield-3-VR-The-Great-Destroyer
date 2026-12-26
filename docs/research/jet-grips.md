# The jet's stick and grab handles by hand, and the takeoff by a thumbs up

Going Hunting's back seat. Words in weapon.txt: `jetgrips 0/1` and `takeoffthumb 0/1`, both 1 without a line.

## The holds (`src/jetgrips.h`, `src/jetgripsrun.cpp`, tables `src/jetgripposes.h`)

- A grip squeezed with the palm within 10 cm of where it would lie takes the stick or the grab handle. Either hand takes the stick and either handle, one hand at a time on
  each. On it in 0.12 s, a small buzz.
- It stays there as the jet and the head move: the place is the jet's, worked out from the very picture the head is in (the room's axes are the jet's; `NoteEye` says
  where the room stands in it).
- Let go of when the hand opens, or by itself 25 cm off, or in a scripted shot, or with `jetgrips 0` (a hitch of the picture lets go of nothing for 2 s); back on the controller in 0.12 s, a smaller buzz. A hand that comes in squeezed takes nothing.
- It steers nothing. The trigger of the holding hand fires as before (the index finger stays on the hold's own place).
- The stick's tilt is kept as two numbers, right and ahead, -1 to 1 for 20 degrees about its foot (0, 0.51, 3.41), measured from where the hand took it
  (`jetgripsrun::Stick`). A hand on a stick that can really be flown needs only those.
- **The drawn stick doesn't tilt**: in the jet's mesh it is not a piece of its own (section 2, part 38: the whole interior, one draw). The hand lies still on the still
  stick. Tilting it would need its triangles drawn apart.

The holds are the game's own: `CockpitTakeoff1p`, picture 120 (her right hand on the stick) and 300 (her left on the handle), by `tools/ant/pilothands.py`. The game has the
handle's tube up to 17 mm in her palm and finger tips 3 to 5 mm in the stick, so the hand was moved and each finger bent by a few degrees on her glove's own mesh.

The left hand on the stick is not the right one's mirror image: a small trigger stands on that side, 5.6 mm in the palm. It is moved 1.6 cm and turned 2.5 degrees, its fingers bent anew.

A hand reached across to the other side's handle has the pilot's handle hold turned 47 degrees with that tube, which slants the other way, 9 cm further in along it (nearer the
cap the thumb would lie in the bracket), its fingers bent anew. Nothing else of the cockpit is nearer than 8 mm to it.

Measured against the cockpit's mesh (millimetres in, else the gap):

| | palm | thumb | index | middle | ring | little |
|---|---|---|---|---|---|---|
| right hand, stick | 0.7 | 1.0 | 1.0 | 1.1 | 0.8 | gap 0.5 |
| left hand, stick | 1.0 | 1.1 | 0.7 | 0.9 | 0.9 | 0.9 |
| left hand, handle | 0.9 | 0.8 to 1.1 | 0.8 to 1.1 | 0.8 to 1.1 | 0.8 to 1.1 | 0.8 to 1.1 |
| left hand, the right handle | 0.9 | 0.8 | gap 0.3 | 1.0 | gap 0.4 | 0.8 |

## The takeoff (`src/takeoff.h`, `src/takeoffrun.cpp`)

The game waits for its [E] before the takeoff; the pilot then gives her thumbs up. The player's own (docs/research/thumbs-up.md), in view (within 50 degrees of where the
head looks), its thumb within 35 degrees of up, held 0.3 s, presses that E once, with a buzz. The use button works as before.

Which E it is: the triggers on actions 0x10, 0x11 and 0x0A (the gun, the missile, the flares: the checks before it) must have been live since he sat down; the next Interact
(0x23) is the takeoff's, once a sitting. The earlier Interact (the look round) comes before all of them. From one run's log (2026-12-22, 19:24 to 19:26). A start from a save that
lies after those checks doesn't know them: there the use button alone. Another sitting starts it all afresh (`mountseat::JetSerial`: the seat, the jet or the player's
soldier another one, so a checkpoint's load and the level begun again too).

The gesture is the thumbs up's own (`thumbsup 1`, the default): with `thumbsup 0` the use button alone, and the log says so.

The fist pulls the trigger, which fires there (the left one's: flares). While that E is awaited a hand with its grip closed and nothing in it has its trigger resting, and it
goes on resting till it's let go of. A hand on the stick fires as ever, and an open hand's trigger too. In flight nothing is held back: a fist with the trigger pulled fires there.

## A thumbs up beside a handle (2026-12-23)

The takeoff waits for a thumbs up, and the fist that makes one stands right by the grab handle: closed, it took hold of it. While the game waits (`takeoffrun::Awaited`) a hand that makes the sign
(`thumbsup.h` Signs: a whole fist, its thumb off everything and up) takes no hold, and lets go of one it closed on less than 0.35 s ago or is raised from by 6 cm (`jetgrips.h` Why::kThumb). A handle held
for a while and still stays held. A fist closed while one of the game's own shots has the picture is taken as the seat comes back. `jetgripstest` t5, t6. **Not seen in the game yet.**

## Her own thumbs up not seen (2026-12-23)

Once the game has its E, by the player's thumb or by the button, its shot has her give a thumbs up as well: her right hand comes into view 0.35 s after the E and is gone at 1.65 s; at 2.45 s she salutes, then
both her hands take the handles (film of 2026-12-23, 15:58:05.7). The owner that day: "make sure the vanilla scripted thumbs up animation doesnt show and play, im ok with her salute though". So for 2.2 s
after the E the pilot's arms stay on the player's own hands in that shot too (`takeoff.h` kOwnHands, `takeoffrun::HandsStay`, asked once a picture in `jethands.cpp`), and from there on they're the game's.
The takeoff's card goes with the E at once; the game takes its own words back 0.4 s later, and for so long the card had turned from the thumb's picture to the button's. `takeoffthumb 0`: all as before.
`jetgripstest` t7, `pilotarmstest` p14b.
