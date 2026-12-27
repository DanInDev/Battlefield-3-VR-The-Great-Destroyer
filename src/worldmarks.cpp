// The rest of the HUD where it belongs, drawn (worldmarks.h says what; issue #100). Over the finished picture, no depth test: marks over people and hits
// show through what is in front of them, as BF3's own do; the points alone are hidden by the gun (SeenPast, worked out for each eye).

#include "worldmarks_draw.h"

#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

#include "ammo.h"
#include "config.h"
#include "glancefade.h"
#include "gunstatus.h"
#include "hands.h"
#include "log.h"
#include "objmarks.h"
#include "posebridge.h"
#include "recoilguns.h"
#include "skin.h"
#include "textpic.h"
#include "togetherpolicy.h"
#include "vrsettings_draw.h"
#include "worldmarks.h"
#include "wristpanel.h"

#pragma comment(lib, "gdi32.lib")

namespace worldmarks {
namespace {

constexpr int kScoreW = 256, kScoreH = 256;  // (twice as tall since #127: the sum and the column of lines under it)
constexpr int kTotalH = 88, kLineH = 36;     // (#127: the sum's strip, each line's)
constexpr int kPromptW = 512, kPromptH = 88;
constexpr unsigned char kWhite[3] = {245, 245, 245}, kGold[3] = {255, 205, 70};
constexpr uint64_t kPromptKept = 2500;  // ms: the Lua tells it again every second

std::mutex g_lock;  // all told below
Crowd g_crowd;
Hits g_hits;
Score g_score;
Notice g_notice;  // (the render thread's: DrawScore)
Prompt g_prompt;
uint64_t g_promptAt = 0;
float g_kitRoom[3] = {};  // (KitInRoom: the kit prompt's ground place in the tracking space, under g_lock)
uint64_t g_kitRoomAt = 0;
float g_handWorld[2][3] = {};  // (NoteFreeHands, under g_lock: #165)
bool g_handFree[2] = {};
uint64_t g_handWorldAt = 0;
bool g_doorAt[2] = {};  // (the Lua's last word: that hand is at the vehicle)
uint64_t g_doorSaidAt = 0;
bool g_peopleAny = false;
std::atomic<bool> g_downAny{false};  // a teammate down among those last told (Wanted reads it without the lock)
std::atomic<bool> g_brow{false};

// The render thread's.
struct Pic {
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    void Release() {
        if (view)
            view->Release();
        if (tex)
            tex->Release();
        view = nullptr, tex = nullptr;
    }
    bool Make(ID3D11Device* device, int w, int h, const unsigned char* rgba) {
        Release();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.Usage = D3D11_USAGE_DEFAULT;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA data{rgba, static_cast<UINT>(w) * 4, 0};
        return SUCCEEDED(device->CreateTexture2D(&d, rgba ? &data : nullptr, &tex)) && SUCCEEDED(device->CreateShaderResourceView(tex, nullptr, &view));
    }
};
ID3D11Device* g_madeOn = nullptr;  // (compared only)
bool g_made = false;
wristpanel::Painter g_painter;
Pic g_person[4], g_hit[2], g_scorePic[2], g_promptPic;
std::vector<unsigned char> g_scoreRgba, g_masked;
// (#127: each text of the column drawn once into a strip of its own, the column composed from the strips each frame it moves)
struct Strip {
    std::string key;
    int h = 0;
    std::vector<unsigned char> rgba;
};
std::vector<Strip> g_strips;
std::string g_scoreSays, g_promptSays;
glancefade::Fade g_promptFade(0.15f, 0.20f);
Prompt g_promptShown;
uint64_t g_saidScore = 0, g_saidHit[Hits::kMost] = {}, g_saidPrompt = 0, g_saidPeople = 0;

bool Make(ID3D11Device* device) {
    if (device == g_madeOn)
        return g_made;
    g_madeOn = device;
    g_scoreSays.clear(), g_promptSays.clear();
    unsigned char rgba[kMark * kMark * 4];
    g_made = g_painter.Init(device);
    const unsigned char* people[3] = {kSquadInk, kTeamInk, kEnemyInk};
    for (int i = 0; i < 3; ++i) {
        PersonPicture(people[i], rgba);
        g_made = g_made && g_person[i].Make(device, kMark, kMark, rgba);
    }
    RevivePicture(kReviveInk, rgba);
    g_made = g_made && g_person[3].Make(device, kMark, kMark, rgba);
    for (int i = 0; i < 2; ++i) {
        HitPicture(i ? kKillInk : kHitInk, rgba);
        g_made = g_made && g_hit[i].Make(device, kMark, kMark, rgba) && g_scorePic[i].Make(device, kScoreW, kScoreH, nullptr);
    }
    g_made = g_made && g_promptPic.Make(device, kPromptW, kPromptH, nullptr);
    if (!g_made)
        Log("World marks: their pictures couldn't be made: none drawn");
    return g_made;
}

bool Paint(const Frame& f, int eye, const wristpanel::Quad& quad, ID3D11ShaderResourceView* view, float level, float (&middle)[2]) {
    float corners[4][4];
    if (!wristview::Corners(f.head, f.eye[eye], quad.corners, corners))
        return false;
    middle[0] = middle[1] = 0.0f;
    for (int k = 0; k < 4; k += 2) {
        float x = 0.0f, y = 0.0f;
        wristview::ToPixel({corners[k][0], corners[k][1], corners[k][2], corners[k][3]}, f.half, f.height, x, y);
        middle[0] += 0.5f * x, middle[1] += 0.5f * y;
    }
    const D3D11_VIEWPORT vp{eye * f.half, 0.0f, f.half, f.height, 0.0f, 1.0f};
    return g_painter.Draw(f.ctx, f.target, vp, corners, view, false, nullptr, level);
}
bool PaintBoth(const Frame& f, const wristpanel::Quad& quad, ID3D11ShaderResourceView* view, float level, float (&at)[2][2]) {
    const bool left = Paint(f, 0, quad, view, level, at[0]), right = Paint(f, 1, quad, view, level, at[1]);
    return left || right;
}

V3 InHead(const Frame& f, const float (&world)[3]) { return objmarks::ToHead(world, f.cams->headRows, f.cams->headEye); }

// A defibrillator in the kit (the Lua's slots: "Weapons/Gadgets/Defibrillator/Defibrillator"): the teammates down are marked without the brow.
bool Medic() {
    gunslots::Slots slots;
    if (!posebridge::GunSlots(slots))
        return false;
    for (const auto& name : slots.name)
        if (std::strstr(name, "Defibrillator"))
            return true;
    return false;
}

void DrawPeople(const Frame& f) {
    Crowd::Shown shown[kMostPeople];
    int n = 0;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        n = g_crowd.Now(f.now, f.seconds, shown);
    }
    // The teammates down who can be revived: for a medic, always (the owner, 2026-12-22: "draw the defib icon on friendlies that can be revived,
    // if you are a medic"); for anyone else nothing.
    const bool medic = Medic();
    int down = 0, downDrawn = 0;
    for (int i = 0; i < n; ++i) {
        if (shown[i].kind != 'D')
            continue;
        ++down;
        if (!medic)
            continue;
        const float over[3] = {shown[i].pos[0], shown[i].pos[1] + 1.0f, shown[i].pos[2]};
        wristpanel::Quad quad;
        float at[2][2] = {};
        if (QuadAt(f.head, InHead(f, over), PersonDegrees(objmarks::Distance(over, f.cams->headEye)) * 1.4f, 1.0f, 1.0f, quad) &&
            PaintBoth(f, quad, g_person[3].view, shown[i].level, at))
            ++downDrawn;
    }
    static uint64_t s_saidDown = 0;
    if (down && f.now - s_saidDown >= 5000) {
        s_saidDown = f.now;
        if (medic)
            Log("World marks: %d teammates down who can be revived, a medic: %d of their marks in view", down, downDrawn);
        else
            Log("World marks: %d teammates down who can be revived, not marked (no defibrillator in the kit)", down);
    }
    if (f.brow <= 0.0f)
        return;
    int drawn[3] = {};
    float at[2][2] = {}, enemyAt[2] = {};
    for (int i = 0; i < n; ++i) {
        if (shown[i].kind == 'D')
            continue;
        const int which = shown[i].kind == 'S' ? 0 : shown[i].kind == 'T' ? 1 : 2;
        const float over[3] = {shown[i].pos[0], shown[i].pos[1] + kOverHead, shown[i].pos[2]};
        const V3 local = InHead(f, over);
        wristpanel::Quad quad;
        if (!QuadAt(f.head, local, PersonDegrees(objmarks::Distance(over, f.cams->headEye)), 1.0f, 1.0f, quad))
            continue;
        if (PaintBoth(f, quad, g_person[which].view, f.brow * shown[i].level, at)) {
            ++drawn[which];
            if (which == 2)
                enemyAt[0] = at[0][0], enemyAt[1] = at[0][1];
        }
    }
    if (f.now - g_saidPeople >= 5000 && f.brow >= 1.0f) {
        g_saidPeople = f.now;
        Log("World marks: at the brow %d of our squad, %d of our team, %d spotted enemies in view (of %d told)%s", drawn[0], drawn[1], drawn[2], n, "");
        if (drawn[2])
            Log("World marks: the last spotted enemy's mark in the left eye at (%.0f, %.0f)", enemyAt[0], enemyAt[1]);
    }
}

void DrawHits(const Frame& f) {
    struct Now {
        Hit hit;
        float level;
        int slot;
    } now[Hits::kMost];
    int n = 0;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        for (int i = 0; i < Hits::kMost; ++i) {
            const float level = g_hits.Level(i, f.now);
            if (level > 0.0f)
                now[n++] = {g_hits.At(i), level, i};
        }
    }
    for (int i = 0; i < n; ++i) {
        wristpanel::Quad quad;
        float at[2][2] = {};
        const bool drawn = QuadAt(f.head, InHead(f, now[i].hit.pos), now[i].hit.kill ? 2.4f : 1.9f, 1.0f, 0.5f, quad) &&
                           PaintBoth(f, quad, g_hit[now[i].hit.kill ? 1 : 0].view, now[i].level, at);
        // (A kill turns its last hit's mark red, often within the clock's same step: told apart by the kill, not by the time alone.)
        if (const uint64_t said = now[i].hit.at * 2 + (now[i].hit.kill ? 1 : 0); said != g_saidHit[now[i].slot]) {
            g_saidHit[now[i].slot] = said;
            Log("World marks: a %s at (%.1f, %.1f, %.1f), %.1f m: %s, left eye (%.0f, %.0f), right eye (%.0f, %.0f)", now[i].hit.kill ? "kill" : "hit", now[i].hit.pos[0],
                now[i].hit.pos[1], now[i].hit.pos[2], objmarks::Distance(now[i].hit.pos, f.cams->headEye), drawn ? "drawn" : "out of view", at[0][0], at[0][1],
                at[1][0], at[1][1]);
        }
    }
}

