// The magnified scopes made easy (src/scopeease.h, weapon.txt "scopeease", on without a line), with a pure model of a man holding one to his eye. Prints
// PASS or FAIL for each check and exits with how many failed.
//   W   the word
//   A   the picture in the glass: the cross in its middle and lit with the eye 5 to 30 cm behind it and up to 4 cm off its line, for each magnified sight,
//       either eye; black beside and before it, a soft edge between; and how often it was in the glass before
//   S   the lens's own shader (gunshaders.h kScopeZoom, on the software card) gives what Look gives, the eye anywhere behind it; without the ease, the old
//       slope, to the bit whether the constants hold the new line or not
//   P   the scope's own picture turned on and wide enough: each sight on the Steam Frame's, a Quest's and an Index's pixels, through tremble and swings; and
//       never by a gun carried or fired from the hip that the old rules had it off for
//   B   the scope to the eye: never nearer than 9 cm by itself, 11 cm at the most, no jump, its line where it was, both eyes; how much wider the glass is;
//       two eyes about as near the line; the other eye's glass dark
//   T   the tremble: 1 mm and 0.1 degree at 8 a second (and 6 to 12), 72, 90 and 120 pictures a second: the cross seen in 95 pictures of 100, 8 shots of
//       10 on half a metre at 200 m, the round's drop counted; a swing of 20 degrees in 0.4 s on the target within 0.1 s after it, and so a move of 0.2 to 2
//       degrees in every stance; nothing done with no eye at a scope
//   D   the shot: the middle of the glass is the bullets' line for an eye anywhere, leant by the round's own drop: where it lands, at every distance
//   E   floor, walls and men: a gun moved bodily keeps its cross lit and its line, up to 2 cm the sight stays with the eye and past that the glass doesn't
//       shrink away; an eye at the scope is the solid world's "at its sights"; a gun pushed back to the face by a comrade or a wall is no eye at the scope
//   R   the source: the hooks where they belong
#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../src/bulletspeed.h"
#include "../src/gunshaders.h"
#include "../src/scopeease.h"
#include "../src/scopegov.h"
#include "../src/snipezoom.h"
#include "../src/solid.h"

namespace e = scopeease;
using steer::Quat;

namespace {
int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool ok, const char* how, ...) {
    char text[700];
    va_list args;
    va_start(args, how);
    std::vsnprintf(text, sizeof(text), how, args);
    va_end(args);
    std::printf("%s %-3s %s: %s\n", ok ? "PASS" : "FAIL", id, what, text);
    ++g_counted;
    g_failed += ok ? 0 : 1;
}

// Every magnified sight of the game, as skin.cpp's kHeldSights has it (R1 reads them there), and the M416's ACOG.
struct Scope {
    const char* name;
    float radius, power;
};
constexpr Scope kScopes[] = {{"PSO-1", 0.014f, 3.44f}, {"PKS-07", 0.014f, 6.0f}, {"PK-A", 0.016f, 2.95f}, {"PK-AS", 0.0135f, 1.82f}, {"rifle scope (8x)", 0.019f, 6.84f},
                             {"ACOG", 0.0122f, 3.44f}, {"ballistic (12x)", 0.0175f, 10.28f}, {"M145", 0.0137f, 2.95f}, {"M40A5's night scope", 0.0124f, 8.51f}, {"IRNV", 0.0124f, 1.43f}};
// The picture's pixels for a slope of one, straight ahead: the Steam Frame's as logged in play, a Quest 3's and an Index's at their own full size.
struct Headset {
    const char* name;
    float focal;
};
constexpr Headset kHeadsets[] = {{"Steam Frame", 1315.0f}, {"Quest", 960.0f}, {"Index", 750.0f}};

float Radians(float degrees) { return degrees * steer::kDegree; }
Quat Turn(float yaw, float pitch, float roll) {
    const auto about = [](int axis, float a) {
        Quat q;
        (axis == 0 ? q.x : axis == 1 ? q.y : q.z) = std::sin(a * 0.5f);
        q.w = std::cos(a * 0.5f);
        return q;
    };
    return steer::Normalized(steer::Mul(about(1, yaw), steer::Mul(about(0, pitch), about(2, roll))));
}
// The gun's z turned by q: where it points, as slopes off the room's z.
void Points(const Quat& q, float at[2]) {
    const float x = 2.0f * (q.x * q.z + q.w * q.y), y = 2.0f * (q.y * q.z - q.w * q.x), z = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
    at[0] = x / z, at[1] = y / z;
}

void Words() {
    const auto say = [](const char* s, std::string* left = nullptr) {
        std::vector<char> text(s, s + std::strlen(s) + 1);
        const bool on = e::WordIn(text.data());
        if (left)
            *left = text.data();
        return on;
    };
    std::string left, other;
    const bool words = e::WordIn(nullptr) && say("") && say("recoil 1\n") && !say("scopeease 0\r\n", &left) && say("scopeease 1\n") && say("scopeease\n") && say("scopeease 0\nscopeease 1") &&
                       say("scopeease 2\n") && !say("standin 0\r\n  scopeease 0 (as before)\r\nrecoil 1\r\n", &other) && say("standin 0 (scopeease 0 was tried)\n") && say("noscopeease 0\n");
    char two[] = "scopeease 2\r\n", one[] = "scopeease\r\n", zero[] = "scopeease 0";
    bool drop[4] = {false, true, false, false};
    e::WordIn(nullptr, &drop[0]), e::WordIn(two, &drop[1]), e::WordIn(one, &drop[2]), e::WordIn(zero, &drop[3]);
    const bool taken = drop[0] && !drop[1] && drop[2] && drop[3] && left == "           \r\n" && other.find("scopeease") == std::string::npos && other.find("standin 0\r\n") == 0 && other.find("recoil 1\r\n") != std::string::npos;
    Report("W1", "on with no line or no file, off with a 0, without the round's drop with a 2, only at a line's start, its line alone taken out", words && taken, "words %d, taken %d", words, taken);
}

void Picture() {
    std::mt19937 random(46);
    std::uniform_real_distribution<float> one(0.0f, 1.0f);
    int seen = 0, before = 0, all = 0;
    float dimmest = 1.0f, furthest = 0.0f;
    for (const Scope& s : kScopes)
        for (int i = 0; i < 4000; ++i) {
            const float turn = one(random) * 6.2831853f, off = 0.04f * std::sqrt(one(random)), behind = 0.05f + 0.25f * one(random);
            const float raw[3] = {off * std::cos(turn), off * std::sin(turn), -behind};
            // As it's drawn: slid to the eye.
            const float slide = e::Slide(raw, e::AtScope(raw)), eye[3] = {raw[0], raw[1], raw[2] + slide}, middle[2] = {};
            const e::Seen look = e::Look(eye, middle, s.radius, s.power);
            seen += look.light > 0.9f && look.slope[0] == 0.0f && look.slope[1] == 0.0f;
            dimmest = std::fmin(dimmest, look.light);
            furthest = std::fmax(furthest, off / behind);
            before += off < s.radius;  // (then the cross stood where the eye's way is square to the glass)
            ++all;
        }
    Report("A1", "the cross in the middle of the glass and lit, the eye 5 to 30 cm behind it and up to 4 cm off its line, every magnified sight", seen == all && before < all / 4,
           "%d of %d (%.2f of its light at the least); in the glass at all before: %d", seen, all, dimmest, before);

    bool dark = true, soft = true, same = true;
    float most = 0.0f;
    for (const Scope& s : kScopes) {
        const float at[2] = {}, front[3] = {0.0f, 0.0f, 0.05f}, beside[3] = {0.12f, 0.0f, -0.09f}, in[3] = {0.0f, 0.0f, 0.0f};
        dark = dark && e::Look(front, at, s.radius, s.power).light == 0.0f && e::Look(beside, at, s.radius, s.power).light == 0.0f && e::Look(in, at, s.radius, s.power).light == 0.0f;
        float last = 1.0f;
        for (float x = 0.0f; x <= 0.13f; x += 0.0005f) {
            const float eye[3] = {x, 0.0f, -0.09f}, other[3] = {-x, 0.0f, -0.09f}, edge[2] = {s.radius * 0.7f, 0.0f}, mirrored[2] = {-s.radius * 0.7f, 0.0f};
            const e::Seen a = e::Look(eye, at, s.radius, s.power), right = e::Look(eye, edge, s.radius, s.power), left = e::Look(other, mirrored, s.radius, s.power);
            most = std::fmax(most, std::fabs(a.light - last));
            soft = soft && a.light <= last + 1e-6f && right.light <= a.light + 1e-6f;
            same = same && right.light == left.light && right.slope[0] == -left.slope[0];
            last = a.light;
        }
        soft = soft && last == 0.0f;
    }
    Report("A2", "black before the glass and well beside it, a soft edge between, the far side of the glass first, either eye alike", dark && soft && same && most < 0.05f,
           "dark %d, soft %d (%.3f of the light for half a millimetre at the most), alike %d", dark, soft, most, same);
}

