BF3 VR Multiplayer (pre-alpha): Battlefield 3 in VR with friends, on a private Venice Unleashed (VU) server
=========================================================================================================

What you need
- Battlefield 3 (EA app), Venice Unleashed installed and signed in once (veniceunleashed.net).
- A PC VR headset through SteamVR (Quest: Steam Link, Air Link or a cable).
- The host's join link: vu://join/<server id>/<password> (no password part when the host turned it off). Only private servers run this mod: the host's own, unlisted, with a
  password unless the host turned it off, and players who know about the mod (bf3-vr docs/SAFETY.md). Never on public VU servers.

Join
1. Unzip this folder anywhere (not into the Battlefield 3 folder).
2. Double-click "Join BF3 VR.bat" and paste the join link. It adds the server to bf3vr.ini, starts SteamVR, the mod's injector and
   VU. The mod loads into VU only when it joins a server listed in bf3vr.ini ([together] servers).
3. Pick your soldier, deploy. Others see your head turn, your hands and your gun where your controllers are; you see theirs.

Or with the launcher (new, being built): double-click bf3vr_launcher.exe. Multiplayer lists your group's VR directory (its address under
Settings) and the invite links you added there (kept encrypted for your Windows user, passwords never shown); pick one, Join in VR.
It runs the same join.ps1 as "Join BF3 VR.bat". After a session, Settings > Make a report.

What is different from the campaign mod
- Off on a server, whatever bf3vr.ini says: god mode, faster bullets, quick-time events (these would change the game for everyone, or
  need the campaign's own server). Recoil, suppression and scatter for VR players are the host's to set, the same for every gun.
- Your hands and gun follow your controllers. Reach for the rifle on its sling, the pistol at the right hip, the knife on the left chest,
  a grenade on the right chest (pull its pin, throw, let go), gadgets over the shoulders, magazines at the belly.
- Buttons: right B tapped drops the magazine, held is the game's own reload; right A tapped is the fire mode (in a vehicle the next seat);
  left X uses (doors, prompts); left Y is the game's menu. With no gun in hand, right B held switches the flat screen and the VR view.
- Your pose goes to the game on 127.0.0.1:47290 ([together] pose_port) and through the host's server to the others: nothing else
  leaves your PC.

The game must be the window in front: the mod presses the game's keys (crouch, use, reload) and Windows hands them only to the
window in front. The join script puts it there; after a click elsewhere (SteamVR's desktop view), click into the game once.

Logs (for a report): injector-together.log and bf3vr.log beside this file.

Step by step, with help when something goes wrong, and how to host your own server:
https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/blob/vu/main/docs/SETUP.md
