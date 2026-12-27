#pragma once

// The M67's kit (docs/research/grenade-hand.md, Layer 2): the game's own first-person draw of its M67 remembered on the player's own PC, so that the very
// first grenade taken in a run is drawn in the hand. The mod draws the M67 in the hand with the game's own draw of it, kept the first time the game makes it
// in a run (gunhost::KeepAsDrawn, from skin.cpp's GrenadeFirstPerson); but the game draws its M67 only as it throws one, so till a run's first throw the
// hand closed round nothing. With the kit those draws are there from the game's start: one throw on a PC, and every later run shows its first grenade.
//
// The file: build\m67\kit.bin beside the DLL (m67kitfile.h), or %LOCALAPPDATA%\BF3 VR\m67\kit.bin where the mod's own folder can't be written. Made on the
// player's PC of the player's own game, and never leaving it. Deleted, the mod forgets: a throw in the next run is learnt anew.
//
// Learning, only while this PC has no kit that this mod and this build of the game can read. Direct3D gives back neither a shader's code nor an input
// layout's elements, so the creation hooks (shaders.cpp: CreateVertexShader, CreatePixelShader, CreateInputLayout) have them kept on the objects themselves
// (ID3D11DeviceChild::SetPrivateData: freed with the object): about 4,250 shaders, 17 MB of code a run, never more than kMostKept. With a kit, or with
// grenades.txt's "grenades 0", "show 0" or "first 0", those hooks read one flag and do nothing more.
//
// Saving, at most once a run. With both of the game's own draws kept and not drawn for kQuietMs (the throw over) they're taken out of gunhost (references,
// nothing more under its lock); this file's own thread reads what they're made of and decides slot by slot; the frame's end (Present: the immediate
// context) copies their buffers and textures on the card into staging ones, a little a frame, and maps those some frames later without ever waiting
// (D3D11_MAP_FLAG_DO_NOT_WAIT); the thread puts the file together from them, writes it beside its place and moves it there whole. In a run that had a kit the
// same look finds whether the game still draws its M67 in the kit's kind of pass (else the kit is forgotten, and learnt anew in the next run) and with
// larger textures than the kit's (then it's made again with those).
//
// Only what a draw's own shaders read is saved (shaderdef.h: any other slot holds an earlier draw's). A pixel shader's texture that isn't the material's own
// (one the game draws into, an array, a cube, a volume, one the processor rewrites) isn't: drawn from the kit, its slot takes what the arms' own draw of the
// pass has there if it's of the same kind, else nothing (the log says which slot). Nor is the light where the grenade was then: the pixel shader's $Globals
// (its light probe) is the arms' own draw's of that very pass where that draw's shader reads the same block in that slot (SameBlock), else as saved.
//
// Loading. At the game's start this file's thread reads the kit and checks it whole; at the first frame with the game's device it makes the objects (a
// device's creating methods may be called from any thread) and the frame has them adopted (gunhost::Adopt). The game's own draws replace them as they come.
// Let go of by weapon.txt's "lyinghost 0" (gunhost::Clear) they're adopted again; on another device they're made again.
//
// Threads. Learning, NoteShader, NoteLayout, SameBlock, Drawn, NotDrawn: any. Begin: the DLL's start. OnPresent, OnFrame: the frame's end, one thread. All
// else is this file's own thread's or the frame's, never both's at once (m67kit.cpp, g_busy). Nothing thrown leaves it, and whatever fails leaves a grenade
// in the hand as it was before the kit.

#include <d3d11.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

#include "gunhost.h"

struct IDXGISwapChain;

