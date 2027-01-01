# Crashes read from VU's dumps

`python tools\crashdump.py` lists them; with a dump's name it also shows the other threads in the same calls.

## Every dump there is, and what became of it (2027-01-01)

Look here before reading one again. Crashes up to 2026-12-24 without a dump are in the issues (#137: `+D8C3E2`, `+9EB9F7`).

| Where | Whose | When | What it was | State |
| --- | --- | --- | --- | --- |
| `vu.exe+133C137` | client | 12-26 14:06, 12-27 15:28 | two eyes filling one gun's slots (below) | fixed, to be seen on the bench (#137) |
| `veniceext.dll+72E1F4` | both | 12-25 to 12-26, four | most likely game data held by our scripts past a level's end | a likely fix (bfvr-sync 0.2.40), not proven: #139 open |
| `nvwgf2um.dll+CA2E2E` | client | 12-22 07:51, 07:55 | the settings panel handed the driver an empty picture, in a test build | fixed before it was merged (9fb782b, #26) |
| `vu.exe+671B5A` | server | 12-03, two | a speed written to a grenade the server had made | the lab's command refuses it (#62) |
| `vu.exe+18F52` | server | 12-02 to 12-20, seven | a damaged free block in the heap (below) | none since 12-20 (#156, #139) |
| `vu.exe+20001`, `+20022`, `+2000A` | server | 12-18, 12-25, 12-26 | `0041FFB0` gives a block back and joins it with its neighbour: a link or a size there was overwritten earlier. The last two come the same way in (`+5E8CD3` to `+5EA81E`), as the bench's player left or the round began again | not explained (#156) |
| `vu.exe+AB404A` | server | 12-26 12:19 | the animation blend handed a number that isn't one | not explained (#143) |
| `vu.exe+18C404` | server | 12-27 18:29 | Lua on the stack after a hot reload of the mods, most likely on an object already freed: CLAUDE.md's pitfalls | known, bench only |
| `vu.exe+11B778E` | client | 12-24 14:08 | a physics body without a shape | not explained, seen once (#137) |
| `vu.exe+134E5F2`, `+318721` | client | 12-28 00:43, 12-24 00:13 | below | not explained, seen once each |
| `vu.exe+137DD3B` | server | 12-14 16:52 | `0177DD10` asks an object for its place; where the object's address should be was `C379E86C`, which reads as the number -249.9 | not explained, seen once |
| `vu.exe+4CE5` | server | 11-12 21:08 | a null read two calls below a script's (Lua on the stack), the first day of the server | not explained, seen once |

And without a dump, none of them explained:

- `veniceext.dll+C0CF34` (client, 12-24, two): VU's own Lua engine, perhaps two threads in the same Lua at once, not proven: open in #138 (its comment of
  12-25 corrects the older "not its object" reading).
- `vu.exe+B857E7` (client, 12-23 06:44, 0.7 s after a gun was given): going over a soldier's parts it met an empty pointer. `+D8C3E2`, in the same hours and also just after
  a gun was given, was the mod's aim writing into memory that had become another part of the soldier (fixed 12-23). Whether this was the same isn't known: open in #137.
- `vu.exe+1CDFB` (client, 12-23 17:08, 28 s after a gun was given): open in #137, seen once.

## Two threads filling one gun's mesh slots: `vu.exe+133C137` (fixed in together mode)

Found on 2027-01-01 from the two dumps of it (2026-12-26 14:06, 2026-12-27 15:28; #137). Read in `build\vu_mem.exe`; VU's client is BF3's own image at 0x400000.

**What happened:** the soldier's two eyes drew a gun for the first time at the same moment. Both filled the same slot, one emptied it while the other read it back,
and the renderer was handed a null mesh.

| Step | Address | What it does |
| --- | --- | --- |
| A view's job draws the soldier's first-person gun | `01025730`, `01050430`, `0103A100` | once for each split-screen view: the mod's two eyes |
| The gun's rows are filled | `01034B90` (thiscall, no arguments) | each row: a plain mesh's slot (+1Ch, number +2Ch), a zoom mesh's (+24h, +2Eh); passed over when filled |
| A mesh is looked up by name | `004CA210` | **a slot filled already is emptied first** (`004CA21B`), then filled |
| The renderer is told of it | `0173C100` | takes its lock, then reads `[mesh+0Ch]`: the crash |

**The evidence.** In both dumps a second thread stands in the same call, waiting for the renderer's lock: the same gun (`DD0F6630`, `DD0DDB50`), the same slot
(`ECED8D24`, `ED04F2A4`) and the same name as the crashed one. The crashed thread's stack shows its own lookup had found the mesh (`004C7B26`, the call made only then, lies
above the arguments of that lookup). That each thread is one eye's is a deduction: both come from the renderer's jobs.

**What it corrects:** #137 put this crash down to the game's physics, with `+11B778E`. That one is the physics'; this one is the renderer's, its caller's string
"clientSoldierEntity/weapon1pZoom".

**Why it's rare:** each gun is filled once, on its first draw. The kit sweep, on till 2026-12-27 16:30, drew every item of the kit within seconds of a spawn; both crashes came then.

**The fix:** `src/gunmeshlock.h`, together mode: `01034B90` one thread at a time. The second finds the slots filled and passes over them. `bf3vr.log` counts how often a
second thread came ("Gun meshes: two threads came ..."). The campaign draws two eyes the same way, so it may have the same crash; it isn't changed here.

**Can the new lock and the renderer's own hold each other up?** Not on any path of direct calls. The renderer's (`0046FF80` takes it, `0046FF90` lets it go) is taken and let go inside
the fill (`017398C0`, `0173C100`), and none of the five functions that lead to the fill takes one (`0103A100`, `010461E0`, `01050430`, `01025730`, `01050C90`). The last two are called through tables,
and who calls those wasn't followed. **Not seen in the game yet:** the fix rests on the dumps, the code and the model test.

## Beside it: `vu.exe+134E5F2` (the client, 2026-12-28 00:43)

Not the same, and not explained. `0174E5B0` goes over a material's textures to ask for those still missing (`[texture+98h]` 0) and found an empty entry in the
list. The mesh was a rigid one in the world ("rigidMeshEntity", from `017AC2F0`), no gun in the hands. No other thread was in that code. Seen once.

## Two eyes' jobs side by side prove nothing alone: `vu.exe+318721` (the client, 2026-12-24 00:13)

The crash while a mortar was set up ([server-grenade.md](server-grenade.md)): another thread stands in the same calls there too. But the two eyes' jobs take the same
steps every frame, and nothing was found in that function that one writes and the other reads. Not explained.

## The server's heap: `vu.exe+18F52`, seven times from 2026-12-02 to 12-20 (#156, #139)

All seven are one fault, and not a race as far as the dumps show (no other thread in the allocator):

- `00418EB0` links a free block into the list for its size. The size handed in was under 8: the walk before it (`00421EB4`) had met a free block whose size word was 0.
  List 0 has no head, so the link is written through null.
- The damaged block lay between `EF894D38` and `EF8A3FB8` every time, in seven runs on different days (`92f56b48`'s at `EF8999B8` too). So it's likely one and the same early thing that
  is written to, with zeros, after it was given back.
- Seen while a block of 0x230 bytes was asked for from `+957A1` (5 times) or of 0x550 from `+86D53` (twice): who asks, not who did the damage.

Next, if it comes again: a server run with a watch on that stretch of the heap. None since 2026-12-20 18:04 at this address.

The client's freeze at `+18F26` (#156) is in the same function, but its blocks were whole: nothing ties the two together beyond the place.
