<p align="center">
  <img src="pictures/rifle_flash.png" alt="The M416's muzzle flash at the end of the barrel, the picture for each eye side by side" width="100%">
</p>

<p align="center">
  <b>Play the Battlefield 3 campaign in virtual reality, and play together on your own private server</b><br>
  A picture for each eye, your head moving the view, the gun in your own hands, and other VR players' heads and hands.
</p>

<p align="center">
  <img alt="Based on BF3 VR 0.2.2-prealpha" src="https://img.shields.io/badge/based%20on-0.2.2--prealpha-f5871f">
  <img alt="Together: pre-alpha" src="https://img.shields.io/badge/together-pre--alpha-f5871f">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows%2010%2F11-2b3035">
  <img alt="Headset: SteamVR" src="https://img.shields.io/badge/headset-SteamVR%20%2F%20OpenXR-2b3035">
  <img alt="Campaign and private VU servers" src="https://img.shields.io/badge/mode-campaign%20%2B%20private%20VU%20servers-2b3035">
</p>

---

## About

This is a fork of **[BF3 VR: The Great Destroyer](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer)**
by criminalvictory, the fan-made VR mod for the Battlefield 3 campaign. Everything the campaign mod does is here unchanged.
This fork adds **VR together**: the same mod in a [Venice Unleashed](https://veniceunleashed.net) (VU) client on a private
server you host, where every player sees the VR players' head turns, hands and guns.

Requires your own copy of Battlefield 3 on PC. The mod ships only its own code.

**On this page:** [Features](#features) · [Status](#status) · [Requirements](#requirements) ·
[Play the campaign](#play-the-campaign) · [Play together](#play-together-multiplayer) · [Host your own server](#host-your-own-server) ·
[Controls](#controls) · [Safety](#safety) · [For developers](#for-developers) · [Credits](#credits)

## Features

**See it in VR**
- True 3D: the game draws a separate picture for each eye, 106 degrees wide.
- Your head moves the view: look around, lean, duck and peek. Cutscenes and rides stay in 3D.
- Scopes that really magnify, inside the scope's own glass; muzzle flashes and casings from the gun you hold.
- A flat view on the monitor for streaming (OBS, Discord).

**Your hands**
- The gun is in the hand that holds it, pointing where you point it; either hand, or both on a rifle.
- Reloading by hand on every known gun: magazines from your belly, charging handles, bolt releases, belts and lids on the
  machine guns, rockets into the launchers.
- Holsters on your shoulders, guns picked up off the ground by reaching for them, recoil and controller rumble per gun.
- Quick-time events and scripted prompts by squeezing a grip.

**Together (new in this fork)**
- The mod runs in a VU client on your own unlisted, passworded server, in a **together mode** that switches off everything
  that would change the game for others (god mode, faster bullets, recoil-data changes, written round counts).
- **Everyone sees each VR player:** head turn, lean, both arms bent to where the controllers are, the gun in the right hand.
  Players without VR see it too.
- **Reloading by hand, set by the server:** magazines out and in, the rounds kept in your pouch by the server; an empty gun stays
  empty until your hand reloads it.
- **Feel it:** a hit taken buzzes both hands; the game's own rumble (explosions near) goes to the controllers.
- **The HUD where you look for it** (`[together] wrist_panels = 1`): glance at the inside of your left wrist for the minimap,
  at your gun's magazine for the rounds, the magazines left and your grenades, and hold a hand flat at your brow, as when
  scanning the distance, for the round's objectives (`scout_look = 0` switches those off), your squad (green), your team (blue) and the enemies spotted
  (orange). A cross marks where your shot hit an enemy, red for a kill; a kill's points come up beside the barrel's end; the button for a vehicle, a
  kit or an M-COM is on the thing itself. BF3's squad list, kill feed, chat, crosshair and name tags are then out of your view.
- Menus on a 16:9 flat screen in the headset, pointed at with the right controller; red bands in the picture when the game's
  window has lost the focus (its keys then go nowhere).
- One folder and one double-click to join (**`Join BF3 VR.bat`** plus the host's link), one script to host
  (`server\vu-server.ps1`), bots optional.

## Screenshots

<table>
  <tr>
    <td><img src="pictures/rifle_flash.png" alt="The M416's muzzle flash, both eyes side by side"></td>
    <td><img src="pictures/m16_top_handle.png" alt="An M16 with its carrying handle held in VR, a gloved hand on the grip and the other under the handguard"></td>
    <td><img src="pictures/pistol_fireball.png" alt="Six frames of a pistol shot, the fireball coming from the muzzle"></td>
  </tr>
</table>

## Status

**Pre-alpha: expect rough edges.** The campaign side is BF3 VR 0.2.2-prealpha as its author released it; god mode is on by
default there, on purpose, for testing ([why](README-CAMPAIGN.md#pre-alpha-please-read)).

| Campaign mission | In VR |
| --- | --- |
| Semper Fidelis | Being played: jumps, climbs and fights on the grips, the pistol by hand; the M1014, AKS-74u and UMP-45 by hand are new and not yet played through in the headset |
| Operation Swordbreaker | Played with the M4A1 and its holo sight; the Mk11 with its scope, the M249 and the AT4 on the roof are newer |
| Rock and a Hard Place | Played from start to end in VR, every gun of it by hand |
| Comrades, The Great Destroyer | Parts played (the opening drive; up to the train) |
| The others | Not played in VR yet |

The full mission list and what to expect: [README-CAMPAIGN.md](README-CAMPAIGN.md#what-to-expect-mission-by-mission).

| Together | State (2026-12-27) |
| --- | --- |
| The mod in a VU client on your server | Played in the headset (last in December 2026, Metro Rush with bots): picture, deploying, shooting, reloading by hand |
| Your own hands and gun on a server | In your hands; every primary gun shoots where it points on the monitor ([WEAPONS.md](docs/WEAPONS.md)), the headset's check is next |
| Others seeing your head, hands and gun | Seen in the headset on a test body; it jittered there, likely the broken camera, fixed since |
| Two real VR players at once | **Not tested yet** |

## Requirements

- Windows 10 or 11 and a VR-capable PC (made on an RTX 3080).
- **Battlefield 3** for PC (EA app or Steam), started once the normal way.
- **SteamVR** with a headset and thumbstick controllers: Quest 3 or 2 (Steam Link, Virtual Desktop, Quest Link / Air
  Link), Valve Index, Steam Frame and others.
- To play together: **[Venice Unleashed](https://veniceunleashed.net)**, installed and signed in once.

## Play the campaign

The campaign mod is the original's; its full walk-through (connecting the headset, the first start, uninstalling) is in
**[README-CAMPAIGN.md](README-CAMPAIGN.md#download-and-play)**. In short:

1. **Get the mod**: the original's [releases page](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/releases),
   or build this fork ([For developers](#for-developers)). Unblock the zip (Properties, Unblock), Extract All to a folder of
   your own.
2. **Connect the headset** to SteamVR, set to 72 Hz.
3. Double-click **`Start BF3 VR.bat`** and leave its window open. In Battlelog click **PLAY CAMPAIGN**.
4. **Put the headset on as the level starts**, look straight ahead and hold the right stick's click for 1 s to recenter.

## Play together (multiplayer)

Each VR player needs the **together package** (`bf3vr-together.zip`: the mod, its injector and **`Join BF3 VR.bat`**) and
the **join link** from the host (`vu://join/<server id>/<password>`).

1. **Build the package** ([For developers](#for-developers): `build.bat`, then `tools\package-together.ps1`) and unzip
   `build\bf3vr-together.zip` anywhere (not into the game's folder).
2. **Connect the headset** to SteamVR. Close VU if it's open.
3. Double-click **`Join BF3 VR.bat`** and paste the host's link. It adds the server to `bf3vr.ini`, starts SteamVR, the mod's
   injector and VU; the mod loads when VU's window opens.
4. **Pick your soldier and deploy.** The others see your head, hands and gun; you see theirs.

> [!NOTE]
> On a server your hands reload and the server sets the rounds: a magazine out puts its rounds back in your pouch, one pushed
> home fills the gun at once (never fuller than the game's own reload), and an empty gun stays empty until you reload it (the
> server keeps your spare rounds while you play in VR, so the game never reloads by itself). **B held** (half a second) is
> the game's own reload, in the gun's own time. Take a dropped kit by its grip, with the hand, or hold the left X at it; quick-time events are off.

**The deploy screen in VR:** after a death the headset shows a flat screen with the deploy screen; point at it with the right
controller and click with its trigger (spawn point, kit, weapons, DEPLOY). The VR view comes back as you spawn. **Hold the
right B for 0.7 s** to switch between the flat screen and the VR view yourself (any other menu: the scoreboard, the round's
end; with a gun in hand B is the gun's, see [Controls](#controls)). On the
**CUSTOMIZE** tab the soldier on the right moves as your mirror image: head, lean, hands and rifle.

## Host your own server

You host a private VU server on your own PC; the [full guide](docs/TOGETHER.md#host-your-own-server) has every step, bots and
port forwarding. In short, in PowerShell from this repository:

1. **Once:** install VU, activate BF3 for VU (Start menu: *Activate BF3*), and create a **server key** on
   [veniceunleashed.net/keys](https://veniceunleashed.net/keys).
2. **Set up**: `server\vu-server.ps1 setup -KeyPath <your server.key>` (random game and admin passwords, written to the server
   folder, never shown), then `server\vu-server.ps1 mod bfvr-sync` (the mod that shows the VR players to everyone).
3. **Start**: `server\vu-server.ps1 start`, then save the `Server GUID` the server window prints as `server-guid.txt` in the
   server folder (`Documents\Battlefield 3\Server`).
4. **Invite**: `server\vu-server.ps1 invite` writes the join link to `invite.txt` there. It holds the password: send it
   privately.
5. Friends outside your network: forward UDP 7948 and 25200 to the server PC. Bots: [fun-bots](docs/TOGETHER.md#bots).

The server is always started **unlisted and with a password**; `server\vu-server.ps1 status` checks the running server's
password.

## Controls

The basics on every controller; the full tables (Quest, Index, Steam Frame, other controllers, scripted prompts, every gun
by hand) are in [README-CAMPAIGN.md](README-CAMPAIGN.md#controls).

![Quest 3 controllers in BF3 VR together: what each button and gesture does on a server](docs/img/quest3-controls-together.svg)

### Your body, and what the others see

Reach for a shoulder to draw or put away a gun, for your belly for a magazine. On a server the others see your head, your lean,
both hands and your gun.

![Your body in BF3 VR together: the reach zones, and what the other players see of you](docs/img/body-together.svg)

| | |
| --- | --- |
| Right / left trigger | Fire the gun in that hand (on a charging handle or slide: grab it) |
| B or trigger, a pistol open on its slide stop with a fresh magazine in | Drop the slide (the thumb on the slide stop); fire again once the trigger is let go |
| Grip | Hold a gun; let go and it drops. The other grip at its front: both hands |
| Grip at your belly | A fresh magazine (or rocket, shell, 40 mm round) |
| Grip at a shoulder / open hand there | Draw the gun kept there / put the gun in your hand away |
| Left stick | Walk the way your head faces; click: sprint |
| Right stick | Turn; flick down: crouch (hold: prone); flick up: stand. Click: jump; hold 1 s: recenter |
| **On a server** (together mode) | |
| B (right), a gun in hand | Tap: drop the magazine. Hold half a second: the game's own reload (launchers too) |
| B (right), no gun in hand | Hold 0.7 s: the flat screen or the VR view |
| A (right) | Tap: the fire mode; in a vehicle: the next seat. Hold: the game's own reload |
| X (left) | Use (doors, prompts) |
| Y (left) | The game's menu, and back |
| Grip at your right chest | A grenade: pull its pin with the other hand (or your teeth), throw it, let go. There's no quick throw |
| Grip at the sling, the right hip, the left chest, a shoulder | The rifle, the pistol, the knife, your gadgets: no button switches weapons |
| **In the campaign** | |
| X (left, Quest) | Drop the magazine; hold: the game's own reload |
| Y (left, Quest) | Use (doors, prompts); hold 0.7 s: switch weapon |
| **Both** | |
| Menu button (left, Quest) | Hold: the scoreboard (Index: press the left trackpad) |
| Left hand held out ahead, its trigger | Spot: marks the enemy you're looking at |
| A fast jab of the gun hand forward | The quick knife |
| Grip at the left side of your chest | Draw the knife (with `[together] holsters=1`) |
| Look at your left wrist | The minimap (together, `wrist_panels = 1`, the default) |
| Look at your gun's magazine | Rounds loaded, magazines left, grenades (not while aiming down the sights) |
| A hand flat at your brow | A marker at each of the round's objectives where it is (Conquest's flags, Rush's M-COMs), with its distance; one out of your view waits at its edge with an arrow; your squad, your team and the spotted enemies |

There's no aim button: bring the gun up to your eye and look through its sights. Keyboard: **F8** VR or flat view, **F9**
recenter, **End** god mode (campaign only), **Home** one eye or both on the monitor.

## Safety

> [!IMPORTANT]
> **The campaign mod is for the single-player campaign only.** The injector and the mod refuse any other Battlefield 3 start
> (multiplayer, co-op) by themselves; close the game before you play online. Never try to get round it: loading anything into
> the game on official servers can get your account banned.
>
> **Together mode is for your own private VU server only:** unlisted, with a password, with players who know about the mod.
> The mod loads only for servers listed in your `bf3vr.ini`. Never use it on public VU servers.

Nothing runs beside Battlefield 6 or other games with EasyAntiCheat: the scripts refuse while they run.

## For developers

Needs Visual Studio with the C++ workload (it brings CMake and Ninja).

```
build.bat                          # build\bf3vr.dll, build\injector.exe and the tests
tools\package-together.ps1         # build\bf3vr-together(.zip): the package VR players join with
```

| Where | What |
| --- | --- |
| `src/` | The mod (C++20, x86). Together mode: `together.h` (the guard), `togetherpolicy.h` (what runs on a server), `posewire.h` and `posebridge.cpp` (the pose for the others), `gamebase.h` |
| `injector/` | Loads the mod: into the campaign, or with `--together` into a VU client joining one of your servers |
| `together/` | `Join BF3 VR.bat`, `join.ps1` and the package's README |
| `server/` | `vu-server.ps1` (host, invite, join), the server folder's template, and the VU mod `mods/bfvr-sync` (Lua: the relay, the IK, the test bench) |
| `docs/TOGETHER.md` | How together works, hosting, bots, the test bench, what's open |
| `tools/` | Tests (`togethertest`, `posewiretest` and the original's), packaging, the original's tools |

The original's developer notes (running from source, how the campaign mod works) are in
[README-CAMPAIGN.md](README-CAMPAIGN.md#for-developers); every change of the campaign mod is in [CHANGELOG.md](CHANGELOG.md).
This fork's work is on the `vu/main` branch; `main` follows the original.

## Credits

- **[criminalvictory](https://github.com/criminalvictory)**: author of
  [BF3 VR: The Great Destroyer](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer), the whole campaign
  mod this fork is built on, with its contributors (listed in [README-CAMPAIGN.md](README-CAMPAIGN.md#contributors-and-credits)).
- **[DanInDev](https://github.com/DanInDev)**: the together fork (together mode, the pose bridge, the `bfvr-sync` server mod,
  hosting and joining), alongside [BF4-VR](https://github.com/DanInDev/bf4-vr).
- **[Venice Unleashed](https://veniceunleashed.net)**: the BF3 server platform and Lua API the together mode runs on.
- **[fun-bots](https://github.com/Joe91/fun-bots)** (optional bots) and its way of aiming bots, which settled this fork's
  yaw convention.
- Built with the [OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) (Apache 2.0) and
  [MinHook](https://github.com/TsudaKageyu/minhook) (BSD 2-clause); see [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

## Licence

The mod's own code is under the [MIT licence](LICENSE) (criminalvictory and contributors): use it, change it and share it,
keeping the copyright line and the licence text with it. The libraries keep their own licences. The licence covers this
project's own code only, not the game or its files.

## Disclaimer

A fan project, not affiliated with or endorsed by Electronic Arts, DICE or the Venice Unleashed team. Battlefield is a
trademark of Electronic Arts. You need your own copy of Battlefield 3; the mod ships only its own code and contains no game
files.
