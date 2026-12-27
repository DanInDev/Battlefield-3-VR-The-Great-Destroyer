# The kit's items saved from run to run (#129, 2026-12-27)

What the kit carries hangs on the body from a run's first spawn, before the game has drawn any of it, with no cycling through the weapons. The
code: `src/itemcache.*` (when), `src/gunhostdisk.h` and `src/gunhost_disk.inl` (the file), `src/shadercode.*` (the shaders' bytecode).

- **Nothing of the game's is waited for.** The plan was to find the game's own shaders by their checksums, if it made them early enough. The file has
  the bytecode instead, so that question went away: mesh, the textures its shaders read, bytecode, input layout, constants and states are all in it.
- **Bytecode**: Direct3D never gives it back, so the shader hooks write each one once to `items\shaders-<pid>.tmp` (deleted as the game closes): 10 MB for
  a run on MP_Subway. An input layout's elements are kept on the layout itself (private data).
- **Which textures**: the 32 slots hold what earlier draws left bound, render targets too. The shader's resource definitions (RDEF) say which it reads.
- **A part that shows the live scene is left out**: 144 indices of the M1911 are drawn over the lit picture with a cube map the game renders as it goes.
  That part shows once the game has drawn the gun.
- **Saved when put away** (hung for a second): that is the pose it hangs in. Written again once a run, so one put away half through a reload is put right.
- **Another picture size**: a kept draw is known by its pass, size included; one from a file takes the first pass that is the same but for its size.
- **The M67 and the ammo box were never kept in play**: a hand's item had to be out for a second, and they are put back or thrown after 0.6 and 0.8 s.
  An item's kind is its own row's, never the gun before's, so 0.3 s does.

Measured on the sim bench (M240, M1911, M67, razor knife, ammo box, C4): 0.7 to 14 MB a file, 28 MB for the kit; written in 30 to 800 ms on a thread of
its own; read in 0 to 47 ms, on the body within 0.1 s of the soldier. The longest frame on the graphics card at the spawn: 440 ms with it, 437 ms without.
At most 1 GB in all, the ones written longest ago deleted. `[together] saved_items=0` turns it off (`weapon.txt` `saveditems 0` while playing). The old kit sweep waits for the saves to be read, and has nothing left to press then.

Checks: `hosttest` w29 to w35 (made again on a second device: the same pixels; every cut or changed file refused), `tools/scenarios/saveditems.txt`.

Its limits: one save for a weapon whatever its attachments (the last ones put away); an item never drawn has none. The files are the game's own data:
never committed, never sent.
