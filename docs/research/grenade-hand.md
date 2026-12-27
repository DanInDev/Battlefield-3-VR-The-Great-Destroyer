# The grenade in the hand and the instant throw

The owner's first try of grenades by hand (2026-12-03, a Quest 3, `build\grenades.txt`: `grenades 1`, `steer 1`, `strength 4`):

- "I don't see the grenades at all ... I can hear it being grabbed ... pulling the pin ... I can see it on the floor. But I don't see it in my
  hand. That's really bad."
- "Is there any way you can make it instantaneous?": 0.35 s from the let-go (the mod presses the game's grenade key) to the game's grenade coming
  out, the game's own throw animation before its release.

The job: **(A)** the M67 visibly in the holding hand, fitted in the palm with its pin and ring while the pin is in, from the first take in a level;
the pin and ring in the other hand as it's pulled, and falling. **(B)** the throw instant: at the let-go the grenade leaves the hand at once on the
steered path, and the game's own grenade takes over mid-air where and as fast as ours is then (no jump, no second grenade), ours hidden then; if the
game's grenade never comes out, nothing misleading.

The owner's grip (2026-12-09): a ball held in the left hand, cupped round the whole of it, the thumb's pad on one side, the index curled over the top, the
middle and ring fingers round the far side, the little finger under it, every finger touching it, the palm close behind but not flat on it; from the back
of the hand a C. The spoon under the hand, the ring towards the other hand.

Branch `lane-grenadehand-1209` (from main 1594f33). The grenade method itself stays DanInDev's (github.com/DanInDev, MIT), credited in
`src\grenade.h`; nothing of this part is his.

## Where it stands

**The hold is fitted (2026-12-16, from the game's own hold recorded that morning): the M67 can be drawn in either hand, its pin and ring in their own
places, on the Marines' gloves and on Dima's hands. Filmed in the game on Dima's hands on 2026-12-16 (Comrades' gate, the film rounds `test 16` to `19`,
build\survey\m67_16_* to m67_19_*, every picture looked at): taken from the chest, shown, put back, its pin out by the other hand's finger and by the teeth,
thrown and let fall, by either hand. One grenade from the hand to the ground, the rifle staying in the other hand. So every player with grenades by hand has
it drawn (src\grenade.h `kShowForEveryone`, true since that day); grenades.txt `show 0` doesn't draw it.** What still needs a number only the game can give is
behind an "owed" flag, and nothing runs from an owed number. Not filmed yet: the same on a Marine's gloves in another mission, and a throw at a near wall.

With `show 0` a player with grenades by hand plays as before all this: nothing is drawn, the fingers are as before, and a player's own throw starts the
instant copy only from a body drawn in the hand, so each throw goes as before (its start pulled in, the old flying copy written). Only the test throw
`grenadehand` flies the copy unseen, for the record. Players with `grenades 0` get none of it, `show 1` or not (p5).

With it drawn, what changes:

- **The hold**: the M67 is drawn in the hand that takes it, from the take to the let-go or the stow, that hand's fingers the fitted ones from the first
  frame. The first take of a run shows it too once this PC has the M67's kit (Layer 2, below: build\m67\kit.bin, learnt from the first throw this PC
  saw); on a PC with none, the first take of its first run shows none till the game has drawn its own M67 once (the throw the kit is learnt from): the
  fingers close as if round one.
