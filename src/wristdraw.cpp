// The wrist panels in the game (wristdraw.h): the ammo counter on the right wrist (#22), the minimap on the left (#53).

#include "wristdraw.h"

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

#include "config.h"
#include "depth3d.h"
#include "input.h"
#include "log.h"
#include "overlay.h"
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
wristglance::Glance g_counterGlance(wristglance::RightWrist());
wristglance::Glance g_mapGlance(wristglance::LeftWrist());
wristpanel::Counter g_counter;
wristpanel::Painter g_painter;
ID3D11Device* g_madeOn = nullptr;  // the device the counter and painter were made on (not held: compared only)
bool g_madeFailed = false;
wristpanel::Counts g_drawnCounts;
bool g_drawnOnce = false;
ULONGLONG g_lastFrame = 0, g_lastSaid = 0;
bool g_counterWasShown = false, g_mapWasShown = false;
std::atomic<bool> g_grabSaved{false};  // wristtest 3 wrote the grab to hudgrab.bmp (once a "wristtest 3")
int g_grabMode = 0;  // what the HUD grab was last set to: 0 off, 1 the minimap, 2 the whole HUD (wristtest 3)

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

// The HUD grab set for what's wanted: the minimap's corner (kMinimapWide x kMinimapTall, drawn kMinimapPixels wide, left out of the eyes' HUD),
// the whole HUD (research), or off.
void WantGrab(int mode) {
    if (mode == g_grabMode)
        return;
    g_grabMode = mode;
    if (mode == 1)
        overlay::SetHudGrabCorner(kMinimapWide, kMinimapTall, kMinimapPixels, true);
    else if (mode == 2)
        overlay::SetHudGrab(true, 0.0f, 0.0f, 1.0f, 1.0f, 1200);
    else
        overlay::SetHudGrab(false, 0, 0, 0, 0, 0);
}

struct Eyes {
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    float half = 0.0f, height = 0.0f;
    wristview::Eye eye[2];
};

// A panel's picture into both eyes; where its corners landed (pixels of the back buffer) for the test's line.
bool PaintBoth(Eyes& e, const wristglance::Pose& head, const wristpanel::Quad& quad, ID3D11ShaderResourceView* picture, float (&px)[2][4], float (&py)[2][4],
               bool (&drawn)[2], bool opaque = false) {
    for (int i = 0; i < 2; ++i) {
        float corners[4][4];
        drawn[i] = false;
        if (!wristview::Corners(head, e.eye[i], quad.corners, corners))
            continue;
        const D3D11_VIEWPORT vp{i * e.half, 0.0f, e.half, e.height, 0.0f, 1.0f};
        drawn[i] = g_painter.Draw(e.ctx, e.rtv, vp, corners, picture, opaque);
        for (int k = 0; k < 4; ++k) {
            wristview::Clip4 c{corners[k][0], corners[k][1], corners[k][2], corners[k][3]};
            wristview::ToPixel(c, e.half, e.height, px[i][k], py[i][k]);
            px[i][k] += i * e.half;
        }
    }
    return drawn[0] || drawn[1];
}

}  // namespace

void NoteHead(const XrPosef& head) {
    std::lock_guard<std::mutex> lock(g_headMutex);
    g_head = FromXr(head);
    g_headAt = GetTickCount64();
}

void SetTest(int mode) {
    const int was = g_test.exchange(mode);
    if (was == mode)
        return;
    g_grabSaved = false;
    Log("Wrist: %s", mode == 0   ? "the bench's made-up glance off (wristtest 0)"
                     : mode == 1 ? "a made-up head looking at made-up wrists, the server's counts (wristtest 1)"
                     : mode == 2 ? "a made-up head looking at made-up wrists, made-up counts if the server says none (wristtest 2)"
                     : mode == 3 ? "a made-up head looking at made-up wrists, the whole HUD on the left one (wristtest 3, research)"
                                 : "a made-up head, both hands held down by the hips: no panel, nor the minimap in the HUD (wristtest 4)");
}

