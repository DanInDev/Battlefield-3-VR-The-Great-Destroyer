// The glance panels in the game (wristdraw.h): the minimap on the left wrist (#53), BF3's ammo readout at a magazine held and looked into (#92), the
// objectives' markers in the world while a hand is at the brow (the owner, 2026-12-05; in-world 2026-12-06: objmarks.h).

#include "wristdraw.h"

#include "vrsettings_draw.h"

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <vector>

#include "browglance.h"
#include "config.h"
#include "depth3d.h"
#include "glancefade.h"
#include "hands.h"
#include "hudgrab.h"
#include "hudsafe.h"
#include "keybind.h"
#include "input.h"
#include "log.h"
#include "objmarks.h"
#include "overlay.h"
#include "posebridge.h"
#include "radar.h"
#include "togetherpolicy.h"
#include "views.h"
#include "worldmarks_draw.h"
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
wristglance::Glance g_counterGlance(wristglance::HeldMagazine(1));  // (#92: a magazine held and looked into; the gun hand alone never)
wristglance::Glance g_mapGlance(wristglance::QuickWrist());
browglance::Gesture g_brow;
glancefade::Fade g_counterFade, g_mapFade, g_browFade;
bool g_browWasShown = false;
ULONGLONG g_browSaidAt = 0;  // the markers' line last said (0: say it with the next ones drawn)
ULONGLONG g_mapSaidAt = 0;   // the map's, likewise
wristpanel::Counter g_counter;
wristpanel::Painter g_painter;
ID3D11Device* g_madeOn = nullptr;  // the device the counter and painter were made on (not held: compared only)
bool g_madeFailed = false;
wristpanel::Counts g_drawnCounts;
bool g_drawnOnce = false;
ULONGLONG g_lastFrame = 0, g_lastSaid = 0;
bool g_counterWasShown = false, g_mapWasShown = false;
std::atomic<bool> g_grabSaved{false};  // wristtest 3 wrote the grab to hudgrab.bmp (once a "wristtest 3")
int g_grabMode = 0;  // what the HUD grab was last set to: 0 off, 1 the game's bottom band (its minimap and counter), 2 the whole HUD (wristtest 3)
float g_grabMargin = -1.0f;   // the margin the band was last set for (mode 1)
bool g_gameStripWas = false;  // the minimap and the counter last the game's own (logged on a change)
// The game's corners' margin (hudsafe.h) from the profile's safe area and the picture's height; read again every 5 s until it reads.
float g_safeArea = -1.0f;
ULONGLONG g_safeReadAt = 0;
int g_marginSaidFor = -1;  // the picture's height the margin was last logged for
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
// the whole HUD (research), or off.
void WantGrab(int mode, float margin = 0.0f) {
    if (mode == g_grabMode && (mode != 1 || margin == g_grabMargin))
        return;
    g_grabMode = mode;
    g_grabMargin = margin;
    g_grabSetAt = GetTickCount64();
    if (mode == 1) {
        // The game's minimap and counter (2026-12-15): the bottom band between them, left out of the eyes' HUD (on the wrist and the magazine).
        const hudgrab::Rect band = hudsafe::Band(margin);
        overlay::SetHudGrab(true, band.x0, band.y0, band.x1, band.y1, kBandPixels);
        const hudgrab::Rect map = hudsafe::Minimap(margin), counter = hudsafe::Counter(margin);
        overlay::SetHudGrabHoles({map.x0, map.y0, map.x1, map.y1}, {counter.x0, counter.y0, counter.x1, counter.y1});
    }
    else if (mode == 2)
        overlay::SetHudGrab(true, 0.0f, 0.0f, 1.0f, 1.0f, 1200);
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

// The markers' pictures (objmarks.h): one texture each, made on the painter's device, drawn again when its letter, colour or distance changes.
class MarkerPics {
public:
    ~MarkerPics() { Release(); }
    bool Init(ID3D11Device* device) {
        Release();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = objmarks::kPicWidth;
        d.Height = objmarks::kPicHeight;
        d.MipLevels = d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_DEFAULT;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        for (int i = 0; i < objmarks::kMost; ++i) {
            if (FAILED(device->CreateTexture2D(&d, nullptr, &tex_[i])) || FAILED(device->CreateShaderResourceView(tex_[i], nullptr, &srv_[i]))) {
                Release();
                return false;
            }
        }
        std::vector<unsigned char> arrow;
        objmarks::ArrowPicture(arrow);
        d.Width = d.Height = objmarks::kArrowSize;
        d.Usage = D3D11_USAGE_IMMUTABLE;
        const D3D11_SUBRESOURCE_DATA data{arrow.data(), objmarks::kArrowSize * 4, 0};
        if (FAILED(device->CreateTexture2D(&d, &data, &arrowTex_)) || FAILED(device->CreateShaderResourceView(arrowTex_, nullptr, &arrow_))) {
            Release();
            return false;
        }
        return true;
    }
    void Release() {
        Drop(arrow_);
        Drop(arrowTex_);
        for (int i = 0; i < objmarks::kMost; ++i) {
            Drop(srv_[i]);
            Drop(tex_[i]);
            key_[i] = -1;
        }
    }
    ID3D11ShaderResourceView* Arrow() const { return arrow_; }  // (a marker's pinned at the view's edge)
    // Marker i's picture for o at metres (drawn again only when it changed).
    ID3D11ShaderResourceView* For(ID3D11DeviceContext* ctx, int i, const objmarks::Objective& o, int myTeam, int metres) {
        if (i < 0 || i >= objmarks::kMost || !tex_[i])
            return nullptr;
        const unsigned char* ink = objmarks::Ink(o, myTeam);
        const long long key = (static_cast<long long>(o.label) << 48) | (static_cast<long long>(ink[0]) << 40) | (static_cast<long long>(ink[1]) << 32) |
                              (static_cast<long long>(ink[2]) << 24) | static_cast<long long>(metres & 0xFFFFFF);
        if (key != key_[i]) {
            objmarks::Composite(o, myTeam, metres, rgba_);
            ctx->UpdateSubresource(tex_[i], 0, nullptr, rgba_.data(), objmarks::kPicWidth * 4, 0);
            key_[i] = key;
        }
        return srv_[i];
    }

private:
    ID3D11Texture2D* tex_[objmarks::kMost] = {};
    ID3D11ShaderResourceView* srv_[objmarks::kMost] = {};
    ID3D11Texture2D* arrowTex_ = nullptr;
    ID3D11ShaderResourceView* arrow_ = nullptr;
    long long key_[objmarks::kMost] = {};
    std::vector<unsigned char> rgba_;
};
MarkerPics g_markers;

// The wrist minimap's picture (radar.h, #89): painted on the CPU at most 10 times a second and copied up.
class RadarPic {
public:
    ~RadarPic() { Release(); }
    bool Init(ID3D11Device* device) {
        Release();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = radar::kSize;
        d.MipLevels = d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_DEFAULT;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &tex_)) || FAILED(device->CreateShaderResourceView(tex_, nullptr, &srv_))) {
            Release();
            return false;
        }
        paintedAt_ = 0;
        return true;
    }
    void Release() {
        Drop(srv_);
        Drop(tex_);
    }
    // The picture for this frame, painted again 100 ms after the last; a head looking straight up or down keeps the last heading.
    ID3D11ShaderResourceView* For(ID3D11DeviceContext* ctx, const views::BuiltCameras& c, ULONGLONG now, int& mates, int& objectives) {
        if (!srv_)
            return nullptr;
        if (paintedAt_ == 0 || now - paintedAt_ >= 100) {
            radar::Frame f = radar::FrameFrom(c.headEye, c.headRows, c.headRows + 6);
            if (f.ok)
                frame_ = f;
            else
                frame_.x = c.headEye[0], frame_.z = c.headEye[2];
            objmarks::Round round;
            const bool haveRound = posebridge::Objectives(round, 600000);  // (told on a change only; forgotten with the level)
            radar::Mates team;
            const bool haveMates = posebridge::Mates(team, 15000);  // (told on a change and every 5 s: older is a client that stopped)
            radar::Paint(frame_, haveRound ? &round : nullptr, haveMates ? &team : nullptr, rgba_);
            ctx->UpdateSubresource(tex_, 0, nullptr, rgba_.data(), radar::kSize * 4, 0);
            paintedAt_ = now;
            mates_ = haveMates ? team.count : -1;
            objectives_ = haveRound ? round.count : -1;
        }
        mates = mates_, objectives = objectives_;
        return srv_;
    }

