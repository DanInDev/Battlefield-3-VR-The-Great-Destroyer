#pragma once

// The file the mod remembers the game's own M67 draw in (m67kit.h): build\m67\kit.bin, made on the player's own PC from the player's own game, read again by
// the same mod there. The game's own data: never in the repository nor in a release.
//
// File (a Header, then the two draws, everything numbers of 32 bits), then the blobs it names, each at a place of 16 bytes' step: the shaders' compiled
// code, the input layouts' signatures, the mesh's and the constants' bytes, the textures' mips (each mip's rows tight, largest first). Nothing of it is
// believed before Check has said the whole of it holds together: the mod's version, the game's own exe (its PE stamp: a kit made with another build of the
// game is refused), its length, its checksum, then every place, size, count and index, worked out in 64 bits so that none can wrap.
//
// Pure: no game calls, no logs, no files (tools/m67kittest.cpp runs it: the round trip, every kind of damage).

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "hostrules.h"

namespace m67kitfile {

constexpr uint32_t kMagic = 0x4B37364Du;  // "M67K"
constexpr uint32_t kVersion = 1;          // told apart from every other layout of it, and from a kit whose making changed
constexpr uint32_t kMostFile = 96u << 20;   // bytes: a kit is a few MB (its textures); one that says more is none
constexpr int kMostCodes = 8, kMostBuffers = 80, kMostTextures = 48, kMostElements = 32, kMostMips = 15;
constexpr int kVbs = 8, kCbs = 14, kVsSrvs = 16, kPsSrvs = 32, kSamplers = 16;
constexpr uint32_t kTailBytes = hostrules::kPaletteBytes - hostrules::kBones * 48;
constexpr uint32_t kAppend = 0xFFFFFFFFu;  // D3D11_APPEND_ALIGNED_ELEMENT

// D3D11_BIND_FLAG's numbers.
constexpr uint32_t kBindVertex = 1, kBindIndex = 2, kBindConstants = 4;

struct Code {  // a shader's compiled code, or an input layout's signature
    uint32_t at, bytes;
    uint32_t sum[2];  // shaderdef::SumOf of it
};
struct Buffer {
    uint32_t at, bytes, bind;
};
struct Texture {  // a Texture2D of one slice, one sample; its view: every mip of it, in viewFormat
    uint32_t at, bytes, width, height, mips, format, viewFormat;
};
struct Element {  // D3D11_INPUT_ELEMENT_DESC
    char name[32];
    uint32_t index, format, slot, offset, perInstance, step;
};
struct Cb {
    uint32_t rule;    // hostrules::Cb: none, the pass's view, the palette (neither with a buffer), kOriginal (the buffer's bytes) or kPass (... where the
                      // pass has no such block)
    uint32_t bytes;
    uint32_t buffer;  // 1 + which; 0 none
};
enum : uint32_t { kSrvNone = 0, kSrvSaved = 1, kSrvPass = 2 };
struct Srv {
    uint32_t how;        // nothing, the texture saved, or the host pass's own of that dimension (D3D11_SRV_DIMENSION)
    uint32_t texture;    // 1 + which
    uint32_t dimension;
};
struct Sampler {  // D3D11_SAMPLER_DESC's 13 numbers
    uint32_t have;
    uint32_t desc[13];
};
struct Draw {
    uint32_t colour;  // written in the colour pass (the G-buffer), else the depth pass
    uint32_t count, start;
    int32_t base;
    uint32_t topology, ib, ibFormat, ibOffset;  // ib: 1 + which buffer
    struct Vb {
        uint32_t buffer, stride, offset;
    } vb[kVbs];
    uint32_t elements;
    Element element[kMostElements];
    uint32_t signature, vs, ps;  // 1 + which code (ps 0: none, a depth draw's)
    Cb vsCb[kCbs], psCb[kCbs];
    Srv vsSrv[kVsSrvs], psSrv[kPsSrvs];
    Sampler vsSampler[kSamplers], psSampler[kSamplers];
    uint32_t haveBlend, blend[66];  // D3D11_BLEND_DESC
    float blendFactor[4];
    uint32_t sampleMask;
    uint32_t haveDepth, depth[13];  // D3D11_DEPTH_STENCIL_DESC
    uint32_t stencilRef;
    uint32_t haveRaster, raster[10];  // D3D11_RASTERIZER_DESC
    uint32_t targets, format[hostrules::kTargets], depthFormat, samples;  // the pass it was drawn in (hostrules::Pass, less its picture's size)
    uint32_t tail[kTailBytes / 4];  // the per-draw block past the bones
};
struct Header {
    uint32_t magic, version;
    uint32_t stamp;                   // the game's exe (its PE stamp) the kit was made with
    uint32_t length;                  // of the whole file
    uint32_t sum[2];                  // Sum of everything but these two
    uint32_t headerBytes, drawBytes;  // these structures' own sizes: a layout changed without the version's number is another all the same
    uint32_t codes, buffers, textures, draws;
    uint32_t readersAt, readers;      // the game's pixel shaders that read the same block as a kPass slot's (shaderdef::Reads::block): each SumOf, sorted
    uint32_t width, height;           // the picture it was made in (said in the log, nothing more)
    Code code[kMostCodes];
    Buffer buffer[kMostBuffers];
    Texture texture[kMostTextures];
};
constexpr int kDraws = 2;  // [0] the colour draw, [1] the depth draw
struct File {
    Header head;
    Draw draw[kDraws];
};
static_assert(sizeof(File) % 4 == 0 && sizeof(Element) == 56 && sizeof(Sampler) == 56);

// ---------------------------------------------------------------- a texture's bytes

// A format's blocks: side texels a side (1, or 4 for the BC ones), bytes each. False: not one a kit holds (a depth, a video or an unknown one). DXGI_FORMAT's
// numbers.
inline bool FormatOf(uint32_t format, uint32_t& side, uint32_t& bytes) {
    const auto is = [&](uint32_t lo, uint32_t hi) { return format >= lo && format <= hi; };
    side = 1, bytes = 0;
    if (is(70, 72) || is(79, 81))  // BC1, BC4
        side = 4, bytes = 8;
    else if (is(73, 78) || is(82, 84) || is(94, 99))  // BC2, BC3, BC5, BC6H, BC7
        side = 4, bytes = 16;
    else if (is(1, 4))  // R32G32B32A32
        bytes = 16;
    else if (is(9, 18))  // R16G16B16A16, R32G32
        bytes = 8;
    else if (is(23, 39) || is(41, 43) || format == 67 || is(87, 88) || is(90, 93))  // R10G10B10A2, R11G11B10, R8G8B8A8, R16G16, R32, R9G9B9E5, B8G8R8A8 and X8
        bytes = 4;
    else if (is(48, 54) || is(56, 59) || is(85, 86))  // R8G8, R16, B5G6R5, B5G5R5A1
        bytes = 2;
    else if (is(60, 65))  // R8, A8
        bytes = 1;
    return bytes != 0;
}
inline bool BlockFormat(uint32_t format) {
    uint32_t side = 0, bytes = 0;
    return FormatOf(format, side, bytes) && side == 4;
}
struct Mip {
    uint32_t width, height;  // texels
    uint32_t row, rows;      // bytes a row of blocks, how many of them
};
inline bool MipOf(uint32_t format, uint32_t width, uint32_t height, uint32_t mip, Mip& out) {
    uint32_t side = 0, bytes = 0;
    if (!FormatOf(format, side, bytes) || !width || !height || width > 16384 || height > 16384 || mip >= static_cast<uint32_t>(kMostMips))
        return false;
    out.width = width >> mip ? width >> mip : 1u;
    out.height = height >> mip ? height >> mip : 1u;
    out.row = (out.width + side - 1) / side * bytes;
    out.rows = (out.height + side - 1) / side;
    return true;
}
// Every mip from 0 to mips - 1, tight. False: not a texture (no such format, more mips than its size has, a BC one whose largest mip isn't whole blocks).
inline bool ChainBytes(uint32_t format, uint32_t width, uint32_t height, uint32_t mips, uint64_t& total) {
    total = 0;
    if (!mips || mips > static_cast<uint32_t>(kMostMips))
        return false;
    const uint32_t longer = width > height ? width : height;
    if (mips > 1 && !(longer >> (mips - 1)))
        return false;
    if (BlockFormat(format) && (width % 4 || height % 4))
        return false;
    for (uint32_t m = 0; m < mips; ++m) {
        Mip one;
        if (!MipOf(format, width, height, m, one))
            return false;
        total += static_cast<uint64_t>(one.row) * one.rows;
    }
    return total > 0 && total <= kMostFile;
}

// ---------------------------------------------------------------- the checksum

// FNV-1a of 64 bits by words of 32 over the whole file but its own two words: each step can be undone, so a file with any one word changed has another.
inline uint64_t Sum(const uint8_t* file, size_t size) {
    const uint32_t skip = static_cast<uint32_t>(offsetof(Header, sum) / 4);
    const size_t words = size / 4;
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < words; ++i) {
        if (i == skip || i == skip + 1)
            continue;
        uint32_t w;
        std::memcpy(&w, file + i * 4, 4);
        h = (h ^ w) * 1099511628211ull;
    }
    return h;
}

