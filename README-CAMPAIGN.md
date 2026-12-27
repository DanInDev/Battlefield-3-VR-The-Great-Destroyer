# Battlefield 3 VR: The Great Destroyer

> This is the original project's README (BF3 VR 0.2.2-prealpha, by criminalvictory and contributors), kept whole as the full
> guide to the campaign mod. This fork's front page, with playing together on a private server, is [README.md](README.md).

A fan-made VR mod for the **Battlefield 3 campaign** on PC. The game is in true 3D around you, and your own hands hold, aim and reload the guns. You need your own copy of the game.

**Ten of its twelve missions play from start to end in VR.** You drive the tank, you ride in the jet, and the big mounted guns are in your own hands. Only the last two, Kaffarov and The Great Destroyer, aren't there yet: [mission by mission](#what-to-expect-mission-by-mission).

**[Download it from the Releases page](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/releases)**, then follow [Download and play](#download-and-play): unzip, double-click, play.

**This is a pre-alpha test build.** God mode is on by default, on purpose: [read this first](#pre-alpha-please-read).

**Have an older version? Get the newest.** The game's update of December 10, 2026 broke every version before 0.1.23 (the game starts, but there's no VR view).

**Watch it:** [4-minute gameplay clip of Rock and a Hard Place, on X](https://x.com/PCVRGamer/status/2117429358998478896)

**Support the mod:** it's on Ko-fi: [ko-fi.com/criminalvictory](https://ko-fi.com/criminalvictory)

![An M16 held in VR, seen from its right side: a gloved hand on the grip, the other under the handguard](pictures/m16_top_handle.png)

**On this page:** [Pre-alpha](#pre-alpha-please-read) · [What works](#what-works-today) · [Download and play](#download-and-play) · [Controls](#controls) · [Mission by mission](#what-to-expect-mission-by-mission) · [Switch things on and off](#switch-things-on-and-off) · [Troubleshooting](#troubleshooting) · [Campaign only](#campaign-only) · [Credits](#contributors-and-credits) · [For developers](#for-developers)

## Pre-alpha: please read

This is a **test build**, for people who want to try it and say what goes wrong.

- **God mode is on by default, on purpose.** Enemy fire can't kill you, so you can try the guns, the reloads and the levels without fighting the same fight again and again. **End** on the keyboard switches it off and on, and your choice is remembered. The game's own ways of failing a mission still happen, such as leaving the mission area or a scripted death.
- **The last two missions are missing.** Kaffarov hasn't been played in VR yet, The Great Destroyer only as far as the train.
- **Not everything has been tried.** New things nobody has seen in the running game yet have [a list of their own](#on-but-not-tried-in-the-game-yet), which also says how to switch them off.
- **Expect rough edges:** things that look or feel wrong, the odd crash, and settings that may need a change on your PC.
- **The game's graphics settings are set for VR at every start:** high quality, anti-aliasing on, motion blur off, in a window. Your monitor's resolution and refresh rate stay yours. To keep a setting of your own, change it in `build\gamesettings.txt`. Your old settings file is kept once, as `PROF_SAVE_profile.before-bf3vr` in `Documents\Battlefield 3\settings`.
- **Made on one PC:** Steam's copy of the game, a Steam Frame headset, an RTX 3080 graphics card, played seated. Players also run it on Quest headsets (Steam Link, Virtual Desktop) and on AMD cards, and a Pimax player says the double picture is gone there. Nobody has reported on the Index yet. [Reports](#reporting-a-problem) from every setup are very welcome.

## What works today

All of this was seen working in the running game. What nobody has seen there yet is in [a list of its own](#on-but-not-tried-in-the-game-yet).

**What you see**

- **True 3D:** the game draws a picture of its own for each eye, 106 degrees wide.
- **Your head moves the view:** look round, lean, duck and peek. In scenes and rides too: your body stays in the scene, your head is free.
- **An empty view:** no ammo counter, no compass, no crosshair, no hit marks. Subtitles are small and stand a few steps ahead of you. The game's orange triangles stand right on enemy tanks and trucks.
- **Scopes that really magnify:** the zoomed picture sits in the scope's own glass and comes to meet your eye. Red dots point where the bullets go.

**What you hold**

- **Your hands are your hands:** the gun is in the hand that holds it, and the other one is free. Either hand can hold a gun, both can hold a rifle. Let go and it drops. Touch a gun on the ground and squeeze, and it's in your hand at once, an enemy's too.
- **The guns:** M416 with its M320 grenade launcher, M16A4, M4A1, SCAR-H, AN-94, AEK-971, AK-74M, AKS-74u, G3A3, KH2002, F2000, G36C and SG 553; MP7, UMP-45, P90, AS Val and the M9 pistol; RPK-74M, M240, M249 and PKP; M1014, 870 and Saiga 12K; Mk11 and M40A5; SMAW, AT4, Stinger and Javelin.
- **Reloading by hand, and never by itself:** take a fresh magazine from your belly, push it into the gun, work the lever or slap the bolt release. The M1014 and the 870 take their shells one by one. On the machine guns you lift the lid, change the box and lay the belt in. Take the magazine out, and one round stays in the chamber, ready to fire.
- **Recoil and vibration:** each gun kicks with its own recoil (the rocket launchers not yet), and the controllers buzz with every shot. Fired with one hand, a rifle jumps all over the place, on purpose.
- **Faster bullets:** 1.5 times as fast as the game has them, never faster than the real gun's. You aim less far ahead of a running enemy, and the bullets drop less. An enemy with the same gun shoots as fast.
- **Two rifle holsters,** one on each shoulder. A gun you draw is in your hand at once; the first time in a level it takes a third of a second.
- **The knife kills by its point:** push it into an enemy, from any side, or throw it. Blade first it kills, handle first it only knocks. Your own side isn't hurt.

**The world**

- **It's solid:** your gun and hands stop at walls, doorways, pillars, cars, desks, crates and the ground, while you stand, walk, sprint, crawl and reload. You never get stuck on them, and you hear and feel the knock.
- **An empty hand lies flat** on what you press it on, and glides round its edges.
- **Lying down,** the ground carries your gun, and you still aim through the scope.
- **The big mounted guns, the tank and the jet** are yours to work: see [Controls](#controls).

![The jet's cockpit from the back seat, above the clouds: Hawkins' hands at the two screens, another jet beside you](pictures/jet_cockpit.jpg)

![Thunder Run from the tank: the cannon at your right, the enemy convoy burning along the road](pictures/tank_convoy.jpg)

![Both hands on the handles of the machine gun on the tank's roof, driving down a highway](pictures/roof_gun.jpg)

![A masked man with a knife, your shotgun held between you, and the blue [GRIP] sign on his arm](pictures/grip_sign.jpg)

**Scenes and menus**

- **A glowing sign says [GRIP]**, a small picture of a controller in a blue ring, when the game wants a squeeze: in fights, jumps and climbs, at doors. One squeeze a second is enough.
- **After a scene** your aim and your own hands are back at once.
- **Short VR tips** show each control once, in the first mission or where it first comes. **NO AMMO** shows by your hand when there's nothing left.
- **The menus work by laser,** with VR SETTINGS beside the pause menu.
- **The game's own sounds** for what your hands do, made on your PC from your own copy of the game.
- **A flat picture for streaming:** the monitor, OBS and Discord show one normal view, not two eyes side by side.

**Not there yet**

- **Kaffarov and The Great Destroyer**, played through in VR.
- **Twelve guns you can't hold in your own hands yet:** MP-443, PP-2000, M27 IAR, M39 EMR, SVD, PDW-R, USAS-12, DAO-12, M60E4, Type 88, M82A3 and SV-98. The game's own arms hold them: they may reload by themselves, and the mod gives them no recoil. Operation Guillotine's M98B is one more, until you [switch its word on](#to-try-off-until-you-switch-it-on).
- **A thin black strip** at the side you turn to can show for a moment when you turn your head very fast. (On the very widest headsets, such as a Pimax 8KX, a thin strip may stay at the far sides.)
- Smaller things stand under [Known issues](#known-issues).

## Download and play

### What you need

- **Battlefield 3 for PC**, from Steam or the EA app, installed and **started once the normal way** (so it makes its settings and links your EA account). Only the single-player campaign is used.
- **Steam with SteamVR** (free in Steam's Store).
- **A headset that works with SteamVR**, with thumbstick controllers: Meta Quest 3, Quest 2 or Quest Pro, Valve Index, Steam Frame, and others. The HP Reverb G2, Windows Mixed Reality, HTC Vive, Vive Cosmos, Vive Focus 3 and Pico 4 have a mapping of their own: see [Other controllers](#other-controllers).
- **A strong graphics card:** the mod is made on an RTX 3080 at 72 frames a second. A slower card can make the picture smaller: see [low frame rate](#troubleshooting).
- **Windows 10 or 11.** Nothing else to install, and nothing goes into the game's folder.

### Install (once)

1. **Download** the zip (`BF3-VR-0.2.2-prealpha.zip`, or whatever the newest one is called) from the [Releases page](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/releases).
2. **Unblock it:** right-click the zip, **Properties**, tick **Unblock** at the bottom, **OK**. Windows marks downloaded files and might stop the mod's one by one. (No Unblock box: nothing to do.)
3. **Unzip it:** right-click the zip, **Extract All...**, and pick a folder of your own, for example `C:\Games`. Not Documents and not the desktop: Windows may keep the mod from writing its logs and sounds there. Extract All makes a folder with another of the same name inside it: `Start BF3 VR.bat` is in the inner one. Keep the folder together, and don't start anything from inside the zip itself.
4. **If your antivirus complains:** the mod's `build\injector.exe` puts the mod (`build\bf3vr.dll`) into the running game. That's how many game mods work, but harmful programs do it too, and these files are new and unsigned. Since November 2026 Windows Security takes `injector.exe` away the moment it's unzipped and calls it "Trojan:Script/Wacatac.C!ml". The "!ml" means a guess by its machine learning, and it's a false alarm: everything in the zip is built from the code on this page. Tell Windows Security to leave the mod's folder alone: **Windows Security, Virus & threat protection, Manage settings, Exclusions, Add or remove exclusions, Add an exclusion, Folder**, and pick the folder you unzipped the mod into (the launcher opens those settings for you). Then unzip the package into it again.
   Allow only that folder, and never switch your antivirus off. Avoid "Allow on device" in Protection history: it allows that whole detection name on your PC, not just this file. Another antivirus has an exceptions list of its own. (Windows 11's Smart App Control is another matter: see [Troubleshooting](#troubleshooting).)

### Connect the headset

Every time, before you start: turn the headset on and connect it to SteamVR.

- **Meta Quest 3, Quest 2 or Quest Pro**, one of these:
  - **Steam Link** (free, from the Meta Store on the headset): open it in the headset and pick your PC.
  - **Virtual Desktop:** connect to your PC, and SteamVR streams through it. Or play without SteamVR, on VDXR: see below.
  - **Quest Link** (cable) or **Air Link** (Wi-Fi), through the Meta Quest Link app on the PC. Then also, once: in SteamVR's **Settings**, **OpenXR** (in older versions under **Developer**), click **Set SteamVR as OpenXR Runtime**. (To give it back to Meta later for other games: the Meta Quest Link app, Settings, General, OpenXR Runtime.)
- **Valve Index**, **Steam Frame** and other SteamVR headsets: as you always do. With the Steam Frame's USB adapter plugged in, the launcher waits for its link and makes sure SteamVR streams over it.

Set the headset to **72 Hz**, the rate the mod is made and tested at (in Steam Link's, Virtual Desktop's or the Meta Quest Link app's settings, or SteamVR's). The Index can't do 72: use 80 Hz, its lowest.

**Virtual Desktop without SteamVR (VDXR):** in the Virtual Desktop Streamer on the PC, set the OpenXR runtime to **VDXR** (or Automatic), connect the headset, and start with **`Start BF3 VR (VDXR).bat`** instead of `Start BF3 VR.bat`. Tried on a Quest Pro and a Quest 3 in Operation Swordbreaker and Uprising, with no crash while playing. `build\launch.log` says "VDXR: the game runs on Virtual Desktop's own OpenXR runtime" when it took. If VDXR can't load, that log says why, and the game tries SteamVR's runtime instead, once. If the Streamer or the headset isn't ready yet, the game asks again every 5 seconds. Should it crash, double-click `Make a report.bat` before you start again, so that the crash's log is in the report, and send it to us.

### Play

1. Double-click **`Start BF3 VR.bat`** in the unzipped folder. If Windows asks first ("Open File - Security Warning": **Run**; or "Windows protected your PC": **More info**, **Run anyway**), let it: the zip wasn't unblocked.
2. A window opens and says what it's doing. **Leave it open.** It checks your PC, starts SteamVR, and starts Battlefield 3, which opens Battlelog in your browser. Nothing comes? Steam itself may be waiting for a click of yours: see [Troubleshooting](#troubleshooting).
3. **In Battlelog, click PLAY CAMPAIGN.** Sign in with your EA account if it asks (the launcher never touches your account), and let your browser open the EA app. If PLAY CAMPAIGN opens the campaign page instead, click its **LAUNCH CAMPAIGN** button.
4. When the window says **"The mod is in"**, the game is starting with the mod.
   - **The first time:** in the game's menu click **START NEW CAMPAIGN** and pick a difficulty (or **RESUME CAMPAIGN** if you've played the campaign before). The mouse works, and so do the controllers: see [The menus](#the-menus).
   - **From then on** the window clicks RESUME CAMPAIGN for you.
5. **Put the headset on as the level starts:** the game switches to VR by itself. Sit or stand the way you'll play, look straight ahead, and hold the right stick's click for 1 s to recenter (F9 on the keyboard does the same).

**The next time:** connect the headset, double-click `Start BF3 VR.bat`, click PLAY CAMPAIGN, put the headset on.

- **A newer release:** unzip it into a new folder and start from there. What you picked in VR SETTINGS should come along (not tried yet). Lines of your own in `build\weapon.txt` you copy over by hand; the [changelog](CHANGELOG.md) says which ones you no longer need.
- **Uninstall:** delete the folder. To have your old game settings back, put `Documents\Battlefield 3\settings\PROF_SAVE_profile.before-bf3vr` in place of `PROF_SAVE_profile`. Your VR SETTINGS are in `%LOCALAPPDATA%\BF3 VR`: delete that folder too.

## Controls

**The buttons work only while the game's window is in front on your PC.** Clicked anything else? Click the game's window once. (Only walking goes on behind another window.)

**Changed the game's key bindings?** The mod presses the keys you've set (OPTIONS, CONTROLS). It can't press a mouse button, a gamepad's button, or a key that it or Windows uses: F1-F12, Home, End, Insert, Delete, Page Up/Down, Pause, Escape, Caps Lock, Num Lock, Scroll Lock, Print Screen, the Windows keys and the menu key. Give such an action a key of its own. Quick-time events keep the game's own keys (E, F, Space, Z and the mouse buttons), as the game does. `build\bf3vr.log` says in its `Keys:` line which of your keys it uses. Getting into a vehicle has a key of its own in the game, on E like use: the mod presses that one together with use's, wherever you have it (since 0.2.2). In the jet, the tank and at the gunship's camera it presses the vehicles' own default keys (E, X, C, 1, 2, 3): leave those as the game has them. An action the game has no key for at all (crouch and prone, for one player) gets one as you start through the launcher (since 0.2.1): the game's usual key, or a spare letter if yours is on that. The launcher's window names it, and your own keys stay as they are.

### The same on every controller

| | |
|---|---|
| Grip | Holds the gun: keep squeezing. Let go and it drops, unless your other hand holds its front |
| The other grip, at the gun's front | Both hands on the gun: it points from your back hand towards your front hand |
| Trigger | Fires the gun in that hand. With the hand on a lever, a handle or a pistol's slide: takes hold of it (pull back, let go). At the M320's own grip: fires a grenade. With the knife in that hand: the knife's attack |
| Grip at your belly | A fresh magazine for the gun in your hands, or a shell, a rocket, a 40 mm round, an ammo box |
| Grip at a gun on the ground | Takes it: touch it and squeeze. Seated, just let your hand hang over it and squeeze |
| Grip at a shoulder | Draws the gun kept there. Let go of a gun at an empty shoulder, and it stays there |
| Grip at your left rib cage, no gun in your hands | Draws the knife, with either hand. Let go of it there, or draw a gun, and it's put away. Let go anywhere else and it flies |
| Grip at the left side of your chest | A grenade: see [By hand](#by-hand) |
| Grip at the right side of your chest | A claymore (Night Shift) |
| Either grip, when a sign shows [GRIP] | Answers the game: see [Prompts, doors and stabs](#prompts-doors-and-stabs) |
| Left stick | Walks the way your head faces; nearly straight ahead or back is exactly straight. One click sprints until you ease the stick back, pull a trigger, crouch or lie down |
| Right stick | Turns. Flick down: crouch. Hold down: lie down. Flick up: stand up (down and up never turn you) |
| Right stick's click | Jumps. Crouched or lying, it stands you up. Held 1 s: recenters the view (standing, the soldier hops once as you press it) |

There's no aim button: bring the gun up to your eye and look through its sights.

### The buttons

| | Quest 3 / Quest 2 / Quest Pro | Valve Index | Steam Frame |
|---|---|---|---|
| **Magazine button:** tap to drop the magazine. Hold for the game's own reload, or when the game says **HOLD [R]** | **X** (left); with the gun in your right hand also **A** (right) | **A** (left); with the gun in your right hand also **A** (right) | **X**; with the gun in your left hand also **D-pad right** |
| **Use button:** the game's **E** | **Y** (left) | **B** (left) | **Y** |
| **Switch weapon** | hold **Y** 0.7 s | hold left **B** 0.7 s; or press a trackpad hard: left the launcher, right the rifle | hold **Y** 0.7 s; or **D-pad** up the launcher, down the rifle |
| **Jump:** the game's **Space** | right stick's click | right stick's click | right stick's click |
| **Fire mode** | tap **B** (right) | tap **B** (right) | tap **B** |
| **Pause menu**, with VR SETTINGS | hold **B** (right) 1.5 s | hold **B** (right) 1.5 s | hold **B** 1.5 s |

- With a rifle, a second gun and a launcher on you, the held use button goes round all three.
- The right **A** never jumps. With no gun in your right hand it does nothing on foot. `aeject 0` in `build\freehands.txt` takes the magazine off it.
- On the Quest, the left menu button belongs to SteamVR's own menu.

#### Other controllers

Mapped by their buttons, but **not tried by us yet**: please [report](#reporting-a-problem) anything that doesn't answer. `other_controllers=0` under `[controllers]` in `build\bf3vr.ini` leaves them to SteamVR's own mapping.

| | Magazine button | Use button (held 0.7 s: switch weapon) | Pause menu | Jump | Walk / turn |
|---|---|---|---|---|---|
| **HP Reverb G2**, **HTC Vive Cosmos**, **HTC Vive Focus 3**, **Pico 4** | **X** (left) | **Y** (left) | hold **B** (right) 1.5 s; tap: fire mode | the right stick's click | the sticks |
| **Windows Mixed Reality** | left trackpad's click | left menu button (the right one: rifle or launcher) | hold the right trackpad pressed 1.5 s | the right stick's click | the sticks |
| **HTC Vive** (wands) | left menu button | right menu button | Escape on the keyboard | a click in the middle of the right trackpad (held 1 s: recenter) | the left trackpad walks where your thumb is on it (click: sprint). Click the right one at its left or right edge to turn, at its bottom to crouch (hold: lie down), at its top to stand up |

- Windows Mixed Reality and the Vive's wands have no B: change the fire mode with **V** on the keyboard.
- In the menus, Windows Mixed Reality picks with the right stick's click and goes back with the left menu button. On the Vive, press the right trackpad at its top or bottom to move and in its middle to pick; the right menu button goes back.
- Where a controller's grip is a button, squeezing it holds and letting go drops, as on the others.

### At a mounted gun

On the tank's roof, the Humvee and the truck. Squeeze **GRIP** at the gun's handles, with one hand or both, and keep squeezing: your hands stay on it, whatever the road does. Open a hand, and it's free again. The trigger of either hand fires. You feel every shot, and a light tap when the gun is too hot.

### In the tank

Thunder Run and Fear No Evil.

| | |
|---|---|
| Left stick | Drives: forward, back (brakes, then reverses), left and right |
| Left stick's click | The boost, until you let go of the stick or click again. Where the mission slows the tank down it's only a kick |
| Right stick | Turns the turret and the gun |
| Right trigger | Fires |
| Left trigger, held | Zooms in, about two and a half times |
| **A** (Quest, Index: the right **A**; Windows Mixed Reality: the right trackpad's click; the Vive's wands: none) | Changes between cannon and machine gun |
| Magazine button, held | Reloads |
| Use button | When the game asks for it |
| Right stick's click | Quick: the game's thermal camera (nobody has looked at it in the headset yet). Held 1 s: recenters |

There's no button for smoke, because the tank has none to fire. The missions make their own.

Small pictures of your own controller teach you the main ones as you first drive. They come one at a time, and each goes once you've done it.

**Sit back in the tank (new).** You begin in the gun's sight, with the world outside all around you. You can also sit back in your seat, in the tank's own inside:

- **Out of the sight:** hold the controllers beside your face, one at each side of the headset, squeeze both grips and push your arms out. You slide back into the seat.
- **Into it again:** take the upper screen by the handles at its sides, squeeze both grips and pull it to your face.

The upper screen shows the view outside, live, with the game's own display on it. The lower one is a map: your tank in the middle, your squad in blue, enemies in orange. Your hands lie on the two control sticks, which lean as you move the thumbsticks. All the controls above work there too.

The **toy dinosaur** on its little plate, left of the upper screen, is yours to play with: reach for it and squeeze. If it falls where you can't reach it, it's back on its plate a few seconds later.

The inside moves with the tank: it leans uphill and downhill, and bumps, shots and hits shake it. As long as the game says WARN, because the tank is damaged, its light is red, and after each hit it beats for three seconds. Too dark or too bright in there? `tankcabinlight 0.08` in `build\weapon.txt` sets the light, from 0.05 to 2. `tankcabinshake 1` sets how hard it shakes, from 0 to 3.

**TANK CONTROLS** in [VR SETTINGS](#the-menus) has two picks: THUMBSTICKS, and MOTION (EXPERIMENTAL). With MOTION you can drive with your hands as well. In the seat, squeeze a grip and tilt that hand, as if it held the stick: the left one drives, the right one turns the turret. Open the hand, and the stick stands straight again. The thumbsticks go on working.

All of this is new, and not yet tried on every headset. `tankcabin 0` in `build\weapon.txt` leaves the inside out: the gun's sight alone, as before.

**Thunder Run's gunship camera** is all around you. The right stick turns it, each pull of the left trigger brings the picture closer or puts it back, and the right trigger, or a squeeze of either grip, calls in the strike.

### In the jet

Going Hunting. You're in the back seat: somebody else does the flying.

| | |
|---|---|
| Your head | Aims |
| Your head, turned far to each side | The checklist's two looks before the takeoff: first left, then right. Can't turn that far? Push the right stick to that side instead |
| Right trigger | Fires the gun or a missile |
| Left trigger | Throws flares, once a pull |
| Left stick, flicked | Left: the gun. Right: the missiles |
| Use button | The canopy, the helmet display, the takeoff: when the game asks |
| A thumbs up | Starts the takeoff too: close your fist and lift your thumb off the controller, where you can see it |
| Grip at the stick or at a grab handle | Holds on, with either hand. It doesn't steer |

Over the airport you work the targeting camera. It's all around you:

| | |
|---|---|
| Right stick | Aims |
| Left trigger | Closer, closer still, and back: one step a pull |
| Right trigger | Fires, drops or marks |
| Left stick, flicked | Left: the HARM missiles. Right: the JDAM bombs. Down: calls in the A-10 |
| Left stick's click | Switches the infrared picture (nobody has looked at that in the headset yet) |

If you'd rather have this camera, and the gunship's, on a flat screen: **TARGET CAM** in VR SETTINGS.

Small pictures of your own controller teach the jet too, step by step.

### The menus

**Hold B (right hand) for a second and a half** for the game's own pause menu: go on, load the last checkpoint, restart, options, leave. It stands still in front of you, with **VR SETTINGS** beside it. Hold B again to close it.

- **By laser:** point with either hand, the trigger is the click. (Pull the other hand's trigger to point with that one.)
- **By stick:** either stick moves, the right **A** or the right stick's click picks, the right **B** goes a level back. (The left stick hasn't been tried yet.)
- **"Are you sure?":** **A** says yes. To say no, point at CANCEL and pull the trigger: B doesn't close these boxes.
- **It opens during scenes too**, but not while the game waits for a squeeze, in a fist fight, or while you're crouched for real (stand up, or crouch with the stick). In the middle of a shoot-out the first hold opens nothing, so that you don't pause by accident: hold it again.
- **Another mission:** EXIT TO MENU, then REPLAY MISSIONS, the mission and its difficulty.
- **Not the Steam button:** that opens SteamVR's own menu.

**VR SETTINGS:** TURN (smooth, or in steps of 30 or 45 degrees), TURN SPEED, VIGNETTE, SEATED HEIGHT (up to 30 cm), VIBRATION, GAME HUD, TARGET CAM (all around you or on a screen), TANK CONTROLS (the thumbsticks alone, or your hands' motion too: see [In the tank](#in-the-tank)), RESOLUTION (how sharp each eye's picture is: 75%, 87% or 100%, from the next time you start the game), RECENTER (it counts down three seconds: look straight ahead), and RETURN TO DEFAULT. What you pick is meant to be kept, for a newer release too, and wins over `build\bf3vr.ini`.

### Prompts, doors and stabs

- **Fights, jumps and climbs:** when a sign shows **[GRIP]**, squeeze either grip: once, hold, or again and again, as it shows. In ordinary play let go first and squeeze afresh, the hand on your gun too: the gun isn't dropped meanwhile. A hand holding a magazine, a round or a lever answers nothing. If a prompt won't take the grip, press what the game shows: with its own keys, **Space** is the right stick's click and **E** the use button, the rest is on the keyboard.
- **Doors, wires, vehicles:** click the grip of a free hand, a quick squeeze and let go. No need to reach for anything. With both hands on your rifle, let go of its front and squeeze again. The use button works too.
- **The AT4 on Operation Swordbreaker's roof** needs both hands empty: put your rifle on a shoulder or drop it first.
- **A stab with the knife up** (Uprising's guard at the bazaar door, Night Shift's guard on the stairs): pull the trigger or squeeze either grip. The game waits a few seconds only.

### The keyboard (with the game's window in front)

| Key | |
|---|---|
| F8 | The VR view, or a flat screen in the headset |
| F9 | Recenter |
| End | God mode off / on (remembered) |
| Home | What the monitor shows: one eye, or both side by side (remembered) |
| Insert | The mod's hands off / on (off: the game's own arms) |
| Page Up / Page Down | Held half a second with the headset on: the picture's zoom, against [double vision](#troubleshooting) |

The full list is under [Keys and settings](#keys-and-settings).

### By hand

- **Reload:** drop the old magazine with the magazine button. Guns without one (the AK family, the G3A3) have it pulled out by hand, or knocked out by the fresh one. Squeeze at your belly for a fresh magazine, bring it under the gun top first, and push it home.
- **Run empty?** Put your hand on the lever, hold that hand's trigger, pull back and let go. On the M416, the M4A1, the M16A4 and the Mk11 you can slap the bolt release instead, on the left behind the magazine, with an open hand.
- **One in the chamber:** with the magazine out, one round is still there to fire. A full pull of a loaded gun's lever throws that round out, and it's gone.
- **M240, M249, PKP:** lift the lid, swap the box (the fresh one from your belly), pinch the belt and lay it in the feed, close the lid, pull the lever.
- **M1014, 870:** a shell from your belly, up into the port under the gun, one at a time. The M1014 takes one at its side as well. Pump the 870 by its front.
- **M9:** the magazine button drops the magazine, the other hand's trigger at the back of the slide takes hold of it.
- **M320 (under the M416):** squeeze at its own grip, in front of the magazine: that hand's trigger fires a grenade. Pull it again on an empty one and it opens. The case falls out, a round from your belly goes in, slap the barrel shut.
- **SMAW:** twist or pull the spent case off its back, take a rocket from your belly, push it in until it locks.
- **Stinger:** hold it on the jet until the lock tone, then fire. Lift the aerial for the next missile.
- **Javelin:** raise its sight to your eye and hold the cross on a tank for about two and a half seconds, until the tone is steady. It fires only then.
- **AT4:** one shot. Then open your hand and it's gone.
- **M40A5 (Night Shift):** bring its scope to your eye. After each shot work the bolt, with either hand: take its knob by the grip, lift it, pull it back (the case flies out), push it home, turn it down. A click means it hasn't been worked. In a hurry? Hold the magazine button and it's done. Pressed short, that button drops the magazine, and a fresh one comes from your belly.
- **Claymore (Night Shift):** hold it over the ground and pull that hand's trigger. (Let go of it at the ground, or smack it down, and it should stand there too. The last time that was tried, it didn't show. That's mended, but nobody has looked since.)
- **Holsters:** your main gun on your right shoulder, a second gun or the launcher on your left (with a second gun there, the launcher hangs behind your neck). The shoulders are big: anywhere round the top of one counts, and your controller ticks when you're there. Let go of a gun at a shoulder that's taken, and it falls to the ground. The weapon buttons switch guns too.
- **The knife:** open your hand and it flies. Throw it, toss it, catch it with either hand. Catch it blade up, and you hold it blade up. After five seconds it's back in its sheath, at once if you reach for it there. A squeeze at a shoulder draws the gun there and puts the knife away. While your gun lies on the ground the knife can't be drawn: pick it up or put it on a shoulder first.
- **Ladders:** walk into one, then squeeze its sides or its rungs with empty hands and pull down to climb, over the edge at the top and down again. The left stick climbs too: forward is up, back is down. (Tried on one ladder so far, Night Shift's.)
- **Grenades:** squeeze at the left side of your chest to take one, pull its pin with your other hand's trigger or with your teeth, and throw. With the pin in, let go and it's back at your chest. (**G** on the keyboard throws one the game's way.)
- **No patience?** Holding the magazine button is always the game's own reload.

## What to expect, mission by mission

A new campaign starts at the first mission. The game's REPLAY MISSIONS lists only the missions you've finished: if your copy has played the campaign before, you can pick any of those.

| # | Mission | In VR |
|---|---|---|
| 1 | Semper Fidelis | **From start to end.** Small VR tips show you the controls. The jumps, climbs and fights take either grip. Then your bare hands and the pistol, the M1014 with its shells by hand, the AKS-74u and the UMP-45. |
| 2 | Operation Swordbreaker | **From start to end.** The M4A1, the Mk11, the M249, the PKP, and the AT4 on the hotel roof, for which both hands must be empty. The truck's gun at the end is in your own hands. The frame rate can dip on the opening street. After the ride in the APC the game itself holds your guns until you follow your squad a little way. In the parking lot, stand beside the van and face it when the rocket hits: the blast throws you back. |
| 3 | Uprising | **From start to end.** The knife in your hand at the start, then the AKS-74u, the G3A3 and the 870 with its pump by hand, and the Humvee's gun. In the Parking Lot's van push, let go of the grip and squeeze again. |
| 4 | Going Hunting | **From start to end.** You're Hawkins, in the back seat of a jet: her helmet in your arm on the way to the plane, her hands on the stick, your head to aim with. See [In the jet](#in-the-jet). |
| 5 | Operation Guillotine | **From start to end.** The mortar carried in both hands, the SCAR-H, the 870, and the Javelin against the tanks on the plaza. |
| 6 | Comrades | **From start to end.** You're Dima, with his hands, his machete and his AS Val, and the guns of its streets: F2000, MP7, G36C, SG 553, P90, AK-74M. His gas mask still pops on a little too fast. |
| 7 | Thunder Run | **From start to end.** You drive a tank through the desert, fire the gun on its roof, and call in a strike from the gunship's camera. See [In the tank](#in-the-tank). |
| 8 | Fear No Evil | **From start to end.** The tank again, and a last stand at the gun on its roof. |
| 9 | Night Shift | **From start to end.** The M40A5 with its night scope and its bolt worked by hand, the MP7, the knife on the stairs, claymores by hand, and a toy dinosaur to pick up. For Cole's infrared light look through the scope at the game's blue mark: the light blinks and the mission goes on, with nothing to press. Over the square lie down with the rifle and shoot the man at the generator before he gets away, then every man who runs to the Marine under the blue mark: the first one to reach him ends the mission. Later a pickup with a machine gun comes: shoot the marked man on it within 15 seconds. |
| 10 | Rock and a Hard Place | **From start to end.** Every gun of it in your hands, the SMAW against the BMPs and the Stinger against the jet. |
| 11 | Kaffarov | Not played in VR yet. |
| 12 | The Great Destroyer | As far as the train: the interrogation and its fight, then your bare hands and the pistol. |

## Switch things on and off

Nearly everything the mod does has a word of its own. Open `build\weapon.txt` in the mod's folder with Notepad, write the word on a line of its own, and save. Most count at once, even while the game runs. Take the line out, and all is as it was.

### On, but not tried in the game yet

Finished, checked outside the game, and on for everyone, but nobody has seen these in the running game yet. If one does harm, write its word, and please [tell us](#reporting-a-problem). They're the ones you'd meet first: the whole list, with every word, is in the [changelog](CHANGELOG.md), under **Not tried in the game yet**.

| What | Switches it off |
|---|---|
| Other soldiers are solid: your gun and hands stop at them | `solidsoldiers 0` |
| Barrels, boxes and rubble stop them, as crates do (those were tried) | `solidprops 0` (crates too) |
| New hands on ten guns' magazines: M4A1, M16A4, M416, AEK-971, UMP-45, G3A3, KH2002, RPK-74M, Saiga 12K, MP7 | `fits1223 0` |
| Cleaner hands on older guns, the SCAR-H and the 870's pump; the F2000's small magazine taken by its base | `fits1221 0`; `f2000base 0` |
| Machine guns: the sight goes up with the lid, an empty box stays off, a sign says [GRIP] LIFT THE LID | `lidrides 0`; `emptystays 0`; `lidsign 0` |
| Whole guns in other soldiers' hands | `wholeguns 0` |
| What you throw flies as fast as you swing it | `throwpeak 0` |
| A thrown grenade stays one grenade from your hand to the bang, and lobs fly softer; one tossed with its pin in can be caught | make a file `build\grenades.txt` with `grenades 0` |
| Names and orange triangles right over the men; FOLLOW and MOVE right on their person or place | `hudnames 0` (none at all); `hudmarkers 0` |
| Empty hands: the fingers follow yours, the thumbs lie still while you use the sticks, a thumbs up works on foot | `fingerfollow 0`; `thumbstill 0`; `thumbsup 0` |
| Turn fast while you lie down, and your hands and your aim stay with you | `pronelimit 0` |
| A scope allows for the drop of your bullets | `scopeease 2` |
| Street lamps glare less | `lampglare 1` |
| Your head stays out of the metal in the tank, the Humvee and the truck | `seatroom 0` |
| The jet's two looks before the takeoff, left and right, come from about 60 degrees of your head on, or by the right stick (they took nearly 120) | `jetlook 0` |
| In the vehicles' seats the use button works with another key than E for it on foot, and a mounted gun and the jet's aim follow you with a very low mouse sensitivity for vehicles | `seatuse 0`, `seatmouse 0` |
| Night Shift: your eyes where they belong on the rope; the adrenaline shot really goes in; a claymore you let go of at the ground or smack down stands there; the MP7 is in your hand before the car | `sceneneck 0`; `scenestab 0`; `whackdown 0`; `scriptgun 0` |
| Night Shift: the toy dinosaur Campo puts back is yours to pick up, with either hand's grip, to hand over and to throw | `loosegrab 0` |
| On foot, the game's hints as small pictures of your own controller | `cardplay 0` (those of the tank and the jet too) |

With nothing to switch: TURN SPEED, VIGNETTE, SEATED HEIGHT, VIBRATION, GAME HUD and RECENTER in VR SETTINGS, that your picks there are kept after a restart, a knife thrown by a real arm, the blade sticking in wood or earth, and the start window's words when Steam waits for you.

### To try: off until you switch it on

| What | Write this | Seen in the game? |
|---|---|---|
| **Knife swings** that hurt the moment the blade lands, and throw a man back | `knifeswing 1` | Yes. Not yet: its newest repair (it also killed men on the ground whom the blade never touched) |
| **The SCAR-H's lever** pulled by one hooked finger | `scarhhook 1` | Yes |
| **The tank by motion:** its two sticks tilted by your own hands | TANK CONTROLS in VR SETTINGS: MOTION | Yes, for a minute |
| **A magazine held by its base,** standing on your palm | `magbase 1` | On the M4A1 only. It needs more work |
| **More guns by hand:** Operation Guillotine's M98B (its bolt and magazine stay the game's); the train's M9 as a full gun; the M320 on its own | `m98b 1`; `trainpistol 1`; `m320alone 1` and `launchers 1` | No |
| **Night Shift's loose things:** push the chairs, throw the video camera (the toy dinosaur is yours already) | `loosegrab 1` | No |
| **The game's films** on one screen in front of you | `filmscreen 1` | No |
| **A message on your monitor** when no headset is found | `novrbox 1` | No |

The changelog has the smaller ones, under **Off until you switch it on**.

### Useful words

| What | Write this |
|---|---|
| The VR tips off; all of them once more | `tips 0`; `tips again` |
| The NO AMMO sign off | `nowords 0` |
| The game's own HUD back | `gamehud 1` (or GAME HUD in VR SETTINGS) |
| The bullets' speed: the game's own, or faster | `bulletspeed 1`; `bulletspeed 2` (3 at most) |
| Gun and hands go through things again | `solidgun 0`; `solidhands 0` |
| The knife stays in your hand until you put it away; its point harmless; no knife at your ribs | `knifefree 0`; `knifestab 0`; `knifehip 0` |
| Holsters off (the weapon buttons still switch guns) | `holsters 0` in `build\holsters.txt` |
| No grenades by hand | make a file `build\grenades.txt` with `grenades 0` |
| Sprint only while you hold the left stick's click in | `sprintlatch 0` |
| The sticks taken as they are: no straight way ahead or back, and a slanted flick for crouching turns you too | `stickzone 0` |
| Each eye's picture as it was before 0.2.1: made around straight ahead, black at the lens's outer edge | `lensfit 0` |
| No fire modes on B; B for the knife instead | `fireselect 0`; `slotkeys 1` |
| One gun back in the game's own hands | `mp7 0`, `asval 0`, `f2000 0`, `g36c 0`, `sg553 0`, `p90 0`, `m40a5 0` |
| The M40A5's bolt and reload by the game itself | `bolt40 0` |
| Ladders by the stick alone, up or down by where you look | `ladderhands 0` |
| The tank, the jet, the gun on the tank's roof, the Humvee's and the truck's guns as in 0.1.24 | `tankseat 0`; `jetseat 0`; `roofgun 0`; `turretall 0` |
| The tank without its inside: the gun's sight alone, as before | `tankcabin 0` |
| Quick-time events by the buttons and keys alone; the stab prompts by the trigger alone; doors by the use button alone | `qte 0`; `knifeprompt 0`; `use 0` in `build\pickups.txt` |
| Menus without the laser, and without VR SETTINGS; only VR SETTINGS gone; menus left to mouse and keyboard. (With the first two, what you picked in VR SETTINGS rests until you take the word out.) | `menulaser 0`; `vrpanel 0`; `menubuttons 0` |
| Holding B opens no menu; it opens the menu in a fight too | `pausebutton 0`; `pauseguard 0` |
| The mod's sounds louder or quieter | `handsounds 1.5` (0 to 3) |
| Vibration too weak to feel | `buzzleast 80` (5 to 200) |
| A magnified scope too much for your graphics card: a softer picture in it for a while once you're under 60 frames a second | `scopegov 1` |
| The night scope without the heat of men | `thermal 0` |

## Troubleshooting

**First, make a report.** Double-click **`Make a report.bat`** in the mod's folder. It makes **`BF3 VR report.txt`** there: your copy of the game, Steam, the EA app, VR, the mod's files and whether an antivirus took one, the crashes Windows saw, and all the logs. Your Windows user and PC names, e-mail addresses, account ids and tokens are taken out. Send that one file when you ask for help. (The launcher also makes it each time it stops on a problem.)

**The launcher window stops with a message.** Its last lines say what's wrong and what to do. Press Enter to close it, fix that, and double-click again. All it says is also in `build\launcher.log`.

**The game never comes: Steam is waiting for your click.** The first time you start the game while SteamVR runs, Steam may show a page of its own first, called "VR Theater Screen" (in your Steam's language). Until you've clicked its button to go on, Steam starts nothing, not even when you double-click again. The launcher's window then says: "STEAM IS WAITING FOR YOUR CLICK, and Battlefield 3 doesn't start before it."

- **Where to look:** Steam's window on the monitor (perhaps behind other windows), or SteamVR's dashboard in the headset, with Steam in it.
- **What to click:** the button to continue, not Cancel. The page comes only once. After your click the game starts by itself, through Battlelog as always, and the window says "Steam has its answer: the start goes on by itself." Don't start the game a second time, and leave the window open.
- **Can't find it?** Exit Steam completely (right-click its icon by the clock, **Exit Steam**), close the launcher's window, and double-click `Start BF3 VR.bat` again. With Virtual Desktop take `Start BF3 VR (VDXR).bat` instead: it plays without SteamVR.

The window's words are new: tried in a test, not yet in a real start.

**"A newer start of the mod took over from this one..."** You started the mod twice. Nothing is wrong: the newer window waits for the game now, and this one may be closed.

**The window says the mod's folders aren't there, or closes at once.** Unzip the whole zip first (Extract All) and start `Start BF3 VR.bat` in the folder that makes.

**The launcher can't find Battlefield 3.** It looks where Steam and the EA app install it. If yours is somewhere else, the window asks for its folder: paste the one that has `bf3.exe` in it (for example `C:\Program Files\EA Games\Battlefield 3`) and press Enter. It's remembered for the next time (`build\gamefolder.txt`).

**The launcher says Battlefield 3 has no settings yet.** The game has never been started on this PC, and would open in full screen. Start it once the normal way (Battlelog's PLAY CAMPAIGN), set OPTIONS, VIDEO, FULLSCREEN to OFF, close it, and double-click again.

**Windows says Smart App Control blocked a file.** Smart App Control, in some Windows 11 installs, lets no unsigned program run, and this mod's programs are unsigned: the mod can't run while it's on.

**Nothing in the headset.**
- The VR view starts with the level; the menus before it are a flat screen. F8 switches between the two.
- SteamVR must be running and showing your headset: connect the headset first, then double-click. `build\launch.log` says when the headset isn't connected yet, and what to try.
- Quest with Quest Link or Air Link: make SteamVR the OpenXR runtime (see [Connect the headset](#connect-the-headset)).
- `build\launch.log` also says in plain words what's wrong with the OpenXR runtime, and with the OpenXR add-ons of other programs ("API layers") that load into every VR game. An add-on that can't load into this 32-bit game is turned off for this game alone, and named there.
- Other programs that hook the game's picture can fight the mod: ReShade, 3DMigoto, DXVK, ENB, Special K, SweetFX, an ASI loader, x360ce. The launcher warns about any it finds in the game's folder, and `build\launch.log` names it. Rename its DLL while you play in VR (add `.off` to the end of its name), and rename it back afterwards.
- Programs that draw over games (MSI Afterburner's RivaTuner, the Discord or NVIDIA overlays) do the same: if the headset stays dark or the game crashes as it starts, close them and try again.
- The mod keeps the game in a window by itself, whatever FULLSCREEN says in the game's options (since 0.2.1). In 0.2.0 and before, a game in full screen left the **right eye black**: set OPTIONS, VIDEO, FULLSCREEN to OFF there, or get the newest release.
- The EA app's in-game overlay has crashed one player's game as its picture changed size. If the game closes by itself, turn that overlay off in the EA app's settings and try again.

**The headset connects, but there's no VR view and no gun in your hands, and `build\launch.log` says "bf3.exe build not known".** Battlefield 3 has been updated to a version this copy of the mod doesn't know, as on December 10, 2026. The mod then leaves the game alone, so that it can't crash because of it. Get the newest release from the [Releases page](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/releases). If there's none for your game's version yet, please [report it](#reporting-a-problem).

**The game started flat, without VR (the mod isn't in it).**
- Start through `Start BF3 VR.bat` every time, and click PLAY CAMPAIGN once its window says "The mod is waiting for the game". A game started any other way, or more than 10 minutes later, runs without the mod: close it and start again.
- A line starting with **REFUSED** means that game wasn't started as the campaign (multiplayer, co-op): the mod stays out on purpose. Close that game, then click PLAY CAMPAIGN. If it says that of a game you did start with PLAY CAMPAIGN, please [report it](#reporting-a-problem).
- "Battlefield 3 is running as administrator": don't run the game or the EA app as administrator (in their Properties, Compatibility, untick "Run this program as an administrator").
- **"The EA app failed to start Battlefield 3":** that's the EA app, not the mod. The launcher sets it right once by itself: it closes the EA app, starts the game again, and asks you to click PLAY CAMPAIGN again. If it fails a second time, restart the PC and try again; then, in the EA app's menu, Help, App recovery; then have the game's files checked (Steam: Verify integrity of game files; the EA app: Repair).
- **An injector left over from an older copy of the mod** would put its own, old mod into the game. The launcher stops every one it finds before it starts its own, and says so. To end one by hand: Task Manager (Ctrl+Shift+Esc), Details, `injector.exe`, End task.
- `build\injector.log` has everything the injector saw.

**The controllers do nothing, or you can walk but not shoot, jump or turn.** Click the game's window once: your buttons reach the game only while its window is in front. Also check that the controllers are on and the headset sees them. (Walking goes on behind another window, and so does a gamepad plugged into the PC. `background_pad=0` under `[controllers]` in `build\bf3vr.ini` makes both wait for the window.)

**A button does the wrong thing, or nothing, after you changed the game's key bindings.** The line `Keys:` in `build\bf3vr.log` says which of your keys the mod presses, and which actions have none it can press: see [Controls](#controls). `follow_bindings=0` under `[controllers]` in `build\bf3vr.ini` makes it press the game's default keys whatever you set.

**A mounted gun or the jet's aim hardly follows you.** The game turns them by its own mouse sensitivity for vehicles, and yours is set very low. Raise it in the game's OPTIONS, CONTROLS.

**The view is off to one side, too high or too low.** Sit or stand the way you play, look straight ahead, and hold the right stick's click for 1 s (or press F9). The headset's own recenter does it too (`follow_recenter=0` under `[controllers]` in `build\bf3vr.ini` turns that off).

**Double vision, or the world too big or too small** (some headsets, wide ones most of all). With the headset on and the game's window in front, hold **Page Up** or **Page Down** for half a second, one step at a time, until the world looks life-size and both eyes meet. Each hold changes the zoom of the headset's picture by 5 degrees, and the mod remembers it in `build\bf3vr.player.ini`. A view of your own stays as wide as you made it, and may be black at its edges. To go back to the mod's own view, made for your headset's lenses, delete that file with the game closed.

**The soldier crouches or walks by itself when you only lean** (easy to do seated). With the game closed, open `build\bf3vr.ini` in Notepad and add these lines at its end:

```
[head]
crouch=0
walk=0
```

**Low frame rate or stutter.**
- Set the headset to 72 Hz (the Index: 80 Hz).
- With the game closed, lower `size` under `[window]` in `build\bf3vr.ini`. It's each eye's picture in pixels: 2400 by default, 106 degrees wide (a headset that shows more gets more, up to 2752). At 2160 the view is 100 degrees wide, at 2000 about 95, at 1600 about 83: just as sharp, a little narrower (your headset may show black at its edges), and much lighter for the graphics card. It counts as long as RESOLUTION was never picked in VR SETTINGS: RETURN TO DEFAULT there takes a pick back, and the panel's other picks with it. (A bigger `size` alone is a wider view, not a sharper one: for a sharper picture see the next line. The resolution set in SteamVR or the headset doesn't change the game's picture.)
- RESOLUTION back to 75%, if you raised it in VR SETTINGS. If the game no longer gets to its menu, delete `bf3vr.panel.ini` in the mod's `build` folder and in `%LOCALAPPDATA%\BF3 VR`.
- Lower the game's own graphics settings in `build\gamesettings.txt`, and close programs you don't need.
- Only with a magnified scope at your eye: `scopegov 1` (see [Useful words](#useful-words)).

**A sharper picture.** RESOLUTION in VR SETTINGS: 75% is 2400 pixels for each eye, and how the mod comes; 87% is 2800, 100% is 3200. Close the game and start it again after you pick one. 100% is nearly twice as many pixels, so it needs a strong graphics card. A headset with a wide view gets more of them (a Steam Frame 2752 at 75% and 3584 at 100%): with one, an RTX 3080 held 72 pictures a second in Comrades' parking garage at 75%, and 55 at 100%. (Another size: multiply `size` under `[window]` and `pixels_per_tangent` under `[stereo]` in `build\bf3vr.ini` alike, with RESOLUTION never picked, or RETURN TO DEFAULT.)

**Operation Guillotine stands still after the canal** (0.1.24 or older). It could take up to ten minutes. The level waits there for a gunner whose place is still taken by the last one's body, and the mod kept bodies for ten minutes. They go after the game's own 15 seconds now, which should cure it. On an older version: close the game, change `corpse_seconds=600` to `corpse_seconds=0` in `build\bf3vr.ini`, start again and load the last checkpoint.

**No sounds of your hands.** The mod makes its sounds (reloads, magazines landing, holsters) itself, from your own copy of the game, in the first seconds of a start. Nothing of the game's audio ships with it, and no other program is needed. `build\launch.log`, and the launcher's window, say in one line how many are ready and which output they play on. If some can't be made, that line says which, why, and the one thing to do (most often: have the game's files checked, in Steam "Verify integrity of game files", in the EA app "Manage, Repair"). They're kept in `build\sounds`, or in `%LOCALAPPDATA%\BF3 VR\sounds` where that can't be written. Too quiet or too loud: `handsounds 1.5` (0 to 3) in `build\weapon.txt`.

**The controllers don't vibrate** (no buzz on a shot, at a holster or on a reload). Each hand gets one short soft pulse as your controllers first show up after a start. If you feel none of it, look at these, in this order:
- VIBRATION in [VR SETTINGS](#the-menus), and `vibration` under `[controllers]` in `build\bf3vr.ini` (1; 0 is none, 0.5 half as strong).
- In SteamVR's settings under Controllers, its own switch for this game's vibration (**Use Controller Haptics**) and the strength beside it.
- There too, **Manage Controller Bindings**: this game should be on **Default**. A binding of your own, or one saved under an old version of the mod, may have no vibration in it.
- Still nothing, or too weak? Write `buzzleast 80` in `build\weapon.txt` (every pulse at least 80 ms; 5 to 200) and please [send the report](#reporting-a-problem): the lines with `hello pulse` in `build\bf3vr.log` say what your headset answered.

**It runs very slowly on an AMD graphics card.** Fixed in 0.1.4. If it's still slow, send `build\bf3vr.log`: its line starting with `Skin: the game's uploads` says how your card is read.

**OBS or Discord shows both eyes side by side.** Press **Home** with the game's window in front: the monitor changes between one eye, fitted to the window, and both. Your choice is remembered.

**A prompt doesn't take the grip.** In ordinary play let go of it first and squeeze afresh. A hand holding a magazine, a round or a lever doesn't answer: put it away first. Otherwise press what the game shows (its **Space** is the right stick's click, its **E** the use button, the rest is on the keyboard), and please [report it](#reporting-a-problem) with the mission and the moment.

**A door, a wire or the AT4 doesn't take the grip.** Click with the hand that isn't on your gun's pistol grip: a quick squeeze and let go, the hand kept in place. The AT4 needs both hands empty. The button the game shows always works: the use button for **E**, the magazine button held for **HOLD [R]**. `build\bf3vr.log` says why a squeeze didn't count, in the lines that start with `Use grips:`.

**My hand goes through a gun, or the slap on the bolt release does nothing.** The mod makes each gun's shape the first time you hold it, a few seconds in the background: try again a little later. If it stays so, `build\bf3vr.log` says in one line why the shape couldn't be made: send [the report](#reporting-a-problem).

**A crash, or anything else.** Please report it.

### Reporting a problem

Double-click `Make a report.bat`, open an issue on this page's [Issues](https://github.com/criminalvictory/Battlefield-3-VR-The-Great-Destroyer/issues) tab, and attach the `BF3 VR report.txt` it makes (it has the logs below in it). Say which mission, what you did and what happened, which headset and how it's connected, and your graphics card.

If you'd rather send the logs themselves, they're in the unzipped folder's `build` folder. The next game start replaces them, so copy them first:

- `launch.log`: the launch report, short. Step by step, whether the VR launch worked, up to a level in the headset. Each step says OK or PROBLEM, with what to try. LAUNCH WATCH lines tell if the game stopped handing over new pictures (a long load or a freeze) and where it was waiting.
- `bf3vr.log`: the mod's whole log.
- `injector.log`: how the game was started and whether the mod went in.

These logs name folders on your PC, which can include your Windows user name: look them over before you post them.

## Campaign only

The mod is made for the single-player campaign, and it refuses everything else by itself:

- the injector reads how each new Battlefield 3 was started and puts the mod only into Battlelog's **PLAY CAMPAIGN** start. A multiplayer or co-op start, or one it can't read, gets nothing, and the launcher window shows a **REFUSED** line;
- the mod checks again as it loads, and leaves at once, without touching anything, if the game isn't the campaign.

Once in, the mod stays in that game until it closes. So **close the game before you play online**: never join a multiplayer or co-op game from Battlelog while the campaign you started with the mod is still open.

Never try to get round it: loading anything into the game on online servers can get your account banned. This project contains only its own code: it ships no EA files and none of the game's sounds (those are made on your PC from your own copy).

## Contributors and credits

- [DanInDev](https://github.com/DanInDev): ideas for the holsters (a buzz when a hand reaches a holster spot, and a check that the game really switched guns after a draw) and the method for grenades by hand (`build\grenades.txt`), shared from his own work on the same game engine.
- [CaptainBrannigan](https://github.com/CaptainBrannigan), who makes [WarfighterVR](https://github.com/CaptainBrannigan/WarfighterVR): his research into the game engine, offered for this mod. What came of it: walking goes on behind another window, the mod presses the keys you've set yourself, more kinds of controllers, a warning about other programs in the game's folder, and the headset's own recenter.
- [FrostbiteVR](https://github.com/justiceofrip/FrostbiteVR): the per-eye picture is made the way FrostbiteVR renders Bad Company 2, the game itself drawing a second complete view for the other eye; this mod found the same in Battlefield 3's own code.
- The mod's programs are built with the [OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) (the Khronos Group, Apache 2.0, with JsonCpp) and [MinHook](https://github.com/TsudaKageyu/minhook) (Tsuda Kageyu, BSD 2-clause), and the scopes' upscaling filter is AMD's FidelityFX Super Resolution 1 (MIT). Their licences are in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt) and in the release's `licenses` folder.
- This is a fan project, not affiliated with or endorsed by Electronic Arts or DICE. Battlefield is a trademark of Electronic Arts.

---

## License

The mod's own code is under the [MIT License](LICENSE): use it, change it and share it, keeping the copyright line and the license text with it. The libraries it's built with keep their own licenses ([THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt)). Battlefield 3 is EA's: nothing of the game is in this repository.

## For developers

Everything below is about building the mod from source and how it works. Every change is logged in [CHANGELOG.md](CHANGELOG.md).

### Status

**Pre-alpha (experimental).** Ten of the twelve missions play from start to end in VR. What's missing stands under [What works today](#what-works-today) and [Known issues](#known-issues).

### Building

Needs Visual Studio with the C++ workload (it brings CMake and Ninja). Then run:

```
build.bat
```

This fetches the OpenXR SDK and MinHook and produces `build\bf3vr.dll`, `build\injector.exe` and the tools
(`build\gamesounds.exe` and `build\gunshape.exe` among them), with the C runtime built in. `tools\package.ps1` makes the release zip
from one commit: a clean build of it, the settings it's played with, checked for anything private.

### Running from source

`Start BF3 VR.bat` in the repository's root starts a build from source just as the release does (it uses
`build\`): SteamVR, the injector and the game. By hand:

1. Start SteamVR.
2. Run `build\injector.exe`. It waits for the game, and puts the mod only into a campaign start.
3. Start the campaign from Battlelog. The mod loads a few seconds after `bf3.exe` starts, and switches to
   the headset's view by itself once the player's soldier is in a level.
4. Settings live in `build\bf3vr.ini` (created on first run); the log is `build\bf3vr.log`.

A fresh build has none of the settings files the release ships in its `build` folder (`bf3vr.ini`,
`weapon.txt`, `pickups.txt`, `recoil.txt`, `holsters.txt`, `gamesettings.txt`, `grip.txt`, `pistol.txt`, `aimroute.txt`,
`m320grip.bin`): without them the mod starts from its own defaults, which aren't how it's played. Copy
them from the release into your `build` folder.

The mod fixes up a Steam quirk on its own: games launched while SteamVR runs get the 64-bit
runtime path, which a 32-bit game can't load. And with another OpenXR runtime active (a Quest's
Meta runtime), it points the game at SteamVR's 32-bit one (`[general] prefer_steamvr=0` leaves the
OpenXR loader's own choice).

### What works, in detail

- **Per-eye stereo** (the default): BF3 draws both eyes itself, every frame, from the same game
  state, each from its own camera half your eye distance from the middle of your head: real depth
  everywhere and no halo. It uses a developer setting the retail game still has,
  `GameRenderSettings.SplitScreenTestViewCount`: set to 2 the game draws a second complete view
  beside the first. `src/views.cpp` hooks the function that builds the frame's views and makes them
  the two eyes (the left eye in the left half, the right eye in the right half of a window twice as
  wide), and each eye is shown its half. This is how FrostbiteVR renders Bad Company 2 (a native
  second view), found in BF3's own code. BF3 draws the gun and arms of both views from one camera,
  so the free hands and gun are shifted per eye by the mod (the game's own arms, with free hands
  off, have no depth of their own). Two full views hold the headset's 72 fps on the PC the mod is made
  on (Rock and a Hard Place, Comrades, Night Shift's mall and Going Hunting, December 2026).
- **A steady frame rate**: every frame, BF3 asks Windows for the PC's memory statistics
  (`GetPerformanceInfo`), and Windows counts every process and thread on the computer to answer:
  11 ms of the 13.9 ms a frame has at 72 Hz, with SteamVR, a browser and the usual apps open
  (380 processes, 7,800 threads). Made in 2011, it took microseconds then. The mod answers it from
  a copy refreshed once a second (`src/perfinfo.cpp`); with two views the frames no longer missed
  the headset and turning with the stick stopped stuttering.
- **Stereo 3D from depth** (Ctrl + Scroll Lock): every game frame becomes both eyes. Each pixel is shifted
  sideways by the eye's offset over its distance, read from BF3's own depth buffer, so both eyes
  update every frame and head turns no longer double the picture (alternate-eye rendering, one
  frame per eye in turn, did). The gun and arms get their real depth too: BF3 draws them squeezed
  towards the eye and marks them in the stencil buffer, so the mod un-squeezes exactly those
  pixels. Cheaper than per-eye views, but around near things against far ones it shows a soft halo.
  Ctrl + Scroll Lock cycles per-eye views / depth 3D / hybrid / alternate eyes / mono / frozen; tuning is
  in `build\depth3d.txt` (see below).
- **Head tracking**: the head turns the picture, including tilt.
- **Motion controller aiming**: the controller of the hand that holds the gun aims; bullets, muzzle
  flash and the gun model follow it. Buttons and sticks are sent to the game as keyboard and mouse, except the smooth turn:
  in stereo the right stick's turn goes into the look angle the mod writes each frame, which the
  picture follows, so it turns in step with the frames (`[controllers] turn_degrees`, 266° a
  second at full deflection; TURN SPEED and the steps of TURN in VR SETTINGS). As a mouse move once a
  frame it stuttered: BF3 reads the mouse on a rhythm of its own, and about 6 times a second a frame
  barely turned and the next turned double.
  In theater mode the stick still moves the mouse, a little every millisecond.
- **Square window**: in windowed mode the game draws square (`[window] size`: 1600 in the code, 2400 in
  the release), which gives more view top to bottom and a sharper headset image; with per-eye views twice
  as wide (4800×2400: each eye a square half). That may be bigger than the monitor, so the window on the
  desktop is fitted to the monitor instead (borderless, in the shape of the picture it shows) while the game still draws
  at that size: see [Streaming and recording](#streaming-and-recording).
- **Floating screen** (theater) mode as an alternative to stereo.
- **Wide field of view** (on by default: 100° in the code, 106° with the release's `size`; Page Up /
  Page Down, each held half a second with the headset on, to tune; Delete on/off with the developer's keys
  on): the campaign renders a fixed 55° whatever the menu says, which in a headset looks like a square window. The
  mod widens the render, cull and first-person views each frame, and rescales the gun and arms'
  projection where it is uploaded to the graphics card, so they keep their real size. The
  headset image is shown at the same angle, so the world stays life-size.
- **Each eye's picture made for its own lens** (on by default since 0.2.1; `lensfit 0` in `build\weapon.txt`: off): a lens sees farther
  outward and down than inward and up, so a picture around straight ahead leaves a part of it black. The headset says how far each of
  its lenses sees; each eye's window is moved outward and down to the middle of that, and made as wide as it takes, at the same
  sharpness. The game draws the real world there. With RESOLUTION at 75% that is 2400 pixels an eye on a Quest 3 and 2752 on a Steam
  Frame. See `docs/research/lens-fit.md`.
- **Free hands** (Insert on/off, on by default): the gun is drawn in the hand that holds it, pointing
  where its controller points, held where the game's own hand holds it, with its scope and stock;
  the free glove follows its own controller, its fingers following yours: the trigger
  curls the index finger, the grip the other three, and resting your thumb on the stick folds
  the thumb in (all three: a fist; the grip alone: pointing). Relaxed, the fingers are a little
  curved and apart. (New and not looked at in the game yet: they open as yours leave the controller,
  `fingerfollow`, and the thumbs lie still while you walk, `thumbstill`.) Each finger bends at its own
  joints (`src/handpose.cpp`), and three small cracks in the glove model that bending opens are filled.
  The arms are drawn as well: each forearm is worked out from its hand and an elbow (`src/armik.h`), the
  hand bends at the wrist, and the sleeve goes up to the shoulder (`docs/research/arms-by-level.md`). On
  foot the rest of the body is left out. With "lineup 1" in `build\pouch.txt` (off, it was pressed by accident too
  often), the left View button on the Steam Frame lines the glove up: the first press holds it
  still, put your hand into it and press again (kept in `build\grip.txt`, with
  "spread 0.7" for how far apart the relaxed fingers are and "leftwidth 1.15" for the palm's
  width, used only with `leftlikeright 0` in `build\weapon.txt`: since 0.1.21 the left glove is posed as the right one is, at the glove's own width). Without one, the line-up made on the test setup's Steam Frame is used. BF3 draws the first-person arms in a space of their own whose origin jumps a metre at a
  time as you walk; each draw places the hands with the eye and axes of the view-projection it is
  drawn with, so they stay steady while moving.
- **Both hands on the rifle** (told for the gun in the right hand; the other way round works the same):
  squeeze the left grip with the left hand at the handguard and the glove takes hold there (the game's own grip for this gun) until you let go of the grip. While it
  holds, the gun points from your right hand towards your left, and the game aims along it, as long
  as your left hand is where a handguard could be: with it beside, below or behind the right hand,
  or the hands closer than 10-15 cm, the right hand alone points the gun. The change eases in and
  out over about a tenth of a second, letting go too, and a sudden jump of the left controller's
  tracking can't throw the gun across the view. (Before, the rifle followed the left hand wherever
  it went while the grip was squeezed, and swung round in one jump.)
- **God mode** (End on/off, on by default): the campaign runs the game's own server inside
  `bf3.exe`, and the health that decides deaths is the server's copy of your soldier. The mod finds
  it every spawn and keeps health and maximum health at `[god] value` (100000), so hits are undone
  the next frame and the screen stays clean. Scripted deaths still happen (leaving the area of
  operation fails the mission).
- **Bodies** (`[world] corpse_seconds`; 0 in the release: the game's own 15 s): how long dead soldiers
  lie before the game removes them. A higher number keeps them longer (tested at 600: none of 12 removed
  in 3 minutes). Exactly 600 counts as 0 now, because every release's file up to 0.1.24 says it. Bodies
  that lie long are also the likely cause of Operation Guillotine standing still after its canal: the
  level waits there for a gunner whose place a body still holds (`docs/research/missions/guillotine.md`).
- **Magazine eject** (X): on guns with a magazine button (the M416, M16A4, M4A1, KH2002, the pistol)
  a tap drops the magazine out of the gun, and it falls to the ground. Its rounds go back to the spare
  ones and one stays in the chamber. Guns without a button (the AK family, the G3A3) have the magazine
  pulled out by hand, or knocked out by the new one. Holding X is the game's own reload. With the
  magazine out the round in the chamber still fires, once. The mod keeps the game from ever seeing a dry
  gun, which it would reload by itself. The ammo is the count in the game's own server, which decides
  firing.
- **All ammo from the belly** (the rifle, the pistol, the launchers, the grenade launcher, any gun):
  with the magazine out, the bolt locked back on an empty one, or the grenade launcher open, bring
  your free hand to your belly and squeeze its grip (nothing is drawn there). The gun's own
  magazine (or a 40 mm round) appears in that glove. Bring it under the magazine well, top
  first: it's caught below the well's mouth, straightened as you push, slides only along the well,
  and seats when pushed home. Only then do its rounds go in. Let go of it on the way and it falls to
  the ground; let go of it at the belly and it goes back. With any other gun,
  squeezing there is the game's own reload. `build\pouch.txt` changes the place (`zone below forward
  reach`), turns it off (`pouch off`), lets a tap of X put a magazine in (`xinsert 1`), stops other guns
  from reloading there (`anygun 0`), and runs a scripted hand for pictures (`test 1`, `test 2 -0.05`).
- **Free hands** (every gun the mod has a hold for): the right grip button holds the rifle. Squeeze it once, and
  letting it go lets go of the rifle: it stays held by a hand on its handguard alone (still aimed,
  nothing fires) or it falls, or is thrown if the hand was moving. It lands with the game's own
  sound of a dropped gun and lies there until a hand takes it. Squeeze either grip at it and it's in
  that hand at once, by its pistol grip; that hand's trigger fires it (the left trigger with the
  rifle in the left hand). The free right hand relaxes, points and makes a fist from its own
  controller. With the rifle on the ground, holding X is the game's own pickup of a gun lying near.
  After the headset is off and on, or a cutscene, a hand must squeeze again before letting go
  drops anything. `build\freehands.txt` with `off` turns it all off (the rifle stays in the right
  hand as before).
- **Names and triangles on the men and vehicles themselves**: whenever the game shows a squad man's
  name or an enemy vehicle's orange triangle, it stands over that man's own head or over that vehicle,
  as far away as he is, the same in both eyes, and a name far off stays readable (seen on tanks and
  trucks, on men not looked at yet). Nothing is added: what
  the game doesn't show isn't there, and it goes when the game takes it away. `build\weapon.txt`
  `hudnames 1 1.2` makes them a fifth larger (0.4 to 2); `hudnames 0` leaves the names out and takes the
  orange markers off as before (the picture under the HUD is kept and put back wherever the HUD made it
  more orange; `orangemarkers 1` keeps them then).
- **No hit markers, no crosshair**: the X the game flashes round the middle of the view when your rounds
  hit (its hit indicator, on foot and in a vehicle's seat) is left out of the HUD, as the game's crosshair
  is: in a headset both sit at the middle of your view, not where your gun points. Found in the game's
  own HUD files: its own 16x16 picture, known by its data as the game makes it. `build\weapon.txt`
  `hitmarkers 1` keeps it (`crosshair 1` keeps the crosshair).
- **The HUD whole in each eye**: the game lays its HUD and its menus out over its whole window, in VR both
  eyes side by side, so what belongs in the middle (a subtitle, a prompt, the pause menu) would lie on the
  seam between the eyes, and all of it would jump to another place while you're hurt or have the gas mask
  on. The mod (`hudeye 1`, on for everyone) lays the HUD, the pause menu and the main menu after a mission
  into each eye's own square, the same in both, always; `build\weapon.txt` `hudeye 0` is the way back. With
  the menus' laser on (it is without a line) the window shows the menu, and the mouse finds its rows there.
  **With `menulaser 0` the mouse doesn't move with the menus:** the game then looks for the row under the
  pointer where its own layout has it, so a click on one row can pick another, or none. Move the highlight
  with either stick (or the arrow keys) and pick with **A** (or Enter), **B** goes back; or press F8 for the
  flat screen, where the mouse hits (and F8 again for VR). After EXIT TO MENU the main menu goes back to
  the flat screen by itself (`menuflat 0`: it stays in each eye).
- **An empty view, the markers at their own things**: the corner panels (the rounds, the grenades, the
  stance; the compass) and the red arcs that show where a hit came from are left
  out, as the hit markers are. FOLLOW, MOVE and the game's other markers stand on their own man or place in
  each eye; the subtitles, the objectives, the tips, a mission's name card and the quick-time prompts are a
  couple of metres ahead, inside the middle of the view, on foot, in a seat and in a scripted scene (the
  jet's helmet display is a thing of its own: `docs/research/jet-helmet-display.md`). `build\weapon.txt` `gamehud 1` brings the game's whole HUD back, its corners
  moved in to where you can read them; `hudcorners 1`, `hitmarkers 1` or `huddamage 1` one part
  of it; `hudplace 0` leaves the HUD as the game lays it out. The other words: `docs/research/hud-place.md`.
- **Your left hand stays yours** on a gun the game reloads or raises itself (a gun run dry, the raise
  after a cutscene): the game's own left hand is drawn on the gun only while your left controller isn't
  tracked; its parts (the magazine, the SMAW's rocket) move as the game moves them. `build\weapon.txt`
  `gameleft 1` brings back the game's left hand through its own moves. In ordinary play a hand whose
  controller the headset can't see isn't drawn at all, nor the gun in it (`unseenhands 0`: drawn as
  before; not looked at in the game yet).
- **The right glove's trigger finger** pulls with the trigger; **the ACOG's reticle and red cable**
  are drawn brighter (`scopeboost`).
- **Spent casings** come out of the drawn gun's ejection port on every shot (the 5.56's, the 9 mm's and
  the M240's links): each casing's world placement is moved on the graphics card with the gun near the
  port, less as it flies, not at all once it's 1.3 m out, so the ones on the ground stay where they
  fell (`build\weapon.txt` `casings 0` leaves them where the game throws them). The game takes them away
  after a second or so. Casings are heard where they land, other calibres' too, from the game's own
  recordings (`casingclink 0`: they aren't). `casings 2` has them lie there for 20 seconds: never tried in
  the game.
- **The muzzle flash and smoke** come from the drawn gun's barrel: the game's own, moved with the gun
  on the graphics card, whole quads at a time, those in a long shape round the line of the game's
  barrel, 0.6 m around it and 2.2 m past its muzzle (`build\weapon.txt` `flashquads 0` leaves them
  where the game has them). As in the game itself there's more smoke than fire, a flame now and then.
  Dirt thrown up where a bullet lands stays there, unless that's within about 3 m. When the shooting
  stops the smoke stays in the air as the gun moves on.
- **Your head moves the view** (6DoF): lean, duck and peek up to 25 cm freely and 32 cm at most; walk
  in your room and the soldier walks under your head; crouch for real and the game's soldier crouches
  with your eyes staying where they are; a small movement in cutscenes and rides. The right stick's
  click, held 1 s, sets where standing is. `[head]` in `build\bf3vr.ini`: `position`, `walk`,
  `crouch`, `lean`, `lean_most`, `follow_start`, `stick_full`.
- **Reloading by hand** (the rifle): run dry, the bolt locks back and the gun won't fire. With a
  full magazine in, either slap the bolt release on the left of the receiver, behind the magazine
  well, with your free hand (the flat-screen game's empty reload), or put that hand on the
  charging handle at the back of the receiver's top, hold its trigger, pull back at least
  4.5 cm and let go. A full pull of a loaded gun throws its live round out. The handle slides
  back with the hand and springs home. The ejection port's cover swings open on its hinge when the bolt
  moves (a shot, the bolt locked back, the handle drawn) and shuts again once it has been still for a
  moment.
- **The guns' collision shapes**: what keeps the free hand out of the gun and feels the slap on the
  bolt release is a distance field per gun (`build\guns\<name>.bin`). They're made from the game's
  own meshes, so none is in this repository or the release: the first time a gun is held, the mod
  reads its mesh back from the graphics card and makes its shape in the background, on a thread of
  the lowest priority, a few seconds a gun, once (`src/shapemake.cpp`, `src/shapecut.h`, the recipes
  in `src/shaperecipes.h`; `tools/gunshape.cpp` does the same by hand). Until then, or if it can't be
  made (`bf3vr.log` says why in one line), the hand goes through that gun and everything else works.
- **Reload sounds**: the magazines, bolts, levers and launchers sound as the game's own: the
  clips are cut out of the game's own sound files on the player's PC, by the mod itself as it starts
  (`src/soundmake.cpp`; which stretch of which wave: the table in `tools/gamesounds.cpp`; where the
  waves lie: `src/soundaddr.h`, written by `build\gamesounds.exe --addresses`), so none
  of the game's audio is in this repository or the release. The mod plays them at the gun when the
  hands do the same; they follow bf3.exe's volume in Windows like the game, and the volume set in the
  game's own options (`src/handlevels.h`; that part not tried in the game yet).
- **The vehicles**: the tank, driven and aimed from one seat (`src/tankseat.h`, `src/tankrun.cpp`), the
  mounted guns in both hands (`src/mountgun.h`, `src/turrethold.h`), the jet's back seat with Hawkins'
  whole body (`src/jetseat.h`, `src/jetwhole.h`), and the gunship's and the jet's targeting cameras all
  around you (`src/podrun.cpp`). `docs/research/tank.md`, `docs/research/mounted_gun.md`.
- **The tank's inside**: the game goes on drawing the view outside, and the mod puts that picture on the
  inside's upper screen and draws the rest itself, with its own light (`src/cabinrules.h`,
  `src/cabindraw.h`, `src/cabinrun.cpp`). The steel, the sticks, the gloves and the toy are cut out of the
  game's own files on the player's PC, so none of them is in this repository or the release.
  `docs/research/tank-cabin.md`.
- **A solid world**: the gun and the hands ask the game's own physics where the surfaces are
  (`src/solid.h`, `src/solidrun.cpp`), and an empty hand lies on them by the thing's drawn shape
  (`src/handglide.h`). What a level draws and its physics doesn't know, a crate or a barrel, has a shape
  of its own (`src/solidprops.h`). `docs/research/solid-world.md`, `docs/research/solid-props.md`.
- **The knife's point**: where the drawn blade meets a man, the damage of the game's own takedown is dealt
  (`src/knifestab.h`, `src/stabkill.h`, `docs/research/knife.md`).
- **The menus**: the laser moves the game's own pointer (`src/menulaser.h`), and VR SETTINGS is a panel of
  the mod's beside them (`src/vrpanel.h`).

Tested on a Steam Frame through SteamVR's OpenXR runtime with an RTX 3080.

### Known issues

- **"Are you sure?" boxes:** B doesn't close them, and A says yes. To say no, point at CANCEL and pull the
  trigger. While the laser points, two rows are lit: the trigger picks the pale blue one.
- **In a blurred opening scene**, like Uprising's, B may have to be held a second or third time for the
  pause menu. While that menu is open in Comrades' car ride, the car around you is missing.
- **With your gun lying on the ground the knife can't be drawn.** Pick the gun up, or put it on a shoulder
  first.
- **The first draw** of each gun in a level comes a third of a second late.
- **Comrades' gas mask** pops on, comes off to one side, and an empty hand can hang beside it.
- **The films before the missions** are split between your eyes (`filmscreen 1` in `build\weapon.txt` is made
  against that, and wasn't tried in the game yet).
- **The tank's zoom** waits for a fresh pull after the pause menu.
- **Your gun dips** for a moment when you walk fast past the gap between two desks, and an empty hand skips
  about 10 cm when it slides fast along the ground into a crate's edge.
- **At a mounted gun** you can see stripes in the cloth by your armpits when you look far down.
- **With a scope at one eye** the other eye can see a part of the scope's mount stick out past its rail
  (M416, AS Val).
- **Blackburn's bare arm** (Semper Fidelis, The Great Destroyer) ends at the elbow when you reach far out.
  `armsall 1` in `build\weapon.txt` is made against that, and wasn't tried in the game yet.
- **Guns still in the game's own hands** keep their flash and smoke where the game has them, off the barrel
  by as far as you lean, and their arms can look stretched near the shoulder: that part of the model is
  normally off screen.
- **Operation Swordbreaker's laundry door**, a fault of the game's own: load the checkpoint after the fist
  fight in the cellar, and the street door stays shut. The mod opens it now: walk on past the fallen rack
  towards the door, and it opens about 3 seconds later (`levelfixes 0`: it stays shut).
- **The charging handle** of the M416, the M4A1, the M16A4 and the Mk11 sounds like the G36C's: the game has
  no sound of its own for theirs.

With settings changed:

- With the game's HUD brought back but not placed (`hudplace 0`, or `hudcount 0`) its ammo count shows
  one round more than the gun holds (31 for a 30-round magazine). The mod keeps one extra round in the
  game's own count, so that the game never reloads a gun by itself on top of your hands; the trigger stops
  at the real count. With `gamehud 1` the HUD alone is told the real one as it asks (`src/hudgame.cpp`).
- Per-eye views: keep `[stereo] async_handover=0`: handing frames to
  SteamVR on a thread of its own switches the graphics device to its locked functions, which go
  round the mod's draw hooks (the gun's FOV fix and free hands stop).
- Depth 3D: around near things against far ones (the gun, a soldier against the sky) the gap the
  other eye would see behind them is filled from the background beside it, which can look like a
  soft halo. `bias -1` / `bias 1` in `depth3d.txt` keeps one eye exactly as the game drew it and
  puts all the filling in the other; hybrid mode (Ctrl + Scroll Lock) alternates which eye is drawn.

Scenery no longer disappears when the controller aims away from where you look: the camera BF3
decides what to draw from is found once with the cull hunt (F10, then F6/F5: developer's keys) and turned with the
head like the render cameras.

### Streaming and recording

In 3D the game draws both eyes side by side, twice as wide as it is tall, at the headset's size
(`[window] size` per eye). Once the headset has its frame, the mod draws over that picture with one
view, the left eye's, so whatever records the game gets a normal-looking picture: 85° across, and
steadied while you wear the headset (small head shakes taken out, the horizon kept level). The
headset's own picture isn't touched. **Home** switches between this view and both eyes (saved; only
while the game is in front).

The game's window on the desktop fills the monitor, borderless, in the view's shape (16:9; 2:1 with
both eyes), and shows the same view: the game still draws at the headset's size, told its window is
that big, and Windows scales the picture into the window. `[window] fit=0` puts back the window as big
as the game draws, bigger than most monitors (the desktop then shows only its top left).

- **OBS and Streamlabs:** a *Game Capture* source, mode *Capture specific window*, window
  *[bf3.exe]: Battlefield 3*, then right-click it → *Transform* → *Stretch to screen* on a 16:9
  canvas. The view is drawn 16:9 into the 2:1 picture, so stretching it puts it back in proportion.
  The mod finishes each frame before any capture hook sees it, so no capture setting needs changing.
- **Discord** (*Go Live*, streaming Battlefield 3): Discord copies the window as Windows shows it, so
  it gets the whole view, 16:9. (With the window bigger than the screen, Windows kept only its part on
  the monitor up to date, and Discord showed that part moving in a corner of an old, frozen picture.)
- **Other recorders that hook the game** (Fraps, Bandicam's game mode) should get the same view. One
  that saves the game's own frame at its size records it 2:1: stretch it to 16:9, or set
  `stream_aspect=0` for a picture drawn in its own shape.
- **Screen, display or window capture** sees the window as it is on the monitor: the whole view.

`[stereo]` in `build\bf3vr.ini`: `stream_view` (1 = on), `stream_fov` (degrees across),
`stream_aspect` (the shape it's drawn for; 0 = the window's own), `stream_fit` (1 = the whole eye's
picture, black at its sides), `stream_steady` (1 = steadied), `stream_tilt` (degrees below where you
look). The subtitles stand inside the middle of each eye's view now, so the stream should show them;
the pause menu may be cropped (Home shows both eyes).

### Keys and settings

The controllers' buttons are under [Controls](#controls) above. On the Steam Frame, A, B, X and Y are
all on the right controller; the mod uses SteamVR's own Frame controller profile
(`XR_VALVE_frame_controller_interaction`). On Touch-style controllers X and Y are on the left. The other
controllers' OpenXR profiles (`src/xrprofiles.h`: `hp/mixed_reality_controller`, `microsoft/motion_controller`,
`htc/vive_controller`, `htc/vive_cosmos_controller`, `htc/vive_focus3_controller`, `bytedance/pico4_controller`) are
suggested where the runtime offers them, their extensions enabled only where it does; a grip that's a button feeds the
same float action (0 or 1); the Vive wands' right trackpad counts only clicked away from its middle (`PadTurn`). A hand
whose grip pose the runtime doesn't give while it gives that controller's aim pose is placed from the aim, by the
aim-to-grip learned from the right controller.

`[controllers]` in `build\bf3vr.ini` also has `background_pad` (1: the game's `ClientSettings.UseGlobalGamePadInput`
set, so the left stick walks through the game's pad with another window in front; keys and clicks still need its
window), `follow_bindings` (1: every key the mod presses follows the player's `GstKeyBinding.infantry` lines in
`Documents\Battlefield 3\settings\PROF_SAVE_profile`, read only, `src/keybind.h`), `other_controllers` (1: the six
profiles above and their extensions), `grip_from_aim` (1: a grip placed from its aim, as above), `finger_touches`
(1: the triggers', grips' and thumbs' touches are added to the controllers' bindings as the game starts, for the hands'
fingers to follow the player's own, `fingerfollow` in `build\weapon.txt`, on without its line; 0 leaves them out), `finger_joints` (0, off: 1 asks the headset for its own finger tracking too) and `follow_recenter`
(1: the runtime's own recenter, `XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING` for LOCAL, recenters the mod's view
once it has taken) and `vibration` (1: how strong the controllers' vibration is, 0.5 half, 0 none; `src/buzzplan.h` has each
controller's shortest and weakest pulse, `docs/research/vibration.md` where they come from; weapon.txt's `buzzleast 0` sends every
pulse as it's asked for, `buzzhello 0` leaves out the pulse at the start). `[general] folder_report` (1: the launch report names other programs' DLLs in the game's folder,
`src/conflicts.h`). Each but `finger_joints` is on by default; 0 is the mod as it was before it.

The mod's keys count only with the game's window in front, as the game's own keys do.

| Key | Action |
|---|---|
| F8 | Switch floating screen / stereo |
| F9 | Recenter |
| Insert | Free hands on / off (the game's own arms) |
| End | God mode on / off (saved) |
| Home | Stream view on / off: one eye in the window and OBS, or both eyes (saved) |
| Page Up / Page Down | Held half a second with the headset on, one step a hold. With the wide view on: its angle, 5° a step. Otherwise: zoom of the headset image (saved; for double vision) |

The developer's keys below do nothing unless `build\bf3vr.ini` has `dev_keys=1` under `[general]` (read
at each press, no restart). They're off by default so that a stray key can't change a saved setting
or start a memory scan: F12 is also Steam's screenshot key.

| Key | Action |
|---|---|
| Delete | Wide field of view on / off (saved) |
| F1 | Flip which way the gun model follows the hand |
| Ctrl + F4 / Ctrl + F2 | Flip head yaw / pitch direction (saved; not needed: the direction is BF3's) |
| F7 | Swap eyes |
| F11 | How many frames old the head pose each eye image is shown with (0-3, default 1; saved) |
| F10, then F6 / F5 | The camera finder, then the cull hunt / saving the copy found |
| F12 | The skeleton finder |
| Ctrl + F3 | The look-angle finder |
| Ctrl + Scroll Lock | 3D method: depth 3D / hybrid (each frame from one eye, the other from its depth) / alternate eyes / mono / frozen |
| Pause | Skinning research hooks on / off (off by default: they cost frame rate) |

`build\hands.txt`: gloves palette numbers ("0-23" left hand, "24-54" right hand, or "all") and
"shift x y z" in metres. On foot the bones' axes are x right, y up, z back towards you.

`build\weapon.txt` (research on the rifle's three draws): "4 shift 0 -0.3 0" moves bones of the
colour pass ("hide" instead of the shift hides them), "pass 1: 0" / "pass 2: 4-5" names the bones
of its other draws (the magazine's rounds, the depth pass), "watch" logs which bones move, "dump"
writes the gun's mesh to `build\gun_*.bin` once, "floor 0.05" sets where a dropped magazine stops.

#### Depth 3D tuning: `build\depth3d.txt`

Read a few times a second while the game runs, e.g.
`strength 0.7 min 0.3 gun 2.4 mask 32 bias 0 fill 1 debug 0 show 0 hold 0`:

| Word | Meaning |
|---|---|
| strength | share of your real eye distance used (1 = full) |
| min | nearest distance in metres anything counts as |
| gun | the gun and arms' distances are multiplied by this (1 = off) |
| mask | stencil bits marking the gun and arms (BF3 uses 32; 0 = use "below" metres instead) |
| bias | -1 / 1: the left / right eye gets the game's own picture, the other eye all the shift |
| fill | gaps behind near things: 0 stretched, 1 mirrored, 2 mirrored and softer |
| debug | 1 distance in coloured bands, 2 distance as grey (white = 2 m), 3 the stencil |
| show | 1 = the desktop window shows the right eye |
| hold | 1 = freeze the picture (both eyes keep being made from it) to compare settings |
| save N | when N changes, both eyes are written to `build\eye_left.bmp` / `eye_right.bmp` |

`tools\eyebmp.ps1` turns the saved eyes into PNGs and reads distances or stencil values from them.

The hand's turn is now read from each camera the game builds, so the picture no longer sways as
the arm moves at any frame rate (the old fixed frame lag is only a fallback).

Finders and tests (needed once per setup; see the log for results):

| Key | Action |
|---|---|
| F10 | Camera finder (look around, turn and walk after the beeps) |
| F6 / F5 | Cull hunt: with the arm held out so scenery is missing, tries one camera copy every 3 s / F5 saves the one that brings it back |
| Ctrl + F3 | Look-angle finder |
| F12 | Gameplay skeleton finder (research: it turned out not to drive the drawn arms) |
| F15, F13 / F14 | Draw hunt, driven by `tools/drawhunt.ps1` (keys no keyboard has): hides half the skinned draws at a time until the one asked about is found |

`tools/selfcheck.ps1` confirms from the log, after a launch, that the hooks, OpenXR session, wide
view, god mode, bodies and the 3D's depth buffer all came up.
`tools/weapontest.ps1` tries weapon.txt settings in turn and puts the game's own picture for each
side by side (saved by the mod, so no screenshot shows an old frame). `tools/videoframes.ps1` pulls
frames out of a recording (Windows' own media components, no ffmpeg) into one sheet.
`handview.exe` (built with the mod, from `tools/handview.cpp`) draws the left glove from its mesh
dump in finger poses, each from four sides, without the game: `handview build out.bmp
0,1,1,1,1,0.7` (index, middle, ring, little, thumb, spread). It reports how deep fingers sink into
each other, whether the depth passes stand out of the glove, and with "a=1" the glove's pieces
and openings; "c=-1" culls back faces as the game does.
`sampler.exe` (built with the mod, from `tools/sampler.cpp`) shows where BF3's threads spend their
time, from outside the game: `sampler 5 10` pauses the 10 busiest a thousand times a second for
5 s and lists, per thread, the code it ran and the system calls it waited in, with the game code
behind them (it found the 11 ms memory statistics call). Thread CPU is read from cycle counts:
Windows' thread times are only charged at clock ticks and make bursty threads look idle.
`capture.exe` records what the PC plays (`capture record 7 take.wav`), shows how loud each 10 ms
was (`loud`), cuts mono clips (`cut take.wav 3.19 0.28 bolt.wav 4.17`, the gain undoing bf3.exe's
volume slider at the time) and lists each app's volume (`sessions`); `playtest.exe bolt` plays a
clip as the mod does. `anglescan.exe` finds the look angles from outside the game (pairs that
match the game camera; `test` nudges each), what points at an address (`refs`), pointer paths
from the soldier (`path`), and the level's ambient occlusion settings (`ao`).
`tools/drawhunt.ps1` presses the hunt keys and game keys (by scan code: the game ignores keys
sent by virtual-key code alone; `-Action fire` holds the mouse button across frames, `f16` is
the magazine button, `f17` turns as the right stick does for 3 s, with the turn's evenness frame
to frame in the log) and takes screenshots while BF3 is in front; `tools/say.ps1`
reads test instructions aloud. Memory tools for campaign research, run with the 32-bit
PowerShell: `peek.ps1`/`peekabs.ps1` (read), `poke.ps1`/`pokeabs.ps1` (write, refusing unless the
expected value is there), `watch.ps1`/`watchabs.ps1`/`treewatch.ps1`/`treediff.ps1` (watch values
change), `findref.ps1`/`findtext.ps1`/`findfloat.ps1` (search), `fields.ps1`/`owner.ps1` (read
BF3's own type tables), `soldiers.ps1`/`corpses.ps1` (the server's soldiers and their bodies),
`findints.ps1`/`pokeint.ps1` (find and set whole numbers such as the ammo), `pathto.ps1` (pointer
paths from an object to an address), `dwords.ps1` (memory as values, pointers into bf3.exe named).
Code research: `dumpimage.ps1` saves bf3.exe as it is in memory (its code is only decrypted there)
to `build\bf3_mem.exe`, which Visual Studio's `dumpbin /disasm /range:...` disassembles;
`findcode.ps1` lists where the code uses an address (a global, a function, a string), with the
instructions around it. `tools/alarm.ps1` rings on every speaker at once (with SteamVR running,
Windows' default output is the headset) to call the tester back when a test is ready.

`CAMERA_GUIDE.md` describes finding the camera by hand with Cheat Engine instead.

### How it works

- `src/d3d11_hook.cpp`: hooks `IDXGISwapChain::Present` to grab each finished frame.
- `src/xr_runtime.cpp`: OpenXR session on the game's own D3D11 device; submits frames as a
  floating quad or as per-eye projection views. `src/xrpick.h`: which OpenXR runtime the game uses
  (SteamVR's 32-bit one when another is active).
- `src/camera.cpp`: hardware write breakpoints on BF3's camera copies. Right after the game writes
  one, the mod shifts it per eye and turns it to the head.
- `src/aim.cpp`: writes the player's look angles, so the game aims where the controller points.
  It finds them itself from the player's soldier at each life or checkpoint, writes only to an
  object of their type, and of those only to the one that keeps a small nudge (the others are
  copies the game rebuilds every frame).
- `src/input.cpp`: OpenXR actions for the controllers, injected as keyboard and mouse.
- `src/finder.cpp`: in-game memory finders for the camera, look angles and settings.
- `src/window.cpp`: keeps the game drawing square (twice as wide in stereo), past the screen size
  limit, with its window fitted to the monitor and the game told it's still that size.
- `src/skin.cpp`: hooks the bone uploads and draws of skinned meshes; finds the hands' draws and
  draws them with changed bones.
- `src/views.cpp`: per-eye views: BF3's split-screen test turned on, its view builder hooked so
  the two views are the eyes.
- `src/depth3d.cpp`: finds BF3's depth buffer (by its clears) and makes both eyes from the frame
  and its depth in a pixel shader.
- `src/god.cpp`: keeps the health of the server's and the client's copy of the player's soldier.
- `src/bodies.cpp`: keeps dead soldiers' bodies longer (`corpse_seconds`, 0 in the release: it doesn't).
- `src/ammo.cpp`: reads and sets the server's ammo count for the magazine eject (`skin.cpp` draws
  the magazine falling).
- `src/hands.cpp`: free hands: where the gun and the left glove go relative to the head, from the
  controllers (`skin.cpp` redraws the gun and arms there).
- `src/handpose.cpp`: the left glove's fingers, bent joint by joint (joints and finger directions
  measured from the mesh dump).
- `src/perfinfo.cpp`: answers the game's once-a-frame memory statistics call from a copy.
- `src/reload.cpp`: the rifle's bolt, charging handle, bolt release and ejection port cover, worked
  by the free hand. A gun with a way of its own has a file of its own: `src/mp7rows.h`, `src/pkprows.h`
  and the like.
- `src/sounds.cpp`: plays the reload sounds cut from the game's files (XAudio2, on a thread of its own).
- `src/effects.cpp`: the muzzle flash, its smoke and the casings moved to the drawn gun on the
  graphics card, and the census and scans that find what comes with a shot.
- `src/holster.h`: the shoulders, the chest and the ribs; `src/pouch.cpp`: the belly.
- `src/solidrun.cpp`: what stops the gun and the hands; `src/tankrun.cpp`, `src/mountseat.cpp`,
  `src/jetwholerun.cpp`: the vehicles; `src/cabinrun.cpp`: the tank's inside.
- `src/qtewatch.cpp`, `src/gripicon.h`: the quick-time events answered by a grip, and their [GRIP] sign.
- `src/scopeview.cpp`: a magnified scope's own picture.
- `src/headmove.h`, `src/headmove.cpp`: the head's place in the room: lean, walk and crouch.
- `src/campaign.h`: the one rule for what counts as a campaign start, used by the injector and the DLL.
- `injector/main.cpp`: loads `bf3vr.dll` into `bf3.exe`, only into a campaign start.
- `tools/launch_vr.ps1` (run by `Start BF3 VR.bat`): the launcher; `tools/package.ps1`: the release.
