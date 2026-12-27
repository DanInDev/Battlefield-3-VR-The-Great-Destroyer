// What the VR hands do with each multiplayer gun today, for players (#107, the owner 2026-12-21: "it is fairly unclear which weapons work
// currently"). One row a gun, from the bench runs in docs/research/hands-map.md (2026-12-18: all 45 drawn and held; 2026-12-20: each reload by a
// scripted hand on our server, the server's count after). docs/WEAPONS.md's table is written from these rows (gunstatustest --write), and the
// test fails when the two differ: change a gun here, never in the doc. Engine-free.
#pragma once

#include <cstring>
#include <string>

namespace gunstatus {

// How the hands know the gun's body.
enum class Held {
    kOwnRow,   // a hand-made row: its grip, palms and numbers fitted by hand
    kLearned,  // a row the learner made (heldguns.txt, or shipped: gunshipped.h): held right, its weight gunweights.h's
};

// Its reload in the hands, on our server.
enum class Reload {
    kByHand,   // magazine out, a fresh one from the belly, home, the handle: the server's count right after (2026-12-20)
    kBelt,     // the belt's whole reload by hand: lid, box, belt, lid, handle (2026-12-20)
    kUntried,  // its own row or the campaign's carries a reload by hand, not yet shown on a server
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
    {"M9", "Sidearm", Held::kOwnRow, Reload::kByHand, "slide and magazine by hand, on the M1911's rig (#115)"},
    {"MP-443", "Sidearm", Held::kOwnRow, Reload::kByHand, "slide and magazine by hand, on the M1911's rig (#115)"},
    {"Glock 18", "Sidearm", Held::kOwnRow, Reload::kByHand, "slide and magazine by hand, on the M1911's rig (#115)"},
    {".44 Magnum", "Sidearm", Held::kOwnRow, Reload::kByHand, "its cylinder by hand: latch, crane, ejector, speedloader (taurus44rows.h, cylinder.h; the server's counts 2026-12-20)"},
    {"UMP-45", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"MP7", "PDW", Held::kOwnRow, Reload::kByHand, "its magazine by its base out of the grip, the T handle (#117, 2026-12-22; weapon.txt mp7 1)"},
    {"P90", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"AS Val", "PDW", Held::kOwnRow, Reload::kByHand, ""},
    {"PP-2000", "PDW", Held::kOwnRow, Reload::kByHand, "its plain magazine only (pp2000rows.h); by hand on our server 2026-12-23"},
    {"PDW-R", "PDW", Held::kOwnRow, Reload::kByHand, "its plain and its extended magazine (pdwrrows.h); by hand on our server 2026-12-23 and 2026-12-25"},
    {"AKS-74u", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"M4A1", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"SCAR-H", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"G36C", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"SG 553", "Carbine", Held::kOwnRow, Reload::kByHand, ""},
    {"ACW-R (ACR)", "Carbine", Held::kOwnRow, Reload::kByHand, "its own row (acrrows.h, 2026-12-20); by hand on our server 2026-12-22"},
    {"AK-74M", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"AN-94", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"AEK-971", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"KH2002", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"G3A3", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"M16A4", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"F2000", "Assault rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"A-91", "Assault rifle", Held::kOwnRow, Reload::kByHand, "a bullpup, rocked in 4.5 degrees (a91rows.h); by hand on our server 2026-12-22"},
    {"L85A2", "Assault rifle", Held::kOwnRow, Reload::kByHand, "a bullpup (l85a2rows.h); by hand on our server 2026-12-22"},
    {"M416", "Assault rifle", Held::kOwnRow, Reload::kByHand, "the campaign's own rifle: its magazine by the campaign's pouch path (#116)"},
    {"RPK-74M", "LMG", Held::kOwnRow, Reload::kByHand, ""},
    {"M240B", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"M249", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"PKP", "LMG", Held::kOwnRow, Reload::kBelt, ""},
    {"Type 88", "LMG", Held::kOwnRow, Reload::kBelt, "its box slid off a rail to its left (type88rows.h); by hand on our server 2026-12-23"},
    {"M60E4", "LMG", Held::kOwnRow, Reload::kBelt, "a four-piece belt, its box on its left (m60rows.h); by hand on our server 2026-12-22"},
    {"M27 IAR", "LMG", Held::kOwnRow, Reload::kByHand, "its own row (m27rows.h); by hand on our server 2026-12-22"},
    {"M1014", "Shotgun", Held::kOwnRow, Reload::kByHand, "shells one at a time from the belly, each told to the server (#38, 2026-12-22)"},
    {"Saiga 12K", "Shotgun", Held::kOwnRow, Reload::kByHand, ""},
    {"870 MCS", "Shotgun", Held::kOwnRow, Reload::kByHand, "the pump by hand, shells one at a time from the belly (#77, 2026-12-23)"},
    {"USAS-12", "Shotgun", Held::kOwnRow, Reload::kByHand, "its plain and its extended magazine (usas12rows.h); by hand on our server 2026-12-23 and 2026-12-25"},
    {"DAO-12", "Shotgun", Held::kOwnRow, Reload::kByHand, "shells one by one through its gate, the drum not wound (dao12rows.h); by hand on our server 2026-12-23"},
    {"Mk11 Mod 0", "Sniper rifle", Held::kOwnRow, Reload::kByHand, ""},
    {"M98B", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "straight in, held by its floor plate, its bolt turnbolt's (m98brows.h); by hand on our server 2026-12-23"},
    {"M39 EMR", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "its magazine on a raked well (m39rows.h); by hand on our server 2026-12-22"},
    {"SVD", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "rocked in, its bolt held open on the empty one (svdrows.h); by hand on our server 2026-12-22"},
    {"M40A5", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "rocked in, held by its floor plate, its bolt turnbolt's (m40a5mprows.h); by hand on our server 2026-12-22"},
    {"SV-98", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "straight in, held by its floor plate, its bolt turnbolt's (sv98rows.h); by hand on our server 2026-12-22"},
    {"FAMAS", "Assault rifle", Held::kOwnRow, Reload::kByHand, "by its own row (famasrows.h); by hand on our server 2026-12-23"},
    {"SCAR-L", "Assault rifle", Held::kOwnRow, Reload::kByHand, "by its own row (scarlrows.h); by hand on our server 2026-12-23"},
    {"AUG A3", "Assault rifle", Held::kOwnRow, Reload::kByHand, "by its own row (augrows.h); by hand on our server 2026-12-23"},
    {"G53", "Carbine", Held::kOwnRow, Reload::kByHand, "by its own row (g53rows.h); by hand on our server 2026-12-23"},
    {"QBZ-95B", "Carbine", Held::kOwnRow, Reload::kByHand, "by its own row (qbzrows.h); by hand on our server 2026-12-23"},
    {"MTAR-21", "Carbine", Held::kOwnRow, Reload::kByHand, "by its own row (mtar21rows.h); by hand on our server 2026-12-23"},
    {"PP-19", "PDW", Held::kOwnRow, Reload::kByHand, "by its own row (pp19rows.h); by hand on our server 2026-12-23"},
    {"M5K", "PDW", Held::kOwnRow, Reload::kByHand, "its plain and its extended magazine (m5krows.h); by hand on our server 2026-12-23 and 2026-12-25"},
    {"QBB-95", "LMG", Held::kOwnRow, Reload::kByHand, "by its own row (qbbrows.h); by hand on our server 2026-12-23"},
    {"MG36", "LMG", Held::kOwnRow, Reload::kByHand, "by its own row (mg36rows.h); by hand on our server 2026-12-23"},
    {"L86A2", "LMG", Held::kOwnRow, Reload::kByHand, "by its own row (l86rows.h); by hand on our server 2026-12-23"},
    {"LSAT", "LMG", Held::kOwnRow, Reload::kBelt, "a belt, its box under it (lsatrows.h); by hand on our server 2026-12-23"},
    {"MK3A1", "Shotgun", Held::kOwnRow, Reload::kByHand, "its front grip slid forward lets the drum go (mk3a1rows.h); by hand on our server 2026-12-23"},
    {"SPAS-12", "Shotgun", Held::kOwnRow, Reload::kByHand, "the pump by hand, shells one at a time (spasrows.h, #77, 2026-12-23)"},
    {"QBU-88", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "by its own row (qburows.h); by hand on our server 2026-12-23"},
    {"SKS", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "by its own row (sksrows.h); by hand on our server 2026-12-23"},
    {"M417", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "by its own row (m417rows.h); by hand on our server 2026-12-23"},
    {"L96", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "by its own row (l96rows.h), its bolt turnbolt's; by hand on our server 2026-12-23"},
    {"JNG-90", "Sniper rifle", Held::kOwnRow, Reload::kByHand, "by its own row (jngrows.h), its bolt turnbolt's; by hand on our server 2026-12-23"},
    {"93R", "Sidearm", Held::kOwnRow, Reload::kByHand, "by its own row (m93rrows.h); by hand on our server 2026-12-23"},
    {"MP412 Rex", "Sidearm", Held::kOwnRow, Reload::kByHand, "breaks open: latch, barrel, speedloader (mp412rows.h, cylinder.h; by hand on our server 2026-12-23)"},
};

inline const char* HeldWords(Held h) {
    switch (h) {
    case Held::kOwnRow: return "yes, its own fit";
    case Held::kLearned: return "yes, learned";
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

// In game (#107): the row of the gun in the hands, by the guns' table's name for it (recoilguns.h's Row::name, ammo::RowInSlot): the same name, or
// this table's with a word in brackets after it ("ACW-R (ACR)"). nullptr for a gun not here (a gadget, a launcher, the knife).
inline const Gun* Find(const char* name) {
    if (!name || !*name)
        return nullptr;
    const size_t n = std::strlen(name);
    for (const Gun& g : kGuns)
        if (std::strcmp(g.name, name) == 0 || (std::strncmp(g.name, name, n) == 0 && std::strncmp(g.name + n, " (", 2) == 0))
            return &g;
    return nullptr;
}

// The few words said beside the barrel when it comes into the hands (worldmarks.cpp's notice), for a gun the hands don't fully know: its reload is the
// game's, or by hand but not yet shown on a server. "" for one that's done.
inline const char* Limit(const Gun& g) {
    switch (g.reload) {
    case Reload::kGame: return "GAME RELOAD ONLY";
    case Reload::kUntried: return "HAND RELOAD UNTRIED";
    default: return "";
    }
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
