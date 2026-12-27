// The picture of the tank's cabin (src/cabindraw.h), checked with a small made-up cabin of its own on this PC's graphics card, else on Windows' software device:
//   the window (flat 0) is pixel for pixel the full view, for off-centre fields, a turned head and both ways of holding the outside pictures
//   the flat screen (flat 1) shows the left eye's picture at the right places in both eyes, moved after the gun
//   a fade to black, what lies over it, a shot, the red lamp; every kind of target (display values, _SRGB, no kind it can copy to)
//   the context is left exactly as it was found, every state of it compared; nothing is kept back
//   pieces that are missing, sizes and numbers that make no sense, a file without a tank
//   the software device at feature level 10.0 draws the same
// Usage: cabindrawtest                                                      the checks; the exit code is 1 if one failed
//        cabindrawtest pictures <cabin.bin> <outside_left.bmp> <folder> [which]   pictures of the real cabin, both eyes side by side
//        cabindrawtest look <cabin.bin> <outside_left.bmp> <out.bmp> [name=value ...]   one picture from anywhere (see Look below)
//        cabindrawtest cost <cabin.bin> <outside_left.bmp> [size]             what it costs on this PC's card (best of a few)
#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include "../src/cabindraw.h"
#include "../src/cabinfile.h"
#include "../src/cabinhands.h"
#include "../src/cabinplaces.h"

namespace {

using cabin::Pose;
using cabin::Q4;
using cabin::V3;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    ++g_checks;
    if (good) {
        std::printf("ok %s\n", name);
        return true;
    }
    ++g_failed;
    char text[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("FAIL %s: %s\n", name, text);
    return false;
}
bool g_talk = false;
void Log(const char* line) {
    if (g_talk)
        std::printf("  %s\n", line);
}

template <class T>
struct Ref {
    T* p = nullptr;
    Ref() = default;
    Ref(const Ref& o) : p(o.p) { if (p) p->AddRef(); }
    Ref& operator=(const Ref& o) {
        if (o.p)
            o.p->AddRef();
        Let();
        p = o.p;
        return *this;
    }
    ~Ref() { Let(); }
    void Let() {
        if (p)
            p->Release();
        p = nullptr;
    }
    T* operator->() const { return p; }
    T** out() {
        Let();
        return &p;
    }
    explicit operator bool() const { return p != nullptr; }
};

// ---- Turns
V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(const V3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 Unit(const V3& a) { return a * (1.0f / std::sqrt(std::max(Dot(a, a), 1e-20f))); }
Q4 About(const V3& axis, float angle) {
    const V3 a = Unit(axis) * std::sin(angle * 0.5f);
    return {a.x, a.y, a.z, std::cos(angle * 0.5f)};
}
Q4 Then(const Q4& a, const Q4& b) {   // b first, then a
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
V3 Turned(const Q4& q, const V3& v) {
    const V3 u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
constexpr float kDegree = 0.01745329252f;
Q4 Facing(float right, float up, float roll = 0.0f) {   // degrees
    return Then(About({0, 1, 0}, -right * kDegree), Then(About({1, 0, 0}, up * kDegree), About({0, 0, 1}, -roll * kDegree)));
}

// ---- Pictures in memory: rows from the top, four bytes a pixel, red first
struct Picture {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
    Picture() = default;
    Picture(int w, int h) : width(w), height(h), rgba(static_cast<size_t>(w) * h * 4, 255) {}
    uint8_t* at(int x, int y) { return &rgba[(static_cast<size_t>(y) * width + x) * 4]; }
    const uint8_t* at(int x, int y) const { return &rgba[(static_cast<size_t>(y) * width + x) * 4]; }
};
bool ReadBmp(const std::string& path, Picture& out) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f)
        return false;
    std::vector<uint8_t> b;
    std::fseek(f, 0, SEEK_END);
    b.resize(static_cast<size_t>(std::ftell(f)));
    std::fseek(f, 0, SEEK_SET);
    const bool read = std::fread(b.data(), 1, b.size(), f) == b.size();
    std::fclose(f);
    if (!read || b.size() < 54 || b[0] != 'B' || b[1] != 'M')
        return false;
    uint32_t at;
    int32_t w, h;
    uint16_t bits;
    std::memcpy(&at, &b[10], 4), std::memcpy(&w, &b[18], 4), std::memcpy(&h, &b[22], 4), std::memcpy(&bits, &b[28], 2);
    const int height = std::abs(h), each = bits / 8, row = (w * each + 3) / 4 * 4;
    if (w <= 0 || w > 16384 || height <= 0 || height > 16384 || (bits != 24 && bits != 32) || b.size() < at + static_cast<size_t>(row) * height)
        return false;
    out = Picture(w, height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < w; ++x) {
            const uint8_t* p = &b[at + static_cast<size_t>(row) * (h < 0 ? y : height - 1 - y) + static_cast<size_t>(x) * each];
            uint8_t* q = out.at(x, y);
            q[0] = p[2], q[1] = p[1], q[2] = p[0];
        }
    return true;
}
bool WriteBmp(const std::string& path, const Picture& in) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const int row = (in.width * 3 + 3) / 4 * 4;
    uint8_t head[54] = {'B', 'M'};
    const uint32_t size = 54 + static_cast<uint32_t>(row) * in.height, at = 54, forty = 40;
    const uint16_t one = 1, bits = 24;
    std::memcpy(head + 2, &size, 4), std::memcpy(head + 10, &at, 4), std::memcpy(head + 14, &forty, 4), std::memcpy(head + 18, &in.width, 4), std::memcpy(head + 22, &in.height, 4);
    std::memcpy(head + 26, &one, 2), std::memcpy(head + 28, &bits, 2);
    std::fwrite(head, 1, 54, f);
    std::vector<uint8_t> line(row);
    for (int y = in.height - 1; y >= 0; --y) {
        for (int x = 0; x < in.width; ++x)
            line[x * 3] = in.at(x, y)[2], line[x * 3 + 1] = in.at(x, y)[1], line[x * 3 + 2] = in.at(x, y)[0];
        std::fwrite(line.data(), 1, line.size(), f);
    }
    return std::fclose(f) == 0;
}

// ---- The card
struct Card {
    Ref<ID3D11Device> device;
    Ref<ID3D11DeviceContext> context;
    bool software = false;
};
bool Open(Card& card, bool software, D3D_FEATURE_LEVEL most) {
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    const int from = most == D3D_FEATURE_LEVEL_11_0 ? 0 : most == D3D_FEATURE_LEVEL_10_1 ? 1 : 2;
    card.software = software;
    return SUCCEEDED(D3D11CreateDevice(nullptr, software ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels + from, 3 - from, D3D11_SDK_VERSION, card.device.out(),
                                       nullptr, card.context.out()));
}

struct Texture {
    Ref<ID3D11Texture2D> texture;
    Ref<ID3D11ShaderResourceView> view;
    Ref<ID3D11RenderTargetView> target;
    int width = 0, height = 0;
};
Texture Upload(Card& card, const Picture& p, bool srgb = false) {
    Texture t;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = p.width, d.Height = p.height, d.MipLevels = d.ArraySize = 1, d.Format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA s{p.rgba.data(), static_cast<UINT>(p.width) * 4, 0};
    t.width = p.width, t.height = p.height;
    if (SUCCEEDED(card.device->CreateTexture2D(&d, &s, t.texture.out())))
        card.device->CreateShaderResourceView(t.texture.p, nullptr, t.view.out());
    return t;
}
Texture MakeTarget(Card& card, int w, int h, DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT seen = DXGI_FORMAT_UNKNOWN) {
    Texture t;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1, d.Format = format, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    t.width = w, t.height = h;
    if (SUCCEEDED(card.device->CreateTexture2D(&d, nullptr, t.texture.out()))) {
        D3D11_RENDER_TARGET_VIEW_DESC v{};
        v.Format = seen == DXGI_FORMAT_UNKNOWN ? format : seen, v.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        card.device->CreateRenderTargetView(t.texture.p, &v, t.target.out());
    }
    return t;
}
void Clear(Card& card, const Texture& t, float r, float g, float b) {
    const float c[4] = {r, g, b, 1.0f};
    card.context->ClearRenderTargetView(t.target.p, c);
}
// What stands in an 8 bit target (its bits as they are).
Picture Read(Card& card, const Texture& t) {
    D3D11_TEXTURE2D_DESC d;
    t.texture->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Ref<ID3D11Texture2D> copy;
    Picture out(t.width, t.height);
    if (FAILED(card.device->CreateTexture2D(&d, nullptr, copy.out())))
        return out;
    card.context->CopyResource(copy.p, t.texture.p);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(card.context->Map(copy.p, 0, D3D11_MAP_READ, 0, &m))) {
        for (int y = 0; y < t.height; ++y)
            std::memcpy(out.at(0, y), static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(m.RowPitch) * y, static_cast<size_t>(t.width) * 4);
        card.context->Unmap(copy.p, 0);
    }
    return out;
}

cabindraw::Target Beside(const Texture& t, bool toLinear = false) {   // both eyes side by side
    cabindraw::Target to;
    to.view = t.target.p, to.toLinear = toLinear;
    to.eye[0] = {0, 0, t.width / 2, t.height}, to.eye[1] = {t.width / 2, 0, t.width / 2, t.height};
    return to;
}

// ---- A frame from the seat
constexpr float kApart = 0.032f;   // half the way between the eyes
void Stand(cabin::Frame& f, const V3& middle, const Q4& q) {
    for (int e = 0; e < 2; ++e)
        f.eye[e].pose.q = q, f.eye[e].pose.p = middle + Turned(q, {e ? kApart : -kApart, 0, 0});
    f.head.q = q, f.head.p = middle;
}
cabin::Frame Seated() {
    cabin::Frame f;
    Stand(f, cabinplaces::kSeatEye, {});
    f.toy = cabinplaces::kToyHome, f.toyShown = true;
    f.lookUp = -0.0425f;   // (where the cross stands in the pictures of outside)
    f.shownUp = 0.46f, f.shownRight = f.shownUp * cabinplaces::kUpper.right / cabinplaces::kUpper.up;   // (cabinrules.cpp's)
    f.seconds = 10.0;
    return f;
}

// ---- The hands, as the rules put them (cabinrules.cpp): both on the sticks, on the monitor's handles, the toy in the left one, or free
Pose Put(const Pose& a, const Pose& b) { return {Then(a.q, b.q), a.p + Turned(a.q, b.p)}; }   // b, given in a's axes
Pose Undone(const Pose& a) {
    const Q4 q{-a.q.x, -a.q.y, -a.q.z, a.q.w};
    return {q, Turned(q, a.p) * -1.0f};
}
void Hands(cabin::Frame& f, const cabinhands::Rig& rig, const std::string& how, cabinhands::Bones& bones) {
    for (const cabin::Side side : {cabin::kLeft, cabin::kRight}) {
        cabin::Hand& h = f.hand[side];
        h.shown = true, h.closed = 1.0f, h.trigger = f.pulled[side];
        const float right = f.stick[side][0], away = f.stick[side][1], all = std::sqrt(right * right + away * away);
        if (how == "sticks" || (how == "toy" && side == cabin::kRight)) {
            h.hold = cabin::Hold::kStick;
            h.palm = Put({all > 0.0f ? About({-away, 0, -right}, all) : Q4{}, cabinplaces::kStickFoot[side]}, cabinhands::OnStick(side));
        } else if (how == "monitor") {
            h.hold = cabin::Hold::kMonitor, h.palm = Put({{}, cabinplaces::kUpper.middle}, cabinhands::OnMonitor(side));
        } else if (how == "toy") {
            h.hold = cabin::Hold::kToy;
            f.toy = {Then(About({0, 1, 0}, 205.0f * kDegree), About({1, 0, 0}, -12.0f * kDegree)), {0.70f, 1.985f, 0.30f}};
            h.palm = Put(f.toy, Undone(cabinhands::ToyInHand(side)));
        } else {
            h.hold = cabin::Hold::kOpen, h.closed = 0.0f, h.grip = 0.15f;
            h.palm = {Then(About({0, 1, 0}, (side ? 14.0f : -14.0f) * kDegree), About({1, 0, 0}, 20.0f * kDegree)), {side ? 0.93f : 0.66f, 1.93f, 0.27f}};
        }
    }
    cabinhands::Posed(rig, f.hand, f.head, bones);
}

