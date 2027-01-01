# Which hand may take a grenade (together mode)

The owner, 2026-12-21: **either hand** can take and throw a grenade, **while another item is held**, as long as that item leaves a **true
free hand**: a gun held one-handed, the knife, or a gadget with a free hand. A gadget that takes both hands does not qualify (the
defibrillator, for example).

## BF4-VR's rule, and this one

BF4-VR (`src/weapon/grenade_hands.hpp`, `grenade_hands::update`): the off hand takes at the belt; the gun hand takes too when the gun is away
(`either_hand`); the off hand on the handguard takes nothing (`off_holds_gun`, #182). Two special cases of one rule.

Here the rule is general (`src/grenadefree.h`, `MayTake`): **a hand takes a grenade only when it holds nothing at all**, by hands.cpp's own
per-hand record of what each hand carries (`qte::Carry`, stored each frame as `g_emptyNow`): the gun's pistol grip or front, the handguard,
the grenade launcher's grip, the pistol or its second hand, a magazine, round or case, the charging handle, a prompt's use, the knife or a
gadget part drawn in that hand. `hands_grenades.inl` sets `grenadehands::Frame::offFree` (the left) and `eitherHand` (the right) from it each
frame. A hand that may not take also claims no grip at the chest, so the right hand at low ready by the right chest keeps the gun's squeeze.

One hole in that record was closed: an item held in both VR hands counted only in the right (`g_itemHand` is 1 for it). The defibrillator's
left paddle now counts in the left too (`grenadefree::ItemHolds`, with `g_itemBoth`).

To throw with the gun hand, let go of the gun (it goes to the sling) or the handguard first: that hand is then free.

## The table (tools/grenadefreetest.cpp prints it; every itemrows row needs its decision there)

| Held | Left may take | Right may take |
| --- | --- | --- |
| nothing (the gun on the sling, or dropped) | yes | yes |
| the rifle one-handed (the right on its pistol grip) | yes | no |
| the rifle two-handed (the left on the handguard or its front, or the launcher's grip) | no | no |
| the rifle in the left hand, or by its handguard alone in the left | no | yes |
| the pistol in the right alone | yes | no |
| the pistol in both hands | no | no |
| mid-reload: a magazine, the charging handle or a prompt's use in the left | no | no |
| the knife (in the right) | yes | no |
| the defibrillator (a paddle in each hand) | no | no |
| the medic bag, the ammo box (the VR right carries it alone) | yes | no |
| the repair tool, the radio beacon, the C4, the SOFLAM, the MAV's and the EOD bot's tablets, the claymore, the M15 mine, the mortar | yes | no |
| the T-UGS (in the left alone) | no | yes |

The pin then: by the other hand (its squeeze within 10 cm, pulled 5 cm; a hand on the gun keeps the gun meanwhile, its squeeze frozen) or by
the teeth (held at the mouth, pulled away), as #54 built it.

## Not covered

- The M224 mortar's carry (`m224hold.h`) is the campaign's; together mode's mortar is an itemrows row of its own (the right hand, 2026-12-24).

## The gun kept in the hand (2027-01-01)

The game must have the M67 as its weapon to throw it, so it no longer draws the gun. Until now the mod then drew it on the sling, though the right hand
still gripped it. Now (`src/gunkept.h`) its kept draw is put at the right controller, as in the moment of a draw from the sling (#131), from the M67 being
the game's weapon until the gun is back. The hand opens to take the pin too, so a short opening keeps the gun; open for 0.8 s it flies to the sling.
It goes with the hand, to the pin as well. It is a picture only: it can't fire until the game has it again.
What the other players see is as before. Not seen in the game yet: headset row 238.
