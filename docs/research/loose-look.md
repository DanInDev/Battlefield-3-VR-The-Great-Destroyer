# Things lying in the world: seen through walls, and turning into another gun's (2026-12-21)

The owner: "there are some moments I could see magazines through walls that I guess are on the floor", and "if I pick up an ak74u on the floor, all those
mags on the floor morph into AK mags".

Code: src/looserules.h (the rules, no game calls), src/looselook.h and .cpp (run in the game), src/lightblock.h (the light), src/gunhost.cpp (draws kept and
drawn again). Test: tools/looseseentest.cpp. weapon.txt: `looseown`, `loosedepth`, `loosewalls` (on without a line), `loosetest`, `loosesurvey`.

## Seen through walls: the stencil, not the depth

What the mod draws in the world (magazines, cases, shells, a gun let go of, the grenade and the charges on the ground) it draws with the first person's own
draws. What the logs of build\logs say of those (each number read there, none guessed):

- Projection: `z = 1.000003 w - 0.060000` in 156 kept logs: near plane 0.060 m, the far one 20132.7 m (2594.5, 8530.8, 5991.9, 50.1 and 120.1 m on other
  levels). The world's own. Viewport depth 0 to 1, test LESS_EQUAL, written, D24S8, 4 samples, 4 targets. The first person's vertex shader does nothing to the
  depth. So a magazine's depth was right all along: 0.985003 at 4 m, 0.970003 at 2 m.
- Stencil of every first person draw, sights and glass too: number 32, test ALWAYS, op REPLACE. Of the world: number 2, test GREATER_EQUAL, op REPLACE (451 logged
  draws after the lighting, 2 in the G-buffer and the depth pass).
- Order in each eye: depth and stencil cleared (1.0, 0); the first person's depth pass; its colour pass (the G-buffer); then the world's surfaces into the same
  buffers; the lighting; the stencil cleared to 1; the transparent things; the first person's depth once more; motion blur where the stencil isn't 32.

The first person comes first, and where it marked 32 the world's `2 >= 32` fails: no wall is ever drawn there, however near. That's how the game keeps a gun
pushed into a wall in front of it. A magazine lying behind the wall was marked 32 too, so it was drawn over the wall: from any distance, in both eyes, whole.