// ---- The shader ----
struct Constants {
    float vp[16], inverseVp[16], x[4], y[4], z[4], eye[4], middle[4], view[4], size[4], marksAt[4], sharpen[4], second[12], ease[4];
};
template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* c = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader *own = nullptr, *plain = nullptr;
    ID3D11Buffer *whole = nullptr, *shorter = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11ShaderResourceView* picture = nullptr;
    static constexpr int kSide = 512;
    bool Open() {
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &c)))
            return false;
        const char* const all = "float4 VS(uint id : SV_VertexID) : SV_Position { return float4(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0, 0.0, 1.0); }";
        ID3DBlob *v = nullptr, *a = nullptr, *b = nullptr;
        D3DCompile(all, std::strlen(all), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &v, nullptr);
        D3DCompile(gunshaders::kScopeZoom, std::strlen(gunshaders::kScopeZoom), nullptr, gunshaders::kOwnPicture, nullptr, "PS", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &a, nullptr);
        D3DCompile(gunshaders::kScopeZoom, std::strlen(gunshaders::kScopeZoom), nullptr, nullptr, nullptr, "PS", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, nullptr);
        if (!v || !a || !b)
            return false;
        std::vector<float> texels(kSide * kSide * 4);
        for (int y = 0; y < kSide; ++y)
            for (int x = 0; x < kSide; ++x) {
                float* t = &texels[(y * kSide + x) * 4];
                t[0] = (x + 0.5f) / kSide, t[1] = (y + 0.5f) / kSide, t[2] = 1.0f, t[3] = 1.0f;
            }
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = kSide, d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_R32G32B32A32_FLOAT, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA first{texels.data(), kSide * 16, 0};
        ID3D11Texture2D* t = nullptr;
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        const D3D11_BUFFER_DESC big{sizeof(Constants), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0}, small1{sizeof(Constants) - 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        return SUCCEEDED(device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs)) &&
               SUCCEEDED(device->CreatePixelShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &own)) &&
               SUCCEEDED(device->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &plain)) && SUCCEEDED(device->CreateTexture2D(&d, &first, &t)) &&
               SUCCEEDED(device->CreateShaderResourceView(t, nullptr, &picture)) && SUCCEEDED(device->CreateSamplerState(&sd, &sampler)) &&
               SUCCEEDED(device->CreateBuffer(&big, nullptr, &whole)) && SUCCEEDED(device->CreateBuffer(&small1, nullptr, &shorter));
    }
    std::vector<float> Draw(const Constants& k, bool withEase, int side, ID3D11PixelShader* ps) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = side, d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_R32G32B32A32_FLOAT, d.BindFlags = D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D *target = nullptr, *read = nullptr;
        ID3D11RenderTargetView* rtv = nullptr;
        device->CreateTexture2D(&d, nullptr, &target);
        device->CreateRenderTargetView(target, nullptr, &rtv);
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&d, nullptr, &read);
        ID3D11Buffer* const cb = withEase ? whole : shorter;
        c->UpdateSubresource(cb, 0, nullptr, &k, 0, 0);
        const D3D11_VIEWPORT vp{0, 0, static_cast<float>(side), static_cast<float>(side), 0, 1};
        c->OMSetRenderTargets(1, &rtv, nullptr);
        c->RSSetViewports(1, &vp);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(vs, nullptr, 0);
        c->PSSetShader(ps, nullptr, 0);
        c->PSSetShaderResources(0, 1, &picture);
        ID3D11SamplerState* both[2] = {sampler, sampler};
        c->PSSetSamplers(0, 2, both);
        c->PSSetConstantBuffers(0, 1, &cb);
        c->Draw(3, 0);
        c->CopyResource(read, target);
        std::vector<float> out(side * side * 4);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c->Map(read, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < side; ++y)
                std::memcpy(&out[y * side * 4], static_cast<const char*>(m.pData) + y * m.RowPitch, side * 16);
            c->Unmap(read, 0);
        }
        Drop(rtv), Drop(target), Drop(read);
        return out;
    }
};
// The lens straight along the arms' z, its middle at the origin; the eye looks along that z with 90 degrees. Its own picture half a slope wide (its power left in).
Constants Lens(const float eye[3], float radius, float power, bool eased) {
    Constants k{};
    float vp[16] = {1, 0, 0, -eye[0], 0, 1, 0, -eye[1], 0, 0, 1, -eye[2] - 0.01f, 0, 0, 1, -eye[2]};
    // (its inverse: x = X + ex W, y likewise, z = W + ez; W from the last two rows)
    float inverse[16] = {1, 0, 0, eye[0], 0, 1, 0, eye[1], 0, 0, 0, 0, 0, 0, 0, 0};
    // clip (X, Y, Z = w - 0.01, W = w): a point's own w is (W - Z) / 0.01.
    inverse[2] = -eye[0] / 0.01f, inverse[3] = eye[0] / 0.01f, inverse[6] = -eye[1] / 0.01f, inverse[7] = eye[1] / 0.01f;
    inverse[10] = -eye[2] / 0.01f, inverse[11] = 1.0f + eye[2] / 0.01f, inverse[14] = -1.0f / 0.01f, inverse[15] = 1.0f / 0.01f;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            k.vp[i * 4 + j] = vp[j * 4 + i], k.inverseVp[i * 4 + j] = inverse[j * 4 + i];
    k.x[0] = k.y[1] = k.z[2] = 1.0f;
    std::memcpy(k.eye, eye, 12);
    k.eye[3] = power, k.middle[3] = radius;
    const float cot = power / 0.5f;
    k.second[0] = cot, k.second[5] = cot, k.second[10] = 1.0f;
    k.size[0] = k.size[1] = Card::kSide, k.size[3] = 1.0f;
    if (eased)
        k.ease[0] = 1.0f, k.ease[1] = e::kOpen, k.ease[2] = e::kShut, k.ease[3] = e::kRim;
    return k;
}
void Shader() {
    Card card;
    if (!card.Open()) {
        Report("S1", "the lens's shader on the software card", false, "it wouldn't open");
        return;
    }
    constexpr int kSide = 256;
    const float eyes[][3] = {{0, 0, -0.09f}, {0.03f, 0.02f, -0.09f}, {-0.04f, 0.0f, -0.09f}, {0.0f, -0.075f, -0.09f}, {0.02f, 0.05f, -0.2f}, {0.09f, 0.0f, -0.09f}, {0.0f, 0.13f, -0.09f}};
    float worst = 0.0f, worstLight = 0.0f;
    int checked = 0, same = 0, draws = 0, crossed = 0;
    for (const auto& eye : eyes) {
        const Scope& s = kScopes[8];
        Constants k = Lens(eye, s.radius, s.power, true);
        // The view zoomed onto the glass: the part of the picture it stands in (the viewport given to the shader bigger than the target).
        const float d = -eye[2], u = (-eye[0] / d * 0.5f + 0.5f), v = (0.5f + eye[1] / d * 0.5f), zoom = 0.5f / (s.radius / d);
        k.view[2] = k.view[3] = kSide * zoom;
        k.view[0] = kSide * 0.5f - u * k.view[2], k.view[1] = kSide * 0.5f - v * k.view[3];
        k.view[0] = std::floor(k.view[0]), k.view[1] = std::floor(k.view[1]);
        const std::vector<float> out = card.Draw(k, true, kSide, card.own);
        for (int y = 2; y < kSide; y += 5)
            for (int x = 2; x < kSide; x += 5) {
                const float sx = ((x + 0.5f - k.view[0]) / k.view[2] * 2.0f - 1.0f), sy = (1.0f - (y + 0.5f - k.view[1]) / k.view[3] * 2.0f);
                const float at[2] = {eye[0] + sx * d, eye[1] + sy * d};
                const float r = std::hypot(at[0], at[1]);
                if (r > s.radius * 0.8f)
                    continue;
                const e::Seen want = e::Look(eye, at, s.radius, s.power);
                const float field = 1.0f - e::Smooth(0.30f, 0.38f, std::hypot(want.slope[0], want.slope[1]) * s.power);
                const float* got = &out[(y * kSide + x) * 4];
                worstLight = std::fmax(worstLight, std::fabs(got[2] - want.light * field));
                if (want.light * field > 0.05f) {
                    const float gu = got[0] / got[2], gv = got[1] / got[2];
                    worst = std::fmax(worst, std::fmax(std::fabs((gu - 0.5f) * 2.0f * 0.5f / s.power - want.slope[0]), std::fabs((0.5f - gv) * 2.0f * 0.5f / s.power - want.slope[1])));
                }
                ++checked;
            }
        // Without the ease: the same whether its line of constants is there (0) or not at all, and no light where the eye's off the line.
        for (ID3D11PixelShader* ps : {card.own, card.plain}) {
            Constants old = k;
            std::memset(old.ease, 0, sizeof(old.ease));
            const std::vector<float> a = card.Draw(old, true, kSide, ps), b = card.Draw(old, false, kSide, ps);
            same += !std::memcmp(a.data(), b.data(), a.size() * 4);
            ++draws;
            if (ps == card.own) {
                const float* mid = &a[(kSide / 2 * kSide + kSide / 2) * 4];
                crossed += mid[2] > 0.5f && std::fabs(mid[0] / mid[2] - 0.5f) < 0.02f && std::fabs(mid[1] / mid[2] - 0.5f) < 0.02f;
            }
        }
    }
    Report("S1", "the lens's shader shows at each point of the glass what Look gives, the eye anywhere", checked > 2000 && worst < 0.0004f && worstLight < 0.01f,
           "%d points: %.6f of a slope off at the most, its light %.4f", checked, worst, worstLight);
    // An eye that isn't the one that looks: its glass dark, half of it half as much.
    Constants k = Lens(eyes[1], kScopes[8].radius, kScopes[8].power, true);
    const float u = -eyes[1][0] / 0.09f * 0.5f + 0.5f, v = 0.5f + eyes[1][1] / 0.09f * 0.5f, across = kSide * 0.5f / (kScopes[8].radius / 0.09f);
    k.view[0] = std::floor(kSide * 0.5f - u * across), k.view[1] = std::floor(kSide * 0.5f - v * across), k.view[2] = k.view[3] = across;
    float lit[3];
    for (int i = 0; i < 3; ++i) {
        k.ease[0] = 1.0f + 0.5f * i;
        lit[i] = card.Draw(k, true, kSide, card.own)[(kSide / 2 * kSide + kSide / 2) * 4 + 2];
    }
    Report("S3", "the glass of the eye that doesn't look dark", lit[0] > 0.9f && std::fabs(lit[1] - 0.5f * lit[0]) < 0.01f && lit[2] == 0.0f, "its light %.2f, half dark %.2f, dark %.2f", lit[0], lit[1], lit[2]);
    Report("S2", "with the ease's constants 0 or not there the shader's as it was", same == draws && crossed == 1, "%d of %d draws alike to the bit; the line in the glass's middle for %d of 7 eyes", same, draws, crossed);
}

