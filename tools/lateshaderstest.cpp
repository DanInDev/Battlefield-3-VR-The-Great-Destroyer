// The game's shaders made before the mod was in, found with their code in its memory (src/lateshaders.h), offline: real shaders of a real Direct3D device, kept
// in this process's memory as the running game keeps them (2026-12-26), with everything beside them that must not be taken for one. Run by tools\selftest.ps1.
#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "../src/lateshaders.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(const char* name, bool ok, const std::string& what = {}) {
    ++g_checks;
    g_failed += !ok;
    printf("%s %s%s%s\n", ok ? "PASS" : "FAIL", name, what.empty() ? "" : ": ", what.c_str());
}

std::vector<uint8_t> Compile(const std::string& text, const char* target) {
    ID3DBlob *code = nullptr, *said = nullptr;
    if (FAILED(D3DCompile(text.data(), text.size(), nullptr, nullptr, nullptr, "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL1, 0, &code, &said))) {
        printf("%s\n", said ? static_cast<const char*>(said->GetBufferPointer()) : "?");
        return {};
    }
    const auto* p = static_cast<const uint8_t*>(code->GetBufferPointer());
    std::vector<uint8_t> out(p, p + code->GetBufferSize());
    code->Release();
    return out;
}

// The game's two ways of keeping one, in memory of their own as its allocators' is.
struct Room {
    uint8_t* at = nullptr;
    size_t used = 0, size = 0;
    explicit Room(size_t bytes, DWORD protect = PAGE_READWRITE) : size(bytes) {
        at = static_cast<uint8_t*>(VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, protect));
    }
    ~Room() { VirtualFree(at, 0, MEM_RELEASE); }
    void* Put(const void* what, size_t bytes, size_t boundary = 4) {
        used = (used + boundary - 1) / boundary * boundary;
        void* to = at + used;
        std::memcpy(to, what, bytes);
        used += bytes;
        return to;
    }
};
void KeepAtStart(Room& codes, Room& records, void* shader, const std::vector<uint8_t>& code) {
    const auto begin = reinterpret_cast<uint32_t>(codes.Put(code.data(), code.size()));
    const uint32_t end = begin + static_cast<uint32_t>(code.size());
    const uint32_t one[] = {0x022E96B0, 0, reinterpret_cast<uint32_t>(shader), begin, end, end, 0x022E96B0};
    records.Put(one, sizeof(one));
}
void KeepAtLevel(Room& codes, Room& records, void* shader, const std::vector<uint8_t>& code) {
    const auto begin = reinterpret_cast<uint32_t>(codes.Put(code.data(), code.size()));
    const uint32_t one[] = {0xE7555850, 0xE7555870, 0xE76BFD00, reinterpret_cast<uint32_t>(shader), 0x58, begin, static_cast<uint32_t>(code.size()), 0x075AC80A, 0x2AB2EEC1};
    records.Put(one, sizeof(one));
}

struct Told {
    std::map<void*, std::pair<bool, std::vector<uint8_t>>> shaders;
    int twice = 0;
};
lateshaders::Stats Look(Told& told) {
    return lateshaders::Find(GetModuleHandleW(L"d3d11.dll"), [&](const lateshaders::Found& f) {
        if (!told.shaders.emplace(f.shader, std::make_pair(f.pixel, std::vector<uint8_t>(f.code, f.code + f.size))).second)
            ++told.twice;
    });
}
std::string Text(const lateshaders::Stats& s) {
    char text[200];
    sprintf_s(text, "%u MB, %u pieces of code, %u pixel and %u vertex shaders, %u alone, %.0f ms", s.megabytes, s.codes, s.pixels, s.vertices, s.alone, s.ms);
    return text;
}

}  // namespace