namespace m67kit {

// gunhost's kind for the grenade: grenade.h's draws::kM67Count marked (a gun's kind is its body's index count: never this; m67kit.cpp checks the number).
constexpr uint32_t kKind = 0x80000000u | 7065u;

constexpr unsigned long long kQuietMs = 2000;  // the game's own M67 not drawn for this long: its throw is over, and its textures as good as they got
constexpr uint32_t kMostKept = 40u << 20;      // bytes of code kept on the game's objects in a run that learns (measured: 17 MB)

// ---- The creation hooks' (shaders.cpp), after each object made while Learning() ----
inline std::atomic<bool> g_learning{false};
inline bool Learning() { return g_learning.load(std::memory_order_relaxed); }
// sum: shaders.cpp's checksum of the code.
void NoteShader(ID3D11DeviceChild* shader, const void* code, size_t size, uint64_t sum, bool pixel);
void NoteLayout(ID3D11InputLayout* layout, const D3D11_INPUT_ELEMENT_DESC* elements, UINT count, const void* code, size_t size);
// CreateInputLayout couldn't be hooked: no kit can be made on this PC (said with the kit's first line).
void NoLayoutHook();
// Whether this thread is making the kit's own objects (shaders.cpp's CreateTexture2D hook takes none of those for a sheet of the game's).
bool Making();

// ---- The game's start (dllmain.cpp, before the hooks are in) ----
// stamp: the game's exe (gamebuild::Stamp); wanted: grenades.txt asks for the first take (grenades::FirstAtStart). Not wanted: nothing read, kept or made till
// it is.
void Begin(uint32_t stamp, bool wanted);
// The same with the kit's file given, and the one for when that can't be written (empty: none).
void BeginAt(uint32_t stamp, bool wanted, const std::wstring& file, const std::wstring& other);

// ---- Every frame's end (skin.cpp's Probe, at Present) ----
// map, unmap: the immediate context's, past the mod's own hooks; wanted: grenades::WantsFirst. Nothing to do: an atomic, a tick read and two compares.
void OnPresent(IDXGISwapChain* swap, gunhost::MapFn map, gunhost::UnmapFn unmap, bool wanted);
void OnFrame(ID3D11Device* device, gunhost::MapFn map, gunhost::UnmapFn unmap, bool wanted, unsigned long long now);

// ---- skin.cpp's DrawGrenade ----
// The kit's draws adopted this run and not yet replaced by both of the game's own: SameBlock is asked, Drawn and NotDrawn counted. An atomic's read.
bool Adopted();
// How many times its draws were adopted this run (the game's start, another device, weapon.txt "lyinghost 0"): skin.cpp owes the run's first take its
// readying at each (m67prime.h). An atomic's read.
uint32_t Adoptions();
// gunhost::Fns::sameBlock: that pixel shader reads the block the kit's kPass slot holds (its light probe), by the shaders' own code.
bool SameBlock(ID3D11PixelShader* ps);
// A pass of the grenade drawn with the kit's draws (passBlock: in the arms' own light), or one with nothing drawn while they're adopted (why: gunhost's).
// Each said once a run.
void Drawn(bool passBlock);
void NotDrawn(const char* why);

// ---- Where the run stands, what it did, and starting over (tools/m67kittest.cpp) ----
enum class Stage : int {
    kOff = 0,       // not wanted
    kReading = 1,   // the file being read
    kReady = 2,     // a kit read, not adopted yet
    kAdopted = 3,   // ... drawn from till the game's own draws come
    kLearning = 4,  // no kit: the game's own draws waited for
    kSaving = 5,    // ... read back from the card, the file written
    kSaved = 6,     // ... written
    kGivenUp = 7,   // none this run (the log says why)
};
Stage Now();
struct Counts {
    uint32_t shaders = 0, layouts = 0, bytes = 0;  // kept on the game's objects this run
    uint32_t reads = 0, makes = 0, saves = 0, refusals = 0;
    double worstFrameMs = 0.0;                     // the longest OnFrame since the last ask
};
Counts TakeCounts();
bool Busy();  // its thread has work
// Everything let go of and forgotten, as at a game's start (its thread waited for). Never in the game.
void StartOver();

}  // namespace m67kit
