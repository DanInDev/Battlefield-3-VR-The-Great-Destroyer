# Fingers that follow the player's own

Built 2026-12-21 (pipeline item 27); `fingerfollow` and `thumbstill` on without a line since 2026-12-23, `triggerfinger` off. The paper plan of 2026-11-13 (item 14's) was read against the tree of 0d03e79; what of it held, what
changed and what is still open is here.

## The words

| word | what |
|---|---|
| `triggerfinger 1` | on a gun's pistol grip the index lies straight along the gun while the controller says it's off the trigger, and curls round it as it's touched and pulled. Either hand, all three arm models |
| `fingerfollow 1` | the empty hands: the index opens off the trigger, the other three off the grip, the thumb goes down where it touches a button, the pad or the rest. The M320's trigger finger under a rifle comes off its trigger with either word |
| `thumbstill 1 [log]` | the thumbs, still (below). 0: every touch of the stick folds the thumb as it comes, and `fingerfollow` adds the buttons' the same way. `log`: every 5 s in which a thumb touched anything, how often it did and how often the drawn one moved |
| `fingersense N` | a test with nobody holding a controller: 1 off the trigger, 2 off the grip, 4 the thumb down, added up, 8 all resting, 16 a thumbs up with either hand (`fingerfollow::ThumbUp` alone, no hand drawn so); 0 the test off, as with no line. A film's own word (tools/weaponkeep.ps1's `$wkHands`: never carried from a found file) |

Defaults of the words' lines: src/fingerfollow.h and src/thumbstill.h `kDefault`. **The touches are bound at every start** (OpenXR can't bind them later).
In the ini, `[controllers] finger_touches=0` leaves them out whatever weapon.txt says, and `finger_joints` (0; 1 asks for
XR_EXT_hand_tracking where the runtime has it; an instance refused with it is made again without).

## How it goes

- src/fingerrules.h: what a controller senses made into how far each finger is off its control. Resting on it is what the mod always drew: the approved
  neutral, point and fist are as they were. Off after two frames, in 0.13 s; on in 0.08; pulled, in 0.045 s, whatever the touch says. A controller that
  doesn't sense a finger leaves it as before.
- src/fingerfollow.cpp: the words, six touch actions added to the profiles' suggested bindings (the Index's, the Touch controllers', the Steam Frame's, the
  Focus 3's, the Pico 4's). src/fingertouches.h has the paths and the turns: a runtime that refuses
  them is asked for the bindings exactly as before, and only if it takes those, with fewer touches; a profile it doesn't know is asked for twice, no more.
  Nothing sensed is kept once the controllers aren't read (the headset off, SteamVR's menu open).
- src/fingerpose.h: the index of the game's own hand on the grip, bent at three joints and swung at its knuckle, along a curve out of the guard to the gun's
  side. The same bend goes into the gloves' colour and both depth passes (skin.cpp's DrawArms and DrawLauncherRig), or the left glove's table (hands.cpp).
- src/fingeroff.h: 26 guns' rows, right hand and left. src/fingerfit.h: the fit, and the running game's own (about 2 ms, once a gun and hand) for a gun with
  no row, from its shape: the SMAW, the Javelin and the M98B, which have no recording in guntools\recorded.
- The AT4 keeps the game's finger: its catch is on top of the tube, no trigger to lie beside.

## The thumbs, still (src/thumbstill.h, 2026-12-23)