// ---------------------------------------------------------------- Check

namespace detail {
inline bool Blob(uint32_t at, uint64_t bytes, uint32_t length) {
    return at % 16 == 0 && at >= sizeof(File) && bytes > 0 && static_cast<uint64_t>(at) + bytes <= length;
}
inline bool Code1(uint32_t which, const Header& h) { return which >= 1 && which <= h.codes; }
inline const char* CheckCbs(const Cb (&cbs)[kCbs], const Header& h, bool vertex) {
    int views = 0, palettes = 0;
    for (const Cb& c : cbs) {
        switch (static_cast<hostrules::Cb>(c.rule)) {
        case hostrules::Cb::kNone:
            if (c.buffer || c.bytes)  // (a slot of no rule names nothing: m67kit.cpp's MakeObjects takes whatever buffer a slot names)
                return "damaged: a constant buffer";
            break;
        case hostrules::Cb::kView:
            if (!c.bytes || c.bytes > 65536 || c.buffer)
                return "damaged: a view's constants";
            ++views;
            break;
        case hostrules::Cb::kPalette:
            if (c.buffer)
                return "damaged: the bones' constants";
            ++palettes;
            break;
        case hostrules::Cb::kOriginal:
        case hostrules::Cb::kPass:
            if (c.buffer < 1 || c.buffer > h.buffers || !(h.buffer[c.buffer - 1].bind & kBindConstants) || h.buffer[c.buffer - 1].bytes != c.bytes)
                return "damaged: a constant buffer";
            break;
        default: return "damaged: a constant buffer's rule";
        }
    }
    return vertex && (!views || !palettes) ? "damaged: no view or no bones in a vertex shader's constants" : nullptr;
}
inline const char* CheckDraw(const Draw& d, const Header& h) {
    if (!d.count || d.count > (1u << 22) || d.start > (1u << 24) || d.base < -(1 << 24) || d.base > (1 << 24))
        return "damaged: a draw's indices";
    if (d.topology < 1 || d.topology > 5)
        return "damaged: a draw's kind of triangles";
    if (d.ib < 1 || d.ib > h.buffers || !(h.buffer[d.ib - 1].bind & kBindIndex) || (d.ibFormat != 57 && d.ibFormat != 42))
        return "damaged: an index buffer";
    const uint64_t last = d.ibOffset + (static_cast<uint64_t>(d.start) + d.count) * (d.ibFormat == 57 ? 2 : 4);
    if (last > h.buffer[d.ib - 1].bytes)
        return "damaged: a draw past its indices";
    for (const Draw::Vb& v : d.vb)
        if (v.buffer && (v.buffer > h.buffers || !(h.buffer[v.buffer - 1].bind & kBindVertex) || v.stride > 2048 || v.offset >= h.buffer[v.buffer - 1].bytes))
            return "damaged: a vertex buffer";
    if (d.elements < 1 || d.elements > static_cast<uint32_t>(kMostElements))
        return "damaged: an input layout";
    for (uint32_t i = 0; i < d.elements; ++i) {
        const Element& e = d.element[i];
        if (!e.name[0] || !std::memchr(e.name, 0, sizeof(e.name)) || e.index > 64 || !e.format || e.format > 190 || e.slot >= static_cast<uint32_t>(kVbs) ||
            !d.vb[e.slot].buffer || (e.offset != kAppend && e.offset > 2048) || e.perInstance > 1 || e.step > (1u << 20))
            return "damaged: an input layout";
    }
    if (!Code1(d.signature, h) || !Code1(d.vs, h) || (d.ps && !Code1(d.ps, h)) || (d.colour && !d.ps))
        return "damaged: a draw's shaders";
    if (const char* why = CheckCbs(d.vsCb, h, true))
        return why;
    if (const char* why = CheckCbs(d.psCb, h, false))
        return why;
    for (const Srv& s : d.vsSrv)
        if (s.how > kSrvSaved || (s.how == kSrvSaved && (s.texture < 1 || s.texture > h.textures)))
            return "damaged: a vertex shader's texture";
    for (const Srv& s : d.psSrv)
        if (s.how > kSrvPass || (s.how == kSrvSaved && (s.texture < 1 || s.texture > h.textures)) || (s.how == kSrvPass && (s.dimension < 1 || s.dimension > 11)))
            return "damaged: a pixel shader's texture";
    for (const auto* stage : {&d.vsSampler, &d.psSampler})
        for (const Sampler& s : *stage)
            if (s.have > 1)
                return "damaged: a sampler";
    if (d.haveBlend > 1 || d.haveDepth > 1 || d.haveRaster > 1)
        return "damaged: a draw's states";
    if (d.targets > static_cast<uint32_t>(hostrules::kTargets) || !d.depthFormat || d.depthFormat > 190 || d.samples < 1 || d.samples > 32 ||
        (d.colour && !d.targets))
        return "damaged: a draw's pass";
    return nullptr;
}
}  // namespace detail