// The drawn gun's muzzle and the way from it to the stock, in the room, and the gun's length; false: no gun drawn in a hand.
bool Barrel(const Frame& f, V3& muzzle, V3& back, float& length) {
    float d[16], m[3], body[12];
    if (hands::FireHand() < 0 || !skin::GunDeltaWorld(d) || !skin::GameGunMuzzle(m) || !skin::GameGunBody(body))
        return false;
    const auto moved = [&](const float (&p)[3], float w, float (&out)[3]) {
        for (int r = 0; r < 3; ++r)
            out[r] = d[r * 4] * p[0] + d[r * 4 + 1] * p[1] + d[r * 4 + 2] * p[2] + d[r * 4 + 3] * w;
    };
    const float along[3] = {-body[2], -body[6], -body[10]}, root[3] = {body[3], body[7], body[11]};
    float at[3], way[3];
    moved(m, 1.0f, at);
    moved(along, 0.0f, way);
    const V3 local = InHead(f, at);
    const float tail[3] = {at[0] + way[0], at[1] + way[1], at[2] + way[2]};
    const V3 tailLocal = InHead(f, tail);
    muzzle = wristglance::TransformPoint(f.head, local);
    const V3 end = wristglance::TransformPoint(f.head, tailLocal);
    back = {end.x - muzzle.x, end.y - muzzle.y, end.z - muzzle.z};
    const float l = std::sqrt(back.x * back.x + back.y * back.y + back.z * back.z);
    length = objmarks::Distance(m, root);
    if (!(l > 0.5f) || !(l < 2.0f) || !(objmarks::Distance(at, f.cams->headEye) < 3.0f))  // (a gun let go of and lying about, or places not yet known)
        return false;
    back = {back.x / l, back.y / l, back.z / l};
    return true;
}