int main() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context)) &&
        FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context))) {
        printf("no Direct3D device\n1 checks, 1 failed\n");
        return 1;
    }
    // 1: nothing kept yet, and no library to ask by.
    {
        Told told;
        const auto s = Look(told);
        Check("1a a game that has made none", told.shaders.empty() && !s.pixels && !s.vertices, Text(s));
        const auto none = lateshaders::Find(nullptr, [&](const lateshaders::Found&) { ++told.twice; });
        Check("1b no Direct3D loaded", !told.twice && !none.pixels);
    }
    std::vector<std::vector<uint8_t>> ps, vs;
    for (int i = 0; i < 12; ++i) {
        char text[256];
        sprintf_s(text, "Texture2D t : register(t%d); float4 main(float4 p : SV_Position) : SV_Target { return t.Load(int3(p.xy, 0)) * %d.5; }", i % 4, i + 1);
        ps.push_back(Compile(text, i % 3 ? "ps_5_0" : "ps_4_0"));
        sprintf_s(text, "float4 main(uint i : SV_VertexID) : SV_Position { return float4(i, %d, 0, 1); }", i + 1);
        vs.push_back(Compile(text, i % 3 ? "vs_5_0" : "vs_4_0"));
    }
    const std::vector<uint8_t> cs = Compile("RWBuffer<uint> b : register(u0); [numthreads(4,1,1)] void main(uint3 i : SV_DispatchThreadID) { b[i.x] = i.x; }", "cs_5_0");

    Room codes(48u << 20), records(8u << 20), strangers(8u << 20);
    std::map<void*, std::pair<bool, const std::vector<uint8_t>*>> kept;
    const auto pixel = [&](int i) {
        ID3D11PixelShader* s = nullptr;
        device->CreatePixelShader(ps[i % ps.size()].data(), ps[i % ps.size()].size(), nullptr, &s);
        return s;
    };
    const auto vertex = [&](int i) {
        ID3D11VertexShader* s = nullptr;
        device->CreateVertexShader(vs[i % vs.size()].data(), vs[i % vs.size()].size(), nullptr, &s);
        return s;
    };
    // 2: a game that has made 640 pixel and 260 vertex shaders, kept both its ways.
    for (int i = 0; i < 640; ++i) {
        ID3D11PixelShader* s = pixel(i);
        (i % 5 < 2 ? KeepAtStart : KeepAtLevel)(codes, records, s, ps[i % ps.size()]);
        kept[s] = {true, &ps[i % ps.size()]};
    }
    for (int i = 0; i < 260; ++i) {
        ID3D11VertexShader* s = vertex(i);
        (i % 5 < 2 ? KeepAtStart : KeepAtLevel)(codes, records, s, vs[i % vs.size()]);
        kept[s] = {false, &vs[i % vs.size()]};
    }
    const auto right = [&](const Told& told) {
        int wrong = 0;
        for (const auto& k : kept) {
            const auto t = told.shaders.find(k.first);
            wrong += t == told.shaders.end() || t->second.first != k.second.first || t->second.second != *k.second.second;
        }
        return wrong;
    };
    {
        Told told;
        const auto s = Look(told);
        Check("2a all 900 found, each with its own code and kind", right(told) == 0, Text(s));
        Check("2b each once, and nothing else", told.shaders.size() == kept.size() && !told.twice);
        Check("2c none alive without its code", s.alone == 0, std::to_string(s.alone));
    }
    // 3: what must not be taken for one.
    std::vector<ID3D11PixelShader*> alone;
    {
        // Code lying about by itself; a record whose size isn't its code's; a buffer of Direct3D's where the shader would be; compute shaders kept alike;
        // a record of a shader let go of, something else in its memory; a pointer into nothing.
        for (int i = 0; i < 50; ++i)
            codes.Put(ps[i % ps.size()].data(), ps[i % ps.size()].size());
        const auto code = reinterpret_cast<uint32_t>(codes.Put(ps[3].data(), ps[3].size()));
        const auto size = static_cast<uint32_t>(ps[3].size());
        for (int i = 0; i < 7; ++i)
            alone.push_back(pixel(i));
        const uint32_t odd[] = {0, reinterpret_cast<uint32_t>(alone[0]), code, code + size + 4, code + size + 4, 0};
        strangers.Put(odd, sizeof(odd));
        D3D11_BUFFER_DESC d{64, D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
        ID3D11Buffer* buffer = nullptr;
        device->CreateBuffer(&d, nullptr, &buffer);
        KeepAtStart(codes, strangers, buffer, ps[4]);
        ID3D11ComputeShader* compute[3] = {};
        for (auto& c : compute) {
            device->CreateComputeShader(cs.data(), cs.size(), nullptr, &c);
            KeepAtStart(codes, strangers, c, cs);
        }
        static uint32_t s_gone[16] = {0xFEEEFEEE, 0xFEEEFEEE};
        KeepAtLevel(codes, strangers, s_gone, ps[5]);
        KeepAtStart(codes, strangers, reinterpret_cast<void*>(0x00000010), ps[6]);
        KeepAtStart(codes, strangers, reinterpret_cast<void*>(0xDEADBEE1), ps[6]);
        Told told;
        const auto s = Look(told);
        Check("3a the 900 still found right", right(told) == 0, Text(s));
        Check("3b nothing taken that isn't one of them", told.shaders.size() == kept.size(), std::to_string(told.shaders.size()) + " told");
        Check("3c the seven alive with no code of theirs counted", s.alone == 7, std::to_string(s.alone));
        // Memory the graphics driver maps for writing (write-combined): never read.
        Room combined(1u << 20, PAGE_READWRITE | PAGE_WRITECOMBINE);
        if (combined.at) {
            KeepAtStart(combined, combined, alone[1], ps[1]);
            Told again;
            Look(again);
            Check("3d write-combined memory isn't read", !again.shaders.count(alone[1]));
        }
    }
    // 4: memory that comes and goes on other threads while it's looked through, with the same things in it.
    {
        std::atomic<bool> stop{false};
        std::vector<std::thread> threads;
        for (int t = 0; t < 3; ++t)
            threads.emplace_back([&, t] {
                while (!stop) {
                    Room r(size_t{1} << (18 + t));
                    if (!r.at)
                        continue;
                    for (int i = 0; i < 40; ++i)
                        KeepAtStart(r, r, alone[2 + t], ps[t]);
                    Sleep(t);
                }
            });
        int wrong = 0;
        float worst = 0.0f;
        for (int i = 0; i < 12; ++i) {
            Told told;
            const auto s = Look(told);
            wrong += right(told);
            worst = s.ms > worst ? s.ms : worst;
        }
        stop = true;
        for (auto& t : threads)
            t.join();
        Check("4 memory that comes and goes: 12 looks, no fault, all right", wrong == 0, std::to_string(worst) + " ms the longest");
    }
    // 5: as much memory as the game has with a level up, full of numbers.
    {
        std::vector<Room*> full;
        for (int i = 0; i < 14; ++i) {
            auto* r = new Room(64u << 20);
            if (!r->at) {
                delete r;
                break;
            }
            auto* w = reinterpret_cast<uint32_t*>(r->at);
            uint32_t x = 0x9E3779B9u * static_cast<uint32_t>(i + 1);
            for (size_t k = 0; k < r->size / 4; ++k)
                w[k] = x = x * 1664525u + 1013904223u;
            full.push_back(r);
        }
        Told told;
        const auto s = Look(told);
        Check("5a the 900 out of a full memory", right(told) == 0 && told.shaders.size() == kept.size(), Text(s));
        Check("5b and soon enough (3 s at the most)", s.ms < 3000.0f, std::to_string(s.ms) + " ms");
        for (Room* r : full)
            delete r;
    }
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