The cure: the same draw with the number 2. The depth test then does what it does for everything else. Nothing else of the state is touched, and a state that
tests the stencil itself (the motion blur's) is left alone. A thing in a hand keeps 32, the held gun's own draws aren't touched at all.

What comes with it:
- The ground hides what's under it. Where the ground seen stands higher than the ground met (grass, broken terrain), part of a magazine goes under it, as the
  game's own casings do. Before, all of it was seen.
- Things lying get the world's motion blur (they had none, marked 32).
- "Ref 2 for all opaque surfaces" is read from two G-buffer draws only. A surface with a smaller number would still be drawn under a magazine: `loosesurvey 60`
  counts every draw's state in the running game. `loosedepth 1 N` tries another number.

What else could look so, and was made right: a magazine thrown at a wall. Loose things knew the ground alone, no walls, so it flew through and lay behind. Now
the game's own ray is asked a short way ahead of each big thing in the air (at most one a frame, none for a thing at rest), and what it meets steeper than a
floor is a plane it bounces off (`loosewalls 0`: as before). Casings aren't asked for: 192 of them, and they're gone in 20 s. Neither is a gun let go of: its
barrel can be through a wall as the hand opens, and it would be thrown back at once.
- The answer comes two or three frames late. At 30 to 45 a second, or thrown from close by, a thing can be through by then: it started from the wall's open side,
  so the frame it's told, the wall counts for it from as far behind as it has got (1.2 m at most), and it's put back.
- A wall counts for the thing that met it alone. One falling close behind the same wall isn't pulled through it.

## What is drawn, in which pass, by which number

Lying means on the ground or in the air, out of any hand. "First passes": the first person's depth and G-buffer draws at the start of each eye. "Last pass": its
depth once more after the lighting (the world's depth copied to another buffer first, resolved from 4 samples; read in bf3vr_1105_1342.log, draws 0 to 995).

| Thing | Drawn by | First passes | Last pass | Shadows |
|---|---|---|---|---|
| M416 magazine lying | DrawGun, or gunhost when another gun is out | 2, was 32 | 2, was 32: marks nothing for the motion blur to leave out | none |
| held gun's magazine lying | DrawHeldPart, or gunhost | the same | the same | none |
| a shotgun's shell lying | DrawHeldPart's shell draw, or gunhost | the same | the same | none |
| launcher's and SMAW's cases lying | DrawArms, DrawLauncher, or gunhost | the same | the same | none |
| the old straight fall (no physics for it, `loose 0`, the pistol's) | its own gun's draw only | 2 | 2 | none |
| a gun let go of | its own draws; gunhost while the game draws another | 2, its shells on it too | 2 | none |
| grenade and charges on the ground | GrenadeFirstPerson, gunhost | 2; in a hand 32 | the same | none |
| a magazine, shell or round in a hand, the held gun, the arms | as before | 32 | 32 | as the game has it |
| casings | casings.cpp, with the world's own state (2, since 2026-10-30) | the world's draws | not in it | none |

Shadows: the shadow maps' draws of the first person have other numbers in the stencil (2 and 0, knife.md) and aren't touched. So nothing lying casts a shadow, as
before. Each eye has its own view constants, and a lying thing is placed by the view bound for that very draw, so both eyes have it at one place in the world.

A magazine that lay on something that goes away (a car driven off, a door) asks for the ground again every 0.25 s and falls. What a door or a
car does to one it runs into isn't handled here (the ground under it alone is asked for); standing in it, it's hidden by it.

Kept through a load or a scene: at a new life, a checkpoint or another level everything lying is gone (`HeldChambered(true)`: loose, the old falls, the draws kept). A
scene keeps them: they lie where they lay in the world, placed by the view of each draw, drawn only when the first person's arms or gun are.

Not known: whether terrain, foliage or water write another number than 2 (`loosesurvey`).

## Turning into another gun's

`DrawHeldPart` drew every magazine of the kind "a held gun's" with the magazine's bones of whichever gun it was drawing. A magazine had no word of its gun.

Now each has a number when it's let go of (`looserules::OwnKey`: the kind of thing, the gun, the MP7's extended one or not, with rounds or without), and only
that gun's draws draw it. Each such draw is kept as it's drawn (gunhost: mesh copied on the card, shaders, textures and states referenced), and while the
game draws another gun, a pistol, a knife or none, the mod draws it from that, after the arms' own draws or the gun's, once a pass and eye. (A draw is
known by its range of indices and by the pass it was in: one range drawn in both passes is two draws.)

- The frame the guns change: the depth pass doesn't know yet, the colour pass does (`HostedNow`), and draws it with its own depth. No frame without it.
- Light: `$Globals` of the arms' and the guns' pixel shaders is one block of 64 bytes, `lightProbeShR, G, B, O`. Shaders that read that same block are noted as they're
  made (lightblock.h), and the block bound for the draw it's drawn after is used. So the light is this frame's at the player, as for a held gun's magazines
  before, never the one of the moment it was kept.
- A gun lying (not its magazines) keeps the light it was kept with: that's the light of the place it lies at, not the player's.
- A right hand not tracked as it lets go: the magazine still goes as a thing with its gun's number (from where it's drawn, by that hand's last frame). It had gone to
  the old straight fall, which any gun's draw showed as its own. That fall has its gun's number too now, and it's gone at a new life or another level.
- Let go of: 10 s after the last thing of its kind is gone, or at once at another level, a checkpoint or a new life.
- Room: ten kinds (as many as things lie), beside the guns' six; 48 MB of mesh copies in all, a gun's mesh shared by what it's drawn for. No room, or a state that
  can't be kept: said (`Loose: N draws of things on the ground couldn't be kept in the second (the last: why)`, again after 30 s or for a new reason), and not drawn
  while another gun is out. Never drawn as another gun's.

Not covered: with no first person arms drawn at all (some vehicle seats) nothing lying is drawn, as before. An M416 lying on the ground isn't drawn while another
gun is out, as before (its magazines are).

## The test line: what the picture has, not what should be

`loosetest 4 0 1.4` puts one down and says once a second how far it is, its depth, what the game's ray meets on the way, and what the card counted of it in one
whole frame (occlusion queries round its draws, nothing read back but the counts): how many draws, their number in the stencil, the samples put there, and the pixels
left of it in the last pass, against the whole world's depth. `hidden behind it` means 0 left; `seen through it, or past it` means some are; `not drawn` means there was no
draw of it. Without a last pass the number in the stencil decides, and the line says so. The queries are made only while the test's magazine lies. (The last pass is
known by its depth buffer: both eyes go into the same two, one for the first passes and one for the last: the same log, orders 0 to 1029 and 984 to 993.)

## Twenty seconds on the ground

The owner, 2026-12-21: "give magazines a despawn after 20 seconds per magazine on the floor". `loose::kLieSeconds` 20, each from its own rest. Out of view it's gone at
once; looked at, it sinks into the ground it lies on over 0.4 s, along the ground's normal, by its own height over it and 1 cm more. The ground hides it as it
sinks only with `loosedepth 1`. A gun let go of (`Spec::keep`) lies until it's taken. weapon.txt `looselie N` as before.