// Whether file (size bytes) is a kit made with this version of the mod and the game whose exe has that stamp, whole: null, or why not. Nothing of it is to
// be used before this has said null; then everything it names lies within it.
inline const char* Check(const uint8_t* file, size_t size, uint32_t stamp) {
    if (!file || size < sizeof(uint32_t) * 12)
        return "cut short";
    const auto& h = *reinterpret_cast<const Header*>(file);
    if (h.magic != kMagic)
        return "not a kit";
    if (h.version != kVersion || h.headerBytes != sizeof(Header) || h.drawBytes != sizeof(Draw))
        return "made by another version of the mod";
    if (!stamp || h.stamp != stamp)
        return "made with another build of the game";
    if (size < sizeof(File) || h.length != size)
        return h.length > size || size < sizeof(File) ? "cut short" : "longer than it was written";
    if (size > kMostFile || size % 16)
        return "of a size no kit has";
    const uint64_t sum = Sum(file, size);
    if (h.sum[0] != static_cast<uint32_t>(sum) || h.sum[1] != static_cast<uint32_t>(sum >> 32))
        return "damaged: its checksum is another";
    if (h.codes < 1 || h.codes > static_cast<uint32_t>(kMostCodes) || h.buffers < 1 || h.buffers > static_cast<uint32_t>(kMostBuffers) ||
        h.textures > static_cast<uint32_t>(kMostTextures) || h.draws != static_cast<uint32_t>(kDraws))
        return "damaged: its counts";
    for (uint32_t i = 0; i < h.codes; ++i)
        if (!detail::Blob(h.code[i].at, h.code[i].bytes, h.length) || h.code[i].bytes < 32 || std::memcmp(file + h.code[i].at, "DXBC", 4) != 0)
            return "damaged: a shader's code";
    for (uint32_t i = 0; i < h.buffers; ++i) {
        const Buffer& b = h.buffer[i];
        if (!detail::Blob(b.at, b.bytes, h.length) || !b.bind || b.bind > 7 || (b.bind & kBindConstants && (b.bind != kBindConstants || b.bytes > 65536 || b.bytes % 16)))
            return "damaged: a buffer";
    }
    for (uint32_t i = 0; i < h.textures; ++i) {
        const Texture& t = h.texture[i];
        uint64_t bytes = 0;
        uint32_t side = 0, block = 0, viewSide = 0, viewBlock = 0;
        if (!ChainBytes(t.format, t.width, t.height, t.mips, bytes) || bytes != t.bytes || !detail::Blob(t.at, t.bytes, h.length) ||
            !FormatOf(t.format, side, block) || !FormatOf(t.viewFormat, viewSide, viewBlock) || side != viewSide || block != viewBlock)
            return "damaged: a texture";
    }
    if (h.readers > 65536 || (h.readers && !detail::Blob(h.readersAt, static_cast<uint64_t>(h.readers) * 8, h.length)))
        return "damaged: its shaders' list";
    const auto& f = *reinterpret_cast<const File*>(file);
    if (f.draw[0].colour != 1 || f.draw[1].colour != 0)
        return "damaged: its draws";
    for (const Draw& d : f.draw)
        if (const char* why = detail::CheckDraw(d, h))
            return why;
    return nullptr;
}

