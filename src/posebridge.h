#pragma once

#include "gunslots.h"

namespace objmarks {
struct Round;
}
namespace radar {
struct Mates;
}

// Together mode only: this player's pose line (posewire.h) for the game's client Lua (bf3-vr bfvr-sync), served on 127.0.0.1 alone.
// GET /pose answers the newest line (200), or 503 while there is none newer than half a second (no headset, a hand-off): the Lua
// then waits 2 s before it asks again, and the others see the game's own animation of this soldier.

namespace posebridge {

// Listens on 127.0.0.1:port on a thread of its own (once; nothing if the port is taken: said in the log).
void Start(unsigned short port);

// The newest line, from the frame (xr_runtime.cpp).
void Publish(const char* line, int length);

// Requests answered so far (the log's line).
unsigned Served();

// A magazine (a pistol's, a rocket) taken out or pushed home by hand, for the server mod to set the gun's rounds on the server's
// soldier (issue #10: the reload by hand, done by the server). Counted; each GET /pose answers the counts on a second line
// "ammo <outs> <ins> <reloads>", the Lua sends each new one to the server. GET /ammo/tap (the server couldn't) taps the game's own reload.
void NoteMagazine(bool in);
// The magazines taken out so far (shotcount::HandOut: the count's drop that follows is no shot). Any thread.
unsigned MagazinesOut();

// X held (the game's own reload): the server reloads from the VR player's pouch after the gun's reload time; R is held as well, which
// reloads as before when the gun's spare rounds are its own (no pouch: a server without it, or its pouch off).
void NoteReload();
// A shell pushed into a tube shotgun by hand (issue #38): the client Lua sends the server one 'shell' per count. Any thread.
void NoteShell();
// A round into (in) or out of the grenade launcher under the rifle by hand (issue #39): the Lua sends 'glin' / 'glout'. Any thread.
void NoteUnderbarrel(bool in);
// The M26's magazine in, or out with that many (0 or 1) left in its chamber (#78): 'glmagin' / 'glmagout0' / 'glmagout1'. Any thread.
void NoteLauncherMagazine(bool in, int chambered);
// The server's bfvr-sync takes those words (0.2.38 or later, as its client Lua told its version). Any thread.
bool LauncherMagazineCounted();
// The launcher under the rifle as the client Lua last told it (GET /ammo/launcher/...: launcher.lua, #78): its rounds, the spare ones and how many it holds,
// whichever weapon is in the hands. False with none carried, or the Lua not asking for the pose lately. Any thread.
bool ServerLauncher(int& loaded, int& spare, int& holds);
// A grenade's throw for the server mod to write into the M67's shot (#54, src/throwwire.h): served as the pose's third line ("throw <seq> ..."),
// the client Lua sends it on and answers GET /throwready/<seq>/<1|0> once our server has written it. Returns the throw's seq. Any thread.
unsigned NoteThrow(float velocityLeft, float velocityUp, float velocityForward, float offsetLeft, float offsetUp, float offsetForward, int what = 0);
// The last throw's answer: its seq (0 none yet) and whether the server wrote it. Any thread.
unsigned ThrowAnswer(bool* written);

// The gun in hand's counts as the server mod last told them (the client's own loaded count, the server's spare rounds: the VR player's
// pouch, and the magazine's size): false with none (no gun, not a magazine gun, no server mod asking lately). Any thread.
bool ServerAmmo(int& loaded, int& spare, int& capacity);
// The same as last told, however long ago the Lua last polled the pose: the bench's alone (weapon.txt "wristtest", #22), where "rcon bfvr.sync
// fake ..." makes the client Lua make up its pose and stop polling the mod's, while it still tells the counts.
bool ServerAmmoTold(int& loaded, int& spare, int& capacity);
// The hand grenades left as the server mod last told them with the counts (/ammo/state's fourth number): -1 not told. Any thread.
int ServerGrenades();
// The gun in hand has its Straight Pull Bolt fitted (the fifth number, #76): its bolt goes straight back, unturned. False not told. Any thread.
bool ServerStraightPull();

// The soldier's weapon slots as the client Lua last told them (GET /gun/slots/..., told on each change; gunslots.h, issue #30): which slot
// is in the hands and each slot's blueprint name. False with none told, or the Lua not asking for the pose within 3 s. Any thread.
bool GunSlots(gunslots::Slots& out);
// Which weapon that slot holds, by VU's own number of it (GET /gun/serials/...); 0 none, or a server mod that doesn't tell it.
uint32_t GunSerial(int slot);
// The same as last told, however long ago the Lua last polled the pose (as ServerAmmoTold: "rcon bfvr.sync fake ..." stops its polling while it still
// tells the slots). For what goes by a change between frames alone (#34's rounds counted for the kick), where a stale answer only means no change.
bool GunSlotsTold(gunslots::Slots& out);

// The client Lua asked for the pose within the last ms milliseconds (the server mod is there to take a magazine's count).
bool PolledWithin(unsigned ms);
// This player sits in a vehicle's seat, as the client Lua's last poll said (GET /pose/seat, bfvr-sync 0.2.39 or later; #24). Any thread.
bool Seated();

// The round's objectives as the client Lua last told them (GET /objectives/..., every 2 s on a change: objmarks.h), told within maxAgeMs
// (the Lua tells nothing while they stay the same: a long age is fine). Any thread.
bool Objectives(objmarks::Round& out, unsigned maxAgeMs);

// The player's living teammates as the client Lua last told them (GET /mates/..., every 0.5 s on a change: radar.h, the wrist minimap #89), told
// within maxAgeMs. Any thread.
bool Mates(radar::Mates& out, unsigned maxAgeMs);

// The round is over, as the server mod last said (GET /round/over, /round/start; issue #7): the flat screen till the next one.
bool RoundOver();
// The game's own menu up, as the client Lua's screens say (menuview.h, #102), and whether this server's Lua tells them at all.
bool MenuOpen();
bool ScreensTold();

// The game's points and kill messages in the eyes, as the server's switch last said (bfvr.sync points, GET /hud/points/1 or 0; issue #68): on
// till a server says otherwise (a server without the switch, the campaign).
bool PointsShown();

// The settings panel's "Copy of you" button (copybutton.h): a click, a change of its distance or fire while it's on, and what it shows (copybutton::State).
void CopyClicked();
void CopyAgain();
int CopyShown();

}  // namespace posebridge