void Pictures() {
    bool on = true, kept = true, thin = true;
    float least = 1e9f;
    int turnsOn = 0, all = 0;
    for (const Headset& h : kHeadsets)
        for (const Scope& s : kScopes)
            for (float behind = 0.05f; behind <= 0.301f; behind += 0.01f)
                for (float off = 0.0f; off <= 0.0401f; off += 0.01f) {
                    const float raw[3] = {off, 0.0f, -behind}, slide = e::Slide(raw, e::AtScope(raw)), d = behind - slide;
                    const float radius = s.radius / d * h.focal, far1 = off / d * h.focal;
                    least = std::fmin(least, radius);
                    scopegov::View st;
                    scopegov::Seen seen;
                    seen.power = s.power, seen.focal = h.focal, seen.back = -d, seen.magnified = s.power <= 1.5f, seen.ageMs = 0;
                    const float drawn[3] = {off, 0.0f, -d}, looks = e::AtScope(drawn);
                    bool turned = false;
                    for (int i = 0; i < 200; ++i) {
                        const bool eased = e::Looked(looks, st.on);
                        seen.radius = eased ? e::Big(radius) : radius, seen.off = eased ? e::Off(far1) : far1;
                        const scopegov::Turned t = scopegov::StepView(st, seen, 1000 + i * 14ull);
                        turned = turned || t == scopegov::Turned::kOn || t == scopegov::Turned::kOnPastCap;
                        kept = kept && !(turned && t == scopegov::Turned::kOff);
                    }
                    turnsOn += turned;
                    ++all;
                }
    on = turnsOn == all;
    Report("P1", "each magnified sight's own picture comes on and stays on, the eye 5 to 30 cm behind it and up to 4 cm off, on the Steam Frame, a Quest and an Index", on && kept,
           "%d of %d; the glass %.0f pixels in radius at the least", turnsOn, all, least);
    // A gun carried before him, or fired from the hip: only where the old rules had it on too.
    int carried = 0, more = 0, was = 0, wider = 0;
    for (const Headset& h : kHeadsets)
        for (const Scope& s : kScopes)
            for (float ahead = 0.10f; ahead <= 0.601f; ahead += 0.02f)
                for (float aside = 0.12f; aside <= 0.45f; aside += 0.02f) {
                    const float raw[3] = {0.0f, aside, -ahead}, looks = e::AtScope(raw), radius = s.radius / ahead * h.focal, far1 = aside / ahead * h.focal;
                    const auto on = [&](int rule) {
                        scopegov::View st;
                        scopegov::Seen seen;
                        seen.power = s.power, seen.focal = h.focal, seen.back = -ahead, seen.magnified = s.power <= 1.5f, seen.ageMs = 0;
                        for (int i = 0; i < 100; ++i) {
                            const bool eased = rule == 2 || (rule == 1 && e::Looked(looks, st.on));
                            seen.radius = eased ? e::Big(radius) : radius, seen.off = eased ? e::Off(far1) : far1;
                            scopegov::StepView(st, seen, 1000 + i * 14ull);
                        }
                        return st.on;
                    };
                    const bool old = on(0);
                    ++carried, was += old, more += on(1) != old, wider += on(2) != old;
                }
    Report("P3", "a scoped gun carried 12 cm and more beside his eye never has its picture drawn where the old rules didn't", more == 0 && wider > 100,
           "%d places: on in %d as before, %d more (%d with the wider rule for every lens)", carried, was, more, wider);
    // Wide enough: the glass's edge inside it, the picture a frame or two old while the gun turns.
    float dark = 0.0f;
    for (const Scope& s : kScopes)
        for (float d = 0.05f; d < 0.3f; d += 0.01f)
            for (float turn = 0.0f; turn < Radians(2.0f); turn += Radians(0.1f)) {
                const float spread = s.radius / d, w = e::Width(spread, turn, s.power);
                const float need = std::fmin(spread, 0.38f) + turn * s.power;  // (a frame's turn on)
                if (w < 0.449f)
                    dark = std::fmax(dark, need - w);
                thin = thin && w >= 0.12f && w <= 0.45f;
            }
    const float before = std::fmin(std::fmax(81.0f / 1315.0f + 0.07f, 0.2f), 0.45f), now = e::Width(0.0124f / 0.09f, 0.0f, 8.51f);
    Report("P2", "that picture as wide as its glass needs with the gun turning, never wider than the vignette's", dark <= 0.0f && thin,
           "the glass's edge past it by %.4f at the most; the M40A5's at 9 cm: half a slope of %.3f in 720 pixels (%.2f of a picture's pixel to one of the glass's, seen %.2f times as wide)", dark, now,
           (720.0f / (2.0f * now)) / 1315.0f, now / before);
}