// A gun the hands don't fully know, as it comes into them (#107, gunstatus.h): told to the notice each frame (Wanted, before the marks are drawn or
// not). By the game's own slot in the hands (the gadgets' too, which find no row); a frame it isn't read changes nothing. Render thread.
std::atomic<bool> g_emptyAsked{false};  // (SayEmpty's: any thread)

void WatchGun(uint64_t now) {
    if (g_emptyAsked.exchange(false, std::memory_order_relaxed) && togetherpolicy::Current() == togetherpolicy::Mode::kTogether) {
        g_notice.Say("NO MAGAZINES", "the pouch is empty", now);
        static uint64_t s_said = 0;
        if (now - s_said >= 5000) {
            s_said = now;
            Log("World marks: \"NO MAGAZINES\" shown by the gun: a squeeze for one found no rounds left");
        }
    }
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether || !config::Get().togetherGunNotes)
        return;
    static int s_slot = -2;
    static const recoilguns::Row* s_row = nullptr;
    const int slot = ammo::GameSlot();
    const recoilguns::Row* row = slot >= 0 ? ammo::RowInSlot(slot) : nullptr;
    const gunstatus::Gun* g = row ? gunstatus::Find(row->name) : nullptr;
    if (slot != s_slot || row != s_row) {  // (said as it changes)
        s_slot = slot, s_row = row;
        Log("World marks: the game's slot in the hands %d, its gun %s%s%s%s", slot, row ? row->name : "(none the guns' table knows)", g ? ": \"" : "",
            g ? gunstatus::Limit(*g) : "", g ? "\"" : "");
    }
    if (slot >= 0)
        g_notice.Hands(g ? g->name : (row ? row->name : ""), g ? gunstatus::Limit(*g) : "", now);
}

