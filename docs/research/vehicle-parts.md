# Where a vehicle and its parts are, on the client

Read in a running VU client on 2026-12-26 (the original BF3 build, image base 0x400000), reading only. Nothing in the mod uses it yet.

From the local player's vehicle (`src/seatread.h`: the player's +0x3D0, a ClientVehicleEntity, vtable 0x02148040):

- `[vehicle+0xF8]` is an object with vtable 0x020841B8. From its +0x150, every 0xD0 bytes, stands one part's transform: four rows of
  four floats, right, up, forward, place; in the world, metres. A part's forward is the vehicle's own ahead (the camera's rows have the opposite sign).
- `[vehicle+0x1FC]+0x300`, an object with vtable 0x02147E80, holds one more transform near the driver's eye in a Growler. Not looked into.

| Vehicle | Parts seen | What was compared |
| --- | --- | --- |
| Growler (standing) | +0x150, +0x220, +0x2F0, +0x3C0 all alike, more behind | the direction matches the driver's camera |
| M1 Abrams | 16 from +0x150 to +0xD80 | before and after turning the turret: the first 7 turned 159 degrees, the other 9 kept the hull's direction |

Not known: which part is which by name, how many there are (a count wasn't looked for), and whether the numbers are the drawn frame's or the last
physics step's. Look at that in a moving vehicle before putting a picture on it.
