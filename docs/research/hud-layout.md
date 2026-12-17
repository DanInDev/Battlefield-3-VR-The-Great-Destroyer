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

## 2026-12-15 (later): the safe area brings it back

The lever is the screen safe area (`GstRender.ScreenSafeAreaWidth`, `Height` in the profile; 0.95 from gamesettings.txt). In stereo the game
lays the minimap and the counter out against it and pushes them further out the bigger the picture: the counter's right edge, in from the
picture's (a share of its width), measured in `wristtest 3`'s grab: 2900 at 0.60: 0.121; 2900 at 0.75: 0.025; 2400 at 0.75: 0.108; 2900 at
0.70: 0.057; 2560 at 0.78: 0.063. Fitted: margin = 0.108 - 0.64 (safe - 0.75) - 0.000166 (size - 2400) (src/hudsafe.h, hudsafetest).

Ruled out on the way: the render FOV (80 degrees, and no widening at all, at 2900: no HUD either) and the shape the game is told (theater's
16:9 2900x1630 shows the HUD, but stereo's 2:1 at 2400 does too, partly). `together\gamesettings.txt` now says `ScreenSafeArea... auto`:
tools/gamesettings.ps1 works it out from `[window] size` (0.825 - 0.00026 (size - 2400), 0.60 to 0.95: 0.695 at 2900, 0.78 at 2560, 0.95 at
1600 and below), which keeps both ~6% of the width in from the edges at every size 2400-3300. The DLL reads the profile's safe area, works out
where they are, grabs the bottom band between them, leaves those two rectangles (not the band: the squad list and anything at the bottom middle stay
in view) out of the eyes' HUD while the wrist panels are on, and draws the game's minimap on the left wrist and its counter at
the magazine in hand; with a safe area that puts them off the picture (or `[together] game_hud=0`), the mod's own (radar.h, the readout).
Bench, 2900 at 0.695: both drawn in both eyes from a 4096x316 grab. Not measured: sizes under 2400 (the fit is extrapolated there; 0.95 is the
cap) and vehicles' HUD (other corners).

For every together player, not only those with the wrist panels: `auto` changes the safe area from 0.95 to ~0.70 at size 2900. It is meant: at 0.95 the game's minimap and counter are off the picture in stereo above size ~2400, so with `wrist_panels=0` they now show in the view's corners again, where the game puts them. The rest of the HUD moves in with them (kill feed, squad list, the commo rose), and the flat screen's menus (theater, 16:9) do too: row 68 asks the headset whether that reads well. A number of the player's own in gamesettings.txt wins.
## 2026-12-15 (later): points and kill messages on the bench (#68), not seen yet

- With the safe area at `auto`, the bench's eyes show more of the soldier HUD in the middle band: four yellow rows low in the middle, at x 0.39-0.46,
  y 0.80-0.83 of each eye (a class icon and a name per row). They stayed the same in every shot, with no kill of ours, so they are the
  **squad list**, not points. The kill feed is at the top right of the right eye's picture (killer, weapon, victim; squadmates in yellow).
- **No kill of the bench soldier's was had**, so the points popup and the kill line were not seen:
  - `stand on ... enemy`: the server-made stand-in takes no damage (#9, as before).
  - `bfvr.sync bring` moves the nearest enemy bot 4 m in front of the human along their aim yaw. The bench's clicks fired (the
    magazine went 31 to 10) but never hit it: without a headset session the camera's turn is not the soldier's aim, and the bot showed off
    centre or not at all. The squad's bots killed it instead.
  - Holding it there each tick (6 s) and counting any hit on it as the human's (`Soldier:Damage` hook, a `DamageGiverInfo` with the human as
    giver, damage 1000): it died as "nobody killed ... (Death)", the human's score 0 (`admin.listPlayers`). The hook was taken out again (it could have handed a real player kills after a `bring`).
  - Next to try: the headset's first kill (row 70), or the bench with `benchhands 1` and `standin 1`, so the gun the stand-in hand holds is
    what aims, the bot brought along that gun's line.
- The server switch (`bfvr.sync points on|off`, bfvr-sync 0.2.14) reaches the DLL (`/hud/points/<1|0>`). Off, it leaves `hudsafe::kPoints`
  (x 0.36-0.64, y 0.52-0.70: the usual place below the crosshair, clear of the squad list, minimap and counter) out of the eyes. That
  rectangle is a guess until the first kill is measured.

## 2026-12-16: the HUD's parts by name (#100)

The game names every part of its HUD. At VeniceEXT's hook `UI:PushScreen` the screen is a `UIGraphAsset`; its `nodes` that are `WidgetNode`s carry an
`instanceName`. Read on our server (VU build 21097, bfvr-sync 0.2.19 and a probe telling a listener on 127.0.0.1), on foot:

| Screen (`UI/Flow/Screen/...`) | Its parts |
|---|---|
| `HudScreen` | `DamageIndicator_01`, `LogMessage_01` (the kill feed), `InteractionManager_01` (the use prompts), `HudMessage_02`, `ObjectiveMessage_01`, `TooltipMessage_01`, `AlertManager_01` |
| `HudMPScreen` | `Hitindicator_01`, `HudMessage_01` `02` `04` `05`, `Health_01`, `PassangerList_01`, `VehicleHealth_01`, `Ammo_01`, `HudAlertMessage_01` `02`, `SupportIconManager_01`, `ScoreAggregator_01` (the points), `LatencyIndicator_01` |
| `HudConquestScreen` | `TicketCounter_01`, `CapturepointManager_01`, `ObjectiveBar_01`, `MapmarkerManager_01`, `HudBackgroundWidget_01`, `Minimap_01`, `Compass_01`, `SquadList_00`, `HudMessage_00` |
| `HudRushScreen` | the same without `CapturepointManager_01` |
| `HudTDMScreen` | the same as Rush's without `ObjectiveBar_01` |
| `Chat/ChatLogScreen` | `ChatLog_01`, `TextField_01` |
| `Weapon/CrosshairDefault` | `Crosshair_01` |
| `Vehicle/DefaultTrackingScreen` | `TrackingAndLockingManager_01` `02` |

