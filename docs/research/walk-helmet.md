# The pilot's helmet on her walk to the jet (Going Hunting)

Asked for on 2026-12-22 and 12-23: in the ship's corridor she looks as if she held her helmet and nothing is there. weapon.txt "walkhelmet 0/1", on without a
line. Code: `src/walkhelmet.h` (the rules, no game in them), `src/walkhelmetdraw.inl` (skin.cpp's side), `src/walkhelmetrun.h` (the word),
`src/walkhelmettables.h` (made by `tools/ant/walkhelmet.py` from the game's clips), `tools/walkhelmettest.cpp`.

## Does the game show one there?

No. Read from the level's own data and seen in a film of it (2026-12-22):

- The level has one helmet for her hands, `animations/characters/sp/sp_jet/pilothelmet_1p`, placed by the layer `area_fleet/layer5_animations`. Its `Visible` comes
  from a switch that is off as the level starts.
- The switch is turned on by a mark in her own animation "PutOnHelmet", which starts the helmet's own clip too; off again when that clip stops. That is on the deck,
  after the corridor, the stairs and the catwalk. In the film the helmet isn't there in one picture and is in the next, 0.4 s later.
- Her walk's clip (`WalkOnCarrier1p`, 86 s) bends her right arm as if she carried something. The comrade ahead does carry his, part of his gear's mesh.
- The mod leaves none of its draws out: its counts of indices never were among the draws left out. Nothing of it is a matter of distance or of loading.

So the game itself forgot it, or hid it: its walk leaves 6 cm between her arm and her vest, and the helmet is 24 cm wide. Put into that pose as it is, it would be
10 to 12 cm inside her chest.

## What the mod does

From the first picture of the walk that it can, until the picture after the game's own helmet is drawn:

- Her right arm (36 bones, from the shoulder on) follows her chest in the pose the game gives it in the first picture of "PutOnHelmet", where it does show the helmet in
  her hand, turned 10 degrees further out at the shoulder: her arm hangs at her side round the helmet. As the game has it, the helmet is 21 mm in her hand there; so, 0.4 mm.
- The helmet hangs in that hand, crown up, its face forward, the mask on and the visor down as the comrade has his, the hose hanging. Its bones are the hand's bone as
  drawn times a table: it can't float or lag.
- The change to the game's own (seen in the game 2026-12-23, 20:30:43: its helmet is first drawn before her hand has turned at all, inside her body, and her arm is where she puts
  it on some 0.15 s later; the mod's gone at once was two pictures of 24 a second without a helmet and a leap of 10 cm). So its first draw is only the sign: from it on, or from her
  hand's turning if that comes first, her arm and the mod's helmet go from the mod's hold to the game's in half a second, eased, by a fine clock (GetTickCount64's 15.6 ms made some pictures stand
  still and others go two steps), and the game's own is left out for just that time. It ends where the clips have the game's own from her hand (within 3 mm for the helmet and 1 cm for the hose in
  the first second and a half), and only once her hand is there and stands (within 3.5 cm and 4 degrees of the clip's first picture, turning slower than 20 degrees a second; waited for 0.7 s at
  most). Where the game drew its own isn't measured: its bones come in the level's metres, hers in the arms' space, and the first try at it never took hold. By the test, over 256 ways (the
  clips changed at once to over 0.5 s, the sign 0.6 s early to 0.6 s late, before her draws in a picture or after them) and at 30, 72 and 144 pictures a second: one helmet in every picture, the
  change as far in each; as it was filmed her hand moves 0.5 cm a picture at most and the helmet 0.7.
- If the game's own goes again meanwhile, the mod's carries on. If it never comes: gone 3 s after her hand is there, or as it moves on. Put away after a second if her hand is somewhere else
  altogether.

When: her hand from her chest within 18 cm and 38 degrees of the walk's middle. All of the walk is within 16 cm and 28 degrees; no picture of the other clips with these arms
(putting it on, climbing in, the canopy, the takeoff) is.

The mesh is cut from the player's own files at the start (`ownmag::kPilotHelmet`, two keys in `src/soundaddr.h`), never shipped. Its shaders and pictures are taken from
another pilot's gear as the game draws it in the same pass (`sp_pilot_gear_riggedhelmet_mesh` or `sp_pilot_gear_mesh`: the same two materials), again every 2 s while
he's in sight. The light where it stands (`lightProbeSh`, lightblock.h) is that of her sleeves' draw, if his shader reads that block as hers does; else the one his look was taken in, 2 s old at most
while he's in sight. The log says which: "in her arms' own light", or "in the light its look was taken in". (Till 21:40 on 12-23 it was always the second: HostBones didn't ask.)

In the shadow maps: right after her body's draw there, the helmet's own depth mesh by that draw's shader and state (both meshes' depth points are laid alike, 16 bytes), so its shadow is in her arm's.
While the mod's is in them the game's own is left out of them too during the change.

Once over, it's over for the mission. Her arms not drawn for 2 s (a load, or the mission begun again): wanted again from the walk's first picture. If the comrade isn't in sight then, her arm is the game's
till he is, and arm and helmet come in one picture.

The arm's place on her body, measured with the meshes of both at 38 pictures of the walk: the shell, the visor and the mask touch her hand and arm (0.4 mm in at most) and are
clear of her body by 2 to 5 cm, but for a few pictures on the stairs where the raised thigh comes to the mask or the hose: 3 to 8 mm in, the hose up to 26 mm in one.

## In the game (2026-12-23, 20:29, before the change above was made)

- Her sleeves' pass has the comrade's gear just before her: 21282 and 588 indices, DrawIndexed, stencil 2, index buffer 87480 bytes. The helmet came with the first picture of the corridor and was
  there in both eyes, lit as his, to the deck.

## Her throat ("hercollar 0/1", on without a line)

Looking down on this walk one saw through the open ring at her neck onto the floor: her suit has no inside there. The seat has a lid for it (`jetwholelids.h`: `docs/research/jet-hands.md`); its first 12
triangles, the throat's, are drawn after her suit's colour draw and her body's depth draw in every scene of the game's with these arms (the walk, the climb, the takeoff's last seconds), with the bones
and the state of that draw. Its places on her suit's picture are the mod's own here: the seat's lid has the vest's outer cloth (87 of 255), a pale plate in the dark of her vest
(seen 2026-12-23, 21:25); the picture is painted black at the throat's rim, and so is the lid now, in every light. The seat's own lid is as it was. Her armholes and sleeves' tops aren't closed here:
nothing looks into them on the walk.

## Not proven

- Seen in the game on 12-23, 21:25: the change (0.48 s, one helmet in every picture, no leap). Not seen since: the black of her throat, the helmet's shadow, its light, a mission begun again.
- His material is less glossy than hers (0.05 against 0.2): the helmet may shine a little more as the game's own comes.
