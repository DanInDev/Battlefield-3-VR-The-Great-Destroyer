# The campaign's features in a multiplayer round: what carries over

A sweep of 2026-12-02 over `vu/main` (`ab12716`), which holds all of upstream's `main` (the last merge, `f7c8188` of
2026-11-30). The question: does what the campaign mod does (guns on the controllers, hands, reloads by hand, scopes)
work the same in together mode? **Mostly not yet.** Head, view, stance and the game's own aim, ADS and reload carry over.
Hands, guns by hand and per-gun reloads depend on two campaign-only things that a VU client doesn't have.

How this was found: the code read area by area, each key claim checked against its lines (marked *read*); the together
test install's own log of the last bench run (2026-12-01 22:21, no headset; marked *bench*); `docs/HEADSET-CHECKS.md`'s
first headset test (marked *headset*). Nothing new was run in the game. *Inferred* means it follows from the code but
nobody has seen it.

## Five causes behind most of the gaps

1. **The held gun is known only through the campaign's own server.** The campaign reads the soldier's weapon slots
   (which gun, its name, its rounds) from the server soldier inside `bf3.exe`. A VU client has no server in its process,
   so `god::ServerSoldier` returns 0 in together mode (`god.cpp:67`), and `ammo::Update` finds no soldier
   (`ammo.cpp:1437`). With it go the slots, the blueprint names, holsters, the drawn kick and the firing buzz (both count
   shots from the slot's rounds), and every per-gun mechanism that looks for its gun first (shells, M320, launchers,
   pistol rounds). *read*. The client soldier is still found (`god.cpp:165`). The way to the client's weapons component
   was traced statically in the old research repo: `bf3-vr\bf3-vr`, branch `map/camera-chain`, `re/notes/soldier.md`
   (component +0xBC the weapons, the index at `[[component+0xD4]+4]`, never checked live).
2. **Guns, arms and optics are recognised by the campaign's mesh draws, with no fallback.** The mod never reads a
   weapon's name for drawing. It matches each first-person draw's index count and start: the M416 is 12768 indices
   (`skin.cpp:249`), the arms are the Marine gloves 13755/15051 (`skin.cpp:5188`), 19 held guns are in `kHeldKinds`, and
   8 optics are in `kHeldSights`. The learner for unknown guns (`gunlearn.cpp`) is built only into `learntest`, not into
   the DLL (`CMakeLists.txt:370`). An unknown gun stays where the game draws it, fixed to the view, with the game's own
   hands. *read*. Whether multiplayer's meshes draw with the same counts is unknown (one bench check, below).
3. **The server mod's ammo model covers magazine guns in slots 0 and 1 only.** `out`/`in`/`reload` and the pouch work for
   them (*headset*: an emptied gun stayed empty; *bench*: "31 loaded, 217 spare, a magazine holds 31"). Shells one by one,
   belts, launchers and the M320 have no message of their own. *read*.
