// Which hand may take a grenade in together mode (src/grenadefree.h, the owner 2026-12-21): a hand takes only when it holds nothing at all, by
// hands.cpp's own per-hand record (qte::Carry), built here as hands.cpp builds it for each thing a player can hold. Prints the whole table (the
// same as docs/research/grenade-free-hands.md) and checks each row against the owner's rule. Each check prints PASS or FAIL; the exit code is the
// number failed.
//   1  the guns: slung (both free), one-handed (the other hand free), two-handed (none), the launcher's front, the left on the pistol grip, the
//      handguard alone, the pistol in one hand and in two, a magazine in the hand mid-reload, the charging handle
//   2  every row of itemrows (the knife, the M67, every gadget measured): the hands it takes from its own hands table, as HangStep sets them;
//      the defibrillator both (no grenade), the bags and the right-hand gadgets leave the left, the T-UGS leaves the right; a row added to
//      itemrows without a decision here fails
//   3  ItemHolds: the item hand, both, none
// Usage: grenadefreetest

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/grenadefree.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

// One row of the table: what's held, each hand's record, and which hands the owner's rule leaves free to take a grenade.
struct Case {
    const char* what;
    qte::Carry hand[2];
    bool left, right;  // expected: may take
};

void Row(const Case& c) {
    const bool l = grenadefree::MayTake(c.hand[0]), r = grenadefree::MayTake(c.hand[1]);
    Check(l == c.left && r == c.right, "%-58s left %-3s right %-3s", c.what, l ? "yes" : "no", r ? "yes" : "no");
}

void Guns() {
    printf("1  the guns\n");
    Case c{};
    c = {"nothing in the hands (the gun on the sling, or dropped)", {}, true, true};
    Row(c);
    c = {"the rifle one-handed, the right on its pistol grip", {}, true, false};
    c.hand[1].gunGrip = true;
    Row(c);
    c = {"the rifle two-handed (the left on the handguard)", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].handguard = true;
    Row(c);
    c = {"the rifle, the left on its front (free hands' barrel hold)", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].gunFront = true;
    Row(c);
    c = {"the rifle, the left on the grenade launcher's grip", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].launcherFront = true;
    Row(c);
    c = {"the rifle in the left hand (its pistol grip), the right free", {}, false, true};
    c.hand[0].gunGrip = true;
    Row(c);
    c = {"the rifle held by its handguard alone (the left)", {}, false, true};
    c.hand[0].handguard = true;
    Row(c);
    c = {"the pistol in the right hand alone", {}, true, false};
    c.hand[1].pistol = true;
    Row(c);
    c = {"the pistol in both hands", {}, false, false};
    c.hand[1].pistol = true;
    c.hand[0].pistolBoth = true;
    Row(c);
    c = {"mid-reload: a magazine in the left, the gun in the right", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].item = true;
    Row(c);
    c = {"the charging handle in the left", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].handle = true;
    Row(c);
    c = {"a prompt's use holding the left's squeeze", {}, false, false};
    c.hand[1].gunGrip = true;
    c.hand[0].use = true;
    Row(c);
}

// The owner's decision for each itemrows row (by its nameHas): whether the left and the right stay free while it's in the VR hands.
struct Decision {
    const char* nameHas;
    bool left, right;
};
constexpr Decision kDecisions[] = {
    {"Knife_RazorBlade", true, false},          // the knife in the right: the left takes
    {"/M67/", true, false},                     // (a grenade held: the hold itself refuses a second take; the other hand would be free)
    {"Defibrillator", false, false},            // a paddle in each hand: no grenade (the owner's example)
    {"Medicbag/MedicBag", true, false},         // the game holds the bag with two hands, the VR right alone carries it (itemrows)
    {"Repairtool/Repairtool", true, false},
    {"Ammobag/Ammobag", true, false},
    {"RadioBeacon/Radio_Beacon", true, false},
    {"Gadgets/C4/C4", true, false},
    {"SOFLAM/SOFLAM_PDA", true, false},
    {"MAV/MAV_PDA", true, false},
    {"EODBot/EODBot_PDA", true, false},
    {"Claymore/Claymore", true, false},
    {"Gadgets/M15/M15", true, false},
    {"T-UGS/T-UGS", false, true},               // in the left alone: the right takes
    {"M224/M224", true, false},                 // the mortar: the VR right carries it, as the bags
};

void Items() {
    printf("2  every itemrows row (as HangStep puts it in the VR hands, hands.cpp's c.item)\n");
    for (const itemrows::Row& row : itemrows::kRows) {
        const Decision* d = nullptr;
        for (const Decision& k : kDecisions)
            if (std::strcmp(k.nameHas, row.nameHas) == 0)
                d = &k;
        if (!d) {
            Check(false, "%s (%s): no decision for it here: add one", row.what, row.nameHas);
            continue;
        }
        bool both = false;
        const int side = grenadefree::ItemSide(&row, both);
        Case c{};
        c.what = row.what;
        c.left = d->left;
        c.right = d->right;
        for (int s = 0; s < 2; ++s)
            c.hand[s].item = grenadefree::ItemHolds(side, both, s);  // (hands.cpp: c.item = ... || ItemHolds(g_itemHand, g_itemBoth, s))
        Row(c);
    }
    bool both = false;
    Check(grenadefree::ItemSide(&itemrows::kRows[0], both, 0) == 0 && !both, "the knife drawn in the left (knifehand's left): the left holds it");
    Check(grenadefree::ItemSide(nullptr, both) == -1, "no row: no hand");
    for (const Decision& k : kDecisions)
        Check(itemrows::ByName(k.nameHas) != nullptr, "the decision for %s has its itemrows row", k.nameHas);
}

void Holds() {
    printf("3  ItemHolds\n");
    Check(grenadefree::ItemHolds(1, false, 1) && !grenadefree::ItemHolds(1, false, 0), "the right alone: the right");
    Check(grenadefree::ItemHolds(1, true, 0) && grenadefree::ItemHolds(1, true, 1), "both (g_itemBoth): either hand");
    Check(!grenadefree::ItemHolds(-1, true, 0) && !grenadefree::ItemHolds(-1, false, 1), "none: neither (a stale both with no item ignored)");
    Check(grenadefree::ItemHolds(0, false, 0) && !grenadefree::ItemHolds(0, false, 1), "the left alone: the left");
}

}  // namespace

int main() {
    Guns();
    Items();
    Holds();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
