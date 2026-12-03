// The ammo counter on the right wrist in the game (wristdraw.h, issue #22).

#include "wristdraw.h"

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

#include "config.h"
#include "input.h"
#include "log.h"
#include "posebridge.h"
#include "togetherpolicy.h"
#include "views.h"
#include "wristglance.h"
#include "wristpanel.h"
#include "wristview.h"

#include <windows.h>

namespace wristdraw {
namespace {

std::atomic<int> g_test{0};
std::mutex g_headMutex;
wristglance::Pose g_head;
ULONGLONG g_headAt = 0;

// The render thread's alone (Present).
wristglance::Glance g_glance(wristglance::RightWrist());
wristpanel::Counter g_counter;
wristpanel::Painter g_painter;
ID3D11Device* g_madeOn = nullptr;  // the device the counter and painter were made on (not held: compared only)
bool g_madeFailed = false;
wristpanel::Counts g_drawnCounts;
bool g_drawnOnce = false;
ULONGLONG g_lastFrame = 0, g_lastSaid = 0;
bool g_wasShown = false;

wristglance::Pose FromXr(const XrPosef& p) {
    return {{p.position.x, p.position.y, p.position.z}, {p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}};
}

bool SameCounts(const wristpanel::Counts& a, const wristpanel::Counts& b) {
    return a.known == b.known && a.loaded == b.loaded && a.spare == b.spare && a.capacity == b.capacity;
}

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

}  // namespace

void NoteHead(const XrPosef& head) {
    std::lock_guard<std::mutex> lock(g_headMutex);
    g_head = FromXr(head);
    g_headAt = GetTickCount64();
}

void SetTest(int mode) {
    const int was = g_test.exchange(mode);
    if (was != mode)
        Log("Wrist: %s", mode == 0   ? "the bench's made-up glance off (wristtest 0)"
                         : mode == 1 ? "a made-up head looking at a made-up right wrist, the server's counts (wristtest 1)"
                                     : "a made-up head looking at a made-up right wrist, made-up counts if the server says none (wristtest 2)");
}

void Present(IDXGISwapChain* swap) {
    const int test = g_test.load();
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    if (!swap || (test == 0 && !(together && config::Get().togetherWristPanels)) || !views::Active())
        return;
    const ULONGLONG now = GetTickCount64();
    // (At most 0.1 s a step: this runs only while the eyes are drawn, so the first frame back from a menu would pass the whole wait at once and
    // skip the glance's dwell: the verifier of 258101b.)
    const float seconds = g_lastFrame ? std::min(static_cast<float>(now - g_lastFrame) / 1000.0f, 0.1f) : 0.0f;
    g_lastFrame = now;

    wristglance::Pose head, grip;
    bool tracked = false;
    if (test != 0) {
        wristview::BenchPose(head, grip);
        tracked = true;
    } else {
        {
            std::lock_guard<std::mutex> lock(g_headMutex);
            head = g_head;
            tracked = g_headAt && now - g_headAt < 200;
        }
        XrPosef right{};
        tracked = tracked && input::HandPose(1, right);
        grip = FromXr(right);
    }
    // (Busy is the caller's: nothing here holds the gun hand back; the head's pitch keeps a level aim out, wristglancetest 4.)
    const bool shown = g_glance.Update(head, grip, tracked, seconds);

    wristpanel::Counts counts;
    counts.known = posebridge::ServerAmmo(counts.loaded, counts.spare, counts.capacity);
    // (The bench: with "bfvr.sync fake" the client Lua tells the counts but polls no pose, so ServerAmmo's 3 s freshness never holds.)
    if (!counts.known && test != 0)
        counts.known = posebridge::ServerAmmoTold(counts.loaded, counts.spare, counts.capacity);
    if (!counts.known && test == 2)
        counts = {true, 27, 120, 30};
    if (shown != g_wasShown) {
        g_wasShown = shown;
        Log("Wrist: the counter %s", shown ? "shown (the right wrist looked at)" : "hidden");
    }
    if (!shown || !counts.known || counts.capacity <= 0)
        return;

    views::BuiltCameras cams;
    if (!views::LastCameras(cams) || cams.offCentre || !(cams.eyeFov > 0.0f))
        return;

    ID3D11Texture2D* back = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) || !back)
        return;
    ID3D11Device* device = nullptr;
    back->GetDevice(&device);
    ID3D11DeviceContext* ctx = nullptr;
    if (device)
        device->GetImmediateContext(&ctx);
    D3D11_TEXTURE2D_DESC bd{};
    back->GetDesc(&bd);
    if (device && device != g_madeOn && !g_madeFailed) {
        g_madeOn = device;
        g_drawnOnce = false;
        if (!g_counter.Init(device) || !g_painter.Init(device)) {
            g_madeFailed = true;
            Log("Wrist: the counter's picture or its painter couldn't be made: no counter drawn");
        }
    }
    // (The view is made and let go within the frame: one held across frames keeps a reference on the back buffer and the game's ResizeBuffers
    // fails: DrawCursor's lesson, 2026-12-01.)
    ID3D11RenderTargetView* rtv = nullptr;
    if (ctx && !g_madeFailed && bd.Width >= 2 && bd.Height > 0) {
        D3D11_RENDER_TARGET_VIEW_DESC rd{};
        rd.Format = bd.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS      ? DXGI_FORMAT_R8G8B8A8_UNORM
                    : bd.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS    ? DXGI_FORMAT_B8G8R8A8_UNORM
                    : bd.Format == DXGI_FORMAT_R10G10B10A2_TYPELESS ? DXGI_FORMAT_R10G10B10A2_UNORM
                                                                    : bd.Format;
        rd.ViewDimension = bd.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
        if (FAILED(device->CreateRenderTargetView(back, &rd, &rtv)))
            rtv = nullptr;
    }
    if (rtv) {
        if (!g_drawnOnce || !SameCounts(counts, g_drawnCounts)) {
            g_counter.Draw(ctx, counts);
            g_drawnCounts = counts;
            g_drawnOnce = true;
        }
        const wristpanel::Quad quad = wristpanel::CounterOn(grip, grip, head.position,
                                                            static_cast<float>(wristpanel::kPanelHeight) / wristpanel::kPanelWidth, false);
        const float half = bd.Width / 2.0f;
        float px[2][4] = {}, py[2][4] = {};
        bool drawn[2] = {};
        for (int eye = 0; eye < 2; ++eye) {
            wristview::Eye e;
            e.offset = views::EyeOffset(eye);
            e.tanHalfFovY = std::tan(cams.eyeFov * 0.5f);
            e.aspect = cams.eyeAspect > 0.0f ? cams.eyeAspect : half / bd.Height;
            e.nearPlane = cams.nearPlane > 0.0f ? cams.nearPlane : 0.06f;
            float corners[4][4];
            if (!wristview::Corners(head, e, quad.corners, corners))
                continue;
            const D3D11_VIEWPORT vp{eye * half, 0.0f, half, static_cast<float>(bd.Height), 0.0f, 1.0f};
            drawn[eye] = g_painter.Draw(ctx, rtv, vp, corners, g_counter.View());
            for (int k = 0; k < 4; ++k) {
                wristview::Clip4 c{corners[k][0], corners[k][1], corners[k][2], corners[k][3]};
                wristview::ToPixel(c, half, static_cast<float>(bd.Height), px[eye][k], py[eye][k]);
                px[eye][k] += eye * half;
            }
        }
        if (test != 0 && now - g_lastSaid >= 2000) {
            g_lastSaid = now;
            Log("Wrist: the counter %d over %d/%d drawn: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s (%.0f,%.0f)-(%.0f,%.0f) of %ux%u",
                counts.loaded, static_cast<int>((counts.spare + counts.capacity - 1) / counts.capacity), counts.capacity,
                drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2], drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0],
                px[1][2], py[1][2], bd.Width, bd.Height);
        }
    }
    Drop(rtv);
    Drop(ctx);
    Drop(device);
    Drop(back);
}

}  // namespace wristdraw