4. **Two engine pieces were unverified in multiplayer.** The frame memory stays at the game's 16 MB, because VU hooks the same
   allocator (`framemem.cpp:211`). **Measured now** (#31, bench 2026-12-02): nothing hooked, a thread reads the block's use
   about 510 times a second; with bots a frame took 3-5 MB of the 16 (both eyes, no headset), the scope's view 0.4-0.5 MB (its
   dispatch as the level starts), and the scope view's guard answers from those frames (held back past 85 percent). The weapon
   camera pointer `[aim] game_camera` (`1F8AADC`+0x60) is still the campaign's and is not overridden in together mode
   (`config.cpp:131`). **It resolves under VU** (#32, bench 2026-12-02): the static object at 0238AB40 holds the player's
   camera, the same place and way as the render camera (`[bf3.exe+1F84D78]+50`, a heap object), 0.00 m and 0.0 degrees apart in
   the menus and in a round; once, at a death, it held no camera transform for a moment. Whether the look-angle search finds the
   angles against it needs the headset (it runs only in the headset's frame loop). *bench*.
5. **Multiplayer's own actions have no control.** No grenade throw (the action is unbound), no gadgets beyond the slot keys,
   no melee or knife takedown, no spot (Q), no scoreboard, seats change with a tap of the right A (#146). The keys are BF3's defaults: VU's
   settings file has no bindings (*bench*: "the game's settings file has no key bindings"). *read*.

## Feature by feature

Rows marked **Same** carry over as in the campaign. **Differs** means it runs, but not as in the campaign. **Off**
means it doesn't run in together mode. **Unknown** is decided by one live check.

### Guns and hands

| Feature | In a multiplayer round | Why / evidence |
| --- | --- | --- |
| First-person arms (VR hands) | **Unknown, likely off** | Keyed to the campaign's Marine gloves. RU arms (`arms1p_rus_mesh`) have no table even in the campaign. *headset*: "no arms or hands follow the controllers" (before the camera fix, #11) |
| Gun on the controller | **Unknown** for the 6 MP defaults that have a campaign row (M16A4, AK-74M, M4A1, AKS-74u, M249, PKP); **off** for every other gun | Draw keys (cause 2). Without a row the gun is fixed to the view, 3DoF |
| Pistols, recon rifles (M40A5, SV-98), MP-only guns | **Off** | No row, no learner in the DLL |
| Two-handed grip, steer, collide, free hands | **Off** but on a known gun | `gunprofile.h`: an unknown gun is "dormant" (right hand only) |
| An unknown arms draw next to a known held gun | **Risk** | It may be moved by the gun's delta as one rigid piece (`skin.cpp:11708`, *inferred*) |
| Holsters, weapon switch by hand, laid-back guns | **Off** | Slots unread (cause 1) |
| Drawn kick (`kRecoilDrawn`), firing buzz | **Off** in effect | Policy says on, but shots are counted from the slot's rounds (`recoilrun.cpp:1221`, cause 1) |
| Pickups by hand, use points by hand | **Off** (policy) | X held (or the free hand's fist) at a kit is the game's own pickup, R held; a hand click with no prompt still taps E |
| Head move (lean, duck, peek), stance on the stick | **Same** | Client-side reads (`poseread.h`) |
| Look angles (the gun steers the aim) | **Likely same** | `[aim] game_camera` resolves under VU and is the player's camera (#32, bench); the search itself needs the headset |
| Mounted guns, vehicles | **Differs** | Seat reader off as in the campaign; only the two campaign vehicles are known; turret aim by stick/mouse, by the hand with the cockpit on (docs/VEHICLES.md); seats change with the right A (#146) |
| Haptics | **Differs** | Hit pulse from the Lua health watch (*bench*); hand events only if hands work; firing buzz off (cause 1); explosion rumble untested |
| What the others see | **Differs** | Head, lean, both hands, wrists and cant are relayed. Fingers (#21), which hand holds the gun, free-hands states and vehicles (#24) are not |

### Reloads by hand

| Mechanism | In a multiplayer round | Why / evidence |
| --- | --- | --- |
| Held magazine guns: magazine out, in, flick, seat | **Same, if the gun is recognised** | `TogetherMagazine` → `out`/`in` to the server (`hands.cpp:8753-8797`). The hand path was never tested in the headset |
| X tap, X held, squeeze at the belly | **Differs** | The game's R plus `reload` to the server; the server fills after the gun's reload time (*headset*, check 8). After the fill, a magazine drawn out stays drawn out (`HeldPress` does nothing), *inferred* |
| Campaign M416's pouch magazine | **Off** | `f.gun` needs the slot read (cause 1): X ejects, the hand can't put one back |
| Charging handle, bolt release, levers | **Same, if the client's count is fresh** | Local state from the server's counts +1 |
| Belts (M249, PKP, M240) | **Changed by #37** (the server's counts; how it feels: HEADSET-CHECKS 22) | The server mod treated every gun as closed bolt (one round kept on `out`, a round short from empty) and took a box's size from the gun's data alone (100, where the multiplayer default's Extended Mag holds 200). Now the M249 and the PKP are open bolt as in the VR mod (`openBolts`, `pickrules::kOpenBolts`, held alike by `openbolttest`) and a gun's box is the most rounds seen in it this life (per player, rebuilt each step). Bench (RCON): M249 "holds 200", `out` 200 -> 0, `in` 0 -> 200; PKP "holds 100", 100 -> 0 -> 100; M240B (closed, the owner's call in the campaign) "holds 200", 200 -> 1 -> 200 (from 1: whole); M16A4 31 -> 1 -> 31 |
| Shotguns shell by shell | **Off** | The tube is never found (cause 1). X held fills the whole tube after one reload time; the server has no shell message |
| Pistol rounds by hand, slide rack | **Differs** | Magazine out/in only; the slide is drawn but sends nothing |
| M320, SMAW, Stinger, AT4 | **Off** | Their guns aren't found (cause 1). The game's own reload; a launcher's `in` would be dropped without a word |
| Dropped magazines | **Differs** | Drawn only for you; their rounds go back to the pouch |
| HUD's spare count | **Differs** | Shows 0: the pouch sets the game's spare to 0 (#22) |
| A reload pending while you switch guns | **Risk** | The server fills whichever gun is current when it falls due (Lua 380-385), *inferred* |
| The client's own copy of the count | **Unknown, important** | The trigger stop and `Chamber` read the client's `primaryAmmo`. If it only refreshes on a shot, as in the campaign, an emptied gun refilled by the server can't fire |

### View, scopes, HUD

| Feature | In a multiplayer round | Why / evidence |
| --- | --- | --- |
| Render camera | **Differs, works** | The engine's view block `[bf3.exe+1F84D78]+50` (*bench*: ~140 camera writes a second) |
| First-person FOV | **Differs, works** | `[together] first_person_fov` 55 against the world's 48.5 (*bench*: "matched at 55.0 degrees") |
| True per-eye views | **Unknown** | Same mechanism; the first headset test ran in the Depth 3D fallback (#14) |
| Frame memory | **Measured, guarded** | 16 MB, read only (#31): 3-5 MB a frame with bots, the scope's view 0.4-0.5 MB; the scope's view held back past 85 percent |
| Scope picture in the glass | **Same** for the 8 known optics on a recognised gun; **off** otherwise | *bench*: "Scope view: hooked", its second renderer made. Known: PSO-1, PKS-07, PK-A, PK-AS, Kobra, EoTech, rifle scope (fixed at 6.84x), ACOG |
| RDS, Holo, M145, IRNV, 12x, ballistic optics | **Off** | Not in the table: no lens; on the M416 they float where the game holds its gun |
| Suppressor, bipod, laser, light | **Same** on a held gun, **floats** on the M416 | Rigid parts ride along by their bone (`skin.cpp:10236`) |
| The game's ADS and zoom | **Same** | Left trigger is the right mouse button |
| Frame rate | **Differs** | ~45 game frames a second with the server and bots on the same PC (*headset*, #15). The scope view costs ~2.6 ms more |
| HUD | **Differs** | One copy into both eyes as in the campaign. The orange removal also strips **spotted enemies**, and probably enemy flags, minimap dots and kill-feed names (`overlay.cpp:50`) |
| World markers | **Same** | Off by default in the campaign too |
| Menus | **Differs** | Flat screen, 16:9, the menu pointer, B held to switch (*bench*); the pointer is untested in the headset |
| Muzzle flash, casings | **Differs** | Shots come from the trigger plus the server's counts; a coalesced drop can miss shots, *inferred* |

## Bench results, 2026-12-02 (no headset)

Build of `vu/main` `ab12716`, our server on MP_Subway (TDM, bots), the bench player as US assault and then moved to team 2.
SteamVR was running, but no OpenXR session (no headset), so anything driven from the headset's frame loop didn't run.

| Question | Result | Evidence |
| --- | --- | --- |
| Do MP arms and guns carry the campaign's draw keys? | **US: yes. RU: no.** As US, the arms (`characters/arms/arms1p_bareglove03`) draw as `13755/15051`, the campaign's gloves, with the other arms and body keys (`8529/0`, `4506/8529`, `2016/13035`, `21189/28806`, `7617/49995`), all tagged known. The M16A4 matches a held-gun row (`18675/18675`, `17013/312`), and its ACOG matches the part row (`9273/9594`, `9273/12`, `acog_scope_1p_Mesh`). As RU (`arms1p_ru/arms1p_rus_Mesh`) only the gun and the ACOG are known: no arms draw is. RU's unknown draws: `6039/21333`, `4890/16443`, `9684/6759`, `6759/0`, `22194/31254`, `9060/53448` | `fpbatchlog 1`; the M16A4 also carried a foregrip (`foregrip_1p`, draw `1350/17325`, no row) |
| The player's own bone palette | **Found, the same as in the campaign (corrected the same night, #29).** The first run's "none" was the scan: `drawscan` asked for the whole 4096 bytes of the last palette upload, and without hands active (no controllers) the mod keeps only its first 288. `owntrace 4` (a read-only probe, #29) then showed at every arms and held-gun draw (gloves `13755/15051`, M16A4 `18675/18675`, `17013/312`, the other arms) the last palette upload "own yes", bone 0 within 2.2 m (e.g. gloves `1.96 1.79 -0.35`: the first-person batch's space about its origin), bound in vertex-shader slot 0 (4096 B; slots 1 and 2 hold 512 and 352 B). With the scan keeping whole palettes, `drawscan 60` logs the gloves, both other arms, the M16A4's two draws and the ACOG. The first-person batch's origin at that moment was `(-224 64 -490)` (`fpbatchlog`), its ACOG at `0.838 2.122 0.036` in the batch's space, as the palettes' bone 0 are. So at these draws `PlayersOwn` says yes and the palette is bound, with the hands off. Whether placement then works (its path, `g_handsActive`, needs the controllers) is the headset's check (HEADSET-CHECKS 20). Two odd kinds `drawscan` also took as own, at other draws: ten with an all-zero palette ("0 bones used", e.g. `120/4440`, `30/4560`, stencil 0), which `PlayersOwn` passes (0 is within 5 m), and 39 stencil-0 and -2 draws whose bone 0 has x exactly 0 and the own palettes' y and z (e.g. `666/3036` at `0 2.122 0.036`, the ACOG's `0.839 2.121 0.036`). Neither was seen at an arms or held-gun draw (`owntrace`: real bones at every one), and placement is chosen by the draw's key first, so they don't reach it; a stricter test (bone 0 not all zero) would cost nothing if one ever does | `drawscan 60` before and after the fix; `owntrace 4` (`re/own-palette`, 2026-12-02) |
| True per-eye views | **Yes on the bench**: "Views: 2 views", "Mode -> stereo (together: spawned, the headset's view)" | log |
| Does the client's count follow the server's? | **Yes, without a shot**: `ammo <me> out`, then 31/217 -> 1/247 in the client Lua's "own gun here", and `in` back to 31/217 | `rcon bfvr.sync ammo`, `report` |
| Slots read? | **No**: "Ammo: the gun in the hands is in slot 0 ... the game's words in slots 0 and 1: -1, -1" (cause 1 confirmed). **Since #30 (the same night): yes, from the client Lua**, which reads its own soldier's `weaponsComponent` (`weapons[slot + 1].name`, `currentWeaponSlot`) and tells the DLL `GET /gun/slots/<current>/<names>` on each change (`src/gunslots.h`). Bench, US Assault: "Ammo: the soldier's slots: 0 M16A4, 1 "Weapons/M1911/M1911" ..., 4 Medicbag, 5 Defibrillator, 6 M67, 7 Knife_RazorBlade" and "the client Lua says slot 0 is in the hands: Weapons/M16A4/M16A4". Names and the slot only: no weapon or firing-state pointer, so what reads or writes the game's memory through a slot (the campaign's per-gun counts) still finds none; the rounds come from `/ammo/state`. VU's HTTP client percent-encodes the line (`%7C` for `\|`). The menu's "M1911 Tact." is the blueprint `Weapons/M1911/M1911` with a light (drawn with key 2: `m1911_1p_Mesh` and `tactical_light_1p_Mesh`, #44). The native way (`bf3-vr` `re/notes/soldier.md`: the weapons component at +0xBC, its index at `[[+0xD4]+4]`) was not taken: the Lua has names and the slot without a new engine address, and nothing of that chain was confirmed; it is what a firing-state pointer per slot would need (#49) | log |
| Look angles / weapon camera | **Not answerable on the bench**: `aim::Update` runs only in the headset's frame loop (`xr_runtime.cpp:2714`) | code |
| Orange removal, a gun without a row, a pistol | **Not done**: they need in-game input (spotting, a weapon switch) the bench can't give without controllers (#25) | - |

Side finding: `build.bat` failed after the checkout moved; see `CLAUDE.md` "Tool pitfalls".

## One bench session answers most unknowns

With the bench up (`tools\together-bench.ps1 start`), these need no headset, because the draw hook runs without one:

| Unknown | Command | What decides it |
| --- | --- | --- |
| Do MP arms and guns draw with the campaign's keys? | `set 'drawscan 60'`, then `log 'Draw scan' 80`; as US and as RU, with M16A4, AK-74M, M249 | Keys 13755/15051 (arms) and the gun's row keys present or not |
| Is the weapon camera found? | `log 'Aim:' 20` | "Aim: the look angles found ..." |
| True per-eye views? | `log 'Views:' 10`, `depth 'save 1'` | "Views: 2 views (GameRenderSettings at ...)" and two different eyes in `eye_both.bmp` |
| Does the client's count follow the server? | `rcon bfvr.sync ammo <me> out`, then `rcon bfvr.sync report` without a shot | "own gun here n/m" drops |
| Slots unread (cause 1) | `log "the soldier's slots" 5` | No "Ammo: the soldier's slots: ..." line confirms it |
| Orange removal in MP | `set 'orangemarkers 1'` vs `0`, `shot` with a spotted bot | Spotting visible or not |

The frame memory's headroom is read in together mode (#31): `Frame memory (together): N of 16 MB at the most over F frames` every 5 s.

## The loadout map (#28)

`docs/research/mp-loadouts.md` (bench, 2026-12-02): every kit's guns, attachments, sidearms and gadgets. All 16 multiplayer
guns that have a campaign row draw with its keys (the M416, M16A3/A4, AEK-971, AN-94, G3A3, KH2002, AK-74M, M1014, Saiga,
UMP-45, AKS-74u, M4A1, M249, PKP, M240B, MK11), and so do the ACOG, EoTech, Kobra, PKS-07 and PKA-S. Without a row: 43 of
61 primaries, every sidearm, the Reflex, M145, IRNV and 12x optics, and every rail, barrel and underbarrel part.

## Order that follows

1. Done 2026-12-02 (above): US arms and the M16A4 with its ACOG carry the campaign's keys, and RU arms don't; the player's own
   palette passes the own test at the arms' and guns' draws in MP (#29: the earlier "none" was the scan). Whether hands and
   guns are then placed needs the headset (its controllers turn the hands on): HEADSET-CHECKS 20.
2. Cause 1: read the slots from the client soldier's weapons component. Start from `bf3-vr\bf3-vr`'s
   `re/notes/soldier.md` and verify it live. This brings back holsters, the kick, the buzz and the per-gun mechanisms.
3. Cause 4: a read-only frame-memory probe, then a scope view held back when it's tight (done, #31); `[aim] game_camera` checked under VU (done: it resolves, #32).
4. Cause 2 if the meshes differ: the learner into the DLL (it exists, `gunlearn.cpp`, tested by `learntest`), RU arms rows.
5. Cause 3 and 5: shell, belt and launcher messages in the server mod; grenade, gadgets, melee, spot and scoreboard on the controllers.
