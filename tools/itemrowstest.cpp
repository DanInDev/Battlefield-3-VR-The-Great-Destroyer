// The knife and the M67 on the chest (src/itemrows.h, issue #55), without the game: which slot of a kit hangs at each chest place, which draw is
// whose, and the item's frame at its place. The kits are the client Lua's slots lines as the bench read them (2026-12-15). Each check prints PASS or
// FAIL; the exit code is the number failed.
//   1  the names: the bench's knife and M67 blueprints have rows, at the knife's and the grenade's places; the guns, the gadgets, an empty name and
//      the default knife (not measured) have none
//   2  the draws: 4182 from 1920 the knife's, 7065 from 0 the M67's; the same counts from another start, and the guns' bodies, none
//   3  a kit's slots: the US Assault's line puts the knife in slot 7 and the M67 in 6; the sling's and the hip's places take no item; a kit without
//      them none; a row given back only with its slot
//   4  the hang: upright (the item's axes the body's), its frame bone at the place; the knife's blade tip (0, -0.26, 0 on its frame) 0.26 m below
//      the place, never above, turned with the body's yaw
//   5  never two (the review of e9c2900): a hung item not hosted in the frame the game drew it in hand nor the one after, hosted again two frames on;
//      another kind's draw stops nothing; across the frame counter's wrap; nothing hung, nothing hosted
// Usage: itemrowstest

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/gunslots.h"
#include "../src/hostrules.h"
#include "../src/itemrows.h"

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

constexpr int kKnifePlace = 2, kGrenadePlace = 3;  // skin.h's kHangKnife and kHangGrenade (hands.cpp asserts the rows match them)

constexpr const char* kAssault =
    "7/Weapons/M16A4/M16A4|Weapons/M1911/M1911|||Weapons/Gadgets/Medicbag/MedicBag|Weapons/Gadgets/Defibrillator/Defibrillator|Weapons/M67/M67|"
    "Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade||";

void Names() {
    printf("1 the names\n");
    const itemrows::Row* knife = itemrows::ByName("Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade");
    const itemrows::Row* m67 = itemrows::ByName("Weapons/M67/M67");
    Check(knife && knife->place == kKnifePlace && knife->count == 4182, "the RazorBlade knife: its row, at the knife's place");
    Check(m67 && m67->place == kGrenadePlace && m67->count == 7065, "the M67: its row, at the grenade's place");
    const char* none[] = {"Weapons/M16A4/M16A4", "Weapons/M1911/M1911", "Weapons/Gadgets/Medicbag/MedicBag",
                          "Weapons/Gadgets/Defibrillator/Defibrillator", "", "Weapons/Knife/Knife", "Weapons/M320/M320"};
    for (const char* n : none)
        Check(!itemrows::ByName(n), "no row for \"%s\"", n);
    Check(!itemrows::ByName(nullptr), "no row for no name");
}

void Draws() {
    printf("2 the draws\n");
    Check(itemrows::ByDraw(4182, 1920) == itemrows::ByName("Knife_RazorBlade"), "4182 from 1920: the knife's");
    Check(itemrows::ByDraw(7065, 0) == itemrows::ByName("/M67/"), "7065 from 0: the M67's");
    Check(!itemrows::ByDraw(4182, 0) && !itemrows::ByDraw(7065, 1920), "the same counts from another start: none");
    Check(!itemrows::ByDraw(17013, 0) && !itemrows::ByDraw(24291, 0), "the M16A4's and the M249's bodies: none");
    for (const itemrows::Row& r : itemrows::kRows)
        Check(r.frameBone >= 0 && r.frameBone < hostrules::kBones, "%s's frame bone %d in a palette's %d", r.what, r.frameBone, hostrules::kBones);
}

void Kits() {
    printf("3 a kit's slots\n");
    gunslots::Slots s;
    Check(gunslots::Parse(kAssault, s), "the US Assault's line parses");
    const itemrows::Row* row = nullptr;
    Check(itemrows::SlotFor(kKnifePlace, s.name, gunslots::kSlots, &row) == 7 && row && row->place == kKnifePlace, "the knife in slot 7");
    Check(itemrows::SlotFor(kGrenadePlace, s.name, gunslots::kSlots, &row) == 6 && row && row->place == kGrenadePlace, "the M67 in slot 6");
    Check(itemrows::SlotFor(0, s.name, gunslots::kSlots, &row) == -1 && !row, "the sling's place: no item (its slot is the kit's 0)");
    Check(itemrows::SlotFor(1, s.name, gunslots::kSlots, &row) == -1 && !row, "the hip's place: no item");
    gunslots::Slots bare;
    Check(gunslots::Parse("0/Weapons/M16A4/M16A4|Weapons/M1911/M1911", bare), "a kit of two guns parses");
    Check(itemrows::SlotFor(kKnifePlace, bare.name, gunslots::kSlots, &row) == -1 && !row &&
              itemrows::SlotFor(kGrenadePlace, bare.name, gunslots::kSlots) == -1,
          "a kit without them: none");
}

void Hang() {
    printf("4 the hang\n");
    float hang[12];
    itemrows::ItemHang(hang);
    const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    bool same = true;
    for (int i = 0; i < 12; ++i)
        same = same && hang[i] == id[i];
    Check(same, "upright: the item's axes the body's, its frame bone at the place");
    const float point[3] = {-0.10f, 1.33f, -0.10f};  // the bench's left chest (eyes at 1.60)
    const float yaws[] = {0.0f, 1.2f, -2.5f};
    for (float yaw : yaws) {
        float room[12];
        hostrules::BodyRoom(point, yaw, hang, room);
        const float tip[3] = {0.0f, -0.26f, 0.0f};
        float at[3];
        for (int r = 0; r < 3; ++r)
            at[r] = room[r * 4] * tip[0] + room[r * 4 + 1] * tip[1] + room[r * 4 + 2] * tip[2] + room[r * 4 + 3];
        const bool below = std::fabs(at[1] - (point[1] - 0.26f)) < 1e-5f && std::fabs(at[0] - point[0]) < 1e-5f && std::fabs(at[2] - point[2]) < 1e-5f;
        const float side = room[0] * room[0] + room[8] * room[8];  // the item's x stays level, turned with the body
        Check(below && std::fabs(side - 1.0f) < 1e-5f && std::fabs(room[4]) < 1e-6f,
              "yaw %.1f: the knife's tip at (%.3f %.3f %.3f), 0.26 m straight below the place; its side level", yaw, at[0], at[1], at[2]);
    }
}

void NeverTwo() {
    printf("5 never two\n");
    const uint32_t knife = 4182, m67 = 7065;
    Check(!itemrows::HangAllowed(knife, knife, 100, 100), "the knife drawn in hand this frame: not on the chest");
    Check(!itemrows::HangAllowed(knife, knife, 100, 101), "the frame after: not yet (the slots line lags)");
    Check(itemrows::HangAllowed(knife, knife, 100, 102), "two frames on: on the chest again");
    Check(itemrows::HangAllowed(knife, m67, 100, 100), "the M67 drawn in hand: the knife stays on the chest");
    Check(!itemrows::HangAllowed(m67, m67, 0xFFFFFFFFu, 0u), "across the counter's wrap: still the frame after");
    Check(itemrows::HangAllowed(knife, 0, 0, 5), "nothing drawn yet: hosted");
    Check(!itemrows::HangAllowed(0, 0, 0, 5), "nothing hung: nothing hosted");
}

}  // namespace

int main() {
    Names();
    Draws();
    Kits();
    Hang();
    NeverTwo();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
