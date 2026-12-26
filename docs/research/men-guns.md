# Whole guns in other men's hands

Read from the game's own files on 2026-12-23 (its animations, its skeletons, its meshes, its levels). The cure is `src/menguns.h` (weapon.txt `wholeguns`, on without a line), its
table `src/mengunrows.h`, its test `tools/mengunstest.cpp`. Not yet filmed in the running game.

## What was seen

Comrades, an M1014 in an enemy's hands: no fore-end, a bare barrel, a grey piece in the air some 15 cm under it, a shell by his thumb. The same in both eyes.

## Why: the game's own fault, in the flat game too

A gun's loose pieces are bones of a skeleton every gun shares (`Wep_Root` the frame; `Wep_Extra1`, `Wep_Trigger`, `Wep_Slide`, `Wep_Mag`, `Wep_Mag_Ammo`, `Wep_Physic1` to `3`,
`Wep_Belt1` to `5`, `Wep_Bipod1` to `3`, `Wep_Extra2`, `3`). What a man does with the gun (walks, aims, fires, dies) is a clip that says nothing of them. Two lists in
`s_basicassets`, asked by the gun's number (`SpecificWeapon`), say where they stand:

- `AI_WeaponAssemblerChooser`: a pose of its own for 37 guns, and the **M4A1's** for every other.
- `AI_WeaponPoseChooser`: `WeaponPose_M16A4` for all but the RPG-7, the M240B, the PKP and the AK-74M.

The guns with no entry have their pieces where an M4A1's or an M16A4's belong. The M1014 worked out so is the picture to the centimetre: its bolt and handle 15 cm under the barrel
(24 cm from their place), its fore-end 30 cm back, inside the receiver, its shell 8 cm down, by the thumb. The pieces of the .44 measured in the running game on 2026-12-22 (hammer 67 cm,
crane 32, trigger 30, cylinder 29) are the same pose.

The mod has no part in it: it draws other men's guns as the game sends them.

## Which guns, by the levels

