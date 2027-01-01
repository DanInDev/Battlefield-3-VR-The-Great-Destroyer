# Safety rules

Binding for everyone working in this fork, the agent included. They protect the owner's EA account, the Battlefield 6
install, the people who join our server and the project's standing. Taken from bf4-vr's `docs/SAFETY.md` and the
together work's ground rules (`docs/HANDOVER.md`).

## Where the mod may run

1. **The campaign, and Venice Unleashed servers that run bfvr-sync.** The original's guard stays: the injector and the DLL
   refuse anything but a Battlelog campaign start (`src/campaign.h`). The fork adds one case only: a VU client joined to a
   server named in `bf3vr.ini` `[together] servers` (`src/together.h`), which only the player adds (a join link, the
   launcher's Join). Never weaken either guard.
2. **Which servers** (the owner, 2026-12-06, widening the rule of 2026-12-01: "If there is rules stating that we are only
   local that is not the case"): our own, on this PC or on a dedicated machine elsewhere, and other hosts' servers that run
   bfvr-sync and that their host invited us to or put in the VR server directory (`docs/MULTIPLAYER.md`). Never official BF3
   multiplayer, never a VU server without bfvr-sync (its players haven't signed up for VR players). Servers stay unlisted
   in VU's own browser: VR players find them through our directory and launcher. The goal: a dedicated server, joined from
   this PC and by others through the launcher's browser; the first milestone a squad of VR players against bots, the
   ultimate 64 players all in VR. **Passwords** (the owner, 2026-12-06): the end goal is an open server anyone with a VR
   headset and a valid game can join; a server has a game password by default. **Changed by the owner, 2027-01-01:** the host may turn it off with
   the launcher's Game password switch, after a warning that BF3 VR Multiplayer is in early development and has no security guarantees yet;
   the directory then lists the server as `open`. `vu-server.ps1 start` still refuses one whose Startup.txt doesn't say so
   (`vars.gamePassword ""`).
3. **Secrets are never read, printed, logged or committed:** server keys, admin and RCON passwords, a passworded server's
   join link, a directory host's token. `vu-server.ps1` checks that the key exists and copies it; the passwords live in the
   instance's `Admin\Startup.txt`, outside the repository; `invite.txt` is the owner's to hand out. The directory holds no
   password and no IP address: a server listed there as open has no password, one listed by invite still needs its link.
   Accounts, server keys and hosting are the owner's to create.

## Anti-cheat

4. **Battlefield 6 uses kernel-level EA AntiCheat (Javelin).** No game, server, injector, debugger, memory tool or REA
   session while Battlefield 6 runs; close it completely first. Its driver can flag such tools system-wide, whatever
   game they target.
5. Never use these tools on any game that has active anti-cheat. Close every game using EasyAntiCheat first. The EA app's
   own `EACefSubProcess` is not EasyAntiCheat.

## DRM, copyright, other projects

6. `bf3.exe` is DRM-protected on disk. Its code is analysed **in memory, for interoperability**, from the image the tools
   save to `build\bf3_mem.exe` (git-ignored). Never patch out, bypass or redistribute the DRM, a decrypted executable or
   a memory dump.
7. Game assets (meshes, sounds, textures) may be read from the owner's install or from game memory and used at run time.
   Never commit game files, dumps, mesh or sound recordings, Ghidra/IDA databases, screenshots or logs: `build\`,
   `screenshots\` and `*.log` are git-ignored, and the pre-commit hook refuses them. The pictures in `pictures/` and
   `docs/img/` are the project's own choice; add to them only on the owner's say-so.
8. The original's code is MIT and its maintainer welcomes reuse: keep its credit. **Overlord** (GPLv3) is design study
   only: never copy its code. Anything taken from elsewhere is named in the code comment (file and function).

## The owner's PC

9. **The bench may run at any time**, the owner at the PC or not: it opens its game window, clicks, presses keys and takes the
   focus without waiting for them to be idle, and the owner stops it if it's in the way (the owner, 2026-12-06, written here
   on their word 2026-12-27; it replaces the 30 s wait). Ask before taking the PC over for long. A game or client the owner
   started is never touched.
10. Don't open the owner's own programs for tests (Notepad restored their own unsaved tabs once); use a window of our own.
11. Install tools from official sources only. Keep a note of everything copied into the game folder; EA app **Repair**
    restores the original files.
