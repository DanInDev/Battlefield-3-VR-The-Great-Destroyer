# Headset checks for VR together

Everything below works on the monitor (bench runs on our own server, 2026-12-01) and waits for a check in the headset. One
sitting covers it: our server with bots, SteamVR with the Quest, `server\vu-server.ps1 join -Mod <the together folder>` (or the
package's `Join BF3 VR.bat`). Note the result on the issue named.

| # | Check | What should happen | Issue |
| --- | --- | --- | --- |
| 1 | The picture | Both eyes sharp, head tracking, the world at life size; the flat screen on the deploy screen | #1 |
| 2 | Spawning by hand | On the flat screen a white cross follows the right controller; its trigger clicks: pick a spawn point, change kit and weapon, DEPLOY; the VR view comes back as you spawn | #1, #8 |
| 3 | Right B held 0.7 s | Switches the flat screen and the VR view (both ways) | #1 |
| 4 | A death | The death camera and the deploy screen on the flat screen, no clicks needed to get there | #1 |
| 5 | The round's end | The scoreboard on the flat screen by itself, the VR view again after the next spawn | #7 |
| 6 | Your own pose on a body | `rcon bfvr.sync stand on 2.5 0.7`, then `rcon bfvr.sync mirror <your soldier name>`: VR_Stand turns its head with yours, leans with you, holds its hands and rifle where your controllers are | (the sync mod) |
| 7 | The customize screen | On CUSTOMIZE the soldier on the right moves as your mirror image (head, lean, hands, rifle) | #2 |
| 8 | Reloading | Empty the gun: it stays empty, the game doesn't reload by itself. Drop the magazine (X), push a fresh one home: the gun fills at once, no reload animation. X held: full after the gun's reload time (~2 s). The count on the screen follows each | #4, #10 |
| 9 | Picking up a kit | X held at a dropped kit (the game's HOLD [R]) | #4 |
| 10 | Comfort | Frame rate in the headset with bots around; anything drawn in one eye only | |

Logs for a report: `bf3vr.log` and `injector-together.log` in the together folder; `rcon bfvr.sync report` for the sync mod.
