# The VR tips, once each, and NO AMMO / NO GRENADES

Built 2026-12-22: `src/taught.h` (what the player has been taught, kept for good), `src/tutorial.h` (the table and the rules, pure), `src/tutorialart.h` (the
pictures, by code), `src/tutorialdraw.cpp` (the drawing on the card), `src/tutorial_run.cpp` (the game's side); tests `tools/taughttest.cpp`,
`tools/tutorialtest.cpp`. The owner, 2026-12-22: each thing introduced once in the first mission and never again, no sign and no count in the view otherwise,
NO AMMO when the pouch is empty, NO GRENADES when there are none. **None of it has run in the game yet.**

The vehicles' tips below (a mounted gun, the jet, the tank) stand back since 2026-12-23 for the pictures of the player's own controller:
`docs/research/cardplay.md`; with weapon.txt "cardplay 0" they are here again.

## The words (weapon.txt)

| Word | With no line | What it does |
|---|---|---|
| `tips N` | **1** | 0: none at all. 1: once each. 2: as if nothing had been taught, and nothing written (a test's) |
| `tips again` | | all of them new again, once for the line |
| `nowords 0/1` | **1** | NO AMMO, NO GRENADES, NO C4, NO CLAYMORES |
| `tiplog 1` | 0 | why no tip may show, said as it changes |
| `tiptest NAME` | | one tip or word now (`recenter` ..., `no_ammo` ...), whatever has been taught |
| `tipfirst 1` | 0 | any level taken as the first mission |
| `pouchempty N` | | no round left in the pouch for the gun in the hands, once for each new N |

What has been taught is in `%LOCALAPPDATA%\BF3 VR\taught.txt`: a new version in a new folder knows it too.

## The rules

One at a time; six seconds from one to the next; none begins while a picture of his controller (`cards.md`) is up; never in a scripted scene, a quick-time event, while a prompt's ring or a menu is up, nor within 5 s of a hit;
within 10 s of his own shot only the few of use between shots (marked *). A fight in which he is neither hit nor fires isn't recognised. Done: it lights, 0.4 s,
gone, taught. Not done in 8 s, or cut short after a second or more (a shot, a scene, a prompt, the headset off): gone, once more at another moment at least a
minute later, then never again. One cut short within its first second was hardly seen: that is let pass once a start. Done by himself with no tip up: taught
too, silently.

## The table (Quest names; `controlwords.h` has each controller's)

Semper Fidelis alone:

| Tip | Its moment | Done |
|---|---|---|
| [HOLD RIGHT GRIP] YOUR GUN * | he has a gun and no hand squeezes its grip | the grip squeezed |
| [RIGHT TRIGGER] FIRE * | he holds a gun and hasn't fired yet | a round of his: the gun's count one to four down with its trigger pulled in the last 0.4 s (a quick tap is let go of again before the count comes down) |
| [X] DROP MAGAZINE * | the gun first clicks empty (one with no button: [LEFT GRIP]) | its magazine out |
| [GRIP AT BELLY] NEW MAGAZINE * | the magazine is out | a fresh one in the hand |
| [HOLD LEFT TRIGGER] PULL SLIDE BACK * | the new one is in, nothing in the chamber (a long gun: PULL HANDLE BACK) | a round chambered |
| [GRIP AT GUN] PICK IT UP | a gun first lies within his reach, his grips hold his guns (not with the train's pistol: at the jammed door the shotgun is the game's own HOLD [X]), and no sign of the grip icon's stands over it | he has taken one up |
| [RIGHT STICK UP] STAND UP | quiet, and he is down by the stick (not on his own knees) for three seconds | up by the stick |
| [HOLD RIGHT STICK CLICK] RECENTER | the first quiet moment | the view recentered |
| [LEFT STICK] WALK | quiet, and he stands still | half a second of it |
| [RIGHT STICK] TURN | quiet, he knows how to walk | a third of a second of it |
| [HOLD LEFT GRIP] GUN'S FRONT | he holds a long gun in one hand | both hands on it |
| [GRIP AT SHOULDER] OTHER GUN | he first has two guns | a gun put away |
| [LEFT STICK CLICK] RUN | he has walked for three seconds | he runs |
| [RIGHT STICK DOWN] CROUCH | quiet, he knows how to walk and turn | crouched by the stick |
| [RIGHT STICK CLICK] JUMP | quiet, he has crouched and stood up | the jump |
| [RIGHT STICK HELD DOWN] LIE DOWN | quiet, after the jump | he lies |
| [GRIP AT LEFT RIBS] KNIFE | quiet, he carries the knife | the knife in a hand |
| [HOLD B] GAME MENU | quiet, the last of them (or 8 minutes of play) | B held has opened the game's menu (a pause by the keyboard teaches nothing) |

Wherever it first comes:

| Tip | Its moment |
|---|---|
| [GRIP AT LEFT CHEST] GRENADE | he first carries grenades |
| [GRIP AT LEFT SHOULDER] LAUNCHER | he first carries a launcher |
| [LEFT GRIP UNDER BARREL] GRENADE LAUNCHER | his rifle first has one |
| [GRIP AT RIGHT CHEST] CLAYMORE, C4 | he first carries them, **the claymore on by default (weapon.txt `heldclaymore`), the C4 only with `heldc4 1`** (C4's hold not made yet: `charges.md`) |
| [GRIP] LIFT THE LID | the first time a hand closes on the seated box of a machine gun whose feed cover is shut (at once with the gun run dry, else twice within 4 s; not with no rounds left), or brings a box to it (within 35 cm of where it goes in); 8 s after either: over the cover, in a fight as well, till the cover is up, 20 s at the most; never once he has lifted one by himself. `lidsign 0`: not at all (`src/lidsign.h`) |
| [GRIP] BOLT UP AND BACK | the first click on the case a rifle's turn bolt still has in it (Night Shift's M40A5; not with `bolt40 0`): by the free hand, in a fight as well, till the bolt has been worked or the magazine button held, 20 s at the most; each click brings it again till he has done it once |
| [HOLD BOTH GRIPS] THE GUN | he first sits at a mounted gun, **only with `mountgun 1`** (off by default) |
| [RIGHT TRIGGER] FIRE, [LEFT TRIGGER] FLARES, [FLICK LEFT STICK] CHANGE WEAPON | the jet's back seat, one after another |
| [LEFT STICK] DRIVE, [RIGHT STICK] TURRET, [RIGHT TRIGGER] FIRE | the tank |

No game-menu tip on Windows Mixed Reality's controllers and the Vive's wands: nothing opens it there (`pausemenu.h`).

Kept in `taught.h` with no tip of their own: a scope's zoom (the eye at the glass does it), the light and laser (`lightbutton`, off by default), the designator,
the mortar, the gas mask (these three show the mission's own prompt at the very moment, which the grip icon or `controlwords` words), and the jet's target
camera: its picture is one flat view on a screen (`podscreen.h`), with the level's own hints on it, and a tip needs the two eyes' pictures.

## The sign over a gun on the ground

`tutorialrun::SignOverGun()`: in Semper Fidelis, till he has taken one up; then never. `tutorialrun::KeepsSign(name)`: the shotgun (M1014) at that mission's jammed
door keeps its sign, till he has had it. The grip icon's own ring and words draw them, by two lines in `src/gripicon_run.cpp` where it has these functions:

    bool SignOverGun() { return g_guns.load(std::memory_order_relaxed) || tutorialrun::SignOverGun(); }
    return Laid(id) || tutorialrun::KeepsSign(id);        (the last line of LaidOut)

`tools/tutorialtest.cpp` u10 fails where the functions are there and the lines aren't. Without them the tip PICK IT UP teaches it alone.

## The plain words

| Word | Only when |
|---|---|
| NO AMMO, over the gun | a pull clicks, nothing in the gun and nothing in the pouch, no magazine already in a hand |
| NO AMMO, by the hand | the other hand's grip closes at the belly with nothing in it, and nothing is there for the gun (the M320 under it open and empty: for the M320) |
| NO GRENADES | a grip closes at the left chest and none is left |
| NO C4, NO CLAYMORES | a grip closes at the right chest, the level gave him some, all are used, and it took nothing there (the clacker); **only with `heldc4 1`, `heldclaymore` (on by default)**: without them the right chest is no place of theirs |

1.2 s, fading at the end; not again within 4 s, and only for a new try. Never while one is left (the mod's own counts, its hidden round off) nor while the
count isn't known. Rifles, pistols, shotguns, the M320, the launchers: always the count of the gun in the hands, not of the pistol in its slot.

## What it costs

The rules alone 0.4 us a frame with nothing up (`tutorialtest` u11). The whole step in the game says its own time once in the log, with nothing left to teach and
with something left: `Tips: a frame with nothing left to teach here takes the processor N us`.

## The first mission

Told by the names of the level's sub-levels ("Levels/SP_New_York/..."), read as `levelfix.h` reads them, once a life. If they can't be read none of the basics
come, and the log says so.