private:
    ID3D11Texture2D* tex_ = nullptr;
    ID3D11ShaderResourceView* srv_ = nullptr;
    std::vector<unsigned char> rgba_;
    radar::Frame frame_;
    ULONGLONG paintedAt_ = 0;
    int mates_ = -1, objectives_ = -1;
};
RadarPic g_radar;

// The bench's objectives with none told ("wristtest 5"): two M-COMs of the other side ahead of the head camera, 80 m ahead and 20 m left,
// 140 m ahead and 25 m right.
objmarks::Round MadeUpRound(const views::BuiltCameras& c) {
    objmarks::Round r;
    r.myTeam = 1;
    const float ahead[2] = {80.0f, 140.0f}, across[2] = {-20.0f, 25.0f};
    for (int i = 0; i < 2; ++i) {
        objmarks::Objective& o = r.item[r.count++];
        o.kind = 'M';
        o.label = static_cast<char>('A' + i);
        o.team = 2;
        for (int k = 0; k < 3; ++k)
            o.pos[k] = c.headEye[k] - c.headRows[6 + k] * ahead[i] + c.headRows[k] * across[i] - (k == 1 ? objmarks::kLift : 0.0f);
    }
    return r;
}

struct Eyes {
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    float half = 0.0f, height = 0.0f;
    wristview::Eye eye[2];
};

