# The HUD's pieces placed one by one (weapon.txt "hudplace")

The game lays its HUD out over the whole window and draws it once, after both eyes' pictures. `hudeye 1` lays that whole layout into each eye's own square: every
piece in both eyes, but the ammo and the compass in the far corners (about 50 degrees across and 50 down from the middle, past what most lenses show), a squad man's name wherever the
layout had it at one depth, and 31 rounds shown of a 30-round magazine. `hudplace` takes the draws one by one. On without a line, as `hudeye` is
(`src/hudplace.h`, `kOnByDefault`; 2026-12-22). Worked out from the two memory images and from draws logged with weapon.txt `tail`. **Not run in the game yet.**

## The view stays empty

With no line at all the player sees no number or arrow the mod can do without; `gamehud 1` brings the game's own HUD back as a whole.

| Out of the view | How it's known | Its own word |
|---|---|---|
| The ammo's corner panel: rounds, spare rounds, the grenades' number, the stance figure | the draws turned 15 degrees about the level in the layout's lower right (`CornerOf`) | `hudcorners 1` |
| The compass's corner panel | those in the lower left, and its mask | `hudcorners 1` |
| The hit indicator (the X) | its sheet's data (`src/hudmarks.h`) | `hitmarkers 1` |
| The damage indicator (the red arcs) | its sheet's data (`kDamageArcsHash`) | `huddamage 1` |

A line of its own goes before `gamehud`. In the jet neither corners nor names are touched: its HUD is its own (`src/jethud.h`). The tank's display (CANNON AP RDY, the
heading, the hull) is drawn on the glass of its own model, no part of this HUD.

Left as they are, on purpose: the markers of the world (below), a door's prompt (`UIInteractionCompData`), a launcher's and a gun's lock boxes
(`UITrackingtagCompData`), the grenade's warning (`UIAlerttagCompData`), the game's words (the name card, the tips, the objectives: below) and every flat piece of the
layout: subtitles, quick-time prompts, a countdown, the "return to the area" warning. What the game does to the picture as the soldier is hurt is no HUD draw and stays.

