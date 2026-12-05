// The glance panels in the game (wristdraw.h): the minimap on the left wrist (#53), the ammo card at the held gun's magazine (#22), the
// objectives at the brow (the owner, 2026-12-05).

#include "wristdraw.h"

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

#include "browglance.h"
#include "config.h"
#include "depth3d.h"
#include "hands.h"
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

std::mutex g_browMutex;
float g_browRect[4] = {kObjectivesRect[0], kObjectivesRect[1], kObjectivesRect[2], kObjectivesRect[3]};

// The render thread's alone (Present).
wristglance::Glance g_counterGlance(wristglance::Magazine());
wristglance::Glance g_mapGlance(wristglance::QuickWrist());
browglance::Gesture g_brow;
bool g_browWasShown = false;
wristpanel::Counter g_counter;
wristpanel::Painter g_painter;
ID3D11Device* g_madeOn = nullptr;  // the device the counter and painter were made on (not held: compared only)
bool g_madeFailed = false;
wristpanel::Counts g_drawnCounts;
bool g_drawnOnce = false;
ULONGLONG g_lastFrame = 0, g_lastSaid = 0;
bool g_counterWasShown = false, g_mapWasShown = false;
std::atomic<bool> g_grabSaved{false};  // wristtest 3 wrote the grab to hudgrab.bmp (once a "wristtest 3")
int g_grabMode = 0;  // what the HUD grab was last set to: 0 off, 1 the minimap, 2 the whole HUD (wristtest 3), 3 the objectives (the brow)
float g_grabRect[4] = {};  // the objectives' rectangle it was last set to (a "browrect" line changes it while shown)
ULONGLONG g_grabSetAt = 0;  // when the grab was last changed (its picture may hold the one before for a frame or two)

wristglance::Pose FromXr(const XrPosef& p) {
    return {{p.position.x, p.position.y, p.position.z}, {p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}};
}

bool SameCounts(const wristpanel::Counts& a, const wristpanel::Counts& b) {
    return a.known == b.known && a.loaded == b.loaded && a.spare == b.spare && a.capacity == b.capacity && a.grenades == b.grenades;
}

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// The HUD grab set for what's wanted: the minimap's corner (kMinimapWide x kMinimapTall, drawn kMinimapPixels wide, left out of the eyes' HUD),
// the whole HUD (research), the objectives' rectangle (the brow: one grab at a time, so meanwhile the minimap's corner is back in the eyes' HUD
// and the wrist's minimap waits), or off.
void WantGrab(int mode) {
    float rect[4];
    {
        std::lock_guard<std::mutex> lock(g_browMutex);
        std::copy(std::begin(g_browRect), std::end(g_browRect), rect);
    }
    if (mode == g_grabMode && (mode != 3 || std::equal(std::begin(rect), std::end(rect), g_grabRect)))
        return;
    g_grabMode = mode;
    g_grabSetAt = GetTickCount64();
    if (mode == 1)
        overlay::SetHudGrabCorner(kMinimapWide, kMinimapTall, kMinimapPixels, true);
    else if (mode == 2)
        overlay::SetHudGrab(true, 0.0f, 0.0f, 1.0f, 1.0f, 1200);
    else if (mode == 3)
        std::copy(std::begin(rect), std::end(rect), g_grabRect), overlay::SetHudGrab(true, rect[0], rect[1], rect[2], rect[3], kObjectivesPixels);
    else
        overlay::SetHudGrab(false, 0, 0, 0, 0, 0);
}

// The bench's salute ("wristtest 5"): a level head, the right fist 4 cm right, 6 cm up and 10 cm ahead of the eyes, its palm down (the right
// grip's +x turned up: +90 degrees about the head's z), as browglancetest's.
void BenchSalute(wristglance::Pose& head, wristglance::Pose& right) {
    head.position = {0.0f, 1.6f, 0.0f};
    head.orientation = {};
    right.position = wristglance::TransformPoint(head, {0.04f, 0.06f, -0.10f});
    right.orientation = {0.0f, 0.0f, 0.70710678f, 0.70710678f};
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
                     : mode == 4 ? "a made-up head, both hands held down by the hips: no panel, nor the minimap in the HUD (wristtest 4)"
                                 : "a made-up level head, the right hand saluting at the brow: the objectives ahead (wristtest 5)");
}