// ---- The real cabin
struct Real {
    std::vector<char> file;
    cabinfile::View view;
    Picture outside[2];
    float left[2] = {-1.684f, -1.196f}, right[2] = {1.196f, 1.684f}, up = 1.1544f, down = -1.760f;   // what the pictures hold, in tangents ...
    float middle[2] = {877.0f, 720.0f}, unit = 400.0f;                                                // ... straight ahead, and pixels a unit of them
};
bool Load(const std::string& cabinFile, const std::string& outsideFile, Real& real) {
    FILE* f = std::fopen(cabinFile.c_str(), "rb");
    if (!f)
        return std::printf("no %s\n", cabinFile.c_str()), false;
    std::fseek(f, 0, SEEK_END);
    real.file.resize(static_cast<size_t>(std::ftell(f)));
    std::fseek(f, 0, SEEK_SET);
    const bool read = std::fread(real.file.data(), 1, real.file.size(), f) == real.file.size();
    std::fclose(f);
    if (!read || !cabinfile::Good(real.file.data(), static_cast<uint32_t>(real.file.size())))
        return std::printf("%s isn't a cabin\n", cabinFile.c_str()), false;
    real.view.base = real.file.data();
    std::string other = outsideFile;
    const size_t at = other.rfind("left");
    if (at != std::string::npos)
        other.replace(at, 4, "right");
    if (!ReadBmp(outsideFile, real.outside[0]) || !ReadBmp(other, real.outside[1]))
        return std::printf("no picture of outside in %s, %s\n", outsideFile.c_str(), other.c_str()), false;
    // (Beyond what the headset showed they are plain grey: the nearest colour of the same column there, as the game's own picture goes on.)
    for (Picture& p : real.outside)
        for (int x = 0; x < p.width; ++x) {
            const auto grey = [&](int y) { return p.at(x, y)[0] == 72 && p.at(x, y)[1] == 72 && p.at(x, y)[2] == 72; };
            const int mid = static_cast<int>(real.middle[1]);
            for (int y = mid; y > 0; --y)
                if (grey(y - 1))
                    std::memcpy(p.at(x, y - 1), p.at(x, y), 4);
            for (int y = mid; y + 1 < p.height; ++y)
                if (grey(y + 1))
                    std::memcpy(p.at(x, y + 1), p.at(x, y), 4);
        }
    for (Picture& p : real.outside)
        for (int y = 0; y < p.height; ++y) {
            const auto grey = [&](int x) { return p.at(x, y)[0] == 72 && p.at(x, y)[1] == 72 && p.at(x, y)[2] == 72; };
            const int mid = static_cast<int>(real.middle[0]);
            for (int x = mid; x > 0; --x)
                if (grey(x - 1))
                    std::memcpy(p.at(x - 1, y), p.at(x, y), 4);
            for (int x = mid; x + 1 < p.width; ++x)
                if (grey(x + 1))
                    std::memcpy(p.at(x + 1, y), p.at(x, y), 4);
        }
    return true;
}
void Outsides(const Real& real, const Texture (&t)[2], cabin::Frame& f) {
    for (int e = 0; e < 2; ++e) {
        cabin::Outside& o = f.outside[e];
        o.view = t[e].view.p;
        o.left = real.left[e], o.right = real.right[e], o.up = real.up, o.down = real.down;
        o.u0 = (real.middle[0] + o.left * real.unit) / t[e].width, o.u1 = (real.middle[0] + o.right * real.unit) / t[e].width;
        o.v0 = (real.middle[1] - o.up * real.unit) / t[e].height, o.v1 = (real.middle[1] - o.down * real.unit) / t[e].height;
    }
}
void Field(cabin::Frame& f, float out, float in, float up, float down) {   // tangents
    for (int e = 0; e < 2; ++e)
        f.eye[e].left = e ? -in : -out, f.eye[e].right = e ? out : in, f.eye[e].up = up, f.eye[e].down = -down;
}
// The full view as the player has it without the cabin, both eyes in the pictures' own fields: what stands in the game's picture before the cabin is drawn.
Picture FullView(const Real& real, cabin::Frame& f, int size) {
    Picture p(size * 2, size);
    for (int e = 0; e < 2; ++e) {
        cabin::Eye& eye = f.eye[e];
        eye.left = real.left[e], eye.right = real.right[e], eye.up = real.up, eye.down = real.down;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const float u = real.middle[0] + real.unit * (eye.left + (eye.right - eye.left) * (x + 0.5f) / size) - 0.5f, v = real.middle[1] - real.unit * (eye.up - (eye.up - eye.down) * (y + 0.5f) / size) - 0.5f;
                const Picture& o = real.outside[e];
                const int ix = std::clamp(static_cast<int>(std::floor(u)), 0, o.width - 2), iy = std::clamp(static_cast<int>(std::floor(v)), 0, o.height - 2);
                const float ax = std::clamp(u - ix, 0.0f, 1.0f), ay = std::clamp(v - iy, 0.0f, 1.0f);
                for (int c = 0; c < 3; ++c)
                    p.at(x + e * size, y)[c] = static_cast<uint8_t>((o.at(ix, iy)[c] * (1 - ax) + o.at(ix + 1, iy)[c] * ax) * (1 - ay) + (o.at(ix, iy + 1)[c] * (1 - ax) + o.at(ix + 1, iy + 1)[c] * ax) * ay + 0.5f);
            }
    }
    return p;
}
void Company(cabin::Frame& f) {   // some others on the map
    const cabin::Blip some[] = {{35, 60, 0.2f, cabin::Blip::kSquad, true}, {-48, 42, -0.1f, cabin::Blip::kSquad, true}, {-95, -30, 0.5f, cabin::Blip::kFriend, true}, {20, -55, 0.0f, cabin::Blip::kFriend, false},
                                {110, 190, 2.8f, cabin::Blip::kEnemy, true}, {-60, 230, 3.4f, cabin::Blip::kEnemy, true}, {10, 145, 3.0f, cabin::Blip::kEnemy, false}, {23, 152, 2.6f, cabin::Blip::kEnemy, false},
                                {190, 420, 0, cabin::Blip::kGoal, false}};
    f.blips = static_cast<int>(std::size(some));
    for (int i = 0; i < f.blips; ++i)
        f.blip[i] = some[i];
}

int Look(int count, char** word) {   // <cabin.bin> <outside_left.bmp> <out.bmp> [name=value ...]
    Real real;
    Card card;
    if (count < 3 || !Load(word[0], word[1], real))
        return 1;
    std::map<std::string, std::string> given;
    for (int i = 3; i < count; ++i)
        if (const char* is = std::strchr(word[i], '='))
            given[std::string(word[i], static_cast<size_t>(is - word[i]))] = is + 1;
    const auto number = [&](const char* name, float otherwise) { return given.count(name) ? static_cast<float>(std::atof(given[name].c_str())) : otherwise; };
    const auto place = [&](const char* name, V3 otherwise) {
        if (given.count(name))
            std::sscanf(given[name].c_str(), "%f,%f,%f", &otherwise.x, &otherwise.y, &otherwise.z);
        return otherwise;
    };
    if (!Open(card, number("software", 0) > 0, D3D_FEATURE_LEVEL_11_0))
        return std::printf("no card\n"), 1;
    g_talk = true;
    if (!cabindraw::Make(card.device.p, real.view, Log))
        return std::printf("not made\n"), 1;
    const Texture outside[2] = {Upload(card, real.outside[0]), Upload(card, real.outside[1])};
    cabin::Frame f = Seated();
    Outsides(real, outside, f);
    Company(f);
    const V3 at = place("at", cabinplaces::kSeatEye);
    Q4 q = Facing(number("right", 0), number("up", 0), number("roll", 0));
    if (given.count("to")) {
        const V3 d = Unit(place("to", {}) - at);
        q = Facing(std::atan2(d.x, -d.z) / kDegree, std::asin(d.y) / kDegree);
    }
    Stand(f, at, q);
    const float t = std::tan(number("fov", 90) * 0.5f * kDegree);
    Field(f, t, t, t, t);
    f.flat = number("flat", 1), f.over = number("over", 0), f.dim = number("dim", 0), f.flash = number("flash", 0), f.alarm = number("alarm", 0), f.beat = number("beat", -1), f.light = number("light", 0.08f);
    f.seconds = number("seconds", 10), f.toyShown = number("toy", 1) > 0;
    f.shownUp = number("shown", f.shownUp), f.shownRight = f.shownUp * cabinplaces::kUpper.right / cabinplaces::kUpper.up;
    const V3 l = place("stickl", {}), r = place("stickr", {});
    f.stick[0][0] = l.x, f.stick[0][1] = l.y, f.stick[1][0] = r.x, f.stick[1][1] = r.y;
    cabinhands::Bones bones;
    cabinhands::Rig rig;
    f.pulled[0] = f.pulled[1] = number("pulled", 0);
    if (given.count("hands") && cabinhands::Make(real.view, rig, Log))
        Hands(f, rig, given["hands"], bones);
    const int size = static_cast<int>(number("size", 1200));
    const bool both = number("both", 0) > 0;
    const Texture to = MakeTarget(card, size * 2, size);
    if (!cabindraw::Draw(card.context.p, f, bones, Beside(to)))
        return std::printf("not drawn\n"), 1;
    const Picture all = Read(card, to);
    Picture one(both ? size * 2 : size, size);
    for (int y = 0; y < size; ++y)
        std::memcpy(one.at(0, y), all.at(0, y), static_cast<size_t>(one.width) * 4);
    WriteBmp(word[2], one);
    cabindraw::Drop();
    return 0;
}

