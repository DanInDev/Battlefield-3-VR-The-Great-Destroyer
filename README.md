<p align="center">
  <img src="pictures/rifle_flash.png" alt="The M416's muzzle flash at the end of the barrel, the picture for each eye side by side" width="100%">
</p>

<h1 align="center">BF3 VR Multiplayer</h1>

<p align="center">
  <b>Play Battlefield 3 multiplayer in virtual reality, on your own private server, with bots and friends.</b>
</p>

<p align="center">
  <img alt="Pre-alpha" src="https://img.shields.io/badge/status-pre--alpha-f5871f">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows%2010%2F11-2b3035">
  <img alt="Headset: SteamVR" src="https://img.shields.io/badge/headset-SteamVR-2b3035">
  <img alt="Private servers only" src="https://img.shields.io/badge/servers-private%20only-2b3035">
</p>

This is a fork of **[BF3 VR: The Great Destroyer](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer)** by
criminalvictory, the VR mod for the Battlefield 3 campaign. This fork adds **multiplayer**, through
[Venice Unleashed](https://veniceunleashed.net) (VU), the fan-made platform for private Battlefield 3 servers.

## Start here

| I want to... | Go to |
| --- | --- |
| **Try multiplayer in VR** against bots | **[The setup guide](docs/SETUP.md)**, three steps |
| **Join a friend** who sent me a link | [Join a friend's server](docs/SETUP.md#join-a-friends-server) |
| **Host for friends** | [Hosting](docs/HOSTING.md) |
| **Play the campaign** in VR | [The original mod's guide](README-CAMPAIGN.md#download-and-play) and [download](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/releases) |
| Know the buttons | [Controls](#controls) |
| Work on the mod | [For developers](#for-developers) |

**You need:** Battlefield 3 on PC, a headset that works with SteamVR (Quest, Index and others), and a strong graphics card. For
multiplayer also Venice Unleashed, which is free.

> [!NOTE]
> **[Download the newest version](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/releases)** (`BF3-VR-Setup.exe`). The [setup guide](docs/SETUP.md) is short.

## What you can do

- **Hold your gun in your hands** and aim it by eye, with scopes that really magnify.
- **Reload by hand:** drop the magazine, take a new one from your belly, push it in.
- **Reach for your gear:** rifle, pistol, knife, grenades and gadgets each have a place on your body.
- **Play the objectives:** arm M-COMs, capture flags, get revived, earn points.
- **Check your wrist** for the map, and hold a hand to your brow to see the objectives and your team.
- **Be seen:** the other players see your head, hands and gun move, even if they don't play in VR.

## What works, and what doesn't yet

This is a **pre-alpha**: expect rough edges.

| | |
| --- | --- |
| Playing on your own server with bots | Works, played in the headset (Rush on Operation Métro) |
| Shooting, reloading by hand, deploying, objectives | Works |
| Others seeing your head, hands and gun | Works on test bodies, still being improved |
| Two or more people in VR at once | **Not tested yet** |

## Controls

On a server, shown for Quest 3 controllers:

![Quest 3 controllers in BF3 VR Multiplayer: what each button and gesture does on a server](docs/img/quest3-controls-together.svg)

**The basics**

| | |
| --- | --- |
| Left stick | Walk; click to sprint |
| Right stick | Turn; click to jump; flick down to crouch (hold: prone), flick up to stand; hold the click 1 s to recenter |
| Grip | Hold a gun. Add the other hand at the front for a steady aim |
| Trigger | Fire |
| Right B | Tap: drop the magazine. Hold half a second: the game's own reload |
| Right A | Tap: fire mode, or the next seat in a vehicle |
| Left X | Use: M-COMs, doors, vehicles. Hold it at a dropped kit to swap yours |
| Left Y | The game's menu |

**Your gear is on your body:** reach there and squeeze the grip.

| Reach for | You get |
| --- | --- |
| Your belly | A fresh magazine, rocket or shell |
| The sling on your chest | Your rifle |
| Your right hip | Your pistol |
| Your left chest | Your knife |
| Your right chest | A grenade: pull the pin with the other hand or your teeth, then throw |
| Your shoulders | Your gadgets |

![Your body in BF3 VR Multiplayer: the reach zones, and what the other players see of you](docs/img/body-together.svg)

**Gestures**

| Do this | To |
| --- | --- |
| Look at the inside of your left wrist | See the map |
| Hold a flat hand at your brow | See the objectives, your team and spotted enemies |
| Look at your gun's magazine | See your rounds, magazines and grenades |
| Hold your left hand out and pull its trigger | Spot the enemy you're looking at |
| Jab your gun hand forward | Quick knife |

There's no aim button: bring the gun up to your eye. With no gun in hand, hold right B to switch between the flat screen and VR.
The keyboard has **F8** for that, **F9** to recenter and **Home** for one eye or both on the monitor.

The campaign's buttons differ a little: see [its controls](README-CAMPAIGN.md#controls), which also cover other headsets.

## Safety

> [!IMPORTANT]
> **Never use this on official Battlefield 3 servers or on public VU servers: you could be banned.** Multiplayer is for private
> servers running this mod, where everyone knows about it. They have a password unless the host turns it off, and there are no
> security guarantees yet. The mod only loads for the campaign and for servers you added
> yourself. Never try to get round that.

Close Battlefield 6 and other games with EasyAntiCheat first: the scripts refuse to run beside them. The full rules are in
[SAFETY.md](docs/SAFETY.md).

## Help and feedback

Look at [Something isn't working](docs/SETUP.md#something-isnt-working) first. Still stuck, or did you find a bug?
[Open an issue](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues) and attach the zip that **`Make a report.bat`** makes.

## For developers

Needs Visual Studio with the C++ workload (it brings CMake and Ninja). Work and pull requests go to the `dev` branch; `vu/main` holds the releases and `main` follows the original.

```
build.bat                          # build\bf3vr.dll, build\injector.exe and the tests
tools\package-together.ps1 -Installer  # build\BF3-VR-Setup.exe (Inno Setup 6) and build\bf3vr-multiplayer(.zip): what players install
```

| Where | What |
| --- | --- |
| `src/` | The mod (C++20, x86). Together mode: `together.h` (the guard), `togetherpolicy.h` (what runs on a server), `posewire.h` and `posebridge.cpp` (the pose for the others), `gamebase.h` |
| `injector/` | Loads the mod: into the campaign, or with `--together` into a VU client joining one of your servers |
| `together/` | `Join BF3 VR.bat`, `join.ps1` and the package's README |
| `server/` | `vu-server.ps1` (host, invite, join), the server folder's template, and the VU mod `mods/bfvr-sync` (Lua: the relay, the IK, the test bench) |
| [`docs/TOGETHER.md`](docs/TOGETHER.md) | How multiplayer works, server commands, the test bench, what's open |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md), [`docs/ROADMAP.md`](docs/ROADMAP.md) | How the code is laid out, and what comes next |
| `tools/` | Tests (`togethertest`, `posewiretest` and the original's), packaging, the original's tools |

The campaign mod's developer notes are in [README-CAMPAIGN.md](README-CAMPAIGN.md#for-developers), its changes in [CHANGELOG.md](CHANGELOG.md).

## Credits

- **[criminalvictory](https://github.com/criminalvictory)**: author of
  [BF3 VR: The Great Destroyer](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer), the whole campaign
  mod this fork is built on, with its contributors (listed in [README-CAMPAIGN.md](README-CAMPAIGN.md#contributors-and-credits)).
- **[DanInDev](https://github.com/DanInDev)**: the multiplayer fork (multiplayer, the pose bridge, the `bfvr-sync` server mod,
  hosting and joining), alongside [BF4-VR](https://github.com/DanInDev/bf4-vr).
- **[Venice Unleashed](https://veniceunleashed.net)**: the BF3 server platform and Lua API the multiplayer runs on.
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