// ---------------------------------------------------------------- making one

// A blob's place at the file's end so far (end: from sizeof(File), made a step of 16), the end moved on past it. False: past what a kit may be.
inline bool Place(uint64_t& end, uint64_t bytes, uint32_t& at) {
    end = (end + 15) / 16 * 16;
    if (bytes > kMostFile || end + bytes > kMostFile)
        return false;
    at = static_cast<uint32_t>(end);
    end += bytes;
    return true;
}
// The header's last words, once everything else of the file (size bytes, a step of 16) is written.
inline void Seal(uint8_t* file, size_t size, uint32_t stamp) {
    auto& h = *reinterpret_cast<Header*>(file);
    h.magic = kMagic, h.version = kVersion, h.stamp = stamp, h.length = static_cast<uint32_t>(size);
    h.headerBytes = sizeof(Header), h.drawBytes = sizeof(Draw), h.draws = kDraws;
    const uint64_t sum = Sum(file, size);
    h.sum[0] = static_cast<uint32_t>(sum), h.sum[1] = static_cast<uint32_t>(sum >> 32);
}

// ---------------------------------------------------------------- one kit against another

// Whether a kit of now would show the colour draw's textures better than the one on the disk: every slot that has one saved still has one at least as
// large with at least as many mips, and one of them larger or with more (or one saved that wasn't). Never one with any less.
inline bool Better(const File& now, const File& was) {
    bool more = false;
    for (int i = 0; i < kPsSrvs; ++i) {
        const Srv& n = now.draw[0].psSrv[i];
        const Srv& w = was.draw[0].psSrv[i];
        if (w.how == kSrvSaved && n.how != kSrvSaved)
            return false;
        if (n.how != kSrvSaved)
            continue;
        if (w.how != kSrvSaved) {
            more = true;
            continue;
        }
        const Texture& a = now.head.texture[n.texture - 1];
        const Texture& b = was.head.texture[w.texture - 1];
        if (a.width < b.width || a.height < b.height || a.mips < b.mips)
            return false;
        more = more || a.width > b.width || a.height > b.height || a.mips > b.mips;
    }
    return more;
}
// Whether a draw now is of the pass it was when the kit was made (its targets, their formats, its depth's and the samples): else the kit can't be drawn there.
inline bool SamePass(const Draw& was, const hostrules::Pass& now) {
    if ((was.colour != 0) != now.colour || was.targets != now.targets || was.depthFormat != now.depthFormat || was.samples != now.samples)
        return false;
    for (uint32_t i = 0; i < was.targets; ++i)
        if (was.format[i] != now.format[i])
            return false;
    return true;
}

}  // namespace m67kitfile