// The pictures to look at, each both eyes side by side, or the left one alone and close.
int Pictures(int count, char** word) {   // <cabin.bin> <outside_left.bmp> <folder> [a part of the names wanted]
    Real real;
    Card card;
    if (count < 3 || !Load(word[0], word[1], real))
        return 1;
    const std::string folder = word[2], wanted = count > 3 ? word[3] : "";
    if (!Open(card, false, D3D_FEATURE_LEVEL_11_0) && !Open(card, true, D3D_FEATURE_LEVEL_11_0))
        return std::printf("no card\n"), 1;
    g_talk = true;
    if (!cabindraw::Make(card.device.p, real.view, Log))
        return std::printf("not made\n"), 1;
    const Texture outside[2] = {Upload(card, real.outside[0]), Upload(card, real.outside[1])};
    cabinhands::Rig rig;
    if (!cabinhands::Make(real.view, rig, Log))
        std::printf("no hands\n");
    int drawn = 0;
    // (fov 0: the pictures' own field, and the full view already in the target, as in the game.)
    const auto shot = [&](const char* name, const V3& at, const Q4& q, float fov, int size, bool both, const std::function<void(cabin::Frame&, cabinhands::Bones&)>& more = {}) {
        if (!wanted.empty() && std::string(name).find(wanted) == std::string::npos)
            return;
        cabin::Frame f = Seated();
        Outsides(real, outside, f);
        Company(f);
        Stand(f, at, q);
        const float t = std::tan(fov * 0.5f * kDegree);
        Field(f, t, t, t, t);
        cabinhands::Bones bones;
        if (more)
            more(f, bones);
        const Texture to = MakeTarget(card, size * 2, size);
        if (fov <= 0.0f)
            card.context->CopyResource(to.texture.p, Upload(card, FullView(real, f, size)).texture.p);
        if (!cabindraw::Draw(card.context.p, f, bones, Beside(to)))
            return void(std::printf("%s: not drawn\n", name));
        const Picture all = Read(card, to);
        Picture one(both ? size * 2 : size, size);
        for (int y = 0; y < size; ++y)
            std::memcpy(one.at(0, y), all.at(0, y), static_cast<size_t>(one.width) * 4);
        WriteBmp(folder + "\\draw_" + name + ".bmp", one);
        ++drawn;
    };
    const auto toward = [](const V3& from, const V3& to) {
        const V3 d = Unit(to - from);
        return Facing(std::atan2(d.x, -d.z) / kDegree, std::asin(d.y) / kDegree);
    };
    const V3 seat = cabinplaces::kSeatEye;
    shot("seat", seat, {}, 100, 1500, true);
    shot("left", seat, Facing(-45, 0), 100, 1500, false);
    shot("right", seat, Facing(45, 0), 100, 1500, false);
    shot("up", seat, Facing(0, 45), 100, 1500, false);
    shot("lap", seat, Facing(0, -55), 100, 1500, false);
    shot("behind", seat, Facing(150, 0), 100, 1500, false);
    shot("panel", seat, Facing(0, -12), 50, 1500, false);
    const V3 stick = cabinplaces::kStickGrip[1];
    shot("sticks", {0.80f, 2.00f, 0.56f}, toward({0.80f, 2.00f, 0.56f}, {0.80f, 1.66f, 0.22f}), 60, 1400, false);
    shot("stick", stick + V3{0.05f, 0.18f, 0.22f}, toward(stick + V3{0.05f, 0.18f, 0.22f}, stick), 50, 1400, false, [](cabin::Frame& f, cabinhands::Bones&) { f.stick[1][0] = 0.2f, f.stick[1][1] = 0.15f; });
    const V3 toy = cabinplaces::kToyHome.p + V3{0, 0.055f, 0};
    shot("toy", toy + V3{0.09f, 0.05f, 0.24f}, toward(toy + V3{0.09f, 0.05f, 0.24f}, toy), 45, 1400, false);
    const V3 lower = cabinplaces::kLower.middle, upper = cabinplaces::kUpper.middle;
    shot("lower", lower + V3{0.0f, 0.06f, 0.30f}, toward(lower + V3{0.0f, 0.06f, 0.30f}, lower), 60, 1400, false);
    shot("upper", upper + V3{0.03f, 0.0f, 0.30f}, toward(upper + V3{0.03f, 0.0f, 0.30f}, upper), 60, 1400, false);
    shot("wall", seat, Facing(60, -10), 40, 1400, false);
    shot("block", {0.72f, 2.25f, 0.52f}, Facing(-25, 20), 60, 1400, false);
    shot("alarm", seat, {}, 100, 1200, false, [](cabin::Frame& f, cabinhands::Bones&) { f.alarm = 1.0f, f.seconds = 10.4; });
    shot("shot", seat, {}, 100, 1200, false, [](cabin::Frame& f, cabinhands::Bones&) { f.flash = 1.0f; });
    // The hands: on the sticks, on the handles, round the toy, free.
    const auto hands = [&](const char* how) { return [&rig, how](cabin::Frame& f, cabinhands::Bones& b) { Hands(f, rig, how, b); }; };
    shot("hands", seat, Facing(0, -38), 100, 1500, true, hands("sticks"));
    shot("hands_seat", seat, {}, 100, 1500, true, hands("sticks"));
    shot("hands_sticks", {0.80f, 2.02f, 0.50f}, toward({0.80f, 2.02f, 0.50f}, {0.80f, 1.67f, 0.24f}), 70, 1500, false, hands("sticks"));
    shot("hands_monitor", {seat.x, seat.y, seat.z - 0.12f}, {}, 100, 1500, true, hands("monitor"));
    shot("hands_toy", seat, Facing(-14, -28), 70, 1500, false, hands("toy"));
    shot("hands_free", seat, Facing(0, -30), 80, 1500, false, hands("free"));
    // From the full view back into the seat, the hands on the handles, the two changes as cabinrules.cpp has them.
    const auto between = [](float v, float from, float to) {
        const float t = std::clamp((v - from) / (to - from), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    };
    int slide = 0;
    for (const float away : {0.050f, 0.075f, 0.095f, 0.140f, 0.220f, seat.z - upper.z}) {
        char name[16];
        std::snprintf(name, sizeof(name), "slide%d", slide++);
        shot(name, {upper.x, upper.y + (seat.y - upper.y) * std::min(1.0f, (away - 0.05f) / 0.17f), upper.z + away}, {}, 0, 1200, true, [&](cabin::Frame& f, cabinhands::Bones& b) {
            f.flat = between(away, 0.060f, cabinplaces::kUpper.up / f.shownUp), f.over = 1.0f - between(away, 0.057f, 0.102f);
            Hands(f, rig, "monitor", b);
        });
    }
    std::printf("%d pictures in %s\n", drawn, folder.c_str());
    cabindraw::Drop();
    return drawn ? 0 : 1;
}

// What it costs: the card's own clock round Draw, a few dozen times (other programs use the card too: the best ones count).
int Cost(int count, char** word) {   // <cabin.bin> <outside_left.bmp> [size]
    Real real;
    Card card;
    if (count < 2 || !Load(word[0], word[1], real) || !Open(card, false, D3D_FEATURE_LEVEL_11_0))
        return std::printf("no card\n"), 1;
    g_talk = true;
    const int size = count > 2 ? std::atoi(word[2]) : 2752;
    if (!cabindraw::Make(card.device.p, real.view, Log))
        return std::printf("not made\n"), 1;
    const Texture outside[2] = {Upload(card, real.outside[0]), Upload(card, real.outside[1])};
    const Texture to = MakeTarget(card, size * 2, size);
    ID3D11DeviceContext* c = card.context.p;
    constexpr int kRing = 4;   // (several under way at once, so that the card doesn't doze between them)
    struct Clock {
        Ref<ID3D11Query> disjoint, from, till;
        bool under = false;
    } ring[kRing];
    const D3D11_QUERY_DESC a{D3D11_QUERY_TIMESTAMP_DISJOINT, 0}, b{D3D11_QUERY_TIMESTAMP, 0}, s{D3D11_QUERY_PIPELINE_STATISTICS, 0};
    for (Clock& q : ring)
        card.device->CreateQuery(&a, q.disjoint.out()), card.device->CreateQuery(&b, q.from.out()), card.device->CreateQuery(&b, q.till.out());
    Ref<ID3D11Query> counted;
    card.device->CreateQuery(&s, counted.out());
    const V3 glass = cabinplaces::kUpper.middle;
    const struct {
        const char* name;
        V3 at;
        float right, up, flat;
    } ways[] = {{"straight ahead", cabinplaces::kSeatEye, 0, 0, 1}, {"to the left", cabinplaces::kSeatEye, -45, 0, 1}, {"down", cabinplaces::kSeatEye, 0, -45, 1},
                {"at the glass", {glass.x, glass.y, glass.z + 0.05f}, 0, 0, 0}, {"on the way", {glass.x, glass.y, glass.z + 0.18f}, 0, 0, 0.5f}, {"just back", {glass.x, glass.y, glass.z + 0.27f}, 0, 0, 1}};
    for (const auto& w : ways) {
        cabin::Frame f = Seated();
        Outsides(real, outside, f);
        Company(f);
        Stand(f, w.at, Facing(w.right, w.up));
        Field(f, 1.28f, 1.0f, 1.0f, 1.2f);
        f.flat = w.flat;
        cabinhands::Bones bones;
        std::vector<double> took, processor;
        const ULONGLONG started = GetTickCount64();
        for (int i = 0, n = 0; took.size() < 40 && n < 4000; ++n, i = (i + 1) % kRing) {
            Clock& q = ring[i];
            if (q.under) {
                D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
                UINT64 x = 0, y = 0;
                while (c->GetData(q.disjoint.p, &d, sizeof(d), 0) == S_FALSE)
                    Sleep(0);
                while (c->GetData(q.from.p, &x, sizeof(x), 0) == S_FALSE || c->GetData(q.till.p, &y, sizeof(y), 0) == S_FALSE)
                    Sleep(0);
                if (!d.Disjoint && d.Frequency && y > x && GetTickCount64() - started > (&w == ways ? 1500u : 100u))
                    took.push_back(1000.0 * static_cast<double>(y - x) / static_cast<double>(d.Frequency));
            }
            LARGE_INTEGER t0, t1, every;
            c->Begin(q.disjoint.p), c->End(q.from.p);
            QueryPerformanceCounter(&t0);
            cabindraw::Draw(c, f, bones, Beside(to));
            QueryPerformanceCounter(&t1), QueryPerformanceFrequency(&every);
            c->End(q.till.p), c->End(q.disjoint.p), c->Flush();
            q.under = true;
            processor.push_back(1000.0 * static_cast<double>(t1.QuadPart - t0.QuadPart) / static_cast<double>(every.QuadPart));
        }
        for (Clock& q : ring)
            q.under = false;
        std::sort(took.begin(), took.end()), std::sort(processor.begin(), processor.end());
        D3D11_QUERY_DATA_PIPELINE_STATISTICS n{};
        c->Begin(counted.p);
        cabindraw::Draw(c, f, bones, Beside(to));
        c->End(counted.p);
        while (c->GetData(counted.p, &n, sizeof(n), 0) == S_FALSE)
            Sleep(0);
        if (!took.empty())
            std::printf("%-15s %dx%d, both eyes: card %.2f ms at best, %.2f half of the time; processor %.2f ms; %.0f thousand triangles, %.2f looks a pixel\n", w.name, size, size, took[0],
                        took[took.size() / 2], processor[processor.size() / 2], static_cast<double>(n.IAPrimitives) / 1000.0, static_cast<double>(n.PSInvocations) / (2.0 * size * size));
    }
    cabindraw::Drop();
    return 0;
}

// ==== The checks ====

// ---- A small made-up cabin: a room of steel round the seat, both monitors, every one of the game's materials by its name. What moves is a cube each, in a
// colour of its own (the sticks red, the toy green, the hands blue), so that a picture says where it is.
struct Builder {
    struct Piece {
        std::string name;
        std::vector<cabinfile::Vertex> vertex;
        std::vector<uint32_t> index;
        std::vector<cabinfile::Section> section;
    };
    std::vector<Piece> piece;
    std::vector<cabinfile::Material> material;
    std::vector<cabinfile::Texture> texture;
    std::vector<std::vector<uint8_t>> pixels;
    std::vector<cabinfile::Bone> bone;

    int Paint(const char* name, uint32_t format, uint32_t width, uint32_t height, uint32_t mips, std::vector<uint8_t> bytes, bool srgb) {
        cabinfile::Texture t{};
        std::snprintf(t.name, sizeof(t.name), "%s", name);
        t.format = format, t.width = width, t.height = height, t.mips = mips, t.bytes = static_cast<uint32_t>(bytes.size()), t.srgb = srgb;
        texture.push_back(t), pixels.push_back(std::move(bytes));
        return static_cast<int>(texture.size()) - 1;
    }
    int Plain(const char* name, uint8_t r, uint8_t g, uint8_t b) {
        std::vector<uint8_t> p;
        for (int i = 0; i < 16 + 4 + 1; ++i)
            for (const uint8_t c : {r, g, b, uint8_t(255)})
                p.push_back(c);
        return Paint(name, DXGI_FORMAT_R8G8B8A8_UNORM, 4, 4, 3, std::move(p), true);
    }
    int Of(const char* name, int colour, int normal = -1, int gloss = -1, int light = -1) {
        for (size_t i = 0; i < material.size(); ++i)
            if (std::strcmp(material[i].name, name) == 0)
                return static_cast<int>(i);
        cabinfile::Material m{};
        std::snprintf(m.name, sizeof(m.name), "%s", name);
        m.colour = colour, m.normal = normal, m.gloss = gloss, m.light = light;
        m.tint[0] = m.tint[1] = m.tint[2] = m.tint[3] = 1.0f;
        material.push_back(m);
        return static_cast<int>(material.size()) - 1;
    }
    Piece& Begin(const char* name) {
        piece.push_back({});
        piece.back().name = name;
        return piece.back();
    }
    // A flat piece: its middle, half of its width and of its height; it looks where right x up points.
    static void Quad(Piece& p, int material, const V3& middle, const V3& right, const V3& up, uint8_t bone = 0) {
        if (p.section.empty() || p.section.back().material != material) {
            cabinfile::Section s{};
            s.material = material, s.firstIndex = static_cast<uint32_t>(p.index.size()), s.part = -1;
            p.section.push_back(s);
        }
        const V3 n = Unit(Cross(right, up)), t = Unit(right);
        const uint32_t first = static_cast<uint32_t>(p.vertex.size());
        for (int i = 0; i < 4; ++i) {
            const float x = i == 1 || i == 2 ? 1.0f : -1.0f, y = i > 1 ? 1.0f : -1.0f;
            const V3 at = middle + right * x + up * y;
            cabinfile::Vertex v{};
            v.at[0] = at.x, v.at[1] = at.y, v.at[2] = at.z, v.normal[0] = n.x, v.normal[1] = n.y, v.normal[2] = n.z;
            v.tangent[0] = t.x, v.tangent[1] = t.y, v.tangent[2] = t.z, v.tangent[3] = 1.0f;
            v.uv[0] = x * 0.5f + 0.5f, v.uv[1] = 0.5f - y * 0.5f, v.bone[0] = bone, v.weight[0] = 255, v.open = 1.0f;
            p.vertex.push_back(v);
        }
        for (const uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
            p.index.push_back(first + i);
        p.section.back().indexCount += 6;
    }
    // A box, looked at from outside (in: from inside).
    static void Box(Piece& p, int material, const V3& middle, const V3& half, bool in = false, uint8_t bone = 0) {
        const V3 x{half.x, 0, 0}, y{0, half.y, 0}, z{0, 0, half.z};
        const float s = in ? -1.0f : 1.0f;
        Quad(p, material, middle + z, x * s, y, bone), Quad(p, material, middle - z, x * -s, y, bone), Quad(p, material, middle + x, z * -s, y, bone);
        Quad(p, material, middle - x, z * s, y, bone), Quad(p, material, middle + y, x * s, z * -1.0f, bone), Quad(p, material, middle - y, x * s, z, bone);
    }
    void Bone(const char* name, int parent, const V3& at) {
        cabinfile::Bone b{};
        std::snprintf(b.name, sizeof(b.name), "%s", name);
        b.parent = parent;
        b.rest[0] = b.rest[5] = b.rest[10] = b.inverse[0] = b.inverse[5] = b.inverse[10] = 1.0f;
        b.rest[3] = at.x, b.rest[7] = at.y, b.rest[11] = at.z, b.inverse[3] = -at.x, b.inverse[7] = -at.y, b.inverse[11] = -at.z;
        bone.push_back(b);
    }
    std::vector<char> Bytes() const {   // as cabinfile.h says that it lies
        std::vector<char> out(sizeof(cabinfile::Head));
        cabinfile::Head h{};
        const auto put = [&](const void* data, size_t bytes) {
            out.resize((out.size() + 15) & ~size_t(15));
            const uint32_t at = static_cast<uint32_t>(out.size());
            out.insert(out.end(), static_cast<const char*>(data), static_cast<const char*>(data) + bytes);
            return at;
        };
        const auto list = [&](const auto& v) { return put(v.data(), v.size() * sizeof(v[0])); };
        std::vector<cabinfile::Mesh> meshes;
        for (const Piece& p : piece) {
            cabinfile::Mesh m{};
            std::snprintf(m.name, sizeof(m.name), "%s", p.name.c_str());
            m.vertexCount = static_cast<uint32_t>(p.vertex.size()), m.indexCount = static_cast<uint32_t>(p.index.size()), m.sectionCount = static_cast<uint32_t>(p.section.size());
            m.vertices = list(p.vertex), m.indices = list(p.index), m.sections = list(p.section);
            meshes.push_back(m);
        }
        std::vector<cabinfile::Texture> textures = texture;
        for (size_t i = 0; i < textures.size(); ++i)
            textures[i].at = list(pixels[i]);
        std::memcpy(h.magic, cabinfile::kMagic, sizeof(h.magic));
        h.version = cabinfile::kVersion;
        h.meshes = static_cast<uint32_t>(meshes.size()), h.meshAt = list(meshes), h.materials = static_cast<uint32_t>(material.size()), h.materialAt = list(material);
        h.textures = static_cast<uint32_t>(textures.size()), h.textureAt = list(textures), h.bones = static_cast<uint32_t>(bone.size()), h.boneAt = list(bone);
        h.bytes = static_cast<uint32_t>(out.size());
        std::memcpy(out.data(), &h, sizeof(h));
        return out;
    }
};
constexpr float kKnob = 0.10f;   // how far over its foot a stick's red cube sits
Builder MadeUp(bool moving = true, bool textures = true) {
    using cabinplaces::kLower;
    using cabinplaces::kUpper;
    Builder b;
    const int grey = textures ? b.Plain("grey", 128, 130, 128) : -1, red = b.Plain("red", 250, 10, 10), green = b.Plain("green", 10, 250, 10), blue = b.Plain("blue", 10, 10, 250);
    std::vector<uint8_t> block(8 * 4 + 8, 0), flat(16, 0);
    for (size_t i = 0; i < block.size(); i += 8)   // (BC1, eight by eight and four by four: one grey)
        block[i] = block[i + 2] = 0x10, block[i + 1] = block[i + 3] = 0x84;
    for (size_t i = 0; i < 16; i += 8)             // (BC5: straight up)
        flat[i] = flat[i + 1] = 128;
    const int small_ = textures ? b.Paint("block", DXGI_FORMAT_BC1_UNORM, 8, 8, 2, block, true) : -1, normal = textures ? b.Paint("flat", DXGI_FORMAT_BC5_UNORM, 4, 4, 1, flat, false) : -1;
    Builder::Piece& t = b.Begin("tank");
    const V3 middle{0.5f, 1.725f, 0.5f}, half{0.85f, 0.575f, 0.9f};
    Builder::Box(t, b.Of("Interior_Main", grey, normal, small_), middle, half, true);
    b.Of("Interior_Main+", small_, -1, small_, small_);
    Builder::Quad(t, b.Of("SreenButtons_Main", grey), {0.8f, 1.99f, 0.06f}, {0.2f, 0, 0}, {0, 0.29f, 0});
    Builder::Quad(t, b.Of("Turret_Main", small_), {0.0f, 1.6f, 0.3f}, {0.1f, 0, 0}, {0, 0.1f, 0});
    Builder::Box(t, b.Of("Plate", -1), {0.5f, 2.097f, 0.0675f}, {0.065f, 0.005f, 0.0625f});
    Builder::Quad(t, b.Of("PeriscopeGlass_Mainq", -1), {0.8f, 2.27f, 0.02f}, {0.10f, 0, 0}, {0, 0.025f, 0});
    Builder::Quad(t, b.Of("ViewfinderGlass", -1), {0.5f, 1.99f, 0.2f}, {0.03f, 0, 0}, {0, 0.03f, 0});
    Builder::Quad(t, b.Of("BlueLight", -1), {1.34f, 1.75f, 0.35f}, {0, 0, -0.05f}, {0, 0.08f, 0});
    int at = 0;
    for (const char* name : {"Glows", "Glows2", "Screen1_main", "Screen2_Main"})
        Builder::Quad(t, b.Of(name, grey, -1, -1, grey), {-0.2f + 0.1f * static_cast<float>(at++), 1.9f, 0.1f}, {0.03f, 0, 0}, {0, 0.02f, 0});
    Builder::Quad(t, b.Of("TopScreen1_Main", -1), kUpper.middle, {kUpper.right, 0, 0}, {0, kUpper.up, 0});
    Builder::Quad(t, b.Of("TopScreen2_Main", -1), kUpper.middle - V3{0, 0, 0.001f}, {kUpper.right, 0, 0}, {0, kUpper.up, 0});
    Builder::Quad(t, b.Of("BottomScreen1_Main", -1), kLower.middle, {kLower.right, 0, 0}, {0, kLower.up, 0});
    Builder::Quad(t, b.Of("BottomScreen2_Main", -1), kLower.middle - V3{0, 0, 0.001f}, {kLower.right, 0, 0}, {0, kLower.up, 0});
    Builder::Box(t, b.Of("Shell", -1), middle, half * 1.02f, true);
    if (!moving)
        return b;
    for (int s = 0; s < 2; ++s) {
        Builder::Piece& p = b.Begin(s ? "stickR" : "stickL");
        Builder::Box(p, b.Of("StickPaint", red), cabinplaces::kStickFoot[s] + V3{0, kKnob, 0}, {0.012f, 0.012f, 0.012f}, false, 0);
        Builder::Box(p, b.Of("Interior_Main", grey), cabinplaces::kStickFoot[s], {0.02f, 0.004f, 0.02f}, false, 1);
    }
    Builder::Box(b.Begin("toy"), b.Of("ToyDino_Mat", green), {0, 0.05f, 0}, {0.012f, 0.012f, 0.012f});
    Builder::Piece& arms = b.Begin("arms");
    for (int s = 0; s < 2; ++s) {
        const std::string side = s ? "Right" : "Left";
        const V3 hand{s ? 0.5f : -0.5f, 1.4f, 0.0f};
        const int first = static_cast<int>(b.bone.size());
        b.Bone((side + "ForeArm").c_str(), -1, hand + V3{0, 0, 0.25f}), b.Bone((side + "Hand").c_str(), first, hand);
        b.Bone((side + "HandMiddle1").c_str(), first + 1, hand - V3{0, 0, 0.08f}), b.Bone((side + "HandMiddle3").c_str(), first + 2, hand - V3{0, 0, 0.13f});
        Builder::Box(arms, b.Of("Gloves", blue, normal, small_), hand, {0.012f, 0.012f, 0.012f}, false, static_cast<uint8_t>(first + 1));
        Builder::Box(arms, b.Of("Sleeves", grey), hand + V3{0, 0, 0.4f}, {0.01f, 0.01f, 0.01f}, false, static_cast<uint8_t>(first));
        b.Of("Gloves+", -1, -1, small_), b.Of("Sleeves+", small_, -1, small_, small_);
    }
    return b;
}
cabinhands::Bones HandsAt(const Builder& b, const V3 (&hand)[2], const Q4& turn, bool left, bool right) {   // each arm moved whole, its hand's bone at `hand`
    cabinhands::Bones out;
    out.count = static_cast<int>(b.bone.size()), out.shown[0] = left, out.shown[1] = right;
    for (int i = 0; i < out.count; ++i) {
        const int s = i / 4;
        if (!out.shown[s])
            continue;
        const float* rest = b.bone[static_cast<size_t>(s) * 4 + 1].rest;
        const V3 from{rest[3], rest[7], rest[11]}, x = Turned(turn, {1, 0, 0}), y = Turned(turn, {0, 1, 0}), z = Turned(turn, {0, 0, 1}), p = hand[s] - Turned(turn, from);
        const float m[12] = {x.x, y.x, z.x, p.x, x.y, y.y, z.y, p.y, x.z, y.z, z.z, p.z};
        std::memcpy(out.m[i], m, sizeof(m));
    }
    return out;
}

// ---- Pictures of outside for the checks
Picture Grain(int width, int height, uint32_t seed) {   // no two pixels beside each other alike, no place like another
    Picture p(width, height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            for (int c = 0; c < 3; ++c) {
                seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
                const int wave = 128 + static_cast<int>(70.0 * std::sin(x * 0.031 * (c + 1) + y * 0.017));
                p.at(x, y)[c] = static_cast<uint8_t>(std::clamp(wave + static_cast<int>(seed % 97) - 48, 2, 253));
            }
    return p;
}
constexpr int kPatches = 24;
void PatchColour(int x, int y, uint8_t (&c)[3]) { c[0] = static_cast<uint8_t>(90 + x * 6), c[1] = static_cast<uint8_t>(230 - y * 6), c[2] = static_cast<uint8_t>((x + y) % 2 ? 210 : 100); }
Picture Patches(int side) {
    Picture p(side, side);
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) {
            uint8_t c[3];
            PatchColour(x * kPatches / side, y * kPatches / side, c);
            std::memcpy(p.at(x, y), c, 3);
        }
    return p;
}
Picture One(int side, uint8_t r, uint8_t g, uint8_t b) {
    Picture p(side, side);
    for (size_t i = 0; i < p.rgba.size(); i += 4)
        p.rgba[i] = r, p.rgba[i + 1] = g, p.rgba[i + 2] = b;
    return p;
}

// ---- Looking at pictures
struct Apart {
    int most = 0, over = 0;   // the greatest difference, and how many pixels differ by more than what is allowed
    double mean = 0.0;
};
Apart Differ(const Picture& a, const Picture& b, int allowed, bool swapped = false) {   // swapped: b has blue first
    Apart d;
    if (a.width != b.width || a.height != b.height)
        return {255, a.width * a.height, 255.0};
    for (size_t i = 0; i < a.rgba.size(); i += 4) {
        int most = 0;
        for (int c = 0; c < 3; ++c) {
            const int off = std::abs(a.rgba[i + c] - b.rgba[i + (swapped ? 2 - c : c)]);
            most = std::max(most, off), d.mean += off;
        }
        d.most = std::max(d.most, most), d.over += most > allowed;
    }
    d.mean /= static_cast<double>(a.rgba.size()) * 0.75;
    return d;
}
// The same frame drawn twice: a card gives a few pixels in ten thousand, at the edges of triangles, another value by a step or two each time.
bool Same(const Apart& d, const Picture& p) { return d.most <= 12 && d.over * 2000 <= p.width * p.height; }
double Mean(const Picture& p, int c = -1) {
    double sum = 0.0;
    for (size_t i = 0; i < p.rgba.size(); i += 4)
        sum += c >= 0 ? p.rgba[i + c] : (p.rgba[i] + p.rgba[i + 1] + p.rgba[i + 2]) / 3.0;
    return sum / (p.rgba.size() / 4.0);
}
// Where the pixels of one colour are, in one eye's half: their middle, how many. c: which colour stands out.
struct Spot {
    float x = 0.0f, y = 0.0f;
    int count = 0;
};
Spot Find(const Picture& both, int e, int c) {
    Spot s;
    const int half = both.width / 2;
    double x_ = 0.0, y_ = 0.0;
    for (int y = 0; y < both.height; ++y)
        for (int x = 0; x < half; ++x) {
            const uint8_t* p = both.at(x + e * half, y);
            const int other = std::max(p[(c + 1) % 3], p[(c + 2) % 3]);
            if (p[c] > 24 && p[c] > other * 3)
                x_ += x + 0.5, y_ += y + 0.5, ++s.count;
        }
    if (s.count)
        s.x = static_cast<float>(x_ / s.count), s.y = static_cast<float>(y_ / s.count);
    return s;
}
// A place in the cabin to a pixel of an eye's picture: by the eye's pose and its tangents, nothing of the drawing's own.
bool PixelOf(const cabin::Eye& eye, const V3& at, int width, int height, float& x, float& y) {
    const Q4 back{-eye.pose.q.x, -eye.pose.q.y, -eye.pose.q.z, eye.pose.q.w};
    const V3 p = Turned(back, at - eye.pose.p);
    if (p.z > -0.02f)
        return false;
    x = (p.x / -p.z - eye.left) / (eye.right - eye.left) * width, y = (eye.up - p.y / -p.z) / (eye.up - eye.down) * height;
    return x >= 0.0f && y >= 0.0f && x < width && y < height;
}
Picture Drawn(Card& card, const cabin::Frame& f, int side, const cabinhands::Bones& bones = {}) {
    const Texture to = MakeTarget(card, side * 2, side);
    Clear(card, to, 1, 0, 1);
    return cabindraw::Draw(card.context.p, f, bones, Beside(to)) ? Read(card, to) : Picture(side * 2, side);
}
void Square(cabin::Frame& f, float t) { Field(f, t, t, t, t); }
void Fill(cabin::Frame& f, const Texture (&outside)[2]) {   // the outside's pictures in the eyes' own fields
    for (int e = 0; e < 2; ++e) {
        cabin::Outside& o = f.outside[e];
        o.view = outside[e].view.p, o.u0 = o.v0 = 0.0f, o.u1 = o.v1 = 1.0f;
        o.left = f.eye[e].left, o.right = f.eye[e].right, o.up = f.eye[e].up, o.down = f.eye[e].down;
    }
}

// ---- The window: the full view, pixel for pixel
void CheckWindow(Card& card) {
    const V3 before = cabinplaces::kUpper.middle + V3{0, 0, 0.05f};
    constexpr int kWide = 620, kHigh = 580;
    const Picture grain[2] = {Grain(kWide, kHigh, 77u), Grain(kWide, kHigh, 991u)};
    Picture beside(kWide * 2, kHigh);
    for (int e = 0; e < 2; ++e)
        for (int y = 0; y < kHigh; ++y)
            std::memcpy(beside.at(e * kWide, y), grain[e].at(0, y), static_cast<size_t>(kWide) * 4);
    const Texture two[2] = {Upload(card, grain[0]), Upload(card, grain[1])}, one = Upload(card, beside), linear = Upload(card, beside, true);
    const Texture to = MakeTarget(card, kWide * 2, kHigh);
    const struct {
        const char* name;
        float out, in, up, down;
        Q4 turn;
        int how;   // 0 a texture for each eye, 1 one for both, 2 one for both that gives linear light
    } ways[] = {{"the window is the full view, pixel for pixel", 1.0f, 1.0f, 1.0f, 1.0f, {}, 0},
                {"the same with a headset's field, its middle off the picture's", 1.35f, 1.05f, 1.02f, 1.28f, {}, 0},
                {"the same out of one picture of both eyes", 1.35f, 1.05f, 1.02f, 1.28f, {}, 1},
                {"the same out of an _SRGB picture", 1.35f, 1.05f, 1.02f, 1.28f, {}, 2},
                {"the same with the head turned and the cameras with it", 1.20f, 1.00f, 1.00f, 1.10f, Facing(7, -5, 4), 1}};
    for (const auto& w : ways) {
        cabin::Frame f = Seated();
        f.flat = 0.0f, f.lookUp = 0.2f;   // (where the gun points is nothing to a window)
        Stand(f, before, w.turn), Field(f, w.out, w.in, w.up, w.down), Fill(f, two);
        for (int e = 0; e < 2; ++e) {
            f.outside[e].turn = w.turn;
            if (w.how)
                f.outside[e].view = (w.how == 2 ? linear : one).view.p, f.outside[e].u0 = 0.5f * e, f.outside[e].u1 = 0.5f * e + 0.5f;
        }
        const bool drawn = cabindraw::Draw(card.context.p, f, {}, Beside(to));
        const Apart d = Differ(Read(card, to), beside, 2);
        Check(drawn && d.over == 0, w.name, "drawn %d, %d of %d pixels off by more than 2 of 255, %d at the most", drawn, d.over, kWide * 2 * kHigh, d.most);
    }
    // No jump as the window begins to be a screen, and as it is one.
    cabin::Frame f = Seated();
    Stand(f, before, {}), Square(f, 1.0f), Fill(f, two);
    const Picture soft[2] = {One(64, 120, 130, 140), One(64, 120, 130, 140)};
    const Texture plain[2] = {Upload(card, soft[0]), Upload(card, soft[1])};
    Fill(f, plain);
    const auto at = [&](float flat, float away) {
        f.flat = flat;
        Stand(f, cabinplaces::kUpper.middle + V3{0, 0, away}, {});
        return Drawn(card, f, 300);
    };
    const Apart in = Differ(at(0.0f, 0.06f), at(0.004f, 0.06f), 6), out = Differ(at(0.996f, 0.2f), at(1.0f, 0.2f), 6);
    Check(in.over < 40 && out.over < 40, "no jump where the window becomes a screen", "%d and %d pixels off by more than 6, %d and %d at the most", in.over, out.over, in.most, out.most);
}

// ---- The screen: the left eye's picture, its middle where the gun points, the same for both eyes
void CheckScreen(Card& card) {
    const Texture outside[2] = {Upload(card, Patches(kPatches * 40)), Upload(card, One(64, 255, 0, 255))};
    constexpr int kSide = 900;
    for (const auto& [name, lookUp, lookRight] : {std::tuple{"the screen shows the left eye's picture, each place where it belongs, to both eyes", 0.0f, 0.0f},
                                                  std::tuple{"the same with the gun up and to the left", 0.16f, -0.22f}}) {
        cabin::Frame f = Seated();
        Stand(f, cabinplaces::kSeatEye + V3{0.06f, -0.03f, -0.12f}, Facing(-6, -4, 5)), Square(f, 0.8f), Fill(f, outside);
        for (cabin::Outside& o : f.outside)
            o.left = o.down = -1.2f, o.right = o.up = 1.2f;
        f.lookUp = lookUp, f.lookRight = lookRight, f.shownRight = 0.5f, f.shownUp = 0.5f * cabinplaces::kUpper.up / cabinplaces::kUpper.right;
        const Picture p = Drawn(card, f, kSide);
        int looked = 0, wrong = 0, most = 0;
        for (int py = 0; py < kPatches; ++py)
            for (int px = 0; px < kPatches; ++px) {
                // The patch's middle as a direction (x right, y up, -z ahead), from there back by the gun's turn onto the glass.
                const V3 d{(px + 0.5f) * 0.1f - 1.2f, 1.2f - (py + 0.5f) * 0.1f, -1.0f};
                const V3 g = Turned(About({1, 0, 0}, -lookUp), Turned(About({0, 1, 0}, lookRight), d));
                const float gx = g.x / -g.z / f.shownRight, gy = g.y / -g.z / f.shownUp;
                if (std::fabs(gx) > 0.85f || std::fabs(gy) > 0.85f)
                    continue;
                uint8_t c[3];
                PatchColour(px, py, c);
                for (int e = 0; e < 2; ++e) {
                    float x, y;
                    if (!PixelOf(f.eye[e], cabinplaces::kUpper.middle + V3{gx * cabinplaces::kUpper.right, gy * cabinplaces::kUpper.up, 0}, kSide, kSide, x, y))
                        continue;
                    const uint8_t* s = p.at(static_cast<int>(x) + e * kSide, static_cast<int>(y));
                    const int off = std::max({std::abs(s[0] - c[0]), std::abs(s[1] - c[1]), std::abs(s[2] - c[2])});
                    ++looked, wrong += off > 6, most = std::max(most, off);
                }
            }
        Check(looked > 80 && wrong == 0, name, "%d of %d patches off, by %d at the most", wrong, looked, most);
    }
    // The game's green signs are the monitor's: none in the vision block's glass, which shows the same picture; a dark post there is still one.
    {
        Picture signs = One(1400, 150, 160, 170);
        for (int y = 0; y < 1400; ++y)
            for (int x = 0; x < 1400; ++x)
                if (x % 40 < 4 || y % 40 < 4)
                    signs.at(x, y)[0] = 100, signs.at(x, y)[1] = 255, signs.at(x, y)[2] = 160;
                else if (x >= 725 && x < 735)
                    signs.at(x, y)[0] = 10, signs.at(x, y)[1] = 36, signs.at(x, y)[2] = 28;
        const Texture green[2] = {Upload(card, signs), Upload(card, signs)};
        cabin::Frame f = Seated();
        Stand(f, {0.8f, 2.285f, 0.12f}, {}), Square(f, 0.8f), Fill(f, green);   // (close to it, over the panel's upper edge)
        for (cabin::Outside& o : f.outside)
            o.left = o.down = -1.2f, o.right = o.up = 1.2f;
        const Picture p = Drawn(card, f, kSide);
        float x0, y0, x1, y1;
        const bool seen = PixelOf(f.eye[0], {0.77f, 2.291f, 0.02f}, kSide, kSide, x0, y0) && PixelOf(f.eye[0], {0.83f, 2.280f, 0.02f}, kSide, kSide, x1, y1);
        int left = 0, all = 0, light = 0, dark = 0;
        for (int y = static_cast<int>(y0); seen && y < static_cast<int>(y1); ++y)
            for (int x = static_cast<int>(x0); x < static_cast<int>(x1); ++x) {
                const uint8_t* c = p.at(x, y);
                ++all, light += c[1] > 110, dark += c[1] < 70, left += c[1] > std::max(c[0], c[2]) * 1.12 && c[1] > 70;
            }
        Check(seen && all > 10000 && light > all * 0.9 && left < all / 200, "the game's green signs don't show in the vision blocks", "%d of %d pixels green, %d bright", left, all, light);
        Check(dark > all / 100 && dark < all / 20, "a dark post does", "%d of %d pixels dark", dark, all);
    }
    // Past the picture's edge: dark glass, nothing drawn out.
    cabin::Frame f = Seated();
    Square(f, 0.8f);
    const Texture white[2] = {Upload(card, One(64, 255, 255, 255)), Upload(card, One(64, 255, 255, 255))};
    Fill(f, white);
    for (cabin::Outside& o : f.outside)
        o.left = o.down = -0.2f, o.right = o.up = 0.2f;
    f.lookUp = 0.0f, f.shownRight = 0.5f, f.shownUp = 0.375f;
    const Picture p = Drawn(card, f, kSide);
    float x, y, x2, y2;
    PixelOf(f.eye[0], cabinplaces::kUpper.middle, kSide, kSide, x, y);
    PixelOf(f.eye[0], cabinplaces::kUpper.middle + V3{cabinplaces::kUpper.right * 0.7f, 0, 0}, kSide, kSide, x2, y2);
    const uint8_t *in = p.at(static_cast<int>(x), static_cast<int>(y)), *past = p.at(static_cast<int>(x2), static_cast<int>(y2));
    Check(in[1] > 240 && past[1] < 40, "past the outside picture's edge the glass is dark", "%d inside, %d past it", in[1], past[1]);
}

// ---- What moves stands where the frame says
void CheckThings(Card& card, const Builder& made) {
    constexpr int kSide = 900;
    const Texture outside[2] = {Upload(card, One(64, 128, 128, 128)), Upload(card, One(64, 128, 128, 128))};
    cabin::Frame f = Seated();
    Stand(f, {0.8f, 2.10f, 0.62f}, Facing(-4, -32, 3)), Field(f, 1.25f, 1.0f, 1.0f, 1.2f), Fill(f, outside);
    const auto near_ = [&](const Picture& p, int colour, const V3& at, float allowed, char (&why)[200]) {
        bool good = true;
        for (int e = 0; e < 2; ++e) {
            const Spot s = Find(p, e, colour);
            float x = 0, y = 0;
            const bool in = PixelOf(f.eye[e], at, kSide, kSide, x, y);
            if (!in || s.count < 20 || std::hypot(s.x - x, s.y - y) > allowed) {
                std::snprintf(why, sizeof(why), "eye %d: %d pixels about (%.1f, %.1f), it belongs at (%.1f, %.1f)", e, s.count, s.x, s.y, x, y);
                good = false;
            }
        }
        return good;
    };
    char why[200] = "";
    // The sticks, each alone (the other one leans out of sight behind nothing: only one is red at a time by its place in the picture's half).
    f.toyShown = false;
    for (int s = 0; s < 2; ++s)
        for (const auto& [name, right, away] : {std::tuple{"upright", 0.0f, 0.0f}, std::tuple{"leaned to the right and away", 0.25f, 0.18f}, std::tuple{"leaned to the left and back", -0.28f, -0.10f}}) {
            f.stick[s][0] = right, f.stick[s][1] = away;
            f.stick[1 - s][0] = f.stick[1 - s][1] = 0.0f;
            const float all = std::hypot(right, away);
            const V3 top = all > 0 ? V3{right / all * std::sin(all), std::cos(all), -away / all * std::sin(all)} : V3{0, 1, 0};
            Picture p = Drawn(card, f, kSide);
            // (The other stick's red cube: taken out of the picture by its own place.)
            const V3 other = cabinplaces::kStickFoot[1 - s] + V3{0, kKnob, 0};
            for (int e = 0; e < 2; ++e) {
                float x, y;
                if (PixelOf(f.eye[e], other, kSide, kSide, x, y))
                    for (int v = std::max(0, static_cast<int>(y) - 40); v < std::min(kSide, static_cast<int>(y) + 40); ++v)
                        for (int u = std::max(0, static_cast<int>(x) - 40); u < std::min(kSide, static_cast<int>(x) + 40); ++u)
                            std::memset(p.at(u + e * kSide, v), 0, 3);
            }
            Check(near_(p, 0, cabinplaces::kStickFoot[s] + top * kKnob, 5.0f, why), (std::string(s ? "the right stick " : "the left stick ") + name).c_str(), "%s", why);
        }
    f.toyShown = true, f.toy = {Facing(35, 20, 50), {0.72f, 1.92f, 0.25f}};
    Check(near_(Drawn(card, f, kSide), 1, f.toy.p + Turned(f.toy.q, {0, 0.05f, 0}), 5.0f, why), "the toy where the frame has it", "%s", why);
    f.toyShown = false;
    Check(Find(Drawn(card, f, kSide), 0, 1).count == 0, "no toy when it isn't shown");
    const V3 hand[2] = {{0.70f, 1.80f, 0.22f}, {0.92f, 1.86f, 0.18f}};
    Check(near_(Drawn(card, f, kSide, HandsAt(made, hand, Facing(20, 10, 30), true, false)), 2, hand[0], 5.0f, why), "the left hand alone where its bone is", "%s", why);
    Check(near_(Drawn(card, f, kSide, HandsAt(made, hand, Facing(-20, 10, -30), false, true)), 2, hand[1], 5.0f, why), "the right hand alone where its bone is", "%s", why);
    const Picture bare = Drawn(card, f, kSide);
    const Apart d = Differ(bare, Drawn(card, f, kSide, HandsAt(made, hand, {}, false, false)), 2);
    Check(Same(d, bare), "hands not shown aren't there, nor their shade", "%d pixels off by more than 2, %d at the most", d.over, d.most);
}

// ---- The map
void CheckMap(Card& card) {
    constexpr int kSide = 1000;
    const Texture outside[2] = {Upload(card, One(64, 128, 128, 128)), Upload(card, One(64, 128, 128, 128))};
    cabin::Frame f = Seated();
    f.toyShown = false;
    const cabinplaces::Glass& g = cabinplaces::kLower;
    Stand(f, g.middle + V3{0, 0, 0.30f}, {}), Square(f, 0.6f), Fill(f, outside);
    const auto look = [&](const Picture& p, float right, float up) {   // on the glass, half its height is 1
        float x = 0, y = 0;
        PixelOf(f.eye[0], g.middle + V3{right * g.up, up * g.up, 0}, kSide, kSide, x, y);
        const uint8_t* c = p.at(std::clamp(static_cast<int>(x), 0, kSide - 1), std::clamp(static_cast<int>(y), 0, kSide - 1));
        return std::array<int, 3>{c[0], c[1], c[2]};
    };
    const Picture empty = Drawn(card, f, kSide);
    f.mapMetres = 200.0f;
    f.blip[0] = {100, 120, 0.5f, cabin::Blip::kEnemy, true}, f.blip[1] = {-90, 60, 0.0f, cabin::Blip::kSquad, true}, f.blip[2] = {-3000, -20, 0.0f, cabin::Blip::kEnemy, true};
    f.blips = 3;
    const Picture p = Drawn(card, f, kSide);
    const auto enemy = look(p, 0.5f, 0.6f), squad = look(p, -0.45f, 0.3f), nothing = look(empty, 0.5f, 0.6f);
    Check(enemy[0] > 200 && enemy[0] > enemy[1] + 60 && enemy[1] > enemy[2] + 40, "an enemy on the map: orange, where it is", "%d %d %d", enemy[0], enemy[1], enemy[2]);
    Check(squad[2] > 200 && squad[2] > squad[0] + 100, "one of the squad: blue, where it is", "%d %d %d", squad[0], squad[1], squad[2]);
    Check(nothing[0] < 40 && nothing[1] < 60, "nothing where nobody is", "%d %d %d", nothing[0], nothing[1], nothing[2]);
    int far_ = 0;
    for (int i = 0; i < 60; ++i) {   // (3000 metres to the left: at the map's left edge, still on the glass)
        const auto c = look(p, -g.right / g.up + 0.002f * static_cast<float>(i) + 0.02f, -20.0f / 3000.0f * (g.right / g.up));
        far_ += c[0] > c[2] + 40 && c[0] > c[1] + 20;
    }
    Check(far_ > 5, "one farther than the map reaches: at its edge", "%d orange points there", far_);
    f.blips = cabin::kMostBlips + 1000;
    for (cabin::Blip& b : f.blip)
        b = {std::nanf(""), 1e30f, 0, cabin::Blip::kEnemy, true};
    Check(Mean(Drawn(card, f, kSide)) > 1.0, "too many marks, and such without a place");
}

// ---- Light and dark
void CheckLight(Card& card) {
    constexpr int kSide = 500;
    const Texture outside[2] = {Upload(card, One(64, 150, 160, 170)), Upload(card, One(64, 150, 160, 170))};
    cabin::Frame f = Seated();
    Square(f, 1.0f), Fill(f, outside);
    f.seconds = 10.0;
    const Picture still = Drawn(card, f, kSide);
    f.dim = 1.0f;
    const Picture dark = Drawn(card, f, kSide);
    Check(Differ(dark, One(kSide, 0, 0, 0), 0).mean == 255.0 && *std::max_element(dark.rgba.begin(), dark.rgba.end()) == 255 && Mean(dark) <= 1.0, "dim 1 is black, the monitors too", "%.2f in the mean", Mean(dark));
    f.dim = 0.5f;
    const double half = Mean(Drawn(card, f, kSide));
    Check(half > 5.0 && half < Mean(still) * 0.8, "dim 0.5 lies between", "%.1f of %.1f", half, Mean(still));
    f.dim = 0.0f, f.light = 0.30f;
    const Picture darker = Drawn(card, f, kSide);
    f.light = 1.0f;
    const auto top = [](const Picture& p) { return static_cast<int>(*std::max_element(p.rgba.begin(), p.rgba.end())); };
    size_t shown = 0, same = 0;   // the monitor's pixels, which no lamp lights
    for (size_t i = 0; i < still.rgba.size(); i += 4) {
        const bool screen = still.rgba[i] == 150 && still.rgba[i + 1] == 160 && still.rgba[i + 2] == 170;
        shown += screen, same += screen && darker.rgba[i] == 150 && darker.rgba[i + 1] == 160 && darker.rgba[i + 2] == 170;
    }
    Check(Mean(darker) < Mean(still) * 0.9 && Mean(darker) > Mean(still) * 0.3, "lit by less than half: the cabin darker", "%.1f of %.1f in the mean, the brightest %d of %d", Mean(darker),
          Mean(still), top(darker), top(still));
    Check(shown > 100 && same == shown, "and the monitor's picture as it was", "%zu of its %zu pixels", same, shown);
    f.flash = 1.0f;
    const Picture shot = Drawn(card, f, kSide);
    Check(Mean(shot) > Mean(still) * 1.08, "a shot lights the cabin", "%.1f after %.1f", Mean(shot), Mean(still));
    f.flash = 0.0f, f.alarm = 1.0f;
    double red = 0.0;
    for (int i = 0; i < 8; ++i)   // (it pulses)
        f.seconds = 10.0 + 0.1 * i, red = std::max(red, Mean(Drawn(card, f, kSide), 0));
    Check(red > Mean(still, 0) + 1.0, "the red lamp lights it red", "%.2f after %.2f", red, Mean(still, 0));
    // The full view over it: all of it, nothing of it, half.
    f = Seated(), Square(f, 1.0f), Fill(f, outside);
    const Texture to = MakeTarget(card, kSide * 2, kSide);
    const Picture before = Grain(kSide * 2, kSide, 5u);
    const auto over = [&](float share) {
        const Texture from = Upload(card, before);
        card.context->CopyResource(to.texture.p, from.texture.p);
        f.over = share;
        return cabindraw::Draw(card.context.p, f, {}, Beside(to));
    };
    const bool whole = over(1.0f);
    const int kept = Differ(Read(card, to), before, 0).most;
    over(0.5f);
    const Picture mixed = Read(card, to);
    f.over = 0.0f;
    const Picture alone = Drawn(card, f, kSide);
    Picture mean = before;
    for (size_t i = 0; i < mean.rgba.size(); ++i)
        mean.rgba[i] = static_cast<uint8_t>((before.rgba[i] + alone.rgba[i] + 1) / 2);
    const Apart d = Differ(mixed, mean, 2);
    Check(whole && kept == 0, "over 1: only the full view, untouched", "%d off", kept);
    Check(Same(d, mixed), "over 0.5: half of each", "%d pixels off by more than 2, %d at the most", d.over, d.most);
}

// ---- Every kind of target
void CheckTargets(Card& card) {
    constexpr int kSide = 400;
    const Texture outside[2] = {Upload(card, Patches(480)), Upload(card, Patches(480))};
    cabin::Frame f = Seated();
    Square(f, 1.0f), Fill(f, outside);
    const Picture right = Drawn(card, f, kSide);
    const struct {
        const char* name;
        DXGI_FORMAT format, seen;
        bool toLinear, swapped;
    } ways[] = {{"an _SRGB target", DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, true, false},
                {"a typeless one seen plain", DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, false, false},
                {"a typeless one seen as _SRGB", DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, true, false},
                {"one with blue first (nothing to copy to)", DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM, false, true},
                {"the same as _SRGB", DXGI_FORMAT_B8G8R8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB, true, true}};
    for (const auto& w : ways) {
        const Texture to = MakeTarget(card, kSide * 2, kSide, w.format, w.seen);
        const bool drawn = to.target && cabindraw::Draw(card.context.p, f, {}, Beside(to, w.toLinear));
        const Apart d = Differ(right, Read(card, to), 2, w.swapped);
        Check(drawn && Same(d, right), w.name, "drawn %d, %d pixels off by more than 2, %d at the most", drawn, d.over, d.most);
    }
    // The eyes' parts anywhere in it, of other sizes: nothing round them is touched.
    const Texture to = MakeTarget(card, 1000, 700);
    Clear(card, to, 1, 0, 1);
    cabindraw::Target parts;
    parts.view = to.target.p, parts.eye[0] = {20, 30, kSide, kSide}, parts.eye[1] = {500, 200, 320, 480};
    const bool drawn = cabindraw::Draw(card.context.p, f, {}, parts);
    const Picture p = Read(card, to);
    int wrong = 0, touched = 0;
    for (int y = 0; y < 700; ++y)
        for (int x = 0; x < 1000; ++x) {
            const uint8_t* c = p.at(x, y);
            const bool clear = c[0] == 255 && c[1] == 0 && c[2] == 255;
            if (x >= 20 && x < 20 + kSide && y >= 30 && y < 30 + kSide) {
                const uint8_t* r = right.at(x - 20, y - 30);
                wrong += std::abs(c[0] - r[0]) > 2 || std::abs(c[1] - r[1]) > 2 || std::abs(c[2] - r[2]) > 2;
            } else if (x >= 500 && x < 820 && y >= 200 && y < 680) {
                wrong += clear;
            } else {
                touched += !clear;
            }
        }
    Check(drawn && wrong * 2000 <= kSide * kSide && !touched, "each eye's part where the target has it, nothing round them", "drawn %d, %d wrong inside, %d touched outside", drawn, wrong, touched);
}

// ---- The context as it was found
struct State {
    std::vector<std::pair<std::string, uint64_t>> is;
    void Put(const std::string& name, uint64_t v) { is.push_back({name, v}); }
    template <class T>
    void Take(const std::string& name, T* p) {
        Put(name, reinterpret_cast<uintptr_t>(p));
        if (p)
            p->Release();
    }
};
State StateOf(ID3D11DeviceContext* c, bool eleven) {
    State s;
    const auto bits = [](float f) { uint32_t u; std::memcpy(&u, &f, 4); return static_cast<uint64_t>(u); };
    Ref<ID3D11DeviceContext1> c1;
    c->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(c1.out()));
    ID3D11InputLayout* layout = nullptr;
    c->IAGetInputLayout(&layout), s.Take("input layout", layout);
    D3D11_PRIMITIVE_TOPOLOGY topology;
    c->IAGetPrimitiveTopology(&topology), s.Put("topology", topology);
    ID3D11Buffer* b[32] = {};
    UINT stride[32] = {}, offset[32] = {}, first[32] = {}, many[32] = {};
    const UINT streams = eleven ? 32 : 16;
    c->IAGetVertexBuffers(0, streams, b, stride, offset);
    for (UINT i = 0; i < streams; ++i)
        s.Take("vertex buffer " + std::to_string(i), b[i]), s.Put("its stride", stride[i]), s.Put("its offset", offset[i]);
    DXGI_FORMAT format;
    UINT at;
    ID3D11Buffer* index = nullptr;
    c->IAGetIndexBuffer(&index, &format, &at), s.Take("index buffer", index), s.Put("its format", format), s.Put("its offset", at);
    ID3D11VertexShader* vs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11ComputeShader* cs = nullptr;
    c->VSGetShader(&vs, nullptr, nullptr), c->HSGetShader(&hs, nullptr, nullptr), c->DSGetShader(&ds, nullptr, nullptr), c->GSGetShader(&gs, nullptr, nullptr);
    c->PSGetShader(&ps, nullptr, nullptr), c->CSGetShader(&cs, nullptr, nullptr);
    s.Take("vertex shader", vs), s.Take("hull shader", hs), s.Take("domain shader", ds), s.Take("geometry shader", gs), s.Take("pixel shader", ps), s.Take("compute shader", cs);
    const char* stage[6] = {"vertex", "hull", "domain", "geometry", "pixel", "compute"};
    for (int g = 0; g < 6; ++g) {
        ID3D11Buffer* k[14] = {};
        std::memset(first, 0, sizeof(first)), std::memset(many, 0, sizeof(many));
        if (c1) {
            const auto get = g == 0 ? &ID3D11DeviceContext1::VSGetConstantBuffers1 : g == 1 ? &ID3D11DeviceContext1::HSGetConstantBuffers1 : g == 2 ? &ID3D11DeviceContext1::DSGetConstantBuffers1
                             : g == 3 ? &ID3D11DeviceContext1::GSGetConstantBuffers1 : g == 4 ? &ID3D11DeviceContext1::PSGetConstantBuffers1 : &ID3D11DeviceContext1::CSGetConstantBuffers1;
            (c1.p->*get)(0, 14, k, first, many);
        } else {
            const auto get = g == 0 ? &ID3D11DeviceContext::VSGetConstantBuffers : g == 1 ? &ID3D11DeviceContext::HSGetConstantBuffers : g == 2 ? &ID3D11DeviceContext::DSGetConstantBuffers
                             : g == 3 ? &ID3D11DeviceContext::GSGetConstantBuffers : g == 4 ? &ID3D11DeviceContext::PSGetConstantBuffers : &ID3D11DeviceContext::CSGetConstantBuffers;
            (c->*get)(0, 14, k);
        }
        for (int i = 0; i < 14; ++i)
            s.Take(std::string(stage[g]) + " constants " + std::to_string(i), k[i]), s.Put("from", k[i] ? first[i] : 0), s.Put("so many", k[i] ? many[i] : 0);
        ID3D11ShaderResourceView* v[128] = {};
        const auto views = g == 0 ? &ID3D11DeviceContext::VSGetShaderResources : g == 1 ? &ID3D11DeviceContext::HSGetShaderResources : g == 2 ? &ID3D11DeviceContext::DSGetShaderResources
                           : g == 3 ? &ID3D11DeviceContext::GSGetShaderResources : g == 4 ? &ID3D11DeviceContext::PSGetShaderResources : &ID3D11DeviceContext::CSGetShaderResources;
        (c->*views)(0, 128, v);
        for (int i = 0; i < 128; ++i)
            s.Take(std::string(stage[g]) + " view " + std::to_string(i), v[i]);
        ID3D11SamplerState* m[16] = {};
        const auto samplers = g == 0 ? &ID3D11DeviceContext::VSGetSamplers : g == 1 ? &ID3D11DeviceContext::HSGetSamplers : g == 2 ? &ID3D11DeviceContext::DSGetSamplers
                              : g == 3 ? &ID3D11DeviceContext::GSGetSamplers : g == 4 ? &ID3D11DeviceContext::PSGetSamplers : &ID3D11DeviceContext::CSGetSamplers;
        (c->*samplers)(0, 16, m);
        for (int i = 0; i < 16; ++i)
            s.Take(std::string(stage[g]) + " sampler " + std::to_string(i), m[i]);
    }
    ID3D11RasterizerState* raster = nullptr;
    c->RSGetState(&raster), s.Take("rasterizer state", raster);
    D3D11_VIEWPORT port[16] = {};
    D3D11_RECT cut[16] = {};
    UINT ports = 16, cuts = 16;
    c->RSGetViewports(&ports, port), c->RSGetScissorRects(&cuts, cut);
    s.Put("viewports", ports), s.Put("scissors", cuts);
    for (UINT i = 0; i < ports; ++i)
        for (const float f : {port[i].TopLeftX, port[i].TopLeftY, port[i].Width, port[i].Height, port[i].MinDepth, port[i].MaxDepth})
            s.Put("viewport " + std::to_string(i), bits(f));
    for (UINT i = 0; i < cuts; ++i)
        for (const LONG l : {cut[i].left, cut[i].top, cut[i].right, cut[i].bottom})
            s.Put("scissor " + std::to_string(i), static_cast<uint64_t>(l));
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4];
    UINT mask, ref;
    c->OMGetBlendState(&blend, factor, &mask), s.Take("blend state", blend), s.Put("sample mask", mask);
    for (const float f : factor)
        s.Put("blend factor", bits(f));
    ID3D11DepthStencilState* depth = nullptr;
    c->OMGetDepthStencilState(&depth, &ref), s.Take("depth state", depth), s.Put("stencil number", ref);
    ID3D11RenderTargetView* targets[8] = {};
    ID3D11DepthStencilView* depthView = nullptr;
    c->OMGetRenderTargets(8, targets, &depthView);
    s.Take("depth view", depthView);
    for (int i = 0; i < 8; ++i)
        s.Take("target " + std::to_string(i), targets[i]);
    if (eleven) {
        ID3D11UnorderedAccessView* open[8] = {};
        c->OMGetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 2, 6, open);
        for (int i = 0; i < 6; ++i)
            s.Take("writable view " + std::to_string(i + 2), open[i]);
        ID3D11UnorderedAccessView* computed[8] = {};
        c->CSGetUnorderedAccessViews(0, 8, computed);
        for (int i = 0; i < 8; ++i)
            s.Take("compute writable view " + std::to_string(i), computed[i]);
    }
    ID3D11Buffer* stream[4] = {};
    c->SOGetTargets(4, stream);
    for (int i = 0; i < 4; ++i)
        s.Take("stream out " + std::to_string(i), stream[i]);
    ID3D11Predicate* predicate = nullptr;
    BOOL when = FALSE;
    c->GetPredication(&predicate, &when), s.Take("predicate", predicate), s.Put("its value", when);
    return s;
}
std::string FirstDifference(const State& a, const State& b) {
    if (a.is.size() != b.is.size())
        return "another number of things";
    std::string out;
    int many = 0;
    for (size_t i = 0; i < a.is.size(); ++i)
        if (a.is[i].second != b.is[i].second && ++many <= 4)
            out += a.is[i].first + "; ";
    return many ? std::to_string(many) + " differ: " + out : "";
}
// Told when a thing of the card's really goes.
struct Gone : IUnknown {
    ULONG count = 1;
    bool* gone;
    explicit Gone(bool* to) : gone(to) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** out) override { return *out = nullptr, E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++count; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG n = --count;
        if (!n)
            *gone = true, delete this;
        return n;
    }
};
void Watch(ID3D11DeviceChild* p, bool* gone) {
    static const GUID kMark = {0x5b1f0f8e, 0x31a4, 0x4a6e, {0x9c, 0x11, 0x5d, 0x2e, 0x77, 0x40, 0x12, 0x9a}};
    Gone* g = new Gone(gone);
    p->SetPrivateDataInterface(kMark, g);
    g->Release();
}
void CheckState(Card& card) {
    ID3D11Device* d = card.device.p;
    ID3D11DeviceContext* c = card.context.p;
    const bool eleven = d->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0;
    constexpr int kSide = 256;
    const Texture outside[2] = {Upload(card, Patches(240)), Upload(card, Patches(240))};
    cabin::Frame f = Seated();
    Square(f, 1.0f), Fill(f, outside);
    f.blip[0] = {30, 60, 0, cabin::Blip::kEnemy, true}, f.blips = 1;
    c->ClearState();
    const Picture right = Drawn(card, f, kSide);

    // As much as fits, every piece another one.
    constexpr char kAny[] =
        "struct P { float4 p : SV_Position; }; struct F { float e[3] : SV_TessFactor; float i : SV_InsideTessFactor; };"
        "P V(float4 a : POSITION) { P o; o.p = a; return o; }"
        "F K(InputPatch<P, 3> p) { F f; f.e[0] = f.e[1] = f.e[2] = f.i = 1; return f; }"
        "[domain(\"tri\")] [partitioning(\"integer\")] [outputtopology(\"triangle_cw\")] [outputcontrolpoints(3)] [patchconstantfunc(\"K\")]"
        "P H(InputPatch<P, 3> p, uint i : SV_OutputControlPointID) { return p[i]; }"
        "[domain(\"tri\")] P D(F f, float3 w : SV_DomainLocation, const OutputPatch<P, 3> p) { P o; o.p = p[0].p * w.x + p[1].p * w.y + p[2].p * w.z; return o; }"
        "[maxvertexcount(3)] void G(triangle P p[3], inout TriangleStream<P> s) { s.Append(p[0]); s.Append(p[1]); s.Append(p[2]); }"
        "float4 F_(P p) : SV_Target { return 0.5; } [numthreads(1, 1, 1)] void C() {}";
    const auto compiled = [&](const char* entry, const char* model) {
        Ref<ID3DBlob> code;
        D3DCompile(kAny, sizeof(kAny) - 1, "any", nullptr, nullptr, entry, model, 0, 0, code.out(), nullptr);
        return code;
    };
    Ref<ID3D11VertexShader> vs;
    Ref<ID3D11HullShader> hs;
    Ref<ID3D11DomainShader> ds;
    Ref<ID3D11GeometryShader> gs;
    Ref<ID3D11PixelShader> ps;
    Ref<ID3D11ComputeShader> cs;
    Ref<ID3D11InputLayout> layout;
    const Ref<ID3DBlob> v = compiled("V", "vs_4_0"), g = compiled("G", "gs_4_0"), p = compiled("F_", "ps_4_0");
    d->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, vs.out()), d->CreateGeometryShader(g->GetBufferPointer(), g->GetBufferSize(), nullptr, gs.out());
    d->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, ps.out());
    const D3D11_INPUT_ELEMENT_DESC element{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
    d->CreateInputLayout(&element, 1, v->GetBufferPointer(), v->GetBufferSize(), layout.out());
    if (eleven) {
        const Ref<ID3DBlob> h = compiled("H", "hs_5_0"), o = compiled("D", "ds_5_0"), n = compiled("C", "cs_5_0");
        d->CreateHullShader(h->GetBufferPointer(), h->GetBufferSize(), nullptr, hs.out()), d->CreateDomainShader(o->GetBufferPointer(), o->GetBufferSize(), nullptr, ds.out());
        d->CreateComputeShader(n->GetBufferPointer(), n->GetBufferSize(), nullptr, cs.out());
    }
    const auto buffer = [&](UINT bind, UINT bytes) {
        Ref<ID3D11Buffer> b;
        const D3D11_BUFFER_DESC desc{bytes, D3D11_USAGE_DEFAULT, bind, 0, 0, 0};
        d->CreateBuffer(&desc, nullptr, b.out());
        return b;
    };
    std::vector<Ref<ID3D11Buffer>> constants, vertices;
    for (int i = 0; i < 14; ++i)
        constants.push_back(buffer(D3D11_BIND_CONSTANT_BUFFER, 4096)), vertices.push_back(buffer(D3D11_BIND_VERTEX_BUFFER, 256));
    const Ref<ID3D11Buffer> index = buffer(D3D11_BIND_INDEX_BUFFER, 256);
    std::vector<Texture> pictures;
    for (int i = 0; i < 6; ++i)
        pictures.push_back(Upload(card, One(4, static_cast<uint8_t>(i * 40), 1, 2)));
    pictures.push_back(outside[0]);   // (the picture of outside itself, bound as the game may have it)
    std::vector<Ref<ID3D11SamplerState>> samplers;
    for (int i = 0; i < 16; ++i) {
        D3D11_SAMPLER_DESC s{};
        s.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP, s.MaxLOD = static_cast<float>(i);
        samplers.push_back({}), d->CreateSamplerState(&s, samplers.back().out());
    }
    Ref<ID3D11RasterizerState> raster;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_WIREFRAME, r.CullMode = D3D11_CULL_FRONT, r.ScissorEnable = TRUE, r.DepthBias = 7;
    d->CreateRasterizerState(&r, raster.out());
    Ref<ID3D11BlendState> blend;
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0] = {TRUE, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, 3};
    d->CreateBlendState(&bd, blend.out());
    Ref<ID3D11DepthStencilState> depth;
    D3D11_DEPTH_STENCIL_DESC z{};
    z.DepthEnable = TRUE, z.DepthFunc = D3D11_COMPARISON_NEVER, z.StencilReadMask = 9;
    d->CreateDepthStencilState(&z, depth.out());
    const Texture to = MakeTarget(card, kSide * 2, kSide), other = MakeTarget(card, kSide * 2, kSide);
    Ref<ID3D11Texture2D> depthPicture;
    Ref<ID3D11DepthStencilView> depthView;
    D3D11_TEXTURE2D_DESC t{};
    t.Width = kSide * 2, t.Height = kSide, t.MipLevels = t.ArraySize = 1, t.Format = DXGI_FORMAT_D24_UNORM_S8_UINT, t.SampleDesc.Count = 1, t.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    d->CreateTexture2D(&t, nullptr, depthPicture.out()), d->CreateDepthStencilView(depthPicture.p, nullptr, depthView.out());
    Ref<ID3D11Buffer> written[2];
    Ref<ID3D11UnorderedAccessView> writable[2];
    for (int i = 0; eleven && i < 2; ++i) {
        D3D11_BUFFER_DESC b{256, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS, 0};
        d->CreateBuffer(&b, nullptr, written[i].out());
        D3D11_UNORDERED_ACCESS_VIEW_DESC u{};
        u.Format = DXGI_FORMAT_R32_TYPELESS, u.ViewDimension = D3D11_UAV_DIMENSION_BUFFER, u.Buffer.NumElements = 64, u.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
        d->CreateUnorderedAccessView(written[i].p, &u, writable[i].out());
    }
    Ref<ID3D11Predicate> predicate;
    const D3D11_QUERY_DESC q{D3D11_QUERY_OCCLUSION_PREDICATE, 0};
    d->CreatePredicate(&q, predicate.out());
    c->Begin(predicate.p), c->End(predicate.p);   // (nothing drawn in it: what is predicated by it with FALSE isn't drawn)
    Ref<ID3D11DeviceContext1> c1;
    c->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(c1.out()));
    D3D11_FEATURE_DATA_D3D11_OPTIONS options{};
    d->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options));
    const auto set = [&](bool targets, bool writes) {
        c->ClearState();
        c->IASetInputLayout(layout.p), c->IASetPrimitiveTopology(eleven ? D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST : D3D11_PRIMITIVE_TOPOLOGY_LINELIST_ADJ);
        for (UINT i = 0; i < 4; ++i) {
            const UINT stride = 16 + 4 * i, offset = 4 * i;
            c->IASetVertexBuffers(i, 1, &vertices[i].p, &stride, &offset);
        }
        c->IASetIndexBuffer(index.p, DXGI_FORMAT_R16_UINT, 6);
        c->VSSetShader(vs.p, nullptr, 0), c->GSSetShader(gs.p, nullptr, 0), c->PSSetShader(ps.p, nullptr, 0);
        if (eleven)
            c->HSSetShader(hs.p, nullptr, 0), c->DSSetShader(ds.p, nullptr, 0), c->CSSetShader(cs.p, nullptr, 0);
        for (UINT i = 0; i < 14; ++i) {
            ID3D11Buffer *a = constants[i].p, *b = constants[13 - i].p;
            c->VSSetConstantBuffers(i, 1, &a), c->PSSetConstantBuffers(i, 1, &b), c->GSSetConstantBuffers(i, 1, &a);
            if (eleven)
                c->HSSetConstantBuffers(i, 1, &b), c->DSSetConstantBuffers(i, 1, &a), c->CSSetConstantBuffers(i, 1, &b);
        }
        if (c1 && options.ConstantBufferOffsetting) {   // (parts of buffers)
            const UINT first[2] = {16, 64}, many[2] = {32, 48};
            ID3D11Buffer* const two[2] = {constants[3].p, constants[4].p};
            c1->VSSetConstantBuffers1(1, 2, two, first, many), c1->PSSetConstantBuffers1(3, 2, two, first, many);
        }
        for (UINT i = 0; i < 128; i += i < 20 ? 1 : 27) {
            ID3D11ShaderResourceView *a = pictures[i % 7].view.p, *b = pictures[(i + 3) % 7].view.p;
            c->VSSetShaderResources(i, 1, &a), c->PSSetShaderResources(i, 1, &b), c->GSSetShaderResources(i, 1, &a);
            if (eleven)
                c->HSSetShaderResources(i, 1, &b), c->DSSetShaderResources(i, 1, &a), c->CSSetShaderResources(i, 1, &b);
        }
        for (UINT i = 0; i < 16; ++i)
            c->VSSetSamplers(i, 1, &samplers[i].p), c->PSSetSamplers(i, 1, &samplers[15 - i].p), c->GSSetSamplers(i, 1, &samplers[i].p);
        c->RSSetState(raster.p);
        const D3D11_VIEWPORT ports[2] = {{1, 2, 30, 40, 0.1f, 0.9f}, {5, 6, 7, 8, 0, 1}};
        const D3D11_RECT cuts[2] = {{1, 1, 3, 3}, {2, 2, 9, 9}};
        c->RSSetViewports(2, ports), c->RSSetScissorRects(2, cuts);
        const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        c->OMSetBlendState(blend.p, factor, 0x0F0F0F0Fu), c->OMSetDepthStencilState(depth.p, 77);
        ID3D11RenderTargetView* const both[2] = {to.target.p, other.target.p};
        if (writes && eleven) {
            ID3D11UnorderedAccessView* const open[2] = {writable[0].p, writable[1].p};
            const UINT counts[2] = {0xFFFFFFFFu, 0xFFFFFFFFu};
            c->OMSetRenderTargetsAndUnorderedAccessViews(2, both, depthView.p, 2, 2, open, counts);
        } else if (targets) {
            c->OMSetRenderTargets(2, both, depthView.p);
        }
        c->SetPredication(predicate.p, FALSE);
    };
    const struct {
        const char* name;
        bool targets, writes;
        float over;
    } ways[] = {{"the context as it was: everything bound", true, false, 0.0f}, {"the same with writable views beside the targets", true, true, 0.0f},
                {"the same with no target at all", false, false, 0.0f}, {"the same with the full view half over it", true, false, 0.5f}};
    for (const auto& w : ways) {
        c->SetPredication(nullptr, FALSE);
        Clear(card, to, 0, 0, 0);
        set(w.targets, w.writes);
        f.over = w.over;
        const State before = StateOf(c, eleven);
        const bool drawn = cabindraw::Draw(c, f, {}, Beside(to));
        const std::string off = FirstDifference(before, StateOf(c, eleven));
        c->ClearState();
        const Apart picture = Differ(Read(card, to), right, 2);
        Check(drawn && off.empty() && (w.over > 0.0f || Same(picture, right)), w.name, "drawn %d; %s%d pixels unlike the ones drawn from a clear state", drawn, off.c_str(), picture.over);
    }
    f.over = 0.0f;
    // Nothing of the caller's is held on to: the target and the outside are really gone once let go.
    bool gone[2] = {};
    {
        Texture own = MakeTarget(card, kSide * 2, kSide), from = Upload(card, Patches(240));
        Watch(own.texture.p, &gone[0]), Watch(from.texture.p, &gone[1]);
        for (cabin::Outside& o : f.outside)
            o.view = from.view.p;
        cabindraw::Draw(c, f, {}, Beside(own));
    }
    c->ClearState(), c->Flush();
    Check(gone[0] && gone[1], "neither the target nor the outside is held on to", "target gone %d, outside gone %d", gone[0], gone[1]);
}