void SetBrowRect(const float (&rect)[4]) {
    float r[4];
    for (int i = 0; i < 4; ++i)
        r[i] = std::clamp(rect[i], 0.0f, 1.0f);
    const bool zero = rect[0] == 0.0f && rect[1] == 0.0f && rect[2] == 0.0f && rect[3] == 0.0f;
    if (zero)
        std::copy(std::begin(kObjectivesRect), std::end(kObjectivesRect), r);
    if (!zero && (r[2] <= r[0] || r[3] <= r[1])) {
        Log("Wrist: browrect %.3f %.3f %.3f %.3f refused (x0 y0 x1 y1, each 0-1, x1 > x0 and y1 > y0)", rect[0], rect[1], rect[2], rect[3]);
        return;
    }
    std::lock_guard<std::mutex> lock(g_browMutex);
    if (std::equal(std::begin(r), std::end(r), g_browRect))
        return;
    std::copy(std::begin(r), std::end(r), g_browRect);
    Log("Wrist: the objectives' rectangle of the HUD %.3f %.3f to %.3f %.3f%s", r[0], r[1], r[2], r[3], zero ? " (the default)" : "");
}

void Present(IDXGISwapChain* swap) {
    const int test = g_test.load();
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    const bool on = test != 0 || (together && config::Get().togetherWristPanels);
    // The HUD grab only while the panels are on: off, the HUD's draws are drawn once each as before. (The brow's objectives below.)
    if (!on || !swap || !views::Active()) {
        WantGrab(!on ? 0 : test == 3 ? 2 : g_brow.Visible() ? 3 : 1);
        return;
    }
    const ULONGLONG now = GetTickCount64();
    // (At most 0.1 s a step: this runs only while the eyes are drawn, so the first frame back from a menu would pass the whole wait at once and
    // skip the glance's dwell: the verifier of 258101b.)
    const float seconds = g_lastFrame ? std::min(static_cast<float>(now - g_lastFrame) / 1000.0f, 0.1f) : 0.0f;
    g_lastFrame = now;

    wristglance::Pose head, right, left;
    bool tracked = false, rightTracked = false, leftTracked = false;
    // The gun hand: the one on the pistol grip (the right while free hands sleep); none (the gun lying, flying or put away): no magazine to look at.
    const int gunHand = test != 0 ? 1 : hands::GripHand();
    if (gunHand >= 0 && g_counterGlance.config().hand != gunHand) {
        g_counterGlance.Configure(wristglance::Magazine(gunHand == 0));
        g_counterGlance.Reset();
    }
    if (test != 0) {
        // Both wrists at once, 12 cm apart: the right a little right of the look, the left a little left.
        wristview::BenchPose(head, right, 1, 0.06f);
        wristview::BenchPose(head, left, 0, -0.06f);
        // The right grip moved so its gun's magazine lands where its inner wrist was: the gun held across, its side to the eyes.
        const wristglance::Config wrist = wristglance::RightWrist();
        const wristglance::V3 was = wristglance::detail::GlancePoint(right, wrist), mag = wristglance::detail::GlancePoint(right, g_counterGlance.config());
        right.position = {right.position.x + was.x - mag.x, right.position.y + was.y - mag.y, right.position.z + was.z - mag.z};
        if (test == 5) {
            BenchSalute(head, right);
            left.position.y -= 0.6f;
        }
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
    // (The left hand on the handguard is kept out of the map's glance by the palm's side facing the gun, not the eyes; a level aim out of the
    // magazine's by the eyes along the barrel, wristglancetest 6 and 7. A hand carrying something (a magazine, a grenade) never salutes.)
    const wristglance::Pose& gunGrip = g_counterGlance.config().hand == 0 ? left : right;
    const bool gunTracked = g_counterGlance.config().hand == 0 ? leftTracked : rightTracked;
    const bool counterShown = g_counterGlance.Update(head, gunGrip, gunTracked, seconds, gunHand < 0);
    const wristglance::Pose grips[2] = {left, right};
    const bool handsTracked[2] = {leftTracked, rightTracked};
    const bool busy[2] = {test == 0 && hands::HoldsSomething(0), test == 0 && hands::HoldsSomething(1)};
    const bool browShown = g_brow.Update(head, grips, handsTracked, busy, seconds);
    // One HUD grab: the objectives while the brow is saluted, else the minimap (whose glance waits meanwhile).
    WantGrab(test == 3 ? 2 : browShown ? 3 : 1);
    const bool mapShown = g_mapGlance.Update(head, left, leftTracked, seconds) && !browShown;
    if (counterShown != g_counterWasShown) {
        g_counterWasShown = counterShown;
        Log("Wrist: the ammo card %s", counterShown ? "shown (the gun's magazine looked at)" : "hidden");
    }
    if (browShown != g_browWasShown) {
        g_browWasShown = browShown;
        Log("Wrist: the objectives %s", browShown ? "shown (a hand at the brow)" : "hidden");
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
    counts.grenades = counts.known ? posebridge::ServerGrenades() : -1;
    if (!counts.known && test == 2)
        counts = {true, 27, 120, 30, 2};
    const bool counter = counterShown && counts.known && counts.capacity > 0;
    ID3D11ShaderResourceView* map = nullptr;
    int mapW = 0, mapH = 0, mapDraws = 0;
    // (The grab just switched to the objectives' rectangle may still hold the minimap's picture for a frame or two.)
    const bool mapReady = (mapShown || browShown) && overlay::HudGrab(&map, &mapW, &mapH, &mapDraws) && mapDraws > 0 && mapW > 0;
    if (!counter && !mapReady) {
        if (test != 0 && now - g_lastSaid >= 2000) {
            g_lastSaid = now;
            Log("Wrist: no panel drawn (the magazine %s, the left wrist %s, the brow %s)", counterShown ? "looked at" : "not looked at",
                mapShown ? "looked at" : "not looked at", browShown ? "saluted" : "not saluted");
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
            const wristpanel::Quad quad = wristpanel::AtMagazine(gunGrip, g_counterGlance.config(), head.position,
                                                                 static_cast<float>(wristpanel::kPanelHeight) / wristpanel::kPanelWidth);
            PaintBoth(e, head, quad, g_counter.View(), px, py, drawn);
            if (say)
                Log("Wrist: the ammo card %d over %d/%d, %d grenades, drawn at the magazine: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s "
                    "(%.0f,%.0f)-(%.0f,%.0f) of %ux%u",
                    counts.loaded, static_cast<int>((counts.spare + counts.capacity - 1) / counts.capacity), counts.capacity, counts.grenades,
                    drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2], drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0],
                    px[1][2], py[1][2], bd.Width, bd.Height);
        }
        if (mapReady) {
            wristpanel::Place place;
            if (test == 3)
                place.width = 0.24f;  // (research: the whole HUD, big enough to read its layout in a shot)
            // The objectives 65 cm ahead and 5 cm up, 36 cm wide (about 31 degrees of the view): read at a glance, the look still free under it.
            const float shape = static_cast<float>(mapH) / mapW;
            const wristpanel::Quad quad = browShown ? wristpanel::AheadOfHead(head, {0.0f, 0.05f, -0.65f}, shape, 0.36f)
                                                    : wristpanel::MinimapOn(left, right, head.position, shape, false, place);
            PaintBoth(e, head, quad, map, px, py, drawn, test == 3);  // (the whole HUD opaque: its layout read off a shot)
            // The bench: the grab as drawn, once a "wristtest N", to hudgrab.bmp beside the DLL ("wristtest 3": its pixels measured kMinimapWide, Tall;
            // "wristtest 5": the objectives' rectangle, to check a "browrect" line against).
            if (test != 0 && now - g_grabSetAt >= 250 && !g_grabSaved.exchange(true)) {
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
                    test == 3 ? "whole HUD" : browShown ? "objectives" : "minimap", mapW, mapH, mapDraws, drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2],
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
