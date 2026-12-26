# Night Shift's M40A5: its bolt and its magazine by hand (weapon.txt "bolt40", on with no line)

`src/bolt40.h` has the word and the rifle's numbers, `src/turnbolt.h` the bolt, `src/handbolt.h` the hand on it, `src/boltplay.h` its chamber by the game's
count, `src/boltrun.h` what's heard, felt and thrown, `src/boltbrass.h` and `src/boltdraw.h` its brass, `src/boltmode.h` the game's own cycle switched off.
`tools/bolt40test.cpp` runs all of it but the drawing without the game. Seen in the game on 2026-12-23 (Night Shift's balcony and second roof): the bolt by
either hand, the case flying out, the magazine by hand. Not yet: a shot looked at through the glass, the last round, the magazine button held working the
bolt (section 3). `bolt40::kOnByDefault` is the one constant.

- `bolt40 1`, or no line: by hand. `bolt40 1 0`: by hand with the game's own cycle left running unseen (to tell the two apart in a test). `bolt40 0`: as before.
- `heldtest 11`: a scripted left hand works the bolt once.

## 1. The bolt

On the gun's frame bone (3), x to its left, y up, z to the muzzle. From the game's own clip after a shot, 60 frames a second:

- its bone 1 turns 75.0 degrees about (-0.0006, 0.0403), then goes back 83.1 mm, forward, and turns down: 1.1 s in all;
- its knob (-0.046, 0.006, 0.411), so (-0.045, 0.075, 0.411) turned up;
- a case is out of the port with the bolt 76 mm back, the next round rises at 78 mm.

After a shot the chamber holds a fired case and nothing fires. Turned up it may come back; off home it doesn't turn; let go of anywhere it stays. The case
flies as it passes 76 mm, once; a live round there is thrown out and counted off. Home with a round up: chambered; turned down: it fires. The knob is taken by
a hand's grip within 10 cm of it, or its trigger within 12 cm, by either hand; the pistol grip is 17 cm away and stays the pistol grip's.

## 2. The game's own cycle

The firing state (WeaponFiring) reads its fire mode from a list of its own: +0x94 its data, +0x110 the index, +0x11C and +0x120 the list's ends. Mode 1, single
fire with bolt action, goes through two more states after each shot (the unzoom, the bolt's animation, its sounds, BoltActionTime); mode 0 goes straight back
to ready after 60 / RateOfFire, 0.17 s. `boltmode.h` writes 0 over the 1 in the player's own rifle's lists: the server's firing state (the soldier's weapons,
+0x128 of each) and the client's two (its soldier's weapons component at +0x35C, its list of weapons from +0xBC to +0xC0, +0x160 and +0x164 of each). The weapon's shared data is never written, so an
enemy's rifle keeps its cycle. The same code with the same offsets is in the game's December build; only the classes' tables moved, which gamebuild.h minds.

With the server's alone switched off the client may still play its animation and sounds: hidden, since the bolt and the hands are drawn by the mod, but
heard. With neither, the shot also waits for the game's 1.45 s. The log says which.

## 3. The magazine

Its bone 2, a steel box of ten. The magazine button lets it drop; a fresh one from the belly goes in front edge first and is rocked home. A round in the chamber
stays there and can be fired with the magazine out. After an empty one the bolt has to be worked. The button held is the game's own reload, as before.
That does nothing while the rifle is full as the game counts it: after the first shot of a full one, and after a fresh magazine put in by hand. The rifle went on
clicking on its fired case, and nothing the player tried helped but the bolt. So there, and with no round spare, the button held works the bolt itself, with one
clack (`boltplay.h` HoldWorksIt, `ammo::BoltByHold`; `bolt40test` X1). Line: "Ammo: X held: nothing for the game's own reload to put in (...): the bolt worked".

## 4. The brass

The rounds' draw (552 indices at 14127) has the game's own empty case on its bone 1, runs 0 to 210 and 492 to 522, and the magazine's top round on bone 0, runs
336 to 492 and 522 to 552. In the depth pass (16011 at 16011) they are bone 5, 7203 to 7443, and bone 4, 1833 to 2019. The mod draws these on the bolt's
face while it's open, and flying and lying after.

## 5. The hands

Fitted by `tools/holdfit.cpp` on the whole gun with the level's night scope on it (`with=`: its mesh a rigid one, at its socket), nothing deeper than 1.5 mm. The right begins from the game's own hand in its own cycle (1.29 s and 1.73 s of the
clip); the game never has the left on the knob, so the left begins from the RPK's fitted hands on its handle, over the top and from under. Each has nine
places from turned down to turned up, since the knob turns in the fingers: with only the two ends the thumb went 6 mm into it halfway. Between the nine they're
measured at every quarter of the way. Over the top the left hand is right behind the scope's eyepiece: an eye at the glass is in its way, so from under or the
right hand is the one to use while looking.

## 6. The sounds

The game's own waves, cut in its own four parts: m40a5_reload_bolt_wave 0.33 to 0.47 s the handle up, to 0.67 back, to 0.87 forward, to 1.02 down; the magazine
out and in from m40a5_reload_short_wave, 0.68 to 0.92 and 1.95 to 2.12.

Each of the four has one hit in it, not at its start: up 48 ms in, back 82, forward 54, down 54 (handlesound.h's HitAt on the clips). So each goes in two, as
the other handles' do (src/boltcues.h): what's before the hit as the bolt sets out that way (a third of its turn, 15 % of its way back, 40 % left of its way
forward), the hit and the rest where it strikes, with the buzz. Played whole from 12 mm back, the stop had been heard a third of the way there. Each is said
once a pass and again only once the bolt has clearly left that edge: a hand trembling on one gives no rattle.

## 7. Its chamber while it's put away

The bolt is one, kept while another gun is in the hands. Only its own reload (X held with it in the hands) and a new life close it on a round; another gun's
reload, or a gun the game gives, leaves it as it was, and a rifle given has its chamber by its own count (boltplay.h, Chambered). And a live round where the
count has none to fire isn't there (ByCount). The hands in this mission are the Marines' gloves (the log of 2026-12-22, 21:56:08), the mesh the hands on the
knob were measured on.
