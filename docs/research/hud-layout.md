# The game's HUD layout in the together window (#53)

Measured on the bench 2026-12-03 (VU, our server's map, US Support), with `weapon.txt` `wristtest 3`: the HUD's own draws (overlay.cpp:
not the eye effects, nor what reads the scene) drawn again, unplaced, into a 1200x600 picture of the whole HUD viewport, written to
`hudgrab.bmp` beside the DLL.

- **The HUD's draws into the window use one viewport over the whole 4800x2400 back buffer** (both eyes side by side). The layout fills it:
  the minimap in the bottom-left corner, the squad list beside it, the round's banner at the top middle, the ammo counter at the bottom right,
  VU's logo at the top right. So the left eye's copy shows the layout's left half and the ammo counter is in the right eye only.
- **Some HUD draws go into a 1024x1024 picture of their own first** (a viewport 1024x1024, the same RGBA8 format), likely the minimap's map
  being composed. A grab that took those too rebuilt its picture at every change of size and so cleared it: the grab came out black but for
  a few specks (the first try). The grab now takes only draws whose viewport is twice as wide as high.
- **The minimap's corner** (in `hudgrab.bmp`, 1200x600 for 4800x2400): the map's picture 49x46 px at the left edge, the team bars above it
  from row 535, the compass strip under it to 82 px across. As shares: 0 to 0.072 across, 0.885 to 1 down (the squad list starts at 0.077).
  In the viewport's heights: 0.144 wide, 0.115 tall (`wristdraw.h` kMinimapWide, kMinimapTall; `hudgrab::BottomLeft` makes shares of it for
  the window's shape). That the game lays the HUD out by the height is assumed, not measured: only the 2:1 window was seen.
- Not the alpha: a theory that the HUD blends by the target's own alpha (so a see-through clear draws nothing) was tried (clear to opaque
  black) and changed nothing; the size change above was the cause. The grab is cleared see-through again and painted premultiplied.

## 2026-12-06: the corner empty

On the bench (VU, our server, Subway TDM and Damavand Peak Rush, US Assault), `wristtest 3`'s `hudgrab.bmp` held the squad list, the kill feed
and the 3D icons (Rush's M-COM diamonds), but no minimap, no team bars, no compass and no ammo counter, though `vars.miniMap` and `vars.hud`
are on and neither server mod (bfvr-sync, bfvr-camera) touches the HUD. The wrist minimap's grab (`wristtest 2`) came out empty with it. Not
found yet. The brow no longer reads the HUD at all: it draws its own markers from the client Lua's objectives (`objmarks.h`), since the
game's 3D icons can't be put in the head's place in together mode (VU hooks their update itself: `markers.cpp`).

## 2026-12-15: the mod's own minimap (#89)

Still empty on 2026-12-14: `wristtest 3`'s grab held only VU's watermark (no squad list either now), though the log counted about 80 HUD draws a
frame. Neither our client Lua nor the profile names a HUD setting; the cause is not found. The wrist minimap no longer waits on it: `radar.h` draws
one from the client Lua's objectives and teammates (`GET /mates/`, bfvr-sync 0.2.13); the HUD grab now runs only for `wristtest 3`. VU's
`Net:GetHTTPAsync` percent-encodes a path's commas (`%2C`): every parser of a Lua line must decode `%XX` first (objmarks and radar do).

## 2026-12-15: the soldier HUD is laid out beyond the stereo picture's edges

The owner asked whether the game's own minimap and ammo and grenade counter could go on the wrist instead of the mod's own. Tested on the bench
(our server, the same map and kit):

- A plain VU client (no mod) on our server: the whole HUD (the minimap with its map picture, team bars and compass; `31 /217`, `Gx1`, health).
- The mod in theater mode (F8, one view): the whole HUD too. In stereo at `[window] size` 2900 (since 2026-12-04): none of the soldier's HUD,
  though the log counts ~80 HUD draws a frame. The 2026-12-03 build (7279f8c) the same: not a code change.
- In stereo the HUD's viewport is the whole back buffer (5120x2560 at size 2560), and the game places the minimap and the counter partly
  **outside** it: the minimap's left part and the counter's right part are cut where they leave the viewport. The wider the picture, the further
  out they go: at size 2400 the grab held ~48 px of the minimap and the whole counter (of 1200 across); at 2560 a ~30 px sliver of each (the
  first reading, "348 lit pixels", was that sliver, taken for the whole HUD); at 2600 and up nothing.
- A grab can't fetch the cut part: a grab reaching past the viewport (-0.1 to 1.1 across, tried) still ends at its edge, because the game's
  vertices out there fall outside clip space and the hardware drops them before any viewport or scissor of ours applies.

So the game's own minimap and counter are no use on the wrist at any size worth playing at, and lowering the size gains nothing: the wrist and
the magazine keep the mod's own (radar.h, #89; the readout, #92). What would bring the game's HUD back (on the wrist and in the eyes) is making the
game lay its UI out for the picture it draws into (a 16:9 or square layout size, as the plain client's): where the game takes the UI's layout
size from is not found yet. The commo rose, the kill feed, the squad list and VU's logo draw at any size (laid out from the middle or the top).
Bench note: the deploy screen moves with the size (DEPLOY at 0.696, 0.714 at 2400; 0.683, 0.701 at 2560; 0.679, 0.697 at 2600).
