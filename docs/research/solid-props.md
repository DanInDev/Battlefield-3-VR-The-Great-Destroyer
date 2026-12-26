# What a level draws and its physics doesn't know, and which of it stops a hand

2026-12-23. Read out of the game's own files for all twelve levels of the campaign (each level's groups of meshes, its things of their own, its broken things'
parts), and out of bf3_mem.exe for where the running game keeps them. The code: src/solidprops.h (the shapes, the walk), src/solidpropsdata.h (sizes by a mesh's
name; no places), src/solidpropsrun.h (beside the game's rays). The word: weapon.txt "solidprops 0/1 [log]", 1 without a line.

## Why a ray passes them

Three kinds of things are drawn and have no physics shape at all, neither the detail one (bullets') nor the coarse one (people's):

1. Members of a level's StaticModelGroup whose row says so (no part in the group's Havok asset). 9,613 of them in the twelve levels, and about 1,200 things placed on their own.
   No mesh's name is both with and without a shape anywhere: the name alone tells.
2. Mesh proxies: drawn copies. 5,247 placed; nearly all wires, plants, decals and scenery.
3. The parts a broken thing leaves lying (a DebrisCluster's). The game moves them with physics of their own, and takes that away as they come to rest: from then on they're drawn
   and nothing else. Some clusters are placed in a level broken already. **The four things of the first mission's road (a closed crate, an open one, a grey barrel, a broken green
   box) are of this kind** by their sizes: supplyairdrop_02's crates, dieselbarrelpallet_01's barrels. That's inferred from the files; the log's line in the game says which.

A thing whose bullets' shape alone is missing isn't here: the coarse one answers for it already (docs/research/solid-world.md, 8).

## What is done

Each kept mesh has one simple shape, measured on the game's own triangles: a closed box; the faces of an open, bent or broken thing, each side as several flat plates, each as far in
from the box as the mesh is there (24 a part, 60 at most), in the part's own frame or, for one that lies askew in it (343 of them), in the turned box that fits it tightest; a barrel
(round, its radius the middle of its dents, its ends closed or open); a heap's heights on a grid of 5 to 15 cm. Where they are is read from the running level (the client world's lists of
what's where, the debris manager's list of what it draws), 10 m round him, a few chunks a picture, about twice a second all through.

How near that is, over the 883 parts of broken things with a shape, by 400 short rays each from outside at what's drawn (a hand's way in), asked of the mod's own code: stopped within 1 cm
of what's drawn 80 of 100, within 3 cm 93; more than 3 cm before it 2, more than 3 cm late or not at all 5. Of rays past a part through its box, meeting nothing drawn, 3.5 of 100 are
stopped. (The first table, one plate a side: 54, 71, 4, 25 and 5.7.) The airdrop's crates (supplyairdrop_02): 96 to 100 of 100 within 3 cm, but one splintered part (83). 15 parts are under
70: slatted tables, a news stand, chairs, fences, a tyre, a flowerpot.