// A text's strip (kScoreW wide, h tall), drawn once and kept (the last 16).
const Strip& StripOf(const std::string& text, int h, int top, int tall, int margin, const unsigned char* colour, textpic::Align align) {
    const std::string key = std::to_string(h) + (align == textpic::Align::kLeft ? "L" : "R") + text;
    for (const Strip& s : g_strips)
        if (s.key == key)
            return s;
    if (g_strips.size() >= 16)
        g_strips.erase(g_strips.begin());
    std::vector<unsigned char> mask;
    textpic::Draw(mask, kScoreW, h, text, margin, kScoreW - margin, top, tall, align);
    Strip s;
    s.key = key, s.h = h;
    s.rgba.assign(static_cast<size_t>(kScoreW) * h * 4, 0);
    textpic::Ink(mask, kScoreW, h, colour, 3, s.rgba);
    g_strips.push_back(std::move(s));
    return g_strips.back();
}

// A strip onto the score's picture at (dx, y), its alpha scaled (the picture's colours are as alpha scales them, as the masking below treats them).
void Blit(const Strip& s, int dx, int y, float alpha) {
    for (int sy = 0; sy < s.h; ++sy) {
        const int ty = y + sy;
        if (ty < 0 || ty >= kScoreH)
            continue;
        for (int x = 0; x < kScoreW; ++x) {
            const int tx = x + dx;
            const unsigned char* from = &s.rgba[(static_cast<size_t>(sy) * kScoreW + x) * 4];
            if (tx < 0 || tx >= kScoreW || !from[3])
                continue;
            unsigned char* to = &g_scoreRgba[(static_cast<size_t>(ty) * kScoreW + tx) * 4];
            for (int k = 0; k < 4; ++k)
                to[k] = std::max(to[k], static_cast<unsigned char>(from[k] * alpha + 0.5f));
        }
    }
}

// How long the points stay, the VR settings' (weapon.txt "pointssecs"): taken as each comes.
uint64_t ShowMs() { return static_cast<uint64_t>(vrsettings::Value("pointssecs", static_cast<int>(Score::kShow / 1000))) * 1000; }

