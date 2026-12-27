#pragma once
// The game's shaders made before the mod was in.
//
// The mod knows a shader by its code, and Direct3D hands nobody a shader's code once it is made: shaders.cpp takes it as the game makes one. But the mod gets in
// some three seconds after the game starts (injector\main.cpp), and a quick PC has made its first hundreds by then. On a player's PC the mod was 67 ms ahead of
// them (a player's report, 2026-12-26); a little later, and it never knew the vignette's and the exposure's (postpin.h, eyetone.h: a darker rim, one eye brighter
// than the other) nor the sky's (skyrays.h), with not a word in the log. On the PC the mod is made on it was always two seconds ahead.
//
// The game keeps every shader beside its code for as long as it lives (read in the running game, 2026-12-26):
//   its start's:   { the shader, the code's begin, its end, the end of its room, ... }   a vector of bytes right after the pointer
//   a level's:     { the shader, a count, the code, its size, ... }
// and the code is the very piece handed to Direct3D: "DXBC", its checksum, 1, its size. So no address and no class of the game's is needed, and both of its
// builds are read alike: first every piece of such code in the process's own memory, then every word that points at one and has a shader of Direct3D's before it.
//
// Everything is read by ReadProcessMemory (memory that goes away meanwhile is a short read, never a fault), and only plain memory of the process's own: never
// what the graphics driver maps for writing (uncached: reading that is a hundred times slower, amd-slow-reads).
#include <windows.h>

#include <emmintrin.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lateshaders {

struct Found {
    void* shader;         // an ID3D11PixelShader (pixel) or an ID3D11VertexShader
    bool pixel;
    const uint8_t* code;  // a copy, good for the call
    size_t size;
};
struct Stats {
    unsigned megabytes = 0;  // read, a pass
    unsigned codes = 0;      // pieces of shader code in the memory
    unsigned pixels = 0, vertices = 0;
    unsigned alone = 0;      // shaders alive in the memory with no code found for them (the mod's own and other programs' among them)
    float ms = 0.0f;
};

constexpr uint32_t kDxbc = 0x43425844;  // "DXBC"
constexpr uint32_t kLeast = 64, kMost = 1u << 20;  // a shader's code, bytes
constexpr size_t kChunk = 1u << 20;
constexpr float kSlowestMbMs = 25.0f;  // a megabyte that takes longer is no plain memory: the rest of its region is left

namespace detail {

inline size_t Read(uintptr_t at, void* to, size_t size) {
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(at), to, size, &got) && !got)
        return 0;
    return got;
}
inline bool Word(uintptr_t at, uint32_t& v) { return at >= 0x10000 && !(at & 3) && Read(at, &v, 4) == 4; }

inline float Ms(const LARGE_INTEGER& from) {
    LARGE_INTEGER now, f;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&f);
    return static_cast<float>(1000.0 * static_cast<double>(now.QuadPart - from.QuadPart) / static_cast<double>(f.QuadPart));
}

// Each megabyte of the process's plain memory in turn: `with` gets its address, its words (16 bytes' boundary) and how many.
template <class F>
unsigned EachChunk(std::vector<uint32_t>& buffer, F&& with) {
    buffer.resize(kChunk / 4 + 4);
    auto* words = reinterpret_cast<uint32_t*>((reinterpret_cast<uintptr_t>(buffer.data()) + 15) & ~static_cast<uintptr_t>(15));
    SYSTEM_INFO si;
    const uintptr_t own[] = {reinterpret_cast<uintptr_t>(buffer.data()), reinterpret_cast<uintptr_t>(&si)};  // (this look's own room, and its stack)
    GetSystemInfo(&si);
    auto at = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
    const auto last = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
    uint64_t read = 0;
    MEMORY_BASIC_INFORMATION m;
    while (at < last && VirtualQuery(reinterpret_cast<LPCVOID>(at), &m, sizeof(m)) == sizeof(m)) {
        const auto base = reinterpret_cast<uintptr_t>(m.BaseAddress);
        const uintptr_t end = base + m.RegionSize;
        if (end <= at)
            break;
        // (PAGE_READWRITE and nothing beside it: no guard page, not uncached, not write-combined.)
        if (m.State == MEM_COMMIT && m.Type == MEM_PRIVATE && m.Protect == PAGE_READWRITE && !(own[0] >= base && own[0] < end) && !(own[1] >= base && own[1] < end)) {
            for (uintptr_t a = base; a < end; a += kChunk) {
                LARGE_INTEGER t;
                QueryPerformanceCounter(&t);
                const size_t got = Read(a, words, std::min<size_t>(kChunk, end - a));
                const float ms = Ms(t);
                read += got;
                if (got >= 16)
                    with(a, words, got / 4);
                if (!got || (got == kChunk && ms > kSlowestMbMs))
                    break;
            }
        }
        at = end;
    }
    return static_cast<unsigned>(read >> 20);
}

// Every place a word stands in, four at a time.
template <class F>
void EachPlaceOf(uint32_t value, const uint32_t* words, size_t count, F&& with) {
    const __m128i want = _mm_set1_epi32(static_cast<int>(value));
    size_t i = 0;
    for (; i + 4 <= count; i += 4) {
        const int hit = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(_mm_load_si128(reinterpret_cast<const __m128i*>(words + i)), want)));
        if (hit)
            for (int k = 0; k < 4; ++k)
                if (hit & (1 << k))
                    with(i + static_cast<size_t>(k));
    }
    for (; i < count; ++i)
        if (words[i] == value)
            with(i);
}