void ToTheEye() {
    bool near1 = true, most = true, line = true, both = true, none = true;
    float jump = 0.0f, last = 0.0f;
    for (float side = -0.12f; side <= 0.12f; side += 0.01f) {
        last = 0.0f;
        for (float behind = 0.0f; behind < 0.6f; behind += 0.001f) {
            const float eye[3] = {side, 0.01f, -behind}, s = e::Slide(eye, e::AtScope(eye));
            near1 = near1 && (s == 0.0f || behind - s >= e::kRelief - 1e-5f);
            most = most && s >= 0.0f && s <= e::kSlideMost;
            jump = std::fmax(jump, std::fabs(s - last));
            none = none && !(behind > 0.40f && s != 0.0f);
            last = s;
        }
    }
    // In the gun's space with a line that falls: the glass goes along it, whichever eye.
    const float glass[3] = {0.0f, 0.1035f, 0.3983f}, fall = std::tan(Radians(0.8f));
    float along[3];
    e::LineOf(fall, along);
    for (int eye = 0; eye < 2; ++eye) {
        float eyes[2][3] = {{NAN, 0, 0}, {NAN, 0, 0}};
        for (int i = 0; i < 3; ++i)
            eyes[eye][i] = glass[i] - along[i] * 0.17f + (i == 0 ? (eye ? 0.02f : -0.02f) : 0.0f);
        for (int i = 0; i < 3; ++i)
            eyes[1 - eye][i] = eyes[eye][i] + (i == 0 ? (eye ? -0.064f : 0.064f) : 0.0f);
        const e::Held h = e::AtGlass(glass, fall, eyes);
        both = both && h.eye == eye && h.at > 0.99f && std::fabs(h.slide - 0.08f) < 0.001f && std::fabs(h.from[1]) < 1e-4f && std::fabs(h.from[2] + 0.17f) < 1e-4f;
        // Any point of its line stays on it.
        const float moved[3] = {glass[0] - along[0] * h.slide, glass[1] - along[1] * h.slide, glass[2] - along[2] * h.slide};
        line = line && std::fabs((moved[1] - glass[1]) + fall * (moved[2] - glass[2])) < 1e-6f && moved[0] == glass[0];
    }
    Report("B1", "the scope to the eye: its glass never nearer than 9 cm by it, 11 cm at the most, none past 40 cm, no jump, its line where it was, the eye that looks whichever it is",
           near1 && most && line && both && none && jump < 0.004f, "near %d, most %d, line %d, either eye %d, none far %d; %.1f mm for a millimetre of the head at the most", near1, most, line, both, none,
           jump * 1000.0f);
    char text[400] = {};
    for (const float d : {0.11f, 0.15f, 0.20f, 0.25f, 0.30f}) {
        const float eye[3] = {0.015f, 0.02f, -d}, now = d - e::Slide(eye, e::AtScope(eye));
        std::snprintf(text + std::strlen(text), sizeof(text) - std::strlen(text), "%.0f cm: %.0f -> %.0f pixels; ", d * 100.0f, 2.0f * 0.0124f / d * 1315.0f, 2.0f * 0.0124f / now * 1315.0f);
    }
    const float eye[3] = {0.015f, 0.02f, -0.2f};
    Report("B2", "how wide the M40A5's glass is on the Steam Frame, the eye so far behind its own place", (0.2f - e::Slide(eye, e::AtScope(eye))) < 0.0901f, "%s", text);
}

// Both eyes 6.4 cm apart with the head turned to the barrel, the line anywhere between and beside them.
void TwoEyes() {
    const float glass[3] = {0.0f, 0.1035f, 0.3983f};
    float nearest = 1.0f, jump = 0.0f, chatter = 0.0f;
    int switches = 0;
    bool dark = true, one = true;
    for (float turned = -30.0f; turned <= 30.0f; turned += 10.0f)
        for (float behind = 0.12f; behind <= 0.25f; behind += 0.03f) {
            const float c = std::cos(Radians(turned)), s = std::sin(Radians(turned));
            const auto eyesAt = [&](float x, float eyes[2][3]) {
                for (int e2 = 0; e2 < 2; ++e2) {
                    const float side = e2 ? 0.032f : -0.032f;
                    eyes[e2][0] = glass[0] + x + side * c, eyes[e2][1] = glass[1] + 0.005f, eyes[e2][2] = glass[2] - behind + side * s;
                }
            };
            // Across from one eye to the other and back, then held midway with a tremble of 3 mm.
            e::Placed p;
            float last = -1.0f;
            int eye = -1;
            for (int i = 0; i < 288; ++i) {
                const float now = i / 72.0f, x = i < 180 ? 0.032f * std::cos(now * 3.14159f) : 0.003f * std::sin((now - 2.5f) * 50.0f);  // (midway at 2.5 s)
                float eyes[2][3];
                eyesAt(x, eyes);
                const e::Held h = e::AtGlass(glass, 0.0f, eyes, p.eye);
                const float slide = e::Place(p, h, 1.0f / 72.0f);
                if (last >= 0.0f)
                    (i < 180 ? jump : chatter) = std::fmax(i < 180 ? jump : chatter, std::fabs(slide - last));
                switches += i >= 190 && eye >= 0 && h.eye != eye;
                eye = h.eye, last = slide;
                // Either eye that could be the one that looks: never nearer than its 9 cm, once the switch is over.
                for (int e2 = 0; e2 < 2; ++e2)
                    if (std::hypot(eyes[e2][0] - glass[0], 0.005f) < 0.045f && p.left == 0.0f)
                        nearest = std::fmin(nearest, glass[2] - slide - eyes[e2][2]);
                if (i == 143 || i == 287) {  // (settled)
                    dark = dark && p.dark[h.eye] == 0.0f && p.dark[1 - h.eye] == 1.0f;
                    one = one && h.eye >= 0;
                }
            }
        }
    Report("B3", "two eyes about as near the line, the head turned up to 30 degrees: one looks and stays the one, neither nearer than 9 cm, no jump from one to the other",
           switches == 0 && one && nearest > e::kRelief - 1e-3f && jump < 0.008f && chatter < 0.006f, "%d switches in the tremble; %.1f cm at the nearest; %.1f mm from a picture to the next at the most, %.1f in the tremble",
           switches, nearest * 100.0f, jump * 1000.0f, chatter * 1000.0f);
    // Coming to it and going, no eye's glass jumps dark; off it both are as they were.
    e::Placed p;
    float most = 0.0f, was = 0.0f;
    bool clear = true;
    for (int i = 0; i < 300; ++i) {
        float eyes[2][3] = {{glass[0] - 0.054f, glass[1], glass[2] - (i < 150 ? 0.45f - 0.002f * i : 0.15f + 0.003f * (i - 150))}, {}};
        eyes[1][0] = glass[0] + 0.01f, eyes[1][1] = glass[1], eyes[1][2] = eyes[0][2];
        e::Place(p, e::AtGlass(glass, 0.0f, eyes, p.eye), 1.0f / 72.0f);
        most = std::fmax(most, std::fabs(p.dark[0] - was)), was = p.dark[0];
        dark = dark && p.dark[1] == 0.0f && (i != 149 || p.dark[0] == 1.0f);
        clear = clear && (i < 299 || (p.dark[0] == 0.0f && p.slide == 0.0f && p.eye < 0));
    }
    Report("B4", "the glass of the eye that doesn't look dark while the other's at the scope, softly on and off", dark && clear && most < 0.35f, "%.2f of its light from a picture to the next at the most", most);
}