// ---- Things that aren't there, and nonsense
void CheckMissing(Card& card) {
    constexpr int kSide = 300;
    const Texture outside[2] = {Upload(card, One(64, 150, 160, 170)), Upload(card, One(64, 150, 160, 170))};
    cabin::Frame f = Seated();
    Square(f, 1.0f), Fill(f, outside);
    const auto make = [&](const std::vector<char>& bytes) {
        return cabinfile::Good(bytes.data(), static_cast<uint32_t>(bytes.size())) && cabindraw::Make(card.device.p, cabinfile::View{bytes.data()}, Log);
    };
    // Frames and targets that make no sense, with the whole cabin (it stands since the checks before).
    const Texture to = MakeTarget(card, kSide * 2, kSide);
    const auto refused = [&](const cabindraw::Target& target, const cabin::Frame& frame) {
        Clear(card, to, 1, 0, 1);
        const bool drawn = cabindraw::Draw(card.context.p, frame, {}, target);
        return !drawn && Differ(Read(card, to), One(1, 0, 0, 0), 0).most == 255 && Mean(Read(card, to), 1) == 0.0;
    };
    cabindraw::Target t = Beside(to);
    t.eye[1].x += 1;
    const bool past = refused(t, f);
    t = Beside(to), t.eye[0].width = 0;
    const bool none = refused(t, f);
    t = Beside(to), t.eye[0].y = -5;
    const bool above = refused(t, f);
    t = Beside(to), t.view = nullptr;
    const bool no = refused(t, f);
    cabin::Frame bad = f;
    bad.eye[1].pose.p.x = std::nanf("");
    const bool nowhere = refused(Beside(to), bad);
    bad = f, bad.eye[0].right = bad.eye[0].left;
    Check(past && none && above && no && nowhere && refused(Beside(to), bad), "a target or an eye that makes no sense: refused, nothing touched", "%d %d %d %d %d", past, none, above, no, nowhere);
    bad = f;
    bad.toy.q = {0, 0, 0, 0}, bad.toy.p.x = std::nanf(""), bad.stick[0][0] = std::nanf(""), bad.stick[1][1] = 1e9f, bad.lookUp = std::nanf(""), bad.shownUp = 0.0f, bad.mapMetres = 0.0f;
    bad.hull = INFINITY, bad.flash = std::nanf(""), bad.dim = std::nanf(""), bad.alarm = -3.0f, bad.beat = std::nanf(""), bad.seconds = std::nan(""), bad.shake[1] = std::nanf(""), bad.flat = std::nanf("");
    bad.outside[0].turn = {0, 0, 0, 0};
    const Picture odd = Drawn(card, bad, kSide), after = Drawn(card, f, kSide), again = Drawn(card, f, kSide);
    Check(Mean(odd) > 3.0 && Mean(odd) < 250.0, "numbers that are none in a frame: a picture all the same", "%.1f in the mean", Mean(odd));
    Check(Differ(after, again, 2).over < 100 && std::fabs(Mean(after) - Mean(again)) < 0.5, "and nothing of them stays for the next", "%.2f and %.2f in the mean", Mean(after), Mean(again));
    bad = f;
    bad.outside[0].view = bad.outside[1].view = nullptr;
    const Picture blind = Drawn(card, bad, kSide);
    bad = f, bad.outside[1].view = nullptr, bad.flat = 0.0f;
    Check(Mean(blind) > 2.0 && Mean(blind) < Mean(after) && Mean(Drawn(card, bad, kSide)) > 2.0, "no picture of outside: dark glass, the cabin there", "%.1f in the mean, %.1f with it", Mean(blind), Mean(after));

    {   // Made anew on another thread, as at a level's start, while the one before is drawn.
        const std::vector<char> whole = MadeUp().Bytes();
        const Picture first = make(whole) ? Drawn(card, f, kSide) : Picture(kSide * 2, kSide);
        std::atomic<bool> back{false};
        bool made = false, always = true;
        std::thread maker([&] { made = make(whole), back = true; });
        int pictures = 0;
        for (; !back; ++pictures)
            always = cabindraw::Draw(card.context.p, f, {}, Beside(to)) && always;
        maker.join();
        const Picture now = Drawn(card, f, kSide);
        const Apart d = Differ(first, now, 2);
        Check(made && always && pictures > 1 && Same(d, now), "made on another thread while pictures are drawn", "made %d, all of %d drawn %d, %d pixels off by more than 2, %d at the most", made, pictures, always, d.over, d.most);
    }
    Check(make(MadeUp(false).Bytes()) && Mean(Drawn(card, f, kSide)) > 3.0, "without sticks, toy and arms");
    Check(make(MadeUp(true, false).Bytes()) && Mean(Drawn(card, f, kSide)) > 3.0, "without textures: plain grey");
    Builder b = MadeUp();
    b.texture[0].width = 4096, b.texture[0].height = 4096;         // (its bytes hold far less)
    b.texture[4].format = 250;                                     // (no such format)
    b.texture[1].mips = 9, b.texture[2].width = 5;                 // (more small pictures than there are; an odd width)
    b.material[0].colour = 5000, b.material[1].gloss = -77;        // (no such texture)
    b.piece[0].section[1].material = -1;
    Check(make(b.Bytes()) && Mean(Drawn(card, f, kSide)) > 3.0, "textures and materials with wrong numbers: plain instead");
    b = MadeUp();
    b.piece[0].vertex[2].at[1] = std::nanf(""), b.piece[0].vertex[9].normal[0] = std::nanf(""), b.piece[0].vertex[14].at[0] = 1e30f, b.piece[1].vertex[3].at[0] = std::nanf("");
    const bool made = make(b.Bytes());   // (whatever comes of it, it comes back)
    Check(!made || Mean(Drawn(card, f, kSide)) > 1.0, "corners that are nowhere: no hang, no fall");
    b = MadeUp();
    b.piece[0].name = "tent";
    Check(!make(b.Bytes()) && cabindraw::Ready(), "a file without a tank: said so, the one made before stays");
    Check(!cabindraw::Make(nullptr, cabinfile::View{}, Log), "no card, no file: false");
    // Given up from another thread.
    const std::vector<char> whole = MadeUp().Bytes();
    std::atomic<bool> back{false};
    bool result = true;
    const ULONGLONG from = GetTickCount64();
    std::thread maker([&] { result = make(whole), back = true; });
    while (!back)
        cabindraw::GiveUp(), Sleep(1);
    maker.join();
    Check(!result && GetTickCount64() - from < 5000, "given up from another thread: false", "said %d after %u ms", result, static_cast<unsigned>(GetTickCount64() - from));
    cabindraw::Drop();
    Check(!cabindraw::Ready() && !cabindraw::Draw(card.context.p, f, {}, Beside(to)), "dropped: not ready, nothing drawn");
}

