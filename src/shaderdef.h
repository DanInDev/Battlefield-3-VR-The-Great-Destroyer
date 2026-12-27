#pragma once

// What a compiled shader of the game's reads, told from its own bytecode (the RDEF chunk: all 4,251 of the game's shaders saved in build\ps carry it,
// 2026-12-16): which constant buffer, texture and sampler slots, and its $Globals block: the constants the game writes anew for each draw. In the first
// person's G-buffer pixel shaders that block is the light where the thing stands (slot 0, 64 bytes: lightProbeShR, G, B and O, the arms' skin's and the
// guns' alike), in a skinned vertex shader its bones. For the M67's kit (m67kit.cpp): what of a kept draw's bound slots is the draw's own and what an earlier
// draw's, left bound.
//
// Pure: no game calls, no logs, and never a byte read past those given, whatever they say (tools/m67kittest.cpp, on every one of build\ps too).

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace shaderdef {

constexpr int kCbSlots = 14, kTextureSlots = 32, kSamplerSlots = 16;

struct Reads {
    uint32_t cbs = 0;       // bit i: it reads constant buffer slot i
    uint32_t textures = 0;  // bit i: a texture in shader resource slot i (0 to 31)
    uint32_t buffers = 0;   // bit i: a buffer there (typed, structured, raw or a tbuffer)
    uint32_t samplers = 0;  // bit i: sampler slot i
    uint8_t dimension[kTextureSlots] = {};  // of each texture, as it declares it (D3D11_SRV_DIMENSION's numbers: 4 a Texture2D, 5 an array, 9 a cube)
    int globals = -1;       // its $Globals block's slot (-1: none)
    uint32_t globalsBytes = 0;
    uint32_t block = 0;     // ... that block as a number: its slot and size, and each constant's name, place and size (0: none): two shaders with the
                            // same one read the very same block there
};

// The first 8 bytes of a compiled shader's own checksum (the 16 bytes after "DXBC"), as shaders.cpp tells shaders apart. 0: no such thing.
inline uint64_t SumOf(const void* code, size_t size) {
    uint64_t c = 0;
    if (!code || size < 20 || std::memcmp(code, "DXBC", 4) != 0)
        return 0;
    std::memcpy(&c, static_cast<const uint8_t*>(code) + 4, sizeof(c));
    return c ? c : 1;
}

namespace detail {
struct Bytes {
    const uint8_t* p = nullptr;
    size_t n = 0;
    bool Word(size_t at, uint32_t& out) const {
        if (at > n || n - at < 4)
            return false;
        std::memcpy(&out, p + at, 4);
        return true;
    }
    // A text at at, ended within the bytes (null: not).
    const char* Text(size_t at) const {
        if (at >= n || !std::memchr(p + at, 0, n - at))
            return nullptr;
        return reinterpret_cast<const char*>(p + at);
    }
};
inline void Mix(uint32_t& h, const void* data, size_t n) {
    const auto* b = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; ++i)
        h = (h ^ b[i]) * 16777619u;
}
inline void Mix(uint32_t& h, uint32_t v) { Mix(h, &v, sizeof(v)); }
}  // namespace detail

