// The knife and the M67 on the chest (src/itemrows.h, issue #55), without the game: which slot of a kit hangs at each chest place, which draw is
// whose, and the item's frame at its place. The kits are the client Lua's slots lines as the bench read them (2026-12-15). Each check prints PASS or
// FAIL; the exit code is the number failed.
//   1  the names: the bench's knife and M67 blueprints have rows, at the knife's and the grenade's places; the guns, the gadgets, an empty name and
//      the default knife (not measured) have none
//   2  the draws: 4182 from 1920 the knife's, 7065 from 0 the M67's; the same counts from another start, and the guns' bodies, none
//   3  a kit's slots: the US Assault's line puts the knife in slot 7 and the M67 in 6, gadget 1 (the medic bag) in 4 and gadget 2 (the
//      defibrillator) in 5; the sling's and the hip's places take no item; a kit without them none; an Engineer's gadgets (no rows) over neither
//      shoulder; gadget 1 the lowest filled of slots 2-4; a row given back only with its slot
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
#include "../src/m224hold.h"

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

using itemrows::kGadget1Place;
using itemrows::kGadget2Place;
using itemrows::kGrenadePlace;
using itemrows::kKnifePlace;

constexpr const char* kAssault =
    "7/Weapons/M16A4/M16A4|Weapons/M1911/M1911|||Weapons/Gadgets/Medicbag/MedicBag|Weapons/Gadgets/Defibrillator/Defibrillator|Weapons/M67/M67|"
    "Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade||";

