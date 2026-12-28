# Set up BF3 VR multiplayer, step by step

This guide takes you from nothing to playing Battlefield 3 multiplayer in VR against bots, on a private server on your own PC.
Friends can join it later.

**Someone already sent you a join link and the mod's folder?** Skip to [Join a friend's server](#join-a-friends-server).

> [!IMPORTANT]
> This is a pre-alpha for **private servers only**. Never use it on official Battlefield 3 servers or on public Venice Unleashed
> servers: you could be banned. Close Battlefield 6 and any other game with EasyAntiCheat before you start.

## What you need

| | |
| --- | --- |
| **PC** | Windows 10 or 11 and a strong graphics card (the mod is made on an RTX 3080) |
| **Game** | Battlefield 3 for PC, EA app or Steam, started once the normal way |
| **Headset** | One that works with SteamVR and has thumbstick controllers: Quest 2 or 3, Valve Index and others |
| **[SteamVR](https://store.steampowered.com/app/250820/SteamVR/)** | Free on Steam |
| **[Venice Unleashed](https://veniceunleashed.net)** (VU) | Free. It runs the private servers. Install it and sign in once |
| **[Visual Studio](https://visualstudio.microsoft.com/downloads/)** | The free Community edition, with **Desktop development with C++** ticked in its installer |

Visual Studio is needed because there is no ready-made download of this fork yet: you build the mod once yourself, with one
double-click.

## 1. Get the mod

1. On the [project's page](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer), click **Code**, then **Download ZIP**.
2. Right-click the zip, **Properties**, tick **Unblock** if it's there, **OK**. Then **Extract All** to a folder of your own, such as
   `C:\Games`. Below, this is called the **project folder**: the one with `build.bat` in it.
3. Double-click **`build.bat`** and wait for the line that starts with `Built:`.
4. Open PowerShell in the project folder: right-click an empty spot in the folder, **Open in Terminal**. Paste this first:
   ```powershell
   Set-ExecutionPolicy -Scope Process Bypass
   ```
   Windows blocks scripts by default. This allows them in this window only, so paste it again whenever you open a new one.
5. Make the folder you play from:
   ```powershell
   tools\package-together.ps1
   ```
   It makes `build\bf3vr-together.zip`. Unzip that to a folder of its own, such as `C:\Games\BF3 VR`. Not into the game's folder.

## 2. Set up your server (once)

1. **Activate the game for VU:** with the EA app open and signed in, open the Start menu and run **Activate BF3**.
2. **Get a server key:** sign in at [veniceunleashed.net/keys](https://veniceunleashed.net/keys) and create one. It downloads as
   `server.key`. Keep it to yourself.
3. **Create the server.** In the PowerShell window from step 1:
   ```powershell
   server\vu-server.ps1 setup -KeyPath $env:USERPROFILE\Downloads\server.key
   server\vu-server.ps1 mod bfvr-sync
   ```
   The first line makes the server's folder, `Documents\Battlefield 3\Server`, with random passwords. The second adds the part that
   shows VR players to each other.
4. **Add bots:** download [fun-bots 3.6.0](https://github.com/Joe91/fun-bots/archive/refs/tags/V3.6.0-release.zip), unzip it into
   `Documents\Battlefield 3\Server\Admin\Mods` and rename its folder to `fun-bots`, so that `fun-bots\mod.json` is there. Then:
   ```powershell
   server\vu-server.ps1 bots
   ```
5. **Pick Rush (optional).** The server starts with Team Deathmatch on Operation Métro. For Rush, open
   `Documents\Battlefield 3\Server\Admin\MapList.txt` and make its line:
   ```
   MP_Subway RushLarge0 1
   ```
6. **Start the server:**
   ```powershell
   server\host.ps1 -NoDirectory -Difficulty easy
   ```
   If Windows asks about the firewall, allow **private networks** only.
7. **Save the server's ID:** the server's window shows `Server GUID:` and 32 letters and digits. Copy those into a new text file named
   `server-guid.txt` in `Documents\Battlefield 3\Server`.
8. **Make your join link:**
   ```powershell
   server\vu-server.ps1 invite
   ```
   The link is now in `invite.txt` in the server's folder. The server's password is inside it, so never post it in public.

## 3. Play

1. Connect your headset to SteamVR and set it to 72 Hz.
2. Start the server if it isn't running (step 2.6), and close the VU game window if one is open.
3. In the folder you play from, double-click **`Join BF3 VR.bat`** and paste your link.
4. Pick your soldier. A flat screen shows the menu: point with the right controller, click with its trigger, and press **DEPLOY**.
5. Hold the right stick's click for 1 second to recenter.

The controls are in the [README](../README.md#controls).

**Next time** it's three things: connect the headset, start the server, run `Join BF3 VR.bat`.

**Done playing?** Close the game, then run `server\vu-server.ps1 stop`.

## Join a friend's server

You need Battlefield 3, SteamVR and Venice Unleashed from [the list above](#what-you-need), but no Visual Studio, server or key.

1. Run **Activate BF3** from the Start menu once, with the EA app open and signed in.
2. Get two things from your friend: **`bf3vr-together.zip`** and the **join link** (it starts with `vu://join/`).
3. Unblock the zip (right-click, **Properties**, **Unblock**) and unzip it to a folder of your own, not the game's.
4. Follow [Play](#3-play) from there, without the server.

## Invite friends to yours

1. Send them your `build\bf3vr-together.zip`, and the link from `invite.txt` in a private message.
2. If they aren't on your home network, forward **UDP 7948** and **UDP 25200** on your router to your PC.

Everyone should use a zip from the same build. Friends without VR can join too, and they see your head, hands and gun move.

> [!NOTE]
> Two people in VR at the same time hasn't been tested yet. If you try it, please
> [tell us how it went](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues).

## Change the bots

```powershell
server\vu-server.ps1 difficulty medium
```

The levels are `peaceful` (they never attack you), `easy`, `medium`, `hard` and `extreme`. The server has to be running.

## Something isn't working

| What you see | What to do |
| --- | --- |
| "running scripts is disabled on this system" | Paste `Set-ExecutionPolicy -Scope Process Bypass` into that PowerShell window first |
| `build.bat` stops with an error | Open the Visual Studio Installer, **Modify**, and check that **Desktop development with C++** is ticked |
| `injector.exe is missing`, or your antivirus complains | Antivirus programs distrust mods that load into a game. The [campaign guide](../README-CAMPAIGN.md#install-once) says how to exclude just this one folder. Don't switch your antivirus off |
| "Venice Unleashed is open: close it first" | Close the VU game window, then run `Join BF3 VR.bat` again |
| VU opens and closes again right away | Run `Join BF3 VR.bat` once more |
| The game doesn't react, or red bands show in the picture | The game's window lost the focus: click into it once on the monitor |
| No bots | They come once you have joined. Check that `Admin\Mods\fun-bots\mod.json` exists, then restart the server |
| Something about the server | `server\vu-server.ps1 status` shows what is set up and what is missing |
| Low frame rate, or no picture in the headset | See the campaign guide's [Troubleshooting](../README-CAMPAIGN.md#troubleshooting) |

**Still stuck?** Double-click **`Make a report.bat`** in the folder you play from. It makes a zip in `reports` with the logs, and takes out
passwords, links and your Windows name. Attach it to a
[new issue](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues) and say what you did and what happened.

## More

How it all works, every server command and the test bench: [TOGETHER.md](TOGETHER.md). A server on a separate machine:
[MULTIPLAYER.md](MULTIPLAYER.md#a-dedicated-server-machine-m1).