// A panel's picture into both eyes; where its corners landed (pixels of the back buffer) for the test's line.
bool PaintBoth(Eyes& e, const wristglance::Pose& head, const wristpanel::Quad& quad, ID3D11ShaderResourceView* picture, float (&px)[2][4], float (&py)[2][4],
               bool (&drawn)[2], float opacity, bool opaque = false, const float* part = nullptr) {
    for (int i = 0; i < 2; ++i) {
        float corners[4][4];
        drawn[i] = false;
        if (!wristview::Corners(head, e.eye[i], quad.corners, corners))
            continue;
        const D3D11_VIEWPORT vp{i * e.half, 0.0f, e.half, e.height, 0.0f, 1.0f};
        drawn[i] = g_painter.Draw(e.ctx, e.rtv, vp, corners, picture, opaque, part, opacity);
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
                                 : "a made-up level head, the right hand saluting at the brow: the objectives' markers (wristtest 5)");
}

void Present(IDXGISwapChain* swap) {
    const int test = g_test.load();
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    const bool on = test != 0 || (together && vrsettings::On("panelgesture"));
    // The server's points switch (bfvr.sync points, #68): its messages out of the eyes while it's off, panels or not.
    // With the panels on they're beside the gun (worldmarks.h): the game's line of words out too.
    overlay::SetHudExtraHole(!together ? nullptr : !posebridge::PointsShown() ? hudsafe::kPoints : vrsettings::On("panelgesture") ? hudsafe::kPointsWords : nullptr);
    // A dropped kit's place for a hand reaching for it (#23, kitgrab.h), panels or not: from the real head's pose, never wristtest's made-up one.
    if (together && views::Active()) {
        wristglance::Pose realHead;
        bool fresh = false;
        {
            std::lock_guard<std::mutex> lock(g_headMutex);
            realHead = g_head;
            fresh = g_headAt && GetTickCount64() - g_headAt < 200;
        }
        views::BuiltCameras kitCams;
        if (fresh && views::LastCameras(kitCams)) {
            worldmarks::NoteKitPlace(realHead, kitCams);
            // (#165: and where the free hands are, for the Lua to say which is at a vehicle's body.)
            wristglance::V3 at[2] = {};
            bool free[2] = {};
            for (int h = 0; h < 2; ++h)
                if (XrPosef p; hands::HandEmpty(h) && input::HandPose(h, p))
                    at[h] = {p.position.x, p.position.y, p.position.z}, free[h] = true;
            worldmarks::NoteFreeHands(realHead, kitCams, at, free);
        }
    }
    // The HUD grab only while the panels are on: off, the HUD's draws are drawn once each as before. (The brow's objectives below.)
    if (!on || !swap || !views::Active()) {
        WantGrab(!on ? 0 : test == 3 ? 2 : 0);  // (the minimap is the mod's own: the grab only for wristtest 3, #89)
        return;
    }
    const ULONGLONG now = GetTickCount64();
    // (At most 0.1 s a step: this runs only while the eyes are drawn, so the first frame back from a menu would pass the whole wait at once and
    // skip the glance's dwell: the verifier of 258101b.)
    const float seconds = g_lastFrame ? std::min(static_cast<float>(now - g_lastFrame) / 1000.0f, 0.1f) : 0.0f;
    g_lastFrame = now;

    wristglance::Pose head, right, left;
    bool tracked = false, rightTracked = false, leftTracked = false;
    // The hand holding a magazine (#92, the owner 2026-12-14: the readout only for a magazine in hand looked into; looking at the gun hand, a pistol
    // held one-handed, showed it all the time): the left first (a reload's), else the right; none: nothing to look into. The bench's made-up glance
    // takes the right to hold one.
    const int magHand = test != 0 ? 1 : hands::MagazineIn(0) ? 0 : hands::MagazineIn(1) ? 1 : -1;
    if (magHand >= 0 && g_counterGlance.config().hand != magHand) {
        g_counterGlance.Configure(wristglance::HeldMagazine(magHand));
        g_counterGlance.Reset();
    }
    if (test != 0) {
        // Both wrists at once, 12 cm apart: the right a little right of the look, the left a little left.
        wristview::BenchPose(head, right, 1, 0.06f);
        wristview::BenchPose(head, left, 0, -0.06f);
        // The right grip moved so the magazine in it lands where its inner wrist was: brought up to the eyes, the palm to them.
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
    const wristglance::Pose& magGrip = g_counterGlance.config().hand == 0 ? left : right;
    const bool magTracked = g_counterGlance.config().hand == 0 ? leftTracked : rightTracked;
    const bool counterShown = g_counterGlance.Update(head, magGrip, magTracked, seconds, magHand < 0) && (test != 0 || vrsettings::On("panelammo"));
    {
        // Why a magazine in hand isn't read (#103: "I can barely if at all get the magazine check working"): the reason, as it changes and at most
        // once a second, while a magazine is held and the readout not shown.
        static const char* s_why = nullptr;
        static ULONGLONG s_whyAt = 0;
        const char* why = nullptr;
        if (magHand >= 0 && !counterShown)
            why = !magTracked ? "the hand not tracked" : wristglance::Refusal(head, magGrip, g_counterGlance.config());
        if (why == nullptr && magHand >= 0 && !counterShown)
            why = "waiting out the look's dwell";
        if (why != s_why && now - s_whyAt >= 1000) {
            s_why = why, s_whyAt = now;
            if (why != nullptr)
                Log("Wrist: the magazine in the %s hand not read: %s", magHand == 0 ? "left" : "right", why);
        }
    }
    const wristglance::Pose grips[2] = {left, right};
    const bool handsTracked[2] = {leftTracked, rightTracked};
    // (Both hands on the gun: neither salutes, however high it's held.)
    const bool bothOnGun = test == 0 && hands::TwoHands(), scout = test != 0 || config::Get().togetherScoutLook;
    const bool busy[2] = {!scout || bothOnGun || (test == 0 && hands::HoldsSomething(0)), !scout || bothOnGun || (test == 0 && hands::HoldsSomething(1))};
    const bool browShown = g_brow.Update(head, grips, handsTracked, busy, seconds);
    worldmarks::NoteBrow(browShown);
    const float browLevel = g_browFade.Step(browShown, seconds), counterLevel = g_counterFade.Step(counterShown, seconds);
    // The game's own minimap and counter (2026-12-15) while they're on the picture: the safe area in the game's profile and the picture's height
    // say where (hudsafe.h; tools/gamesettings.ps1 sets the safe area for the size). Off it (the usual 0.95 at a big size), the mod's own
    // (radar.h, the readout). "wristtest 3": the whole HUD, research.
    if (g_safeArea < 0.0f && now - g_safeReadAt >= 5000) {
        g_safeReadAt = now;
        float safe = 0.0f;
        if (keybind::ProfileNumber("GstRender.ScreenSafeAreaWidth", safe) && safe > 0.1f && safe <= 1.0f)
            g_safeArea = safe;
    }
    DXGI_SWAP_CHAIN_DESC sd{};
    const int eyeHeight = SUCCEEDED(swap->GetDesc(&sd)) ? static_cast<int>(sd.BufferDesc.Height) : 0;
    const float margin = g_safeArea > 0.0f && eyeHeight > 0 ? hudsafe::MarginFor(g_safeArea, eyeHeight) : -1.0f;
    const bool gameHud = config::Get().togetherGameHud && hudsafe::Usable(margin);
    if (eyeHeight != g_marginSaidFor && g_safeArea > 0.0f) {
        g_marginSaidFor = eyeHeight;
        Log("Wrist: the game's minimap and ammo counter %.3f of the width in from the edges (safe area %.2f, the picture %d high): %s", margin,
            g_safeArea, eyeHeight,
            gameHud ? "on the wrist and the magazine, left out of the eyes"
            : !config::Get().togetherGameHud ? "the mod's own instead ([together] game_hud=0)"
                                             : "off the picture or too far in, so the mod's own (the game's gamesettings.txt ScreenSafeArea auto sets it)");
    }
    WantGrab(test == 3 ? 2 : gameHud ? 1 : 0, gameHud ? std::round(margin * 1000.0f) / 1000.0f : 0.0f);
    // (#110: never while the left hand is in use: the gun in both hands, something or a magazine in the left, the left on the gun in any way.)
    const bool mapBusy = test == 0 && wristglance::MapHandBusy(hands::TwoHands(), hands::HoldsSomething(0), hands::MagazineIn(0), hands::HandInUse(0));
    const bool mapShown = g_mapGlance.Update(head, left, leftTracked, seconds, mapBusy) && !browShown && (test != 0 || vrsettings::On("panelmap"));
    {
        static bool s_busyWas = false;
        if (mapBusy != s_busyWas) {
            s_busyWas = mapBusy;
            Log("Wrist: the left hand %s", mapBusy ? "in use (the gun in both hands, or something in it): no minimap" : "free: the minimap at a look");
        }
    }
    const float mapLevel = g_mapFade.Step(mapShown, seconds);
    if (counterShown != g_counterWasShown) {
        g_counterWasShown = counterShown;
        Log("Wrist: the ammo readout %s", counterShown ? "shown (a magazine in hand looked into)" : "hidden");
    }
    if (browShown != g_browWasShown) {
        g_browWasShown = browShown;
        g_browSaidAt = 0;
        Log("Wrist: the objectives' markers %s", browShown ? "shown (a hand at the brow)" : "hidden");
    }
    if (mapShown != g_mapWasShown) {
        g_mapWasShown = mapShown;
        g_mapSaidAt = 0;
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
    ID3D11ShaderResourceView* map = nullptr;
    int mapW = 0, mapH = 0, mapDraws = 0;
    // The game's band, when it's grabbed and drawn into this frame: each corner's part of it (hudgrab PartOf); else the mod's own.
    float mapPart[4] = {0, 0, 1, 1}, counterPart[4] = {0, 0, 1, 1};
    bool gameStrip = false;
    if (g_grabMode == 1 && (mapLevel > 0.0f || counterLevel > 0.0f || test != 0) && overlay::HudGrab(&map, &mapW, &mapH, &mapDraws)) {
        const hudgrab::Rect band = hudsafe::Band(g_grabMargin);
        gameStrip = mapDraws > 0 && mapW > 0 && mapH > 0 && hudgrab::PartOf(band, hudsafe::Minimap(g_grabMargin), mapPart) &&
                    hudgrab::PartOf(band, hudsafe::Counter(g_grabMargin), counterPart);
        if (!gameStrip)
            Drop(map);
    }
    if (gameStrip != g_gameStripWas) {
        g_gameStripWas = gameStrip;
        Log("Wrist: the minimap and the ammo counter %s", gameStrip ? "are the game's own (its HUD's bottom band grabbed)" : "are the mod's own");
    }
    const bool counterGame = wristpanel::CounterFromGame(gameStrip, counts);
    {
        // What the readout reads, each time it's shown (#103: the reserve wanted, not only the gun's rounds).
        static bool s_wasShown = false;
        if (counterShown && !s_wasShown)
            Log("Wrist: the ammo readout reads %s", counterGame ? "the game's own counter (no counts from the server)"
                                                                : counts.known ? "the server's counts (the mod's card)" : "nothing yet (no counts)");
        if (counterShown && !s_wasShown && !counterGame && counts.known)
            Log("Wrist: the ammo readout: %d in the gun / %d spare in the pouch, a magazine holds %d", counts.loaded, counts.spare, counts.capacity);
        s_wasShown = counterShown;
    }
    const bool counter = counterLevel > 0.0f && (counterGame || (counts.known && counts.capacity > 0));
    const bool ownMap = test != 3 && !gameStrip;
    const bool mapReady = mapLevel > 0.0f && (ownMap || map);
    const bool marks = worldmarks::Wanted(browLevel);  // (people at the brow, hits, points, the prompt: worldmarks.h)
    if (!counter && !mapReady && browLevel <= 0.0f && !marks) {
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
    if (!views::LastCameras(cams) || !(cams.eyeFov > 0.0f) || FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) || !back) {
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
        if (!g_counter.Init(device) || !g_painter.Init(device) || !g_markers.Init(device) || !g_radar.Init(device)) {
            g_madeFailed = true;
            Log("Wrist: the counter's picture, its painter, the markers' or the minimap's pictures couldn't be made: no panels drawn");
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
            views::OffCentre(i, e.eye[i].right, e.eye[i].up);  // (a headset whose pictures are drawn off-centre: a Pimax; else left 0 0)
        }
        // (Under the panels: first.)
        if (marks) {
            worldmarks::Frame f;
            f.device = device, f.ctx = e.ctx, f.target = e.rtv;
            f.half = e.half, f.height = e.height;
            f.eye[0] = e.eye[0], f.eye[1] = e.eye[1];
            f.head = head, f.cams = &cams;
            f.now = now, f.seconds = seconds, f.brow = browLevel;
            worldmarks::Draw(f);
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
            const float gameShape = (counterPart[3] - counterPart[1]) * mapH / std::max(1e-3f, (counterPart[2] - counterPart[0]) * mapW);
            const wristpanel::Quad quad = wristpanel::AtMagazine(magGrip, g_counterGlance.config(), head.position,
                                                                 counterGame ? gameShape : static_cast<float>(wristpanel::kPanelHeight) / wristpanel::kPanelWidth);
            if (counterGame)
                PaintBoth(e, head, quad, map, px, py, drawn, counterLevel, true, counterPart);  // (the game's HUD opaque: its alpha means nothing in the grab)
            else
                PaintBoth(e, head, quad, g_counter.View(), px, py, drawn, counterLevel);
            if (say)
                Log("Wrist: the ammo readout (%s) %d /%d, %d grenades, drawn at the magazine in hand: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s "
                    "(%.0f,%.0f)-(%.0f,%.0f) of %ux%u",
                    counterGame ? "the game's own counter" : "the mod's own, the server's spare rounds", counts.loaded, counts.spare, counts.grenades,
                    drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2], drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0],
                    px[1][2], py[1][2], bd.Width, bd.Height);
        }
        int radarMates = -1, radarObjectives = -1;
        if (mapReady && ownMap) {
            Drop(map);
            map = g_radar.For(e.ctx, cams, now, radarMates, radarObjectives);
            if (map)
                map->AddRef();  // (dropped at the end with the grab's)
            mapW = mapH = radar::kSize;
        }
        if (mapReady && map) {
            wristpanel::Place place;
            if (test == 3)
                place.width = 0.24f;  // (research: the whole HUD, big enough to read its layout in a shot)
            const float* part = gameStrip ? mapPart : nullptr;
            const float shape = part ? (part[3] - part[1]) * mapH / std::max(1e-3f, (part[2] - part[0]) * mapW) : static_cast<float>(mapH) / mapW;
            const wristpanel::Quad quad = wristpanel::MinimapOn(left, right, head.position, shape, false, place);
            PaintBoth(e, head, quad, map, px, py, drawn, mapLevel, !ownMap, part);  // (the game's HUD opaque: its alpha means nothing in the grab)
            // The bench: the grab as drawn, once a "wristtest N", to hudgrab.bmp beside the DLL ("wristtest 3": its pixels measured kMinimapWide, Tall).
            if (test != 0 && now - g_grabSetAt >= 250 && !g_grabSaved.exchange(true)) {
                ID3D11Resource* res = nullptr;
                map->GetResource(&res);
                ID3D11Texture2D* tex = nullptr;
                if (res)
                    res->QueryInterface(IID_PPV_ARGS(&tex));
                const wchar_t* file = ownMap ? L"minimap.bmp" : L"hudgrab.bmp";
                Log("Wrist: the %s (%dx%d) %s", ownMap ? "minimap's picture" : "HUD grab", mapW, mapH,
                    tex && depth3d::SaveNow(device, tex, file) ? (ownMap ? "written to minimap.bmp" : "written to hudgrab.bmp") : "could not be written");
                Drop(tex);
                Drop(res);
            }
            const bool sayMap = say || (mapShown && (!g_mapSaidAt || now - g_mapSaidAt >= 5000));
            if (sayMap)
                g_mapSaidAt = now;
            if (sayMap && ownMap)
                Log("Wrist: the minimap (the mod's own, %d teammates, %d objectives) drawn: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s "
                    "(%.0f,%.0f)-(%.0f,%.0f)",
                    radarMates, radarObjectives, drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2], drawn[1] ? "drawn" : "not drawn",
                    px[1][0], py[1][0], px[1][2], py[1][2]);
            else if (sayMap)
                Log("Wrist: the %s (%dx%d, %d HUD draws) drawn: left eye %s (%.0f,%.0f)-(%.0f,%.0f), right eye %s (%.0f,%.0f)-(%.0f,%.0f)",
                    test == 3 ? "whole HUD" : "minimap (the game's own)", mapW, mapH, mapDraws, drawn[0] ? "drawn" : "not drawn", px[0][0], py[0][0], px[0][2], py[0][2],
                    drawn[1] ? "drawn" : "not drawn", px[1][0], py[1][0], px[1][2], py[1][2]);
        }
        if (browLevel > 0.0f) {
            // The objectives' markers where they are (objmarks.h): each one's direction from the head camera (the world's rows of the head the
            // eyes were built from), its panel 6 m along it in the room, turned to the eyes, drawn into both; one out of the view at its edge.
            objmarks::Round round;
            const bool told = posebridge::Objectives(round, 30u * 60u * 1000u) && round.count > 0;
            if (!told && test == 5)
                round = MadeUpRound(cams);
            // (Said as they come up and every 5 s they stay: in play too, so a log tells what was drawn and where.)
            const bool sayMarks = say || (browShown && (!g_browSaidAt || now - g_browSaidAt >= 5000));
            if (sayMarks)
                g_browSaidAt = now;
            wristglance::V3 local[objmarks::kMost];
            objmarks::Spot spots[objmarks::kMost];
            for (int i = 0; i < round.count; ++i) {
                const float* at = round.item[i].pos;
                const float lifted[3] = {at[0], at[1] + objmarks::kLift, at[2]};
                local[i] = objmarks::ToHead(lifted, cams.headRows, cams.headEye);
            }
            objmarks::Spots(round, local, spots);
            int shown = 0, pinned = 0;
            char list[700] = "";
            size_t used = 0;
            const float shape = static_cast<float>(objmarks::kPicHeight) / objmarks::kPicWidth;
            for (int i = 0; i < round.count; ++i) {
                const objmarks::Objective& o = round.item[i];
                if (!spots[i].shown)
                    continue;
                const wristpanel::Quad quad = objmarks::MarkerQuad(head, spots[i], shape);
                const int metres = static_cast<int>(std::lround(objmarks::Distance(o.pos, cams.headEye)));
                ID3D11ShaderResourceView* pic = g_markers.For(e.ctx, i, o, round.myTeam, metres);
                if (!pic)
                    continue;
                if (spots[i].pinned) {
                    ++pinned;
                    PaintBoth(e, head, objmarks::ArrowQuad(head, spots[i], quad), g_markers.Arrow(), px, py, drawn, browLevel);
                }
                if (!PaintBoth(e, head, quad, pic, px, py, drawn, browLevel))
                    continue;
                ++shown;
                if (sayMarks && used + 80 < sizeof(list))
                    used += std::snprintf(list + used, sizeof(list) - used, "; %c %d m%s: left eye (%.0f,%.0f), right eye (%.0f,%.0f)", o.label, metres,
                                          !spots[i].pinned ? "" : spots[i].ax > 0.5f ? " at the right edge" : spots[i].ax < -0.5f ? " at the left edge" : " at the edge",
                                          0.5f * (px[0][0] + px[0][2]), 0.5f * (py[0][0] + py[0][2]), 0.5f * (px[1][0] + px[1][2]),
                                          0.5f * (py[1][0] + py[1][2]));
            }
            if (sayMarks)
                Log("Wrist: the objectives' markers: %d of %d drawn, %d of them at the view's edge (%s), the head camera at (%.0f, %.0f, %.0f) looking (%.2f, %.2f, %.2f), the game "
                    "camera's look (%.2f, %.2f, %.2f)%s",
                    shown, round.count, pinned, told ? "told by the client Lua" : test == 5 ? "made up: none told" : "none told", cams.headEye[0], cams.headEye[1],
                    cams.headEye[2], -cams.headRows[6], -cams.headRows[7], -cams.headRows[8], -cams.gameRows[6], -cams.gameRows[7], -cams.gameRows[8], list);
        }
    }
    Drop(map);
    Drop(e.rtv);
    Drop(e.ctx);
    Drop(device);
    Drop(back);
}

}  // namespace wristdraw
