#pragma once

// An item's kept draws (gunhost.h) written to a file and made again from it in a later run, so what the kit carries hangs on the body from a run's first
// spawn, before the game has drawn any of it (the owner, 2026-12-27; itemcache.h says when). Nothing of the game's is waited for: the file has the mesh, the
// textures its shaders read, the shaders' bytecode, the layouts' elements, the constants as they were and the states. Made again it's hosted as any kept
// kind; the first time the game draws the item, the game's own state takes its place (gunhost::End).
//
// Saving never holds the game up: the copies to memory the processor can read are made and mapped on the present's thread a few at a time, mapped only once
// the card is done with them, and written out by the caller's own thread. The files are the player's own copy of the game's data: never sent, never
// committed.

#include <d3d11.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace gunhost {

// Where a shader's bytecode comes from (shaders.cpp's checksums, shadercode.h's file; a test's own).
struct Codes {
    bool (*vs)(ID3D11VertexShader*, std::vector<uint8_t>&) = nullptr;
    bool (*ps)(ID3D11PixelShader*, std::vector<uint8_t>&) = nullptr;
};
// What the caller wants back with it (hands_hangs.inl: the palm the hang holds it by).
struct Tag {
    char name[128] = "";  // the slot's blueprint
    int place = -1;
    float palm[3] = {};
};
// What tells one save of an item from another: its draws and textures, and where its bones were.
struct Mark {
    uint64_t draws = 0;     // a hash of its draws, both passes, and its textures' sizes
    uint64_t textures = 0;  // bytes
    float bones = 0.0f;     // the sum of its bones' distances on its frame, metres
};
// Whether what is kept now is worth writing over the save: other draws or bigger textures, or its parts a hand's breadth elsewhere (saved mid-reload).
inline bool Better(const Mark& saved, const Mark& now) {
    const float moved = now.bones > saved.bones ? now.bones - saved.bones : saved.bones - now.bones;
    return now.draws != saved.draws ? now.textures >= saved.textures || saved.textures == 0 : moved > 0.1f;
}

class Save;  // one under way
// kind's kept draws gathered (references only): null and why when something of it can't be saved.
std::shared_ptr<Save> BeginSave(uint32_t kind, const Codes& codes, const Tag& tag, const char*& why);
Mark MarkOf(const Save& save);
// On the thread of the immediate context, once a frame. False once there is nothing left for it to do.
bool StepSave(ID3D11DeviceContext* immediate, Save& save);
// On the caller's own thread: writes what's mapped (waiting for StepSave between), into path by way of path + ".tmp". False: not written, why.
// stop: given up as soon as it's set.
bool WriteSave(Save& save, const wchar_t* path, const std::atomic<bool>& stop, const char*& why);

struct Loaded {
    uint32_t kind = 0;
    Tag tag;
    Mark mark;
    uint64_t bytes = 0;
    int draws = 0;
};
// A file's item made on device and kept as a kind (any thread). A kind the game's own draws are kept of already stays as it is (true). False: why, nothing kept.
bool Load(ID3D11Device* device, const wchar_t* path, unsigned long long now, Loaded& out, const char*& why);

}  // namespace gunhost