What each part is comes from its name, but for three seen on the bench: the squad list's four yellow rows went with `SquadList_00`, the small flag icons
in the view with `CapturepointManager_01`, and the icons stayed with `MapmarkerManager_01` gone.

**Taking one off:** `asset:MakeWritable()`, `asset.nodes:erase(i)` in the hook, before the screen is made. It stays off till the client loads the level again;
a round's restart keeps it off. `ext/Client/hudelements.lua` does it for the parts the DLL names (`GET /hud/without`, `objmarks.h` kWithout):
`CapturepointManager`, with `wrist_panels` and `scout_look` both on. Rush needs none: as defender and as attacker the game drew no M-COM icon in
the view in any direction (Seine Crossing; it does mark them on its minimap).

**A flag's state** (`CapturePointEntity`, watched through captures): nobody's: `team` 0, `contested` TRUE, `controlled` false; changing hands: `team` the flag on the
pole's, `contested` false, `controlled` false, `location` 0 to 1 its height; held: `controlled` true. (`contested` alone read every neutral flag as fought over.)

## 2026-12-16: the HUD drawn into one eye's square

The layout is always the one for both eyes' window (2:1), but the game draws it through one of two viewports, the same for a whole level: the whole
window (5800x2900), or one eye's square of it (2900x2900), squeezed to half its width. Which one changes from start to start and level to level; what decides it is not found.
With the square one the HUD is whole in each eye (narrow); with the wide one each eye shows its left half. Till this day the grab took only the wide one: on the others
the wrist's map was a black card ("1 HUD draws" in the log instead of ~110) and the game's minimap and counter stayed in the eyes. A corner's share of the
viewport is the same in both, so `hudgrab::LaidOut` plans the square one as the window.

## 2026-12-16: why the markers at the brow were "mostly gone" (#91), and the map off the wrist

- The markers were drawn only where an objective was in view: with Rush's two stations 70-100 degrees aside the log said "0 of 2 drawn". Now one out of the view waits
  at its edge with an arrow. Also: a hand against the headset is where its cameras don't see it, so a hand lost at the brow counts as there for 2 s; and the objectives
  are told again every 10 s (a line lost before the DLL listened was never told again).
- The map hung under the little finger, 10 cm off the drawn wrist: OpenXR's grip -z runs from the little finger to the thumb, not along the forearm. The way to the
  elbow in the grip's axes is (0, sin 60, cos 60) for a Touch controller (`wristglance::kToElbow`).

## 2026-12-16/17: the rest of the HUD in the world (#100, `worldmarks.h`, bfvr-sync 0.2.20)

Where each part went is the owner's table on #100. What was measured for it (our server, VU build 21097; four kills by the owner playing flat, the rest on the bench):

- **Our own shots, on the server:** `Soldier:Damage` has the bullet's place, the damage and the giver, for each hit; `Player:Killed` the place and whether a headshot;
  `Player:Score` 100 a kill and 10 more for a headshot, just before `Player:Killed`. `Vehicle:Damage` has no place: the mark goes to the vehicle's middle.
- **`ScoringSystem:StatEvent` 44 is suppression, not a hit; 109 is the hit.** Reading 44 as one cost hours of "hits that hurt nothing".
- **Widgets that aren't enough:** with `LogMessage` and `ScoreAggregator` gone the game still wrote "ENEMY KILLED 100" low in the middle. It comes through a
  widget other messages share, so its strip (`hudsafe::kPointsWords`) is left out of the eyes; the line under it goes by the hook `UI:CreateKilledOtherMessage`.
  Who killed us (`UI:CreateSelfKilledMessage`) stays.
- **Spotted:** `SpottingTargetComponent.spotType` 1 spotted with Q, 2 only looked at, 3 by a sensor. Had only as it is made (`EntityFactory:Create`): iterating
  `ClientSpottingTargetComponent` gives untyped objects and reading one crashed the client. A kept entity is dropped in its `RegisterDeinitCallback`: the list
  equalled the game's `ClientSoldierEntity` count through 16 rounds of killing every bot, 2 to 8 of them.
- **What the use key gets into:** each seat's own place (`EntryComponentData`, its transform through its parents') within its `entryRadius` of the feet and less than 90
  degrees off the look, level. TOW (radius 2.00): in at 1.86 m, not at 2.13. Humvee: in with a seat 82 degrees off, not with the nearest 97. LAV-25 from where one can
  stand, 12 tries: the prompt and the key agreed in 11 (one turned 127 from its middle, a seat 86 off: both yes); once the key worked at 3.36 m of a 3.00 seat with no
  prompt. Teleported inside its hull in a round's first minute, 3 of 5 prompts weren't kept: not looked into. `Client:AimTargetChanged` is the
  look's alone: no prompt at a level gaze beside a TOW the key then got into.
- **Kits** dropped are `ClientPickupEntity` with `KitPickupEntityData`. **M-COMs** are `ClientInteractionEntity` with `GameInteractionEntityData`, which the levels keep in
  every mode: Team Deathmatch on Operation Metro showed an A and a B at the brow until both lists asked for Rush.
- **A camera's `transform.forward` points backwards.**

Known limits: the points are hidden by a made-up outline of the gun (barrel, handguard, stock), not the drawn one; marks are drawn over the gun; the M-COM's button is shown
to both teams; with `InteractionManager` gone the game's other prompts are too (reviving, repairing: not looked at).