Centimetres each piece is off its place, in the M4A1's pose / in the M16A4's. In the hands of the men named (the levels' own soldiers; most also lie about as pickups, whole).

**No pose of their own: in pieces whenever a man holds one.**

| Gun | Off its place | Who, where |
|---|---|---|
| M1014 | bolt 24, trigger 9, fore-end 30, shell 8 | the shotgun men of Comrades and The Great Destroyer; a marine of Semper Fidelis |
| M249 | cover 23, charging handle 10, box 5, carrying handle 23, belt 27 / 15 to 40, bipod about 10 | the squad's machine gunner: Operation Swordbreaker, Uprising, Operation Guillotine, Thunder Run, Fear No Evil |
| Type 88 | cover 23, trigger 5, handle 5, box 5, belt 25 / 17 to 39, bipod about 14 | the machine gunners of The Great Destroyer and of Kaffarov |
| SCAR-H | bolt 18, magazine 3 | the guards at Kaffarov's; a marine of Operation Guillotine |
| M9 | slide 27, trigger 28, magazine 41, hammer 42 | the squad's and the crews' pistol wherever one is drawn; a man with nothing else (Semper Fidelis, The Great Destroyer) |
| MP-443 | slide 27, trigger 28, magazine 40, hammer 43 | the Russians of Comrades and Kaffarov, Dima |
| Glock 18 | slide 27, trigger 29, magazine 42 | an enemy of Operation Guillotine; Montes (Semper Fidelis, The Great Destroyer) |
| SMAW | its tube 31 from its front end (it hangs from the trigger's bone), 9 | the marines of Uprising, Fear No Evil and Rock and a Hard Place |
| AT4 | lever 15, safety 23, front grip 9 | Operation Swordbreaker's level has it; no man of its lists seen to carry it |
| M320 | 19, 7, 25 | in the levels' lists; no man seen to hold it alone |
| M26 | 7, 15 to 30 | likewise |
| Stinger | 13 to 43 | Rock and a Hard Place; likewise |
| .44 Magnum | 29 to 67 | Solomon; `src/revolver.h`, not here |

**With a pose of their own, one piece on no place at all in it.**

| Gun | What | Who, where |
|---|---|---|
| M82A3 | its barrel, 99 cm: on top of the receiver | Dima's sniper man at Kaffarov's |
| SV-98 | a small piece at its front, 52 cm | the snipers at Kaffarov's |

**Whole in ordinary play** (a pose of their own, every piece at home): A-91, AEK-971, AK-74M, AKS-74u, AN-94, AS Val, DAO-12, F2000, G36C, G3A3, KH2002, M16A4, M240B, M27 IAR, M39 EMR,
M40A5, M416, M4A1, M60E4, PDW-R, Mk 11, M98B, MP7, P90, PKP, PP-2000, 870 MCS, RPG-7, RPK-74M, Saiga 12K, SG553, SVD, UMP-45, USAS-12. (The spare magazine of the AEK-971 and the AN-94 stands in
the one in the gun there, unseen; in the player's hands it is parked a metre away.)

But 356 of the scripted scenes' clips that say where a gun's pieces are say `WeaponPose_M16A4`'s places (another 23 the M16A4's own), whatever gun the man has. A gun other than an M16A4 or an M4A1 held in such a scene
is in pieces there too (an M416 or an M27 by 2 to 5 cm: its magazine and rounds): every one of the guns above is in the table for that. 21 of Montes' clips have the M249's own.

Not read: 322 + 32 + 28 clips in packings this reader doesn't know (so "no clip has a man change his magazine with the magazine moving" holds for those read only).

## The cure

`menguns::Judge`, for a draw known by its numbers and both its buffers' sizes: each piece's place on the gun's own frame, against its own place, the M4A1's and the M16A4's. There: put on its own
place, in every pass (colour, depth, shadow) and both eyes, from the same upload. At home, or anywhere else: as the game sends it. Seven guns have draws of more than six bones (M249, Type 88,
PKP, M240B, M60E4, AN-94, Stinger); the mod keeps an upload's first six only, all of them while such a gun is about, so the first picture of one is still as sent.

The home places are each gun's in the pose its own men have (where it has one), else in the player's `IdlePose`; those of 30-odd guns were checked against what the running game had shown of the player's.

`mengunrows.h` is written by a script from: the meshes' sections (index count, start, buffers' sizes, palette; every detail), the skeleton's rest, and those poses.

Through a magnified sight (the scope's own picture, whose uploads the mod else lets pass) the same, its bones kept while a gun in pieces is about in the eyes' pictures.

A magazine that is a mesh of its own (the M1014's shell too), or a bipod, has no frame in its draws: it goes by the same gun's other draws of that picture or the one before. Where those draws'
pieces stand at the same places in both rifles' poses (a far machine gun's), the bipod's own turn and place say which of the two it is. Of the M82A3 and the SV-98 in their own pose the one piece alone is at
nothing: every other one is at home and stays as sent (the SV-98's bipod stands 11 cm from nothing, so near that it was once taken for a loose one).

A gun that's whole costs its bones' few products and no question to the device (`DoneWith`), unless one of its kind was in pieces within the last second.
The player's own is told by the arms' space's origin, and as far from it as a scene ever takes him by the first person's stencil. A gun on the ground isn't told apart: it is changed only if its pieces stand where
another gun's belong, as in the man's hands.

Left out: the bipods, foregrips and launchers several guns share (one mesh, another place on each gun: the draw doesn't say which), a few far details whose numbers two guns share (the M416's and the M27's from LOD 2, the smallest
magazines of the MP7, Saiga 12K, PDW-R and PP-2000: all guns with a pose of their own), and draws by DrawIndexedInstanced (no gun was ever seen drawn so).
