BF3 VR together (pre-alpha): Battlefield 3 in VR with friends, on a private Venice Unleashed (VU) server
=========================================================================================================

What you need
- Battlefield 3 (EA app), Venice Unleashed installed and signed in once (veniceunleashed.net).
- A PC VR headset through SteamVR (Quest: Steam Link, Air Link or a cable).
- The host's join link: vu://join/<server id>/<password>. Only private servers run this mod: the host's own, unlisted, with a
  password, and players who know about the mod (bf3-vr docs/SAFETY.md). Never on public VU servers.

Join
1. Unzip this folder anywhere (not into the Battlefield 3 folder).
2. Double-click "Join BF3 VR.bat" and paste the join link. It adds the server to bf3vr.ini, starts SteamVR, the mod's injector and
   VU. The mod loads into VU only when it joins a server listed in bf3vr.ini ([together] servers).
3. Pick your soldier, deploy. Others see your head turn, your hands and your gun where your controllers are; you see theirs.

What is different from the campaign mod
- Off on a server, whatever bf3vr.ini says: god mode, faster bullets, recoil changes, picking things up by hand, quick-time events
  (these would change the game for everyone, or need the campaign's own server). Your gun, hands, scopes, eyes and moving work.
- Your pose goes to the game on 127.0.0.1:47290 ([together] pose_port) and through the host's server to the others: nothing else
  leaves your PC.

Logs (for a report): injector-together.log and bf3vr.log beside this file.

Host: the server side is in this mod's repository, folder server\ (server\vu-server.ps1 setup, mod bfvr-sync, start, invite;
docs/TOGETHER.md): github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer (branch vu/main).
