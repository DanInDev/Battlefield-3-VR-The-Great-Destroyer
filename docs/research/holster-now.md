# A gun out of a holster, in the hand in the picture of the squeeze

`src/holsternow.h` (the rules, no game), `src/holsternow.inl` (its place in `src/hands.cpp`), `tools/holsternowtest.cpp`, `tools/holsterwalltest.cpp`. weapon.txt `holsternow 0/1`, on without a line; `0` is exactly the way before.

## What was slow

A gun drawn from a shoulder or picked with the D-pad or Y came with the game's own switch: the key, the game's slot 50 to 100 ms later, its first picture 0.32 to 0.35 s after the squeeze (337, 322, 332,
333 and 350 ms in the logs of 2026-12-22). Meanwhile the hand was empty, or held the gun before.

## What happens now

1. The squeeze that sends the key (or the pick) shows the gun asked for in that hand in the same picture, by the last draws the mod kept of it (`gunhost`), right after the arms in every pass of both eyes: its sight,
   silencer, light and magazine as it was put away. The hand is on that gun's own grip, as the game's own hand held it last; the other hand goes on that gun's front if it held the front of the one before.
2. Every draw of the game's own weapon is left out meanwhile (`HandTargets::stowed`): the old gun's from that picture on, the new one's first ones too. One gun in every picture.
3. The frame the hands know the game's own gun as theirs it's drawn and the kept one isn't. It stands where the kept one stood: its grip at the same place, its sights along the same line (`holsternow::Onto`), the glove's ease
   onto the grip taken as done.
   A gun of his own lying on the floor stays drawn there: by the game till its switch comes, by the mod's copy from then on (`LiesOn`, `NowLies`).
4. Sound and buzz at once. The game's aim goes along the gun shown.
5. The trigger does nothing to the game meanwhile, so the old gun never fires from the new one. A pull in that time is owed: pressed for the player once the gun is his, 100 ms down and 25 ms (one picture at least) up in turn (a gun of
   single shots only takes a press that begins once it may fire: at most about 0.14 s late), till its count goes down (a launcher's and a tube shotgun's too), 1 s at most. Where no rounds can be read (the knife) it's pressed once, 0.22 s.
   A pull on its way down as the gun comes, or made within 0.4 s of it, is such a pull too. A trigger held from before the squeeze does nothing till it's let go.
6. The gun shown stops at walls and on cover by its own shape, as the game's own in a hand does, its hand with it (`NowSolidGun`): out of the wall from about 0.2 s after the squeeze (the first answers, then the push's own 0.10 s), and
   the game's own goes on from the same push. The knife shown isn't stopped, only its hand is.

It ends at once, and what the hands had is there again, when: the game's slot hasn't changed 0.35 s after a pick's key (the times a moment holds the key back, a reload or the grenade launcher's shot, not counted, 1 s of them at most); a
holster's draw is given up (`drawback`, 0.35 s); the hand opens first; a scene, a load, a new life; free hands asleep; another weapon is asked for (that one is shown then); the game never draws it (1.2 s after its slot changed);
the mod's hands stop (a gun's seat, a jet's, the game's own arms, F-key off: `NowWatch`, told at the start of the next frame that runs; the trigger is let through 0.25 s after the hands' last frame).

## The knife

Drawn at the rib cage it's in that hand in the same picture, in the game's own hold on it. With the knife up, a gun drawn at its shoulder or picked is in the hand at once and the knife gone from it (`NowKnifeAway`), till the gun is the
game's; put back, the knife is gone in that picture, and the gun is in the hand it was in as the knife came up, or stays at its place if it was put away before. Refused by the game: the knife is in the hand again after 0.35 s.

## What is kept, and the first time

Every held gun's draws are kept while it's in a hand (`KeepForThrow`: `DrawHeldPart`), and with this the M416's with its sights and launcher, the SMAW's and the blades' too, under kinds of their own (`holsternow::KeptKind`: nothing
that asks for a gun on the floor finds them). A gun he carries doesn't idle out (`gunhost::Touch`, once a second); another level's kit starts afresh.

A gun that hasn't been in the hands since the level was loaded has nothing kept: it comes as before, with the game's own first picture, about 0.33 s after the squeeze. The log says so. From the second time on it's immediate.

## Not covered

- A gun left on the ground and taken up again through its place (the "give-back": the game's own take) comes as before.
- The kept gun doesn't come to lie on a thing under it by its own mesh for its 0.3 s (the mesh known then is still the gun's before): by its body's points and the walls only.
- How long the game's own raise takes before it lets a shot or a stab go isn't measured: the log's line about the pull says it.
- The magazine is as it was when the gun was put away.

## The log

- `Holster now: the M40A5 in the right hand in the picture of the squeeze, by its own last draws; the game's switch behind it` (picked with the gun before in the hand: `..., the MP7 gone from it; ...`)
- `Holster now: the M40A5 was shown in the right hand 0.33 s (24 frames; its own last draws in 48 passes of the left eye, 48 of the right): the game's own is in the hand`. No passes in an eye: it wasn't seen there.
- `Holster now: the pull made as the gun was drawn went to the game for 212 ms (2 presses): its round left`
- `Holster now: the M40A5 comes with the game's own first picture of it (none of its draws kept yet: ...)`