void DrawScore(const Frame& f) {
    float level = 0.0f;
    std::string big, under;
    Score::Placed column[Score::kLines + 1];
    int lines = 0;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        level = g_score.Level(f.now), big = g_score.Big(), under = g_score.Small();
        lines = g_score.Column(f.now, column);
    }
    // A gun the hands don't fully know (#107, WatchGun): said here while no points are.
    bool notice = false;
    if (!(level > 0.0f && posebridge::PointsShown()) && g_notice.Level(f.now) > 0.0f)
        level = g_notice.Level(f.now), big = g_notice.Big(), under = g_notice.Small(), notice = true;
    if (level <= 0.0f || (!notice && !posebridge::PointsShown()))
        return;
    const int hand = hands::FireHand() == 0 ? 0 : 1;
    const std::string says = big + "/" + under + (hand ? "R" : "L") + (notice ? "N" : "");
    if (!notice) {
        // (#127) The sum on top in white, the column of lines under it in gold: the newest flying in from the side away from the barrel, the older
        // pushed down. Composed each frame from the strips (no text drawn but a new one's).
        g_scoreSays.clear();
        const textpic::Align align = hand ? textpic::Align::kLeft : textpic::Align::kRight;
        g_scoreRgba.assign(static_cast<size_t>(kScoreW) * kScoreH * 4, 0);
        if (!big.empty())
            Blit(StripOf(big, kTotalH, 6, 72, 8, kWhite, align), 0, 0, 1.0f);
        for (int i = 0; i < lines; ++i) {
            const Score::Placed& l = column[i];
            const int away = static_cast<int>((1.0f - l.fly) * 80.0f + 0.5f);
            Blit(StripOf(l.text, kLineH, 3, 30, 10, kGold, align), hand ? away : -away,
                 kTotalH + static_cast<int>(l.slot * kLineH + 0.5f), l.alpha);
        }
    } else if (says != g_scoreSays) {
        g_scoreSays = says;
        // Against the barrel's side: the text starts past what is tucked behind it.
        const textpic::Align align = hand ? textpic::Align::kLeft : textpic::Align::kRight;
        std::vector<unsigned char> top, bottom;
        // (a gun's notice smaller: its name and its words, "HAND RELOAD UNTRIED", fit the panel: worldmarkstest 4b)
        textpic::Draw(top, kScoreW, kScoreH, big, 8, kScoreW - 8, notice ? 20 : 6, notice ? kNoticeBig : 72, align);
        textpic::Draw(bottom, kScoreW, kScoreH, under, 10, kScoreW - 10, notice ? 84 : 80, notice ? kNoticeSmall : 36, align);
        g_scoreRgba.assign(static_cast<size_t>(kScoreW) * kScoreH * 4, 0);
        textpic::Ink(top, kScoreW, kScoreH, kWhite, 3, g_scoreRgba);
        textpic::Ink(bottom, kScoreW, kScoreH, kGold, 3, g_scoreRgba);
    }
    const float shape = static_cast<float>(kScoreH) / kScoreW;
    V3 muzzle, back;
    float length = 0.0f, at[2][2] = {};
    const bool gun = Barrel(f, muzzle, back, length);
    int hidden[2] = {};
    bool drawn[2] = {};
    // (No gun in hand, a grenade's or a vehicle's kill: low in the view, an arm's length off.)
    const wristpanel::Quad quad = gun ? ScoreQuad(muzzle, back, f.head.position, hand, length, shape) : wristpanel::AheadOfHead(f.head, {0.0f, -0.16f, -0.7f}, shape, kScoreWidth);
    for (int e = 0; e < 2; ++e) {
        const unsigned char* picture = g_scoreRgba.data();
        if (gun && !notice) {  // (a gun's notice is read, not glanced at: never tucked behind the gun, #107)
            // What this eye sees of it past the gun, on a grid of 4 pixels, smooth between.
            const V3 eye = wristglance::TransformPoint(f.head, {f.eye[e].offset, 0.0f, 0.0f});
            constexpr int kStep = 4, kW = kScoreW / kStep + 1, kH = kScoreH / kStep + 1;
            float seen[kH][kW];
            for (int y = 0; y < kH; ++y)
                for (int x = 0; x < kW; ++x) {
                    const float u = static_cast<float>(x) / (kW - 1) - 0.5f, v = 0.5f - static_cast<float>(y) / (kH - 1);
                    const V3 p{quad.centre.x + quad.right.x * quad.width * u + quad.up.x * quad.height * v,
                               quad.centre.y + quad.right.y * quad.width * u + quad.up.y * quad.height * v,
                               quad.centre.z + quad.right.z * quad.width * u + quad.up.z * quad.height * v};
                    seen[y][x] = SeenPast(eye, p, muzzle, back, length);
                    hidden[e] += seen[y][x] < 0.5f;
                }
            g_masked = g_scoreRgba;
            for (int y = 0; y < kScoreH; ++y)
                for (int x = 0; x < kScoreW; ++x) {
                    const int gx = x / kStep, gy = y / kStep;
                    const float fx = static_cast<float>(x % kStep) / kStep, fy = static_cast<float>(y % kStep) / kStep;
                    const float s = (seen[gy][gx] * (1 - fx) + seen[gy][gx + 1] * fx) * (1 - fy) + (seen[gy + 1][gx] * (1 - fx) + seen[gy + 1][gx + 1] * fx) * fy;
                    if (s < 1.0f)
                        for (int k = 0; k < 4; ++k) {
                            unsigned char& c = g_masked[(static_cast<size_t>(y) * kScoreW + x) * 4 + k];
                            c = static_cast<unsigned char>(c * s);
                        }
                }
            hidden[e] = hidden[e] * 100 / (kW * kH);
            picture = g_masked.data();
        }
        f.ctx->UpdateSubresource(g_scorePic[e].tex, 0, nullptr, picture, kScoreW * 4, 0);
        drawn[e] = Paint(f, e, quad, g_scorePic[e].view, level, at[e]);
    }
    if (f.now - g_saidScore >= 1000) {
        g_saidScore = f.now;
        Log("World marks: \"%s %s\" %s: left eye %s (%.0f, %.0f) %d%% behind the gun, right eye %s (%.0f, %.0f) %d%%", big.c_str(), under.c_str(),
            !gun ? "low in the view (no gun in a hand)" : hand ? "right of the barrel's end" : "left of the barrel's end", drawn[0] ? "drawn" : "not drawn", at[0][0], at[0][1],
            hidden[0], drawn[1] ? "drawn" : "not drawn", at[1][0], at[1][1], hidden[1]);
    }
}

