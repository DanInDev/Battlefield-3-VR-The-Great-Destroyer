# Where each weapon's look is read from, in together mode (#98)

Measured 2026-12-16 on our VU server, the client in the simulated headset. The mod steers the soldier by writing the look angles (yaw, and the pitch
12 bytes on) the game reads. Each weapon reads a pair of its own, and they are not always side by side:

| Life | Rifle | Pistol | Knife |
| --- | --- | --- | --- |
| 18:54-18:56 | `ECC69A4C` | `ECC6A3CC` (0x980 on) | `ED17A08C` (5 MB on) |
| 18:59-19:02 | `ECCDAD4C` | `ECCDAE0C` (0xC0 on) | `ED2F318C` |

- `aim.cpp`'s FindSlots looks 36 steps of 0x40 each way (0x900), so it finds the neighbours in some lives and none in others.
- Written to a pair the game no longer reads, every write is put back at the game's next tick to the yaw its own pair had: the same value to the last
  digit, for as long as the writing goes on. The value equals one the mod wrote earlier, since both pairs had it while they agreed.
- The slot in hand is known under VU (the client Lua tells it, `ammo::GameSlot`), its weapon's object is not (`ammo::SlotIdentity` gives 0). The
  search's records (`Proven`) keep the slot as the gun's key there (`aim.cpp`'s SlotKey).

Fixed in together mode: every pair proved in this life is written (`AddKnownLooks`), and a yaw held at one of ours restarts the search
(`Jump::kElsewhere`).

## Why it was given up again and again (#99, the same day)

1. **The mod's own write.** As the head came back to exactly level, the smoothing left the pitch at -9.87e-07 and the mod wrote it. `LooksLikeAngle` takes
   nothing between 0 and 1e-06 for an angle, so the next read gave the look up: 0.8 to 8.3 s of mouse aim, at 7 of 8 draws of the knife at least. Nothing under
   2e-06 but 0 is written now (`AngleToWrite`, the campaign too: the rule is the same there). The simulated head rests exactly level; a real one seldom does.
2. **The last weapon's look waited for.** With no gun's key every look counted as the gun's in hand, tried again every 0.4 s before the whole search.
3. **A neighbour dropped.** The pistol's pair lay 0x40 from the rifle's and was written with it, until the knife's was found 4 MB away and the list
   began anew: the next pistol draw searched 1.6 s. The written ones are kept now (`KnownLooks::Keep`).

After it, two lives and seven rounds of rifle, pistol and knife: one search at a draw, the knife's first (2.1 s); none at a weapon drawn before.
A first draw still searches when its pair is out of reach. Check it with `tools\bench-scenario.ps1 newlife turned`.