// What code (size bytes, "DXBC" whole) reads, into out. False: no such code, no RDEF chunk, or one that says what its bytes don't hold (out emptied).
inline bool Read(const void* code, size_t size, Reads& out) {
    out = Reads{};
    detail::Bytes file{static_cast<const uint8_t*>(code), size};
    uint32_t total = 0, chunks = 0;
    if (!code || size < 32 || std::memcmp(code, "DXBC", 4) != 0 || !file.Word(24, total) || !file.Word(28, chunks) || total > size || chunks > 64)
        return false;
    detail::Bytes r;
    for (uint32_t i = 0; i < chunks && !r.p; ++i) {
        uint32_t at = 0, bytes = 0;
        if (!file.Word(32 + static_cast<size_t>(i) * 4, at) || !file.Word(static_cast<size_t>(at) + 4, bytes) || at + 8ull + bytes > size)
            return false;
        if (std::memcmp(file.p + at, "RDEF", 4) == 0)
            r = detail::Bytes{file.p + at + 8, bytes};
    }
    uint32_t blocks = 0, blocksAt = 0, binds = 0, bindsAt = 0, word = 0;
    if (!r.p || !r.Word(0, blocks) || !r.Word(4, blocksAt) || !r.Word(8, binds) || !r.Word(12, bindsAt) || blocks > 64 || binds > 256)
        return false;
    // (Shader model 5 writes each record's size after the header, "RD11"; model 4's are these.)
    uint32_t blockSize = 24, bindSize = 32, constantSize = 24;
    if (r.Word(28, word) && word == 0x31314452u)
        if (!r.Word(36, blockSize) || !r.Word(40, bindSize) || !r.Word(44, constantSize) || blockSize < 24 || bindSize < 32 || constantSize < 12 ||
            blockSize > 256 || bindSize > 256 || constantSize > 256)
            return false;
    Reads got;
    const char* globalsName = "$Globals";
    for (uint32_t i = 0; i < binds; ++i) {
        const uint64_t at = bindsAt + static_cast<uint64_t>(i) * bindSize;
        uint32_t name = 0, type = 0, dimension = 0, point = 0, count = 0;
        if (at > r.n || !r.Word(static_cast<size_t>(at), name) || !r.Word(static_cast<size_t>(at) + 4, type) || !r.Word(static_cast<size_t>(at) + 12, dimension) ||
            !r.Word(static_cast<size_t>(at) + 20, point) || !r.Word(static_cast<size_t>(at) + 24, count))
            return false;
        const char* text = r.Text(name);
        if (!text || count > 128)
            return false;
        for (uint32_t k = 0; k < (count ? count : 1u); ++k) {
            const uint32_t slot = point + k;
            if (type == 0) {  // a constant buffer
                if (slot >= static_cast<uint32_t>(kCbSlots))
                    return false;
                got.cbs |= 1u << slot;
                if (std::strcmp(text, globalsName) == 0)
                    got.globals = static_cast<int>(slot);
            } else if (type == 3) {  // a sampler
                if (slot >= static_cast<uint32_t>(kSamplerSlots))
                    return false;
                got.samplers |= 1u << slot;
            } else if (type == 2 && dimension != 1 && dimension != 11) {  // a texture (a Buffer<> is type 2 too, of dimension 1)
                if (slot >= static_cast<uint32_t>(kTextureSlots))
                    return false;
                got.textures |= 1u << slot;
                got.dimension[slot] = static_cast<uint8_t>(dimension > 255 ? 255 : dimension);
            } else if (type == 1 || type == 2 || type == 5 || type == 7) {
                if (slot >= static_cast<uint32_t>(kTextureSlots))
                    return false;
                got.buffers |= 1u << slot;
            }
        }
    }
    if (got.globals >= 0) {
        bool found = false;
        for (uint32_t i = 0; i < blocks && !found; ++i) {
            const uint64_t at = blocksAt + static_cast<uint64_t>(i) * blockSize;
            uint32_t name = 0, constants = 0, constantsAt = 0, bytes = 0;
            if (at > r.n || !r.Word(static_cast<size_t>(at), name) || !r.Word(static_cast<size_t>(at) + 4, constants) ||
                !r.Word(static_cast<size_t>(at) + 8, constantsAt) || !r.Word(static_cast<size_t>(at) + 12, bytes))
                return false;
            const char* text = r.Text(name);
            if (!text || constants > 4096)
                return false;
            if (std::strcmp(text, globalsName) != 0)
                continue;
            found = true;
            uint32_t h = 2166136261u;
            detail::Mix(h, static_cast<uint32_t>(got.globals));
            detail::Mix(h, bytes);
            detail::Mix(h, constants);
            for (uint32_t k = 0; k < constants; ++k) {
                const uint64_t c = constantsAt + static_cast<uint64_t>(k) * constantSize;
                uint32_t constant = 0, place = 0, length = 0;
                if (c > r.n || !r.Word(static_cast<size_t>(c), constant) || !r.Word(static_cast<size_t>(c) + 4, place) || !r.Word(static_cast<size_t>(c) + 8, length))
                    return false;
                const char* called = r.Text(constant);
                if (!called)
                    return false;
                detail::Mix(h, called, std::strlen(called) + 1);
                detail::Mix(h, place);
                detail::Mix(h, length);
            }
            got.globalsBytes = bytes;
            got.block = h ? h : 1u;
        }
        if (!found)
            return false;
    }
    out = got;
    return true;
}

}  // namespace shaderdef