Dima's left thumb flicked forward and back with `fingerfollow 1` on a Steam Frame, and not with 0: a thumb that rolls on the stick leaves one of the
surfaces (the left controller's D-pad and View lie right beside its stick) and meets the next several times a second, and the thumb alone had no patience.
With 0 it still folded and rose with every touch of the stick while walking, on the floor he crawled on too.

- The stick's touch and all the others are ONE surface. Down after 60 ms of touching in all; up only 0.25 s after it left the last of them.
- While that hand's stick is pushed, and 0.5 s after, the thumb stays as it was before the push: down if it rested on the stick, up if it came and pushed at
  once, and half way where the push caught it on its way (`fingerfollow::ThumbHeld`: hands.cpp's easing waits, `ThumbEase`). Pushed is past 0.15 on the left
  and 0.2 on the right, where it begins to walk or turn him: a worn stick resting under that holds no thumb. A pushed stick counts as touched whatever its
  touch says.
- With grip and trigger both closed (0.5, open again under 0.35) an empty hand's hold doesn't count (`hands::HandBare`): a fist closes its thumb, a thumbs up
  lifts it. On a gun grip and trigger are aiming or firing: the thumb stays.
- It replaces input.cpp's two thumbs as they're read, so every hand has it: on foot, a gun's handguard, the jet's back seat, the roof guns; gloves, bare, Dima's.
- A hand laid flat (palmflat.h `HandIn::thumbLies`) lays its thumb as open as its middle, ring and little fingers are. It went by the thumb's own fold
  before: 42 degrees off the surface with the thumb on the stick.
- `fingerfollow::ThumbUp(side)`: the thumb off everything for 0.25 s with that hand's grip and trigger closed, whatever the words say. `ThumbFelt(side)`:
  this controller can feel it on all it has for a thumb (not a Touch or a Pico whose buttons' touches weren't bound). The HP Reverb G2 and Windows Mixed Reality feel no thumb: theirs stays up as ever, never a thumbs up. The Vive's wands and the
  Cosmos feel it on the pad or the stick alone, so there a hand simply closed with the thumb beside the pad is one too.
- Tests: thumbstilltest; palmflattest's U.

## The fits (tools/fingerofftool.cpp)

`fingerofftool <build folder> <out folder>` measures the rows and pictures them (`fingers_<gun>.bmp`: the right hand on the trigger, half way, off it, then
the left; from the left, the right, above, and from behind); `table` fits them again; `rods` checks the running game's own fit. Meshes that aren't in the build
folder itself (the F2000's, the SG553's, the G36C's) are looked for in the folders named in FINGEROFF_MESHES, `;` between, Dima's
hands in FINGEROFF_DIMAS. `fingers_<gun>_arms`: the finger off it with the bare arms (right, left), then Dima's.

- Off the trigger the finger's last two bones are never more than 1.0 mm in the gun, on any of the 26 with either hand (0.7 with Dima's hands, clear of it with the bare ones). Its first
  bone starts at the palm, where the game's own hand presses it into the gun, and stays no deeper than that, but deeper than a glove's 1.5 mm on 14 of them
  (mm, right/left): the M240 12.1/13.0, KH2002 7.8/7.2, AN-94 6.8/7.8, Stinger 5.3/6.1, AEK-971 4.1/5.6, G36C 4.3/4.7, AS Val 4.0/3.2, M320 3.5/2.3, M1014
  3.3/2.6, Saiga 3.3 (right), PKP 2.2/2.7, UMP-45 1.8/2.3, M16A4 2.3 (left), RPK 1.8 (right). A search that pays for that depth too gets no more than 1 or
  2 mm off it (2026-12-22): only the approved hand moved on the grip would.
- The M249 keeps the game's finger: at its best the knuckle is bent 41 degrees back and 22 sideways, the last bones still 18 to 25 degrees off the bore, and
  the way there 2.7 mm too deep.
- The AEK-971's left finger lies level over the guard, 4 mm up, not above it as the right's (14): the right's angles there press its first bone 8.9 mm in, the
  game's own grip 6.9.
- On the way it is held to the game's own depth at the start, 1.5 mm from two fifths of the way on; every one within 2 mm of that.
- With the running game's fit instead of a row (`rods`, 2026-12-22) 13 of the 54 hands come out deeper than they should, measured with the glove's skin: the
  F2000's and the AS Val's left 3 to 4 mm at rest, the M4A1's and the 870's under 3 mm past it on the way, the M249's 11 to 12 mm in, unseen by the fit
  itself (its receiver isn't whole in its shape file). The G36C's says so itself (6.8 past) and stays on the trigger, as any more than 2.5 past would. So the
  three guns that use it (the SMAW, the Javelin, the M98B) must be looked at in the game before "triggerfinger" goes on for everyone: a wrong one's count
  into `kStays`.

## Not proven

- SteamVR took every touch asked for on 2026-12-22 (the Index's, the Touch's, the Frame's and the Focus 3's profiles, the counts of the other bindings as before).
  Whether they come through on the Frame, how early they're felt, and whether SteamVR gives them to a player with a binding of his own saved (it may not
  until it's reset) isn't known. VDXR hasn't been asked.
- The joints were never read from a runtime.
- The Index has no touch on its grip, but its squeeze/value is the fingers' own closeness (what squeezes is squeeze/force): 0 is taken as off it, so its three
  fingers open with the hand (`fingertouches.h pullIsTouch`; from the controller's description, never seen on one). Finger by finger only with the runtime's
  joints (`finger_joints=1`), which SteamVR didn't offer on the Steam Frame (log of 2026-12-22).
- The Great Destroyer's pistol has its own hand and its own finger: not touched. Nor the Javelin's left handgrip's finger, nor the hand on a handguard.
