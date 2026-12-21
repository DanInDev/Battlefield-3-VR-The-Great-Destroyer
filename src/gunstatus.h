// What the VR hands do with each multiplayer gun today, for players (#107, the owner 2026-12-21: "it is fairly unclear which weapons work
// currently"). One row a gun, from the bench runs in docs/research/hands-map.md (2026-12-18: all 45 drawn and held; 2026-12-20: each reload by a
// scripted hand on our server, the server's count after). docs/WEAPONS.md's table is written from these rows (gunstatustest --write), and the
// test fails when the two differ: change a gun here, never in the doc. Engine-free.
#pragma once

#include <string>

namespace gunstatus {

// How the hands know the gun's body.
enum class Held {
    kOwnRow,   // a hand-made row: its grip, palms and numbers fitted by hand
    kLearned,  // a row the learner made (heldguns.txt): held right, with a kind's placeholder weight and magazine
    kGeneric,  // the generic rifle's row: held, its own shape not known
};

// Its reload in the hands, on our server.
enum class Reload {
    kByHand,   // magazine out, a fresh one from the belly, home, the handle: the server's count right after (2026-12-20)
    kBelt,     // the belt's whole reload by hand: lid, box, belt, lid, handle (2026-12-20)
    kUntried,  // its own row carries the campaign's reload by hand, not yet tried on a server
    kGame,     // the game's reload only (right A held, from the pouch): no reload by hand for it yet
};

struct Gun {
    const char* name;
    const char* kind;
    Held held;
    Reload reload;
    const char* note;  // what a player would notice, or ""
};

inline constexpr Gun kGuns[] = {
    {"M1911", "Sidearm", Held::kOwnRow, Reload::kByHand, "slide and magazine by hand (the first gun tried on a server)"},
    {"M9", "Sidearm", Held::kOwnRow, Reload::kUntried, "on the M1911's rig; no scripted bench check reaches it yet (#115)"},
    {"MP-443", "Sidearm", Held::kOwnRow, Reload::kUntried, "on the M1911's rig; no scripted bench check reaches it yet (#115)"},
    {"Glock 18", "Sidearm", Held::kOwnRow, Reload::kUntried, "on the M1911's rig; no scripted bench check reaches it yet (#115)"},
    {".44 Magnum", "Sidearm", Held::kLearned, Reload::kGame, "a revolver: its cylinder not worked by hand yet"},
    {"UMP-45", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"MP7", "PDW", Held::kOwnRow, Reload::kGame, "its reload not recorded yet"},
    {"P90", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"AS Val", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"PP-2000", "PDW", Held::kLearned, Reload::kGame, ""},
    {"PDW-R", "PDW", Held::kLearned, Reload::kGame, ""},
    {"AKS-74u", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"M4A1", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"SCAR-H", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"G36C", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"SG 553", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"ACW-R (ACR)", "Carbine", Held::kLearned, Reload::kGame, "placeholder recoil and bullet speed"},
    {"AK-74M", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"AN-94", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"AEK-971", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"KH2002", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"G3A3", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"M16A4", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"F2000", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"A-91", "Assault rifle", Held::kLearned, Reload::kGame, ""},
    {"L85A2", "Assault rifle", Held::kLearned, Reload::kGame, "placeholder recoil and bullet speed"},
    {"M416", "Assault rifle", Held::kGeneric, Reload::kGame, ""},
    {"RPK-74M", "LMG", Held::kOwnRow, Reload::kByHand, ""},
    {"M240B", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"M249", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"PKP", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"Type 88", "LMG", Held::kLearned, Reload::kGame, ""},
    {"M60E4", "LMG", Held::kLearned, Reload::kGame, ""},
    {"M27 IAR", "LMG", Held::kLearned, Reload::kGame, ""},
    {"M1014", "Shotgun", Held::kOwnRow, Reload::kUntried, "shells one at a time"},
    {"Saiga 12K", "Shotgun", Held::kOwnRow, Reload::kByHand, ""},
    {"870 MCS", "Shotgun", Held::kOwnRow, Reload::kUntried, "shells one at a time, the pump by hand"},
    {"USAS-12", "Shotgun", Held::kLearned, Reload::kGame, ""},
    {"DAO-12", "Shotgun", Held::kLearned, Reload::kGame, ""},
    {"Mk11 Mod 0", "Sniper rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"M98B", "Sniper rifle", Held::kOwnRow, Reload::kGame, "its magazine and bolt by hand not built yet (m98brows.h)"},
    {"M39 EMR", "Sniper rifle", Held::kLearned, Reload::kGame, ""},
    {"SVD", "Sniper rifle", Held::kLearned, Reload::kGame, ""},
    {"M40A5", "Sniper rifle", Held::kLearned, Reload::kGame, ""},
    {"SV-98", "Sniper rifle", Held::kLearned, Reload::kGame, ""},
};

inline const char* HeldWords(Held h) {
    switch (h) {
    case Held::kOwnRow: return "yes, its own fit";
    case Held::kLearned: return "yes, learned (placeholder weight)";
    case Held::kGeneric: return "yes, as a generic rifle";
    }
    return "";
}

inline const char* ReloadWords(Reload r) {
    switch (r) {
    case Reload::kByHand: return "by hand";
    case Reload::kBelt: return "by hand (the belt)";
    case Reload::kUntried: return "by hand, not yet tried on a server";
    case Reload::kGame: return "game reload only (right A held)";
    }
    return "";
}

// docs/WEAPONS.md's table, row for row.
inline std::string Table() {
    std::string t = "| Gun | Class | In the hands | Reload | Note |\n|---|---|---|---|---|\n";
    for (const Gun& g : kGuns) {
        t += "| ";
        t += g.name;
        t += " | ";
        t += g.kind;
        t += " | ";
        t += HeldWords(g.held);
        t += " | ";
        t += ReloadWords(g.reload);
        t += " | ";
        t += g.note;
        t += " |\n";
    }
    return t;
}

}  // namespace gunstatus
