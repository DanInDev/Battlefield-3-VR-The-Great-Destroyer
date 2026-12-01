# Safety rules

Binding for everyone working in this fork, the agent included. They protect the owner's EA account, the Battlefield 6
install, the people who join our server and the project's standing. Taken from bf4-vr's `docs/SAFETY.md` and the
together work's ground rules (`docs/HANDOVER.md`).

## Where the mod may run

1. **The campaign, and our own Venice Unleashed server.** Nothing else. The original's guard stays: the injector and the
   DLL refuse anything but a Battlelog campaign start (`src/campaign.h`). The fork adds one case only: a VU client joined
   to a server named in `bf3vr.ini` `[together] servers` (`src/together.h`). Never weaken either guard.
2. **Our server is unlisted and passworded** (`server\vu-server.ps1 start` runs it `-unlisted`). Never a public VU server,
   never official BF3 multiplayer, never someone else's server.
3. **The server's key, passwords and the join link are never read, printed, logged or committed.** `vu-server.ps1` checks
   that the key exists and copies it; the passwords live in the instance's `Admin\Startup.txt`, outside the repository;
   `invite.txt` is the owner's to hand out. Accounts and server keys are the owner's to create.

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

9. **The owner's input comes first:** no click, key or new game window within 30 s of their mouse or keyboard (the bench
   waits by itself; never work around it). Ask before taking the PC over for long. A game or client the owner started is
   never touched.
10. Don't open the owner's own programs for tests (Notepad restored their own unsaved tabs once); use a window of our own.
11. Install tools from official sources only. Keep a note of everything copied into the game folder; EA app **Repair**
    restores the original files.
