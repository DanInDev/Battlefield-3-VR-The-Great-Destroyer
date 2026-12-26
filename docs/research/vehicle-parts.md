# Where a vehicle and its parts are, on the client

Read in a running VU client on 2026-12-26 (the original BF3 build, image base 0x400000), reading only. The picture of a roof
gunner stands on the first part (`mountseat::Hull`, #145).

From the local player's vehicle (`src/seatread.h`: the player's +0x3D0, a ClientVehicleEntity, vtable 0x02148040):

- `[vehicle+0xF8]` is an object with vtable 0x020841B8. From its +0x150, every 0xD0 bytes, stands one part's transform: four rows of
  four floats, right, up, forward, place; in the world, metres. A part's forward is the vehicle's own ahead (the camera's rows have the opposite sign).
- `[vehicle+0x1FC]+0x300`, an object with vtable 0x02147E80, holds one more transform near the driver's eye in a Growler. Not looked into.

| Vehicle | Parts seen | What was compared |
| --- | --- | --- |
| Growler (standing) | +0x150, +0x220, +0x2F0, +0x3C0 all alike, more behind | the direction matches the driver's camera |
| M1 Abrams | 16 from +0x150 to +0xD80 | before and after turning the turret: the first 7 turned 159 degrees, the other 9 kept the hull's direction |

**These rows are the physics step's, 30 a second.** The drawn frame's are in a list of their own:

- `[vehicle+0xF8]+0x84` how many parts (53 in a Growler), `+0x88` their transforms, 0x40 bytes each, in the same order: right, up, forward, place.

A Growler driven round a curve, read about 100000 times a second beside the picture's own direction (72 frames a second):

| Rows | Written | Turn between two writes |
| --- | --- | --- |
| `+0x150` | 30 a second | 2.2 or 3.3 degrees |
| the list at `+0x88` | every frame | 1.0 to 1.1 degrees |

A picture put on the first turned in jerks: the same direction for two frames, then a jump over the next two. In a moving vehicle the list is up to
0.2 m and 2 degrees behind the physics rows, as the drawn vehicle is.

Not known: which part is which by name.
