# GRIP in the game's prompts (weapon.txt "gripprompts")

The game's prompts name keyboard keys and mouse buttons. A VR player answers most of them with a grip. With `gripprompts 1` the key boxes say so. Off by
default (`gripprompts.h`, `kOnByDefault`), but with no line of its own it follows the grip icon (grip-icon.md): on with it in the headset; `gripprompts 0`
keeps the game's keys. Worked out from the two memory images and the game's own interface files, read only.

## What reads what

| The prompt | The game | `gripprompts 1` | Only while |
|---|---|---|---|
| A quick-time event (the train's, the Great Destroyer's, the fist fights') | SPACE, E, Z, F | GRIP | `qte` isn't 0; a SPACE only while the grips answer it (below) |
| ... on a mouse button | a picture of the mouse | a key box, GRIP | `qte` isn't 0 |
| A door, a breach, a seat, the AT4 (a press of E or R, within 5 m) | E or R | GRIP | the hands are on, pickups.txt `use` is on (with `usereach 1`: the free hands awake) |
| A gun on the ground (R held) | R | GRIP | guns are taken by hand, the free hands awake (not with the train's pistol in hand: the jammed door's shotgun is X held) |
| A vehicle's way in | E | GRIP | known to be on foot, the free hands awake, pickups.txt `interact` is on |
| The knife's stab | the mouse button's name | TRIGGER | always (either grip answers it too with the knife up) |
| A hint row for interact, for fire | E, the mouse button's name | GRIP, TRIGGER | as above |

Left as the game has them: a jump (the right stick's click), going prone and crouching (the right stick), anything the game wants held on E or R that isn't a
gun (Y or X held), the ammo's reload hint (X), a use point further than 5 m, zoom tips, the co-op prompts, and a key the player has put on a digit
(its name is one letter long: the game's string has no room for the word). Keys written inside a sentence of the game's text aren't touched.

GRIP and TRIGGER aren't translated. The game's fonts have their letters in every language: its own key names are Latin capitals.

## Where the words come from (addresses of the original build; the update's are in `gripprompts.h`)

- **The prompt in the world**: 0093AF20 (thiscall, 12 words) fills in the InteractionTag clip. It asks 0090C550 for the key's name once and hands the answer
  to the clip's `ButtonText`, which sizes its box to it. Word 6 is the kind (0x79 a use point, 0x09 a vehicle, 0x54 and 0x63 a gun, 0x77 and 0x78 the co-op
  ones), word 10 whether it is a hold. A use point's action, kind and reach are in its data (+0x90, +0x98, +0x60), as pickups.cpp reads them.
- **The key's name**: 0090C550 gives an id ("ID_IDK_E"), translated as it's drawn; a text that is no id is drawn as it is. So GRIP is written over the id in
  place, inside the string's own room: nothing is asked of the game's memory or given back to it.
- **The hint rows**: 00930560 gives a row's key by its action.
- **The quick-time event**: UI/Flow/Graph/Ingame/SP/QuicktimeDispatcherGraph sets the data key 0x7812E000 to one of 25 texts ("EIAQuicktimeDown;start"),
  QuicktimeGraph to "Reset" as an event begins (its only way there is ActivateQuicktime), so the last text of one is its "success" or "fail". 01003D30 (the graphs' DataSetNode) does it through the interface's own setter, 01005D90, the one way a string gets there. The
  clip (Widget.Hud.QuickTimeEvent) looks the first half up: Down is ID_IDK_Space, Right ID_IDK_E, RightStick ID_IDK_Z, RightButton ID_IDK_F, LeftTrigger and
  RightTrigger the pictures `rmb` and `lmb`. A mouse picture is given the name of a key box instead (RightTrigger as RightButton, LeftTrigger as
  RightStick), and the translator (01756290) answers the one id that box asks for with GRIP: 30 s at most after "start", "mash" or "hold", 2 s after
  "success" or "fail", so a prompt that comes later has the game's key again.
- **Play's own Jump in the same box**: The Great Destroyer's jump onto the train. Street_SUB's sequence event -1895240288 enables the trigger on Jump (0x0C)
  and sends the same event as the quick-time prefab's Space. No grip answers it, and in 10.5 s the mission fails: the right stick's click jumps. So a SPACE
  box reads GRIP only while a quick-time trigger, a fight or a key of the grips' is live (`input::QteAnyLive`) or the camera is a scene's; else it stays
  SPACE. It is looked at as the text comes and each time the interface asks for the key's name. If a grip is made to answer that jump, the trigger may be read
  a frame after the box was filled in: it then says SPACE though both work.

## If the game's code changes

`gripprompts.h`'s `kPlaces` has each place in both builds with its bytes, `kCalls` the calls between them. One byte that isn't as read, or a build that isn't
known: nothing is hooked, the prompts stay the game's, one line in the log says where. `tools/gripprompttest.cpp` checks both images.

## What the game must show

`gripprompts 2` says each prompt in the log each time it comes up, those left alone too: use it to look for one. Seen on 2026-12-21 in Comrades' garage: the
gate's prompt (kind 0x79, action 35) had its "ID_IDK_E" changed to "GRIP", with nothing gone wrong; no picture of the word itself yet. The checks: the train jump (SPACE), a door (E), the AT4 (R), a gun on the ground, a
vehicle's way in, the knife's stab, the train's quick-time events (a mouse picture among them), a fist fight, a language other than English, and the word
switched off in play.
