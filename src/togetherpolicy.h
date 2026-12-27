#pragma once

// Which of the mod's features may run where: the campaign (everything, as before) or a VU client on the player's own server (together.h).
// The table is bf3-vr docs/GD-AUTHORITY.md as code. Two facts decide it: a VU client has no campaign server inside its process (ammo,
// health, pickups and prompts that go through it find nothing there), and BF3 registers hits on the shooter's own client (any change to
// a gun's data on the client changes where its bullets hit others). Header only, nothing of Windows: tools/togethertest.cpp runs it.
// Wired at choke points (2026-12-01): each feature asks On(), which answers for the mode dllmain.cpp set at the start.

#include <atomic>

namespace togetherpolicy {

enum class Mode { kCampaign, kTogether };

enum class Kind {
    kLocal,       // only the VR player's own view or hands: runs anywhere
    kSync,        // local, and others should see it through the server mod's relay: runs anywhere
    kAuthority,   // game state the server owns: in together mode only through the game's own input or the server mod
    kOff,         // changes the game for everyone or gives an advantage: never in together mode, whatever bf3vr.ini says
    kCampaign,    // campaign scripts and the campaign's own server: there is none under VU
};

enum class Feature {
    kGodMode,            // god.cpp: health on the server's soldier and the client's
    kBulletSpeed,        // bulletspeed.h, ammo.cpp: FiringFunctionData InitialSpeed, shared by every soldier with that gun
    kRecoilData,         // recoilrun.cpp: the game's own GunSwayData rows taken out
    kRecoilDrawn,        // recoil.h: the drawn gun's kick, on top of the game's own
    kAmmoByHand,         // ammo.cpp, reload.cpp and the per-gun mechanisms: rounds written on the server's soldier
    kPickupsByHand,      // pickups.cpp: the server's interaction update hooked, the game's take called
    kUsePointServer,     // usepoint.h: ServerInteractionEntity used directly
    kUsePointKey,        // usepoint.h: the prompt's own key pressed
    kServerSoldiers,     // bodies.cpp: the campaign server's soldier table
    kQte,                // qte*.h: campaign quick-time events
    kLookAngles,         // aim.cpp: yaw and pitch written as a mouse would
    kWeaponCamera,       // camera.cpp: the gun on the controller
    kHands,              // hands.cpp, handpose.cpp, armik.h: the first-person arms
    kHeadMove,           // headmove.cpp: lean, duck, peek within the game's limit
    kEyeViews,           // views.cpp: the split-screen test as two eyes
    kScope,              // scopeview.cpp: the picture in the optic's glass
    kEffects,            // effects.cpp, casings.cpp, loose.cpp
    kFrameMemory,        // framemem.cpp: the allocator's free hooked (VU hooks the same function: 0x00418290)
    kFootsteps,          // footsteps.cpp: the animation list's pushes hooked (VU hooks the same functions: 0x00525740, 0x00525780)
    kMarkers,            // markers.cpp: the HUD's world markers hooked (VU hooks the same function: 0x0094AB90)
    // The original mod's own since 0.1.17 that this fork's together work does its own way (docs/UPSTREAM-SYNC.md: the campaign's as the original has
    // them, together mode's as this fork has them):
    kCampaignKnife,      // knifehand.h, knifehip.h, knifestrike.h, emptyhands.h: together's knife is itemrows.h's and HangStep's (hands.cpp)
    kGrenadesByHand,     // grenades.cpp: the grenade's data written on the campaign's server; together's throw goes through the server mod (#54)
    kVanKnock,           // vanknockrun.cpp: a campaign level's own van (Operation Swordbreaker)
    kCampaignGuns,       // skin.cpp's opt-in gun rows (KindOn): measured in the campaign, none tried on a server yet (weapon.txt "campaignguns 1")
    // The original's own since 0.2.0 (docs/UPSTREAM-SYNC.md): each hooks the game, writes to it, presses its keys or draws over what this fork draws there.
    kCampaignFixes,      // levelfix.cpp, stabkillrun.cpp: a level's stuck door, the knife's stab, on the campaign's own server
    kCampaignSeats,      // roofrun, tankrun, crewrun, takeoffrun, podrun, jetseat.h: the missions' tank and jet; together's seats are mountseat's and cockpit.h's
    kCampaignHud,        // gripprompts, controlwords, hudgame, nametags: the prompts' words and the HUD's names; together's are the wrist's and worldmarks'
    kCampaignMenus,      // vrmenu, menustate, menunav: the menu's laser and the VR SETTINGS panel; together's laser is flatlaser.h's
    kCampaignKeys,       // sprintlatch.h, fireselect.h: the stick's sprint kept, B's fire mode; together's B is StepB's
    kLadders,            // ladder.cpp: the campaign's ladders, by their places in its levels
    kChargesByHand,      // charges.cpp: a claymore's and the C4's data written, placed on the campaign's server
    kFloorGuns,          // floorgrab.h, twoholsters.h, holsternow.h: a dropped gun taken off the floor; together's go through the server mod
    kGameLights,         // lightmoverun, ownglowrun, pickupshinerun, thermalview, laserdot: hooks in the game's own lights
    kSolidWorld,         // solidrun.cpp, toygrabrun.cpp: the hands and the gun stopped by the world, its loose things pushed (rays never tried under VU)
    kCount
};

constexpr Kind KindOf(Feature f) {
    switch (f) {
    case Feature::kGodMode:
    case Feature::kBulletSpeed:
    case Feature::kRecoilData: return Kind::kOff;
    case Feature::kAmmoByHand:
    case Feature::kPickupsByHand:
    case Feature::kGrenadesByHand:
    case Feature::kChargesByHand:
    case Feature::kFloorGuns:
    case Feature::kUsePointServer: return Kind::kAuthority;
    case Feature::kServerSoldiers:
    case Feature::kCampaignKnife:
    case Feature::kVanKnock:
    case Feature::kCampaignGuns:
    case Feature::kCampaignFixes:
    case Feature::kCampaignSeats:
    case Feature::kCampaignHud:
    case Feature::kCampaignMenus:
    case Feature::kCampaignKeys:
    case Feature::kLadders:
    case Feature::kGameLights:
    case Feature::kSolidWorld:
    case Feature::kQte: return Kind::kCampaign;
    case Feature::kWeaponCamera:
    case Feature::kHands:
    case Feature::kHeadMove: return Kind::kSync;
    case Feature::kFrameMemory:  // local, but VU has its own hook on the same function: see Allowed()
    case Feature::kFootsteps:
    case Feature::kMarkers:
    case Feature::kRecoilDrawn:
    case Feature::kUsePointKey:
    case Feature::kLookAngles:
    case Feature::kEyeViews:
    case Feature::kScope:
    case Feature::kEffects:
    case Feature::kCount: return Kind::kLocal;
    }
    return Kind::kOff;
}

// May the feature run as the campaign build runs it? In together mode an authority feature runs only in its together form (the game's
// input or the server mod), never as the campaign's direct write: false here.
constexpr bool Allowed(Feature f, Mode m) {
    if (m == Mode::kCampaign)
        return true;
    if (f == Feature::kFrameMemory || f == Feature::kFootsteps || f == Feature::kMarkers)
        return false;  // VU hooks these functions itself: GD's byte check refuses them anyway, and VU's hook is never stacked on
    const Kind k = KindOf(f);
    return k == Kind::kLocal || k == Kind::kSync;
}

// The mode of this process, set once at the start (dllmain.cpp) before any feature runs.
inline std::atomic<int>& ModeStore() {
    static std::atomic<int> mode{static_cast<int>(Mode::kCampaign)};
    return mode;
}
inline void SetMode(Mode m) { ModeStore().store(static_cast<int>(m), std::memory_order_release); }
inline Mode Current() { return static_cast<Mode>(ModeStore().load(std::memory_order_acquire)); }
inline bool On(Feature f) { return Allowed(f, Current()); }
// The campaign's opt-in gun rows (skin.cpp's kOptIn numbers) tried on our server (the bench, 2026-12-18: tools\weaponrun.ps1 with each held by
// its own row, its body, weight and mechanics row named): the mod's in together mode by default (weapon.txt "serverguns 0": back to the learner).
// The 870 (1), the SCAR-H (2), the M98B (5), the AS Val (6), the F2000, G36C, SG 553, MP7 and P90 (7-11); not the Javelin (3) or the lone M320
// (4), which the learner holds (their campaign draws aren't multiplayer's to host): those only with "campaignguns 1". And the M9, MP-443, Glock 18 and
// .44 Magnum (12-15), and the ACR (16) and M27 IAR (17), measured on our server (m9rows.h, mp443rows.h, glock18rows.h, taurus44rows.h, acrrows.h, m27rows.h, l85a2rows.h, a91rows.h, svdrows.h, m39rows.h, m60rows.h, m40a5mprows.h, sv98rows.h, type88rows.h, usas12rows.h, pdwrrows.h, pp2000rows.h), never the campaign's.
constexpr bool ServerTriedRow(int optIn) {
    return optIn == 1 || optIn == 2 || (optIn >= 5 && optIn <= 50);
}
inline const char* ModeWords(Mode m) { return m == Mode::kTogether ? "together (a VU client on our own server)" : "the campaign"; }

}  // namespace togetherpolicy