- **A name left out** (`hudnames 0`; the names' own component has another way, below: "The names and the triangles"): the component's data type is read once per component, by the chain every such object has (`TypeName`: its table, the first function there, the
  type's data, the name). After the game's own two sums the updater's own copy of the place is set eight widths of the layout to the left (`OutAcross`). Answering "not
  to be shown" instead wouldn't do: the updater then goes past the clip (009560F8) and it stands where it last was. The tag itself is never written.
- **A corner panel left out**: its draws aren't made at all, in play, hurt, in a scripted scene and after a death. The count's hooks are only asked for
  with the panels shown.

## The words

| Word | What | With no line of its own |
|---|---|---|
| `gamehud 1` | the game's own HUD whole: the things above | 0 |
| `hudcorners`, `hitmarkers`, `huddamage` `0/1` | one of them by itself | as `gamehud` |
| `hudnames 0/1 SIZE` | the squad's names and the vehicles' triangles each on its own man or vehicle; 0: the names left out, the orange ones taken off, as till 2026-12-23. SIZE: times the game's own pixels in an eye, 0.4 to 2 | 1 1 |
| `hudplace 0` | the HUD as the game lays it out: corners, names and all, nothing placed (`hitmarkers`, `huddamage` and `crosshair` still by their own words) | 1 |
| `hudpanels 0/1/2` | the panels as before; brought in from the corners; the ammo beside the gun and the compass above | 1 |
| `hudpanel NAME ACROSS UP SIZE METRES` | one panel's own place: degrees from the middle of the view, size, distance. NAME: ammo, compass, subtitles, prompt, hints (the objectives), hit, rest, card (a mission's name card), tips. The numbers left off stay the table's. The subtitles are at (0, -21), 0.55 of their size, 2 m away (0.55 since 2026-12-23, tried in the headset; `hudpanel subtitles 0 -21 1.2 2` is the size before) | |
| `hudmarkers 0/1 SIZE DEGREES METRES` | the world's markers (and names) each at its own thing; their size; how far off the middle one the game holds at its picture's edge is held here (up and down 7/9 of it); how far away it's then drawn, 0 its thing's own distance. In a headset with a narrower picture it's held as much nearer as it takes to be seen whole (four degrees inside it). 40 till 2026-12-23: a tank was seen out to 53 degrees, its mark 13 beside it | 1 0.6 50 0 |
| `hudcount 0/1` | the ammo panel shows the rounds really in the gun | 1 |
| `hudtagfit SX SY OX OY` | the tags' pixels to the layout, corrected (x = x SX + OX), should `hudlog` show them off | 1 1 0 0 |
| `hudlog 1` | numbers every 10 s, a tag's place by the layout and by both cameras, each flat draw nothing was found for, each change of the count | 0 |

A number out of its reach is left out and said in the log. The words are read live.

`huddepth` and `hudscale` (the whole HUD's distance and size) act, with `hudplace` on, only on what it leaves where the game has it: the menus, the layout's middle, a
seat's own display. What it places has a size and a distance of its own, by `hudpanel` and `hudmarkers`.

## The game's own screens and what stands where

From the game's own files (`gamesounds --dump ui/flow/screen/hud`, `gamesounds --ui ui/assets/...`: the screens' lists and the pieces' Flash movies, with the shared classes in
`ui/assets/actionscriptlibrary`). On foot the campaign shows two screens, `HudScreen` and `HudSPScreen`, and `HudQuicktimeEvents` while one waits.

| Piece | Where its screen has it | Turned (about the level, about the upright) | Here |
|---|---|---|---|
| Ammo | lower right | -15, 15 | out, or the ammo panel |
| Compass, HudBackgroundWidget (its box) | lower left | -15, -15 | out, or the compass panel |
| LogMessage: a mission's name card, other messages, up to four rows | lower left | -5, -15 | `card`: 20 degrees left, 9 down |
| TooltipMessage: the tips, up to four rows, each with its key | lower right, its right edge there | -5, 15 | `tips`: their right end 24 right, 9 down |
| ObjectiveMessage: the objectives as they change | upper left | 5, -15 | `hints`: 20 left, 16 up |
| HudMessage as HudSubtitleMessage | the middle of the lower edge | flat | `subtitles` |
| QuickTimeEvent | the middle of the lower edge | flat | `prompt` |
| HudAlertMessage: "return to the area", a countdown, "you failed"; HudMessage | the middle | flat | left where it is; under the cross in its own shape (below) |
| MapmarkerManager, InteractionManager, AlertManager | the whole layout | flat | the world's tags, each at its own thing |

- **The turn tells them apart.** The interface draws a turned movie through a lens of 25 degrees (`DEFAULT_HUD_PERSPECTIVE`), so the matrix's third column is the turn alone,
  whatever the piece's own scale: m6 = 4.51 sin(about the level), m2 = 2.26 sin(about the upright) cos(about the level). The recorded corner panels have -1.17 and +-0.564,
  as that gives for 15 degrees; the words have m6 at +-0.39. `CornerOf` takes the first, `WordingOf` the second. Until 2026-12-22 every turned piece of a lower corner
  was taken for the ammo's or the compass's: the name card and the tips would have been left out, the objectives left past the edge of the view.
- **Placed everywhere**: in play, in a seat, in a scripted scene, under the menu's blur; the jet keeps its own HUD, but for the game's own words over it: the objective's (left out, as everywhere: `hudgoals 1` shows them), MISSION FAILED in its own shape, and what a lost try left of the compass' corner at the lower left (2026-12-23).
- **The tips' text is cut by a mask** (theirs alone has one), drawn flat by the compass's mask's shader: it goes with them (`WordsMask`), or none of the text would show.

## What a HUD draw looks like

About 80 blended DrawIndexed a frame onto the window (4800 x 2400 on the PC it was logged on). Each has a vertex constant block of 12800 bytes of its own: 4 floats, then a
4 x 4 matrix, rows first (floats 4 to 19). The piece's origin in the layout is (m3 / m15, m7 / m15). `skin.cpp`'s Unmap has the mod's own copy of the block, so nothing
of the game's memory is read back.

| Piece | How it's known | Where it stood |
|---|---|---|
| Ammo panel | turned: m12, m13 not 0, m6 -1.17; m2 above 0 | (0.911, -0.917) its backdrop, shader ded6289960c8ee81 |
| Compass | the same, m2 below 0 | (-1.0, -0.928) |
| The game's words | turned less: m6 +-0.39 | the name card filmed 2026-12-22: x -1.00 to -0.75, y -0.92 to -0.83 |
| The compass's mask | flat, shader 5bada304376d5246, colour writes off, at the compass | (-0.884, -0.902) |
| A marker of the world | flat, shader d3ecc4db494e15b8, a 128 x 32 or 4096 x 128 BC3 sheet | three draws at one origin |
| Text | flat, shader 3e75fa4c5758a802 | goes with the tag drawn just before it |
| The hit indicator | flat, its own 16 x 16 sheet (`hudmarks.h`) | the middle |
| A subtitle | text in the layout's middle under -0.78 | one line at (-0.094 to 0.094, -0.904), filmed 2026-12-22: 50 degrees under the middle of an eye's square; twelve letters at (-0.019, -0.829) in the frame "final" |
| Whole-layout quads | the matrix the unit one | left as they are |

- **The size of the flat pieces doesn't follow the window**: a marker's matrix at 4320 wide and at 4800 differ by exactly 4800 / 4320, and a text's is one pixel of
  the interface file a window pixel. So their sizes are set for a 2400-pixel eye and scaled by the eye's own (`FlatSize`).
- **The corner panels stand elsewhere at another window size** (0.076 further in at 4320 x 2160): the anchor follows the backdrop's own origin
  (`NoteBackdrop`).
- **Subtitles go to their panel everywhere but the jet**: on foot, in a seat and in a scripted scene (there only the words and a quick-time event's prompt are placed besides),
  since 50 degrees down is past what a headset shows.
- **A quick-time event's prompt**, low in the middle, goes to the prompt's panel in a scene and in a seat too while the mod's own reading of the game says one waits
  (`input::QteAnyLive`), its button's shapes, mask and letter together (`PromptAt`).
- **A flat piece between the middle and an edge** is held by its own place, at as much of the corner's angle as it is out towards that corner (`RestSpot`). The middle itself
  (within 0.35 across, -0.5 to 0.5 up) stays where it is, whole in both eyes: a launcher's sight and a warning look alike there until one is recorded.
- **The game's words under the cross** ("TAKE CONTROL OF THE TANK", the gunship camera's "PRESS [E] CALL IN CLOSE AIR SUPPORT", filmed 2026-12-23: 235 x 60 pixels of an eye for the flat
  screen's 467 x 60): a box of two draws (ded6289960c8ee81 and 2372326c044f75db, a 128 x 64 sheet of format 28), the text, the key's picture (d3ecc4db494e15b8, 2048 x 64, format 28), all flat between
  -0.05 and -0.5 up and within 0.35 across. They keep their place and get their own shape, 0.8 of the game's size (`MiddleWords`, `InTheMiddle`): in a seat every such piece, on foot only with
  their box in this frame or the last.
- **Other flat pieces in a seat** stay as they are: they may be the vehicle's own display, laid out as one picture. The campaign's words of a seat are the turned ones above.
- **Under the pause menu's blur, or a heavy suppression's** (the mod can't tell the pictures apart), the last frame decides: one with a corner panel's draw in it (left out or not)
  was a fight's, and everything stays placed; the menu's frames have none, and there only turned draws are.

Each piece is drawn twice with a viewport of its own (`Viewports`), so its shape, its masks and its blending stay the game's. The stencil the compass is
cut by lies in the same place because the mask gets the same viewport.

## The world's names and markers (addresses of the original build; the update's are in `hudplace.h`)

- **00950FC0** (thiscall on the tags' layer; the tag, its place out, a second one, its distance out; ret 10h; al: ahead of the camera). One caller, the updater, at
  00955BD6.
- **0094FAF0** (thiscall on the tag; seconds, the place in and out, whether to scale it to a small window; ret 0Ch). The place on its way from where the tag was. Called at
  00955BED right after the first with the same place, and at 009525B2 for the targets' boxes. A tag is drawn when either of the two answers yes in al.
- The tag: its matrix +60 (rows, the place last), +2A1 held at the layout's edge, +2B4 a target's box (left alone), +2D0 one that isn't moved, +2D4 how far above its
  thing. The layer: +380 and +384 the layout's width and height, [+4] its data: +1C and +20 the offset from the point in pixels, +24 a height of which half counts, +84 how far
  along the matrix's first row the point is.
- So the mod knows the world point and the pixel the tag was drawn at. The draws at that pixel are the tag's; they are drawn where each eye sees the point.
  Out of view, or held at the edge by the game, a tag goes to `hudmarkers`' angle at its distance.
- 00951170 is the like of the first for the targets' boxes (its one caller, 0095250F, comes just before 009525B2): left alone.
- `worldicons` (the hook at 00951630, a rebuilt matrix) is no base for this: it was never called in the campaign's logs.
- After both, at 00955C41, the updater takes the left of the interface's own rectangle off the place and hands it to the clip. That rectangle (left, top, width, height, a
  word each) is at +1A0 of what the global in that instruction points to; 01763040 and 01763060 are the interface's width and height from it. So a tag's place is
  turned into the layout's by that rectangle, not by the layer's +380 / +384, which is the size of the game's picture.
- Not known till it runs: whether the two are the same in the mod's wide window. The log says both once; with `hudlog 1` also how far a tag's draw is from where the tag
  was read; `hudtagfit` corrects it.

- **Which tag is which**: the updater is shared by the interface's components (00957AE0, slot 4 of their tables), one for each kind of data.
- **What the campaign writes over a marker**: the map markers' icon types (the game's own list, `UIHudIcon_Objective...`) are General (no word, the metres), Follow, Attack, MoveTo,
  Defend, Scout, Destroy. All are tags of the one kind, `UIMapmarkertagCompData`. Whether one stands on a place or goes with a man or a vehicle isn't in its type: the level
  hangs the marker on an entity, and the tag's matrix is that entity's at every update. FOLLOW hangs on a comrade in every mission that has it; the others mostly on places. The mod
  makes no difference: it reads the matrix at every update, so a marker goes with whatever it hangs on.
- **A walking man**: a draw may be of the update before the newest. It is told by the pixel it was put at then, and drawn about the newest place of its thing (`Newest`).

## The ammo count

- **0091EAB0** (thiscall; the slot, where to, whether for the soldier on foot; ret 0Ch; al: answered) the rounds loaded; one caller, 00926D25, in the HUD's
  updater. **00923020** the spare ones, alike; callers 00926D7D and 0092402A.
- The updater asks for slots other than the one in hand too (27h is "the one in hand"), so the mod keeps a number a slot.
- The third argument is "on foot": 0 for a vehicle's gun, whose numbers are left alone.
- The mod keeps one round more in the game's count than the gun holds (`ammo.cpp`, `Gun::hidden`) so the game never reloads by itself. Once a picture it writes
  each slot's true count to one 64-bit word; the hooks put that in the answer. The game's own count is never written.
- The game's low-ammo colour goes by the same answer: it comes one round sooner than before.

## The names and the triangles (`src/nametags.h`, 2026-12-23)

A squad man's name, an enemy vehicle's orange triangle and the picture of a thing to pick up are no part of the interface's movies and none of the tags 00950FC0 places for
the updater: one component (`UINametagSPCompData`'s, vtable 020AB058; its step **00927A30**) makes a tag of each on its own stack, once a step, has its place worked out by **00952470** and
draws it at once with the game's flat drawer. (That's why `hudnames 0` never took them out before: no name came by the way that was looked at.)

- **00952470** (thiscall: seconds, the tag, four numbers out; al: to be drawn): the pixels across and down, the size's share for the distance (1 less the distance over the data's 74, no more
  than its 78), the depth. Its five calls say whose tag it is: 00925B61 a player's (**00925140**: his man the third argument, the vehicle he sits in the fourth, 0 on foot; nearly all of the campaign's come this way, the squad among
  them), 00927D02 a soldier's whom no player has (the list it goes through is ClientSoldierEntity's own type), 00925053 a vehicle's with nobody in it (00924AA0), 009280F1 a gadget, 009236D2 a thing to
  pick up. A man's middle is asked for just before his place (**0091A7C0**, for nothing else): that says which man.
