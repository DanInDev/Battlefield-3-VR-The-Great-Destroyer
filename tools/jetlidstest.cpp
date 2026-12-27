// The lids of the pilot's open rings as the running mod draws them (src/jetwholedraw.h): their points taken by the card out of the buffer the game has bound (src/jetwholefill.h), the same
// bit for bit as the points the mod once held itself; a lid's colour and its depth both or neither; everything bound before put back; anything but her cloth refused with one line. On Windows'
// own software device, on a deferred context as the game's draws are.
// Local files alone hold her mesh's points (build\survey\pilotlids.bin, tools/ant/pilotlids.py; pilotlids_today.bin): not there, what needs them is skipped.
//   jetlidstest

#include <windows.h>
#include <d3d11.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/jetwholedraw.h"
#include "../src/walkhelmet.h"
#include "pilotlidsfile.h"

namespace {
std::vector<std::string> g_said;
}
namespace logx {
void Write(const char* format, ...) {
    char line[700];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_said.push_back(line);
}
}  // namespace logx

namespace {

using namespace jetwhole;

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(const char* name, bool ok, const char* format, ...) {
    char text[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += !ok;
    std::printf("%s  %-3s %s\n", ok ? "pass" : "FAIL", name, text);
}

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext *g_now = nullptr, *g_list = nullptr;
constexpr int kSuitCount = lidfill::kSuitPoints, kSleeveCount = kLidPoints - kSuitCount;

ID3D11Buffer* Buffer(const std::vector<uint8_t>& bytes) {
    const D3D11_BUFFER_DESC desc{static_cast<UINT>(bytes.size()), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER, 0, 0, 0};
    const D3D11_SUBRESOURCE_DATA data{bytes.data(), 0, 0};
    ID3D11Buffer* b = nullptr;
    const HRESULT hr = g_device->CreateBuffer(&desc, &data, &b);
    if (FAILED(hr))
        std::printf("no buffer: %08lX\n", static_cast<unsigned long>(hr));
    return b;
}
std::vector<uint8_t> Back(ID3D11Buffer* of) {
    D3D11_BUFFER_DESC desc{};
    of->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING, desc.BindFlags = 0, desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Buffer* b = nullptr;
    g_device->CreateBuffer(&desc, nullptr, &b);
    g_now->CopyResource(b, of);
    D3D11_MAPPED_SUBRESOURCE m{};
    g_now->Map(b, 0, D3D11_MAP_READ, 0, &m);
    const uint8_t* p = static_cast<const uint8_t*>(m.pData);
    std::vector<uint8_t> out(p, p + desc.ByteWidth);
    g_now->Unmap(b, 0);
    b->Release();
    return out;
}

// Her mesh as the game has it: one buffer with the suit's vertices, the sleeves' and her body's depth's in it, each bound at its own place.
struct Mesh {
    ID3D11Buffer* all = nullptr;
    UINT stride[4] = {48, 48, 48, 16}, at[4] = {};
    explicit Mesh(const std::vector<std::vector<uint8_t>>& cloth, size_t cut = 0) {
        std::vector<uint8_t> v(480, 0xEE);  // (something else before them)
        for (int s = 0; s < 2; ++s)
            at[s] = static_cast<UINT>(v.size()), v.insert(v.end(), cloth[s].begin(), cloth[s].end());
        at[3] = 0;
        v.resize(v.size() - cut);
        all = Buffer(v);
    }
};

struct Drawn {
    UINT count[4] = {};
    std::vector<uint8_t> points[2];  // what was bound for the two colours
    int astray = 0;                  // something not as it was before
};
// One picture: her body's depth first, then her suit and her sleeves, as DrawPilotArms and WalkPilot go about each.
Drawn Picture(const Mesh& m, uint32_t frame, const uint32_t* throat = nullptr, bool read = false) {
    Drawn d;
    ID3D11Buffer* held[2] = {};
    for (const int s : {3, 0, 1}) {
        if (throat && s == 1)
            continue;
        g_list->IASetVertexBuffers(0, 1, &m.all, &m.stride[s], &m.at[s]);
        g_list->IASetIndexBuffer(m.all, DXGI_FORMAT_R16_UINT, 6);
        {
            const LidBound lid(g_list, s, frame, throat);
            d.count[s] = lid.count;
            ID3D11Buffer* b = nullptr;
            UINT stride = 0, first = 0;
            g_list->IAGetVertexBuffers(0, 1, &b, &stride, &first);
            d.astray += lid.count && lid.own ? b == m.all || stride != 48 || first != 0 : b != m.all || stride != m.stride[s] || first != m.at[s];
            if (lid.count && s < 2 && read)
                held[s] = b;
            else if (b)
                b->Release();
        }
        ID3D11Buffer *v = nullptr, *i = nullptr;
        UINT stride = 0, first = 0, offset = 0;
        DXGI_FORMAT format{};
        g_list->IAGetVertexBuffers(0, 1, &v, &stride, &first), g_list->IAGetIndexBuffer(&i, &format, &offset);
        d.astray += v != m.all || i != m.all || stride != m.stride[s] || first != m.at[s] || format != DXGI_FORMAT_R16_UINT || offset != 6;
        if (v)
            v->Release();
        if (i)
            i->Release();
    }
    ID3D11CommandList* list = nullptr;
    g_list->FinishCommandList(FALSE, &list);
    if (list)
        g_now->ExecuteCommandList(list, FALSE), list->Release();
    for (int s = 0; s < 2; ++s)
        if (held[s])
            d.points[s] = Back(held[s]), held[s]->Release();
    return d;
}

// Her cloth as this PC has it, or (without the file) bytes of no meaning in its place: the copying is the same.
std::vector<std::vector<uint8_t>> Pretend() {
    std::vector<std::vector<uint8_t>> cloth(2);
    uint32_t x = 12345;
    for (int i = 0; i < kLidPoints; ++i) {
        std::vector<uint8_t>& c = cloth[RingOf(i).section];
        const size_t end = (kLidPoint[i].at + size_t{1}) * kPointStride;
        while (c.size() < end)
            x = x * 1664525u + 1013904223u, c.push_back(static_cast<uint8_t>(x >> 24));
    }
    return cloth;
}
std::vector<uint8_t> Want(const std::vector<std::vector<uint8_t>>& cloth, int from, int count, const uint32_t* dark = nullptr) {
    std::vector<uint8_t> out;
    for (int i = from; i < from + count; ++i) {
        const uint8_t* v = &cloth[RingOf(i).section][kLidPoint[i].at * size_t{kPointStride}];
        const LidOver over = OverOf(i, dark);
        out.insert(out.end(), v, v + 16);
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(&over), reinterpret_cast<const uint8_t*>(&over) + 20);
        out.insert(out.end(), v + 36, v + 48);
    }
    return out;
}

void Same() {
    if (pilotlidsfile::Missing("jetlidstest F1")) {
        ++g_skipped;
        return;
    }
    const std::vector<uint8_t> today = palmskinfile::Read("pilotlids_today.bin");
    const auto* got = reinterpret_cast<const uint8_t*>(pilotlidsfile::Get().point);
    if (today.empty()) {
        ++g_skipped;
        std::printf("SKIP  F1  no build\\survey\\pilotlids_today.bin (the points the mod held itself)\n");
        return;
    }
    Check("F1", today.size() == sizeof(pilotlidsfile::Get().point) && std::memcmp(today.data(), got, today.size()) == 0,
          "her cloth's vertices with the lids' own light and place over them are the %d points the mod held itself, bit for bit", kLidPoints);
}

int Said(const char* what) {
    int n = 0;
    for (const std::string& s : g_said)
        n += s.find(what) != std::string::npos;
    return n;
}

void Drawing() {
    const std::vector<std::vector<uint8_t>> cloth = pilotlidsfile::Get().have ? pilotlidsfile::Get().cloth : Pretend();
    const Mesh one(cloth), two(cloth);
    const uint32_t both[4] = {static_cast<uint32_t>(LidOf(0).count), static_cast<uint32_t>(LidOf(1).count), 0, static_cast<uint32_t>(LidOf(3).count)};
    int astray = 0, hole = 0, colour = -1, depth = -1;
    const auto look = [&](const Drawn& d, uint32_t from, uint32_t frame) {
        astray += d.astray;
        hole += d.count[3] && (d.count[0] != both[0] || d.count[1] != both[1]);  // (a depth without its colour)
        hole += (d.count[0] != 0) != (d.count[1] != 0);
        if (d.count[0] && colour < 0)
            colour = static_cast<int>(frame - from);
        if (d.count[3] && depth < 0)
            depth = static_cast<int>(frame - from);
    };
    Drawn last;
    for (uint32_t f = 100; f < 110; ++f)
        look(last = Picture(one, f, nullptr, true), 100, f);
    Check("D1", colour == 2 && depth == 3 && !hole && !astray, "the colour from the %dnd picture after her first, the depth from the %drd; %d depths without their colour, %d bindings not put back", colour, depth, hole, astray);
    Check("D2", last.points[0] == Want(cloth, 0, kSuitCount) && last.points[1] == Want(cloth, kSuitCount, kSleeveCount), "what the card took out of the game's buffer (%zu and %zu bytes) is each point's vertex with its lid's light over it, bit for bit",
          last.points[0].size(), last.points[1].size());
    Check("D3", Said("closed with cloth of her own") == 1 && g_said.size() == 1, "one line said: %s", g_said.empty() ? "none" : g_said[0].c_str());

    // The level begun again: her mesh in another buffer.
    colour = depth = -1;
    for (uint32_t f = 200; f < 210; ++f)
        look(last = Picture(two, f, nullptr, true), 200, f);
    Check("D4", colour == 2 && depth == 3 && !hole && last.points[0] == Want(cloth, 0, kSuitCount), "her mesh in another buffer: both gone for as long, then of that one (%d, %d; %d depths without their colour)", colour, depth, hole);

    // Two of them in turn, picture by picture: never a hole, hardly a copy.
    for (uint32_t f = 300; f < 400; ++f)
        look(Picture(f & 1 ? one : two, f), 300, f);
    colour = -1;
    for (uint32_t f = 400; f < 450; ++f)
        look(Picture(one, f), 400, f);
    Check("D5", !hole && colour >= 0 && colour <= static_cast<int>(lidfill::kAgain) + 2, "two such buffers in turn: %d depths without their colour; one alone again: closed after %d pictures", hole, colour);

    // The game's own scenes: her throat alone, black.
    colour = depth = -1;
    int without = 0;
    g_said.clear();
    for (uint32_t f = 500; f < 510; ++f) {
        last = Picture(one, f, &walkhelmet::kThroatDarkAt, true);
        astray += last.astray, without += last.count[3] && !last.count[0];
        if (last.count[0] && colour < 0)
            colour = static_cast<int>(f - 500);
        if (last.count[3] && depth < 0)
            depth = static_cast<int>(f - 500);
    }
    Check("D6", colour == 2 && depth == 3 && !without && !astray && last.points[0] == Want(cloth, 0, kLidRing[0].count, &walkhelmet::kThroatDarkAt),
          "her throat alone in the game's own scenes: colour %d, depth %d, its %zu bytes on the black of her suit's picture", colour, depth, last.points[0].size());
    Check("D7", g_said.size() == 1 && Said("Her collar: her throat closed with a piece of her own suit") == 1, "one line said: %s", g_said.empty() ? "none" : g_said[0].c_str());
}

void Refused() {
    const std::vector<std::vector<uint8_t>> cloth = Pretend();
    const auto none = [](const Mesh& m, uint32_t from) {
        int drawn = 0;
        for (uint32_t f = from; f < from + 100; ++f) {
            const Drawn d = Picture(m, f);
            drawn += d.count[0] || d.count[1] || d.count[3] || d.astray;
        }
        return drawn;
    };
    g_said.clear();
    Mesh other(cloth);
    other.stride[0] = 32;
    int drawn = none(other, 1000);
    Check("R1", !drawn && g_said.size() == 1 && Said("not closed: her cloth's points are 32 bytes each here, not 48") == 1, "the suit's vertices of another length: no lid at all in %d of 100 pictures, one line: %s", 100 - drawn, g_said.empty() ? "none" : g_said[0].c_str());
    g_said.clear();
    const Mesh shorter(cloth, 1);
    drawn = none(shorter, 2000);
    Check("R2", !drawn && g_said.size() == 1 && Said("end too soon") == 1, "a buffer one byte too short for the sleeves: no lid at all either, one line: %s", g_said.empty() ? "none" : g_said[0].c_str());
    const Mesh good(cloth);
    Drawn d;
    for (uint32_t f = 3000; f < 3010; ++f)
        d = Picture(good, f);
    Check("R3", d.count[0] && d.count[1] && d.count[3], "her own again after them: closed (%u, %u, %u)", d.count[0], d.count[1], d.count[3]);
}

}  // namespace

int main() {
    Same();
    D3D_FEATURE_LEVEL level{};
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_device, &level, &g_now)) || FAILED(g_device->CreateDeferredContext(0, &g_list))) {
        std::printf("SKIP  D,R no software device of Windows' here\n");
        ++g_skipped;
    } else {
        Drawing();
        Refused();
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