void Names() {
    printf("1 the names\n");
    const itemrows::Row* knife = itemrows::ByName("Weapons/XP2_Knife_RazorBlade/Knife_RazorBlade");
    const itemrows::Row* m67 = itemrows::ByName("Weapons/M67/M67");
    Check(knife && knife->place == kKnifePlace && knife->count == 4182, "the RazorBlade knife: its row, at the knife's place");
    Check(m67 && m67->place == kGrenadePlace && m67->count == 7065, "the M67: its row, at the grenade's place");
    const itemrows::Row* defib = itemrows::ByName("Weapons/Gadgets/Defibrillator/Defibrillator");
    const itemrows::Row* bag = itemrows::ByName("Weapons/Gadgets/Medicbag/MedicBag");
    Check(defib && defib->place == itemrows::kGadget && defib->count == 5664 && bag && bag->place == itemrows::kGadget && bag->count == 10155,
          "the defibrillator and the medic bag: gadget rows (their place by the kit's slot)");
    const itemrows::Row* box = itemrows::ByName("Weapons/Gadgets/Ammobag/Ammobag");  // (the game's spelling: the bench's slots line, 2026-12-18)
    Check(box && box->place == itemrows::kGadget && box->count == 10185, "the ammo box: a gadget row");
    const char* none[] = {"Weapons/M16A4/M16A4", "Weapons/M1911/M1911", "",
                          "Weapons/Knife/Knife", "Weapons/M320/M320", "Weapons/Gadgets/M224/M224_SPOnly"};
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
    const itemrows::Row* box = itemrows::ByName("Ammobag/Ammobag");
    Check(box && itemrows::ByDraw(10185, 0) == box && itemrows::ByDraw(4458, 10185) == box && itemrows::ByDraw(3777, 14643) == box,
          "the ammo box's three draws (10185 from 0, 4458 from 10185, 3777 from 14643): all its row's");
    Check(!itemrows::ByDraw(4458, 0) && !itemrows::ByDraw(18420, 18420), "its parts from another start, and its whole 18420: none");
    {
        // The three tablets, one draw (the sim bench, 2026-12-20): each name its own row, the draw the SOFLAM's, all held the same.
        const itemrows::Row* soflam = itemrows::ByName("Weapons/Gadgets/SOFLAM/SOFLAM_PDA");
        const itemrows::Row* mav = itemrows::ByName("Weapons/Gadgets/MAV/MAV_PDA");
        const itemrows::Row* eod = itemrows::ByName("Weapons/Gadgets/EODBot/EODBot_PDA");
        Check(soflam && mav && eod && mav != soflam && eod != soflam && itemrows::ByDraw(6972, 30) == soflam && mav->count == 6972 &&
                  eod->count == 6972 && mav->start == 30 && eod->start == 30 && mav->hands == soflam->hands && eod->hands == soflam->hands,
              "the MAV's and the EOD bot's tablets: rows of their own on the SOFLAM's draw 6972 from 30 and its hold");
    }
    Check(box && box->moreCount == 2 && 10185 + box->more[0].count + box->more[1].count == 18420 && box->more[0].start == 10185 &&
              box->more[1].start == 10185 + 4458,
          "its draws follow each other through its 18420 indices");
    for (const itemrows::Row& r : itemrows::kRows)
        Check((r.moreCount == 0) == (r.more == nullptr), "%s: its further draws and their count agree", r.what);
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
    Check(itemrows::SlotFor(kGadget1Place, s.name, gunslots::kSlots, &row) == 4 && row && row->count == 10155, "gadget 1: the medic bag in slot 4");
    Check(itemrows::SlotFor(kGadget2Place, s.name, gunslots::kSlots, &row) == 5 && row && row->count == 5664, "gadget 2: the defibrillator in slot 5");
    gunslots::Slots engineer;  // (gadget 1 in slot 2, the bench's Engineer: a launcher, no row; gadget 2 the repair tool, the game's spelling)
    Check(gunslots::Parse("0/Weapons/M4A1/M4A1|Weapons/M9/M9|Weapons/SMAW/SMAW|||Weapons/Gadgets/Repairtool/Repairtool|Weapons/M67/M67", engineer),
          "an Engineer's line parses");
    Check(itemrows::SlotFor(kGadget1Place, engineer.name, gunslots::kSlots, &row) == -1 && !row &&
              itemrows::SlotFor(kGadget2Place, engineer.name, gunslots::kSlots, &row) == 5 && row && row->count == 3636,
          "an Engineer's gadgets: the launcher over neither shoulder, the repair tool over the left");
    gunslots::Slots support;  // (the bench's Support: the ammo box in slot 4, gadget 1, over the right shoulder)
    Check(gunslots::Parse("0/Weapons/M249/M249|Weapons/M1911/M1911|||Weapons/Gadgets/Ammobag/Ammobag|Weapons/Gadgets/C4/C4|M67|Knife", support) &&
              itemrows::SlotFor(kGadget1Place, support.name, gunslots::kSlots, &row) == 4 && row && row->count == 10185 &&
              itemrows::SlotFor(kGadget2Place, support.name, gunslots::kSlots, &row) == 5 && row && row->count == 8070 && row->start == 7239,
          "a Support kit: the ammo box gadget 1 (slot 4), the C4 gadget 2 (slot 5, its piece in hand 8070 from 7239)");
    gunslots::Slots oddKit;  // the medic bag in slot 2: still gadget 1, the lowest filled of 2-4
    Check(gunslots::Parse("0/A|B|Weapons/Gadgets/Medicbag/MedicBag|||Weapons/Gadgets/Defibrillator/Defibrillator", oddKit) &&
              itemrows::SlotFor(kGadget1Place, oddKit.name, gunslots::kSlots) == 2 && itemrows::SlotFor(kGadget2Place, oddKit.name, gunslots::kSlots) == 5,
          "the medic bag in slot 2: gadget 1 there; the defibrillator gadget 2");
    Check(itemrows::SlotFor(kKnifePlace, oddKit.name, gunslots::kSlots) == -1, "a gadget is never the knife's");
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

void InHand() {
    printf("6 the knife in the hand (BF4-VR's knife_in_hand)\n");
    const float none[3] = {}, at[3] = {0.0f, 0.0f, -0.04f};
    float m[12];
    itemrows::KnifeInHand(none, at, m);
    auto apply = [&](const float* p, float* o) {
        for (int r = 0; r < 3; ++r)
            o[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
    };
    const float tip[3] = {0.0f, -0.26f, 0.0f}, pommel[3] = {0.0f, 0.085f, 0.0f};
    float t[3], p[3];
    apply(tip, t);
    apply(pommel, p);
    Check(std::fabs(t[0]) < 1e-5f && std::fabs(t[1]) < 1e-5f && std::fabs(t[2] + 0.30f) < 1e-5f, "the tip 0.30 m ahead along the ray: (%.3f %.3f %.3f)", t[0], t[1], t[2]);
    Check(std::fabs(p[2] - 0.045f) < 1e-5f, "the pommel 4.5 cm behind the palm, the grip in the fist: z %.3f", p[2]);
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    Check(std::fabs(det - 1.0f) < 1e-5f, "a turn, never a mirror: determinant %.4f", det);
    const float up[3] = {30.0f, 0.0f, 0.0f};
    itemrows::KnifeInHand(up, at, m);
    apply(tip, t);
    Check(t[1] > 0.12f && t[1] < 0.14f && t[2] < -0.26f, "pitched 30 degrees: the tip raised 0.13 m (%.3f), still ahead (%.3f)", t[1], t[2]);
    const float left[3] = {0.0f, 90.0f, 0.0f};
    itemrows::KnifeInHand(left, none, m);
    apply(tip, t);
    Check(t[0] < -0.25f && std::fabs(t[2]) < 1e-5f, "yawed 90 degrees: the tip to the left (%.3f)", t[0]);
    // The M67 in the hand: upright with the controller, its 10 cm body round the palm by default.
    const float down[3] = {0.0f, -0.05f, 0.0f};
    itemrows::GrenadeInHand(none, down, m);
    const float top[3] = {0.0f, 0.104f, 0.0f}, base[3] = {};
    float tp[3], bs[3];
    apply(top, tp);
    apply(base, bs);
    Check(std::fabs(bs[1] + 0.05f) < 1e-5f && std::fabs(tp[1] - 0.054f) < 1e-5f && std::fabs(tp[0]) < 1e-6f && std::fabs(tp[2]) < 1e-6f,
          "the M67 upright, its base 5 cm below the palm and its top 5.4 cm above (%.3f, %.3f)", bs[1], tp[1]);
    const float tilt[3] = {90.0f, 0.0f, 0.0f};
    itemrows::GrenadeInHand(tilt, none, m);
    apply(top, tp);
    Check(std::fabs(tp[2] - 0.104f) < 1e-5f && std::fabs(tp[1]) < 1e-5f, "pitched 90 degrees: its top towards +z (%.3f)", tp[2]);
}

void InBothHands() {
    printf("7 the defibrillator's paddles, one in each hand (#97)\n");
    int withBoth = 0;
    for (const itemrows::Row& r : itemrows::kRows)
        withBoth += itemrows::BothHands(r.hands) ? 1 : 0;
    const itemrows::Row* defib = itemrows::ByName("Weapons/Gadgets/Defibrillator/Defibrillator");
    Check(defib && itemrows::BothHands(defib->hands) && withBoth == 1, "only the defibrillator has a part for each hand");
    if (!defib || !defib->hands)
        return;
    Check(defib->hands[1].bone == defib->frameBone && defib->hands[0].bone == 1, "the right hand's is its frame bone (0), the left's its other (1)");
    // Each palm's middle in the gloves' bind space (skin.cpp's kLeftPalm, kRightPalm) and how far the bench read its paddle's bone from it.
    const float palm[2][3] = {{0.537f, 1.098f, 0.207f}, {-0.505f, 1.129f, 0.150f}}, measured[2] = {0.155f, 0.096f};
    // A glove turned 90 degrees about y and moved: the part goes with it whole.
    const float glove[12] = {0, 0, 1, 0.3f, 0, 1, 0, -0.2f, -1, 0, 0, -0.5f};
    for (int side = 0; side < 2; ++side) {
        const float* m = defib->hands[side].onHand;
        float worst = 0.0f;
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b) {
                const float dot = m[a] * m[b] + m[4 + a] * m[4 + b] + m[8 + a] * m[8 + b];
                worst = std::fmax(worst, std::fabs(dot - (a == b ? 1.0f : 0.0f)));
            }
        const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
        Check(worst < 1e-3f && det > 0.999f, "%s: rigid (%.5f off), never mirrored (determinant %.4f)", side ? "right" : "left", worst, det);
        const float away = std::sqrt((m[3] - palm[side][0]) * (m[3] - palm[side][0]) + (m[7] - palm[side][1]) * (m[7] - palm[side][1]) +
                                     (m[11] - palm[side][2]) * (m[11] - palm[side][2]));
        Check(std::fabs(away - measured[side]) < 0.001f, "%s: its bone %.3f m from the palm, as the bench read it", side ? "right" : "left", away);
        float out[12];
        itemrows::PartInHand(defib->hands[side], glove, out);
        const bool moved = std::fabs(out[3] - (m[11] + 0.3f)) < 1e-5f && std::fabs(out[7] - (m[7] - 0.2f)) < 1e-5f && std::fabs(out[11] - (-m[3] - 0.5f)) < 1e-5f;
        const bool turned = std::fabs(out[0] - m[8]) < 1e-5f && std::fabs(out[5] - m[5]) < 1e-5f && std::fabs(out[10] + m[2]) < 1e-5f;
        Check(moved && turned, "%s: carried whole by a glove turned and moved", side ? "right" : "left");
    }
}

void InRightHand() {
    printf("8 the repair tool, in the right hand alone (#97)\n");
    const itemrows::Row* tool = itemrows::ByName("Weapons/Gadgets/Repairtool/Repairtool");
    Check(tool && tool->hands && !itemrows::BothHands(tool->hands), "the repair tool has a row, held by the right hand alone");
    Check(!itemrows::BothHands(nullptr), "no parts: held by neither");
    if (!tool || !tool->hands)
        return;
    Check(tool->count == 3636 && tool->start == 0 && tool->place == itemrows::kGadget, "its draw 3636 from 0, a gadget's place (the bench's)");
    Check(tool->hands[0].bone < 0 && tool->hands[1].bone == tool->frameBone, "the left holds no part; the right its frame bone");
    // In an Engineer's kit it is found in gadget slot 5 and hangs over the shoulder that slot goes with, as the defibrillator does.
    gunslots::Slots kit;
    const bool parsed = gunslots::Parse("0/Weapons/G36C/G36C|Weapons/M1911/M1911_Tactical|Weapons/SMAW/SMAW|||Weapons/Gadgets/Repairtool/Repairtool|Weapons/M67/M67|", kit);
    const itemrows::Row* found = nullptr;
    const int slot = parsed ? itemrows::SlotFor(itemrows::kGadget2Place, kit.name, gunslots::kSlots, &found) : -1;
    Check(slot == 5 && found == tool, "an Engineer's kit: found in slot 5 (slot %d)", slot);
    const float* m = tool->hands[1].onHand;
    float worst = 0.0f;
    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b) {
            const float dot = m[a] * m[b] + m[4 + a] * m[4 + b] + m[8 + a] * m[8 + b];
            worst = std::fmax(worst, std::fabs(dot - (a == b ? 1.0f : 0.0f)));
        }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    Check(worst < 1e-3f && det > 0.999f, "rigid (%.5f off), never mirrored (determinant %.4f)", worst, det);
    const float palm[3] = {-0.505f, 1.129f, 0.150f};  // the right palm's middle in the gloves' bind space (skin.cpp's kRightPalm)
    const float away = std::sqrt((m[3] - palm[0]) * (m[3] - palm[0]) + (m[7] - palm[1]) * (m[7] - palm[1]) + (m[11] - palm[2]) * (m[11] - palm[2]));
    Check(std::fabs(away - 0.072f) < 0.001f, "its bone %.3f m from the right palm, as the bench read it (0.072)", away);
    // Every other gadget held in one hand (bench 2026-12-18, itemgrip: each one's distance from that hand's palm as read; side 0 the left).
    struct Bag {
        const char* name;
        int side;
        float measured;
    };
    const Bag bags[] = {{"Weapons/Gadgets/Medicbag/MedicBag", 1, 0.262f}, {"Weapons/Gadgets/Ammobag/Ammobag", 1, 0.238f},
                        {"Weapons/Gadgets/RadioBeacon/Radio_Beacon", 1, 0.166f}, {"Weapons/Gadgets/C4/C4", 1, 0.078f},
                        {"Weapons/Gadgets/SOFLAM/SOFLAM_PDA", 1, 0.167f}, {"Weapons/Gadgets/Claymore/Claymore", 1, 0.172f},
                        {"Weapons/Gadgets/M15/M15", 1, 0.244f}, {"Weapons/Gadgets/T-UGS/T-UGS", 0, 0.064f},
                        {"Weapons/Gadgets/MAV/MAV_PDA", 1, 0.167f}, {"Weapons/Gadgets/EODBot/EODBot_PDA", 1, 0.167f}};
    const float palms[2][3] = {{0.537f, 1.098f, 0.207f}, {-0.505f, 1.129f, 0.150f}};  // skin.cpp's kLeftPalm, kRightPalm
    for (const Bag& b : bags) {
        const itemrows::Row* r = itemrows::ByName(b.name);
        if (!r || itemrows::OneHand(r->hands) != b.side) {
            Check(false, "%s: held by the %s hand alone", b.name, b.side ? "right" : "left");
            continue;
        }
        const float* bp = palms[b.side];
        const float* h = r->hands[b.side].onHand;
        float off = 0.0f;
        for (int a = 0; a < 3; ++a)
            for (int c = 0; c < 3; ++c)
                off = std::fmax(off, std::fabs(h[a] * h[c] + h[4 + a] * h[4 + c] + h[8 + a] * h[8 + c] - (a == c ? 1.0f : 0.0f)));
        const float dt = h[0] * (h[5] * h[10] - h[6] * h[9]) - h[1] * (h[4] * h[10] - h[6] * h[8]) + h[2] * (h[4] * h[9] - h[5] * h[8]);
        const float at = std::sqrt((h[3] - bp[0]) * (h[3] - bp[0]) + (h[7] - bp[1]) * (h[7] - bp[1]) + (h[11] - bp[2]) * (h[11] - bp[2]));
        Check(r->hands[b.side].bone == r->frameBone && off < 1e-3f && dt > 0.999f && std::fabs(at - b.measured) < 0.002f,
              "%s: the %s hand alone, rigid (%.5f off, determinant %.4f), %.3f m from the palm (bench %.3f)", r->what, b.side ? "right" : "left", off,
              dt, at, b.measured);
    }
    // The mortar (2026-12-24): the bench read a small part of it, bone 6, in each hand; seen from the tube by the campaign's holds, both put it at one place.
    const itemrows::Row* mortar = itemrows::ByName("Weapons/Gadgets/M224/M224");
    const float right[12] = {-0.1992f, -0.8882f, -0.4140f, -0.4566f, -0.8247f, 0.3801f, -0.4188f, 1.3062f, 0.5293f, 0.2580f, -0.8082f, 0.6907f};
    const float left[12] = {0.8546f, 0.2919f, 0.4295f, 0.3172f, 0.4850f, -0.7444f, -0.4590f, 1.2303f, 0.1857f, 0.6005f, -0.7777f, 0.8315f};
    float apart = 1.0f;
    if (mortar && itemrows::OneHand(mortar->hands) == 1) {
        apart = 0.0f;
        for (int c = 0; c < 4; ++c)
            for (int a = 0; a < 3; ++a) {
                float on[2] = {};
                const float* holds[2] = {m224hold::kFrameOnLeftPalm, mortar->hands[1].onHand};
                const float* reads[2] = {left, right};
                for (int side = 0; side < 2; ++side)
                    for (int k = 0; k < 3; ++k)
                        on[side] += holds[side][k * 4 + a] * (reads[side][k * 4 + c] - (c == 3 ? holds[side][k * 4 + 3] : 0.0f));
                apart = std::fmax(apart, std::fabs(on[0] - on[1]));
            }
    }
    Check(apart < 0.0005f && mortar->frameBone == 0 && itemrows::ByDraw(13155, 0) == mortar,
          "the mortar in the right hand as the campaign's carry: both hands' readings on one tube (%.5f apart)", apart);
}

}  // namespace

int main() {
    Names();
    Draws();
    Kits();
    Hang();
    NeverTwo();
    InHand();
    InBothHands();
    InRightHand();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