- It answers "not to be drawn" for one thing only: the point is behind the game's own camera (and the tag isn't one held at the edge). With the head turned past the turret's back such a vehicle has no tag.
- It never asks whether a thing is hidden: the original's names and triangles are seen through walls. How they fade with the distance and when a name comes with its triangle is the
  component's own, and stays.
- **The draws**: the triangle a quad of the flat drawer's (PS cbbb9cbf99fe54ea), its corners already in the layout and its matrix one, like any menu's; then the name (PS 3e75fa4c5758a802) with a matrix of
  its own. The drawer flushes its quads (**00778250**) before each; its two states (**007755A0**, **007754B0**) are given the matrix. While a tag's quads are put down the mod gives them one whose third
  row's third number says which tag's they are (`MarkValue`: 1 - n / 4096; it only makes a flat thing's depth, which is 0 or under 1). It comes with the draw to the drawing thread, however
  much later: `MarkOf`, `Board`. So no draw is ever taken for another's, and none of a menu's is touched.
- **The place**: a soldier's is the top of the highest of his capsules as he's drawn (`knifebones.h`) and 25 cm more, his bobbing softened (0.2 s), his walk not; without them the game's own
  (his body's middle and what the tag's data adds). A vehicle's is the game's own, which is over the top of its box, its triangle's tip on that. A squad man's the game holds at its picture's edge
  while he's out of it is held at the view's (40 degrees), and on him once he's in view. In each eye by that eye's own sight of the point, by the same step's
  numbers as the picture's (never a newer one's: that trembled). In the game's own picture the tag is put on whole pixels and kept inside it, or a name would be cut at its edge or tremble by a
  pixel.