// ---- The tremble ----
struct Hands {
    float hz = 8.0f, degrees = 0.1f, metres = 0.001f, fps = 72.0f;
    bool two = true;
    int stance = 0;
    bool resting = false;
};
// The M40A5's round (the game's own files: its BulletEntityData's gravity, its speed as bulletspeed.h makes it) and an assault rifle's.
constexpr float kSniperSpeed = 790.0f, kSniperGravity = -9.81f, kRifleSpeed = 880.0f, kRifleGravity = -15.0f;
float Fall(float speed, float gravity, float metres) { return -0.5f * gravity * (metres / speed) * (metres / speed); }
struct Tried {
    int seen = 0, pictures = 0, on = 0, shots = 0, dropped = 0;  // dropped: on it with the glass along the gun's own line
    float rms = 0.0f;  // degrees off
};
Tried Hold(const Hands& h, const Scope& s, float behind, float off, unsigned seed, bool steadied = true) {
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> one(0.0f, 6.2831853f);
    const float a = one(random), b = one(random), c = one(random), way = one(random), px = one(random), py = one(random), pz = one(random);
    e::State st;
    Tried t;
    const float dt = 1.0f / h.fps, cut = e::CutOff(h.two, h.stance, h.resting, s.power);
    double sum = 0.0;
    const int first = static_cast<int>(h.fps);
    for (int i = 0; i < first + 100; ++i) {
        const float now = i * dt, w = 6.2831853f * h.hz * now;
        // The tremble as far as given at the most, about each axis; he holds it on the target else.
        const Quat raw = Turn(Radians(h.degrees) * std::sin(w + a), Radians(h.degrees) * std::sin(w + b), Radians(h.degrees) * std::sin(w + c));
        const float eye[3] = {off * std::cos(way) + h.metres * std::sin(w + px), off * std::sin(way) + h.metres * std::sin(w + py), -behind + h.metres * std::sin(w + pz)};
        const float at = e::AtScope(eye);
        const Quat q = steadied ? steer::Normalized(steer::Mul(raw, e::Steady(st, raw, dt, at, cut))) : raw;
        if (i < first)
            continue;
        const float drawn[3] = {eye[0], eye[1], eye[2] + e::Slide(eye, at)}, middle[2] = {};
        t.seen += e::Look(drawn, middle, s.radius, s.power).light > 0.9f;
        ++t.pictures;
        float points[2];
        Points(q, points);
        const float miss = 200.0f * std::hypot(points[0], points[1]);
        sum += static_cast<double>(miss) * miss;
        if ((i - first) % 10 == 7) {
            // The cross on its middle, the round where it lands.
            const float low = Fall(kSniperSpeed, kSniperGravity, 200.0f), leant = 200.0f * e::Lean(kSniperSpeed, kSniperGravity, 200.0f);
            t.on += std::fabs(points[0]) * 200.0f <= 0.25f && std::fabs(points[1] * 200.0f + leant - low) <= 0.25f;
            t.dropped += std::fabs(points[0]) * 200.0f <= 0.25f && std::fabs(points[1] * 200.0f - low) <= 0.25f;
            ++t.shots;
        }
    }
    t.rms = static_cast<float>(std::sqrt(sum / t.pictures)) / 200.0f / steer::kDegree;
    return t;
}
void Tremble() {
    int holds = 0, good = 0, seenLeast = 100, onLeast = 10, onBefore = 0, shots = 0, onAll = 0, noLean = 0;
    float worst = 0.0f, worstBefore = 0.0f;
    for (const Scope& s : kScopes)
        for (const float fps : {72.0f, 90.0f, 120.0f})
            for (const float hz : {6.0f, 8.0f, 10.0f, 12.0f})
                for (int i = 0; i < 24; ++i) {
                    Hands h;
                    h.fps = fps, h.hz = hz, h.two = i % 2 == 0, h.stance = i % 3, h.resting = i % 5 == 0;
                    const float behind = 0.05f + 0.25f * i / 23.0f, off = 0.04f * ((i * 7) % 24) / 23.0f;
                    const Tried t = Hold(h, s, behind, off, 100 + i), raw = Hold(h, s, behind, off, 100 + i, false);
                    ++holds;
                    good += t.seen >= 95 && t.on >= 8;
                    seenLeast = std::min(seenLeast, t.seen), onLeast = std::min(onLeast, t.on);
                    worst = std::fmax(worst, t.rms), worstBefore = std::fmax(worstBefore, raw.rms);
                    onBefore += raw.dropped, noLean += t.dropped, shots += raw.shots, onAll += t.on;
                }
    Report("T1", "1 mm and 0.1 degree of tremble 6 to 12 a second, every magnified sight, 5 to 30 cm behind it, up to 4 cm off: the cross in 95 pictures of 100, 8 shots of 10 on 0.5 m at 200 m, the drop counted",
           good == holds, "%d of %d holds; the cross in %d of 100 at the least, %d shots of 10 at the least; %d of %d shots on it (%d before; %d steadied, the drop not in the glass); %.3f degrees off (rms) at the most, %.3f before", good, holds, seenLeast,
           onLeast, onAll, shots, onBefore, noLean, worst, worstBefore);

    const Scope& m40 = kScopes[8];
    Hands h;
    float at8[5];
    const Hands kinds[5] = {{8, 0.1f, 0.001f, 72, false, 0, false}, {8, 0.1f, 0.001f, 72, true, 0, false}, {8, 0.1f, 0.001f, 72, true, 1, false}, {8, 0.1f, 0.001f, 72, true, 2, false}, {8, 0.1f, 0.001f, 72, true, 2, true}};
    for (int i = 0; i < 5; ++i)
        at8[i] = Hold(kinds[i], m40, 0.15f, 0.02f, 7).rms;
    Report("T2", "steadier with both hands, crouched, lying, and resting on something", at8[1] < at8[0] && at8[2] < at8[1] && at8[3] < at8[2] && at8[4] < at8[3],
           "degrees left of 0.1 on the M40A5: one hand %.4f, both %.4f, crouched %.4f, lying %.4f, lying and resting %.4f", at8[0], at8[1], at8[2], at8[3], at8[4]);

    // The swing: 20 degrees in 0.4 s as a hand swings (its speed smooth from nothing to nothing), then held; with the tremble and without.
    float worstIn = 0.0f, worstLag = 0.0f, over = 0.0f;
    int late = 0, swings = 0;
    for (const Scope& s : kScopes)
        for (const float fps : {72.0f, 90.0f, 120.0f})
            for (int k = 0; k < 12; ++k) {
                const bool shake = k % 2 == 1, up = k % 4 >= 2, two = k < 6;
                const int stance = k % 3;
                e::State st;
                const float dt = 1.0f / fps, cut = e::CutOff(two, stance, stance == 2 && two, s.power), start = 1.0f;
                float settled = 0.0f;
                for (int i = 0; i < static_cast<int>(2.2f * fps); ++i) {
                    const float now = i * dt, u = std::fmin(std::fmax((now - start) / 0.4f, 0.0f), 1.0f);
                    const float turn = Radians(20.0f) * u * u * u * (10.0f - 15.0f * u + 6.0f * u * u), w = 6.2831853f * 8.0f * now + k;
                    const float noise = shake ? Radians(0.1f) * std::sin(w) : 0.0f;
                    const Quat raw = Turn(up ? noise : turn + noise, up ? turn + noise : noise, 0.0f);
                    const Quat q = steer::Normalized(steer::Mul(raw, e::Steady(st, raw, dt, 1.0f, cut)));
                    const Quat wanted = up ? Turn(0.0f, turn, 0.0f) : Turn(turn, 0.0f, 0.0f);
                    const float off = e::Angle(steer::Mul(steer::Conjugate(wanted), q)) / steer::kDegree;
                    if (now >= start && u < 1.0f)
                        worstLag = std::fmax(worstLag, off);
                    if (now >= start + 0.4f && off > 0.0716f * 1.4142f)  // (the target's own corner: 0.25 m at 200 m each way)
                        settled = now - (start + 0.4f) + dt;
                    if (now >= start + 0.5f)
                        over = std::fmax(over, off);
                }
                worstIn = std::fmax(worstIn, settled);
                late += settled > 0.1f;
                ++swings;
            }
    Report("T3", "a swing of 20 degrees in 0.4 s on the target within 0.1 s after it, with the tremble too", late == 0, "%d swings: on it %.3f s after at the latest, %.3f degrees off after 0.1 s at the most; %.2f degrees behind on the way",
           swings, worstIn, over, worstLag);

    // Small moves, from one man to the next: in every stance and hold, with the tremble and without.
    float slowest = 0.0f, slowestHeld = 0.0f;
    int moves = 0;
    for (const float fps : {72.0f, 90.0f, 120.0f})
        for (const auto& m : {std::pair{0.2f, 0.2f}, {0.2f, 0.4f}, {0.3f, 0.3f}, {0.3f, 1.0f}, {0.5f, 0.6f}, {0.5f, 2.0f}, {1.0f, 0.3f}, {1.0f, 1.0f}, {2.0f, 0.5f}, {2.0f, 1.0f}})
            for (int k = 0; k < 24; ++k) {
                const bool shake = k >= 12;
                const float dt = 1.0f / fps, cut = e::CutOff(k % 2 == 0, k % 3, k % 4 < 2, m40.power), start = 1.0f;
                e::State st;
                float settled = 0.0f;
                for (int i = 0; i < static_cast<int>((start + m.second + 0.8f) * fps); ++i) {
                    const float now = i * dt, u = std::fmin(std::fmax((now - start) / m.second, 0.0f), 1.0f), w = 6.2831853f * 8.0f * now + k, by = shake ? Radians(0.1f) : 0.0f;
                    const Quat raw = Turn(Radians(m.first) * u * u * u * (10.0f - 15.0f * u + 6.0f * u * u) + by * std::sin(w), by * std::sin(w * 1.0f + 1.0f + k), 0.0f);
                    const Quat q = steer::Normalized(steer::Mul(raw, e::Steady(st, raw, dt, 1.0f, cut)));
                    float points[2];
                    Points(q, points);
                    if (now >= start + m.second && (std::fabs(points[0] - std::tan(Radians(m.first))) * 200.0f > 0.25f || std::fabs(points[1]) * 200.0f > 0.25f))
                        settled = now - start - m.second + dt;
                }
                (shake ? slowest : slowestHeld) = std::fmax(shake ? slowest : slowestHeld, settled);
                ++moves;
            }
    Report("T5", "a move of 0.2 to 2 degrees, from one man to the next, on 0.5 m at 200 m within 0.1 s after it, however he holds the M40A5", slowest <= 0.1f && slowestHeld <= 0.05f,
           "%d moves: %.3f s after at the latest with the tremble, %.3f without", moves, slowest, slowestHeld);

    // No eye at it: nothing. An eye coming to it and going: no jump.
    e::State st;
    bool none = true;
    float jump = 0.0f, last = 0.0f;
    for (int i = 0; i < 400; ++i) {
        const float now = i / 72.0f;
        const Quat raw = Turn(Radians(5.0f) * std::sin(now * 2.0f) + Radians(0.1f) * std::sin(now * 50.0f), 0.0f, 0.0f);
        const bool eye = i >= 100 && i < 250;
        const Quat d = e::Steady(st, raw, 1.0f / 72.0f, eye ? 1.0f : 0.0f, 0.6f);
        const float turned = e::Angle(d) / steer::kDegree;
        none = none && (i >= 100 || (d.x == 0.0f && d.y == 0.0f && d.z == 0.0f && d.w == 1.0f)) && (i < 330 || turned == 0.0f);
        jump = std::fmax(jump, std::fabs(turned - last));
        last = turned;
    }
    e::State bad;
    const Quat nan{NAN, 0, 0, 1};
    const Quat of = e::Steady(bad, nan, 1.0f / 72.0f, 1.0f, 0.6f), gap = e::Steady(st, Turn(1, 0, 0), 0.5f, 1.0f, 0.6f);
    Report("T4", "nothing at all with no eye at a scope, on and off without a jump, a number not finite or a long frame begun afresh", none && jump < 0.12f && of.w == 1.0f && gap.w == 1.0f && !bad.have,
           "none %d; %.3f degrees from one picture to the next at the most", none, jump);
}

