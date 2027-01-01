# Set up BF3 VR multiplayer, step by step

This guide takes you from nothing to playing Battlefield 3 multiplayer in VR against bots, on a private server on your own PC.
Friends can join it later.

**Someone already sent you a join link?** Skip to [Join a friend's server](#join-a-friends-server).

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

## 1. Get the mod

1. Download **`bf3vr-multiplayer.zip`** from the [Releases page](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/releases): the newest one, under **Assets**.
2. Right-click the zip, **Properties**, tick **Unblock** if it's there, **OK**.
3. **Extract All** to a folder of its own, such as `C:\Games\BF3 VR`. Not into the game's folder. This is the folder you **play from**.

If your antivirus takes `injector.exe` away, see [Something isn't working](#something-isnt-working).

## 2. Set up your server (once)

Do this in the folder from part 1, the one with `bf3vr_launcher.exe` in it. There is nothing more to download but the bots.

1. **Open PowerShell there:** right-click an empty spot in the folder, **Open in Terminal**. Paste this first:
   ```powershell
   Set-ExecutionPolicy -Scope Process Bypass
   ```
   Windows blocks scripts by default. This allows them in this window only, so paste it again whenever you open a new one.
2. **Activate the game for VU:** with the EA app open and signed in, open the Start menu and run **Activate BF3**.
3. **Get a server key:** sign in at [veniceunleashed.net/keys](https://veniceunleashed.net/keys) and create one. It downloads as
   `server.key`. Keep it to yourself.
4. **Create the server.** In that PowerShell window:
   ```powershell
   server\vu-server.ps1 setup -KeyPath $env:USERPROFILE\Downloads\server.key
   server\vu-server.ps1 mod bfvr-sync
   ```
   The first line makes the server's folder, `Documents\Battlefield 3\Server`, with random passwords. The second adds the part that
   shows VR players to each other.
5. **Add bots:** download [fun-bots 3.6.0](https://github.com/Joe91/fun-bots/archive/refs/tags/V3.6.0-release.zip), unzip it into
   `Documents\Battlefield 3\Server\Admin\Mods` and rename its folder to `fun-bots`, so that `fun-bots\mod.json` is there. Then:
   ```powershell
   server\vu-server.ps1 bots
   ```
6. **Start it from the launcher:** open `bf3vr_launcher.exe` and go to **Host**. Under **The game**, pick the map, the mode, the
   tickets, how many bots and how good they are. Then press **Start session**. If Windows asks about the firewall, allow **private
   networks** only. Leave the windows that open alone: one of them is the server.
7. **Save the server's ID:** the server's window shows `Server GUID:` and 32 letters and digits. Copy those into a new text file named
   `server-guid.txt` in `Documents\Battlefield 3\Server` (the **Folder** button opens it).
8. **Get your join link:** press **Copy invite** in the launcher. The server's password is inside the link, so never post it in public.

## 3. Play

1. Connect your headset to SteamVR and set it to 72 Hz.
2. Start the server if it isn't running (launcher, **Host**, **Start session**), and close the VU game window if one is open.
3. In the folder you play from, double-click **`Join BF3 VR.bat`** and paste your link.
4. Pick your soldier. A flat screen shows the menu: point with the right controller, click with its trigger, and press **DEPLOY**.
5. Hold the right stick's click for 1 second to recenter.

The controls are in the [README](../README.md#controls).

**Next time** it's three things: connect the headset, start the server, run `Join BF3 VR.bat`.

**Done playing?** Close the game, then press **Stop** on the launcher's Host page.

## Join a friend's server

You need Battlefield 3, SteamVR and Venice Unleashed from [the list above](#what-you-need), but no server or key.

1. Run **Activate BF3** from the Start menu once, with the EA app open and signed in.
2. [Get the mod](#1-get-the-mod), the same version your friend has.
3. Get the **join link** from your friend (it starts with `vu://join/`).
4. Follow [Play](#3-play) from there, without the server.

## Invite friends to yours

1. Send them this guide, and your join link (**Copy invite** in the launcher) in a private message.
2. If they aren't on your home network, forward **UDP 7948** and **UDP 25200** on your router to your PC (or the ones you picked under **Advanced**).

Everyone should use the same version of the mod. Friends without VR can join too, and they see your head, hands and gun move.

> [!NOTE]
> Two people in VR at the same time hasn't been tested yet. If you try it, please
> [tell us how it went](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues).

## Change the game

Everything is on the launcher's **Host** page, and it remembers your choices:

| Button | What it does |
| --- | --- |
| **Map** and **mode** | The next round's. Only maps you have installed and the bots can play are listed |
| **Tickets** | How long a round lasts, from 25% to 400% of the game's own. From the next round |
| **Number of bots** | 0 to 120. Up to 24 are all your enemies; with more, both teams get bots. Above 64 the server starts to lag, even on a fast PC. If you go higher while playing, press **New round** to get them all |
| **Bots** | How good they are: peaceful (they never attack you), easy, medium, hard, extreme. At once |
| **New round** | Ends the round for everyone and starts the next, with what you picked |

Health, recoil and suppression are under **Settings**, **Hosting**. Keep the Host page open for those to reach the server.

**Game password** (on the Host page) is on from the start, with a random password. Type your own (12 to 32 letters and digits) and press
**Set**, or press **New random one**. Old invite links then stop working, so send your friends a new one. The password is never shown.
You can tick it off, but then anyone who finds your server can join. BF3 VR Multiplayer is in early development and has no security
guarantees yet, so we recommend leaving it on.

**Advanced** (a button on the Host page) has the settings most people never need:

| Setting | Good to know |
| --- | --- |
| **Server folder** | Where the server's files are, if you moved them or have more than one server. Stop the server first |
| **Ports** | Change them if something else uses them. Stop the server first. Friends outside your home need both UDP ports forwarded; never forward the admin port |

## Something isn't working

| What you see | What to do |
| --- | --- |
| "running scripts is disabled on this system" | Paste `Set-ExecutionPolicy -Scope Process Bypass` into that PowerShell window first |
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
