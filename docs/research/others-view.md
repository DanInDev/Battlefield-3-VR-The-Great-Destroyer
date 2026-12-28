# What another VR player sees of you, from beside you (2026-12-27, #21)

Read from the code and from the running client's memory; checked with `tools/othersposetest.cpp` and on the sim bench with the stand-in, M240 and M1911
(2026-12-27). Not yet in a headset, nor with two players.

## Found on the bench: the gun beside the hand after every spawn and change of gun

How the hand holds the gun was read once, as the posing began, and never again: the VR mod keeps our bones through the animation (`remotepose.cpp`, #66), so
the Lua reads its own back. Posed from a spawn's first frame, or with another gun drawn since, the gun floated 10-15 cm off the hand for the rest of that life.
Now (`S.mayPose`) the arms are left to the game's own draw animation till the gun has sat still in the hand 0.2 s: not before 0.35 s after a change of gun,
1.2 s after a spawn, 2.5 s at the latest. The head and lean go on meanwhile. The knife and the M67 at the palm need no wait. `set settle off` for before.

## What is shown

| Part | Shown | Since |
| --- | --- | --- |
| Head turn and lean, both hands' place and turn, the gun's aim and roll | yes | 0.2.8 to 0.2.18 |
| Left fingers; the trigger finger | yes | 0.2.4 |
| The gun on the sling; the knife or M67 in either hand | yes | 0.2.11, 0.2.18 |
| **The free right hand opening and closing** | **0.2.44**; before, it stayed curled round a grip that wasn't there | |
| **The magazine in the hand while reloading** | **0.2.44**; before, the drawn gun kept it and the hand looked empty | |
| How deep a real crouch is | no: only the game's own crouch (`head_y` is always 0) | |
| The bolt, slide or charging handle pulled by hand | no | |
| A shell, a belt or a rocket in the hand | no | |
| Which hand holds the gun when it is the left | no: always drawn in the right | |

## The magazine

The soldier's own skeleton (`VeniceAntSke01`, 213 bones) carries the gun's parts after the arms. Names read from the client: 155 `Wep_Root`, 156 `Wep_Extra1`,
157 `Wep_Trigger`, 158 `Wep_Slide`, 159-160 `Wep_Grenade1/2`, 161 `Wep_Mag`, 162 `Wep_Mag_Ammo`, 163-165 `Wep_Physic1-3`, 166-170 `Wep_Belt1-5`,
171-173 `Wep_Bipod1-3`, 176-177 `Wep_Extra2/3`. The Lua already moves 155 and the drawn gun follows, so 161 should take the magazine with it: no mesh of ours
and nothing new on the network but three flags. Confirmed on the bench: 161 hangs under 155 (162 under 161), and the M240's box goes with it into the fist, the right
way up, and out of sight when it's in neither hand. Other guns not looked at. Its place in the fist is `S.magAt` in `skeleton.lua`.

The same way is open for the slide or bolt (158: one number more on the pose line) and the belts.

## How late and how smooth

- Poses are shown about 50 to 90 ms late: the gap between two, plus three times its unevenness, plus 8 ms.
- "30 a second" was 24 at 72 fps, since the first frame *after* 1/30 s sent it. The frame *nearest* now does: 36 at 72 fps, 30 at 90 and 120.
- Our server steps 30 times a second by default, and faster poses would only arrive in pairs. With another VR player within 12 m the client sends as often as
  the server steps, at most 60: that needs `server\vu-server.ps1 start -Hz 60`. What a 60 Hz server does to the rest of the game is not tried.
- Past 12 m others get 30 a second, past 30 m 10, past 100 m 3 (`src/relayrules.h`).

## Next, in order of what it adds

1. The bench and headset check of the above (row 229), `S.magAt` set by it.
2. The slide or bolt pulled by hand (bone 158).
3. The real crouch's depth: the hips lowered and the knees bent (leg IK, as the arms').
4. The gun held in the left hand.

**`soldier.authoritativeYaw` on the client is the spawn's** (bench, 2026-12-28, the player's own soldier and VR_Stand): 0.522 and 3.664 through walking and half and
quarter turns while `soldier.worldTransform` turned with the aim. Take a soldier's facing from `worldTransform.forward`. bfvr-sync posed arms and guns by the frozen
one until 0.2.46: right at the spawn's facing, up to 143 degrees off the body after a turn.
