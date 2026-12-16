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
- Which weapon goes with which pair is told from when each was proved, not read from the weapon: the game's own current weapon isn't known under VU
  (`ammo::GameSlot` gives -1), so the search can't go to the right pair by the weapon in hand.

Fixed in together mode: every pair proved in this life is written (`AddKnownLooks`), and a yaw held at one of ours restarts the search
(`Jump::kElsewhere`). Not known: why the pair is sometimes given up around a draw with no line in the log (8 s of mouse aim once, 19:07:51).
Check it with `tools\bench-scenario.ps1 newlife turned`.
