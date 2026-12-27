# The mod in late

The mod gets into the game a few seconds after it starts. What the game does only once, as it starts, may be over by then. On the PC the mod is made on it never was; on
players' PCs it was, and two things were missed (three reports, 2026-12-26). Both are found again now, however late the mod comes. (0.2.1)

## Why it's late

`injector.exe` looks for `bf3.exe` twice a second and then waits three seconds on purpose: the game unpacks its own code first. So the mod is in 3.0 to 3.5 seconds after the game's
start. On a quick PC the game has looked for its controllers and made its first shaders by then.

## The controller

The mod is an Xbox controller to the game: walking, turning a turret and aiming a targeting camera go through its sticks (src/pad.cpp). The game makes its list of devices once, and looks
up which of them is its pad once.

- **What a player saw**: the right stick dead in Going Hunting's targeting camera and in Thunder Run's tank ("only the zoom works"), and walking in eight directions (the fallback by W, A, S
  and D). The mouse worked, or a real Xbox controller connected before the game's start.
- **What helps**: once a frame, on the thread that reads its input, the game asks whether it has a pad (0x00FCE490 in the first build, 0x00CED420 in the update of 2026-12-10). Before the
  first such call the mod sees, a list without an XInput pad gets controller 0, before any other kind of controller, and the game looks its pad up again (0x00FDB620, 0x00CFA6A0). The list
  itself is one object for the whole game (0x00FDA710, 0x00CF9790).
- **In the log**: "Pad: the game found no controller as it started: controller 0 added", "Pad: the game looked for its pad again: it's controller 0, so the sticks are read".

A hook that is set isn't yet a hook that is called: a first try hooked the look-up itself, which a late mod never sees. The line only the new code writes tells them apart.

## The shaders

The mod knows the game's shaders by their code, taken as the game makes them (src/shaders.cpp). Direct3D hands nobody the code of a finished one. Missed shaders meant a brighter and a darker eye,
a dark rim that wasn't widened and a sky that turned with the head, with no word in the log.

The game keeps every shader beside its code for as long as it lives, so the mod finds them in the process's own memory: every piece of shader code first, then every word that points at one with a
shader of Direct3D's before it (src/lateshaders.h). It takes 0.4 to 0.5 seconds, once, on a thread of its own. In the log: "Shaders: 995 pixel and 191 vertex shaders the game had made before the
mod was in, known now from its own memory".

## The headset late, too

A headset that comes up minutes after the game is taken when it does (the mod asks again every five seconds). Its lenses are known 2 ms after its session starts, lying on the desk or worn
(lens-fit.md).

## How it's tried

Every check with a mod that comes in late: the injector started 5 or 14 seconds after the game. And with the test's stand-in for a headset (tools/pretendxr.cpp, never in a release), which can be told
to be another one, by words in the game's environment or in `pretendxr.txt` beside the DLL, `NAME=value` a line:

| Word (all begin with `BF3VR_PRETEND_`) | |
|---|---|
| `SYSTEM`, `RUNTIME` | what the headset and its runtime call themselves |
| `PROFILE` | the controllers' interaction profile |
| `FOV` | the eyes' fields, eight numbers in degrees |
| `TURNED`, `APART`, `SIZE`, `HZ` | the screens' turn outward, the eyes' distance, the picture asked for, the refresh |
| `OFFERS`, `REFUSE`, `UNBOUND` | the extensions offered, the paths refused or left unbound |
| `ASFRAME` | the test's presses taken as this controller's own buttons |
| `SEE` | writes what each eye would see, black where no picture is |

Seen so on 2026-12-26 with the mod 5 seconds late, the openings of seven missions, each to its end, then walking, turning, crouching, shooting and the pause menu: Operation Uprising as an Index,
Operation Swordbreaker as a Quest 3 through Virtual Desktop, Operation Guillotine as a Pimax, Comrades as a Quest through SteamVR, Rock and a Hard Place as a Pico 4, Night Shift with Vive wands,
Semper Fidelis with Windows Mixed Reality controllers. The aim was back 0 to 16 ms after each scene, the hands right in both eyes.

Not seen: a real one of these headsets, a mod that gets in before the game has unpacked its code (it waits up to 60 seconds for that), a DirectInput wheel or joystick in the list.

Tests: tools/lateshaderstest.cpp, tools/pretendxrtest.cpp, tools/buzzxrtest.cpp.
