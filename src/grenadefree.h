#pragma once

// Which hand may take a grenade in together mode (the owner, 2026-12-21: "either hand can take and throw a grenade ... throwable while another
// item is held, as long as that item leaves a true free hand: a gun held one-handed, the knife, or a gadget with a free hand. A gadget that takes
// both hands does not qualify (the defibrillator)"). BF4-VR's rule (src/weapon/grenade_hands.hpp: either_hand, the gun hand free; off_holds_gun,
// the off hand on the handguard takes nothing), made general: a hand takes a grenade only when it holds nothing at all, by hands.cpp's own
// per-hand record of what each hand carries (qte::Carry: the gun's pistol grip or front, the handguard, the launcher's front, the pistol, the
// pistol's second hand, an item, the charging handle, a prompt's use ...), the one hands.cpp keeps for "one owner per squeeze".
//
// The one thing hands.cpp's record missed was the hand of an item held in both hands: the defibrillator's left paddle (g_itemHand is 1 for it,
// g_itemBoth says both). ItemHolds is what it asks now. Engine-free, header only; tools/grenadefreetest.cpp prints the whole table (every
// itemrows row has a decision) and docs/research/grenade-free-hands.md has it in words.

#include "itemrows.h"
#include "qte.h"

namespace grenadefree {

// The hand an item drawn in the VR hands is in, as hands.cpp's HangStep sets g_itemAtSide and g_itemAtBoth from its row: the left alone
// (itemrows::OneHand 0: the T-UGS), else the right (the right alone, or both: the right's part is its frame); both when each hand holds a part.
// A row with no hands table (the knife, the M67) is held in knifeSide's hand (the knife: the right, or the left that drew it).
inline int ItemSide(const itemrows::Row* row, bool& both, int knifeSide = 1) {
    both = false;
    if (!row)
        return -1;
    if (!row->hands)
        return knifeSide == 0 ? 0 : 1;
    both = itemrows::BothHands(row->hands);
    return itemrows::OneHand(row->hands) == 0 ? 0 : 1;
}

// Whether the item drawn in the VR hands (hands.cpp's g_itemHand, -1 none; g_itemBoth) is in this hand.
inline bool ItemHolds(int itemHand, bool both, int side) {
    return itemHand >= 0 && (itemHand == side || both);
}

// The hand may take a grenade at the chest: it holds nothing at all (qte::Empty: none of the gun's own holds, nothing carried).
inline bool MayTake(const qte::Carry& c) {
    return qte::Empty(c);
}

}  // namespace grenadefree