void DrawPrompt(const Frame& f) {
    bool here = false;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        here = g_prompt.kind != 0 && f.now - g_promptAt < kPromptKept;
        if (here)
            g_promptShown = g_prompt;
    }
    const float level = g_promptFade.Step(here, f.seconds);
    if (level <= 0.0f || !g_promptShown.kind)
        return;
    const std::string button = Button(g_promptShown, config::Get().togetherYMenu), words = Words(g_promptShown);
    if (button + words != g_promptSays) {
        g_promptSays = button + words;
        // A dark card as wide as its words, the button's letter in a ring at its left.
        std::vector<unsigned char> text, letter;
        const int width = textpic::Draw(text, kPromptW, kPromptH, words, 0, kPromptW, 22, 44, textpic::Align::kLeft);
        const int whole = std::min(kPromptW - 4, width + 108), left = (kPromptW - whole) / 2;
        text.clear();
        textpic::Draw(text, kPromptW, kPromptH, words, left + 84, kPromptW, 22, 44, textpic::Align::kLeft);
        textpic::Draw(letter, kPromptW, kPromptH, button, left + 12, left + 72, 24, 42, textpic::Align::kMiddle);
        std::vector<unsigned char> rgba(static_cast<size_t>(kPromptW) * kPromptH * 4, 0);
        for (int y = 0; y < kPromptH; ++y)
            for (int x = left; x < left + whole; ++x) {
                const float r = 16.0f, px = x + 0.5f, py = y + 0.5f;
                const float cx = std::clamp(px, left + r, left + whole - r), cy = std::clamp(py, r, kPromptH - r);
                const float in = Unit(r - std::hypot(px - cx, py - cy) + 0.5f);
                const float ring = Unit(2.5f - std::fabs(std::hypot(px - (left + 42.0f), py - kPromptH * 0.5f) - 27.0f) + 0.5f);
                unsigned char* p = &rgba[(static_cast<size_t>(y) * kPromptW + x) * 4];
                const float card[4] = {14.0f, 17.0f, 21.0f, 175.0f};
                for (int k = 0; k < 4; ++k)
                    p[k] = static_cast<unsigned char>(card[k] * in * (1.0f - ring) + 245.0f * ring);
            }
        textpic::Ink(text, kPromptW, kPromptH, kWhite, 0, rgba);
        textpic::Ink(letter, kPromptW, kPromptH, kWhite, 0, rgba);
        f.ctx->UpdateSubresource(g_promptPic.tex, 0, nullptr, rgba.data(), kPromptW * 4, 0);
        g_saidPrompt = 0;
    }
    wristpanel::Quad quad;
    float at[2][2] = {};
    const bool drawn = QuadAt(f.head, InHead(f, g_promptShown.pos), 22.0f, static_cast<float>(kPromptH) / kPromptW, 0.35f, quad) &&
                       PaintBoth(f, quad, g_promptPic.view, level, at);
    if (here && (!g_saidPrompt || f.now - g_saidPrompt >= 5000)) {
        g_saidPrompt = f.now;
        Log("World marks: the prompt \"%s  %s\" at (%.1f, %.1f, %.1f), %.1f m: %s, left eye (%.0f, %.0f), right eye (%.0f, %.0f)", button.c_str(), words.c_str(),
            g_promptShown.pos[0], g_promptShown.pos[1], g_promptShown.pos[2], objmarks::Distance(g_promptShown.pos, f.cams->headEye), drawn ? "drawn" : "out of view",
            at[0][0], at[0][1], at[1][0], at[1][1]);
    }
}