A ray that begins inside a closed box, a barrel or a heap goes out unhindered (never stuck). A thing that moves has no shape until it has lain still for a quarter of a second, and only
a look says it does: one a quarter of a second or more after it last moved that found it where it was. The broken things near him are looked at by three turns, every other picture: one
of those the last rays went by (the only one: it, each time), one with a part that doesn't lie yet, one of them all. So a part that flies past 39 others is never solid (solidpropstest
D5), one that has come to rest is after 0.33 s at the most (D6), and one gone from under his hand lets go within two pictures (D7); any other gone loses its shape within a second or two,
by how many are round him. Asked: the gun's rays, the hands', those of dropped guns, magazines and casings. Never asked: the soldier's own body, a bullet, the knife's blade, the
laser's dot, where a shot starts, a thrown grenade's own floor (the game's grenade falls through these things, so its drawn copy does too), the look for a roof over him.

## The kinds that stop

Counts are placements; for a broken thing how many clusters of it (or things that break into it) the levels place. Sizes in metres.

### Drawn with the level

| mesh | how many | where | size | shape |
|---|---:|---|---|---|
| cableboxstraight_01 | 410 | Paris 95, Earthq 70, Villa 65, Finale 49, Sniper 44, Bank 34, Earthq2 27, NewYork 19, Jet 7 | 0.04 x 3.84 x 0.09 | its faces |
| debrispile_02_b | 395 | Sniper 124, Earthq 83, Tank 58, Earthq2 47, TankB 45, Bank 19, Paris 11, Finale 6, Villa 2 | 3.32 x 0.25 x 6.20 | heights 22x41, 45% of its floor covered |
| cablebox_01 | 341 | Earthq 84, Earthq2 52, Sniper 49, Villa 48, Finale 37, Paris 35, Bank 17, NewYork 17, Jet 2 | 0.06 x 0.16 x 0.16 | its faces |
| debrispile_02_e | 178 | Earthq 56, Earthq2 30, Bank 24, Paris 18, Sniper 15, TankB 14, Valley 8, Finale 4, NewYork 4, Tank 3, Villa 2 | 1.53 x 0.75 x 3.69 | heights 10x25, 44% of its floor covered |
| fencepost | 164 | Tank 164 | 0.06 x 0.98 x 0.05 | its faces |
| debrispile_02_a | 153 | Sniper 50, Earthq 46, Earthq2 21, Paris 16, Finale 9, Bank 5, Tank 5, Villa 1 | 2.51 x 0.83 x 5.97 | heights 17x40, 55% of its floor covered |
| debrispile_02_h | 121 | Bank 38, Earthq 29, Paris 27, Earthq2 16, Sniper 7, Valley 2, Finale 1, NewYork 1 | 4.39 x 0.15 x 5.24 | heights 29x35, 18% of its floor covered |
| debrispile_02_c | 108 | Sniper 65, Earthq 17, Paris 11, Bank 5, TankB 3, Earthq2 2, Tank 2, Finale 1, NewYork 1, Valley 1 | 4.54 x 0.82 x 5.96 | heights 30x40, 52% of its floor covered |
| debrispile_02_g | 108 | Bank 46, TankB 30, Sniper 15, Finale 6, NewYork 6, Earthq2 5 | 8.55 x 0.19 x 7.04 | heights 57x47, 27% of its floor covered |
| scaleablelist_01 | 61 | Paris 61 | 2.00 x 0.10 x 0.23 | box |
| electricwire_02_pole | 61 | Tank 61 | 0.10 x 5.66 x 0.10 | box |
| smallrocks_02 | 61 | Earthq 46, Finale 12, Earthq2 3 | 1.12 x 0.11 x 1.29 | heights 19x22, 10% of its floor covered |
| generic_wallbox_01 | 60 | Paris 53, Villa 7 | 0.13 x 0.13 x 0.04 | its faces |
| c4_explosives_01 | 47 | Finale 17, NewYork 17, Paris 12, Sniper 1 | 0.12 x 0.32 x 0.07 | its faces |
| garage_carheightbarrier01 | 30 | Paris 30 | 0.12 x 0.86 x 4.97 | its faces |
| deadperson_01 | 22 | Paris 14, Bank 8 | 1.12 x 0.39 x 2.28 | heights 18x38, 32% of its floor covered |
| smallrocks_01 | 20 | Earthq 13, Finale 7 | 1.21 x 0.27 x 1.00 | heights 20x17, 42% of its floor covered |
| deadperson_03 | 18 | Paris 11, Bank 7 | 1.17 x 0.46 x 1.69 | heights 19x28, 36% of its floor covered |
| debrispile_02_f | 16 | Bank 12, Earthq2 1, Finale 1, NewYork 1, Sniper 1 | 4.54 x 0.16 x 5.96 | heights 30x40, 49% of its floor covered |
| deadperson_04 | 13 | Paris 8, Bank 5 | 0.68 x 0.77 x 1.20 | heights 11x20, 62% of its floor covered |
| deadperson_02 | 12 | Paris 8, Bank 4 | 0.96 x 0.53 x 1.25 | heights 16x21, 51% of its floor covered |
| carpet_01_dirty_rolled | 9 | Bank 3, Earthq 3, Earthq2 3 | 2.83 x 0.21 x 3.93 | heights 28x39, 83% of its floor covered |
| rebarconcrete_01 | 6 | Bank 6 | 0.28 x 1.54 x 1.07 | heights 4x13, 65% of its floor covered |
| bank_noticeboard_02 | 4 | Bank 4 | 0.11 x 1.02 x 1.63 | its faces |
| nukecrate_bomb_01 | 2 | Bank 1, Finale 1 | 0.14 x 0.14 x 0.56 | barrel |
| kitchensink_01 | 2 | Sniper 2 | 0.85 x 0.30 x 0.51 | heights 17x10, 100% of its floor covered |
| brick_01 | 1 | Finale 1 | 0.15 x 0.04 x 0.16 | its faces |
| concretepiece01_nocollision | 1 | Earthq2 1 | 1.33 x 0.28 x 0.98 | heights 17x12, 52% of its floor covered |
| concretepiece02_nocollision | 1 | Earthq2 1 | 1.71 x 0.60 x 1.34 | heights 21x17, 60% of its floor covered |
| concretepiece03_nocollision | 1 | Earthq2 1 | 1.41 x 0.43 x 1.12 | heights 18x14, 42% of its floor covered |
| debrispile_03_v2 | 1 | Bank 1 | 0.71 x 0.25 x 1.31 | heights 9x16, 13% of its floor covered |
| debrispile_03_v5 | 1 | Sniper 1 | 3.17 x 0.59 x 0.80 | heights 40x10, 26% of its floor covered |
| kitchensinkluxury_01 | 1 | Villa 1 | 0.90 x 0.53 x 0.59 | heights 18x12, 84% of its floor covered |
| lav_l | 1 | Earthq 1 | 0.48 x 0.49 x 0.51 | heights 10x10, 70% of its floor covered |

Rubble and rocks: the debrispile_02 family, smallrocks, broken concrete. The rolled carpet, the sinks, the dead soldiers and the burnt LAV lying about have heights too.

### What broken things leave

| mesh | how many | where | parts with a shape |
|---|---:|---|---|
| chairoffice_01 | 270 | Paris 210, Bank 24, Villa 18, TankB 16, Earthq 2 | 3 by their faces |
| woodenboard_01 | 242 | Tank 242 | 3 by their faces |
| computer_02 | 210 | Paris 210 | 2 by their faces |
| cafechair_02_debre | 145 | Paris 76, Sniper 40, Villa 29 | 4 by their faces |
| flowerpot | 140 | Earthq 53, Bank 41, TankB 24, Earthq2 20, Sniper 2 | 6 by their faces |
| cardboardbox_01_notext | 131 | Earthq 117, Tank 8, Sniper 6 | 7 by their faces |
| civiliancar_04 | 120 | Sniper 30, Bank 23, Earthq 22, Earthq2 18, Valley 13, Tank 9, Paris 4, Finale 1 | 3 by their faces, 2 none (small bits, bent ones) |
| civiliancar_02 | 116 | Bank 68, Paris 18, Finale 17, Sniper 10, Tank 2, Jet 1 | 5 by their faces, 3 none (small bits, bent ones) |
| cafetable_01 | 114 | Paris 77, Bank 28, Sniper 9 | 3 by their faces |
| electric_box | 67 | Paris 35, Sniper 13, Villa 12, Finale 4, NewYork 3 | 2 by their faces |
| flowerpot_m_01 | 65 | Paris 30, Villa 29, Bank 4, Sniper 2 | 4 by their faces |
| oilbarrel_01 | 57 | Valley 18, Bank 16, Villa 10, Sniper 9, Finale 4 | 2 round |
| cardboardbox_01 | 53 | Paris 31, Sniper 22 | 7 by their faces |
| footbridge_01_bigplate | 52 | Earthq 52 | 1 by their faces |
| civiliancase_01 | 46 | Finale 21, NewYork 21, Earthq 4 | 2 by their faces |
| flowerpot_s_01 | 43 | Paris 26, Villa 8, Sniper 5, Bank 4 | 1 none (small bits, bent ones), 3 by their faces |
| officedivider_01 | 36 | TankB 36 | 1 by their faces |
| subwaytrain_01_doorcluster1 | 36 | Paris 36 | 2 by their faces |
| subwaytrain_01_doorcluster4 | 36 | Paris 36 | 2 by their faces |
| subwaytrain_01_add | 32 | Finale 16, NewYork 16 | 1 closed |
| flowerpot_s_02 | 31 | Paris 23, Sniper 4, Villa 3, Bank 1 | 4 by their faces |
| bank_pillar | 21 | Bank 11, Paris 10 | 7 by their faces |
| ammobox_01 | 17 | Villa 11, Tank 5, Paris 1 | 5 by their faces |
| securitycamera_01_rotate | 17 | Bank 17 | 3 by their faces |
| fueltank_01_debriscluster | 16 | Jet 10, Tank 5, Villa 1 | 4 by their faces, 5 none (small bits, bent ones), 2 closed |
| gasstation_01 | 16 | Bank 8, Tank 8 | 1 by their faces |
| gasstation_01b | 16 | Bank 8, Tank 8 | 6 by their faces |
| streetlight_05 | 16 | Earthq 16 | 2 by their faces |
| deliverytruck_flatbed | 16 | Sniper 10, Villa 5, Tank 1 | 2 by their faces |
| garagepillarcluster01 | 15 | Paris 15 | 4 by their faces, 1 none (small bits, bent ones) |
| flowerstand_01_debris | 13 | Earthq 9, Earthq2 3, Sniper 1 | 6 by their faces |
| cafetablesquare_02 | 12 | Sniper 6, Finale 3, NewYork 3 | 4 by their faces |
| subwaytrain_01_doorcluster3 | 12 | Paris 12 | 3 by their faces |
| citybus_03_door_02 | 11 | Earthq 9, Earthq2 2 | 1 by their faces, 1 none (small bits, bent ones) |
| citybus_03_door_03 | 11 | Earthq 9, Earthq2 2 | 1 by their faces, 1 none (small bits, bent ones) |
| citybus_03_door_04 | 11 | Earthq 9, Earthq2 2 | 1 by their faces, 1 none (small bits, bent ones) |
| citybus_03_leftlamp_01 | 11 | Earthq 9, Earthq2 2 | 2 by their faces |
| citybus_03_rightlamp_01 | 11 | Earthq 9, Earthq2 2 | 2 by their faces |
| loadingpallet_01 | 10 | Earthq 8, Finale 1, NewYork 1 | 6 by their faces |
| storesigns_medium_01_cl | 10 | Earthq 10 | 13 by their faces |
| dieselbarrelpallet_01 | 8 | Valley 8 | 4 by their faces, 1 round, 1 closed |
| sign_followdirection_01 | 8 | Sniper 8 | 2 by their faces |
| recyclingdumpster_01_base_destroyed | 7 | Paris 5, Finale 1, NewYork 1 | 1 by their faces |
| fireextinguisher_01_destroyed | 6 | Finale 3, NewYork 3 | 1 round, 1 by their faces |
| storesign_13_01 | 6 | Paris 6 | 3 by their faces |
| plankpile_01 | 6 | Sniper 6 | 8 by their faces |
| subwaytrain_01_doorcluster2 | 6 | Paris 6 | 2 by their faces |
| cementpillar | 5 | Paris 5 | 7 by their faces |
| worklight_01 | 5 | Sniper 3, TankB 2 | 2 by their faces, 2 none (small bits, bent ones) |
| metrosign_51 | 4 | Paris 4 | 3 by their faces |
| recyclingdumpster_01_lid_destroyed | 4 | Paris 4 | 1 by their faces |
| signalsubway_01 | 4 | Finale 2, NewYork 2 | 2 by their faces, 2 none (small bits, bent ones) |
| storesign_12_01 | 4 | Paris 4 | 2 by their faces |
| securitycamera_01 | 4 | Finale 2, NewYork 2 | 3 by their faces |
| warehousedoor02 | 3 | Sniper 3 | 8 by their faces |
| container_04_debris | 3 | Valley 3 | 5 by their faces |
| fenceparc_01_02 | 3 | Paris 3 | 3 by their faces |
| metrosignsortie_cluser | 3 | Paris 3 | 4 by their faces |
| floodlight_small_01 | 3 | Earthq 3 | 7 by their faces, 2 none (small bits, bent ones) |
| propanetube_01 | 3 | Bank 3 | 2 by their faces |
| signframe_01_l | 3 | TankB 3 | 1 by their faces, 1 none (small bits, bent ones) |
| concretewall_01cluster | 2 | Earthq 2 | 4 by their faces |
| cafefurniture_01_01 | 2 | Sniper 2 | 6 by their faces |
| newspaperstand_01_debris | 2 | Finale 2 | 15 by their faces |
| streetlight_01 | 2 | Bank 1, Paris 1 | 2 by their faces, 3 round |
| urn_01 | 2 | Earthq2 2 | 6 by their faces |
| vehicledebris_01 | 1 | Bank 1 | 15 by their faces |
| sewercanalfence_01 | 1 | Bank 1 | 1 by their faces |
| cafetable_02 | 1 | Paris 1 | 5 by their faces |
| concretewall_01s | 1 | Earthq 1 | 10 by their faces |
| signframe_01_m | 1 | TankB 1 | 1 by their faces, 1 none (small bits, bent ones) |
| lightpost_01 | 1 | Sniper 1 | 3 by their faces |
| subwayrecyclebin | 1 | Paris 1 | 6 by their faces |
| janitorcart_01 | 1 | Bank 1 | 3 by their faces |
| redirectsigncluster_01 | 1 | Tank 1 | 1 by their faces, 1 none (small bits, bent ones) |
| trashcansmall_02 | 1 | Paris 1 | 5 by their faces |
| hoteldebriscluster01 | 1 | Earthq 1 | 1 none (small bits, bent ones), 4 by their faces |
| ind_servicebuilding_01a | 0 |  | 5 by their faces |
| vehicleshed_01 | 0 |  | 8 by their faces |
| concrete_m_01 | 0 |  | 14 by their faces |
| bookshelf | 0 |  | 4 by their faces |
| highwaysign | 0 |  | 8 by their faces |
| tickethall_roof | 0 |  | 5 by their faces |
| watchtower_01_debris | 0 |  | 32 by their faces |
| backdrop_sign_cartech | 0 |  | 3 by their faces |
| backdrop_sign | 0 |  | 3 by their faces |
| backdrop_sign_star | 0 |  | 3 by their faces |
| backdrop_sign_thin_01 | 0 |  | 3 by their faces |
| backdrop_sign_thin_02 | 0 |  | 3 by their faces |
| door | 0 |  | 6 by their faces |
| bordersign_01 | 0 |  | 3 by their faces |
| computer_01 | 0 |  | 3 by their faces |
| concretebarrier_01 | 0 |  | 6 by their faces |
| container_02_leftdoor | 0 |  | 3 by their faces |
| container_04_destructable_doorl | 0 |  | 1 by their faces |
| container_04_destructable_doorr | 0 |  | 1 by their faces |
| copymachine_01 | 0 |  | 1 by their faces |
| drop_platform_kit_0101 | 0 |  | 13 by their faces |
| drop_platform_kit_0102 | 0 |  | 15 by their faces |
| exercisebike_01 | 0 |  | 4 by their faces |
| fencemetalbarbwire_02 | 0 |  | 1 by their faces, 1 none (small bits, bent ones) |
| cluster_fenceparis_01_128 | 0 |  | 3 none (small bits, bent ones), 2 by their faces |
| flowerpot_s_03 | 0 |  | 4 by their faces |
| lumberpile_01_debris | 0 |  | 11 by their faces |
| mailbox_02 | 0 |  | 5 by their faces, 1 closed |
| mannequin_02 | 0 |  | 5 by their faces, 1 none (small bits, bent ones) |
| metalsheetfence_011 | 0 |  | 3 by their faces |
| metalsheetfence_013 | 0 |  | 2 by their faces |
| officedesk_01 | 0 |  | 8 by their faces, 1 closed |
| parlamentfence_02 | 0 |  | 1 none (small bits, bent ones), 1 by their faces |
| phonebooth_02 | 0 |  | 5 by their faces |
| postbox_02 | 0 |  | 2 by their faces |
| recyclingcontainer_01_liddamaged | 0 |  | 1 by their faces |
| roadbillboard_01cluster | 0 |  | 6 by their faces |
| sandbagss | 0 |  | 3 by their faces |
| seatssubwaystation_01 | 0 |  | 1 closed, 3 by their faces |
| signalsubway_02 | 0 |  | 4 by their faces |
| sign_5mph_01 | 0 |  | 2 by their faces |
| sign_arrowside_01 | 0 |  | 2 by their faces |
| sign_arrowup_01 | 0 |  | 2 by their faces |
| sign_height_01 | 0 |  | 2 by their faces |
| sign_narrowroad_01 | 0 |  | 3 by their faces |
| sign_noentry_01 | 0 |  | 2 by their faces |
| sign_slow_01 | 0 |  | 2 by their faces |
| sign_stophand_01 | 0 |  | 2 by their faces |
| sign_thislane_01 | 0 |  | 2 by their faces |
| tableluxury_01 | 0 |  | 4 closed |
| supplypallet_02 | 0 |  | 6 closed, 5 by their faces, 1 none (small bits, bent ones) |
| tire_clu_01 | 0 |  | 2 by their faces |
| tires_02 | 0 |  | 4 by their faces |
| billboard_100x200_01 | 0 |  | 3 by their faces |
| billboard_200x100_01 | 0 |  | 5 by their faces |
| billboard_200x200_01 | 0 |  | 9 by their faces |
| billboard_400x100_01 | 0 |  | 8 by their faces |
| me_storesign_s512_01 | 0 |  | 9 by their faces |
| me_storesign_01 | 0 |  | 4 by their faces |
| me_storesign_02 | 0 |  | 1 none (small bits, bent ones), 2 by their faces |
| me_storesign_03 | 0 |  | 2 none (small bits, bent ones), 3 by their faces |
| sign_wall_256_02cl | 0 |  | 5 by their faces |
| storesign_09 | 0 |  | 3 by their faces |
| storesign_10_01 | 0 |  | 3 by their faces |
| storesign_11_01 | 0 |  | 2 by their faces |
| storesign_03_state1_debriscluster | 0 |  | 2 by their faces |
| storesign_05_state1_debriscluster | 0 |  | 3 by their faces |
| storesignset_02c | 0 |  | 5 by their faces |
| waterpipe_01 | 0 |  | 2 by their faces |
| jerseybarrier | 0 |  | 5 by their faces |
| jerseybarrier_end | 0 |  | 2 by their faces |
| metalbarrier_02_debris | 0 |  | 2 by their faces |
| metalbarrier_03_debris | 0 |  | 2 by their faces |
| metalbarrier_pole_debris | 0 |  | 1 by their faces |
| cafefurniture_02_01 | 0 |  | 7 by their faces |
| cafefurniture_03_01 | 0 |  | 7 by their faces, 1 closed |
| cafefurniture_04_01 | 0 |  | 4 by their faces, 1 closed |
| chairlobby_01 | 0 |  | 2 by their faces |
| modernsofa01debrie | 0 |  | 3 by their faces, 2 none (small bits, bent ones) |
| servicecounter_01 | 0 |  | 3 by their faces, 2 closed |
| storeshelf_02 | 0 |  | 2 by their faces |
| me_neoncafesign_01 | 0 |  | 3 by their faces |
| sandbag_01_01 | 0 |  | 5 by their faces |
| plantlobby01cluster | 0 |  | 2 none (small bits, bent ones), 4 by their faces |
| ammopallet_01 | 0 |  | 16 closed, 9 by their faces |
| benchmodern_01 | 0 |  | 5 by their faces |
| benchold_01_debris | 0 |  | 11 by their faces |
| brickpile_02 | 0 |  | 3 by their faces, 5 closed |
| cafeparasolclosed_01_damaged | 0 |  | 2 by their faces |
| carthand_01 | 0 |  | 6 by their faces |
| cementbagsstack_01 | 0 |  | 4 by their faces |
| concretebricksstack_01 | 0 |  | 7 closed |
| deckchair_01_debris | 0 |  | 6 by their faces, 1 closed |
| guardtower01 | 0 |  | 2 by their faces |
| guardtower02 | 0 |  | 2 by their faces |
| guardtower_roof | 0 |  | 4 by their faces |
| lockerpropane_01 | 0 |  | 2 by their faces |
| me_garagesign_01 | 0 |  | 4 by their faces, 1 closed |
| me_storesignset_01_512x128 | 0 |  | 8 by their faces |
| parisfoodmenusign_01_debriscluster | 0 |  | 2 by their faces |
| parkbench_01 | 0 |  | 9 by their faces, 1 none (small bits, bent ones) |
| parkbench_01_single | 0 |  | 7 by their faces |
| petrolfillingstation_01_debris | 0 |  | 8 by their faces |
| picnictable_01_debris | 0 |  | 2 by their faces, 1 none (small bits, bent ones), 6 closed |
| plantpotlarge01cluster | 0 |  | 5 by their faces |
| playgroundhorse_01 | 0 |  | 3 by their faces |
| razorwire_01 | 0 |  | 6 none (small bits, bent ones), 2 by their faces |
| streetsignmedium_01 | 0 |  | 8 by their faces |
| supplyairdrop_01 | 0 |  | 2 closed, 10 by their faces |
| supplyairdrop_02 | 0 |  | 14 by their faces, 3 closed |
| telephonebooth_02 | 0 |  | 4 by their faces, 1 closed |
| trashbin_01 | 0 |  | 1 round, 2 by their faces |
| woodenboard_01 | 0 |  | 3 by their faces |
| civiliancar_03 | 0 |  | 3 by their faces |
| concretebarrier_02 | 0 |  | 2 by their faces, 1 none (small bits, bent ones) |
| storesign_06_state1_debriscluster | 0 |  | 2 by their faces |

"How many" counts what can break into it; 0: placed only as a cluster by a script or by another thing.

## The kinds that let a hand through

**Plants: a hand goes through leaves and grass** (23 meshes, 2667 placed)

tree_01 710 (Jet); bushtreedry_m_01_nophysics 469 (Tank); bushbig_l_01 304 (Bank/Tank/Valley/Villa); grassgreen_m_01_static 282 (Sniper/Valley/Villa); bush_01_single 239 (Jet); bushdesert_m_02_static 181 (Villa); bush 165 (Bank/TankB/Valley); bush_01_cluster 145 (Jet); treeparkchestnut_m_01_backdrop 46 (Paris); treeparisavenue_l_01_backdrop 42 (Paris); spvalley_deadtree_01 23 (Valley); bush_nocastshadow 19 (Earthq); parisstreetsign_01 17 (Paris); debris_branches_small 11 (Villa); bushfern_m_01 3 (Paris); doubletree 2 (Finale); bushdry_s_02 2 (Tank); grasstussock_s_05_wall 2 (Valley); bushcluster02 1 (Bank); bushcluster03 1 (Bank); bushcluster04 1 (Bank); bushcluster01 1 (Bank); bushdry_s_01 1 (Paris)

**Wires, cables, strings, ropes** (27 meshes, 1829 placed)

backdrop_wires_01 729 (Jet/Tank/Valley); electricwire_01 726 (Bank/Earthq/Earthq2/Finale/Jet/Paris/Sniper/Tank/TankB); cable01 84 (Earthq/Earthq2/Sniper/Tank); electricwire_02_c 78 (Sniper/Villa); powerline_01 40 (Jet); railroadpowerline_01 38 (Paris); cable03 21 (Earthq/Earthq2/Sniper); rebars_line_01 20 (Sniper); electricwire_02_b 19 (Sniper/Villa); electricwire_02_a 15 (Paris/Sniper/Villa); cable02 14 (Earthq/Earthq2/Jet/Sniper); carrier_net_01 12 (Jet); wires 4 (Finale/NewYork/Paris); bombcable_7 3 (Earthq); parachute_string_01 3 (Valley); parachute_string_02 3 (Valley); parachute_string_07 3 (Valley); bombcable_10 2 (Earthq); bombcable_11 2 (Earthq); bombcable_8 2 (Earthq); bombcable_9 2 (Earthq); electricwire_03 2 (Earthq2); powerline_cable 2 (Jet); rebars_cube_01 2 (Sniper); clustercables 1 (Earthq); micliccord_01 1 (Tank); cable 1 (Tank)

**Flat on the ground or a wall, nothing to stop at: decals, litter, papers, carpets, shards, paint** (58 meshes, 3205 placed)

runwaydecal_04_short 1247 (Jet); litter_01 295 (Bank/Earthq/Earthq2/Finale/NewYork/Paris/Sniper/Tank/TankB); litter_01b 211 (Earthq/Earthq2/Finale/NewYork/Paris/Sniper/Tank/TankB/Villa); debrisscattered_02 168 (Bank/Earthq/Finale/Sniper/Tank/TankB/Valley/Villa); paperpilelitternophys_01 128 (Bank); debrisscattered_01 121 (Bank/Finale/NewYork/Sniper/TankB/Valley); brokenglassdecal_01 115 (Paris/Sniper/TankB/Villa); manhole_01 61 (Finale/NewYork); tarmacpatch_01 57 (Bank/Paris); runwaydecal_14 49 (Jet); newspapers_03 48 (Finale/NewYork/Paris); runwaydecal_13 48 (Jet); runwaydecal_04_long 48 (Jet); carpet_01 48 (Paris/Villa); spotlight_decal_sp_paris 48 (Paris); crater_01 46 (Jet); debrisscattered_03 39 (Finale/TankB/Valley/Villa); rainplane_01 36 (Sniper); glassshards_01 32 (Bank/TankB/Valley/Villa); carpet_02 32 (Paris/TankB/Villa); manhole_02 30 (Finale/NewYork); glassshard_01_m 30 (Finale); glassshard_s_01 30 (Finale); runwaydecal_05_short 24 (Jet); newspapers_04 23 (Finale/NewYork/Paris); manhole_03 19 (Finale/NewYork); bank_deposite_rug_01 18 (Bank); asphalt_02_brick 17 (Paris); carpet_01 12 (Bank/Earthq/Earthq2); glassshard_01_l 12 (Finale); decalplane_01 12 (Villa); runwaydecal_05_long 10 (Jet); bank_logo_01 9 (Bank); usa_road_man 9 (Finale/NewYork); newspapers_trashcan_01 9 (Paris/Sniper); napkin_01 8 (Paris); warninglabel_01_model 6 (Jet); newspapers_mp_04 5 (Finale/NewYork/Paris); newspapers_mp_01 5 (Finale/NewYork/Paris/TankB); backdrop_sign_drugstore 4 (Bank/Sniper/TankB); courtphotos_01 3 (Finale/NewYork/Villa); newspapers_mp_03 3 (Finale/NewYork/Paris); darkplane_01 3 (Sniper); cloudplane_01 3 (Villa); timetable1 2 (Bank); timetable2 2 (Bank); ny_road_man_10 2 (Finale/NewYork); ny_road_man_12 2 (Finale/NewYork); ny_manhole 2 (Finale/NewYork); ny_road_man_06 2 (Finale/NewYork); ny_road_man_11 2 (Finale/NewYork); newspapers_05 2 (Finale/NewYork); runwaydecal_02_long 2 (Jet); poolhouse_skylight_shards 2 (Villa); clipboard 1 (Bank); newspapers_mp_05 1 (Paris); puddleplane 1 (Sniper); oceanplane_01 1 (Villa)

**Not a thing at all: light, shadow, smoke, rain, clouds, water** (81 meshes, 1637 placed)

carshadow_01 334 (Bank/Earthq/Earthq2/Finale/NewYork/Paris/Sniper/Valley); office_ceilinglights_01 222 (Paris); shipwake 143 (Jet); sp_jet_waves_01 77 (Jet); luxurycar_01_nytaxi_addons_lights 76 (Finale); subwaytrain_01_outsidelamp 61 (Bank/Earthq2/Finale/NewYork/TankB); lightcone_02_blue 55 (Bank); subwaytrain_sign_07 44 (Finale/NewYork); sp_jet_backdropgodray_01 38 (Jet/Sniper); mp007_waterwash_02 36 (Valley); sp_jet_backdropclouds_02 35 (Jet/Villa); desertsand_spary2 35 (Tank); luxurycar_cop_01_addonsirens 33 (Finale/Paris); sp_jet_backdropclouds_04 28 (Jet/Villa); sp_jet_backdropclouds_03 27 (Jet/Villa); luxurycar_01_nytaxi_addons_projected_lights 24 (Finale); subwaytrain_sign_05 24 (Finale/NewYork); desertsand_spary 24 (Tank); office_ceilinglights_bank 22 (Bank/TankB); ny_props_trafficlight_redlightaddon 22 (Finale); cloudlayer 21 (Jet); lightcone_01 17 (Earthq2); lobbygate01_shad 17 (Paris); highaltclouds 15 (Jet); bbox_08_no_e 14 (Bank/Earthq/Earthq2/TankB); officewindowlightshaft_01 13 (Finale/Paris/Sniper); subwaytrain_sign_06 12 (Finale/NewYork); sp_jet_backdropclouds_01 12 (Jet/Villa); e_dimmer 11 (Earthq/Earthq2); subwaytrain_sign_04 10 (Finale/NewYork); trash_light 9 (Tank/Valley); subwaytrain_sign_03 8 (Finale/NewYork); sewer_drip_01 8 (Sniper); lightcone_bank_01 7 (Bank); interior_light 7 (Jet); lightcone_02 7 (TankB); stairlightshaft_01 6 (Paris); cloud_moving 6 (Valley); lightcone_f_01 5 (Earthq/Earthq2); smokepillar_01 5 (Jet); subwaytrain_sign_02 4 (Finale/NewYork); officewindowlightshaft_02 4 (Paris); lowcloud_01 4 (Sniper); stream 3 (Earthq/Earthq2); m224_flare 2 (Bank); shadowcaster_01 2 (Earthq); background_smoke 2 (Earthq); rat_model 2 (Earthq2); water_01 2 (Finale); ir_lightbox 2 (Finale/NewYork); subwaytrain_ladder_01 2 (Finale/NewYork); subwaytrain_sign_01 2 (Finale/NewYork); cloud_2 2 (Jet); sp_jet_waves_distance_01 2 (Jet); iflos_lights 2 (Jet); stockexchange_01_darkener_01 2 (Paris); terrainparisrail_01 2 (Paris); vistasmokefire_01 2 (Tank); poolhouse_caustics_01 2 (Villa); laserbeam 1 (Bank); lightcone_bank_01_elevatorshaft 1 (Bank); signadgiganticnophys_01_noshadow 1 (Earthq); crowd_billboard_01_chase_01 1 (Finale); crowd_billboard_01_chase_02 1 (Finale); crowd_billboard_01_chase_03 1 (Finale); crowd_billboard_01_endfight 1 (Finale); sp_finale_terrain_01 1 (Finale); familywagon_night_lamps 1 (Finale); civiliancar_suv_light 1 (Finale); cloud_3 1 (Jet); office_ceilinglights_01_combined 1 (Paris); terrain_02 1 (Sniper); terrain_04 1 (Sniper); terrain_03 1 (Sniper); terrain_01 1 (Sniper); sptank_backdropsmokepillars 1 (Tank); mp_019_smokepillar01 1 (Tank); emissiveplane 1 (TankB); poolwater_cutscene02 1 (Villa); haloterrain_01 1 (Villa); oceanplane_02 1 (Villa)

**Cloth: curtains, flags, clothes lines, parachutes, tents** (20 meshes, 556 placed)

clothlines_01 277 (Bank/Earthq/Earthq2/Sniper); flagbanner_01 80 (Earthq/Paris/Sniper/TankB); backdrop_flags 71 (Tank); parachute_ground 26 (Valley); military_tent 19 (Jet); windowcurtain01 16 (Earthq/Sniper); clothlines_01 15 (Earthq/Earthq2); windowcurtain01_holder 13 (Earthq); flag_01_france 7 (Paris); ir_windowsshades 5 (Finale/NewYork); tablecloth_01 5 (Paris); hugeclothad_01 5 (TankB); spbank_bank_flag_large 4 (Bank); longcurtain_01 3 (Earthq2); plr_flag_01_hanging 3 (Sniper/TankB); clothmarquishuge 3 (Sniper); flag_01_germany 1 (Jet); flag_01_spain 1 (Jet); flag_01_sweden 1 (Jet); flag_01_uk 1 (Jet)

**Scenery far off, or the outside of a building seen from another: nobody gets there** (150 meshes, 1536 placed)

luxurycar_01_nytaxi_backdrop 246 (Finale); windowsroof_01 109 (Paris); civiliancar_04_backdrop 93 (Bank/Earthq/Earthq2/Paris/Tank); backdrop_deserttrash 87 (Tank/Valley); f18_folded 57 (Jet); highway_lamppostbd 56 (Sniper/Tank); supportship 32 (Jet); tallbuilding_02 29 (Earthq/Earthq2/Paris); facadebackdrop_01 29 (Paris); spsniper_citylights_01 27 (Sniper); tallbuilding_03 24 (Earthq/Earthq2/Paris); subcluster_18 22 (Finale/Tank); destroyer 21 (Jet); backdrop_storagehouse 21 (Tank); backdrop_plankpile_01 21 (Tank); earthquakehouse_01 20 (Bank/TankB); platform 19 (Finale); frameroof_01 19 (Paris); warehouse01_frame_01 18 (Sniper/TankB); backdrop_fence_white_group 18 (Tank); mp_003_vista01 17 (Bank/Tank); backdropteheran_01 17 (Bank/TankB); warehouse01_win_02 15 (Finale); sp008_vista_01 15 (Sniper); spsniper_citylights_02 14 (Sniper); subcluster_warehouse_03 14 (Tank); sub 13 (Jet); supplyship 13 (Jet); sp008_vista_02 13 (Sniper); backdrop_barrack 13 (Tank); skyscraper_04 12 (Paris); backdrop_dirtmound1 12 (Tank); manhattanbackdrop_02 11 (Finale); subcluster_warehouse_04 11 (Tank); backdrop_dirtmounds 11 (Tank); manhattanbackdrop_01 10 (Finale); warehouse01_win_01 9 (Finale); subcluster_16 9 (Finale/Tank); tallbuilding_04 9 (Paris); backdropteheran_02 8 (Bank); backdrop_shed 8 (Tank/Valley); backdrop_gate 8 (Tank); mp_003_vista_front 7 (Bank/Tank); gen_bld_01 7 (Finale); warehousebd 7 (Finale); backdropteheran_03 6 (Bank/Tank); gen_bld_04 6 (Finale); antiairmissile_01 6 (Jet); skyguard_01 6 (Jet); quakehouses_g_5_distant 6 (Sniper); subcluster_warehouse_02 6 (Tank); backdrop_plankpile_02 6 (Tank); roof 5 (Finale); gen_bld_02 5 (Finale); gen_scyscraper_01 5 (Finale); skyscraper_02 5 (Paris); skyscraper_05 5 (Paris); bg_house_02 5 (Paris); skyscraper_03 5 (Paris); backdrop_oilsilo 5 (Tank); lamppostairport 5 (Tank); subcluster_large_24 5 (Tank); backdrop_fueltank 5 (Tank); eqhouse_02 5 (TankB); bg_house_01 4 (Bank); paramountbld 4 (Finale); subcluster_warehouse_01 4 (Tank); b1_lancer 4 (Tank); backdrop_woodpile 4 (Tank); sp_bank_road_hill_01 3 (Bank); miladtower_01 3 (Bank/Sniper/Tank); hotelstaticdebris01 3 (Earthq); garagepipes_roof 3 (Earthq/Earthq2); largebuilding_details 3 (Earthq/Earthq2); largebuilding_details_02 3 (Earthq/Earthq2); gen_skyscraper_04 3 (Finale); warehousebd3 3 (Finale); quakehouses_g_9_distant 3 (Sniper); backdrop_dirtmound7 3 (Tank); backdrop_silo 3 (Tank); backdrop_dirtmound3 3 (Tank); backdrop_gate_low 3 (Tank); subcluster_construction_01 3 (Tank); backdrop_dirtmound5 3 (Tank); bg_mountain_01 3 (Villa); eqhouse 2 (Bank/Sniper); spbank_backdropmatte_01 2 (Bank); hoteltehransign 2 (Bank); largebuilding_details_03 2 (Earthq); me_lineofcars_backdrop 2 (Earthq); newyork_signage_01 2 (Finale); bridgebackdrop_01 2 (Finale); newyorkbackdrop_01 2 (Finale); actorsequity 2 (Finale); bertelsmannbuilding 2 (Finale); crownplaza 2 (Finale); fivets 2 (Finale); fourts 2 (Finale); gen_scyscraper_02 2 (Finale); jvc 2 (Finale); lehmanbros 2 (Finale); marriot 2 (Finale); mnm 2 (Finale); morganstanley 2 (Finale); oneap 2 (Finale); onets 2 (Finale); paramounthotel 2 (Finale); ramadarenaissance 2 (Finale); reuters 2 (Finale); seventhavenuebld 2 (Finale); timessquaretower 2 (Finale); worldapparelbld 2 (Finale); wts 2 (Finale); warehousebd2 2 (Finale); subcluster_15 2 (Finale); carrierarea 2 (Jet); gasstation_01 2 (Jet); highaltground 2 (Jet); nimizcarrierisland_01 2 (Jet); eiffeltower_01 2 (Paris); office_01_shell 2 (Paris); office_02_shell 2 (Paris); stockexchange_01_shell 2 (Paris); bridgeparis_skyline_01 2 (Paris); skyscraper_06 2 (Paris); spsniper_backdropmatte_01 2 (Sniper); quakehouses_g_4_distant 2 (Sniper); quakehouses_g_8_distant 2 (Sniper); sp_tank_backdropmatte 2 (Tank); sp_tank_vista01 2 (Tank); sp_tank_backdropmatte_02 2 (Tank); subcluster_warehouse_05 2 (Tank); backdrop_dirtmound2 2 (Tank); sp_valley_backdropmatte_01 2 (Valley); gatehouse_01_fence_01 2 (Villa); backdrop_sign_disco_spfinale 1 (Finale); subcluster_17 1 (Finale); us_carrier_wasp_distant 1 (Jet); nimitzcarrierbackdrop_01 1 (Jet); radardish_01 1 (Jet); skyscraper_08_paris 1 (Paris); office_sluice_01_shell 1 (Paris); gasstation_01 1 (Sniper); backdrop_sign_cartech_big 1 (Sniper); backdrop_sign_star_big 1 (Sniper); subcluster_13 1 (Tank); subcluster_12 1 (Tank); subcluster_14 1 (Tank); subcluster_large_07 1 (Tank); backdropyacht_01_reflection 1 (Villa)

**Seen from the air alone (the jet, the parachute), merged into one mesh of a street: its box would fill the street** (16 meshes, 80 placed)

carcluster_01 29 (Jet); carcluster_02 22 (Jet); bus_01 16 (Jet); metalbarriercluster4 1 (Bank); metalbarriercluster2 1 (Bank); metalbarriercluster5 1 (Bank); metalbarriercluster 1 (Bank); debrispilecluster4 1 (Bank); debrispileclusterb6 1 (Bank); debrispilecluster3 1 (Bank); debrispileclusterb2 1 (Bank); debrispilecluster2 1 (Bank); debrispileclusterb3 1 (Bank); debrispileclusterb1 1 (Bank); clustercars 1 (Earthq); clustercars2 1 (Earthq)

**Signs and panels hung high or flush on a wall** (6 meshes, 52 placed)

signadgiganticnophys_01 37 (Earthq/Earthq2/Finale); bazaarsign 3 (Earthq/Earthq2); sign_01 3 (Finale); sign_02 3 (Finale); sign_03 3 (Finale); sign_04 3 (Finale)

**Small, on a ceiling or in a duct, out of reach** (7 meshes, 453 placed)

sprinkler_single_01 207 (Bank/Finale/NewYork/Paris/Villa); vent_small_01 126 (Finale/NewYork/Paris/Villa); smoke_detector_01 88 (Bank/Finale/NewYork/Paris/Villa); fan_01 12 (Paris); ventset_fan_02 8 (Sniper/Villa); courtwalllamp_01 6 (Bank); ventset_fan_03 6 (Villa)

**Small things on a table that lie or hang with what is under them (the table stops the hand)** (10 meshes, 71 placed)

wiringbox_01 37 (Paris); wiringbox_02 9 (Paris); knife_01 8 (Paris); bottle 5 (Earthq/Finale); fork_01 4 (Paris); coop_002_laptop 2 (Bank/Paris); detonator_01 2 (Finale/NewYork); toydino 2 (Tank/TankB); caribiner_01 1 (Bank); toydino_sp_sniper 1 (Sniper)

**Low, and more holes than anything** (4 meshes, 518 placed)

garbagepile_01 233 (Bank/Earthq/Earthq2/Finale/Sniper/Tank/TankB); debris 227 (Bank/Tank/Valley); smallrocks_03 52 (Earthq/Earthq2/Finale); floatingtrash_01_sp_finale 6 (Finale)

**Solid, and left out: open frames, rails, stairs and ladders. One box over it would fill the way through; the game has no shape for it either, a hand passes as before** (56 meshes, 955 placed)

railingparisrail_01 183 (Paris); office_glasswall_mount_02 123 (Paris/TankB); busstop_01_brokenwindows 84 (Finale/NewYork/Sniper); metalrd_04 78 (Finale/NewYork); steeloverhang_01 64 (Earthq/Earthq2/TankB); metalrd_01 60 (Finale/NewYork); framearc_01 49 (Paris); tv_set_frame 40 (Sniper); stairsmetal_01 30 (TankB); pillar_lists_01 29 (Paris); frame_01 21 (Paris); damagedfloor 20 (Paris); metalrd_03 17 (Finale/NewYork); metalrd_02 15 (Finale/NewYork); highwayofdeathwrecks_02 12 (Tank); luxurycar_01_driving_wheels 10 (Finale); lobbyfencelongruin_01 10 (Paris); debrispile_03_v6 8 (Finale); lvtp7_static 8 (Tank); me_storeprops_garageframe_01 6 (Earthq2/Sniper); stairmetal_endplate 5 (TankB); gasstation_01b_planks_02 4 (Bank/Tank); gasstation_01b_planks_01 4 (Bank/Tank); gasstation_01b_planks_03 4 (Bank/Tank); gasstation_01b_planks_04 4 (Bank/Tank); luxurycar_01_driving_main 4 (Finale); garagepipes 3 (Earthq/Earthq2); garagepipes_03 3 (Earthq/Earthq2); garagepipes_04 3 (Earthq/Earthq2); waterparisrail_01 3 (Paris); paristunnel_tilesbrokenend_01 3 (Paris); lobbyfence_01 3 (Paris); tunnelparisshell_01 3 (Paris); ceilingdamage 3 (TankB); bank_b_top3_predestructed 2 (Bank/TankB); vaultenlightenenclosure_01 2 (Bank); garagepipes_02 2 (Earthq/Earthq2); crawlpipe_01_addon 2 (Earthq2); platformpillar 2 (Finale); ir_window_jumpthrough 2 (Finale/NewYork); ir_tableupleg 2 (Finale/NewYork); fences 2 (Jet); lobbysluice_railing_01 2 (Paris); lobbysluice_railing_02 2 (Paris); nukejammer_01 2 (Paris); elevator_01 2 (Paris); garageshell01 2 (Paris); garageshell02 2 (Paris); garageshell03 2 (Paris); mall_01_storefront_01_upperlevels 2 (Sniper); mall_01_upper_rails_01 2 (Sniper); debrispile_03_v1 1 (Bank); bank_animladder 1 (Bank); lobbyfencecornerruin_01 1 (Paris); lobbyfenceshortruin_01 1 (Paris); an22interior_01_body 1 (Villa)

**Other: seen one by one, small or out of reach** (5 meshes, 62 placed)

a mesh with no name 56 (Sniper/Tank); a mesh with no name 3 (Tank); a mesh with no name 1 (Bank); a mesh with no name 1 (Paris); a mesh with no name 1 (Villa)

### Broken things whose parts let a hand through

**Its parts are gone as they land** (48)

sidebackwindow_cluster 468, me_facade_cluster_wall_01 445, sidefrontwindow_cluster 408, me_facade_cluster_wall_small_01 232, frontwindow_cluster 198, backwindow_cluster 198, office_hanginglights_01_cluster 48, modernfacade_01_c4_debriscluster 40, parisfacade_04_windowcracked_01_cluster_01 36, modernrailing_01_128_cluster 36, me_storefronts2_windowlarge_01_cluster 18, metalshelf_01_cluster01 16, sidewindow_cluster 11, lamppostbig_01_top_cluster 11, bank_b_cornerfront_window_cluster 11, office_glasswall_01_cluster_01 10, marketroof_02_r_destruction_cluster_01 10, doorwindow_cluster 10, parisfacade_cluster__wall_01_noclusterexplosion 8, me_storefrontcorner_windowsmall_01_cluster 6, me_storefrontcorner_glassdoor_01_cluster02 6, me_storefrontcorner_glassdoor_01_cluster01 6, teheran_facade_02_c90_c8_cluster 3, teheran_facade_02_c90_c7_cluster 3, teheran_facade_02_c90_c6_cluster 3, teheran_facade_02_c90_c5_cluster 3, teheran_facade_02_c90_c4_cluster 3, teheran_facade_02_c90_c3_cluster 3, teheran_facade_02_c90_c2_cluster 3, teheran_facade_02_c90_c1_cluster 3, teheran_facade_02_c90_c0_cluster 3, footbridge_01_cluster 3, door_01_cluster 3, window_01_medium_cluster 2, window_01_high_128_cluster 2, window_01_entrance_256_cluster 2, window_01_entrance_128_cluster 2, poolhouse_skylight_cluster_03 2, poolhouse_skylight_cluster_02 2, poolhouse_skylight_cluster_01 2, parisfacade_cluster_roof_01_noclusterexplosion 2, frontwindow_cluster 2, financeinstitute_02_window_cluster 2, doorframe_01_cluster 2, backwindow_cluster 2, window_01_high_256_cluster 1, me_residential_07_windowcluster 1, ind_servicebuilding_01_clusterb 0

**Glass, cloth, plants, paper or a facade falling** (21)

litter_cluster 228, officeflower_m_03_cluster 130, pot_m_01_cluster 85, subwaytrain_glasswall_01_cluster 44, officeflower_m_01_cluster 43, binders_01_cluster 38, officeflower_m_02_cluster 31, rootedtree_01_debris 24, streetwindow_cluster 20, floatingtrash_01 14, office_glasswall_01_cluster_01b 10, flagpole_01_cluster 9, camonet_cluster_01 9, officestreetwindow_cluster 5, window_01_high_256_cluster_02 1, concretewall_cluster_01 0, brickwall_cluster_01 0, beech1_cluster04 0, beech1_cluster03 0, beech1_cluster02 0, acacia_cluster 0

**Gone in under 10 s** (18)

cafechair_01_cluster 453, me_coffecup_01_cluster 80, metalshelf_01_cluster02 32, desklamp_01_cluster 7, wase_cluster 3, window_01_tiny_cluster 2, porcelain_01 2, me_storesignset_01_512x192_cluster 2, frame_cluster01 2, frame_cluster02 1, supplypallet_01_cluster 0, storesignset_02b_cluster 0, sign_wall_256_cluster 0, me_storesignset_01_512x192_cluster02 0, me_storesign_s1024_01_cluster02 0, me_storesign_s1024_01_cluster01 0, marketroof_02_r_destruction_cluster_02 0, advertpillar_02_state2_debriscluster 0

**The game itself lets its parts through the ground** (9)

windowbreakable_cluster 514, debris_cluster 24, hoteldebriscluster02 11, citybus_03_ruin_cluster 11, hoteldebriscluster03 9, hoteldebris03 3, hoteldebris02 3, hawklauncher_02_debris 1, generic_glass_cluster 0

**Only small bits** (2)

seat_cluster_01 2175, woodentrafficsign_01_cluster 0

## Not done, not certain

- What it costs, on the PC with other programs running (solidpropstest C1, C2; 38 rays a picture among 10,000 things with 2,000 of them, 60 broken crates): 7.4 to 8.2 us a picture with
  76 of them within 10 m of him (8.6 to 8.8 in the middle of all stretches, 16 to 29 for the slowest picture of 100), about 4.5 of it the walk. In the thick of them, 169 round him with
  eight big heaps over one another, 31 to 32 us (36 in the middle, 55 and more for the slowest of 100): over the 10 that were wanted, 0.3 % of a picture at 72 a second. The log's line says
  what it is in the game.
- Stairs, rails, ladders, open frames and the merged heaps of barriers have no shape of theirs in the game and none here: one box would fill the way through them.
- 48 parts of broken things of these kinds still let a hand through: small bits, and ones so bent or so thin that no plates come near them.
- A broken part's drawn faces are followed to the centimetres said above, not to the millimetre: a hand can stop 1 to 3 cm before or behind a dent, and a bent face is felt in steps.
- Things of their own of the class ClientStaticModelEntity are read where the world's lists hold them; whether they hold every one isn't proven (about 1,200 placed, most of
  them scenery; the C4 packs are of these).
- In the 2026-12-10 update all of it is laid out the same: the clusters' draw (0131C8F0 there) is the old one's to the instruction, the drawn things' classes too, the four lists' offsets are
  in its code. Compared in the two images on disk, not read in either running.
