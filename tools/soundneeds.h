#pragma once

// Which sounds the mod's code asks for, gun by gun, and why a square has no sound of the gun's own: the owner's sheet (tools/soundsheet.cpp) is drawn from
// it, and tools/soundneedstest.cpp holds it against the table of clips (tools/gamesounds.cpp) and against the sources, both ways. A new gun or a new clip:
// its line here.

#include <string>
#include <vector>

namespace soundneeds {

constexpr const char* kColumns[] = {"Magazine out", "Magazine in", "Handle back", "Bolt home", "Empty click"};
constexpr int kCols = 5;

struct Need {
    const char* clip;     // asked for first; null: this gun has no such part (why: what it has instead, two words for the sheet)
    const char* instead;  // played when there's no such clip; null: nothing would be
    const char* why;      // no clip of the gun's own: why not. Null: it has one
};
struct Gun {
    const char* shape;  // skin::HeldShape's word
    const char* name;
    Need need[kCols];
    const char* more;   // its other clips, spaces between, as they're asked for
    const char* moreSaid;
};

// (The empty trigger's click is one wave for every gun in the game: gamesounds.cpp's kTriggerClick.)
constexpr Need kClick{"dry", nullptr, nullptr};
constexpr Need kNoMagazine{nullptr, nullptr, "by shell"};
// A part the hands work and nothing is heard (none now). The M9's slide drawn back was one till 2026-12-22: no pistol of the game's draws its slide in any of
// its reloads (the M9's, G18's, M1911's and MP-443's looked at by numbers: magazine out, in, a tenth of a second of nothing, the slide's stop and 0.03 s later
// the slide home; the .44 and the MP-412 are revolvers, the M9's own deploy one short dull knock of the hand taking it). A light handle's is played for it.
constexpr const char* kSilent = "silent";

#define OWN(part, shape, instead) {part "_" shape, instead, nullptr}
#define OUT_IN(shape) OWN("mag_out", shape, "mag_out"), OWN("mag_in", shape, "mag_in")
#define RIFLE(shape) {OUT_IN(shape), OWN("lever", shape, "lever"), OWN("bolt", shape, "bolt"), kClick}
constexpr const char* kArWhy = "the game's own reloads slap its bolt catch, its T handle is never pulled";
#define AR(shape) {OUT_IN(shape), {"lever_" shape, "lever", kArWhy}, OWN("bolt", shape, "bolt"), kClick}
#define BELT(shape) "lid_latch_" shape " lid_up_" shape " belt_" shape " belt_lay_" shape " lid_shut_" shape

inline const Gun kGuns[] = {
    {"m16a4", "M16A4", AR("m16a4"), "", ""},
    {"m4a1", "M4A1", AR("m4a1"), "", ""},
    {"m416", "M416", AR("m416"), "", ""},
    {"mk11", "Mk11", AR("mk11"), "", ""},
    {"scarh", "SCAR-H", {OUT_IN("scarh"), {"lever_scarh", "lever", "its own reloads press the bolt release, its side handle is never pulled"}, OWN("bolt", "scarh", "bolt"), kClick}, "", ""},
    {"g36c", "G36C", RIFLE("g36c"), "", ""},
    {"g3a3", "G3A3", RIFLE("g3a3"), "", ""},
    {"f2000", "F2000", RIFLE("f2000"), "", ""},
    {"kh2002", "KH2002", RIFLE("kh2002"), "", ""},
    {"sg553", "SG 553", {OUT_IN("sg553"), {"lever_sg553", "lever", "its own reloads press the bolt release, its knob is never drawn"}, OWN("bolt", "sg553", "bolt"), kClick}, "lever_home_sg553", "knob let go"},
    {"ak74", "AK-74M", RIFLE("ak74"), "", ""},
    {"aks74u", "AKS-74u", RIFLE("aks74u"), "", ""},
    {"an94", "AN-94", RIFLE("an94"), "mag_touch_an94", "mag touch"},
    {"aek971", "AEK-971", RIFLE("aek971"), "mag_touch_aek971", "mag touch"},
    {"asval", "AS Val", RIFLE("asval"), "", ""},
    {"ump45", "UMP-45", RIFLE("ump45"), "notch_ump45", "the notch"},
    {"mp7", "MP7", {OUT_IN("mp7"), {"lever_mp7", "lever", "its own reloads never draw its T handle; the shared one's played"}, OWN("bolt", "mp7", "bolt"), kClick}, "mag_in_bolt_mp7", "bolt with it"},
    {"p90", "P90", RIFLE("p90"), "", ""},
    {"rpk", "RPK-74M", RIFLE("rpk"), "", ""},
    {"m240", "M240", RIFLE("m240"), BELT("m240"), "lid and belt"},
    {"m249", "M249", RIFLE("m249"), BELT("m249"), "lid and belt"},
    {"pkp", "PKP", RIFLE("pkp"), BELT("pkp"), "lid and belt"},
    {"saiga12k", "Saiga 12K", RIFLE("saiga12k"), "", ""},
    {"m1014", "M1014", {kNoMagazine, OWN("shell_in", "m1014", nullptr), {"lever_m1014", nullptr, "its own reloads never draw its handle"}, OWN("bolt", "m1014", nullptr), OWN("dry", "m1014", nullptr)}, "port_in_m1014", "port shell"},
    {"r870", "870 MCS", {kNoMagazine, OWN("shell_in", "r870", nullptr), OWN("pump_back", "r870", nullptr), OWN("pump_fwd", "r870", nullptr), OWN("dry", "r870", nullptr)}, "port_in_r870", "port shell"},
    {"m98b", "M98B", {OUT_IN("m98b"), OWN("bolt_back", "m98b", nullptr), OWN("bolt_fwd", "m98b", nullptr), kClick}, "bolt_up_m98b bolt_down_m98b", "bolt up, down"},
    {"m40a5", "M40A5", {OUT_IN("m40a5"), OWN("bolt_back", "m40a5", nullptr), OWN("bolt_fwd", "m40a5", nullptr), kClick}, "bolt_up_m40a5 bolt_down_m40a5", "bolt up, down"},
    {"m9", "M9 pistol", {{"pistol_mag_out", nullptr, nullptr}, {"pistol_mag_in", nullptr, nullptr}, {"pistol_slide_back", nullptr, "no pistol's reload draws its slide; the AS Val's handle"}, {"pistol_slide", nullptr, nullptr}, kClick}, "mag_out_m9 mag_in_m9 bolt_m9", "together mode\'s"},
    // Multiplayer's pistols, this fork's:
    {"m1911", "M1911", {OUT_IN("m1911"), {"lever_m1911", "lever", "no pistol's reload draws its slide; the shared handle's"}, OWN("bolt", "m1911", "bolt"), kClick}, "", ""},
    {"glock18", "G18", {OUT_IN("glock18"), {"lever_glock18", "lever", "no pistol's reload draws its slide; the shared handle's"}, OWN("bolt", "glock18", "bolt"), kClick}, "", ""},
    {"mp443", "MP-443", {OUT_IN("mp443"), {"lever_mp443", "lever", "no pistol's reload draws its slide; the shared handle's"}, OWN("bolt", "mp443", "bolt"), kClick}, "", ""},
    {"m320", "M320", {OWN("case_out", "m320", nullptr), OWN("round_in", "m320", nullptr), OWN("open_latch", "m320", nullptr), OWN("close", "m320", nullptr), OWN("dry", "m320", nullptr)}, "open_stop_m320", "barrel's stop"},
    {"smaw", "SMAW", {{"rocket_out", nullptr, nullptr}, {"rocket_in", nullptr, nullptr}, {"rocket_unlock", nullptr, nullptr}, {"rocket_lock", nullptr, nullptr}, kClick}, "rocket_take rocket_catch", "case in hand"},
    {"fim92", "Stinger", {{nullptr, nullptr, "one shot"}, {nullptr, nullptr, "one shot"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}}, "aerial_fold_fim92 aerial_take_fim92 aerial_open_fim92 draw_fim92", "aerial, draw"},
    {"at4", "AT4", {{nullptr, nullptr, "one shot"}, {nullptr, nullptr, "one shot"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}}, "drop_at4", "thrown away"},
    {"m67", "M67", {{nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}, {nullptr, nullptr, "none"}}, "pin_m67 take_m67", "pin, take"},
};
#undef OWN
#undef OUT_IN
#undef RIFLE
#undef AR
#undef BELT

// Clips of no one gun ("*": any number).
constexpr const char* kShared[] = {
    "mag_out", "mag_in", "lever", "bolt", "dry",                         // the M416's own as reload.cpp plays it, and any gun's without one of its own
    "take", "stow", "stow_settle", "lightswitch",                        // from and to the holsters, the light's switch
    "rustle_v*", "sleeve_v*", "aim_v*",                                  // gearrules.h
    "case_land_v*_m320", "shell_land_v*_m1014",                          // cases and shells on the ground
    "brass_in_v*_loose", "brass_dry_v*_loose", "brass_tar_v*_loose", "brass_out_v*_loose", "brass_hull_v*_loose",  // each round's casing where it lands (brass.h)
    "land_dirt_v*_loose", "land_tarmac_v*_loose", "land_grass_v*_loose", "land_wood_v*_loose", "land_metal_v*_loose",
    "hit_metal_v*_loose", "hit_heavy_v*_loose", "hit_plastic_v*_loose", "bag_v*_loose", "knife_body_loose",
};
// Cut to choose from by ear (the word "sound <clip>" plays them); nothing in the mod asks for them.
constexpr const char* kToChooseFrom[] = {"open_m320", "lever_scar_l_m16", "aerial_fold_long_fim92", "stow_pat", "draw_short_fim92", "draw_whole_fim92"};

inline std::vector<std::string> Split(const std::string& words) {
    std::vector<std::string> out;
    for (size_t at = 0; at < words.size();) {
        const size_t end = std::min(words.find(' ', at), words.size());
        if (end > at)
            out.push_back(words.substr(at, end - at));
        at = end + 1;
    }
    return out;
}
inline bool Fits(const std::string& pattern, const std::string& name) {
    const size_t star = pattern.find('*');
    if (star == std::string::npos)
        return pattern == name;
    const std::string before = pattern.substr(0, star), after = pattern.substr(star + 1);
    if (name.size() <= before.size() + after.size() || name.compare(0, before.size(), before) || name.compare(name.size() - after.size(), after.size(), after))
        return false;
    return name.find_first_not_of("0123456789", before.size()) >= name.size() - after.size();
}
// Every clip the code asks for by that gun's name.
inline std::vector<std::string> Asked(const Gun& g) {
    std::vector<std::string> out = Split(g.more);
    for (const Need& n : g.need)
        if (n.clip)
            out.push_back(n.clip);
    return out;
}
inline bool Known(const std::string& name) {
    for (const Gun& g : kGuns)
        for (const std::string& n : Asked(g))
            if (n == name)
                return true;
    for (const char* p : kShared)
        if (Fits(p, name))
            return true;
    for (const char* p : kToChooseFrom)
        if (Fits(p, name))
            return true;
    return false;
}

}  // namespace soundneeds