void SayBad(const char* request) {
    static std::atomic<uint64_t> s_said{0};
    const uint64_t now = GetTickCount64();
    if (now - s_said.load() < 5000)
        return;
    s_said = now;
    Log("World marks: a line of the client Lua's couldn't be read: \"%.120s\"", Decoded(request + 4).c_str());
}

}  // namespace

bool Answer(const char* request, int& status, std::string& body) {
    const bool people = std::strncmp(request, "GET /people/", 12) == 0;
    if (!people && std::strncmp(request, "GET /mark/", 10) != 0)
        return false;
    const uint64_t now = GetTickCount64();
    bool ok = false;
    if (people) {
        People told;
        ok = ParsePeople(request + 12, told);
        std::lock_guard<std::mutex> hold(g_lock);
        if (ok)
            g_crowd.Tell(told, now), g_peopleAny = told.count > 0,
            g_downAny = std::any_of(told.item, told.item + told.count, [](const Person& p) { return p.kind == 'D'; });
        body = g_brow.load() ? "brow" : "calm";
    } else {
        const char* what = request + 10;
        float pos[3];
        char word = 0;
        std::lock_guard<std::mutex> hold(g_lock);
        if (std::strncmp(what, "hit/", 4) == 0) {
            ok = ParsePoint(what + 4, pos);
            if (ok && vrsettings::On("panelhits"))
                g_hits.Add(pos, false, now);
        } else if (std::strncmp(what, "kill/", 5) == 0) {
            ok = ParsePoint(what + 5, pos, &word);
            if (ok)
                g_score.SetShow(ShowMs()), g_score.Kill(word == 'h', now);
            if (ok && vrsettings::On("panelhits"))
                g_hits.Add(pos, true, now);
        } else if (std::strncmp(what, "points/", 7) == 0) {
            int points = 0, stat = -1;
            ok = std::sscanf(Decoded(what + 7).c_str(), "%d_%d", &points, &stat) >= 1;
            if (ok)
                g_score.SetShow(ShowMs()), g_score.Add(points, now, stat);
        } else if (std::strncmp(what, "prompt/", 7) == 0) {
            Prompt p;
            ok = ParsePrompt(what + 7, p);
            if (ok)
                g_prompt = p, g_promptAt = now;
        } else if (std::strncmp(what, "door/", 5) == 0 && (what[5] == '0' || what[5] == '1') && (what[6] == '0' || what[6] == '1')) {
            // (#165: "10": the left hand at the vehicle. Answered with where the free hands are, each "x,y,z" or "-", for the next.)
            g_doorAt[0] = what[5] == '1', g_doorAt[1] = what[6] == '1', g_doorSaidAt = now;
            body = "door";
            for (int h = 0; h < 2; ++h) {
                char place[64] = " -";
                if (g_handFree[h] && now - g_handWorldAt < 250)
                    std::snprintf(place, sizeof(place), " %.3f,%.3f,%.3f", g_handWorld[h][0], g_handWorld[h][1], g_handWorld[h][2]);
                body += place;
            }
            status = 200;
            return true;
        }
        body = ok ? "mark" : "bad";
    }
    if (!ok)
        SayBad(request);
    status = ok ? 200 : 400;
    return true;
}