void Shot() {
    // The middle of the glass is the sight's line, whatever the eye: skin's lens axes have its z the line the bullets start on (aimrules.h HeldShotLine).
    bool same = true;
    for (float x = -0.06f; x <= 0.06f; x += 0.01f)
        for (float y = -0.06f; y <= 0.06f; y += 0.01f) {
            const float eye[3] = {x, y, -0.09f}, mid[2] = {}, right[2] = {0.005f, 0.0f};
            const e::Seen m = e::Look(eye, mid, 0.0124f, 8.51f), r = e::Look(eye, right, 0.0124f, 8.51f);
            same = same && m.slope[0] == 0.0f && m.slope[1] == 0.0f && std::fabs(r.slope[0] - 0.005f / 0.09f / 8.51f) < 1e-7f;
        }
    Report("D1", "the middle of the glass is the sight's line for an eye anywhere off it", same, "169 eyes");
    // The round flown, the gun pointed any way in the world and rolled: the cross (the line leant) against where it is at that distance.
    char text[400] = {};
    float worst = 0.0f, first = 0.0f;
    for (const float metres : {25.0f, 50.0f, 100.0f, 200.0f, 400.0f, 600.0f}) {
        float off = 0.0f, unread = 0.0f;
        for (int k = 0; k < 2; ++k)
            for (float pitch = -40.0f; pitch <= 40.0f; pitch += 10.0f)
                for (float yaw = 0.0f; yaw < 360.0f; yaw += 45.0f) {
                    const float speed = k ? kRifleSpeed : kSniperSpeed, gravity = k ? kRifleGravity : kSniperGravity, flat = std::cos(Radians(pitch));
                    const float line[3] = {flat * std::sin(Radians(yaw)), std::sin(Radians(pitch)), flat * std::cos(Radians(yaw))}, round[3] = {line[0] * metres, line[1] * metres - Fall(speed, gravity, metres), line[2] * metres};
                    const auto miss = [&](float range) {
                        float l[3] = {line[0], line[1], line[2]};
                        e::LeanLine(l, e::Lean(speed, gravity, range));
                        const double x = double(round[1]) * l[2] - double(round[2]) * l[1], y = double(round[2]) * l[0] - double(round[0]) * l[2], z = double(round[0]) * l[1] - double(round[1]) * l[0];
                        return static_cast<float>(std::sqrt(x * x + y * y + z * z));
                    };
                    off = std::fmax(off, miss(metres));
                    if (!k)
                        unread = std::fmax(unread, miss(e::kRangeFirst));
                }
        worst = std::fmax(worst, off);
        if (metres <= 200.0f)
            first = std::fmax(first, unread);
        std::snprintf(text + std::strlen(text), sizeof(text) - std::strlen(text), "%.0f m: falls %.2f m, %.1f cm off the cross (%.1f with no ray back); ", metres, Fall(kSniperSpeed, kSniperGravity, metres), off * 100.0f, unread * 100.0f);
    }
    Report("D2", "the cross where the round lands, at every distance, the gun pointed any way", worst < 0.03f && first < 0.09f, "the M40A5's: %s", text);
    float lean = e::Lean(kSniperSpeed, kSniperGravity, 100.0f), unit[3] = {0.6f, 0.0f, 0.8f}, still[3] = {0.6f, 0.0f, 0.8f};
    const float to = e::Lean(kSniperSpeed, kSniperGravity, 300.0f);
    for (int i = 0; i < 8; ++i)
        lean = e::StepLean(lean, to, 1.0f / 72.0f);
    e::LeanLine(unit, to), e::LeanLine(still, 0.0f);
    const bool none = e::Lean(0.0f, -9.81f, 100.0f) == 0.0f && e::Lean(790.0f, 0.0f, 100.0f) == 0.0f && e::Lean(790.0f, 9.81f, 100.0f) == 0.0f && e::Lean(NAN, -9.81f, 100.0f) == 0.0f && e::Lean(790.0f, NAN, 100.0f) == 0.0f &&
                      e::Lean(790.0f, -9.81f, NAN) == 0.0f && still[0] == 0.6f && still[2] == 0.8f && e::Lean(790.0f, -9.81f, 5000.0f) == e::Lean(790.0f, -9.81f, e::kRangeMost);
    Report("D3", "from a thing at 100 m to one at 300 in a tenth of a second, nothing for numbers no round has", none && std::fabs(to - lean) * 300.0f < 0.06f && std::fabs(unit[0] * unit[0] + unit[1] * unit[1] + unit[2] * unit[2] - 1.0f) < 1e-6f,
           "%.1f cm off after 0.11 s", std::fabs(to - lean) * 30000.0f);
}