// What a piece of code is for: 0 a pixel shader, 1 a vertex shader (2 to 5: the others); -1 none told.
inline int KindOf(const uint8_t* code, size_t size) {
    uint32_t parts = 0;
    std::memcpy(&parts, code + 28, 4);
    for (uint32_t i = 0; i < parts && i < 32 && 32 + 4 * (i + 1) <= size; ++i) {
        uint32_t at = 0, name = 0, token = 0;
        std::memcpy(&at, code + 32 + 4 * i, 4);
        if (at > size - 12)
            continue;
        std::memcpy(&name, code + at, 4);
        if (name != 0x52444853 && name != 0x58454853)  // "SHDR", "SHEX"
            continue;
        std::memcpy(&token, code + at + 8, 4);
        return static_cast<int>(token >> 16);
    }
    return -1;
}

}  // namespace detail

// Every shader of the game's that's alive, each once, with its code. d3d: the library Direct3D's shaders are of (its image).
inline Stats Find(HMODULE d3d, const std::function<void(const Found&)>& found) {
    using namespace detail;
    Stats s;
    LARGE_INTEGER began;
    QueryPerformanceCounter(&began);
    const auto image = reinterpret_cast<uintptr_t>(d3d);
    if (!image)
        return s;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const uintptr_t imageEnd = image + reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew)->OptionalHeader.SizeOfImage;

    // The pieces of code. A map of the pages they begin in, so that the second pass asks the table for next to nothing. (What's noted here lies in the very
    // memory that is looked through: every address is noted as its complement, or the look would find its own notes and take them for the game's.)
    std::vector<uint32_t> buffer;
    std::unordered_map<uint32_t, uint32_t> codes;  // ~where: its size
    std::vector<uint32_t> pages(1u << 15);
    s.megabytes = EachChunk(buffer, [&](uintptr_t base, const uint32_t* words, size_t count) {
        EachPlaceOf(kDxbc, words, count, [&](size_t i) {
            uint32_t head[8];
            const uintptr_t at = base + 4 * i;
            if (Read(at, head, sizeof(head)) != sizeof(head) || head[0] != kDxbc || head[5] != 1 || head[6] < kLeast || head[6] > kMost || head[7] > 32)
                return;
            codes[~static_cast<uint32_t>(at)] = head[6];
            pages[at >> 17] |= 1u << ((at >> 12) & 31);
        });
    });
    s.codes = static_cast<unsigned>(codes.size());
    if (codes.empty()) {
        s.ms = Ms(began);
        return s;
    }

    // The words that point at one, with a shader just before: a vector's begin (its end is as far on as the code is long), or the code with its size after it.
    struct Candidate {
        uint32_t notShader, notTable, notCode, size;
        uint32_t Shader() const { return ~notShader; }
        uint32_t Code() const { return ~notCode; }
    };
    std::vector<Candidate> candidates;
    EachChunk(buffer, [&](uintptr_t base, const uint32_t* words, size_t count) {
        for (size_t i = 0; i < count; ++i) {
            const uint32_t w = words[i];
            if (!(pages[w >> 17] & (1u << ((w >> 12) & 31))))
                continue;
            const auto code = codes.find(~w);
            if (code == codes.end())
                continue;
            uint32_t round[5];  // three words before, the pointer, one after
            if (Read(base + 4 * i - 12, round, sizeof(round)) != sizeof(round) || round[3] != w || (round[4] != w + code->second && round[4] != code->second))
                continue;
            for (int before = 2; before >= 0; --before) {
                uint32_t table = 0;
                if (!Word(round[before], table) || table < image || table >= imageEnd)
                    continue;
                candidates.push_back({~round[before], ~table, ~w, code->second});
                break;
            }
        }
    });

    // Direct3D's pixel shaders are all of one class, its vertex shaders of another: whatever else stood there isn't.
    std::vector<uint8_t> code;
    std::vector<int> kinds(candidates.size(), -1);
    std::unordered_map<uint32_t, unsigned> votes[2];  // ~the class: how many
    for (size_t i = 0; i < candidates.size(); ++i) {
        const Candidate& c = candidates[i];
        code.resize(c.size);
        if (Read(c.Code(), code.data(), c.size) != c.size)
            continue;
        const int kind = KindOf(code.data(), c.size);
        if (kind == 0 || kind == 1)
            kinds[i] = kind, ++votes[kind][c.notTable];
    }
    uint32_t classes[2] = {};  // ~
    for (int kind = 0; kind < 2; ++kind) {
        unsigned most = 0;
        for (const auto& v : votes[kind])
            if (v.second > most)
                most = v.second, classes[kind] = v.first;
    }
    std::unordered_set<uint32_t> told;  // ~the shader
    for (size_t i = 0; i < candidates.size(); ++i) {
        const Candidate& c = candidates[i];
        uint32_t table = 0;
        if (kinds[i] < 0 || c.notTable != classes[kinds[i]] || told.count(c.notShader) || !Word(c.Shader(), table) || table != ~c.notTable)
            continue;
        code.resize(c.size);
        if (Read(c.Code(), code.data(), c.size) != c.size || KindOf(code.data(), c.size) != kinds[i])
            continue;
        told.insert(c.notShader);
        ++(kinds[i] == 0 ? s.pixels : s.vertices);
        found({reinterpret_cast<void*>(static_cast<uintptr_t>(c.Shader())), kinds[i] == 0, code.data(), c.size});
    }
    // Whatever is of the pixel shaders' class and wasn't told.
    if (classes[0])
        EachChunk(buffer, [&](uintptr_t base, const uint32_t* words, size_t count) {
            EachPlaceOf(~classes[0], words, count, [&](size_t i) { s.alone += !told.count(~static_cast<uint32_t>(base + 4 * i)); });
        });
    s.ms = Ms(began);
    return s;
}

}  // namespace lateshaders
