# When each picture of the player's own controller comes

`src/cardshow.h` is what draws a card (another branch's). `src/cardplay.h` says when and with which words (the rules and tables, no call of the game's),
`src/cardplay.cpp` runs it, `tools/cardplaytest.cpp` tests it. **None of it has run in the game yet** (2026-12-23).

weapon.txt: `cardplay 0` none of it: the game's own lines and the older vehicle tips as before (no line: on). `cardplaylog 1`: why a card came or didn't.
`tips 0`: no lessons; what the game itself asks for still has its card.

## Three sources, one card at a time, the first that has one

1. **Asks.** The game's prompts in its world, by their text id. It builds each anew every frame it stands (`gripprompts.cpp` TagHook), so the card is up
   exactly as long as the game waits for that step. The game's own line for that step alone is left out while the card is seen or for the 0.6 s it may take
   to come; where none can be seen (one flat picture, a controller without that button) the line stays. In a vehicle the card comes before [GRIP] and
   [TRIGGER], on foot only where neither has taken the prompt.
2. **Notes.** The game's own tips, sent once and standing 5 s. A tip whose every row is in `kTips` (or a heading, or a lesson's) comes as its cards one after
   another, each till done (one second more) or 5 s; `tipsonce` still says whether it comes at all. Any other tip stays the game's own. Its five seconds run
   only while its card is seen, and it is kept as shown only once it was: one of the mod's own tips that is up is waited for (none begins before it), and
   one that never found its moment (15 s), whose picture never came (3 s), or that a death took comes again another time. Sent while he is dead, in a scripted
   moment or with the game's display gone, it stays the game's own line. The tank's tips are the lessons' (below) and ask for theirs. With `controlwords 0`
   every tip is the game's own each time, as before.
3. **Lessons.** Each once in the player's life (`taught.txt`, `card_...`), again with `tips again`:

| Where | Card | Words |
|---|---|---|
| driving a tank | left stick | DRIVE |
| | right stick | TURN THE TURRET |
| | right trigger | FIRE |
| | left trigger | HOLD TO ZOOM (only in a build with the zoom there, `tankzoom.h`, and not with `tankzoom 0`) |
| | right stick click | THERMAL VIEW |
| | A | CHANGE GUN |
| | left stick click | BOOST (only for ten minutes after the game's own tip named it, and in a build where one click keeps it: `tankboost.h`) |
| | both grips, pushed away from the face | SIT BACK IN THE TANK: HOLD BOTH GRIPS BESIDE YOUR FACE, PUSH AWAY (only where its inside can be drawn: `cabinrun::Usable()`) |
| sitting back in it | both grips, pulled to the face | BACK TO THE FULL VIEW: GRIP THE SCREEN'S SIDES, PULL IT TO YOUR FACE |
| at a mounted gun | both grips | HOLD THE GUN |
| | right trigger (a left-handed player's: left) | FIRE, EITHER TRIGGER (either counts) |

In the tank: three quiet seconds, then a card for 5 s or until done and one second more (2 s at the least), 2 s of an empty view, the next. Not quiet: a hit
in the last 8 s (the game's red arcs), and, once he knows the fire, his own shots in the last 5 s keep a new card away (not one that is up; a trigger held
longer than 25 s says nothing any more). Never in a scene, a quick-time event, a menu, or while a prompt, a tip or a sign stands. Missed: once more in the
next quiet stretch (after a fight, a scene, a load, or 90 s with no card), then it counts as taught. At a mounted gun no quiet is asked for: it is only
manned in a fight. The older tips of `tutorial.h` for the gun, the jet and the tank stand back while the cards are on.

The tank's inside (`docs/research/tank-cabin.md`) has the last two. The way out comes after all the others, the way in before them, as soon as he sits there and
three seconds were quiet: he hasn't been told yet how to get back. Both stand 9 s, for their two lines more. He knows the way out once `cabinrun::Out()` comes true, with
a card or without, and the way in once it goes false within 1.5 s of both his grips being held: a scene or a load takes him in as well, and teaches nothing. Going out
or in sends away whatever card stands there and begins a new quiet stretch.

A quick-time event has the view to itself: `cardplay::QuickTime()`, a fist fight, the knife's stab, any trigger live in a scripted moment. **Not**
`input::QteAnyLive()`: the levels ask ordinary steps by the same triggers. In the log of 2026-12-22 one was live for the canopy (77 s), the helmet, both
fire steps and the takeoff, and for 188 s of Thunder Run's drive (Fire, 18:39:23 to 18:42:31): every card would have been held back. What draws the cards has
to ask `PlainSteps()` first (`cardplay_run.h`): true, no live trigger holds a card back. A card asked for and not seen for 1.5 s is said in the log.

A prompt or a tip whose control the player's controller hasn't (a Vive wand has no A) keeps the game's own line, and its lesson doesn't come
(`cardrun::Can`). NO AMMO and the other plain words come beside a card as ever.

The signs' flag (`gripicon::Watching()`) is up for a card of ours too and through its fade-out. Taken for another's sign it broke the quiet stretch at every
card's end: what he hadn't done came again at once and the last ones never. `Signs` counts only what is up 0.7 s after a card. `cards 0` (the drawer's own
word) is as `cardplay 0`.

No smoke card: neither tank mission lets the player fire any. The boost works (47 for 36 km/h, measured on 2026-12-23), but the levels bar it for much of
both drives, so its card comes only where the game itself says it.

## Where the tank's cards stand (2026-12-23)

In the driver's seat 16 degrees to the left of the look (`cardplace.h` kAsideDriving): ahead they lay over the display's own line (CANNON AP RDY, 7 degrees left to 13 right, 19 to 23 down).
Sitting back in the tank: the same place and the same size to the eye, 0.44 m away instead of 1.3 (kAwayCabin), as the upper screen is half a metre before him.

## The takeoff

Two pictures by turns while the game waits: the thumbs up 5 s, the button Y 3 s (`cardplay.h` ShownFor); without `takeoffthumb` the button alone.

## The game's hints

`kPrompts` and `kTips` in `cardplay.h` have every one with its card; `docs/research/prompt-words.md` has them all with their level files. The test reads that
document and fails for a hint that has neither a card, nor a grip's own sign, nor a reason to be left alone. Left to the game or to the mod's signs:

| Hint | Why |
|---|---|
| doors, ways in, pickups, pushes, mortars, REPEAT | [GRIP], the mod's own sign |
| STAB, STEALTH KILL | [TRIGGER], the mod's own sign |
| IRONSIGHT, HOLD AIM ON TARGET TO LOCK ON | no button: the sight comes up to the eye |
| ZOOM GUN (the roof gun), TOGGLE FLASHLIGHT, INFRA RED | on no control in VR |
| AMMO CRATE, RESUPPLY AT AMMUNITION DEPOT | name no button |

The crouch is the right stick pushed down (CROUCH), the lying down the same held (LIE DOWN): each a picture of its own.

Every control used exists on a Quest. The takeoff is Y; a thumbs up for it is one word in its row (`Act::kThumbUp`) once a thumbs up does it, and only for
a controller that feels the thumb.