void Solid() {
    const float glass[3] = {0.0f, 0.1035f, 0.3983f};
    // The gun moved from under an eye at the scope: its light, how wide the glass stays, how far it goes in the view; up to 2 cm not at all.
    const auto put = [&](const float raw[3], const float push[2], float drawn[3], e::Held& h) {
        float eyes[2][3] = {{NAN, 0, 0}, {}}, held[2][3] = {{NAN, 0, 0}, {}};
        for (int i = 0; i < 3; ++i)
            held[1][i] = glass[i] + raw[i], eyes[1][i] = held[1][i] - (i < 2 ? push[i] : 0.0f);
        h = e::AtGlass(glass, 0.0f, eyes, 1, push[0] != 0.0f || push[1] != 0.0f ? held : nullptr);
        drawn[0] = h.from[0] - h.aside[0], drawn[1] = h.from[1] - h.aside[1], drawn[2] = h.from[2] + h.slide;
    };
    struct Push {
        const char* name;
        float x, y;
    };
    char text[500] = {};
    bool lit = true, still = true;
    float jump = 0.0f;
    for (const Push& to : {Push{"up onto a top 6 cm", 0.0f, 0.06f}, {"aside 10 cm", 0.10f, 0.0f}, {"up and aside 6 and 10", 0.10f, 0.06f}}) {
        float least = 1.0f, smallest = 1.0f;
        for (float behind = 0.12f; behind <= 0.281f; behind += 0.02f)
            for (int a = 0; a < 12; ++a) {
                const float raw[3] = {0.02f * std::cos(a * 0.5236f), 0.02f * std::sin(a * 0.5236f), -behind}, mid[2] = {};
                float before[3] = {}, last[3] = {};
                e::Held h;
                for (int i = 0; i <= 100; ++i) {
                    const float push[2] = {to.x * i / 100.0f, to.y * i / 100.0f}, moved = std::hypot(push[0], push[1]);
                    float drawn[3];
                    put(raw, push, drawn, h);
                    if (i == 0)
                        std::memcpy(before, drawn, sizeof(before));
                    else
                        jump = std::fmax(jump, std::sqrt((drawn[0] - last[0]) * (drawn[0] - last[0]) + (drawn[1] - last[1]) * (drawn[1] - last[1]) + (drawn[2] - last[2]) * (drawn[2] - last[2])) - std::hypot(to.x, to.y) / 100.0f);
                    std::memcpy(last, drawn, sizeof(last));
                    // (2 cm of it: the eye no further off the glass's line than it was, the glass as near.)
                    if (moved <= 0.02f)
                        still = still && std::hypot(drawn[0], drawn[1]) <= std::hypot(raw[0], raw[1]) + 1e-5f && std::fabs(drawn[2] - before[2]) < 1e-5f;
                }
                const float push[2] = {to.x, to.y};
                float drawn[3];
                put(raw, push, drawn, h);
                least = std::fmin(least, e::Look(drawn, mid, 0.0124f, 8.51f).light);
                smallest = std::fmin(smallest, before[2] / drawn[2]);
            }
        lit = lit && least > 0.5f;
        std::snprintf(text + std::strlen(text), sizeof(text) - std::strlen(text), "%s: %.2f of its light, %.2f as wide at the least; ", to.name, least, smallest);
    }
    Report("E1", "2 cm off the line, 12 cm and more behind it, the gun pushed by a floor or a wall: 2 cm of it not seen at all, all of it the cross still lit, no jump", lit && still && jump < 0.004f,
           "%sthe first 2 cm still %d", text, still);
    // His hand pushed down on its own with the gun lying on a slab: the eye's on the drawn sight already, and nothing is moved.
    const float onIt[3] = {0.0f, 0.06f, -0.2f}, push[2] = {0.0f, 0.06f};
    float drawn[3];
    e::Held h;
    put(onIt, push, drawn, h);
    const bool hand = h.at == 1.0f && std::fabs(h.aside[0]) < 1e-5f && std::fabs(h.aside[1]) < 1e-5f && std::fabs(drawn[2] + e::kRelief) < 1e-4f;
    // What stays dark: an eye pressed nearer than its 9 cm with the gun pushed far off its line.
    const float close[3] = {0.04f, 0.0f, -0.05f}, off[2] = {0.0f, 0.06f}, mid[2] = {};
    put(close, off, drawn, h);
    Report("E3", "a hand that pushes a resting gun down on its own moves nothing", hand, "(an eye 5 cm behind the glass, 4 off its line and the gun 6 up: %.2f of its light, it's beside the glass)", e::Look(drawn, mid, 0.0124f, 8.51f).light);
    bool aligned = true, strike = true;
    for (float behind = 0.05f; behind <= 0.301f; behind += 0.025f)
        for (int a = 0; a < 12; ++a) {
            const float raw[3] = {0.04f * std::cos(a * 0.5236f), 0.04f * std::sin(a * 0.5236f), -behind};
            const float eyes[2][3] = {{glass[0] + raw[0], glass[1] + raw[1], glass[2] + raw[2]}, {glass[0] + raw[0] + 0.064f, glass[1] + raw[1], glass[2] + raw[2]}};
            aligned = aligned && solid::Aligned(eyes, glass, 0.0f, glass[2]) == 1.0f;
            if (behind <= 0.28f)
                strike = strike && snipezoom::AtEasyGlass(eyes[0], false);
        }
    Report("E2", "an eye at the scope is at its sights for the solid world too (the floor lifts no gun held so before 10 cm in), and for the strike's signal", aligned && strike, "sights %d, signal %d", aligned, strike);
}

