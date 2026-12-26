#pragma once
// The picture's depth read round a hand at a face (palmgap.h has the rules). It rides on the grip icon's own keeping of each eye's cameras and depth
// (gripicon_run.cpp), which is on while a hand is at something alone. A compute shader reads the few pixels; they're fetched frames later,
// never waited for. gripicon_run.cpp reaches it by the pointers here, so a test of the icon's has nothing of it to link.

#include <atomic>

#include "palmgap.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct IDXGISwapChain;
namespace gripicon {
struct Camera;
}

namespace palmgaprun {

using PictureFn = void (*)(ID3D11DeviceContext*, int, const gripicon::Camera&, ID3D11Texture2D*, float, float);
using PresentFn = void (*)(IDXGISwapChain*);
inline std::atomic<PictureFn> g_picture{nullptr};
inline std::atomic<PresentFn> g_present{nullptr};
inline std::atomic<bool> g_wanted{false};
inline std::atomic<int> g_idle{0};        // so many frames shown since the hands last said what they want
inline constexpr int kIdle = 12;          // ... past this they don't step any more (on a mounted gun, in a seat): nothing's wanted

inline bool Wanted() { return g_wanted.load(std::memory_order_relaxed); }
// gripicon_run.cpp's: an eye's picture just made, its cameras and depth at hand; the frame shown.
inline void EyePicture(ID3D11DeviceContext* ctx, int picture, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane) {
    if (Wanted())
        if (const PictureFn f = g_picture.load(std::memory_order_acquire))
            f(ctx, picture, camera, depth, nearPlane, farPlane);
}
inline void Present(IDXGISwapChain* swap) {
    if (Wanted() && g_idle.fetch_add(1, std::memory_order_relaxed) >= kIdle)
        g_wanted.store(false, std::memory_order_relaxed);
    if (Wanted())
        if (const PresentFn f = g_present.load(std::memory_order_acquire))
            f(swap);
}

// palmflatrun.cpp's, once a frame: the faces the hands are at (none wanted: nothing is read), and what was last read of each. True: something new of that hand's.
struct Answer {
    palmgap::Look look;
    bool sure = false;       // both eyes saw one plane there, and the same
    float off = 0.0f;
    palmgap::Seen seen[2];
};
void Want(const palmgap::Look looks[2]);
bool Take(int side, Answer& out);

// The reading itself, on a device and a context of a test's or the game's. ctx's own state is as it was after it.
bool Make(ID3D11Device* device);
bool Read(ID3D11DeviceContext* ctx, int eye, const palmgap::Look looks[2], const palmgap::Camera& camera, ID3D11Texture2D* depth);
void Fetch(ID3D11DeviceContext* immediate);
const char* Trouble();  // why it can't read, null: nothing wrong
void Release();

}  // namespace palmgaprun