- **The pin**: with the other hand's trigger its index bends into the ring (by that finger as drawn at the ring, or by the hands' distance), its other
  fingers closed beside it; the pin and ring come out along the pin with the finger as it pulls, then ride on that index, its ring round the
  finger; gone when that trigger is let go, when that hand grips something, or a second after the out (the loose ring isn't built).
- **The let-go** (with `steer 1`): the M67 leaves the hand in that very frame (the instant copy) instead of 0.3 s later (both delays 0; about a second
  with the game's own), that hand opening round it as it goes and its own fingers back a sixth of a second later; let fall beside the hand it's drawn
  rolling off it, not through it; for that throw the game's own throw arm isn't shown (`throwview hands`, whatever the line says); the game's grenade is
  written to come out where the copy is (see "The game's own M67 comes out before the face"); the copy is hidden in the frame the game's count is
  read down, or at the late cut-off if none came out. The gun in the other hand, which the game doesn't draw for a part of its throw, is drawn by the
  mod there (skin.cpp HostThrowGun, 2026-12-16: till then it vanished for about a quarter second in every throw).
- **The game's own M67** is left out of the first-person picture wherever ours is drawn, never elsewhere.

Why a player's throw gets no unseen copy: with nothing drawn, a copy flown from the hand would have the game's grenade come out where the copy is
when the game spawns it (up to 10 m out with the eye's line proven clear, 0.33 s after the let-go with both delays 0), out of nothing, and a copy
bounced off a near wall would have it come out near the eye already slowed, where the game's own physics would have bounced it as before.

| Part | State |
| --- | --- |
| The pure math (src\grenadedraw.h): the body in a hand, the pin and ring, the palettes and the parts of the mesh each draw takes, the copy's flight, spin, bounces and rest, the copy kept clear of the hand it leaves, the converge, the path's sweeps, the write ahead, the hiding, a grenade already lying, first wins | built, tools\grenadetest.cpp q, i, k, a, o rows (q11 clear of the hand, o9 the sweeps, o10 a grenade already lying) |
| grenades.txt's new words (src\grenade.h) | built, p5-p8 |
| The game's data for it (SpawnVisualAtWeaponBone, DeployTime, CollisionSpeedMultiplier, MinBounceSpeed) | built, g1 checks all 21 offsets against bf3_mem.exe's own reflection: 21 of 21 |
| Layer 1: the game's own M67 draw kept as drawn, pinned for the run, drawn at the mod's bones, whole or a part of its mesh (src\gunhost.cpp KeepAsDrawn, HostBones, Pin; src\hostrules.h Cut) | built, tools\hosttest.cpp h17-h20, w21-w25 (on WARP: the same pixels as the game's own draw, whole or in two parts) |
| The draw points in src\skin.cpp (DrawGrenade after the arms; GrenadeFirstPerson's first-wins redraw; the world's draws watched while a copy flies) | built, l4 reads them; seen right in the game on 2026-12-16 (the films above) |
| The instant copy in src\grenades.cpp (from the body as drawn; its clock, sweeps, bounces, floor, write ahead, hiding, handover line) | built, l5 reads its start; a player's own throw only from the body drawn in the hand (`show 1`), else as before; `grenadehand`'s flies unseen from the hand's point while it isn't |
| The pin and ring's life (in, hooked and sliding, on the finger, gone) | built, the ring on the finger too (RingReady) |
| The fingers closed onto it, opened round it as it leaves, the pin hand's index hooked (src\hands.cpp) | built behind the shares (GripShare and GripClosed, HookShare: 0 with nothing shown in that hand); each hold's own fingers for the gloves drawn (Dima's or the Marines'), posed at that glove's own width and slim, its fingers whole (q4, l6); the opening q9, q10 |
| The record (weapon.txt `grenadeprobe 3`: the game's hold frame by frame, the world's draws near the copy, build\m67\record.txt) | run once (Comrades, 2026-12-16, four throws): the hold's 114 frames are the fit's start; its world lines settle nothing (below) |
| grenaderows.h (the mesh, the game's own hold, each hand's hold and fingers, the ring on the index) | **measured and fitted**, every row (kOwed); measured again by grenadetest q6-q8 |
| m67rows.h (the projectile's fingerprint, the lead, visual and deploy, the start rule) | **owed**: the safe defaults (the count drop, a frame, the game's own data) |
| Layer 2, the M67's kit (src\m67kit.*, m67kitfile.h, shaderdef.h; shaders.cpp's creation hooks, a CreateInputLayout hook): the run's first take before the game draws its M67, from the game's own draws of it remembered on the player's PC | built, tools\m67kittest.cpp (the file's every damage refused; on WARP: learnt, saved, read in the next run on a new device, adopted, the same pixels as the game's own draw); **not run in the game yet** |
| tools\grenadefit.cpp (the fitter, its measures in grenadefit.h, its pictures in grenadelook.h) | built: the rows' measure, the game's own hand, the fits, the ring, the pictures |
| The loose ring (loose.cpp's `m67ring`) | **not built**: the ring is gone when the finger lets go |
| The converge onto the game's own path | the math built (a5), **not wired**: the game's start rule is owed (m67rows.h kStartRule) |

## How it works

### What is drawn

Only the game's own first-person M67 draw (colour 7065 indices from 0, depth 7065 from 7065, base 0, the first-person stencil 32), never a stand-in,
moved by the mod's own palette as the knife and the lying guns are. Its per-draw block is the gloves' size (4096 bytes: 60 bones of 48 bytes, then the
block's tail as the game uploaded it). Its mesh is five pieces: the body, the spoon, the fuze and the cotter pin are bone 0's; bone 1 has the pull ring
alone, in a space of its own (40 cm from the body's: `kRingRest`, its bone on the body's with the pin in, from the record). So the pin can't be drawn
apart by its bone: the pin and the ring are one run of the mesh's indices in each of its two draws (2316 from 12 and from 8316), and what comes out is
drawn by that run (`PartSpans`, hostrules::Cut), every other bone zero. The palettes (grenadedraw.h `Palettes`):

```
the pin in:   one draw   [B, B Rrest, 0 ...]   the whole mesh
else          [B, 0 ...]           all but the pin and the ring     (the body in the hand)
and           [A, A Rrest, 0 ...]  the pin and the ring alone       (A: the mesh's space with them as they sit in the fuze, where they are now)
the copy in flight: [Bflight, 0 ...]  all but the pin and the ring
```

Each draw has its own near cut: only what is in a hand is drawn with none (nearer the eye than the game's 6 cm near plane); the copy in flight and a
lying ring are cut as the world is. The world stays on the game's own near plane.

### Where and when

- **Right after the arms' own draw** in each first-person pass and eye (`DrawGrenade` in src\skin.cpp): after the gloves' colour and depth draws and
  the body's depth (DrawArms or a gun's rig: kArmDraws 0, 1, 4), after the bare arms (DrawBareArms), after Dima's gloves and depth passes
  (DrawDimaArms). Never in the scope's own view (scopeview::Drawing), never without the hands on, never without that hand's glove drawn (the
  right's own pose, the left tracked): an untracked hand shows no grenade.
- **Once a frame, eye and pass** (`FirstWins`, keyed by the frame, the eye, the pass's hash and its view): when the game's own M67 draw comes first in
  that pass (only during the game's own throw: the game draws its M67 only while it's the game's weapon), that draw itself is redrawn at our bones
  (`GrenadeFirstPerson`, the knife's DrawWithPalette way) and the host skips that pass; else the host draws it and the game's own M67 draw is left out
  there. When no pass key can be made, the game's own draw is ours (never left out with nothing drawn).
- **Depth after colour** in each eye (hostrules::DepthAfterColour, as the lying guns'): never a silhouette of depth alone.

### Layer 1: kept from the game's own draw, for the run

The first time the game draws its M67 (a throw, the probe, a scripted throw), `gunhost::KeepAsDrawn` keeps that draw as the game made it (its mesh
copied on the graphics card, its shaders, textures, layout and states held, its material constants copied; refreshed every 2 s while seen) and
`gunhost::Pin` keeps the kind for the run: never let go by Sweep's idle rule nor by the cap on kinds; let go only by Clear (`lyinghost 0`, a device
change). Every later take shows the grenade, every level, till the game exits. `gunhost::HostBones` draws the kept draw with the bones given (its
first n, the rest zero, the block's tail kept: hostrules::BonesPalette), through gunhost's own palette buffer, with the host pass's own view.
hosttest w21-w24: on a software graphics card, the kept draw at the game's own bones gives the same pixels as the game's own draw (0 differ).

### Layer 2: the M67's kit, remembered on the player's PC

The game draws its M67 only as it throws one, so till a run's first throw Layer 1 has nothing kept, and the first take of every run closed the hand round
nothing. Layer 2 remembers the game's own two draws of it (colour and depth) on the player's own PC, in **build\m67\kit.bin** beside the DLL, or
**%LOCALAPPDATA%\BF3 VR\m67\kit.bin** where the mod's own folder can't be written (one kit a PC: written in one place, the other's is deleted). One throw
seen on a PC, and every later run shows its very first grenade in the hand. It is the game's own data made on the player's PC from the player's own game:
never in the repository nor in a release (build\ is ignored by git; tools\package.ps1 copies a list of its own). **To make the mod forget it: delete the
file** (both places); the next throw is learnt anew. grenades.txt `first 0` (or `show 0`, `grenades 0`): nothing of it read, kept, made or drawn.

What it holds (src\m67kitfile.h): a header (magic "M67K", version 1, the game's exe PE stamp, its length, its structures' own sizes, a 64-bit FNV-1a
checksum over the rest), the two draws' tables (indices, topology, the index and vertex buffers with their formats, strides and offsets, the input
layout's elements, each constant buffer slot's rule and size, each texture slot's, the samplers, the blend state with its factor and sample mask, the
depth-stencil state with its reference, the rasterizer state, the pass's targets and their formats, the per-draw block's tail past the bones), then the
shaders' code, the layouts' signatures, the buffers' bytes and every mip of each texture. A kit of another version (m67kitfile.h's kVersion, raised
whenever the file or the way it's made changes: a release that keeps it keeps every PC's kit) or made with another build of the game, cut short, damaged
anywhere, or with any place, size, count or index past it (worked out in 64 bits) is refused and learnt anew.

**Learning**, only while this PC has no kit this mod and this build of the game can read: Direct3D gives back neither a shader's code nor an input
layout's elements, so the creation hooks (src\shaders.cpp: CreateVertexShader, CreatePixelShader, and CreateInputLayout, the device's slot 11) keep them
on the objects themselves (SetPrivateData: freed with each object), 40 MB at most a run (the game makes about 4,250 shaders, 17 MB of code). With a
kit those hooks read one flag. A CreateInputLayout that can't be hooked: no kit is learnt on that PC (said once); objects made before the hooks carry
nothing (no kit that run, said).

**Saving**, at most once a run: once both of the game's own draws are kept (Layer 1) and not drawn for 2 s (the throw over, its textures' best mips in),
they're taken out of gunhost (references, nothing more under its lock); the mod's own thread reads what each draw's shaders read (src\shaderdef.h,
their RDEF chunk: any other slot bound holds an earlier draw's and isn't saved) and plans the file; at Present the buffers and textures are copied on
the card into staging ones (1 MB a frame at most) and mapped 3 frames later without waiting (D3D11_MAP_FLAG_DO_NOT_WAIT, a frame later again while
the card isn't there, 10 s at most); the thread puts the file together and writes it beside its place (.part), then moves it over the old one whole. A
run with a kit saves again only when the game's textures are larger or have more mips; it forgets the kit (deletes it) when the game draws its M67 in
another kind of pass than the kit's (a graphics setting: the targets, their formats, the depth's, the samples).

**What isn't saved as it is** (the `read back from the card now` line names each slot): the pixel shader's $Globals, the light where the grenade was at
the throw (lightProbeShR, G, B and O, 64 bytes, as the arms' and the guns' G-buffer shaders have it), is the arms' own draw's of the pass where the arms'
pixel shader reads that very block in that slot (the kit lists the game's pixel shaders that do, by their checksums), else as saved; a texture that isn't
the material's own (one the game draws into, an array, a cube, a volume, a multisampled one, one the processor rewrites) takes the arms' own draw's view
in that slot if it's of the same kind, else nothing; a texture the game streams in is saved from its largest mip in the card's memory then.

**Loading**: at the game's start (dllmain, before the hooks) the mod's own thread reads and checks the file; at the first frame with the game's device it
makes the objects there (immutable buffers and textures, the layout from the saved signature, the shaders, the states) and the frame has them adopted
(gunhost::Adopt: pinned, as Layer 1's own). The game's own draws replace them as they come (Layer 1 as before); after `lyinghost 0` they're adopted
again; on another device made again. Nothing thrown leaves it: whatever fails, the hand is as it was without it (said).

**The log**, each line once a run, enough to tell from the log alone what happened: `Grenade kit: none on this PC yet (no build\m67\kit.bin): learning
on ...` or `refused (where: why): learning on ...`; then at the first throw `the game's own M67 drawn and its throw over (N of its shaders' code kept ...):
read back from the card now; as it was drawn but for <each slot not saved as it was>` and `saved to build\m67\kit.bin: the game's own M67, its colour
draw 7065 from 0, its depth draw 7065 from 7065, N textures (t0 WxH BC1 M mips, ...), N buffers, X MB; planned in X ms and written in X ms on the mod's
own thread, copied and read back over N frames, at most N us of one`. In a later run: `read from ... in X ms: ...`, `its 2 draws made on the game's
device in X ms ...`, `adopted: a grenade taken now shows in the hand before the game has drawn its own`, `the run's first grenade in the hand drawn from
it ... (its light: the arms' own there)` (or `as it was when the kit was made ...`), and at the run's first throw `the game's own M67 drawn this run,
kept in its place: the kit's draws let go of`. Refusals: `none saved this run: why`, `given up this run: why`, `a grenade in the hand for 400 passes and
not one of them drawn from the kit: why`. The 10 s `Grenade in the hand:` line counts the passes drawn from the kit.

tools\m67kittest.cpp: the file's every damage refused (f1-f9: every length cut short, every byte turned over, 49 places, sizes and counts past it,
a constant buffer slot of no rule naming a buffer among them),
shaderdef read on the game's own 4,251 shaders (s3: build\ps where it's there), and on WARP with the mod's creation hooks in, the game's way of drawing
its M67 mimicked: learnt, saved, read in the next run on a new device, adopted, and the grenade in the hand the same pixels as the game's own draw (0
differ in colour and depth, in the arms' light and as saved: k11, k12); replaced by the game's own (k14), saved again larger (k15), adopted again, let go
of, made again on another device, forgotten (k16-k20); no device left with a reference of it (k7, k19); none saved when the M67's shaders were made
before the mod kept their code, and nothing learnt nor taken from the throw with CreateInputLayout not hooked, before the file's read or after it
(k21, k22); the creation hooks give the game just what Direct3D gives (k23: each answer and out pointer the same with them taken out), and what
learning keeps stops at its 40 MB, said once (k24): 37 checks. **Not run in the game yet**: which of the M67's slots are its own and which the
pass's, the size of its constants, whether the arms' pixel shader reads its light block the same way, are known only once a player's game has made
a kit (its lines say each).

### The body in a hand

```
B = Rigid(P) H        P: that hand's palm: the right's bone 32 (rightGlovePose x RigidBone(32, rightFingers[32 - 23])), the left's bone 1
                      (leftPose x RigidBone(1, leftFingers[1])); H: that hand's own hold (grenaderows.h kHold)
```

Each hand has a hold of its own, fitted on its own hand (a turn and a place: no face is ever drawn inside out, q1). The M67 isn't its own mirror image,
so the left can't hold the right's mirrored: it's either **upright** (`lefthold mirror`, the default since 2026-12-17: across the spoon's plane, the fuze by
the thumb, but the ring then behind the index's knuckle, away from the hand that pulls it, which reaches over the top for it) or **turned over**
(`lefthold inverted`, the default of 2026-12-16 till the owner saw it: "He's holding the grenade upside down"; across its equator, the fuze by the little
finger, the spoon still under the hand and the ring towards the free hand, as left-handed throwers are taught to hold one). Both
are fitted, neither is refused any more (q5). The palm is taken without the glove's widening (grenadedraw.h `HandBone`,
handpose::RigidBone: the widening taken off as handpose puts it on, across the hand about its middle, the width read off the bone's own determinant as
SkinTable reads it), then Rigid makes its turn exact, its handedness and place kept (q2): the grenade is never drawn wider with the palm. Each hold is
within 25 mm and 25 degrees of the game's own as that hand takes it, the spoon under the hand, the ring towards the free hand but for the left's
upright one (q1), and each is turned and placed with the palm wherever the hand is (q3).

With the left glove posed as the right one is (weapon.txt `leftlikeright`, on by default since lane-lefthand-1209, merged with this lane on int-1209)
the left palm and fingers are drawn rigid and HandBone gives them back as they are. With `leftlikeright 0` the palm is 1.15 wide and the fingers at
0.88, and Rigid alone could not take that off: handpose widens the palm along its own across axis about the hand's middle (kAcross, kMiddle: 1.24 m
from the bind space's origin), not along the bind axes about the origin as q2's first row models it, so Rigid of the 1.15 palm kept a turn of 4.4
degrees and a place that put the hold 83 mm from where the palm at width 1 puts it, at the hand's middle (the ring on an index slimmed to 0.88 likewise,
67 mm at its tip). Found by the review of int-1209 (2026-12-09) while nothing was drawn (HoldReady false); HandBone takes both off exactly (q2's and
i2's second rows: 0.01 mm at most, either hand, against those 83 and 67 mm the old way). The rows are fitted on palms of width 1, the fingers whole; with
`leftlikeright 0` the M67 sits in the same place in a glove 15% wider (not measured: that glove's fingers are the old look's).

**The fingers** (grenaderows.h `kFingers`): each hold has its own for each mesh, the Marines' gloves and Dima's bare fingers (2 mm thinner at the tips: the
gloves' bends left his fingers off the body), taken by which arms are drawn (skin::DimaArmsLately). They're whole from the first frame the M67 is shown:
eased onto it from the fist the squeezed grip makes, they'd go through the body on their way. The bare arms (Blackburn's in Semper Fidelis and The Great
Destroyer) need no row: those two missions give no grenade (weapons-catalog.md 2.1, 2.12).

**The hand it leaves** (grenadedraw.h `HandAfter`, grenaderows.h `kOpenHand`, `Opening`). Let back to the hand's own fingers at once, as first built, they
closed through the body on its way out: a squeeze just let go of still reads half closed, and the thumb rests on the stick (up to 17 mm of the middle
finger's tip in it in the let-go's own frame, more than 20 of the thumb's in the next ones). So the fitted joints go to an open hand: the fingers
straight, a little back at the knuckles, and spread (side by side, the meshes' own straight fingers are up to 10 mm in each other), the thumb swung off
the body's side: 55% of the way in the let-go's own frame, 80% in the next, 91% in the third. The hand is held open a sixth of a second (a body let fall
at no speed is out of the thumb's way too by then), then its own fingers come back over some five frames. It goes by the clock, the same at any frame
rate, for a stow too; a fresh squeeze of that hand ends it.

**The copy beside that hand** (grenadedraw.h `OffPalm`, `ClearOfHand`). The copy flies free of the hand, as the game's own grenade does: let fall with the
fingers up it went down through the heel of the palm and the wrist (15 to 24 mm in them), with the thumb up through the pad under the left's ring finger
(2.7). A real one rolls off. So while it's beside the hand that let it go, or the forearm under that, it's drawn as much further out of that palm as clears
them: 4.5 mm for each centimetre up the heel, 21.5 over it and 2 more for each centimetre on over the cuff and up the forearm, 3 over the ring finger's
pad, up to 30 over the thumb's base: the least that clears every hold on either mesh, asked centimetre by centimetre. A hand held back with its palm up by
as much as 45 degrees has it roll down the palm and the arm. (The forearm: the Marines' bare one and Dima's sleeve with the wrist straight; let back onto
its own line at the cuff, as first written, it sank 2 to 5 cm into them.) Only as it's drawn: its flight, what's written of it, its sweeps and bounces stay
as they were, and the push is whole for 0.25 s and over at 0.35 (a body let fall is 31 cm down by the one and 60 by the other). None at the hold itself,
none on a throw's way out of the palm or along the fingers, none once that hand's own glove isn't drawn (q11, l4).

The body drawn in a hand is noted each frame (grenades::NoteBodyDrawn, the arms' space with its origin): the copy leaves from there.

### The pin and ring

They come out together, so one frame, A (the mesh's space with both as they sit in the fuze), places them. `RingPose`'s modes: **in** (A = B); **hooked**
(A = B T(s pinPull upin), s the part of the pull done, grenade::Result::pulled over pinPull: slid out along the pin's own axis just as far as the finger
has gone. It went the pin's straight length, 2.25 cm, over the 5 cm of the pull till 2026-12-16, so the finger left the ring behind by up to 2.75 cm and
the ring jumped after it at the out: n14, at most 5.6 mm between them now, in the out's own frame); **on the finger** once out (A = Rigid(F) K, F the index's last
segment, the right's bone 31 or the left's 15, K that hand's and that mesh's own row of grenaderows.h `kRingOnIndex`; F through HandBone, the
finger's slimming taken off about its own knuckle where the palm put it, so the ring sits on the finger's middle line as drawn), reached over 3 frames from
the pin's last place (a blend, RingBlend); **falling and lying** (a loose body's pose through hostrules::FrameInDraw); **gone**. It falls when that
trigger is let go (under 0.35), that hand grips something, or 1.0 s after the out (RingFalls). The loose ring isn't built: "falling" is "gone" for now.

It goes onto an index only where that hand's own glove is drawn with its own fingers (`RingShown`). The right on the gun's pistol grip is the game's own
hand there, and a left-hander's left on that grip, or either hand on the gun's front, has that hold's fingers put over its own after the index was hooked
(skin.h HandTargets `fingersOnGun`, hands.cpp): with such a hand's pull the pin comes out as before, the ring kept at its place on the body. As first
written only the right's grip was seen to, and a left-hander's ring slid out with no finger in it and went on through the gun on the trigger finger for up
to a second (found by the lane's review, 2026-12-16; grenadetest i6 and l7, handednesstest E5).

The pin hand's index is hooked while it holds the ring (grenaderows.h `kPinHand`: 25, 65 and 40 degrees at its three joints). It's a pose of its own, eased
in, never bends added to the finger's: the trigger that pulls the ring closes that finger into a fist already, and the old 70 and 40 degrees more would
have put it through the palm. The hand's other fingers are closed beside it, at least 0.7 of the way to a fist however little the grip is squeezed, till the
ring is off it (`PinHandCurl`, eased in and out with the hook). By how far they're closed, the finger in the ring in the fuze, the deepest of the four hands
that can pull it (Dima's and the Marines' right and left), mm (the index's own places apart: 0.1 to 0.7 in the ring, and the Marines' left's, below):

| The other fingers | In the hand that holds the M67 | In the M67 | In the ring and its pin | Dima's own palm: a middle part, an end |
| --- | --- | --- | --- | --- |
| open, as a grip let go has them | 18.4 | 32.3 | - | - |
| 0.3 (held out of the ring's way) | 3.1 | 10.2 | - | - |
| 0.4 | - | 5.8 | 2.6 | - |
| 0.5 | - | - | 1.9 (the middle finger) | 0.9, 0.6 (and the hooked index's end 2.5 in the middle finger's glove) |
| 0.62 | - | - | 1.7 (the middle finger) | 2.9, 0.3 |
| **0.7** | - | - | - | 4.4, 1.6 |
| 0.72 | - | - | - | 4.4, 4.5 |
| 0.76 | - | - | - | 5.1, 10.1 |

So no less, and no more by itself either: a player's own squeeze closes them further, to the fist every free hand has. (m67roundtest m16 to m18, grenadetest
q7 and q7b.) The Marines' left pulls a right hand's pin in `test 17` turned and moved by freetest.h's `kPinAt`, its index else 12 mm in the right's thumb on
the spoon: nothing of it more than 1.45 mm in the ring, that thumb or the M67 there. Dima's has no need of it.

The ring's hole is 20.4 mm across: Dima's bare finger goes through it 12 mm past its last joint; the Marines' gloved finger is thicker than that there, so the
ring sits round the end of its tip, 24 mm past the joint (further on it would be more than 1 mm in the glove). The pin stands off the finger's back.

### The instant copy

At the let-go (the frame it's seen, `letgo` 2 frames):

- **its start**: the body as drawn in that hand within the last 3 frames (BodyWorld), carried on with the hand from that picture to the let-go's own
  frame (CarriedOn, 2026-12-16: it stood still for that one picture while the hand went on into it, 3.5 cm at 2.5 m/s and 72 Hz, the palm through the
  body: a6): never the launch's start pulled in towards the eye
  (the old copy's, `l.startWorld`). No jump at the let-go. A player's own throw with no body drawn (the hold owed, that hand's glove not drawn,
  `show 0`) makes no copy: the throw as before. The test throw `grenadehand` leaves from the hand's grenade point in that frame (`pointNow`), flown
  unseen while the hold isn't drawn (step M's world draws, the handover line);
- **its speed**: the launch's (MakeLaunch: strength, ratio, the cap); **its turn**: the body's as drawn; **its spin**: the hand's sensed spin, capped at
  20 rad/s; **its gravity**: the M67's own (GrenadeEntityData +0xC4); its bounce 0.3 and rest below 0.5 m/s (+0xC0, +0xCC), read at the let-go.

It flies p(t) = p0 + v0 t + 1/2 g t^2 (no drag), turning at its spin (a2). Its sweeps while it flies (ground::Sweep, answered a frame or two
later, lost after 0.4 s): along its path (flags 0xB5: a hit bounces it, v' = k (v - 2 (v.n) n), its radius off the surface; slower than the rest
speed it lies), and from the game's eye through its place a lead and two frames ahead to 15 cm past it (EyeAskTo: asked to the place itself, as till
2026-12-16, a line can't be clear past the copy, so a drop's and a toss's start never was proven and was always written 10 cm and more nearer the eye:
both films of that day, "writes 0 proven clear"; o11) (flags 0x95: soldiers stop it too; where that line meets the player's own body with the copy within
2 m, as a drop's does, it's asked again past soldiers: AskPastSoldiers, o12). The path's stretches tile its
whole flight whatever the frame's time (grenadedraw.h PathStretches, o9): each frame from where the last ask left off to three frames past its clock,
the first from the hand, after a bounce from the hit (BounceAt, the floor's too); one sweep a frame at 72 or 60 Hz, two or three where a frame has
more to cover (its first, from the hand; a hitch; a bounce answered late: no piece longer than three frames unless three can't cover it). The old
fixed stretch a frame left 2.8 ms of every 60 Hz frame, the first frame from the hand and the stretch after a bounce unswept (a wall crossed there
was missed). A hit on the player's own body is passed by (the copy leaves from inside his capsule). Without answers (`walls 0`, the ground off, a
sweep lost, refused or not asked for want of a free ask: each counted), the floor under it (ground::Down) bounces it.

**The write** (WriteAhead), every frame from the key while the game's data is written: the copy's place and speed a lead (1/72 s till the record
calibrates it) ahead of now, as the game's InitialPosition and InitialSpeed in its shot frame. The start never further from the eye than proven
clear: the eye's newest answered line within 3 degrees of the copy's and clear past it by 0.1 m: the copy's own place (**proven**, the guard 10 m);
a wall or a clear line ending before it: pulled in to 0.1 m inside; no answer or `walls 0`: the launch's reach as before (the guard grenades.txt's 5 m);
**a line answered along another way proves nothing: the launch's reach, and never past a hit it found** (o5; the design's text read "the last
proven-clear distance", which along another way could have let a start past a wall). Past the guard nothing new is written (the last stays).

**The hiding** (HideNow), each frame: handed over when the game's grenade is first drawn in the world within 1.5 m of the copy (that same frame when
the world is drawn before the first person: skin.cpp's M67PartsNow asks grenades::CopyHandedOver before it puts the copy among its draws, the latch
being the last Present's; a copy drawn already in an eye or pass of that frame stays for the frame's rest, both eyes alike, and goes from the next:
never a frame with neither, never one eye alone). Only a grenade new to the world counts (grenadedraw.h PrintPlaces, o10): every draw with the
fingerprint is noted from the copy's start, near it or not, and one counts only where none was drawn before (5 cm, each followed as it rolls on
slowly), none in the copy's first 3 frames (the game's is out 0.30 s after the key at the soonest): an earlier throw's grenade lying at the seated
player's feet, or at the foot of the wall the next is thrown at, never hides this one's copy. The copy's place is published as it starts (never the
last copy's, nor the arms' origin), and each draw's place is read only from the palette bound for that draw (BoundSlot: an unskinned draw, or one
before the frame's first skinned one, would read another draw's bones). With no fingerprint known (now), in the frame the game's count is read
down (a frame later till 2026-12-16, one picture more of two grenades: in both films of that day the game's own was drawn three pictures before its
count's drop was read, so there's never a picture with neither: o7); no grenade out by the late cut-off (0.45 s from the key with both delays 0, 1.10 s
with the game's): hidden, nothing misleading left
flying (one line in the log); a death, a load, the hands stale or no soldier: at once; its line from the eye answered blocked: that frame only
(never seen through a wall). The copy flies on unseen while the data is written (a late out continues its path) and ends when the data goes back.
The handover is said once: "Grenade: handover: the game's grenade X cm from ours at its first drawn frame".

**One grenade from the hand to the bang** (2026-12-23, `oneflight`, on for everyone; src\grenadeflight.h part 3, src\grenadereal.h). The handover above
was seen as a skip: at the count's drop ours went and the game's own showed at its own place, going its own way. Now ours is drawn till it goes off:

- **the game's own unseen, by its own mesh**: every projectile's data has InitMeshHideTime (ProjectileEntityData +0x80). The entity copies it to its
  +0x64 as it's made, each update takes the time off it, and the getter of its mesh (its vtable's +0xBC) gives none while it isn't 0: its mesh is out
  of every pass and both eyes, and nothing else is. Written 0.6 s with the rest of the throw's data at the key, put back with it; while ours is drawn
  that one entity's time is kept at 0.25 to 0.35 s, so whatever goes wrong the game's shows by itself a third of a second later;
- **found each frame** in the client's world: the lists of the grenade's and its proxy's classes (told by their own code's bytes, not by a class id, so
  the 2026-12-10 update's are found alike): of this throw's data, not there at the key, the nearest ours within 5 m; that one and the one that comes
  with it (the proxy and its grenade, 1.5 m, 0.3 s) are kept to till the end, so another man's grenade of the same data landing beside ours is never
  hidden nor followed. Its place is where it's drawn from (the getter at +0x110: +0x170, the proxy's +0x120);
- **ours led onto it** (StepTether): at most 8 % of its speed beside its own flight, so its step and its way each change by under a tenth; it takes the
  game's way anew only where that one has gone another way for 0.16 s (it bounced on something ours flew past). By that limit a gap of 0.3 m at 10 m/s
  takes 0.4 s, 0.6 m 0.8 s, 1 m 1.2 s; the game's real gap isn't measured yet (the line of its finding says it);
- gone for two frames: it went off, and ours with it. Not found, 8 m apart, or no colour draw of ours gone to the card for 6 frames (a scene
  without the arms, a pass that can't host it): the game's own is shown again, said once with why. A magnified sight looked through (its picture has
  nothing of the mod's in it): the game's own is given back once ours is within 3 cm of it, or a second after it was found, ours drawn 2 frames more. The
  game's own shadow is out with its mesh; ours has none. `oneflight 0`: the handover as above.

**The let-go at the swing's peak** (`peak`; part 1). In all 23 throws of 2026-12-22's logs the fastest 80 ms ended in the very frame the grip opened: the
hand was still speeding up. A hand still doing so keeps the grenade till the peak is past, 0.12 s at the most; the fastest 80 ms within 0.12 s before
the opening and up to the let-go is the throw's; of a wind-up and a swing the swing counts. A hand at rest or slowing lets go in the same frame as
before. One swing is one throw, however early or late in it the fingers open: it counts by its peak, always (within a tenth of the same launch from 50
ms early to 80 ms late; before, 17 to 25 m/s of one swing). **The power a curve** (`curve`; part 2): the peak's speed times 3.8 up to 2.8 m/s, times 5.6
from 4.1, smooth between, at most 25 m/s; strength, ratio and most say nothing with it. It was fitted to speeds measured the old way (times 4.17 and 6.67),
and the peak's is more by an estimated 1.09 for a lob and 1.20 for a full throw (`kLobOver`, `kFullOver`: no recorded swing yet). Each let-go's line gives
both speeds, and 0.2 s later the hand's speed and way every frame round it: from those the two can be measured. A hand still speeding up at 0.55 of
`throwspeed` or more (1.0 m/s) makes a soft toss, whole from 0.75 of it; it was a drop below `throwspeed`.

**The view through the throw**: a throw whose instant copy leaves the hand drawn forces `throwview hands` for that throw (from its key till the
view's hold ends, grenades.cpp g_copyView): the game's throw arm and its grenade never shown with it, so never a second grenade. A throw with no copy
drawn (the hold owed, the run's first take before the game drew its M67 on a PC with no kit yet, a hand whose glove isn't drawn, a copy that couldn't
start, a test's flown unseen) keeps the view as grenades.txt says: the game's throw arm and its grenade as before, never a throw with no grenade
seen. The ring alone (on the finger after a throw, no body, no copy) never takes the game's own M67 draw (its throw arm's grenade would go, only the
ring left): it's drawn after the arms' draw, and the game's M67 as before.

**Fallbacks**: refused before the key (bf3 not in front, the game busy, none left, scripted, asleep): no copy, the grenade back with the stow sound
as before. A copy that can't start (numbers not finite, a body not rigid): the throw as before, from the start pulled in, said. The give-up, the data
put back, the dud's rules: as before.

## Settings (build\grenades.txt)

None of these words does anything with `grenades 0` (p5).

| Word | Default | What |
| --- | --- | --- |
| `show 1/0` | 1 since it was filmed, 2026-12-16 (src\grenade.h `kShowForEveryone`: the one constant for everyone) | the M67, its pin and ring in the hand, the fingers on it, the instant copy at the let-go; 0 as before |
| `first 1/0` | 1 | the run's first take drawn too, from the M67's kit (Layer 2: build\m67\kit.bin, learnt from the first throw this PC saw); 0: nothing of the kit read, kept, made or drawn, and none learnt |
| `instant 1/0` | 1 with `steer 1` | the copy at the let-go and the handover (a player's throw: only from the body drawn in the hand, so only with `show 1`); refused with `steer 0` (said once); forces `throwview hands` for a throw whose copy is drawn |
| `visual copy/game` | copy (m67rows.h, filmed 2026-12-16) | copy: the shot's SpawnVisualAtWeaponBone (+0xBE) written 0 at the key, put back with the rest |
| `peak 1/0` | 1 (`kOnForEveryone`) | the let-go at the swing's peak, within 0.12 s round the fingers' opening; 0: as they open |
| `curve 1/0` | 1 | the power by the curve; strength, ratio and most say nothing; 0: strength over ratio, at most most |
| `oneflight 1/0` | 1 | ours drawn from the hand to the bang, led onto the game's own, that one's mesh kept out; 0: the handover at the count's drop |
| `camera off/game` | off with the instant copy (m67rows.h, filmed 2026-12-16), else game | off: the shot's ForceSpawnToCamera (+0xBD) written 0 at the key, put back with the rest; said, for any steered throw |
| `deploy 0/game` | game (m67rows.h) | 0: the firing data's DeployTime (+0x0C) written 0 at the key, only where its fingerprint (0.0, 0.25, 2.0 after it) is the M67's (step DT decides) |
| `walls 1/0` | 1 | the sweeps (the path's and the eye's); 0: the start pulled in as before |
| `converge 1/0` | 1 | the slide onto the game's path (read; not wired till the start rule is measured) |
| `ring 1/0` | 1 | the ring falls and lies (the loose ring isn't built: gone either way) |
| `late` | 0.45 / 1.10 | s from the key with no grenade out before the copy is hidden (0.2-2) |
| `lead` | the record's, else 1/72 | s the write leads the copy (-0.05-0.10) |
| `lefthold inverted/mirror` | mirror, upright (grenaderows.h `kLeftInverted` false, 2026-12-17) | the left hand's M67 turned over (the ring towards the free hand) or upright (the ring behind the index's knuckle); each with fingers of its own |
| `grip fitted/game` | fitted | read, and nothing more: the fingers are always the fitter's (the game's own hand is up to 20 mm in the body) |

weapon.txt's words for the tests:

- `grenadeprobe 3` (a level, as `grenadeprobe 1` and `2`: kept while its line is in weapon.txt, 0 without it): each throw's lines, its flight looked
  for, and the record: the game's own hold frame by frame (the M67's bone 0 on the game's right palm, bone 32, with its pin and the game's right hand
  of the same frame, `hold` lines), the world's draws within 3 m of the copy (`world` lines: each throw's own from its copy's start, each draw at
  its place once a frame, both eyes and every pass alike, up to 4,000 a throw; only a draw placed by its own palette), the handover (`handover`
  lines), appended to build\m67\record.txt beside the DLL at the throw's summary (never written from a draw's thread). It also keeps and pins the
  M67's draw (for the record), with grenades by hand on or off.
- Acting once, at the read that has their line, and only with the stand-in on (`standin 1`); tools\weaponkeep.ps1 never carries them from one film to
  the next:
  - `grenadehold <left|right> [s] [out]`: the M67 held still in that hand for pictures (up to 60 s, the pin out with "out"): drawn only with
    `grenades 1` and `show 1`, and once the game has drawn its own M67 in that run or this PC's kit is adopted (Layer 2); said otherwise;
  - `grenadethrow ... [visual] [deploy0] [nokey]` and `grenadehand ... [visual] [deploy0] [nokey]`: steps D and DT's writes (`visual`: the shot's
    SpawnVisualAtWeaponBone 0; `deploy0`: DeployTime 0); `nokey`: the key refused as if bf3 weren't in front: the data put back at once, nothing
    thrown, no copy (step H7: nothing may fly).

## The rows and how they're measured

`src\grenaderows.h` (the fit) and `src\m67rows.h` (the record) say where every number comes from.

| Row | State | From |
| --- | --- | --- |
| the M67's mesh (kMesh: its body's middle and radius, the spoon's line, the pin's axis and length, the ring's hole; kPulledColour, kPulledDepth: the pin and ring among its indices) | measured | the game's own files (step 0: `build\gamesounds.exe --mesh weapons/m67/m67_1p_mesh --out build\m67`, 2026-12-16: mesh_7065_0_* and mesh_7065_7065_*, the same 7065 indices each as the game's two draws of it), read by `grenadefit --game` |
| the game's own hold (kGameHold) and the ring's bone on the body's (kRingRest) | measured | the record's `hold` lines: two throws, 114 frames, the hand and the M67 still together at 0.556 to 0.619 s after the key in both: 10 frames, none further than 0.061 mm from their mean, the ring's within 0.005 mm |
| each hold's seat, every finger and the thumb closed onto the body, either hand, both meshes (kHold, kFingers, kContact) | fitted | `grenadefit --fit right`, `left`, `upright` |
| the pin hand's hooked index and the ring on it (kPinHand, kRingOnIndex), either hand, both meshes | fitted | `grenadefit --ring` |
| the left's way round (kLeftInverted) | chosen: upright (the owner, 2026-12-17, of the turned-over one: "He's holding the grenade upside down") | `grenadefit --look`: both fitted, the ring's side looked at |
| the projectile's world-draw fingerprint | **owed** | a throw by the hand with its copy flying whose grenade the game lets go (below: why this record has none) |
| the lead | **owed** | the handover line's distance over several throws |
| visual and deploy's defaults, the start rule | **owed** | steps D and DT, under an open sky |
| Layer 2's pieces (the shaders, the layouts, the textures, the states, the material constants) | learnt on each player's PC, never shipped | the game's own draws of its M67 at the first throw that PC saw (build\m67\kit.bin: Layer 2) |

### What the fit comes to

The exact measure (tools\grenadefit.h): the hand's skin at points no more than half a millimetre apart, each tested for being inside the M67 (its whole
mesh: body, spoon, fuze, and the pin and ring) and how far it is from the nearest surface there, and the M67's own points in the hand's closed skin the
same way; the fingers against each other too; the pin and ring at every place of their way out. In mm, + off the body, - in it; a finger's knuckle, middle
and last part (the thumb's base, middle and last); nothing is deeper than 1 mm in any of them, so there is no list of parts past it:

| Hand | Deepest | Palm | Thumb | Index | Middle | Ring | Little | The ring from the hand |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| the Marines' right | 0.78 | 5.7 | 3.7 -0.2 -0.7 | 2.9 -0.7 -0.7 | 0.9 -0.6 -0.7 | 0.7 -0.7 -0.8 | 1.4 -0.8 -0.7 | 21.4 |
| Dima's right | 0.80 | 6.2 | 3.7 -0.8 -0.8 | 1.2 -0.7 -0.7 | -0.8 -0.8 -0.8 | -0.1 -0.5 -0.8 | -0.7 -0.7 -0.7 | 27.8 |
| the Marines' left, turned over | 0.92 | 4.4 | 6.5 -0.1 -0.6 | 3.5 -0.6 -0.7 | 0.4 -0.6 -0.6 | 0.1 -0.7 -0.7 | 2.8 -0.8 -0.9 | 23.9 |
| Dima's left, turned over | 0.80 | 6.2 | 1.2 -0.1 -0.7 | -0.3 -0.7 -0.8 | -0.1 -0.7 -0.7 | -0.3 -0.7 -0.8 | 2.4 -0.7 -0.7 | 23.3 |
| the Marines' left, upright | 0.86 | 4.5 | 6.9 -0.2 -0.7 | 4.1 -0.7 -0.8 | 0.4 -0.7 -0.8 | 0.1 -0.7 -0.7 | 3.2 -0.6 -0.8 | 9.9 |
| Dima's left, upright | 0.88 | 6.5 | 0.9 -0.2 -0.7 | -0.4 -0.6 -0.8 | -0.3 -0.6 -0.8 | -0.3 -0.7 -0.8 | 4.3 -0.9 -0.3 | 11.7 |

The pin and ring never touch the holding hand on their way out; no finger is more than 0.62 mm in another. The glove's cuff, which the forearm draws, is 28.6
mm off the M67 or more however the wrist bends in its range (`grenadefit --wrist`). On the hooked index the pin and ring are 0.47 mm in it at most (the
Marines' right), 0.09 (Dima's right), 0.70 (the Marines' left), 0.48 (Dima's left), the other fingers closed beside it.
(Left to the grip, half bent, the middle finger had them in it: 2.59 mm on the Marines' left at a grip of 0.4, 2.29 on their right, 1.93 on Dima's right,
1.63 on his left at 0.6; found by the lane's review. grenadetest q7 holds it at every grip.)

Nothing moves the pin hand itself: it's drawn at the player's own, the ring coming to its finger. With that finger in the ring in the fuze, the hand as the
ring sits on it, the Marines' left index is 12.1 mm in the right hand's thumb on the spoon (7.7 with the pin 1 cm out, 1.6 at 2 cm); turned round the ring
by 17, 38 and 1 degrees (the M67's axes), 1.55 there and 1.48 in the M67, its thumb 2.0 in the M67 with the stick touched (moved a millimetre or so too, 1.45
at most: `test 17`'s place, above). The other three hands are in nothing there, the thumb out or folded (2026-12-16; the left's upright hold aside, whose
ring is behind its own knuckles).

Checked a second way that shares nothing of that measure (2026-12-16, the meshes posed by the mod's own chain and both filled into 0.2 mm cells, a cell
inside where a mesh's triangles take more than half of all directions from it): the hand 0.72 to 0.90 mm in the M67 at most, the M67 0.65 to 0.79 in
the hand, no cell of either deeper than 1.5, in all six. Its program, its numbers and eight cross-sections of each hold are with grenadefit's pictures in
the main checkout's build\fits\m67_1216. What those pictures show that isn't the hold's: the Marines' left glove as dumped lacks three single
triangles (by the thumb's web and at two fingers' bases, 10 to 16 mm long), small dark gaps from the fingertips' side only.

The game's own hand on its own hold, measured the same way (`grenadefit --game`), is 20.5 mm deep in the body at its deepest on the Marines' gloves and
19.5 mm on Dima's (the middle finger; every part of every finger 4.5 mm or more): the game's hold is made for a glance at the view's edge, not for a hand
held up to the eye. So each hold starts from the game's (turned 8 to 20 degrees from it, moved 3 mm at most across the palm), brought 15 to 16 mm out of
the palm, and the fingers are the fit's own.

**As it leaves the hand** (`grenadefit --letgo`: the opening hand of the paragraph above, the body on its way as the hand sees it, 72 frames a second,
both ways round, points a millimetre apart), every hold and mesh:

| Its way | Deepest, mm |
| --- | --- |
| staying with the hand a tenth of a second | 0 on the right and the Marines' left; 1.0 and 1.2 on Dima's left (the knuckles' pads, 0.7 and 0.8 in the let-go's own frame) |
| a throw out of the palm, along the fingers, between the two (the hand braking behind it at 60 m/s2, or the body 4 m/s faster than the hand), or 4 m/s past the little finger | the same in the let-go's own frame, then nothing |
| a drop, the palm down or the fingers down | the same in its first two frames, then nothing |
| a drop, the thumb up or the fingers up, or half way between; the fingers up with the palm 20 or 45 degrees up or 20 down, or the thumb 30 degrees up | 0.9 at most in its first five frames (Dima's left's pads still), then nothing but 0.7 at most in two frames as it passes the hand's end (the Marines' upright one) and 1.2 in one on the heel (Dima's upright one, the thumb 30 degrees up) |
| a drop, the fingers up with the thumb 30 degrees down | the same; **2.2 and 1.9** on the Marines' upright one, two frames, the thumb's tip |
| a drop, the thumb down | from a ninth of a second on, as it passes the thumb's end: **2.5 and 4.2** on the right, two frames; **10.2 to 12.8** on the left's holds, four or five |
| a drop, the palm up | it lies in the palm for a ninth of a second, then goes through the hand in two frames: **29 to 31** |

The last two are left as they are: a real one would lie on the upturned palm, or on the thumb, and neither the copy nor the game's own grenade, which
comes out where the copy is, can lie on a hand. As the hand opens and is held open its fingers are 0.9 mm in each other at most, 1.4 in one frame (Dima's
left, the little finger and the ring in the let-go's own); then they go back to the controller's own, as any free hand's are.

### The game's own M67 comes out before the face

**Settled the same evening: both words below are written at the key now, and it no longer does.** Found in the films of 2026-12-16 (Comrades, Dima's hands;
`grenadehand`'s throw and drop, 16 pictures each, build\survey\m67_throw and m67_drop): the game's own M67 wasn't first drawn where the copy is, which its
start is written to, but before the player's face:
at (0.047 right, 0.145 up, 0.75 ahead) of the eyes for the throw and at (0.044, -0.36, 0.38) for the drop. Both come from one place, about 0.045
right, 0.18 down and 0.38 ahead, after 0.03 to 0.05 s at the speed written (which it does follow). So a player sees the M67 leave his hand, and a
third of a second later, with the copy metres out, a second one half a metre before his face, flying the same way; three or four pictures on the copy
goes (the count's drop is read that much after the game's is drawn), and the second flies on alone, a third of a second behind the first.

Its data says why: the shot's SpawnVisualAtWeaponBone is 1 (what's drawn starts at the weapon's bone, the game's throwing hand), its ForceSpawnToCamera 1
(the grenade itself at the camera, the written start not used: grenades.md "Steer 1: what C1 answered"). grenades.txt has the words for both, each written
at the key and put back with the rest: `visual copy` (the first 0) and `camera off` (the second). Filmed four ways with the drop (`l_rec5.ps1` step 44,
m67_16_dropover_a to _d: with neither, with the first, with the second, with both): **it takes both**. With both the game's M67 takes over where the copy is,
nothing before the face, in the drop and in the throws of either hand, the pin by the finger or by the teeth (m67_16_throw, 16_handover, 17_throw,
17_handover, 18_throw, 19_throw: one grenade, one arc from the open hand over the van and down behind it, the count down 0.35 to 0.36 s after the let-go).
So both are the record's defaults (kVisualCopy, kCameraOff in m67rows.h), written only with a copy that was drawn leaving the hand.

In those films one picture had the thrower's arm 6 cm to the side in one eye alone (17_handover's picture 12, 0.42 s after the let-go): not the grenade's, but the
mod telling the right eye's view for the left's in the one frame where the number of first-person views changes, as at any gun switch. Cured the same night
(src\eyeorder.h: the eye told by the pictures gone out so far in the frame itself).

### The world lines settle no fingerprint

The record's 732 `world` lines are all of one throw, the third of the four: the hand's own (`grenadehand`, the only kind with a copy to look near). The
game never let that grenade go ("its grenade the game's weapon never", "no grenade out 2.2 s after the key: the throw given up": it stood still for
15.8 s from 3 ms after the key, the runbook's step 3), so none of the 18 different draws found within 3 m of the copy is a grenade, and none moves as
the copy does: the rifle in the hand and its sight, the arms, the rest of the first-person gear, and two things standing still. The other three throws
came out but had no copy. kPrintMeasured stays false: the copy is hidden in the frame the game's count is read down. It takes one throw with a copy (with
`grenadeprobe 3`) whose grenade comes out within 3 m of it: a film round's drop (step 3), or any throw once the game's own starts at the copy (above).

Before the record there were only the probe's `Grenade hold:` lines of 2026-12-02, four a second, on the game's right wrist: they gave the mesh's origin 10.3
to 10.8 cm from the palm's middle, as the record does, and the M67's bone 1 37 to 38 cm from its bone 0, taken then for a pulled pin in the game's other
hand. It isn't: the ring's bone has a space of its own, 40 cm from the body's, with the ring in the pin's eye all the while (kRingRest). Its bone 2 is
garbage (metres away, a different place each time): nothing but bones 0 and 1 is drawn.

## The runbook (nobody in the headset; never main's build\; "standin 0" before handing over)

Steps 1, 3's hold, 4 by pictures, 6 and 7's rounds on Dima's hands are done (2026-12-16). What's next is 7's H5, H7 and the Marines' gloves.

1. **Step 0, done** (2026-12-16): `build\gamesounds.exe --mesh weapons/m67/m67_1p_mesh --out build\m67`, from the game's own files (the game not
   running, into the worktree's build only). `grenadefit --game` reads it for kMesh.
2. **Setup**: weapon.txt `standin 1 10`, `forceheadless 1`, `grenadeprobe 3`; grenades.txt `grenades 1`, `steer 1`, `strength 4`, `log 1`. Uprising's
   save up_OutsideBazaar_2026-12-02 by LOAD LAST CHECKPOINT (Swordbreaker's van for walls).
3. **M**: `grenadethrow 0 50 14` (a dud, the game's delays): build\m67\record.txt gets the hold frames (`hold` lines: any throw the game draws its
   M67 in records them). Then `grenadehand 0 8 -5` (a dud, the game's delays, from the stand-in's right hand): its copy flies unseen and the world's
   draws within 3 m of it are recorded (`world` lines: only a throw with a copy watches the world, so never by `grenadethrow`), with the `handover`
   line at its hiding. The hold lines: done. m67rows.h's fingerprint (kPrintMeasured, kProjectile) from the world lines (the draws that follow the
   copy's path from the out on): still owed. The one `grenadehand` recorded was lost: the game stood still for 15.8 s from 3 ms after its key, as the
   run's first ray cast put its hook into the game, and it never took the key. lane-comrades-1216's 648e0a5 puts that hook on behind the first loading
   screen; without it have something use the ray cast first (a magazine or a gun let go of). Read the summary's "its grenade the game's weapon from ...
   to ..." before the world lines, and throw before the kit's three grenades are gone. **Now easier with a film round**: freehands.txt `test 16` with
   `show 1` and no burst; its drop at 22.5 s has the copy and the game's own within 3 m of each other all the way down.
4. **D**: `grenadethrow 0 50 14 zero from 0.4 0 0.5`, three ways: as it is, `visual`, `visual nocamera` (grenadeprobe's look finds the grenade's
   flight in the game's memory): the start honoured when its first place is within 2 cm of the written start. Set kVisualCopy, kStartRule. Once the
   fingerprint is in, `grenadehand 0 8 -5 zero` gives the handover line ("the game's grenade X cm from ours at its first drawn frame") over several
   throws: kLead from it. **By pictures**: step 7's drop's hand-over (`test 16`, `burst 22.78 1`, `standin 1 -40`) with grenades.txt as it is, then with
   `visual copy`, with `camera off`, with both: where the game's own M67 is first drawn says which are needed ("The game's own M67 comes out before the
   face"). **Done by pictures (2026-12-16): both.** The handover line's distance, kStartRule and kLead are still owed.
5. **DT**: `deploy0` against without, 3 throws each: the key-to-out times. Set kDeployZero.
6. **The fit, done** (tools\grenadefit.cpp, offline; build\m67, build\mesh_13755_15051_* and build\gamemesh\arms1p_rus_mesh beside it):
   `grenadefit --fit right`, `--fit left`, `--fit upright` (each prints its hold's and its fingers' rows for both meshes), `--ring` (the ring's rows),
   then grenaderows.h filled and `grenadefit` with no word: the rows as they're shipped, measured (its exit code: how many aren't clean); `--wrist`: the
   same with the wrist bent; `--letgo`: the hand opening as it leaves, 20 ways (its exit code: how many aren't clean: 13, the palm up and the thumb down
   in each of the six holds and one more: above); `--look <folder> 900` draws every hand from the player's eye and six sides, the pin in, half out and
   out, the hand dropping it (the palm down, the fingers up) and throwing it frame by frame, and the ring on the index: every one looked at, zoomed,
   before anything is called clean. The fingers are fitted at width 1 with the fingers whole, as either hand is drawn by default (leftlike.h), never at
   the old 1.15 and 0.88 (grenadetest q4, l6).
7. **Pictures in the game**, grenades.txt `grenades 1`, `steer 1`, `show 1` (burstnow 16 10, never 16 5; frame-by-frame film for every transition;
   tools\disparity.ps1 on every pair). The game must have drawn its own M67 once in the run first (`grenadethrow 0 50 14`), or this PC have the M67's
   kit (the log's `Grenade kit: adopted`). H1 `grenadehold left 8`,
   H2 `grenadehold right 8`, each again with `out`, and once with `lefthold mirror`; H3 the pin (take, hook, pull, the ring on the finger, gone), H4
   `grenadehand 0 8 -5 zero` from the let-go through the out, H5 a throw at a wall from 1 m, H6 `grenadehand 0 0 0 zero` (a drop), H7 the same with
   `nokey`, H8 the cost held against none; H9 the same two holds on a Marine's gloves (Swordbreaker, Uprising, Guillotine, Rock and a Hard Place) and on
   Dima's hands (Comrades). Side by side with grenadefit's own pictures: the same hand, the same places touched. Then kShowForEveryone. **Dima's half
   done (2026-12-16, H1 to H4, H6 and H8's frame counts by the film rounds), and kShowForEveryone set; owed: H5, H7 and the Marines' gloves.**
   **H3, H4 and H6 by a player's path**: the film rounds (below). `grenadehand` and `grenadehold` don't show a let-go: the one flies its copy unseen, the
   other goes on drawing the M67 in the hand.

### The film rounds (freehands.txt `test 16` to `19`)

Scripted hands that do what a player's do, by the same rules from the take to the let-go (src\freetest.h's head has every step's time; tools\m67roundtest.cpp
runs them without the game: 72, 90 and 120 Hz, two line-ups, both gloves, the head level and looking 10 degrees up; the self-test's "The M67's film rounds").
Every grenade they let go of is a dud, unless freehands.txt says `live` (`live 0` is duds too). One a round's hand took stays a dud whoever lets go of it: else, its
pin out and a real controller woken there (somebody picks it up, the headset on), that hand's open grip would let go of a live one at the player's feet
(m67roundtest l1). Each runs once and keeps its last pose; `test 0`, then its line again, for another.

| Test | What | Seconds | Grenades |
| --- | --- | --- | --- |
| 16 | the left takes one, shows it 1 s, puts it back; takes one, the right (the rifle let go of) pulls the pin and shows the ring; a throw; another taken, its pin pulled, let fall palm down; the rifle taken up again | 27 | 2 |
| 17 | the same by the right hand, the left pulling the pins | 27 | 2 |
| 18 | the left's, the rifle in the right throughout: the pin by the teeth, held beside the rifle, thrown | 8 | 1 |
| 19 | the right's, the rifle in the left by its front: the same | 10.5 | 1 |

**The pictures**: freehands.txt `burst <seconds into the round> <frames between>` beside the `test` line takes 16 (build\eye_burst_0..15.bmp, each the
left eye's and the right's side by side), the first the very picture with the hands of that moment of the round (src\burstcount.h), picture k at s + k
n / 72 s. Writing them stops the game 0.7 to 1.4 s after the last, so a burst with a throw in it must outlast the throw's 0.69 s: every 4 frames from 0.05 s
before the grip opens. The same `test` with another `burst` line, written while the round runs, arms it again: a time more than a tenth of a second after the
last picture before it (sooner is past by then, and takes none). Stopped in its middle (`test 0`, or `off`),
a grenade in a hand goes back to the chest, none used; but the rifle the round had let go of (16's from 5.5 s, 17's from 0.5) lies on the ground, where
the stand-in's hand never takes it: `off` for a second, then the next `test`, puts it back in the right hand, as LOAD LAST CHECKPOINT does.

**Before the first** (a fresh launch): weapon.txt `standin 1 10` (no numbers after the look: another film's turned or moved hold puts the rifle elsewhere),
`forceheadless 1`, `heldtest 0` (its scripted left would move with the round's); LOAD LAST CHECKPOINT; weapon.txt `grenadethrow 0 50 14` once (the game
draws its own M67: nothing is shown in the hand before that), "the test's dud over" waited for, its line out, LOAD LAST CHECKPOINT again (three grenades).
Between a dud's let-go and the next take 7 s at the least (its data is put back 6.7 s after: a take before that takes nothing, and says so).

| Shot | freehands.txt | What's right |
| --- | --- | --- |
| the take, brought up | `test 16`, `burst 1.9 4` with `standin 1 -55` (the chest is under the picture of a level head; `off` once the pictures are written) | the open hand at the chest, the M67 in it from the frame it closes (2.0), its fingers on it at once |
| put back | `test 16`, `burst 4.2 4` with `standin 1 -55` | the hand with it going down to the chest, empty and open from 4.72 |
| the hook and the pull | `test 16`, `burst 7.2 5` | the finger into the ring (7.31, picture 2), the ring with the finger all the way (from 7.9), off the fuze at 8.03 (12) |
| the ring shown | `test 16`, `burst 8.15 5` | round the index, the other fingers beside it, gone a second after the out |
| the throw | `test 16`, `burst 10.15 4` | the M67 in the hand till 10.21, then out of it ahead of the palm, the hand opening round it; the arm held out after it whole, its sleeve on (the films of 2026-12-16 have it 17 cm past its reach there, the sleeve off: the round's own swing, shorter since) |
| the let-go's own frames | `test 16`, `burst 10.17 1` (its pictures are written from 0.17 s after the let-go, the game's throw still under way: should the game not finish that throw, "the throw given up" in the log, the pictures hold all the same) | no picture without it, none with two, no jump, no palm through it |
| the hand-over | `test 16`, `burst 10.46 1` | one M67; the game's where the copy was |
| the drop | `test 16`, `burst 22.45 4` with `standin 1 -40` (with the films' 10 degrees up it's out of the picture before the game's M67 is out; `off` by 25.3 s: the rifle is taken up at 25.5, at the belly too with the head so) | it falls out from under the palm (from picture 2), not through it, and on down to the ground; the hand-over seen nearest: 0.9 m from the eye, 85 pixels wide, five times the throw's, the game's M67 where ours was (picture 7) |
| the drop's hand-over, frame by frame | `test 16`, `burst 22.78 1` with `standin 1 -40` | ours falling from 0 (22.79) to about 7, the game's own from about 4 on, where ours is; wrong: a second, twice as large, right of the middle, before the face |
| the teeth, the left | `test 18`, `burst 2.0 5`; in a round of its own `burst 3.0 2` | the fuze to the mouth (2.34, picture 5), the ring gone once yanked (3.19, 7); the rifle in the right all the while |
| the teeth, the right | `test 19`, `burst 3.3 5`; in a round of its own `burst 4.3 2` | the same (3.55, picture 4; 4.41, 4); the rifle in the left by its front all the while |

## What the owner tries in the headset (once the pictures pass)

From the first take after the game's first throw (from a run's very first take once this PC has the M67's kit, Layer 2): the M67 in the hand that
took it, held as he described it, the spoon under the hand, the ring towards the other hand; the other trigger hooks and pulls the ring; the grenade
leaves the hand the moment he lets go, the game's grenade taking over with no jump and no second grenade; a drop at the feet, a throw at a near wall;
the right hand takes and throws; whether strength 4 feels right.

## Per-frame cost

Nothing with `grenades 0` or without `show 1` (one flag read per first-person draw). Held: one or two host calls a pass and eye (the pin in, 4 draws of
2,355 triangles a frame; out, the same triangles in up to 12 runs), a save and restore each. Flying: two sweeps a frame at 72 Hz, the eye's and the
path's (4-11 microseconds each on the game's thread; three or four in a frame with more of the path to cover), one compare per world draw from the key
till the out and 0.5 s, only with a fingerprint known or `grenadeprobe 3` (a draw that would count also asks its bound constant buffers once, and the
fingerprint's its places under a lock). The kept M67: its mesh's copies on the card (about 1 MB).

The M67's kit (Layer 2): at Present an atomic, a tick read and two compares a frame with nothing to do; a look every 250 ms (every second once adopted or
saved: a few of gunhost's lookups); while its draws are adopted, a lock and a search of a sorted list for each host (SameBlock). Its save, once a run:
the card's copies of the two draws' buffers and textures (a few MB), at most 1 MB a frame, and up to 16 maps a frame without waiting, over a handful
of frames; the planning and the file on the mod's own thread. Learning (a run with no kit only): each shader's code and each layout's elements kept on
it as the game makes it, about 17 MB of the game's 32-bit memory that run (40 MB at most), freed with the objects; with a kit, one flag's read per object
made. The kit's objects: the M67's own textures and mesh once more on the card, for the run.

## What isn't built, and why

- **Layer 2 in the game**: built and tested offline (above), not run in the game yet. A PC that never saw a throw still shows nothing on the first take
  of its first run with it: that throw is what the kit is learnt from. Its light: the arms' own where the arms' pixel shader reads the M67's light block
  the same way (the kit says how many of the game's shaders do), else the light at the throw it was learnt from, wherever the grenade is now. Which slots
  of the M67's draws are the pass's and not its own is the game's to say (its `read back from the card now` line): each is drawn with the arms' own of
  that slot if it's of the same kind, else with nothing, and its pictures are owed. A kit made in a run with other graphics settings (another kind of
  pass) is forgotten at the next throw and learnt again.
- **The loose ring** (loose.cpp `m67ring`): a round body in the casings' pool; the ring is gone when the finger lets go meanwhile.
- **The converge**: its math is in (a5) but the game's start rule (m67rows.h kStartRule) is owed; till step D says, ours is hidden at the out and the
  game's grenade starts where its rule puts it (a jump of the distance between, at worst the launch's pull-in).
- **The fingerprint**: none known (the record's world lines settle none: above); the copy is hidden in the frame the game's count is read down: never a
  frame with neither, but three or four with both (the game's is drawn that long before its count's drop is read).
- **A hand to lie on**: the copy is drawn clear of the palm, its heel and the cuff as it falls past them, but one let fall onto an upturned palm goes
  through it, and past a thumb pointing down through the thumb's end (above: As it leaves the hand). It would take the hand's shape in the copy's flight,
  and the game's own grenade still wouldn't lie there.
- **The spoon flying off** at the let-go: the copy flies with it on. It's a piece of the mesh of its own (the colour draw's indices 0 to 5 and 2328 to
  3905, the depth draw's 10632 to 12215), so it could be drawn apart as the pin is.
- **The teeth's pin falling from the mouth**, the ring staying while the pin hand is lost: with the loose ring.

## What was learned building it

- The ring's bone is never the body's: the design's one draw with B in both would have put the ring 40 cm from the fuze. And the cotter pin isn't on
  the ring's bone but on the body's, so a pin that slides out has to be drawn by its own run of indices (both found when the mesh came, 2026-12-16).
- A hand measured only by its own skin's points missed the spoon, a thin plate whose edge went into the palm between them. Both ways round, always.
- One set of fingers doesn't fit two meshes: the Marines' numbers left gaps under Dima's thinner fingers. One seat does (the M67 in the same place
  in either), so the palm's row is shared and the fingers' aren't.
- The left can't be the right's mirror image: the M67 has one ring, on one side. Turned over, the ring goes towards the free hand; upright, it's behind the
  index's knuckle where the free hand would have to reach round. Turned over looked upside down to the owner (2026-12-17), so upright is the
  default; the pull over the top is to be tried in the headset.
- A hold that's clean says nothing of the frames after it: let back to the controller's own fingers, the hand closed through the body it had just let go
  of, the thumb most of all (it never leaves the stick). Measured only when the let-go was asked about by itself (2026-12-16).
- Nor does a hand clean of the body say its fingers are clean of each other: opened onto straight fingers side by side they were 4 to 4.5 mm in one
  another, found only once the opening was measured finger against finger. The open hand is spread for that.
- A hook added onto the finger's bend goes wrong as soon as the trigger has closed that finger: the pull ring's index needed a pose, not more degrees.
- The new offsets are the game's own: g1 found SpawnVisualAtWeaponBone at Shot +0xBE (FiringFunctionData +0xBE), CollisionSpeedMultiplier at
  GrenadeEntityData +0xC0, MinBounceSpeed at +0xCC, WeaponFiringData.PrimaryFire at +0x08 and DeployTime at +0x0C (21 of 21 with the earlier 16).
- `DrawState` is a Windows macro (DrawStateA/W): the latched state is `grenadedraw::Latched`.
- A palm's bone as drawn isn't a turn (the glove's widening): composing the hold onto it drew the grenade wider with the hand; Rigid takes the widening
  off first, keeping a mirrored bone mirrored. But only a widening along the bone's own axes about its origin: handpose's is across the hand about its
  middle, 1.24 m from the origin, and a finger's slimming about its knuckle, so with `leftlikeright 0` Rigid alone left the hold 83 mm and the ring 67
  mm off (the review of int-1209). HandBone (handpose::RigidBone) takes them off as they were put on; Rigid then only makes the turn exact.
- FirstWins kept a pass of 0 as 1 but compared it as 0: a second claim of the same pass won again. Both ways now take 0 as 1 (k2).
- GrenadeFirstPerson left the game's M67 out when no pass key could be made, with nothing drawn in its place: now that draw is ours.
- The eye's line answered along another way said nothing of the copy's line; the design's "last proven-clear distance" would have let a start go past
  a wall there (o5).
- A reach measured between two controllers isn't one between the hands as drawn: with the owner's line-up the pin hand's grip point is 12.6 to 14.3 cm
  from the grenade's with its finger drawn right in the ring, past the 12 cm the pin asked for, so that finger hooked nothing (2026-12-16, found by
  putting the drawn finger in the drawn ring: n13).
- A line asked to the very place in question never proves it clear: it ends there. Ask past it (o11).
- The mouth and the left chest are one place to a player who looks down at it: a rule tried only with a level head pulled the pin of a grenade being put
  away (n17, n18). Play every rule looking down.