// ---- The real cabin, if its file is here (CABIN_FILE, or build\cabin\*.bin)
void CheckReal(Card& card) {
    std::string path;
    if (const char* named = std::getenv("CABIN_FILE"); named && *named)
        path = named;
    WIN32_FIND_DATAA found;
    if (path.empty())
        if (const HANDLE h = FindFirstFileA("build\\cabin\\*.bin", &found); h != INVALID_HANDLE_VALUE)
            path = std::string("build\\cabin\\") + found.cFileName, FindClose(h);
    std::vector<char> bytes;
    if (FILE* file = path.empty() ? nullptr : std::fopen(path.c_str(), "rb")) {
        std::fseek(file, 0, SEEK_END), bytes.resize(static_cast<size_t>(std::ftell(file))), std::fseek(file, 0, SEEK_SET);
        bytes.resize(std::fread(bytes.data(), 1, bytes.size(), file)), std::fclose(file);
    }
    if (bytes.empty() || !cabinfile::Good(bytes.data(), static_cast<uint32_t>(bytes.size()))) {
        std::printf("SKIP the real cabin: no file of it\n");
        return;
    }
    const cabinfile::View file{bytes.data()};
    Check(cabindraw::Make(card.device.p, file, Log), "the real cabin made");
    constexpr int kSide = 700;
    const Texture grey[2] = {Upload(card, One(64, 120, 130, 140)), Upload(card, One(64, 120, 130, 140))};
    cabin::Frame f = Seated();
    Square(f, 1.0f), Fill(f, grey);
    f.light = 0.08f;   // (as it is lit in the game: cabinways::kLight)
    for (const auto& [name, right, up] : {std::tuple{"ahead", 0.0f, 0.0f}, std::tuple{"to the left", -55.0f, 0.0f}, std::tuple{"to the right", 55.0f, 0.0f}, std::tuple{"down", 0.0f, -50.0f},
                                          std::tuple{"up", 0.0f, 50.0f}, std::tuple{"behind", 180.0f, 0.0f}}) {
        Stand(f, cabinplaces::kSeatEye, Facing(right, up));
        const Picture p = Drawn(card, f, kSide);
        // Dim, but nowhere a black hole, nowhere burnt out: how much of the picture lies under 6 of 255, how much over 250.
        int black = 0, white = 0;
        for (size_t i = 0; i < p.rgba.size(); i += 4) {
            const int m = std::max({p.rgba[i], p.rgba[i + 1], p.rgba[i + 2]});
            black += m < 6, white += m > 250;
        }
        const double all = p.rgba.size() / 4.0;
        Check(Mean(p) > 12.0 && Mean(p) < 90.0 && black < 0.01 * all * 8 && white < 0.01 * all, (std::string("the real cabin looking ") + name + ": dim, no black hole").c_str(),
              "%.1f in the mean, %.2f%% black, %.2f%% white", Mean(p), 100.0 * black / all, 100.0 * white / all);
    }
    {   // The tank is hit: all of it red, the steel far from the red lamp too, and never wholly dark between two beats.
        Stand(f, cabinplaces::kSeatEye, Facing(55.0f, 0.0f));
        const Picture calm = Drawn(card, f, kSide);
        f.alarm = 1.0f, f.beat = 1.0f;
        const Picture high = Drawn(card, f, kSide);
        f.beat = 0.0f;
        const Picture low = Drawn(card, f, kSide);
        f.alarm = 0.0f, f.beat = -1.0f;
        Check(Mean(high, 0) > 1.3 * Mean(calm, 0) && Mean(high, 0) > 2.0 * Mean(high, 1) && Mean(low, 0) > 1.2 * Mean(low, 1) && Mean(low, 0) < 0.8 * Mean(high, 0), "hit: red all round, in beats",
              "red %.1f, %.1f at a beat, %.1f between; green %.1f, %.1f, %.1f", Mean(calm, 0), Mean(high, 0), Mean(low, 0), Mean(calm, 1), Mean(high, 1), Mean(low, 1));
    }
}