- **The size**: the game's pixels in an eye of 2400 (capitals of 11, 0.7 degrees), the share for the distance no less than 0.7.
- **The orange**: with these on, nothing orange is taken off the HUD any more (`overlay.cpp`, `TakeBefore`), but in a scripted scene, in the flat view and with `hudeye 0`, where no marker is placed.
- **Thunder Run's column** and the like are none of these: the level's own markers (`UIMapmarkertagCompData`), by the updater's way above. Each is three draws: two of a soft orange glow at the
  tag's origin, and the bright triangle itself, off the icons' sheet (4096 x 128, BC3), held by its own upper left corner, 8 px of the layout left of that origin and 9.2 above. By its own origin it was no
  tag's and stayed where the layout had it, 1.42 times too far from the middle, while the glow alone stood on the tank (`kTriangleLeft`, `Decide`). 0.7 degrees high at any distance. Off the view they're
  held at its edge, as the original holds them at its picture's.
- **Under fire in a seat** both pictures are blurred as they are under a menu, and no corner panel is ever drawn there to tell the two apart: the game's own word does (`Play::seatPlay`, menustate.h).

`tools/nametagstest.cpp`: both images, and `hudplacerun.cpp` itself against a projection of the test's own.

## If the game's code changes

`hudplace.h`'s `kPlaces` has the four places in both builds with their bytes, `kCalls` their callers. A byte that isn't as read: that pair isn't hooked, one line in the log
says where, and the rest goes on (the game's own count; the markers far away where the layout has them). `tools/hudplacetest.cpp` checks both images.

## What the game must show

The films and what passes are with the hand-over's questions. In short: with no line no corner panel, X or red arc in either eye, each squad man's name over his own head, and everything the
campaign needs still there; FOLLOW over a comrade's head as he walks and runs past at 3 to 30 m, the head turning; a MOVE marker walked up to from 60 m and passed; every
menu, loading screen, scene and the stream window as with `hudplace 0`; with `gamehud 1` the corners whole and readable in both eyes and the count against the rounds put
in; the name card, a tip, an objective and a quick-time prompt each once (none was in the recorded frames: the first three are told by the game's own files, the log says
each as it comes: "HUD place: the game's words (a tip) from the layout's (x, y), turned ..."; 0.58 and 0.39 are what the files give); one `tail` of a "return to the area".