void NoteBrow(bool shown) { g_brow = shown; }

void SayEmpty() { g_emptyAsked.store(true, std::memory_order_relaxed); }

void NoteKitPlace(const wristglance::Pose& head, const views::BuiltCameras& cams) {
    const uint64_t now = GetTickCount64();
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_prompt.kind != 'K' || now - g_promptAt >= kPromptKept)
        return;
    // (#23: the kit's place on the ground, the prompt 0.45 m above it, into the head's axes by the frame's cameras, then into the controllers' space.)
    const float ground[3] = {g_prompt.pos[0], g_prompt.pos[1] - 0.45f, g_prompt.pos[2]};
    const V3 room = wristglance::TransformPoint(head, objmarks::ToHead(ground, cams.headRows, cams.headEye));
    g_kitRoom[0] = room.x, g_kitRoom[1] = room.y, g_kitRoom[2] = room.z;
    g_kitRoomAt = now;
}

void NoteFreeHands(const wristglance::Pose& head, const views::BuiltCameras& cams, const V3 (&hands)[2], const bool (&free)[2]) {
    const uint64_t now = GetTickCount64();
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_prompt.kind != 'V' || now - g_promptAt >= kPromptKept)
        return;
    // (NoteKitPlace's way back: from the controllers' space into the head's axes, then out along the frame's cameras' rows.)
    wristglance::Q4 back = head.orientation;
    back.x = -back.x, back.y = -back.y, back.z = -back.z;
    for (int h = 0; h < 2; ++h) {
        g_handFree[h] = free[h];
        const V3 l = wristglance::Rotate(back, {hands[h].x - head.position.x, hands[h].y - head.position.y, hands[h].z - head.position.z});
        for (int i = 0; i < 3; ++i)
            g_handWorld[h][i] = cams.headEye[i] + l.x * cams.headRows[i] + l.y * cams.headRows[3 + i] + l.z * cams.headRows[6 + i];
    }
    g_handWorldAt = now;
}

bool VehicleAtHand(bool (&at)[2]) {
    const uint64_t now = GetTickCount64();
    std::lock_guard<std::mutex> hold(g_lock);
    at[0] = g_doorAt[0], at[1] = g_doorAt[1];
    return g_prompt.kind == 'V' && now - g_promptAt < kPromptKept && now - g_doorSaidAt < 400;
}

bool KitInRoom(float (&out)[3]) {
    const uint64_t now = GetTickCount64();
    std::lock_guard<std::mutex> hold(g_lock);
    if (!g_kitRoomAt || now - g_kitRoomAt > 250)
        return false;
    out[0] = g_kitRoom[0], out[1] = g_kitRoom[1], out[2] = g_kitRoom[2];
    return true;
}

bool Wanted(float brow) {
    const uint64_t now = GetTickCount64();
    WatchGun(now);
    if (g_notice.Level(now) > 0.0f)
        return true;
    const bool medic = g_downAny && Medic();
    std::lock_guard<std::mutex> hold(g_lock);
    return medic || (brow > 0.0f && g_peopleAny) || g_hits.Any() || g_score.Level(now) > 0.0f || (g_prompt.kind && now - g_promptAt < kPromptKept) || g_promptFade.Level() > 0.0f;
}

void Draw(const Frame& f) {
    if (!f.cams || !f.ctx || !f.target || !Make(f.device))
        return;
    DrawPrompt(f);
    DrawPeople(f);
    DrawHits(f);
    DrawScore(f);
}

}  // namespace worldmarks