// ---- The software device at the lowest level the mod asks for draws the same
void CheckLowest(const std::vector<char>& bytes, const Picture& right, const std::function<cabin::Frame(Card&, Texture (&)[2])>& frame) {
    Card card;
    if (!Open(card, true, D3D_FEATURE_LEVEL_10_0)) {
        std::printf("SKIP feature level 10.0: no software device\n");
        return;
    }
    Texture outside[2];
    const bool made = cabindraw::Make(card.device.p, cabinfile::View{bytes.data()}, Log);
    const cabin::Frame f = frame(card, outside);
    const Apart d = Differ(Drawn(card, f, right.height), right, 12);
    Check(made && d.mean < 1.5 && d.over < right.width * right.height / 50, "feature level 10.0 without the card: the same picture", "made %d, %.2f apart in the mean, %d pixels by more than 12", made, d.mean, d.over);
    cabindraw::Drop();
}

int Checks() {
    Card card;
    if (!Open(card, false, D3D_FEATURE_LEVEL_11_0) && !Open(card, true, D3D_FEATURE_LEVEL_11_0))
        return Check(false, "a card or Windows' software device"), 1;
    const Builder made = MadeUp();
    const std::vector<char> bytes = made.Bytes();
    Check(cabinfile::Good(bytes.data(), static_cast<uint32_t>(bytes.size())), "the made-up file is a good one");
    Check(!cabindraw::Ready(), "not ready before anything is made");
    if (!Check(cabindraw::Make(card.device.p, cabinfile::View{bytes.data()}, Log) && cabindraw::Ready(), card.software ? "made (no card: Windows' software device)" : "made on this PC's card"))
        return 1;
    CheckWindow(card), CheckScreen(card), CheckThings(card, made), CheckMap(card), CheckLight(card), CheckTargets(card), CheckState(card);
    const auto frame = [](Card& on, Texture (&outside)[2]) {
        outside[0] = Upload(on, Patches(480)), outside[1] = outside[0];
        cabin::Frame f = Seated();
        Square(f, 1.0f), Fill(f, outside);
        return f;
    };
    Texture outside[2];
    const cabin::Frame f = frame(card, outside);
    const Picture right = Drawn(card, f, 360);
    CheckMissing(card);
    CheckLowest(bytes, right, frame);
    CheckReal(card);
    cabindraw::Drop();
    return 0;
}

}  // namespace

int main(int count, char** word) {
    if (count > 1 && std::strcmp(word[1], "look") == 0)
        return Look(count - 2, word + 2);
    if (count > 1 && std::strcmp(word[1], "pictures") == 0)
        return Pictures(count - 2, word + 2);
    if (count > 1 && std::strcmp(word[1], "cost") == 0)
        return Cost(count - 2, word + 2);
    g_talk = count > 1 && std::strcmp(word[1], "talk") == 0;
    Checks();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
