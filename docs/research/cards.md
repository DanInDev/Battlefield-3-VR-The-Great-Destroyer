# The cards: pictures of the player's own controller

One picture at a time, low in front of the player: his own controller in the blue ring of the GRIP sign, the control he is to use lit and at work, and under it the
control's name and what it does ("RIGHT TRIGGER: FIRE"). `src/cardshow.h` is all another part of the mod needs: `Show({act, words})`, `Hide()`, `Up()`. Which control an
act is on this controller, and what it is called, follows from the controller in his hands, never from the caller.

## The pieces

| file | what |
| --- | --- |
| `src/cardkeys.h` | the controller by its interaction profile; which part, which hand, how it is worked and its name for each act |
| `src/cardshapes.h` | the controllers' outlines in millimetres |
| `src/cardart.h` | the painting (five layers, painted once) and the animation (where each layer stands at a moment) |
| `src/cardtext.h` | the words, on one line where they fit, else two; what he does in two lines of its own (three in all) where one would be too small: the tank's inside's two |
| `src/cardplace.h` | where it stands |
| `src/cardfade.h` | in 0.25 s, out 0.4 s, one over another |
| `src/carddraw.cpp` | the painting's thread, the layers on the graphics card, one draw an eye |
| `src/cardshow.cpp`, `src/cardrun.h` | the running: what is asked for, weapon.txt's words, the frame's steps |
| `tools/cardsheet.cpp` | sheets of every card, to be looked at: `cardsheet FOLDER [frame, quest, index, pico, vive, wmr, plain, tank, jet]` |
| `tools/cardshowtest.cpp` | the checks |

## Which button

The mod's bindings are the source (`input.cpp`, `xrprofiles.h`). A, B, X and Y are jobs, put on whatever button the controller has for them:

| | A | B | X | Y | the left stick |
| --- | --- | --- | --- | --- | --- |
| Steam Frame | A, right | B, right | X, right | Y, right | stick |
| Quest, Pico | A, right | B, right | X, left | Y, left | stick |
| Index | the right A | the right B | the left A | the left B | stick |
| Vive wands | none | none | the left menu | the right menu | trackpad |
| Windows Mixed Reality | the right pad | none | the left pad | the left menu | stick |

An act with no button on a controller is refused: nothing is shown and the log says so once. `cardrun::Can(act)` tells it beforehand, and is false with `cards 0` too: ask it
before a line of the game's own is left out for a card. A left-handed player's controls are swapped by who asks (`cardplay.h` `For`): an act names the hand it is on. The Reverb G2, the Vive
Cosmos and Focus 3, the simple profile and anything unknown get a plain controller with the one control alone in its middle: it says nothing wrong of where the others
are. The names are the Quest's there.

The two cards of the tank's inside (acts 26 and 27, `docs/research/tank-cabin.md`) have both controllers in one picture: he is seen from above, the screen between his
two controllers, and that whole pair goes from his face or to it, both grips lit. How large a controller is there is its family's own (`cardart.h` Body::carry), so that
none leaves the ring at the far end; the lit grips are never smaller than 11 by 27 units, wherever the real one lies hidden.

The outlines are measured from the controllers' own models, looked at 28 degrees from straight above (the face square to the eye) and from the hand's inner side. The
Windows Mixed Reality one is drawn after its maker's picture. Bands round the hand are drawn behind the controller, and the Index's is left out of the face's close-up:
cut off by the ring it reads as a pair of arms.

## Where it stands

1.3 m away, its words 14 degrees wide at the most, the ring's middle 15.5 degrees under the look, so that its glow begins some 10 degrees under the sight and the cross.

- On foot it is upright by the world and comes softly after his look once that has gone 5 degrees from it, down to his own feet.
- In a seat (the jet, its pod, the tank, a mounted gun, another vehicle) it stands in the seat's own room and turns, climbs and rolls with it. That room is the
  picture's camera with the head's own turn taken back out (`cardplace::SeatOf`): the game's camera itself can't be used, in VR it is the gun's aim. If he looks more
  than 27 degrees away from where it would come up for 1.2 s, it comes round before him. If he looks down onto it (its middle within 9 degrees of the look for 0.3 s; 13 with the
  card over the look, as its words hang under it), it makes way to 15.5 degrees under the look, and comes back up once he looks up again.

- Sitting back in the tank (`cabinrun::Out()`) it stands 0.44 m away, before the upper screen and not behind it, in the same place and as large to the eye. One that is
  up as he goes out glides there.

It is drawn at the Present over the game's picture, with no hand kept over it.

## When it keeps back

A tip or a plain word (NO AMMO) that is up is seen to its end first, and a quick-time event has the view to itself: the card fades out and comes back after. A quick-time
event is a fist fight, the knife's stab, or any trigger live in a scripted moment, not every live trigger: the levels ask their ordinary steps by the same ones, the jet's
whole checklist and minutes of the tank's drive. While `cardplay::PlainSteps()` (`cardplay_run.h`, taken in by itself once that file is there) is true none of them holds a
card back; `cardtest`'s is seen through all of them. While a card is up no new tip begins; NO AMMO comes, and what he does counts as known to him.
In the pause menu, behind the game's own blur, in a film or one flat view nothing is drawn, and `Up()` is false: it says what was drawn, not what was asked for. What keeps
a card away for more than half a second is said once in the log ("held back: ...", or "makes way: ..." for one that was up). Each layer goes onto the graphics card in a frame of its own, five frames, before it comes up.

## weapon.txt

- `cards 0/1`: on without a line.
- `cardtest N [F]`: card N of `cardshow.h`'s list for as long as the line stands (1 left stick ... 23 turn the head, 24 right stick down, 25 right stick held down, 26 both grips pushed away
  from the face, 27 both pulled to it); 100 all of them in turn, five seconds each. F as
  on another controller: 0 Steam Frame, 1 Quest, 2 Index, 3 Pico, 4 Vive wands, 5 Windows Mixed Reality, 6 the plain one.

## What one costs

One card in both eyes, 2700 pixels wide each, on the development PC (`cardshowtest cost`, without the game): the graphics card 0.010 ms, the processor
0.09 ms a frame. As a new picture comes, five frames each put one layer onto the card, 1.7 ms at the most; it is painted before that on a thread of its
own (0.1 to 0.3 s) and shown only when whole. With none up: under 0.01 us.
