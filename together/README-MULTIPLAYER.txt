BF3 VR Multiplayer (pre-alpha): Battlefield 3 in VR with friends, on a private Venice Unleashed (VU) server
=========================================================================================================

What you need
- Battlefield 3 (EA app), Venice Unleashed installed and signed in once (veniceunleashed.net).
- A PC VR headset through SteamVR (Quest: Steam Link, Air Link or a cable).
- The host's join link: vu://join/<server id>/<password> (no password part when the host turned it off). Only private servers run this mod: the host's own, unlisted, with a
  password unless the host turned it off, and players who know about the mod (bf3-vr docs/SAFETY.md). Never on public VU servers.

Play
Open bf3vr_launcher.exe (not from inside the zip). The icon in its header checks your installation: a checkmark, or an X to click.
- Solo: against bots on a server of your own. On the Host tab press the big button: Set up server (once), Start session, Join in VR.
- With a friend: on the Multiplayer tab paste the link they sent you, Add invite, Join in VR.
Without the launcher: double-click "Join BF3 VR.bat" and paste the link.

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
