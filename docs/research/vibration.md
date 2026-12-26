# Vibration on every headset's controllers, with nothing to set (`lane-buzzall-1221`)

The owner, 2026-12-21: "Can we make sure that vibration works for all headsets even quest and Pimax", "make sure it works as a default, I'd hate users having
to customize and look. Through settings".

**In one line:** the vibration was asked for on every controller already; most of the mod's pulses were too short and too light for a Quest's motor (and a
Pico's, a Mixed Reality's, a Pimax's). `src/buzzplan.h` now makes each pulse one the controller in the hand plays, by the runtime's name and the profile in
use, and each hand gets a soft pulse as it's first up after a start.

| Part | File |
| --- | --- |
| The rules (pure) | `src/buzzplan.h`, checked by `tools/buzzplantest.cpp` |
| Whether a player's own SteamVR binding has the vibration, from SteamVR's own files (pure) | `src/buzzsaved.h`, the same test; `buzzrun.cpp` reads the files |
| Run in the mod: which runtime and controller, the ticks that wait, the hello pulse, the hint, a refused path left out | `src/buzzrun.cpp` |
| A few words in the headset | `src/buzzpanel.cpp` |
| Hooks | `src/input.cpp` (`Buzz`, `Suggest...`, `NoteBuzzProfile`, `Sync`), `xr_runtime.cpp`, `skin.cpp`, `recoilrun.cpp`, `config.cpp` |
| The whole way against the pretend headset, every profile in turn | `tools/buzzxrtest.cpp` with `tools/pretendxr.cpp` |

Everything below marked "judged" is this mod's own choice, not a number anybody publishes. Nobody has held any of these controllers with this build yet.

## 1. What was wrong

1. **Too short.** 17 of the 22 kinds of pulse the mod sends (section 4) are under 50 ms, a rifle's shot among them (29 ms). A player's public report of
   December 2026, for another program with this same game on a Quest 3 over Steam Link: pulses of 29 ms about ten a second weren't felt at all, 50 ms and more
   and an 80 ms test pulse were. The Quest 3 player whose controllers "never buzzed" (CHANGELOG, 0.1.6) fits that as well as the missing binding he was told about.
2. **A false alarm.** The log said "the left hand's buzz is bound to nothing (a binding set in SteamVR without it?)" and `launch.log` sent the player into
   SteamVR's settings. In the logs of the owner's PC that line came in 67 of 67 starts (SteamVR's OpenXR 2.18.4, 2.19.3, 2.19.6, 2.19.7), never once a source, while
   in the same instant SteamVR named the source of the D-pad's right, an input a day *newer* than the vibration (70 times of 70). A saved binding older than
   the vibration would have left that out too. So SteamVR names no source for an *output*, whatever the binding; its silence says nothing. Virtual Desktop's
   runtime names it. (Valve's pages say nothing about it either way: this is measured, on one PC.)
3. **The Pico 4 forgotten.** The list of profiles whose vibration was taken had room for eight; where a runtime offers every extension the mod suggests ten, and
   the ninth and tenth (the Pico 4's, the simple controller's) were then told "no buzz". Room for sixteen now.
4. **One path too many.** A runtime that didn't know a single one of a profile's inputs refused all of that profile's bindings, controls and vibration alike.
   Now (`buzzrun::Rescue`) that input alone is left out; and where one hand's vibration is the path refused, the other hand keeps its own. The fingers'
   touches stay with it. No runtime is known to do this to a profile a player has in hand; it's insurance.

## 2. Way by way

SteamVR first whenever it's installed (`src/xrpick.h`); Virtual Desktop's own runtime only by its `.bat`; any other runtime only where there is no SteamVR.
"Proven": felt by a person with this mod. None is, yet.

| Headset | Way | Profile the mod sees | Shortest pulse that counts | Where from | Least the mod sends now | Proven |
| --- | --- | --- | --- | --- | --- | --- |
| Quest 2, 3, 3S, Pro | Steam Link (SteamVR) | `oculus/touch_controller` | 29 ms not felt, 50 ms felt (Quest 3) | the public report above | 50 ms, 0.30 | no |
| the same | Virtual Desktop, its SteamVR way | `oculus/touch_controller` | not published | the same motor: judged | 50 ms, 0.30 | no |
| the same | Virtual Desktop's OpenXR (VDXR) | `oculus/touch_controller` | the runtime itself never plays less than 20 ms, and ends a pulse at the first sync after it | VDXR's source, `action.cpp` | 50 ms, 0.30 | no |
| the same | Meta Link, Air Link (SteamVR over it, or Meta's runtime with no SteamVR) | `oculus/touch_controller` | not published; the frequency is ignored in the simple call | Meta's haptics page | 50 ms, 0.30, no frequency | no |
| the same | ALVR (SteamVR) | `oculus/touch_controller` (it plays a Quest 2's by default) | 10 ms (its own `min_duration_s`), the strength as given | ALVR's `settings.rs`, `haptics.rs` | 50 ms, 0.30 | no |
| Pico 4, Neo 3 | Pico Connect or Streaming Assistant, Virtual Desktop, by SteamVR | `oculus/touch_controller`: SteamVR's OpenXR has no Pico profile of its own (its library names none) and hands the Touch's bindings over | not published | SteamVR 2.19's own files; judged | 50 ms, 0.30 | no |
| Pico 4 | a runtime with `XR_BD_controller_interaction` | `bytedance/pico4_controller` | not published | the extension's page | 50 ms, 0.30 | no |
| Valve Index, and Index controllers with any headset | SteamVR | `valve/index_controller` | very short ones played | Valve's driver page (a pulse of 0 s is one tick) | as asked | no |
| Steam Frame | SteamVR | `valve/frame_controller` (as accepted and reported on the owner's PC) | not published | nobody has said that one isn't felt there | as asked | no: the owner's to feel |
| Steam Frame | VDXR | the Touch's (VDXR knows Valve's documented name, `valve/frame_controller_valve`, and falls back to the Touch for a program without it) | 20 ms, as above | VDXR's source; Valve's Frame input page | 50 ms, 0.30 | no |
| Vive, Vive Pro wands | SteamVR | `htc/vive_controller` | very short ones played | Valve's driver page | 30 ms, 0.30 | no |
| Vive Cosmos | SteamVR | `htc/vive_cosmos_controller` | not published | judged | 50 ms, 0.30 | no |
| Vive Focus 3, XR Elite | SteamVR (VIVE Streaming) | `htc/vive_focus3_controller` | not published | judged | 50 ms, 0.30 | no |
| HP Reverb G2 | SteamVR (Microsoft's driver, or the free "Oasis" driver on Windows 11 24H2 and later, whose page says haptics work) | `hp/mixed_reality_controller` | 5 to 10 ms hardly noticed, 40 to 70 ms advised | Microsoft's porting page | 50 ms, 0.40 | no |
| other Mixed Reality headsets | the same | `microsoft/motion_controller` | the same | the same | 50 ms, 0.40 | no |
| the same | Microsoft's OpenXR runtime (no SteamVR; gone from Windows 11 24H2) | as above | not published for the call | the same motor | 50 ms, 0.40, no frequency | no |
| Pimax Crystal, Light, Super with Pimax's controllers | SteamVR (Pimax's driver) | not published which: the Touch's bindings handed over is the likely one | not published | judged | by whichever profile it is, 50 ms, 0.30 | no |
| the same | Pimax's OpenXR runtime (no SteamVR) | `oculus/touch_controller` | one tick a frame for as long as the pulse lasts: under a frame, one tick; frequency ignored | PimaxXR's source, `action.cpp`; Pimax's own of today is said to come from it | 50 ms (four frames' ticks), 0.30, two ticks 60 ms apart, no frequency | no |
| Pimax 8KX and others with Index controllers or Vive wands | SteamVR | `valve/index_controller`, `htc/vive_controller` | as those | as those | as those | no |
| the same | Pimax's OpenXR runtime | the same two; anything else it calls `khr/simple_controller` | one tick a frame | PimaxXR's source | 50 ms, two ticks 60 ms apart | no |

What SteamVR does for a controller it has no binding for: since 1.26 it takes the best other layout the program has a binding for and changes the paths.
Valve's driver page says bindings with nothing to change are copied as they are, and none of SteamVR 2.19's layouts lists an output, so `/output/haptic` goes
over unchanged; every controller type in its files has one. Extensions: the Reverb G2's, Cosmos', Focus 3's and Pico's are asked for where offered (since before this
lane), so is the Frame's; no profile was missing for a way above. Not added, on purpose: `khr/generic_controller` (SteamVR would put it before every other), and
`valve/frame_controller_valve` for VDXR (the Frame plays there as a Touch today, with its vibration; its own layout could only be guessed at without one).

The simple controller's bindings are refused by every runtime that looks (the mod adds grips and thumbs it hasn't got): left so where the Touch's were taken,
which is every runtime above; made right only where they weren't.

## 3. The rules (`buzzplan::RuleOf`)

| Controller | Shortest | Weakest | Rest between two ticks |
| --- | --- | --- | --- |
| Index, Steam Frame | as asked | as asked | none |
| Vive wand | 30 ms | 0.30 | 40 ms |
| Reverb G2, Windows Mixed Reality | 50 ms | 0.40 | 60 ms |
| Touch, Pico, Focus 3, Cosmos, simple, unknown | 50 ms | 0.30 | 50 ms |
| any of them by Pimax's runtime | 50 ms at least | as above | 60 ms at least |

- **The Index and the Steam Frame play every pulse as it's asked for**, to the last bit, none held back: what works stays, until somebody says that one of
  theirs can't be felt (then `buzzleast 30` in `weapon.txt` shows whether that's it). Only through Pimax's runtime does an Index have a least.
- **Never shorter, never weaker than asked.** Light pulses are lifted in order (0.15 becomes 0.35 on a Touch, 0.25 0.38, 0.30 0.40); from half as much again
  as the weakest (0.45 on a Touch) nothing changes. Recoil's own hand begins at 0.45: **a shot's strength is what it was on every controller but the Mixed
  Reality ones**, and its length too where it was long enough (on a Touch 29 ms becomes 50).
- **A player's own word for the strength stays his**: `recoil.txt`'s, `holsters.txt`'s and `grenades.txt`'s `buzz` under 1 count on the pulse as it's sent.
  `buzz 0.2` gives a fifth of what 1 gives, never lifted again by the rule (its length still is).
- **Automatic fire**: a lengthened shot never takes more than 0.8 of the time between two shots, so each stays one of its own, and no shot ever waits.
- **Two ticks** (a refused grip's, 15 ms twice, 60 ms apart): each 50 ms long, they'd run into one. The second waits for the first one's end and its rest: it
  comes 100 to 125 ms after the first (they were 60 ms apart as asked). A stronger or a longer pulse never waits; a tick a quarter of a second late is dropped.
- **A shot made longer isn't cut off**: a handle's or a magazine's pulse of any length that comes after the shot's own 29 ms and before the end of its 50 waits for
  that end, a light tick for its rest too, unless it's a good deal stronger. Before those 29 ms are over it goes over the shot, as it always did.
- **Frequency**: 0 (the runtime's own) as always, unless `recoil.txt` names one; then passed on by SteamVR and VDXR only. 0 is never sent as a real frequency:
  it's OpenXR's "unspecified".
- The specification has a new pulse replace the one playing (Khronos, `xrApplyHapticFeedback`), and lets a runtime clamp the length; a program not in focus
  gets nothing played. VDXR and Pimax's do replace; nothing says otherwise of the rest.

## 4. The pulses the mod asked for, and what a Quest's or a Pimax's controller did with them

As asked in the code today, and as sent now on a Touch (by SteamVR or by Pimax's runtime alike). **Bold: under 50 ms, so lost or hardly there before.**

| What | Asked: strength, length | Sent now |
| --- | --- | --- |
| **the empty gun's dry click** | 0.15, 15 ms | 0.35, 50 ms |
| **a hand met by a part of the gun** | 0.15, 20 ms | 0.35, 50 ms |
| **a charge's soft touch; the gun hand's share of a magazine home** | 0.20, 20 ms | 0.37, 50 ms |
| **a holster reached; a grenade's soft tick** | 0.25, 20 ms | 0.38, 50 ms |
| **a pump's way begun** | 0.25, 30 ms | 0.38, 50 ms |
| **a magazine's light tick** | 0.30, 25 ms | 0.40, 50 ms |
| **a pump at its end, a charge's light tick** | 0.30, 30 ms | 0.40, 50 ms |
| **a magazine's longer light tick** | 0.30, 40 ms | 0.40, 50 ms |
| **a grip refused, twice** | 0.50, 15 ms | 0.50, 50 ms, twice |
| **a holster's click** | 0.50, 20 ms | 0.50, 50 ms |
| **a magazine home, a ladder's rung** | 0.50, 30 ms | 0.50, 50 ms |
| **a grenade or a charge taken** | 0.50, 40 ms | 0.50, 50 ms |
| **a light gun's shot, the other hand** | 0.27, 15 ms | 0.39, 50 ms |
| **a rifle's shot, the other hand** | 0.55, 29 ms | 0.55, 50 ms |
| **a rifle's shot** | 0.78, 29 ms | 0.78, 50 ms |
| a handle back | 0.40, 50 ms | 0.43, 50 ms |
| a handle home | 0.80, 50 ms | as asked |
| a charge set | 0.70, 60 ms | as asked |
| a heavy gun's shot | 1.00, 55 ms | as asked |
| a grenade's strongest | 1.00, 80 ms | as asked |
| a launcher's late second pulse | 0.60, 120 ms | as asked |

By Pimax's runtime the bold ones were one to three single ticks of the motor, by a frame's length each; now four or more.

## 5. A player's own saved SteamVR binding

**What SteamVR's files say** (looked at on one PC, SteamVR 2.19; nobody documents them). `%LOCALAPPDATA%\openvr\openvrpaths.vrpath` names SteamVR's folder and its
settings'. `steamvr.vrsettings` there has a section for each program (`steam.app.1238820` is this game's), and in it, only once a player has chosen a binding of
his own for a controller's type, a line `<type>_250820_CurrentURL_<...>` with that binding's address, `vr-input-workshop://<number>`. The binding itself is one JSON
file in `steamapps\workshop\content\250820\<number>`: `"bindings"`, in it every action set by its name with its inputs and, on their own, its `"haptics"`, each with the hand's path.
So the mod reads these three (never writes them) once a start for each controller, and knows whether the player's own binding has the vibration. The binding seen
were for other programs, since nobody on that PC had one for this game: that a binding of this mod's set is called `/actions/gameplay` there is taken from how SteamVR names
sets. Whatever isn't there as expected counts as *not known*, never as "no vibration", nor as "it's there".

**What's known.** SteamVR keeps a binding a player saved, one file for the program and the controller's type. Its own binding page says of an old one that it was
made with another version of the program and may not have every action (SteamVR's own text, 2.19). So an action added since is unbound in it; it is neither
dropped nor filled in. Whether a new *action set* beside the old one would get its default is not in Valve's documents; since the file counts for the whole
program, by SteamVR's own words, and holds every set in the one file (above), it shouldn't.

**The four ways looked at**, in the order asked for:

1. *Is it the binding at all?* On the owner's PC, no: section 1, point 2. The alarm was false, and is gone: on SteamVR the log now says that its silence means nothing.
   His pulses went out all along. Whether he felt them is his to say.
2. *A second action set with the vibration alone.* Not built. Nothing says it would be bound by default beside a saved binding, what SteamVR says of its own
   files speaks against it, there's no player known whose binding lacks the vibration, and it can't be tried without SteamVR and a person. It would also change
   what every player's SteamVR shows for this game.
3. *OpenVR's old `TriggerHapticPulse` from a second program.* Not built: only wanted if the second set couldn't work for a real case; Valve calls it
   deprecated, and it needs another library and another program running.
4. *A message.* Built, and only with evidence: the binding the player chose, read as above, has no vibration for that hand; or, where its file can't be read, the
   trigger is bound and an input as old as the vibration (the right grip, 2026-11-06; on the Frame's left hand the D-pad's right, 2026-11-13; the vibration
   itself 2026-11-12), suggested for this very controller, is bound to nothing. Then once in ten such starts a
   small panel ahead in the headset for 14 s: "Your SteamVR binding for this game has no vibration. SteamVR > Settings > Controllers > Manage Controller Bindings
   > this game > Default.", and at every such start the same in `bf3vr.log` and `launch.log` (so in `BF3 VR report.txt`). `buzzhint 0` keeps the panel away.
   A binding of his own whose file isn't as expected: `launch.log` says that the mod can't tell, and what to choose if his controllers never vibrate; no panel.
   With `vibration=0` in `bf3vr.ini` none of it is said but the log's line: he asked for none.

The menu's words are SteamVR 2.19's own (its English text file on this PC: Controllers; Manage Controller Bindings; "Active Controller Binding", Default or
Custom). 2.19 also has a switch of its own for each program, **Use Controller Haptics**, with a strength: a player who turned that off gets nothing whatever the mod
sends. Its name in SteamVR's files isn't known here, so the mod can't see it. README's section says so.

Never touched: the player's binding, the action set's name, SteamVR's settings.

## 6. Nothing to set, and what can be

- On for every new player: no word, file or release setting of ours turns it off (a release ships neither `recoil.txt` nor `grenades.txt`, whose `buzz` is 1
  without them, and its `bf3vr.ini` has no `vibration` line, which is 1).
- The hello: 0.40 for 60 ms in each hand on the Frame and the Index (0.43 on a Touch and the others, 0.53 on a Mixed Reality motor) at the first picture with both hands seen and in focus, or one hand alone after 3 s;
  once a start. `buzzhello 0` leaves it out; `0` and then no line again while the game runs gives it once more, for a test.
- `[controllers] vibration` in `bf3vr.ini`: 1; 0 none at all, the hello among them; 0.5 half as strong.
- `buzzleast 0` in `weapon.txt`: every pulse as asked, as before this lane. 5 to 200: at least that many ms on any controller. The mounted
  guns', the tank's and the jet's shots ([gun-rumble.md](gun-rumble.md)) take as much of it as two shots leave room for, so that each is still felt alone.

The log, for each start and each hand:

```
Controllers: the right hand's pulses: Quest Touch by SteamVR: none under 50 ms or weaker than 0.30, two ticks 50 ms apart
Controllers: the right hand's buzz: SteamVR names no source for a vibration, whatever the binding. By its own files: the mod's default: none of the player's own is chosen in SteamVR; sent all the same
Controllers: hello pulse in the right hand, 0.43 for 60 ms: runtime SteamVR/OpenXR, profile /interaction_profiles/oculus/touch_controller, by the mod's own action set, bound to no source named (SteamVR names none for a vibration; the mod's default: ...): the runtime answered XR_SUCCESS
```

## 7. What the offline tests prove, and what they can't

`buzzplantest`: every pulse of section 4 on every pair of runtime and controller comes out no shorter and no weaker than asked, and never under the rule; shots
unchanged where they were long enough; fire to 1200 a minute; the two ticks at 72 pictures a second. `buzzxrtest`: through the real OpenXR loader into the pretend
headset, for all ten profiles with the mod's own bindings: both hands bound, the hello, a 29 ms shot and a 10 ms tick each (on the Index and the Steam Frame exactly
as asked: nothing is known of what theirs drop, so nothing is claimed) long enough for a motor that drops
shorter ones; each of the Touch's inputs refused in turn with all others, the touches and the vibration kept; one hand's vibration refused with the other's
kept; the hint only for an old binding, or one whose file (pretend ones, in SteamVR's own shape) has no vibration.

What that is worth: "a motor that drops shorter ones" drops at the lengths this page believes, so "felt" there says that the rules hold, never that a real motor
does the same. `input.cpp` itself isn't in that test (it needs the game): its lines are only checked to be there (`buzzplantest` p11), and have run in no game yet.

**Only a real controller in a hand can prove** that 50 ms at 0.30 is felt on a Quest, a Pico, a Reverb G2 or a Pimax; that a light tick isn't now too strong
beside a shot; which profile Pimax's controllers have on SteamVR; and that SteamVR passes the pulse on (`XR_SUCCESS` only says that it took it).

**The test for a tester, in three lines:**

1. Start the game, take both controllers in your hands at the main menu: did each hand give one short soft buzz?
2. In a level: fire single shots, then hold the trigger; reach for a holster; squeeze a grip where nothing is. Which did you feel, and was the last one two buzzes?
3. `Make a report.bat`, and send the report with your headset, how it's connected (Steam Link, Virtual Desktop, Link, Pimax Play...) and the answers.

Too weak or nothing: `buzzleast 80` on a line of its own in `build\weapon.txt`, saved while the game runs, and 2. again.

## 8. Pages

- Khronos: [xrApplyHapticFeedback](https://registry.khronos.org/OpenXR/specs/1.1/man/html/xrApplyHapticFeedback.html),
  [XrHapticVibration](https://registry.khronos.org/OpenXR/specs/1.1/man/html/XrHapticVibration.html)
- Valve: [Steam Frame input](https://partner.steamgames.com/doc/steamhardware/steamframe/input),
  [driver documentation](https://github.com/ValveSoftware/openvr/blob/master/docs/Driver_API_Documentation.md) (haptics; automatic rebinding)
- Meta: [haptics in OpenXR](https://developers.meta.com/horizon/documentation/native/android/mobile-openxr-haptic/)
- Microsoft: [updating a SteamVR application for Windows Mixed Reality](https://learn.microsoft.com/en-us/windows/mixed-reality/develop/porting-apps/updating-your-steamvr-application-for-windows-mixed-reality)
- ALVR: [its source](https://github.com/alvr-org/ALVR)
- The Oasis driver: [its Steam page](https://store.steampowered.com/app/3824490)
- VDXR (`VirtualDesktop-OpenXR`) and PimaxXR (`Pimax-OpenXR`): their public sources on GitHub, `action.cpp` and `instance.cpp`. Read for what they do; nothing copied.
- Looked for and not found: the shortest pulse over Steam Link; Pimax's controller type in its SteamVR driver; what Microsoft's OpenXR runtime does with the
  length; whether Valve means `xrEnumerateBoundSourcesForAction` to name outputs; any document of Valve's with the menu's words (they're from SteamVR's own text file) or
  with the files of section 5.
