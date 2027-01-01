#pragma once
// casings.cpp's calls into the game, for the tests of its pure parts (casingtest, brasstest): never made by what's tested.
// CASINGSTUBS_OWN_GAME: the test has the rounds and the log of its own (brasstest.cpp's made-up game).

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>

#include "../src/shadercache.h"

struct ID3D11Resource;
namespace skin {
bool GameGunPort(float (&world)[3]) {
    world[0] = world[1] = world[2] = 0.0f;
    return false;
}
int ViewBufferKind(ID3D11Resource*) {
    return 0;
}
const uint8_t* LatestViewConstants(ID3D11Resource*& resource) {
    resource = nullptr;
    return nullptr;
}
}  // namespace skin
#ifndef CASINGSTUBS_OWN_GAME
namespace ammo {
bool RoundsInHand(int& loaded) {
    loaded = -1;
    return false;
}
bool M320UpOrRecent() {
    return false;
}
}  // namespace ammo
namespace posebridge {
unsigned MagazinesOut() {
    return 0;
}
}  // namespace posebridge
#endif
namespace shadercache {
ID3DBlob* Get(const Shader&, std::string*) {
    return nullptr;
}
}  // namespace shadercache
namespace scopeview {
std::atomic<bool> g_drawing{false};
}
namespace camera {
bool SafeRead(uintptr_t, void* out, size_t size) {
    std::memset(out, 0, size);
    return false;
}
}  // namespace camera
#ifndef CASINGSTUBS_OWN_GAME
namespace logx {
void Write(const char*, ...) {}
}  // namespace logx
#endif