void Present(IDXGISwapChain* swap) {
    const int test = g_test.load();
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    const bool on = test != 0 || (together && config::Get().togetherWristPanels);
    // The HUD grab only while the panels are on: off, the HUD's draws are drawn once each as before.
    WantGrab(!on ? 0 : test == 3 ? 2 : 1);
    if (!swap || !on || !views::Active())
        return;
    const ULONGLONG now = GetTickCount64();
    // (At most 0.1 s a step: this runs only while the eyes are drawn, so the first frame back from a menu would pass the whole wait at once and
    // skip the glance's dwell: the verifier of 258101b.)
    const float seconds = g_lastFrame ? std::min(static_cast<float>(now - g_lastFrame) / 1000.0f, 0.1f) : 0.0f;
    g_lastFrame = now;

    wristglance::Pose head, right, left;
    bool tracked = false, rightTracked = false, leftTracked = false;
    if (test != 0) {
        // Both wrists at once, 12 cm apart: the right a little right of the look, the left a little left.
        wristview::BenchPose(head, right, 1, 0.06f);
        wristview::BenchPose(head, left, 0, -0.06f);
        if (test == 4) {
            // The hands down by the hips, 60 cm below where they were looked at: too far, and out of the look (wristglance).
            right.position.y -= 0.6f;
            left.position.y -= 0.6f;
        }
        rightTracked = leftTracked = true;
    } else {
        {
            std::lock_guard<std::mutex> lock(g_headMutex);
            head = g_head;
            tracked = g_headAt && now - g_headAt < 200;
        }
        XrPosef r{}, l{};
        rightTracked = tracked && input::HandPose(1, r);
        leftTracked = tracked && input::HandPose(0, l);
        right = FromXr(r), left = FromXr(l);
    }
    // (Busy is the caller's: nothing here holds a hand back; the head's pitch keeps a level aim out, wristglancetest 4. The left hand on the
    // handguard is kept out by the palm's side facing the gun, not the eyes.)
    const bool counterShown = g_counterGlance.Update(head, right, rightTracked, seconds);
    const bool mapShown = g_mapGlance.Update(head, left, leftTracked, seconds);
    if (counterShown != g_counterWasShown) {
        g_counterWasShown = counterShown;
        Log("Wrist: the counter %s", counterShown ? "shown (the right wrist looked at)" : "hidden");
    }
    if (mapShown != g_mapWasShown) {
        g_mapWasShown = mapShown;
        Log("Wrist: the minimap %s", mapShown ? "shown (the left wrist looked at)" : "hidden");
    }

    wristpanel::Counts counts;
    counts.known = posebridge::ServerAmmo(counts.loaded, counts.spare, counts.capacity);
    // (The bench: with "bfvr.sync fake" the client Lua tells the counts but polls no pose, so ServerAmmo's 3 s freshness never holds.)
    if (!counts.known && test != 0)
        counts.known = posebridge::ServerAmmoTold(counts.loaded, counts.spare, counts.capacity);
    if (!counts.known && test == 2)
        counts = {true, 27, 120, 30};
    const bool counter = counterShown && counts.known && counts.capacity > 0;
    ID3D11ShaderResourceView* map = nullptr;
    int mapW = 0, mapH = 0, mapDraws = 0;
    const bool mapReady = mapShown && overlay::HudGrab(&map, &mapW, &mapH, &mapDraws) && mapDraws > 0 && mapW > 0;
    if (!counter && !mapReady) {
        if (test != 0 && now - g_lastSaid >= 2000) {
            g_lastSaid = now;
            Log("Wrist: no panel drawn (the right wrist %s, the left %s)", counterShown ? "looked at" : "not looked at",
                mapShown ? "looked at" : "not looked at");
        }
        Drop(map);
        return;
    }

    views::BuiltCameras cams;
    ID3D11Texture2D* back = nullptr;
    if (!views::LastCameras(cams) || cams.offCentre || !(cams.eyeFov > 0.0f) || FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) || !back) {
        Drop(map);
        return;
    }
    ID3D11Device* device = nullptr;
    back->GetDevice(&device);
    Eyes e;
    if (device)
        device->GetImmediateContext(&e.ctx);
    D3D11_TEXTURE2D_DESC bd{};
    back->GetDesc(&bd);
    if (device && device != g_madeOn && !g_madeFailed) {
        g_madeOn = device;
        g_drawnOnce = false;
        if (!g_counter.Init(device) || !g_painter.Init(device)) {
            g_madeFailed = true;
            Log("Wrist: the counter's picture or its painter couldn't be made: no panels drawn");
        }
    }
    // (The view is made and let go within the frame: one held across frames keeps a reference on the back buffer and the game's ResizeBuffers
    // fails: DrawCursor's lesson, 2026-12-01.)
    if (e.ctx && !g_madeFailed && bd.Width >= 2 && bd.Height > 0) {
        D3D11_RENDER_TARGET_VIEW_DESC rd{};
        rd.Format = bd.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS      ? DXGI_FORMAT_R8G8B8A8_UNORM
                    : bd.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS    ? DXGI_FORMAT_B8G8R8A8_UNORM
                    : bd.Format == DXGI_FORMAT_R10G10B10A2_TYPELESS ? DXGI_FORMAT_R10G10B10A2_UNORM
                                                                    : bd.Format;
        rd.ViewDimension = bd.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
        if (FAILED(device->CreateRenderTargetView(back, &rd, &e.rtv)))
            e.rtv = nullptr;
    }
    if (e.rtv) {
        e.half = bd.Width / 2.0f;
        e.height = static_cast<float>(bd.Height);
        for (int i = 0; i < 2; ++i) {
            e.eye[i].offset = views::EyeOffset(i);
            e.eye[i].tanHalfFovY = std::tan(cams.eyeFov * 0.5f);
            e.eye[i].aspect = cams.eyeAspect > 0.0f ? cams.eyeAspect : e.half / e.height;
            e.eye[i].nearPlane = cams.nearPlane > 0.0f ? cams.nearPlane : 0.06f;
        }
        const bool say = test != 0 && now - g_lastSaid >= 2000;
        if (say)
            g_lastSaid = now;
        float px[2][4] = {}, py[2][4] = {};
        bool drawn[2] = {};
        if (counter) {
            if (!g_drawnOnce || !SameCounts(counts, g_drawnCounts)) {
                g_counter.Draw(e.ctx, counts);
                g_drawnCounts = counts;
                g_drawnOnce = true;
            }
            const wristpanel::Quad quad = wristpanel::CounterOn(left, right, head.position,
                                                                static_cast<float>(wristpanel::kPanelHeight) / wristpanel::kPanelWidth, false);
            PaintBoth(e, head, quad, g_counter.View(), px, py, drawn);
            if (say)
                Log("Wrist: the counter %d over %d/%d drawn: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s (%.0f,%.0f)-(%.0f,%.0f) of %ux%u",
                    counts.loaded, static_cast<int>((counts.spare + counts.capacity - 1) / counts.capacity), counts.capacity,
                    drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2], drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0],
                    px[1][2], py[1][2], bd.Width, bd.Height);
        }
        if (mapReady) {
            wristpanel::Place place;
            if (test == 3)
                place.width = 0.24f;  // (research: the whole HUD, big enough to read its layout in a shot)
            const wristpanel::Quad quad = wristpanel::MinimapOn(left, right, head.position, static_cast<float>(mapH) / mapW, false, place);
            PaintBoth(e, head, quad, map, px, py, drawn, test == 3);  // (the whole HUD opaque: its layout read off a shot)
            // The bench: the grab as drawn, once a "wristtest N", to hudgrab.bmp beside the DLL ("wristtest 3": its pixels measured kMinimapWide, Tall).
            if (test != 0 && !g_grabSaved.exchange(true)) {
                ID3D11Resource* res = nullptr;
                map->GetResource(&res);
                ID3D11Texture2D* tex = nullptr;
                if (res)
                    res->QueryInterface(IID_PPV_ARGS(&tex));
                Log("Wrist: the HUD grab (%dx%d) %s", mapW, mapH,
                    tex && depth3d::SaveNow(device, tex, L"hudgrab.bmp") ? "written to hudgrab.bmp" : "could not be written");
                Drop(tex);
                Drop(res);
            }
            if (say)
                Log("Wrist: the %s (%dx%d, %d HUD draws) drawn: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s (%.0f,%.0f)-(%.0f,%.0f)",
                    test == 3 ? "whole HUD" : "minimap", mapW, mapH, mapDraws, drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2],
                    drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0], px[1][2], py[1][2]);
        }
    }
    Drop(map);
    Drop(e.rtv);
    Drop(e.ctx);
    Drop(device);
    Drop(back);
}

}  // namespace wristdraw