// The gun pushed back along its line by somebody who walks into it: the eye came nowhere. Night Shift's mall, 2026-12-23, 13:11 to 13:13: the M40A5 in both
// hands at rest, its glass 48 cm before the right eye and 3.5 cm beside its line, pushed back 15 to 94 cm: its picture on 22 times.
void Pushed() {
    const float glass[3] = {0.0f, 0.1035f, 0.3983f};
    // The picture's own switch over 1.5 s of dispatches with the glass drawn drawn[2] from the eye: on at any of them. now: as it's told since; else as before.
    const auto turnsOn = [&](const Scope& s, const Headset& head, const float drawn[3], float back, bool now) {
        const float behind = -drawn[2], told = now ? e::Told(behind, back) : 1.0f, looks = e::AtScope(drawn, now ? back : 0.0f);
        const float radius = s.radius / behind * head.focal * told, off = std::hypot(drawn[0], drawn[1]) / behind * head.focal * told;
        scopegov::View st;
        scopegov::Seen seen;
        seen.power = s.power, seen.focal = head.focal, seen.back = drawn[2], seen.magnified = s.power <= 1.5f, seen.ageMs = 0;
        bool on = false;
        for (int i = 0; i < 108; ++i) {
            const bool eased = e::Looked(looks, st.on);
            seen.radius = eased ? e::Big(radius) : radius, seen.off = eased ? e::Off(off) : off;
            scopegov::StepView(st, seen, 1000 + i * 14ull);
            on = on || st.on;
        }
        return on;
    };
    const auto at = [&](const float held[3], float back, bool now) {
        float eyes[2][3] = {{NAN, 0, 0}, {}}, own[2][3] = {{NAN, 0, 0}, {}};
        for (int i = 0; i < 3; ++i)
            own[1][i] = glass[i] + held[i], eyes[1][i] = own[1][i] + (i == 2 ? back : 0.0f);
        return e::AtGlass(glass, 0.0f, eyes, 1, now && back > 0.0f ? own : nullptr);
    };
    int cases = 0, on = 0, was = 0, slid = 0, looked = 0;
    for (const Headset& head : kHeadsets)
        for (const Scope& s : kScopes)
            for (float held = 0.40f; held <= 0.701f; held += 0.04f)
                for (float side = 0.0f; side <= 0.081f; side += 0.02f)
                    for (float back = 0.05f; back <= held - 0.04f; back += 0.05f) {
                        const float own[3] = {side, 0.005f, -held}, drawn[3] = {side, 0.005f, back - held};
                        // (Carried so with nothing at it the big glasses may have it on by the old rules: not this one's to change.)
                        if (turnsOn(s, head, own, 0.0f, true))
                            continue;
                        ++cases, on += turnsOn(s, head, drawn, back, true), was += turnsOn(s, head, drawn, back, false);
                        const e::Held h = at(own, back, true);
                        slid += h.slide != 0.0f, looked += h.at != 0.0f;
                    }
    // A real look all the same: the eye 9 to 20 cm behind the glass as the hands hold it, and a wall that pushes the gun back up to 8 cm (never past the eye).
    int looks = 0, kept = 0;
    for (const Headset& head : kHeadsets)
        for (const Scope& s : kScopes)
            for (float held = 0.12f; held <= 0.201f; held += 0.02f)
                for (float back = 0.0f; back <= std::fmin(0.081f, held - 0.06f); back += 0.02f) {
                    const float own[3] = {0.02f, 0.01f, -held}, drawn[3] = {0.02f, 0.01f, back - held};
                    ++looks, kept += turnsOn(s, head, drawn, back, true) && at(own, back, true).at == 1.0f;
                }
    const float mall[3] = {0.035f, 0.0f, -0.48f};
    const e::Held now = at(mall, 0.33f, true), before = at(mall, 0.33f, false);
    Report("E4", "a gun pushed back to his face is no eye at the scope: its picture stays off, the scope stays on its gun; a real look with a wall at the muzzle stays one",
           cases > 1000 && on == 0 && slid == 0 && looked == 0 && was > cases / 3 && looks > 100 && kept == looks && now.at == 0.0f && std::fabs(now.back - 0.33f) < 1e-4f && before.at > 0.99f,
           "%d of %d places on (%d as it was), %d slid; %d of %d real looks kept; the mall's: %.2f at it with the push told, %.2f without", on, cases, was, slid, kept, looks, now.at, before.at);
}

std::string Read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string all = s.str();
    all.erase(std::remove(all.begin(), all.end(), '\r'), all.end());
    return all;
}
void Sources() {
    const std::string skin = Read("src\\skin.cpp"), hands = Read("src\\hands.cpp"), zoom = Read("src\\scopezoom.cpp"), view = Read("src\\scopeview.cpp"), run = Read("src\\scopeeaserun.cpp"), ammo = Read("src\\ammo.cpp");
    if (skin.empty() || hands.empty() || zoom.empty() || view.empty() || run.empty() || ammo.empty()) {
        std::printf("SKIP R1 the sources: run from the project's folder\n");
        return;
    }
    const auto at = [](const std::string& in, const char* what, size_t from = 0) { return in.find(what, from); };
    const auto once = [&](const std::string& in, const char* what) { return at(in, what) != std::string::npos && at(in, what, at(in, what) + 1) == std::string::npos; };
    const size_t steady = at(hands, "scopeeaserun::Steady(stocked,"), kick = at(hands, "recoilrun::Step(kin)"), solid = at(hands, "SolidGun(t, kin, inHand, drawn,"), slide = at(hands, "t.scopeSlide = scopeeaserun::Slide(");
    const bool order = steady != std::string::npos && steady < kick && kick < solid && solid < slide && slide != std::string::npos;
    const bool words = once(skin, "scopeeaserun::ReadWords(text);") && at(skin, "for (char* line = text; line && *line;) {", at(skin, "scopeeaserun::ReadWords(text);")) != std::string::npos;
    const bool drawn = once(skin, "SlideSight(t.launcherPose, lineFall, t.scopeSlide, t.scopeAside, bones, kPaletteBones, at);") && once(skin, "SlideSight(t.gunPose, kSightsFall, t.scopeSlide, t.scopeAside, bones, kPaletteBones, slid);") &&
                       at(skin, "SlideSight(t.launcherPose") < at(skin, "zoomWanted = ScopeLens(ctx, t, t.launcherPose, at, lineFall");
    const bool lens = once(zoom, "const bool eased = scopeease::On() && lens.power > scopeease::kPower && lens.marks != &clumarks::kMarks;") && at(view, "scopeease::Width(line.spread, turned, power)") != std::string::npos &&
                      once(zoom, "if (eased && ownPicture)\n                k.ease[0] = 1.0f + scopeease::DarkFor(lens.eyeIndex),") && once(view, "return l.spread > 0.0f && scopeease::Looked(l.looks, g_on.load(") &&
                      once(zoom, "scopeease::AtScope(inScope, back)") && once(zoom, "lens.scope, widePixels, offPixels, lens.power,") && once(run, "scopeease::g_back.store(h.back, std::memory_order_relaxed);");
    const bool drop = once(ammo, "scopeeaserun::NoteRound(name.row, fire, speed);") && at(skin, "LeanLens(zoomLens);") != std::string::npos && at(skin, "LeanLens(zoomLens);", at(skin, "zoomWanted = ScopeLens(ctx, t, t.launcherPose, at, lineFall")) <
                      at(skin, "zoomLens.marks = SightMarks(sight, kind.bodyIndices);") && at(run, "fire + 0x98") != std::string::npos && at(run, "projectile + 0xCC") != std::string::npos;
    int rows = 0;
    for (const char* row : {"0.014f, 3.44f, &scopemarks::kPso1", "0.014f, 6.0f, &scopemarks::kPks07", "0.016f, 2.95f, &scopemarks::kPka", "0.0135f, 1.82f, &scopemarks::kPkAs"})
        rows += once(skin, row);
    Report("R1", "the hooks: the steadying before the kick, the slide after the walls, the word before the chain, the sight drawn slid before its lens, the CLU left alone", order && words && drawn && lens && drop && rows == 4,
           "order %d, word %d, drawn %d, lens %d, drop %d, rows %d of 4", order, words, drawn, lens, drop, rows);
}
}  // namespace

int main() {
    std::printf("scopeeasetest: src/scopeease.h, the magnified scopes made easy\n");
    Words();
    Picture();
    Shader();
    Pictures();
    ToTheEye();
    TwoEyes();
    Tremble();
    Shot();
    Solid();
    Pushed();
    Sources();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
