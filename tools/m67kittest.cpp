// The M67's kit (src/m67kit.h, src/m67kit.cpp, src/m67kitfile.h, src/shaderdef.h), without the game.
//   f1-f9, the file alone (m67kitfile.h): a kit made by hand checked whole; every length cut short refused, every byte flipped refused, another version
//   of the mod, another build of the game, and each place, size, count and index made to overflow or to point past it (its checksum made right again,
//   so that the checks behind it are the ones that refuse it); Better (larger textures, never fewer or smaller) and SamePass.
//   s1-s3, shaderdef.h: what the test's own shaders read (their slots, the light probe's $Globals block the same in two pixel shaders, another in a
//   third), every length of cut-short code refused, and every one of the game's shaders saved in build\ps read (looked for in this folder's build\ps and
//   up to four folders up: SKIP if there's none).
//   k1-k22, on a software graphics card (WARP) with the mod's own creation hooks in (src/shaders.cpp on MinHook, as the game has them), the game's way
//   of drawing its M67 in first person mimicked (its skinned mesh, the colour draw and the depth draw from one vertex buffer at two places, the bones'
//   block with its tail, the view's 352 bytes, the pixel shader's light probe in its $Globals rewritten for each draw, a material's constants, a BC1
//   texture with its mips, a texture streamed in from its second mip, one the game draws into, an array of the world's, stale slots left bound by
//   earlier draws, a blend state with a factor, stencil 32): "first 0" keeps nothing; a run with no kit keeps the shaders' code and saves the kit once
//   the throw is over (the copies read back without waiting, a frame at a time); the PC's first place for it can't be written: the second; damaged or
//   another build's: refused; loaded on a NEW device it keeps nothing of the shaders made, makes and adopts it, and the grenade drawn by HostBones in
//   the hand is the game's own draw's pixels, colour and depth, in the arms' own light and with the arms' pass's texture where it reads the same (else
//   as saved); a refused capture leaves it; the game's own draw replaces it, its larger texture saved again (to the first place now, the second
//   gone); Clear, "first 0" and back, another device: adopted again each time; another kind of pass: forgotten. No device left with a reference of the
//   kit's (each device's count back to nothing).
//   k21-k22: no kit and the game's M67 drawn with shaders made before the mod kept their code: none saved that run, said; CreateInputLayout not hooked
//   (before the file's read and after it): nothing learnt, nothing taken from the throw.
//   k23-k24: through the creation hooks while learning, the game gets the very answer and out pointer Direct3D gives (made, only checked, refused);
//   what learning keeps on the game's objects stops at kMostKept, said once.
//   p1-p9, the run's first take made ready (src/m67prime.h), its rules alone: the hands settled first (never at their first frames, nor by a frame read
//   before theirs); once a pass; done once each eye met had its colour and its depth drawn (two frames), in part after kMostFrames tried, a pass not of
//   the grenade's kind no eye met; a grenade taken first ends it; owed anew, everything forgotten; owed with no pass met, never over; the mod's arms
//   drawn kSettleFrames frames running first (ArmsRun: never on the frame they come back after a scene, a seat or a ride).
//   k25, on WARP with the kit just adopted (between k10 and k11): its draws drawn at all-zero bones after the arms' draw in each pass as skin.cpp's
//   PrimeGrenade draws them: nothing of them on the picture (colour and depth as the arms' alone), once a pass however often asked, done in two frames,
//   never told to the kit as its first grenade drawn (k11's take after it says so, its pixels the game's own draw's as before). k26: the kit's
//   adoptions counted (one at the run's start, one more at each adoption again: everything let go of, "first 0" and back, another device).
// Prints PASS, FAIL, SKIP or INFO per check; the exit code is the failures. WARP not there: the k checks are skipped (said).

#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>
#include <MinHook.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../src/gunhost.h"
#include "../src/hostrules.h"
#include "../src/m67kit.h"
#include "../src/m67kitfile.h"
#include "../src/m67prime.h"
#include "../src/shaderdef.h"
#include "../src/shaders.h"

// The mod's log (src/log.h): every line kept to be looked through, and shown. The vignette's pin (shaders.cpp tells it each pixel shader): nothing.
namespace logx {
std::mutex g_mutex;
std::vector<std::string> g_lines;
void Write(const char* fmt, ...) {
    char line[4096];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    std::lock_guard lock(g_mutex);
    g_lines.emplace_back(line);
    std::printf("  log: %s\n", line);
}
}  // namespace logx
namespace postpin {
void NoteShader(ID3D11PixelShader*, uint64_t, const void*, size_t) {}
}  // namespace postpin
namespace jethud {
void NoteShader(ID3D11PixelShader*, const void*, size_t) {}
}  // namespace jethud
namespace lensround {
void NoteShader(ID3D11PixelShader*, uint64_t, const void*, size_t) {}
}  // namespace lensround

namespace {

namespace kf = m67kitfile;
using hostrules::Cb;

int g_checks = 0, g_failures = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failures;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    std::fflush(stdout);
}
template <typename... Args>
void CheckF(bool ok, const char* format, Args... args) {
    char line[2400];
    std::snprintf(line, sizeof(line), format, args...);
    Check(ok, line);
}
template <typename... Args>
void InfoF(const char* format, Args... args) {
    char line[1600];
    std::snprintf(line, sizeof(line), format, args...);
    std::printf("INFO %s\n", line);
}

size_t LogMark() {
    std::lock_guard lock(logx::g_mutex);
    return logx::g_lines.size();
}
// Whether a line said since from has this text in it.
bool Said(const char* text, size_t from = 0) {
    std::lock_guard lock(logx::g_mutex);
    for (size_t i = from; i < logx::g_lines.size(); ++i)
        if (logx::g_lines[i].find(text) != std::string::npos)
            return true;
    return false;
}

template <typename T>
void SafeRelease(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

constexpr uint32_t kStamp = 0x6B073CB0u, kOtherStamp = 0x511C9356u;  // (as the 2026-12-10 build's and the original's)

// ---------------------------------------------------------------- f: the file alone

// A kit made by hand: three codes (a vertex shader, a pixel shader, a layout's signature), an index, a vertex and a constant buffer, a texture of 4
// mips, two readers; the colour draw and the depth draw as the game's M67's are (from one vertex buffer at two places, 72 indices each).
std::vector<uint8_t> HandMade(uint32_t stamp) {
    auto f = std::make_unique<kf::File>();
    std::memset(f.get(), 0, sizeof(kf::File));
    kf::Header& h = f->head;
    uint64_t end = sizeof(kf::File);
    h.codes = 3;
    for (uint32_t i = 0; i < 3; ++i) {
        h.code[i].bytes = 48 + i * 16;
        kf::Place(end, h.code[i].bytes, h.code[i].at);
    }
    const uint32_t bytes[3] = {288, 640, 256}, bind[3] = {kf::kBindIndex, kf::kBindVertex, kf::kBindConstants};
    h.buffers = 3;
    for (uint32_t i = 0; i < 3; ++i) {
        h.buffer[i].bytes = bytes[i], h.buffer[i].bind = bind[i];
        kf::Place(end, bytes[i], h.buffer[i].at);
    }
    h.textures = 1;
    kf::Texture& t = h.texture[0];
    t.width = 8, t.height = 8, t.mips = 4, t.format = 28, t.viewFormat = 29;
    uint64_t chain = 0;
    kf::ChainBytes(t.format, t.width, t.height, t.mips, chain);
    t.bytes = static_cast<uint32_t>(chain);
    kf::Place(end, t.bytes, t.at);
    h.readers = 2;
    kf::Place(end, 16, h.readersAt);
    h.width = 64, h.height = 64;
    for (int k = 0; k < kf::kDraws; ++k) {
        kf::Draw& d = f->draw[k];
        const bool colour = k == 0;
        d.colour = colour ? 1 : 0;
        d.count = 72, d.start = colour ? 0 : 72;
        d.topology = 4, d.ib = 1, d.ibFormat = 57;
        d.vb[0] = {2, colour ? 24u : 16u, colour ? 0u : 384u};
        const auto element = [&](int i, const char* name, uint32_t format, uint32_t offset) {
            std::strcpy(d.element[i].name, name);
            d.element[i].format = format, d.element[i].offset = offset;
        };
        element(0, "POSITION", 6, 0);
        if (colour) {
            d.elements = 3;
            element(1, "TEXCOORD", 16, 12);
            element(2, "BLENDINDICES", 42, 20);
        } else {
            d.elements = 2;
            element(1, "BLENDINDICES", 42, 12);
        }
        d.signature = 3, d.vs = 1, d.ps = colour ? 2 : 0;
        d.vsCb[0] = {static_cast<uint32_t>(Cb::kPalette), 4096, 0};
        d.vsCb[2] = {static_cast<uint32_t>(Cb::kView), 352, 0};
        if (colour) {
            d.psCb[0] = {static_cast<uint32_t>(Cb::kPass), 256, 3};
            d.psCb[2] = {static_cast<uint32_t>(Cb::kView), 352, 0};
            d.psSrv[0] = {kf::kSrvSaved, 1, 4};
            d.psSrv[1] = {kf::kSrvPass, 0, 4};
            d.psSampler[0].have = 1;
            d.targets = 3;
            d.format[0] = d.format[1] = d.format[2] = 28;
        }
        d.blendFactor[0] = d.blendFactor[1] = d.blendFactor[2] = d.blendFactor[3] = 1.0f;
        d.sampleMask = 0xFFFFFFFFu;
        d.stencilRef = 32;
        d.depthFormat = 45, d.samples = 1;
    }
    std::vector<uint8_t> out(static_cast<size_t>((end + 15) / 16 * 16), 0);
    std::memcpy(out.data(), f.get(), sizeof(kf::File));
    for (uint32_t i = 0; i < h.codes; ++i) {
        std::memcpy(out.data() + h.code[i].at, "DXBC", 4);
        for (uint32_t b = 4; b < h.code[i].bytes; ++b)
            out[h.code[i].at + b] = static_cast<uint8_t>(i * 31 + b);
    }
    for (uint32_t i = 0; i < 144; ++i) {  // (the indices: 0 to 15, each draw's own)
        const uint16_t v = static_cast<uint16_t>(i % 16);
        std::memcpy(out.data() + h.buffer[0].at + i * 2, &v, 2);
    }
    for (uint32_t b = 0; b < h.buffer[1].bytes; ++b)
        out[h.buffer[1].at + b] = static_cast<uint8_t>(b * 7);
    for (uint32_t b = 0; b < h.buffer[2].bytes; ++b)
        out[h.buffer[2].at + b] = static_cast<uint8_t>(b * 3);
    for (uint32_t b = 0; b < t.bytes; ++b)
        out[t.at + b] = static_cast<uint8_t>(b * 13);
    const uint64_t readers[2] = {0x1111222233334444ull, 0x5555666677778888ull};
    std::memcpy(out.data() + h.readersAt, readers, sizeof(readers));
    kf::Seal(out.data(), out.size(), stamp);
    return out;
}
kf::File& FileOf(std::vector<uint8_t>& b) {
    return *reinterpret_cast<kf::File*>(b.data());
}
// The checksum made right again for what's in it now (Seal's other words left as they are).
void Resum(std::vector<uint8_t>& b) {
    const uint64_t sum = kf::Sum(b.data(), b.size());
    kf::Header& h = FileOf(b).head;
    h.sum[0] = static_cast<uint32_t>(sum), h.sum[1] = static_cast<uint32_t>(sum >> 32);
}
bool Has(const char* why, const char* text) {
    return why && std::strstr(why, text) != nullptr;
}
const char* Or(const char* why) {
    return why ? why : "taken";
}

void FileChecks() {
    const std::vector<uint8_t> good = HandMade(kStamp);
    const char* whole = kf::Check(good.data(), good.size(), kStamp);
    CheckF(!whole, "f1 a kit made by hand (%zu bytes: two draws, 3 codes, 3 buffers, a texture of 4 mips, 2 readers) is whole: %s", good.size(),
           whole ? whole : "nothing wrong");
    CheckF(Has(kf::Check(good.data(), good.size(), kOtherStamp), "another build of the game") && Has(kf::Check(good.data(), good.size(), 0), "another build"),
           "f2 the same kit with another build of the game running (its exe's stamp another, or not known): refused (%s)",
           Or(kf::Check(good.data(), good.size(), kOtherStamp)));
    // Every length short of it: refused, nothing read past what's given (each a buffer of exactly that length).
    int cutAccepted = 0;
    for (size_t n = 0; n < good.size(); ++n) {
        std::vector<uint8_t> cut(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(n));
        if (!kf::Check(cut.empty() ? nullptr : cut.data(), cut.size(), kStamp))
            ++cutAccepted;
    }
    CheckF(cutAccepted == 0 && Has(kf::Check(good.data(), good.size() - 16, kStamp), "cut short"),
           "f3 every length cut short (0 to %zu bytes) refused: %d taken (%s)", good.size() - 1, cutAccepted, Or(kf::Check(good.data(), good.size() - 16, kStamp)));
    // Every byte flipped (one bit at a time, each byte once): refused.
    int flipAccepted = 0;
    {
        std::vector<uint8_t> b = good;
        for (size_t i = 0; i < b.size(); ++i) {
            b[i] ^= static_cast<uint8_t>(1u << (i % 8));
            if (!kf::Check(b.data(), b.size(), kStamp))
                ++flipAccepted;
            b[i] = good[i];
        }
    }
    std::vector<uint8_t> flipped = good;
    flipped[good.size() / 2] ^= 0x10;
    CheckF(flipAccepted == 0 && Has(kf::Check(flipped.data(), flipped.size(), kStamp), "checksum"),
           "f4 each of its %zu bytes flipped in turn: refused every time (%d taken; one in its middle: %s)", good.size(), flipAccepted,
           Or(kf::Check(flipped.data(), flipped.size(), kStamp)));
    {
        std::vector<uint8_t> b = good;
        FileOf(b).head.version = kf::kVersion + 1;
        Resum(b);
        std::vector<uint8_t> c = good;
        FileOf(c).head.drawBytes += 4;
        Resum(c);
        std::vector<uint8_t> m = good;
        FileOf(m).head.magic = 0x12345678u;
        Resum(m);
        CheckF(Has(kf::Check(b.data(), b.size(), kStamp), "another version") && Has(kf::Check(c.data(), c.size(), kStamp), "another version") &&
                   Has(kf::Check(m.data(), m.size(), kStamp), "not a kit"),
               "f5 another version of the mod (its number, or its draws' size: %s), not a kit at all (%s): refused",
               Or(kf::Check(c.data(), c.size(), kStamp)), Or(kf::Check(m.data(), m.size(), kStamp)));
    }
    // Each place, size, count and index past the file or wrapping 32 bits, its checksum made right: refused by the check of that very thing.
    struct Damage {
        const char* what;
        std::function<void(kf::File&, size_t)> change;
        const char* expect;
    };
    const Damage damages[] = {
        {"its length longer than the file", [](kf::File& f, size_t n) { f.head.length = static_cast<uint32_t>(n + 16); }, "cut short"},
        {"its length shorter than the file", [](kf::File& f, size_t n) { f.head.length = static_cast<uint32_t>(n - 16); }, "longer than"},
        {"a texture at 0xFFFFFFF0", [](kf::File& f, size_t) { f.head.texture[0].at = 0xFFFFFFF0u; }, "a texture"},
        {"a texture of 0xFFFFFFF0 bytes", [](kf::File& f, size_t) { f.head.texture[0].bytes = 0xFFFFFFF0u; }, "a texture"},
        {"a texture of 16 mips", [](kf::File& f, size_t) { f.head.texture[0].mips = 16; }, "a texture"},
        {"a texture 2^31 wide", [](kf::File& f, size_t) { f.head.texture[0].width = 0x80000000u; }, "a texture"},
        {"a texture of 9 mips of 8 texels", [](kf::File& f, size_t) { f.head.texture[0].mips = 9; }, "a texture"},
        {"a texture's view of another size of texel", [](kf::File& f, size_t) { f.head.texture[0].viewFormat = 71; }, "a texture"},
        {"a buffer of 0xFFFFFFFF bytes", [](kf::File& f, size_t) { f.head.buffer[1].bytes = 0xFFFFFFFFu; }, "a buffer"},
        {"a buffer past the end", [](kf::File& f, size_t n) { f.head.buffer[1].at = static_cast<uint32_t>(n - 16); }, "a buffer"},
        {"a buffer at 0xFFFFFFF0", [](kf::File& f, size_t) { f.head.buffer[2].at = 0xFFFFFFF0u; }, "a buffer"},
        {"a constant buffer also bound for vertices", [](kf::File& f, size_t) { f.head.buffer[2].bind = 5; }, "a buffer"},
        {"a code at 0xFFFFFFF0", [](kf::File& f, size_t) { f.head.code[0].at = 0xFFFFFFF0u; }, "a shader's code"},
        {"a code of 0 bytes", [](kf::File& f, size_t) { f.head.code[1].bytes = 0; }, "a shader's code"},
        {"a code that isn't one", [](kf::File& f, size_t) { f.head.code[2].at = f.head.buffer[1].at; }, "a shader's code"},
        {"9 codes", [](kf::File& f, size_t) { f.head.codes = 9; }, "its counts"},
        {"81 buffers", [](kf::File& f, size_t) { f.head.buffers = 81; }, "its counts"},
        {"49 textures", [](kf::File& f, size_t) { f.head.textures = 49; }, "its counts"},
        {"3 draws", [](kf::File& f, size_t) { f.head.draws = 3; }, "its counts"},
        {"2^28 readers", [](kf::File& f, size_t) { f.head.readers = 0x10000000u; }, "its shaders' list"},
        {"its readers at 0xFFFFFFF0", [](kf::File& f, size_t) { f.head.readersAt = 0xFFFFFFF0u; }, "its shaders' list"},
        {"a draw from index 0xFFFFFFFF", [](kf::File& f, size_t) { f.draw[0].start = 0xFFFFFFFFu; }, "a draw's indices"},
        {"a draw of 0x7FFFFFFF indices", [](kf::File& f, size_t) { f.draw[1].count = 0x7FFFFFFFu; }, "a draw's indices"},
        {"a draw past its indices", [](kf::File& f, size_t) { f.draw[1].count = 73; }, "past its indices"},
        {"an index buffer at 0xFFFFFFFE", [](kf::File& f, size_t) { f.draw[0].ibOffset = 0xFFFFFFFEu; }, "past its indices"},
        {"index buffer 99", [](kf::File& f, size_t) { f.draw[0].ib = 99; }, "an index buffer"},
        {"the index buffer as a vertex buffer", [](kf::File& f, size_t) { f.draw[0].ib = 2; }, "an index buffer"},
        {"vertex buffer 99", [](kf::File& f, size_t) { f.draw[0].vb[0].buffer = 99; }, "a vertex buffer"},
        {"a vertex buffer from past its end", [](kf::File& f, size_t) { f.draw[1].vb[0].offset = 640; }, "a vertex buffer"},
        {"33 elements", [](kf::File& f, size_t) { f.draw[0].elements = 33; }, "an input layout"},
        {"an element in slot 9", [](kf::File& f, size_t) { f.draw[0].element[1].slot = 9; }, "an input layout"},
        {"an element's name with no end", [](kf::File& f, size_t) { std::memset(f.draw[0].element[0].name, 'A', 32); }, "an input layout"},
        {"an element from a slot with no buffer", [](kf::File& f, size_t) { f.draw[0].element[2].slot = 3; }, "an input layout"},
        {"a colour draw with no pixel shader", [](kf::File& f, size_t) { f.draw[0].ps = 0; }, "a draw's shaders"},
        {"a signature past the codes", [](kf::File& f, size_t) { f.draw[1].signature = 7; }, "a draw's shaders"},
        {"no view in the vertex shader's constants", [](kf::File& f, size_t) { f.draw[0].vsCb[2] = {}; }, "no view or no bones"},
        {"the pass's constants with no buffer", [](kf::File& f, size_t) { f.draw[0].psCb[0].buffer = 0; }, "a constant buffer"},
        {"constants of another size than their buffer", [](kf::File& f, size_t) { f.draw[0].psCb[0].bytes = 1024; }, "a constant buffer"},
        {"a constant buffer's rule 9", [](kf::File& f, size_t) { f.draw[0].psCb[4].rule = 9; }, "rule"},
        // (A slot with no rule names no buffer: MakeObjects takes the buffer a slot names whatever its rule, so one past the buffers would be read past
        // them.)
        {"a slot with no rule naming buffer 99", [](kf::File& f, size_t) { f.draw[0].psCb[5] = {0, 0, 99}; }, "a constant buffer"},
        {"a vertex shader's slot with no rule naming a buffer", [](kf::File& f, size_t) { f.draw[1].vsCb[7] = {0, 0, 1}; }, "a constant buffer"},
        {"texture 2 of 1", [](kf::File& f, size_t) { f.draw[0].psSrv[0].texture = 2; }, "a pixel shader's texture"},
        {"a texture from the pass of no kind", [](kf::File& f, size_t) { f.draw[0].psSrv[1].dimension = 0; }, "a pixel shader's texture"},
        {"a vertex shader's texture from the pass", [](kf::File& f, size_t) { f.draw[0].vsSrv[0] = {kf::kSrvPass, 0, 4}; }, "a vertex shader's texture"},
        {"a sampler that's 2", [](kf::File& f, size_t) { f.draw[0].psSampler[3].have = 2; }, "a sampler"},
        {"9 targets", [](kf::File& f, size_t) { f.draw[0].targets = 9; }, "a draw's pass"},
        {"no depth's format", [](kf::File& f, size_t) { f.draw[1].depthFormat = 0; }, "a draw's pass"},
        {"two colour draws", [](kf::File& f, size_t) { f.draw[1].colour = 1; }, "its draws"},
        {"a kind of triangles 7", [](kf::File& f, size_t) { f.draw[0].topology = 7; }, "kind of triangles"},
    };
    int refused = 0, total = 0;
    std::string missed;
    for (const Damage& d : damages) {
        std::vector<uint8_t> b = good;
        d.change(FileOf(b), b.size());
        Resum(b);
        const char* why = kf::Check(b.data(), b.size(), kStamp);
        ++total;
        if (Has(why, d.expect))
            ++refused;
        else
            missed += std::string(missed.empty() ? "" : "; ") + d.what + ": " + (why ? why : "taken");
    }
    CheckF(refused == total, "f6 %d of %d damages made with the checksum right again refused by the check of that thing itself (place, size, count, index, "
           "64-bit sums)%s%s", refused, total, missed.empty() ? "" : ": not ", missed.c_str());
    // Better: larger or more mips, or one more saved; never one fewer or smaller.
    {
        std::vector<uint8_t> a = good, larger = good, more = good, fewer = good, smaller = good, added = good;
        FileOf(larger).head.texture[0].width = 16;
        FileOf(more).head.texture[0].mips = 5;
        FileOf(fewer).draw[0].psSrv[0] = {};
        FileOf(smaller).head.texture[0].height = 4;
        FileOf(added).draw[0].psSrv[5] = {kf::kSrvSaved, 1, 4};
        const kf::File& was = FileOf(a);
        CheckF(!kf::Better(was, was) && kf::Better(FileOf(larger), was) && kf::Better(FileOf(more), was) && kf::Better(FileOf(added), was) &&
                   !kf::Better(FileOf(fewer), was) && !kf::Better(FileOf(smaller), was) && !kf::Better(was, FileOf(larger)),
               "f7 Better: the same kit no better; a texture wider, with more mips, or one more saved: better; one less saved, or one smaller: never");
    }
    // SamePass: the targets, their formats, the depth's and the samples; not the picture's size.
    {
        std::vector<uint8_t> a = good;
        const kf::Draw& c = FileOf(a).draw[0];
        hostrules::Pass p;
        p.colour = true, p.depth = true, p.targets = 3, p.format[0] = p.format[1] = p.format[2] = 28, p.depthFormat = 45, p.samples = 1, p.width = 4320,
        p.height = 2160;
        hostrules::Pass formats = p, samples = p, depth = p, two = p;
        formats.format[2] = 10;
        samples.samples = 4;
        depth.colour = false;
        two.targets = 2;
        CheckF(kf::SamePass(c, p) && !kf::SamePass(c, formats) && !kf::SamePass(c, samples) && !kf::SamePass(c, depth) && !kf::SamePass(c, two),
               "f8 SamePass: the kit's pass at another picture's size the same; another target's format, 4 samples, a depth pass, 2 targets: another");
    }
    {
        uint64_t end = kf::kMostFile - 8;
        uint32_t at = 0;
        uint64_t first = sizeof(kf::File) + 1;  // (not "small": a macro of Windows')
        uint32_t at2 = 0;
        const bool placed = kf::Place(first, 100, at2);
        CheckF(!kf::Place(end, 16, at) && placed && at2 % 16 == 0 && at2 >= sizeof(kf::File),
               "f9 Place: past the most a kit is (%u MB) refused; a blob after the tables at a step of 16 (%u)", kf::kMostFile >> 20, at2);
    }
}

// ---------------------------------------------------------------- the test's shaders

constexpr char kVsColour[] = R"(
float4 boneVectors[180];
float4 tailTint;
cbuffer viewConstants : register(b2) { float4 viewPad[11]; row_major float4x4 vp; float4 viewPad2[7]; };
struct VsIn { float3 pos : POSITION; float2 uv : TEXCOORD0; uint bone : BLENDINDICES0; };
struct VsOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 extra : COLOR0; };
VsOut Vs(VsIn i) {
    VsOut o;
    float4 p = float4(i.pos, 1);
    float3 w = float3(dot(boneVectors[i.bone * 3 + 0], p), dot(boneVectors[i.bone * 3 + 1], p), dot(boneVectors[i.bone * 3 + 2], p));
    o.pos = mul(vp, float4(w, 1));
    o.uv = i.uv;
    o.extra = tailTint;
    return o;
}
)";
constexpr char kVsDepth[] = R"(
float4 boneVectors[180];
float4 tailTint;
cbuffer viewConstants : register(b2) { float4 viewPad[11]; row_major float4x4 vp; float4 viewPad2[7]; };
struct VsIn { float3 pos : POSITION; uint bone : BLENDINDICES0; };
float4 Vs(VsIn i) : SV_Position {
    float4 p = float4(i.pos, 1);
    float3 w = float3(dot(boneVectors[i.bone * 3 + 0], p), dot(boneVectors[i.bone * 3 + 1], p), dot(boneVectors[i.bone * 3 + 2], p));
    return mul(vp, float4(w, 1));
}
)";
// The M67's own: its light probe in $Globals (b0, 64 bytes, as the game's G-buffer shaders have it), its material in b1, the view in b2; its texture,
// one the game draws into, one streamed in from its second mip, an array of the world's.
constexpr char kPsM67[] = R"(
float4 lightProbeShR;
float4 lightProbeShG;
float4 lightProbeShB;
float4 lightProbeShO;
cbuffer externalConstants : register(b1) { float4 tint; };
cbuffer viewConstants : register(b2) { float4 viewPad[11]; row_major float4x4 vp; float4 viewPad2[7]; };
Texture2D diffuse : register(t0);
Texture2D gbufferIn : register(t1);
Texture2D clamped : register(t2);
Texture2DArray world : register(t3);
SamplerState smp : register(s0);
struct PsIn { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 extra : COLOR0; };
struct PsOut { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
PsOut Ps(PsIn i) {
    PsOut o;
    o.a = tint * diffuse.Sample(smp, i.uv) * 0.5 + lightProbeShR * 0.25 + lightProbeShB * 0.25 + viewPad2[6];
    o.b = gbufferIn.Sample(smp, i.uv) * 0.5 + clamped.Sample(smp, i.uv * 0.75) * 0.25 + lightProbeShG * 0.25;
    o.c = world.Sample(smp, float3(i.uv, 1)) * 0.5 + i.extra * 0.25 + lightProbeShO * 0.25;
    return o;
}
)";
// The arms' own: the very same light block, a skin's constants, the pass's texture.
constexpr char kPsArms[] = R"(
float4 lightProbeShR;
float4 lightProbeShG;
float4 lightProbeShB;
float4 lightProbeShO;
cbuffer armsConstants : register(b1) { float4 skin; };
Texture2D gbufferIn : register(t1);
SamplerState smp : register(s0);
struct PsIn { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 extra : COLOR0; };
struct PsOut { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
PsOut Ps(PsIn i) {
    PsOut o;
    o.a = skin * 0.5 + lightProbeShR * 0.25 + lightProbeShB * 0.25;
    o.b = gbufferIn.Sample(smp, i.uv) * 0.5 + lightProbeShG * 0.5;
    o.c = lightProbeShO * 0.5 + float4(0, 0, 0, 0.5);
    return o;
}
)";
// Another draw's: a $Globals of its own (another block in slot 0).
constexpr char kPsOther[] = R"(
float4 lightProbeShR;
float4 armsTint;
struct PsIn { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 extra : COLOR0; };
struct PsOut { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
PsOut Ps(PsIn i) {
    PsOut o;
    o.a = lightProbeShR * 0.5 + armsTint * 0.5;
    o.b = float4(0.1, 0.2, 0.3, 1);
    o.c = float4(0.3, 0.2, 0.1, 1);
    return o;
}
)";

bool Compile(const char* source, size_t size, const char* profile, const char* entry, std::vector<uint8_t>& out) {
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    const HRESULT hr = D3DCompile(source, size, "m67kittest", nullptr, nullptr, entry, profile, 0, 0, &code, &errors);
    if (errors) {
        if (FAILED(hr))
            std::printf("shader: %s\n", static_cast<const char*>(errors->GetBufferPointer()));
        errors->Release();
    }
    if (FAILED(hr) || !code)
        return false;
    out.assign(static_cast<const uint8_t*>(code->GetBufferPointer()), static_cast<const uint8_t*>(code->GetBufferPointer()) + code->GetBufferSize());
    code->Release();
    return true;
}
struct Codes {
    std::vector<uint8_t> vsColour, vsDepth, psM67, psArms, psOther;
    bool ok = false;
};
Codes& TheCodes() {
    static Codes c;
    if (!c.ok)
        c.ok = Compile(kVsColour, sizeof(kVsColour) - 1, "vs_5_0", "Vs", c.vsColour) && Compile(kVsDepth, sizeof(kVsDepth) - 1, "vs_5_0", "Vs", c.vsDepth) &&
               Compile(kPsM67, sizeof(kPsM67) - 1, "ps_5_0", "Ps", c.psM67) && Compile(kPsArms, sizeof(kPsArms) - 1, "ps_5_0", "Ps", c.psArms) &&
               Compile(kPsOther, sizeof(kPsOther) - 1, "ps_5_0", "Ps", c.psOther);
    return c;
}

// ---------------------------------------------------------------- s: shaderdef

// This folder's build\ps, or one of up to four folders up's (a worktree's own build has none: the project's).
std::wstring GameShaders() {
    wchar_t here[MAX_PATH] = {};
    GetCurrentDirectoryW(MAX_PATH, here);
    std::wstring dir = here;
    for (int up = 0; up <= 4; ++up) {
        const std::wstring ps = dir + L"\\build\\ps";
        WIN32_FIND_DATAW found{};
        const HANDLE h = FindFirstFileW((ps + L"\\*.dxbc").c_str(), &found);
        if (h != INVALID_HANDLE_VALUE) {
            FindClose(h);
            return ps;
        }
        const size_t slash = dir.find_last_of(L'\\');
        if (slash == std::wstring::npos || slash < 3)
            break;
        dir.resize(slash);
    }
    return L"";
}
bool ReadFileWhole(const std::wstring& file, std::vector<uint8_t>& out) {
    out.clear();
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < (256 << 20);
    if (ok) {
        out.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        ok = out.empty() || (ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size());
    }
    CloseHandle(h);
    return ok;
}

void ShaderdefChecks() {
    Codes& c = TheCodes();
    if (!c.ok) {
        Check(false, "s1 the test's shaders compiled");
        return;
    }
    shaderdef::Reads vs, vd, ps, arms, other;
    const bool read = shaderdef::Read(c.vsColour.data(), c.vsColour.size(), vs) && shaderdef::Read(c.vsDepth.data(), c.vsDepth.size(), vd) &&
                      shaderdef::Read(c.psM67.data(), c.psM67.size(), ps) && shaderdef::Read(c.psArms.data(), c.psArms.size(), arms) &&
                      shaderdef::Read(c.psOther.data(), c.psOther.size(), other);
    CheckF(read && vs.cbs == 0x5 && vs.globals == 0 && vs.globalsBytes == 2896 && !vs.textures && !vs.samplers && vd.cbs == 0x5 && ps.cbs == 0x7 &&
               ps.globals == 0 && ps.globalsBytes == 64 && ps.block && ps.textures == 0xF && ps.dimension[0] == 4 && ps.dimension[1] == 4 &&
               ps.dimension[2] == 4 && ps.dimension[3] == 5 && ps.samplers == 0x1 && arms.block == ps.block && arms.textures == 0x2 && other.block &&
               other.block != ps.block && other.globalsBytes == 32,
           "s1 what the test's shaders read: the vertex shaders constants 0 and 2 ($Globals %u bytes: its bones and the tail's tint), the M67's pixel shader "
           "0, 1, 2 (its light block of %u bytes), textures 0-3 (the last an array: %u), sampler 0; the arms' the same light block (%08x, %08x), "
           "another's not (%08x, %u bytes)",
           vs.globalsBytes, ps.globalsBytes, ps.dimension[3], ps.block, arms.block, other.block, other.globalsBytes);
    int cutRead = 0;
    for (size_t n = 0; n < c.psM67.size(); ++n) {
        std::vector<uint8_t> cut(c.psM67.begin(), c.psM67.begin() + static_cast<std::ptrdiff_t>(n));
        shaderdef::Reads r;
        cutRead += shaderdef::Read(cut.empty() ? nullptr : cut.data(), cut.size(), r) ? 1 : 0;
    }
    int flippedRead = 0;
    {
        std::vector<uint8_t> b = c.psM67;
        for (size_t i = 0; i < b.size(); ++i) {
            b[i] ^= 0xFF;
            shaderdef::Reads r;
            flippedRead += shaderdef::Read(b.data(), b.size(), r) ? 1 : 0;
            b[i] = c.psM67[i];
        }
    }
    CheckF(cutRead == 0, "s2 the M67's pixel shader's code cut short at every length (0 to %zu bytes): never read (%d were)", c.psM67.size() - 1,
           cutRead);
    InfoF("s2 each of its %zu bytes turned over in turn: %d of those still read (a byte it doesn't look at), the rest refused, none of them a fault",
          c.psM67.size(), flippedRead);
    const std::wstring folder = GameShaders();
    if (folder.empty()) {
        std::printf("SKIP s3 the game's shaders: no build\\ps here or above (saved by build\\psdump.txt)\n");
        return;
    }
    WIN32_FIND_DATAW found{};
    const HANDLE h = FindFirstFileW((folder + L"\\*.dxbc").c_str(), &found);
    int files = 0, parsed = 0, globals = 0, probes = 0;
    unsigned long long bytes = 0;
    std::set<uint32_t> probeBlocks;
    std::string firstBad;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::vector<uint8_t> code;
            if (!ReadFileWhole(folder + L"\\" + found.cFileName, code))
                continue;
            ++files;
            bytes += code.size();
            shaderdef::Reads r;
            if (!shaderdef::Read(code.data(), code.size(), r)) {
                if (firstBad.empty()) {
                    char name[MAX_PATH];
                    WideCharToMultiByte(CP_UTF8, 0, found.cFileName, -1, name, sizeof(name), nullptr, nullptr);
                    firstBad = name;
                }
                continue;
            }
            ++parsed;
            if (r.globals >= 0)
                ++globals;
            if (r.globals == 0 && r.globalsBytes == 64 && r.block) {
                ++probes;
                probeBlocks.insert(r.block);
            }
        } while (FindNextFileW(h, &found));
        FindClose(h);
    }
    CheckF(files > 0 && parsed == files, "s3 the game's own shaders (build\\ps, %d files, %.1f MB): every one read (%d; the first not: %s); %d with a "
           "$Globals, %d of 64 bytes in slot 0 (a light probe's size) in %zu blocks", files, static_cast<double>(bytes) / 1048576.0, parsed,
           firstBad.empty() ? "none" : firstBad.c_str(), globals, probes, probeBlocks.size());
}

// ---------------------------------------------------------------- p: the run's first take made ready (m67prime.h), its rules alone

// A pass's key: its frame, its view (one for each eye) and its kind.
hostrules::PassKey PrimeKey(uint32_t frame, int eye, uint32_t pass) {
    return hostrules::PassKey{frame, static_cast<uintptr_t>(0x1000 + eye + 2), pass};
}
constexpr uint32_t kPrimeDepth = 0x1111u, kPrimeColour = 0x2222u;
// One frame of it as skin.cpp draws it in each eye given: the depth pass, then the colour pass; its depth drawn only where that eye's colour was drawn in
// the frames just before (gunhost's way, hostrules::DepthAfterColour, kept here per eye in colourAt; depthNever: never).
void PrimeFrame(m67prime::Run& r, uint32_t frame, const int* eyes, int n, uint32_t* colourAt, bool depthNever = false) {
    for (int i = 0; i < n; ++i) {
        const int eye = eyes[i];
        uint32_t& at = colourAt[hostrules::EyeIndex(eye)];
        if (r.Claim(PrimeKey(frame, eye, kPrimeDepth)))
            r.Note(eye, false, 1, !depthNever && at && frame - at <= hostrules::kColourFrames ? 1 : 0, 0.01);
        if (r.Claim(PrimeKey(frame, eye, kPrimeColour))) {
            r.Note(eye, true, 1, 1, 0.02);
            at = frame;
        }
    }
}

void PrimeChecks() {
    using m67prime::End;
    // ---- p1: the hands settled first.
    {
        const uint32_t from = 5000;
        bool early = false;
        for (uint32_t f = from; f < from + m67prime::kSettleFrames; ++f)
            early = early || m67prime::Settled(from, f);
        const bool settled = m67prime::Settled(from, from + m67prime::kSettleFrames) && m67prime::Settled(from, from + 100000);
        const bool off = !m67prime::Settled(m67prime::kNever, 0) && !m67prime::Settled(m67prime::kNever, 123456) &&
                         !m67prime::Settled(m67prime::kNever, m67prime::kNever - 1);
        const bool stale = !m67prime::Settled(from, from - 1) && !m67prime::Settled(from, from - 40);
        const uint32_t late = 0xFFFFFFF0u;  // (16 frames before the count wraps: kSettleFrames on from it is kSettleFrames - 16 past the wrap)
        const bool wraps = m67prime::Settled(late, m67prime::kSettleFrames - 16u) && !m67prime::Settled(late, 5u);
        CheckF(!early && settled && off && stale && wraps,
               "p1 the hands on for %u frames before it's drawn (none of the %u before: %s), never with them off, never by a frame read before theirs (%s), "
               "past the frame count's wrap (%s)",
               m67prime::kSettleFrames, m67prime::kSettleFrames, early ? "one" : "none", stale ? "none" : "one", wraps ? "yes" : "no");
    }
    // ---- p2: once a pass.
    {
        m67prime::Run r;
        const bool notOwed = !r.Claim(PrimeKey(100, 0, kPrimeDepth));
        r.Owe("the test");
        const bool first = r.Claim(PrimeKey(100, 0, kPrimeDepth));
        const bool again = !r.Claim(PrimeKey(100, 0, kPrimeDepth));
        const bool otherPass = r.Claim(PrimeKey(100, 0, kPrimeColour));
        const bool otherEye = r.Claim(PrimeKey(100, 1, kPrimeDepth));
        const bool nextFrame = r.Claim(PrimeKey(101, 0, kPrimeDepth));
        const bool noPass = !r.Claim(PrimeKey(101, 0, 0));
        CheckF(notOwed && first && again && otherPass && otherEye && nextFrame && noPass && r.frames == 2 && r.Ends() == End::kNone,
               "p2 drawn once in each pass (its frame, view and kind): not owed none; the same pass again none; another pass, another eye, the next frame "
               "each once; a pass with no depth target none (%u frames counted)",
               r.frames);
    }
    // ---- p3: both eyes, done in two frames (the depth waits on its eye's colour).
    {
        m67prime::Run r;
        r.Owe("the test");
        uint32_t colourAt[3] = {};
        const int eyes[2] = {0, 1};
        PrimeFrame(r, 100, eyes, 2, colourAt);
        const End first = r.Ends();
        const int firstPasses = r.passes;
        PrimeFrame(r, 101, eyes, 2, colourAt);
        CheckF(first == End::kNone && firstPasses == 2 && r.Ends() == End::kDone && r.passes == 6 && r.frames == 2,
               "p3 both eyes: the first frame their colour alone (%d passes, not over), the second their depth and colour: done (%d passes in %u frames)",
               firstPasses, r.passes, r.frames);
    }
    // ---- p4: an eye's depth never drawn: over in part after kMostFrames frames tried, not before.
    {
        m67prime::Run r;
        r.Owe("the test");
        uint32_t colourAt[3] = {};
        const int eyes[1] = {0};
        bool early = false;
        for (uint32_t f = 0; f + 1 < m67prime::kMostFrames; ++f) {
            PrimeFrame(r, 200 + f, eyes, 1, colourAt, true);
            early = early || r.Ends() != End::kNone;
        }
        PrimeFrame(r, 200 + m67prime::kMostFrames - 1, eyes, 1, colourAt, true);
        CheckF(!early && r.Ends() == End::kPart && r.frames == m67prime::kMostFrames && r.colour[1] && !r.depth[1],
               "p4 an eye's depth never drawn: not over in %u frames, over in part at the %uth (its colour drawn, its depth not)", m67prime::kMostFrames - 1,
               m67prime::kMostFrames);
    }
    // ---- p5: a pass the arms are drawn in that isn't the grenade's kind (none of its draws kept there): its eye not met.
    {
        m67prime::Run r;
        r.Owe("the test");
        uint32_t colourAt[3] = {};
        const int eyes[2] = {0, 1};
        for (uint32_t f = 300; f < 302; ++f) {
            if (r.Claim(PrimeKey(f, -1, 0x3333u)))
                r.Note(-1, true, 0, 0, 0.0);
            PrimeFrame(r, f, eyes, 2, colourAt);
        }
        Check(r.Ends() == End::kDone && !r.seen[0] && r.seen[1] && r.seen[2],
              "p5 passes of another kind (the eye not known, none of its draws kept there) leave that eye unmet: done with both eyes' own");
    }
    // ---- p6: a grenade taken first ends it; taken while not owed, nothing.
    {
        m67prime::Run r;
        r.Taken();
        const bool idle = !r.taken && r.Ends() == End::kNone;
        r.Owe("the test");
        const bool drew = r.Claim(PrimeKey(400, 0, kPrimeColour));
        r.Note(0, true, 1, 1, 0.0);
        r.Taken();
        const bool none = !r.Claim(PrimeKey(400, 0, kPrimeDepth)) && !r.Claim(PrimeKey(401, 0, kPrimeColour));
        Check(idle && drew && none && r.Ends() == End::kTaken,
              "p6 a grenade taken before it's done: over (its own draw the first), nothing more drawn; taken while not owed: nothing");
    }
    // ---- p7: owed anew (a new soldier): everything of the last forgotten.
    {
        m67prime::Run r;
        r.Owe("the test");
        uint32_t colourAt[3] = {};
        const int eyes[1] = {1};
        PrimeFrame(r, 500, eyes, 1, colourAt);
        PrimeFrame(r, 501, eyes, 1, colourAt);
        const bool done = r.Ends() == End::kDone;
        r.Owe("a new soldier");
        const bool forgot = r.owed && r.Ends() == End::kNone && r.passes == 0 && r.frames == 0 && !r.seen[2] && !r.colour[2] && !r.depth[2] &&
                            std::strcmp(r.why, "a new soldier") == 0;
        const bool again = r.Claim(PrimeKey(501, 1, kPrimeColour));
        Check(done && forgot && again, "p7 owed anew once done: everything forgotten (its passes, its eyes, the passes met: the same pass drawn again), its "
              "reason the new one");
    }
    // ---- p8: owed with no pass met (no kept M67 yet, the hands not on, a seat): never over however often it's asked; with passes of another kind alone,
    // over in part after kMostFrames.
    {
        m67prime::Run r;
        r.Owe("the test");
        bool none = true;
        for (int i = 0; i < 1000; ++i)
            none = none && r.Ends() == End::kNone;
        for (uint32_t f = 0; f < m67prime::kMostFrames; ++f)
            if (r.Claim(PrimeKey(600 + f, 0, 0x4444u)))
                r.Note(0, false, 0, 0, 0.0);
        CheckF(none && r.Ends() == End::kPart && !r.seen[0] && !r.seen[1] && !r.seen[2],
               "p8 owed with no pass met: never over (asked 1000 times); with passes of another kind alone, over in part after %u frames",
               m67prime::kMostFrames);
    }
    // ---- p9: the mod's arms drawn kSettleFrames frames running before it's drawn (counted at Present, ArmsRun): the hands stay handed through a scene, a
    // seat or a ride, so it's the arms coming back that starts the count, never the frame they come back on; a stamp a frame or two behind the count (the
    // drawing threads' frame, skin::Update counting first) or one ahead still counts, a longer gap starts it again.
    {
        uint32_t run = 0, f = 7000;
        bool early = false;
        for (uint32_t i = 0; i + 1 < m67prime::kSettleFrames; ++i, ++f) {
            run = m67prime::ArmsRun(run, f - 1, f);
            early = early || run >= m67prime::kSettleFrames;
        }
        run = m67prime::ArmsRun(run, f - 1, f);
        const bool settled = run == m67prime::kSettleFrames && m67prime::ArmsRun(run, f, f + 1) == m67prime::kSettleFrames;
        const bool nearBy = m67prime::ArmsRun(3, f - 2, f) == 4 && m67prime::ArmsRun(3, f + 1, f) == 4;
        const bool gap = m67prime::ArmsRun(run, f - 3, f) == 0 && m67prime::ArmsRun(run, f - 40, f) == 0;
        const bool never = m67prime::ArmsRun(run, m67prime::kNever, f) == 0 && m67prime::ArmsRun(run, m67prime::kNever, 0) == 0;
        const bool wraps = m67prime::ArmsRun(5, 0xFFFFFFFEu, 0u) == 6;
        CheckF(!early && settled && nearBy && gap && never && wraps,
               "p9 the mod's arms drawn %u frames running before it's drawn (%u counted, none of the frames before enough: %s); a stamp two frames behind "
               "or one ahead counted (%s); three or more behind (a scene, a seat or a ride the hands were handed through), or none, from 0 again (%s, "
               "%s); past the frame count's wrap (%s)",
               m67prime::kSettleFrames, run, early ? "one was" : "yes", nearBy ? "yes" : "no", gap ? "yes" : "no", never ? "yes" : "no",
               wraps ? "yes" : "no");
    }
}

// ---------------------------------------------------------------- k: on WARP

constexpr UINT kSize = 64;
const float kFactor[4] = {0.25f, 0.5f, 0.75f, 1.0f};
const float kLearnProbe[16] = {0.4f, 0.1f, 0.1f, 1.0f, 0.1f, 0.4f, 0.1f, 1.0f, 0.1f, 0.1f, 0.4f, 1.0f, 0.2f, 0.3f, 0.1f, 1.0f};   // the light at the throw
const float kArmsProbe[16] = {0.1f, 0.3f, 0.5f, 1.0f, 0.5f, 0.3f, 0.1f, 1.0f, 0.3f, 0.5f, 0.1f, 1.0f, 0.1f, 0.1f, 0.6f, 1.0f};  // the arms' own now
const float kGameProbe[16] = {0.2f, 0.2f, 0.6f, 1.0f, 0.6f, 0.2f, 0.2f, 1.0f, 0.2f, 0.6f, 0.2f, 1.0f, 0.5f, 0.1f, 0.3f, 1.0f};  // the game's at its own draw
const float kTint[4] = {0.9f, 0.6f, 0.3f, 1.0f};
const float kSkin[4] = {0.8f, 0.5f, 0.4f, 1.0f};

struct Vertex {
    float pos[3];
    float uv[2];
    uint32_t bone;
};
struct DepthVertex {
    float pos[3];
    uint32_t bone;
};
// A box (8 corners, 12 triangles) about c, half sizes h, on a bone.
void Box(std::vector<Vertex>& v, std::vector<uint16_t>& ix, const float* c, const float* h, uint32_t bone) {
    const uint16_t first = static_cast<uint16_t>(v.size());
    for (int k = 0; k < 8; ++k) {
        Vertex x{};
        x.pos[0] = c[0] + ((k & 1) ? h[0] : -h[0]);
        x.pos[1] = c[1] + ((k & 2) ? h[1] : -h[1]);
        x.pos[2] = c[2] + ((k & 4) ? h[2] : -h[2]);
        x.uv[0] = (k & 1) ? 1.0f : 0.0f;
        x.uv[1] = (k & 2) ? 1.0f : 0.0f;
        x.bone = bone;
        v.push_back(x);
    }
    const uint16_t faces[36] = {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3};
    for (uint16_t f : faces)
        ix.push_back(static_cast<uint16_t>(first + f));
}

void STDMETHODCALLTYPE TestDraw(ID3D11DeviceContext* c, UINT n, UINT s, INT b) {
    c->DrawIndexed(n, s, b);
}
HRESULT STDMETHODCALLTYPE TestMap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub, D3D11_MAP t, UINT f, D3D11_MAPPED_SUBRESOURCE* m) {
    return c->Map(r, sub, t, f, m);
}
void STDMETHODCALLTYPE TestUnmap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub) {
    c->Unmap(r, sub);
}
gunhost::Fns TestFns() {
    gunhost::Fns f;
    f.draw = &TestDraw;
    f.map = &TestMap;
    f.unmap = &TestUnmap;
    return f;
}

ID3D11Buffer* MakeBuffer(ID3D11Device* d, UINT size, D3D11_USAGE usage, UINT bind, const void* data) {
    D3D11_BUFFER_DESC desc{size, usage, bind, usage == D3D11_USAGE_DYNAMIC ? D3D11_CPU_ACCESS_WRITE : 0u, 0, 0};
    D3D11_SUBRESOURCE_DATA init{data, 0, 0};
    ID3D11Buffer* b = nullptr;
    if (FAILED(d->CreateBuffer(&desc, data ? &init : nullptr, &b)))
        return nullptr;
    return b;
}
void Write(ID3D11DeviceContext* c, ID3D11Buffer* b, const void* data, UINT size) {
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, data, size);
        c->Unmap(b, 0);
    }
}
// A 256-byte block of the light (the game's pool size for it): the probe's 64 bytes, then nothing.
void WriteProbe(ID3D11DeviceContext* c, ID3D11Buffer* b, const float* probe) {
    uint8_t block[256] = {};
    std::memcpy(block, probe, 64);
    Write(c, b, block, sizeof(block));
}
// An orthographic view (x, y as they are; z from -5..5 into 0..1).
void ViewBytes(uint8_t* out) {
    std::memset(out, 0, 352);
    const float vp[16] = {1.0f, 0, 0, 0, 0, 1.0f, 0, 0, 0, 0, 0.1f, 0.5f, 0, 0, 0, 1};
    std::memcpy(out + 176, vp, sizeof(vp));
}
// A texture's bytes, the same on every device: each mip's rows of blocks (BC1) or texels, from a seed.
std::vector<uint8_t> TextureBytes(uint32_t format, uint32_t width, uint32_t height, uint32_t mips, uint32_t seed, std::vector<D3D11_SUBRESOURCE_DATA>& data) {
    uint64_t total = 0;
    kf::ChainBytes(format, width, height, mips, total);
    std::vector<uint8_t> bytes(static_cast<size_t>(total));
    uint32_t x = seed * 2654435761u + 1;
    for (uint8_t& b : bytes) {
        x = x * 1664525u + 1013904223u;
        b = static_cast<uint8_t>(x >> 24);
    }
    data.assign(mips, {});
    size_t at = 0;
    for (uint32_t m = 0; m < mips; ++m) {
        kf::Mip mip{};
        kf::MipOf(format, width, height, m, mip);
        data[m] = {bytes.data() + at, mip.row, mip.row * mip.rows};
        at += static_cast<size_t>(mip.row) * mip.rows;
    }
    return bytes;
}
ID3D11ShaderResourceView* MakeTexture(ID3D11Device* d, DXGI_FORMAT format, UINT width, UINT height, UINT mips, uint32_t seed, UINT misc = 0,
                                      ID3D11Texture2D** keep = nullptr) {
    std::vector<D3D11_SUBRESOURCE_DATA> data;
    const std::vector<uint8_t> bytes = TextureBytes(static_cast<uint32_t>(format), width, height, mips, seed, data);
    D3D11_TEXTURE2D_DESC t{width, height, mips, 1, format, {1, 0}, misc ? D3D11_USAGE_DEFAULT : D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, misc};
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    if (SUCCEEDED(d->CreateTexture2D(&t, data.data(), &texture)) && texture) {
        d->CreateShaderResourceView(texture, nullptr, &view);
        if (keep)
            *keep = texture;
        else
            texture->Release();
    }
    return view;
}

// One device with the game's way of drawing its M67 in first person, the arms' draws beside it, and what a frame binds.
struct Scene {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* imm = nullptr;
    ID3D11VertexShader* vsColour = nullptr;
    ID3D11VertexShader* vsDepth = nullptr;
    ID3D11PixelShader* psM67 = nullptr;
    ID3D11PixelShader* psArms = nullptr;
    ID3D11PixelShader* psOther = nullptr;
    ID3D11InputLayout* layoutColour = nullptr;
    ID3D11InputLayout* layoutDepth = nullptr;
    ID3D11Buffer* view = nullptr;        // 352, dynamic
    ID3D11Buffer* palette = nullptr;     // 4096, dynamic: the game's per-draw block
    ID3D11Buffer* probe = nullptr;       // 256, dynamic: the M67's light, written for each draw
    ID3D11Buffer* armsProbe = nullptr;   // 64, dynamic: the arms' light
    ID3D11Buffer* savedProbe = nullptr;  // 256, immutable: the light at the throw (the kit's, for the reference)
    ID3D11Buffer* material = nullptr;    // 16, immutable: the M67's tint
    ID3D11Buffer* armsMaterial = nullptr;
    ID3D11Buffer* stale = nullptr;       // 512, dynamic: an earlier draw's, left bound (read by no shader here)
    ID3D11Buffer* loose = nullptr;       // 4096, dynamic: bound nowhere (a capture refused: the per-draw block not in the vertex shader)
    ID3D11Buffer* m67Vb = nullptr;       // the colour draw's vertices (24 bytes) at 0, the depth draw's (16 bytes) at 384
    ID3D11Buffer* m67Ib = nullptr;       // the colour draw's 72 indices from 0, the depth draw's from 72
    ID3D11Buffer* armsVb = nullptr;
    ID3D11Buffer* armsIb = nullptr;
    ID3D11Texture2D* rt[3] = {};
    ID3D11RenderTargetView* rtv[3] = {};
    ID3D11Texture2D* depthTex = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11Texture2D* staging = nullptr;
    ID3D11ShaderResourceView* diffuse = nullptr;    // BC1 32x32, 6 mips
    ID3D11ShaderResourceView* diffuse64 = nullptr;  // BC1 64x64, 7 mips (the game's better one, later)
    ID3D11ShaderResourceView* gbuf = nullptr;       // 8x8 the game draws into (its pass's own)
    ID3D11RenderTargetView* gbufTarget = nullptr;
    ID3D11Texture2D* clampedTex = nullptr;
    ID3D11ShaderResourceView* clamped = nullptr;    // RGBA8 32x32, 6 mips, streamed in from its second (min LOD 1)
    ID3D11ShaderResourceView* world = nullptr;      // an array of 2 4x4 RGBA8
    ID3D11ShaderResourceView* staleView = nullptr;  // a 4x4 texture an earlier draw left bound
    ID3D11SamplerState* sampler = nullptr;
    ID3D11SamplerState* staleSampler = nullptr;
    ID3D11BlendState* blend = nullptr;
    ID3D11DepthStencilState* depthWrite = nullptr;
    ID3D11DepthStencilState* depthEqual = nullptr;
    ID3D11RasterizerState* rs = nullptr;
    ID3D11Query* idle = nullptr;  // an event: the card done with all it was given
    void Release() {
        SafeRelease(vsColour), SafeRelease(vsDepth), SafeRelease(psM67), SafeRelease(psArms), SafeRelease(psOther), SafeRelease(layoutColour),
            SafeRelease(layoutDepth);
        SafeRelease(view), SafeRelease(palette), SafeRelease(probe), SafeRelease(armsProbe), SafeRelease(savedProbe), SafeRelease(material),
            SafeRelease(armsMaterial), SafeRelease(stale), SafeRelease(loose);
        SafeRelease(m67Vb), SafeRelease(m67Ib), SafeRelease(armsVb), SafeRelease(armsIb);
        for (int i = 0; i < 3; ++i)
            SafeRelease(rtv[i]), SafeRelease(rt[i]);
        SafeRelease(depthTex), SafeRelease(dsv), SafeRelease(staging);
        SafeRelease(diffuse), SafeRelease(diffuse64), SafeRelease(gbuf), SafeRelease(gbufTarget), SafeRelease(clampedTex), SafeRelease(clamped),
            SafeRelease(world), SafeRelease(staleView);
        SafeRelease(sampler), SafeRelease(staleSampler), SafeRelease(blend), SafeRelease(depthWrite), SafeRelease(depthEqual), SafeRelease(rs);
        SafeRelease(idle);
        if (imm)
            imm->ClearState(), imm->Flush();
        SafeRelease(imm);
    }
    // The device let go of last: its count of references left (0: nothing of it held by anyone).
    ULONG ReleaseDevice() {
        Release();
        const ULONG left = device ? device->Release() : 0;
        device = nullptr;
        return left;
    }
};

bool MakeScene(Scene& s, const float* gbufColour) {
    Codes& c = TheCodes();
    if (!c.ok || FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &s.device, nullptr, &s.imm)))
        return false;
    ID3D11Device* d = s.device;
    d->CreateVertexShader(c.vsColour.data(), c.vsColour.size(), nullptr, &s.vsColour);
    d->CreateVertexShader(c.vsDepth.data(), c.vsDepth.size(), nullptr, &s.vsDepth);
    d->CreatePixelShader(c.psM67.data(), c.psM67.size(), nullptr, &s.psM67);
    d->CreatePixelShader(c.psArms.data(), c.psArms.size(), nullptr, &s.psArms);
    d->CreatePixelShader(c.psOther.data(), c.psOther.size(), nullptr, &s.psOther);
    const D3D11_INPUT_ELEMENT_DESC colour[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R32_UINT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    const D3D11_INPUT_ELEMENT_DESC depth[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R32_UINT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(colour, 3, c.vsColour.data(), c.vsColour.size(), &s.layoutColour);
    d->CreateInputLayout(depth, 2, c.vsDepth.data(), c.vsDepth.size(), &s.layoutDepth);
    s.view = MakeBuffer(d, 352, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    s.palette = MakeBuffer(d, 4096, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    s.loose = MakeBuffer(d, 4096, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    s.probe = MakeBuffer(d, 256, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    s.armsProbe = MakeBuffer(d, 64, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    {
        uint8_t block[256] = {};
        std::memcpy(block, kLearnProbe, 64);
        s.savedProbe = MakeBuffer(d, 256, D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, block);
    }
    s.material = MakeBuffer(d, 16, D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, kTint);
    s.armsMaterial = MakeBuffer(d, 16, D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, kSkin);
    s.stale = MakeBuffer(d, 512, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, nullptr);
    {
        // The M67: its body on bone 0 and its pin on bone 1, the colour draw's vertices then the depth draw's in one buffer, as the game's mesh.
        std::vector<Vertex> v;
        std::vector<uint16_t> ix;
        const float c0[3] = {0, 0, 0}, h0[3] = {0.25f, 0.375f, 0.125f}, c1[3] = {0.125f, 0.5f, 0}, h1[3] = {0.0625f, 0.0625f, 0.0625f};
        Box(v, ix, c0, h0, 0);
        Box(v, ix, c1, h1, 1);
        std::vector<uint8_t> vb(640, 0);
        std::memcpy(vb.data(), v.data(), v.size() * sizeof(Vertex));
        for (size_t i = 0; i < v.size(); ++i) {
            const DepthVertex dv{{v[i].pos[0], v[i].pos[1], v[i].pos[2]}, v[i].bone};
            std::memcpy(vb.data() + 384 + i * sizeof(DepthVertex), &dv, sizeof(dv));
        }
        std::vector<uint16_t> both = ix;
        both.insert(both.end(), ix.begin(), ix.end());
        s.m67Vb = MakeBuffer(d, 640, D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, vb.data());
        s.m67Ib = MakeBuffer(d, static_cast<UINT>(both.size() * 2), D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, both.data());
    }
    {
        std::vector<Vertex> v;
        std::vector<uint16_t> ix;
        const float c0[3] = {0, 0, 0}, h0[3] = {0.25f, 0.25f, 0.25f};
        Box(v, ix, c0, h0, 0);
        s.armsVb = MakeBuffer(d, static_cast<UINT>(v.size() * sizeof(Vertex)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, v.data());
        s.armsIb = MakeBuffer(d, static_cast<UINT>(ix.size() * 2), D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, ix.data());
    }
    for (int i = 0; i < 3; ++i) {
        D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
        d->CreateTexture2D(&t, nullptr, &s.rt[i]);
        if (s.rt[i])
            d->CreateRenderTargetView(s.rt[i], nullptr, &s.rtv[i]);
    }
    {
        D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0};
        d->CreateTexture2D(&t, nullptr, &s.depthTex);
        if (s.depthTex)
            d->CreateDepthStencilView(s.depthTex, nullptr, &s.dsv);
        D3D11_TEXTURE2D_DESC st{kSize, kSize, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0};
        d->CreateTexture2D(&st, nullptr, &s.staging);
    }
    s.diffuse = MakeTexture(d, DXGI_FORMAT_BC1_UNORM, 32, 32, 6, 1);
    s.diffuse64 = MakeTexture(d, DXGI_FORMAT_BC1_UNORM, 64, 64, 7, 2);
    s.clamped = MakeTexture(d, DXGI_FORMAT_R8G8B8A8_UNORM, 32, 32, 6, 3, D3D11_RESOURCE_MISC_RESOURCE_CLAMP, &s.clampedTex);
    if (s.clampedTex)
        s.imm->SetResourceMinLOD(s.clampedTex, 1.0f);  // (streamed in from its second mip: the largest not in the card's memory yet)
    s.staleView = MakeTexture(d, DXGI_FORMAT_R8G8B8A8_UNORM, 4, 4, 1, 4);
    {
        D3D11_TEXTURE2D_DESC t{8, 8, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0};
        ID3D11Texture2D* g = nullptr;
        if (SUCCEEDED(d->CreateTexture2D(&t, nullptr, &g)) && g) {
            d->CreateShaderResourceView(g, nullptr, &s.gbuf);
            d->CreateRenderTargetView(g, nullptr, &s.gbufTarget);
            g->Release();
        }
        if (s.gbufTarget)
            s.imm->ClearRenderTargetView(s.gbufTarget, gbufColour);
        std::vector<uint32_t> texels(4 * 4 * 2);
        for (size_t i = 0; i < texels.size(); ++i)
            texels[i] = 0xFF000000u | static_cast<uint32_t>(i * 0x0F1F2Fu);
        D3D11_TEXTURE2D_DESC a{4, 4, 1, 2, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        D3D11_SUBRESOURCE_DATA init[2] = {{texels.data(), 16, 64}, {texels.data() + 16, 16, 64}};
        ID3D11Texture2D* arr = nullptr;
        if (SUCCEEDED(d->CreateTexture2D(&a, init, &arr)) && arr) {
            d->CreateShaderResourceView(arr, nullptr, &s.world);
            arr->Release();
        }
    }
    {
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        d->CreateSamplerState(&sd, &s.sampler);
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.MipLODBias = 1.0f;
        d->CreateSamplerState(&sd, &s.staleSampler);
        D3D11_BLEND_DESC bd{};
        bd.IndependentBlendEnable = TRUE;
        bd.RenderTarget[0] = {TRUE, D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO,
                              D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL};
        bd.RenderTarget[1] = {FALSE, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD,
                              D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE};
        bd.RenderTarget[2] = bd.RenderTarget[1];
        bd.RenderTarget[2].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        d->CreateBlendState(&bd, &s.blend);
        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable = TRUE;
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        ds.DepthFunc = D3D11_COMPARISON_LESS;
        ds.StencilEnable = TRUE;
        ds.StencilReadMask = ds.StencilWriteMask = 0xFF;
        ds.FrontFace = ds.BackFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS};
        d->CreateDepthStencilState(&ds, &s.depthWrite);
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc = D3D11_COMPARISON_EQUAL;
        d->CreateDepthStencilState(&ds, &s.depthEqual);
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID;
        r.CullMode = D3D11_CULL_NONE;
        r.DepthClipEnable = TRUE;
        d->CreateRasterizerState(&r, &s.rs);
        const D3D11_QUERY_DESC q{D3D11_QUERY_EVENT, 0};
        d->CreateQuery(&q, &s.idle);
    }
    return s.vsColour && s.vsDepth && s.psM67 && s.psArms && s.psOther && s.layoutColour && s.layoutDepth && s.view && s.palette && s.loose && s.probe &&
           s.armsProbe && s.savedProbe && s.material && s.armsMaterial && s.stale && s.m67Vb && s.m67Ib && s.armsVb && s.armsIb && s.rtv[2] && s.dsv &&
           s.staging && s.diffuse && s.diffuse64 && s.clamped && s.staleView && s.gbuf && s.world && s.sampler && s.staleSampler && s.blend &&
           s.depthWrite && s.depthEqual && s.rs && s.idle;
}

// The game's per-draw block: bone 0 at pose, bone 1 (the pin) on it, every other zero, then its tail (a tint the vertex shader reads, and bytes).
const uint8_t* Tail() {
    static uint8_t tail[kf::kTailBytes];
    static bool made = false;
    if (!made) {
        const float tint[4] = {0.25f, 0.5f, 0.75f, 1.0f};
        for (uint32_t i = 0; i < kf::kTailBytes; ++i)
            tail[i] = static_cast<uint8_t>(i * 29 + 7);
        std::memcpy(tail, tint, sizeof(tint));
        made = true;
    }
    return tail;
}
void Bones(const float* pose, float* out) {
    const float pin[12] = {1, 0, 0, 0, 0, 1, 0, 0.03125f, 0, 0, 1, 0};
    std::memcpy(out, pose, 48);
    hostrules::Compose(pose, pin, out + 12);
}
void Block(const float* pose, uint8_t* out) {
    std::memset(out, 0, 4096);
    float bones[24];
    Bones(pose, bones);
    std::memcpy(out, bones, sizeof(bones));
    std::memcpy(out + hostrules::kBones * 48, Tail(), kf::kTailBytes);
}
const float kHeld[12] = {1, 0, 0, 0.375f, 0, 1, 0, -0.25f, 0, 0, 1, 0.25f};    // the game's own hand, at the throw
const float kInHand[12] = {0, -1, 0, -0.25f, 1, 0, 0, 0.125f, 0, 0, 1, 0.125f};  // the mod's hand, where the grenade's drawn
const float kArms[12] = {1, 0, 0, 0.625f, 0, 1, 0, 0.625f, 0, 0, 1, 0.5f};      // the arms' own draw

void Clear(Scene& s) {
    const float zero[4] = {};
    for (auto* v : s.rtv)
        s.imm->ClearRenderTargetView(v, zero);
    s.imm->ClearDepthStencilView(s.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}
void Common(Scene& s) {
    uint8_t view[352];
    ViewBytes(view);
    Write(s.imm, s.view, view, sizeof(view));
    s.imm->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    s.imm->RSSetState(s.rs);
    D3D11_VIEWPORT vp{0, 0, static_cast<float>(kSize), static_cast<float>(kSize), 0, 1};
    s.imm->RSSetViewports(1, &vp);
    s.imm->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
}
void DepthPass(Scene& s, UINT targets = 3) {
    (void)targets;
    s.imm->OMSetRenderTargets(0, nullptr, s.dsv);
    s.imm->PSSetShader(nullptr, nullptr, 0);
    s.imm->OMSetDepthStencilState(s.depthWrite, 32);
}
void ColourPass(Scene& s, UINT targets = 3) {
    s.imm->OMSetRenderTargets(targets, s.rtv, s.dsv);
    s.imm->OMSetDepthStencilState(s.depthEqual, 32);
}
void VsCommon(Scene& s, ID3D11InputLayout* layout, ID3D11VertexShader* vs) {
    s.imm->IASetInputLayout(layout);
    s.imm->VSSetShader(vs, nullptr, 0);
    ID3D11Buffer* cbs[3] = {s.palette, s.stale, s.view};  // (slot 1 an earlier draw's: read by neither vertex shader)
    s.imm->VSSetConstantBuffers(0, 3, cbs);
}
void ArmsDepth(Scene& s) {
    uint8_t block[4096];
    Block(kArms, block);
    Write(s.imm, s.palette, block, 4096);
    VsCommon(s, s.layoutColour, s.vsColour);
    const UINT stride = sizeof(Vertex), offset = 0;
    s.imm->IASetVertexBuffers(0, 1, &s.armsVb, &stride, &offset);
    s.imm->IASetIndexBuffer(s.armsIb, DXGI_FORMAT_R16_UINT, 0);
    s.imm->DrawIndexed(36, 0, 0);
}
void ArmsColour(Scene& s, ID3D11PixelShader* ps) {
    uint8_t block[4096];
    Block(kArms, block);
    Write(s.imm, s.palette, block, 4096);
    Write(s.imm, s.armsProbe, kArmsProbe, 64);
    VsCommon(s, s.layoutColour, s.vsColour);
    s.imm->PSSetShader(ps, nullptr, 0);
    ID3D11Buffer* cbs[3] = {s.armsProbe, s.armsMaterial, s.view};
    s.imm->PSSetConstantBuffers(0, 3, cbs);
    ID3D11ShaderResourceView* views[5] = {nullptr, s.gbuf, nullptr, s.staleView, nullptr};  // (its pass's own in slot 1; slot 3 an earlier draw's)
    s.imm->PSSetShaderResources(0, 5, views);
    s.imm->PSSetSamplers(0, 1, &s.sampler);
    const UINT stride = sizeof(Vertex), offset = 0;
    s.imm->IASetVertexBuffers(0, 1, &s.armsVb, &stride, &offset);
    s.imm->IASetIndexBuffer(s.armsIb, DXGI_FORMAT_R16_UINT, 0);
    s.imm->DrawIndexed(36, 0, 0);
}
// The game's own M67 draws (KeepAsDrawn as skin.cpp calls it, before the draw, keep: the mod keeps it).
void M67Depth(Scene& s, const float* pose, bool keep, unsigned long long now) {
    uint8_t block[4096];
    Block(pose, block);
    Write(s.imm, s.palette, block, 4096);
    VsCommon(s, s.layoutDepth, s.vsDepth);
    const UINT stride = sizeof(DepthVertex), offset = 384;
    s.imm->IASetVertexBuffers(0, 1, &s.m67Vb, &stride, &offset);
    s.imm->IASetIndexBuffer(s.m67Ib, DXGI_FORMAT_R16_UINT, 0);
    if (keep)
        gunhost::KeepAsDrawn(s.imm, TestFns(), m67kit::kKind, 72, 72, 0, s.palette, block, 4096, now);
    s.imm->DrawIndexed(72, 72, 0);
}
void M67Colour(Scene& s, const float* pose, ID3D11Buffer* probe, ID3D11ShaderResourceView* diffuse, ID3D11ShaderResourceView* t3, bool keep,
               unsigned long long now, ID3D11Buffer* keptPalette = nullptr) {
    uint8_t block[4096];
    Block(pose, block);
    Write(s.imm, s.palette, block, 4096);
    VsCommon(s, s.layoutColour, s.vsColour);
    s.imm->PSSetShader(s.psM67, nullptr, 0);
    ID3D11Buffer* cbs[4] = {probe, s.material, s.view, s.stale};  // (slot 3 an earlier draw's)
    s.imm->PSSetConstantBuffers(0, 4, cbs);
    ID3D11ShaderResourceView* views[5] = {diffuse, s.gbuf, s.clamped, t3, s.staleView};  // (slot 4 an earlier draw's)
    s.imm->PSSetShaderResources(0, 5, views);
    ID3D11SamplerState* samplers[2] = {s.sampler, s.staleSampler};
    s.imm->PSSetSamplers(0, 2, samplers);
    s.imm->OMSetBlendState(s.blend, kFactor, 0xFFFFFFFFu);
    const UINT stride = sizeof(Vertex), offset = 0;
    s.imm->IASetVertexBuffers(0, 1, &s.m67Vb, &stride, &offset);
    s.imm->IASetIndexBuffer(s.m67Ib, DXGI_FORMAT_R16_UINT, 0);
    if (keep)
        gunhost::KeepAsDrawn(s.imm, TestFns(), m67kit::kKind, 72, 0, 0, keptPalette ? keptPalette : s.palette, block, 4096, now);
    s.imm->DrawIndexed(72, 0, 0);
    s.imm->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
}
// A frame of the game's with its M67 in its own hand (the throw), the light there the probe's.
void GameFrame(Scene& s, const float* probe, ID3D11ShaderResourceView* diffuse, bool keep, unsigned long long now, UINT targets = 3) {
    Clear(s);
    Common(s);
    DepthPass(s, targets);
    ArmsDepth(s);
    M67Depth(s, kHeld, keep, now);
    ColourPass(s, targets);
    ArmsColour(s, s.psArms);
    WriteProbe(s.imm, s.probe, probe);
    M67Colour(s, kHeld, s.probe, diffuse, s.world, keep, now);
}

using Image = std::vector<uint32_t>;
struct Picture {
    Image target[3];
    std::vector<uint32_t> depth;
};
void ReadBack(Scene& s, Picture& out) {
    for (int i = 0; i < 3; ++i) {
        s.imm->CopyResource(s.staging, s.rt[i]);
        D3D11_MAPPED_SUBRESOURCE m{};
        out.target[i].assign(kSize * kSize, 0);
        if (SUCCEEDED(s.imm->Map(s.staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < kSize; ++y)
                std::memcpy(out.target[i].data() + y * kSize, static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
            s.imm->Unmap(s.staging, 0);
        }
    }
    out.depth.assign(kSize * kSize, 0);
    D3D11_TEXTURE2D_DESC st{kSize, kSize, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, {1, 0}, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0};
    ID3D11Texture2D* staging = nullptr;
    if (FAILED(s.device->CreateTexture2D(&st, nullptr, &staging)) || !staging)
        return;
    s.imm->CopyResource(staging, s.depthTex);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(s.imm->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < kSize; ++y)
            std::memcpy(out.depth.data() + y * kSize, static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
        s.imm->Unmap(staging, 0);
    }
    staging->Release();
}
int DifferColour(const Picture& a, const Picture& b) {
    int n = 0;
    for (int i = 0; i < 3; ++i)
        for (size_t p = 0; p < a.target[i].size() && p < b.target[i].size(); ++p)
            n += a.target[i][p] != b.target[i][p];
    return n;
}
int DifferDepth(const Picture& a, const Picture& b) {
    int n = 0;
    for (size_t p = 0; p < a.depth.size() && p < b.depth.size(); ++p)
        n += a.depth[p] != b.depth[p];
    return n;
}
int Covered(const Image& a) {
    int n = 0;
    for (uint32_t p : a)
        n += p != 0;
    return n;
}

// The reference: the game draws its own M67 at the mod's hand after the arms' draws, with what's given in the pass's light slot, slot 1's texture the
// arms' pass's own, slot 3 the one given.
void Reference(Scene& s, ID3D11PixelShader* armsPs, ID3D11Buffer* probe, ID3D11ShaderResourceView* diffuse, ID3D11ShaderResourceView* t3, Picture& out) {
    Clear(s);
    Common(s);
    DepthPass(s);
    ArmsDepth(s);
    M67Depth(s, kInHand, false, 0);
    ColourPass(s);
    ArmsColour(s, armsPs);
    M67Colour(s, kInHand, probe, diffuse, t3, false, 0);
    ReadBack(s, out);
}
// The mod's: after the arms' draw in each pass, the grenade drawn by HostBones at the hand, as skin.cpp's DrawGrenade does it (the kit's SameBlock
// while it's adopted; Drawn or NotDrawn told after).
struct Hosted {
    gunhost::HostOut depth, colour;
};
gunhost::HostOut HostOne(Scene& s, unsigned long long now, uint32_t serial) {
    float bones[24];
    Bones(kInHand, bones);
    gunhost::Fns fns = TestFns();
    const bool kit = m67kit::Adopted();
    if (kit)
        fns.sameBlock = &m67kit::SameBlock;
    const gunhost::HostOut out = gunhost::HostBones(s.imm, fns, m67kit::kKind, bones, 2, true, now, 0, serial);
    if (out.made > 0)
        m67kit::Drawn(out.passBlock);
    else if (kit && !out.draws)
        m67kit::NotDrawn(out.why);
    return out;
}
Hosted HostFrame(Scene& s, ID3D11PixelShader* armsPs, unsigned long long now, uint32_t serial) {
    Hosted h;
    Clear(s);
    Common(s);
    DepthPass(s);
    ArmsDepth(s);
    h.depth = HostOne(s, now, serial);
    ColourPass(s);
    ArmsColour(s, armsPs);
    h.colour = HostOne(s, now, serial);
    return h;
}
// The run's first take made ready (m67prime.h) in this pass, as skin.cpp's PrimeGrenade draws it right after the arms' own draw: once a pass (its frame,
// view and kind), the kit's draws at all-zero bones, what was drawn noted (eye 0, as HostOne's). Nothing told to the kit.
gunhost::HostOut PrimeOne(Scene& s, m67prime::Run& run, unsigned long long now, uint32_t serial) {
    gunhost::Fns fns = TestFns();
    if (m67kit::Adopted())
        fns.sameBlock = &m67kit::SameBlock;
    hostrules::Pass pass;
    const uint32_t hash = gunhost::PassNow(s.imm, &pass);
    const hostrules::PassKey key{serial, gunhost::ViewNow(s.imm, fns) ^ static_cast<uintptr_t>(0 + 2), hash};
    if (!hash || !run.Claim(key))
        return gunhost::HostOut{};
    const float none[24] = {};
    const gunhost::HostOut out = gunhost::HostBones(s.imm, fns, m67kit::kKind, none, 2, true, now, 0, serial);
    run.Note(0, pass.colour, out.kept, out.draws, 0.0);
    return out;
}

// The clock the mod is given (ms), and frames at the frame's end as at Present (OnFrame with the context's own Map and Unmap), each frame's work
// done by the card before the next (as a card at 72 frames a second does the kit's few copies: WARP's threads, at the lowest priority with the game
// running, would otherwise leave the 10 s of the test's clock run out in a fast loop); the mod's thread given time to finish what it was given first
// (in the game frames go on meanwhile: OnFrame does nothing then).
unsigned long long g_now = 10000000;
uint32_t g_serial = 1000;
int Frames(Scene& s, bool wanted, const std::function<bool()>& done, int most) {
    for (int i = 0; i < most; ++i) {
        if (done())
            return i;
        while (m67kit::Busy())
            Sleep(1);
        m67kit::OnFrame(s.device, &TestMap, &TestUnmap, wanted, g_now);
        s.imm->End(s.idle);
        while (s.imm->GetData(s.idle, nullptr, 0, 0) == S_FALSE)
            SwitchToThread();
        g_now += 14;
    }
    while (m67kit::Busy())
        Sleep(1);
    return done() ? most : -1;
}
bool KeptMadeOnly() {
    bool madeOnly = false;
    return gunhost::KeptAsDrawn(m67kit::kKind, &madeOnly) && madeOnly;
}

bool InstallHooks() {
    ID3D11Device* d = nullptr;
    ID3D11DeviceContext* c = nullptr;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d, nullptr, &c)) || !d)
        return false;
    void** table = *reinterpret_cast<void***>(d);
    void* const createTexture2D = table[5];
    void* const createInputLayout = table[11];
    void* const createVertexShader = table[12];
    void* const createPixelShader = table[15];
    SafeRelease(c);
    SafeRelease(d);
    if (MH_Initialize() != MH_OK)
        return false;
    const bool ps = shaders::InstallHook(createPixelShader);
    shaders::InstallVertexHook(createVertexShader);
    shaders::InstallTextureHook(createTexture2D);
    shaders::InstallLayoutHook(createInputLayout);
    return ps && MH_EnableHook(MH_ALL_HOOKS) == MH_OK;
}

bool Exists(const std::wstring& file) {
    return GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES;
}
bool WriteBytes(const std::wstring& file, const std::vector<uint8_t>& bytes) {
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD put = 0;
    const bool ok = WriteFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &put, nullptr) && put == bytes.size();
    CloseHandle(h);
    return ok;
}
const char* StageName(m67kit::Stage s) {
    switch (s) {
    case m67kit::Stage::kOff: return "off";
    case m67kit::Stage::kReading: return "reading";
    case m67kit::Stage::kReady: return "ready";
    case m67kit::Stage::kAdopted: return "adopted";
    case m67kit::Stage::kLearning: return "learning";
    case m67kit::Stage::kSaving: return "saving";
    case m67kit::Stage::kSaved: return "saved";
    case m67kit::Stage::kGivenUp: return "given up";
    }
    return "?";
}
void WaitIdle() {
    while (m67kit::Busy())
        Sleep(1);
}
// The test's folder and what's in it, gone (a kit's two places, each a file or a folder by now).
void Tidy(const std::wstring& root) {
    for (const wchar_t* sub : {L"\\a\\m67\\kit.bin", L"\\a\\m67\\kit.bin.part", L"\\b\\m67\\kit.bin", L"\\b\\m67\\kit.bin.part", L"\\a"})
        DeleteFileW((root + sub).c_str());
    for (const wchar_t* sub : {L"\\a\\m67", L"\\a", L"\\b\\m67", L"\\b", L""})
        RemoveDirectoryW((root + sub).c_str());
}

void GpuChecks() {
    if (!TheCodes().ok) {
        Check(false, "k the test's shaders compiled");
        return;
    }
    {
        ID3D11Device* probe = nullptr;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &probe, nullptr, nullptr)) || !probe) {
            std::printf("SKIP k1-k24: no WARP device here\n");
            return;
        }
        probe->Release();
    }
    if (!InstallHooks()) {
        Check(false, "k0 the mod's creation hooks in (MinHook on the device's CreatePixelShader, CreateVertexShader, CreateTexture2D, CreateInputLayout)");
        return;
    }
    // The kit's two places: the mod's own folder (blocked: a file where its folder would be) and the user's.
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"m67kittest_" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(root.c_str(), nullptr);
    const std::wstring blocker = root + L"\\a";
    const std::wstring file = blocker + L"\\m67\\kit.bin", other = root + L"\\b\\m67\\kit.bin";
    WriteBytes(blocker, {1, 2, 3});

    // ---- k1: "first 0" (or "show 0", grenades off): nothing read, nothing kept on the shaders made, nothing made.
    {
        m67kit::StartOver();
        m67kit::TakeCounts();
        m67kit::BeginAt(kStamp, false, file, other);
        Scene z;
        const float red[4] = {1, 0, 0, 1};
        const bool made = MakeScene(z, red);
        Frames(z, false, [] { return false; }, 40);
        const m67kit::Counts c = m67kit::TakeCounts();
        CheckF(made && !m67kit::Learning() && m67kit::Now() == m67kit::Stage::kOff && c.reads == 0 && c.shaders == 0 && c.layouts == 0 && c.makes == 0,
               "k1 grenades.txt \"first 0\": nothing read (%u), no shader's code kept (%u shaders, %u layouts made with it off), nothing made (%u): %s",
               c.reads, c.shaders, c.layouts, c.makes, StageName(m67kit::Now()));
        m67kit::StartOver();
        z.ReleaseDevice();
    }

    // ---- k2-k6: the first run on this PC: no kit; learnt from the game's own draws once the throw is over.
    std::vector<uint8_t> kit;
    uint64_t psM67Sum = 0, psArmsSum = 0, psOtherSum = 0;
    {
        m67kit::StartOver();
        m67kit::TakeCounts();
        size_t mark = LogMark();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool learning = m67kit::Learning() && m67kit::Now() == m67kit::Stage::kLearning && Said("none on this PC yet", mark);
        Scene l;
        const float red[4] = {0.75f, 0.25f, 0.25f, 1};
        const bool made = MakeScene(l, red);
        const m67kit::Counts kept = m67kit::TakeCounts();
        CheckF(made && learning && kept.shaders == 5 && kept.layouts == 2 && kept.bytes > 0,
               "k2 no kit on the PC: learning on (%s), each shader made keeps its code and each input layout its elements on itself (%u shaders, %u "
               "layouts, %u bytes)",
               StageName(m67kit::Now()), kept.shaders, kept.layouts, kept.bytes);
        psM67Sum = shaders::ChecksumOf(l.psM67), psArmsSum = shaders::ChecksumOf(l.psArms), psOtherSum = shaders::ChecksumOf(l.psOther);
        // The throw: the game draws its M67 for 6 frames, the mod keeping each draw; then it's out of the hand.
        mark = LogMark();
        for (int f = 0; f < 6; ++f) {
            GameFrame(l, kLearnProbe, l.diffuse, true, g_now);
            Frames(l, true, [] { return false; }, 1);
        }
        const gunhost::OwnKept own = gunhost::Own(m67kit::kKind);
        const unsigned long long thrownAt = g_now;
        bool early = false;
        const int took = Frames(l, true, [&] {
            if (g_now - thrownAt < m67kit::kQuietMs - 100 && m67kit::Now() != m67kit::Stage::kLearning)
                early = true;
            const m67kit::Stage st = m67kit::Now();
            return st == m67kit::Stage::kSaved || st == m67kit::Stage::kGivenUp;
        }, 2000);
        const m67kit::Counts saved = m67kit::TakeCounts();
        const unsigned long long spent = g_now - thrownAt;
        std::vector<uint8_t> inFile, inOther;
        ReadFileWhole(file, inFile);
        ReadFileWhole(other, inOther);
        kit = inOther;
        const char* whole = kit.empty() ? "none written" : kf::Check(kit.data(), kit.size(), kStamp);
        CheckF(own.colour == 1 && own.depth == 1 && !early && took > 0 && m67kit::Now() == m67kit::Stage::kSaved && saved.saves == 1 && !whole &&
                   inFile.empty() && Said("saved to %LOCALAPPDATA%", mark) && Said("not build\\m67\\kit.bin", mark),
               "k3 the game's own colour and depth draws kept (%d, %d), nothing done till they're %llu ms undrawn; then saved (%s after %llu ms, %d frames: "
               "%u save) to the second place, the first not writable (%zu bytes there, %zu in the first): %s",
               own.colour, own.depth, static_cast<unsigned long long>(m67kit::kQuietMs), StageName(m67kit::Now()), spent, took, saved.saves, kit.size(),
               inFile.size(), whole ? whole : "whole");
        InfoF("k3 the frames with the kit's work at the frame's end: the longest %.3f ms (WARP: the card's copies are the processor's)", saved.worstFrameMs);
        Check(!Said("Grenade kit: given up", mark) && Said("read back from the card now", mark) && Said("constants slot 0 (its light there", mark) &&
                  Said("texture slot 1 (one the game draws into, 8x8 RGBA8)", mark) && Said("texture slot 3 (an array)", mark),
              "k3 its lines: the read-back said, and each slot not saved as it was named (the light, the texture the game draws into, the array), "
              "nothing given up");
        // What the file holds: what each draw reads, slot by slot.
        if (!whole) {
            const kf::File& f = *reinterpret_cast<const kf::File*>(kit.data());
            const kf::Draw& c = f.draw[0];
            const kf::Draw& d = f.draw[1];
            const auto rule = [](const kf::Cb& cb) { return static_cast<Cb>(cb.rule); };
            const kf::Texture* t0 = c.psSrv[0].how == kf::kSrvSaved ? &f.head.texture[c.psSrv[0].texture - 1] : nullptr;
            const kf::Texture* t2 = c.psSrv[2].how == kf::kSrvSaved ? &f.head.texture[c.psSrv[2].texture - 1] : nullptr;
            CheckF(t0 && t0->width == 32 && t0->mips == 6 && t0->format == 71 && t2 && t2->width == 16 && t2->mips == 5 && c.psSrv[1].how == kf::kSrvPass &&
                       c.psSrv[1].dimension == 4 && c.psSrv[3].how == kf::kSrvPass && c.psSrv[3].dimension == 5 && c.psSrv[4].how == kf::kSrvNone &&
                       f.head.textures == 2,
                   "k4 its textures: its own BC1 whole (%ux%u, %u mips), the one streamed in from its second mip from there (%ux%u, %u mips), the one the "
                   "game draws into and the world's array from the pass (kinds %u and %u), the slot an earlier draw left bound not at all",
                   t0 ? t0->width : 0, t0 ? t0->height : 0, t0 ? t0->mips : 0, t2 ? t2->width : 0, t2 ? t2->height : 0, t2 ? t2->mips : 0,
                   c.psSrv[1].dimension, c.psSrv[3].dimension);
            const uint64_t* readers = reinterpret_cast<const uint64_t*>(kit.data() + f.head.readersAt);
            const bool armsRead = std::binary_search(readers, readers + f.head.readers, psArmsSum),
                       m67Read = std::binary_search(readers, readers + f.head.readers, psM67Sum),
                       otherRead = std::binary_search(readers, readers + f.head.readers, psOtherSum);
            CheckF(rule(c.psCb[0]) == Cb::kPass && c.psCb[0].bytes == 256 && rule(c.psCb[1]) == Cb::kOriginal && rule(c.psCb[2]) == Cb::kView &&
                       rule(c.psCb[3]) == Cb::kNone && rule(c.vsCb[0]) == Cb::kPalette && rule(c.vsCb[1]) == Cb::kNone && rule(c.vsCb[2]) == Cb::kView &&
                       f.head.readers == 2 && armsRead && m67Read && !otherRead,
                   "k5 its constants: the light the pass's own where it's read the same way (%u bytes, %u of the game's shaders read it so: the M67's "
                   "and the arms', not another's), the material as it is, the views the pass's, the bones the mod's; the slots earlier draws left bound "
                   "not at all",
                   c.psCb[0].bytes, f.head.readers);
            CheckF(c.psSampler[0].have && !c.psSampler[1].have && c.haveBlend && c.blendFactor[1] == kFactor[1] && c.sampleMask == 0xFFFFFFFFu &&
                       c.stencilRef == 32 && std::memcmp(c.tail, Tail(), kf::kTailBytes) == 0 && c.elements == 3 && c.vb[0].stride == 24 &&
                       d.elements == 2 && d.vb[0].stride == 16 && d.vb[0].offset == 384 && d.ps == 0 && d.start == 72 && c.targets == 3 &&
                       d.targets == 0 && f.head.codes == 5,
                   "k6 its states: the sampler read (not the stale one), the blend and its factor, the stencil's 32, the block's tail; the colour draw's 3 "
                   "elements of 24 bytes, the depth draw's 2 of 16 from byte 384 of the same buffer with no pixel shader; %u codes",
                   f.head.codes);
        }
        // Nothing of the learning device held once it's let go of (the kit's staging copies, the game's draws taken out of gunhost).
        m67kit::StartOver();
        gunhost::Clear();
        const ULONG left = l.ReleaseDevice();
        CheckF(left == 0, "k7 the learning device let go of with nothing of it held (references left: %lu)", left);
    }
    if (kit.empty()) {
        Tidy(root);
        return;
    }

    // ---- k8: a damaged kit, or one of another build of the game: refused, learnt anew.
    {
        std::vector<uint8_t> damaged = kit;
        damaged[damaged.size() / 2] ^= 0x40;
        WriteBytes(other, damaged);
        m67kit::StartOver();
        m67kit::TakeCounts();
        size_t mark = LogMark();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool refusedDamaged = m67kit::Now() == m67kit::Stage::kLearning && m67kit::Learning() && Said("damaged: its checksum is another", mark);
        WriteBytes(other, kit);
        m67kit::StartOver();
        m67kit::TakeCounts();
        mark = LogMark();
        m67kit::BeginAt(kOtherStamp, true, file, other);
        WaitIdle();
        const m67kit::Counts c = m67kit::TakeCounts();
        const bool refusedBuild = m67kit::Now() == m67kit::Stage::kLearning && Said("made with another build of the game", mark) && c.refusals == 1;
        m67kit::StartOver();
        CheckF(refusedDamaged && refusedBuild, "k8 a kit with a byte turned over, and the same kit with another build of the game running: refused, said, "
               "learnt anew (%s, %s)", refusedDamaged ? "refused" : "taken", refusedBuild ? "refused" : "taken");
    }

    // ---- k9-k12: the next run, a NEW device: read, nothing learnt, made, adopted; the grenade in the hand the game's own draw's pixels.
    Scene k;
    uint32_t adoptions[4] = {};  // m67kit::Adoptions after k10, k16, k17 and k18 (k26)
    {
        m67kit::StartOver();
        m67kit::TakeCounts();
        size_t mark = LogMark();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool ready = m67kit::Now() == m67kit::Stage::kReady && !m67kit::Learning() && Said("read from %LOCALAPPDATA%", mark);
        const float green[4] = {0.25f, 0.75f, 0.25f, 1};
        const bool made = MakeScene(k, green);
        const m67kit::Counts c = m67kit::TakeCounts();
        CheckF(ready && made && c.shaders == 0 && c.layouts == 0 && c.bytes == 0 && c.reads == 1,
               "k9 the next run: the kit read (%s) and nothing kept on the shaders and layouts made after it (%u, %u, %u bytes)",
               StageName(m67kit::Now()), c.shaders, c.layouts, c.bytes);
        mark = LogMark();
        const int took = Frames(k, true, [] { return KeptMadeOnly() && m67kit::Now() == m67kit::Stage::kAdopted; }, 400);
        const m67kit::Counts m = m67kit::TakeCounts();
        CheckF(took > 0 && m.makes == 1 && Said("draws made on the game's device", mark) && Said("adopted: a grenade taken now", mark),
               "k10 made on the game's device on the mod's own thread and adopted in %d frames (%u made): the grenade drawn with nothing of the game's own "
               "drawn yet", took, m.makes);
        adoptions[0] = m67kit::Adoptions();
        // ---- k25: the run's first take made ready before it (m67prime.h), as skin.cpp's PrimeGrenade draws it: after the arms' draw in each pass (asked
        // twice there, as the gloves' and the body's draws each ask), the kit's draws at all-zero bones, once a pass; two frames, the first's depth waiting
        // on its colour; nothing of them on the picture; the kit not told of a grenade drawn (k11's first take says it).
        {
            Picture bare, primed;
            Clear(k);
            Common(k);
            DepthPass(k);
            ArmsDepth(k);
            ColourPass(k);
            ArmsColour(k, k.psArms);
            ReadBack(k, bare);
            g_serial += 10;  // (nothing of the kit's colour drawn in the frames just before, as at a level's start)
            mark = LogMark();
            m67prime::Run run;
            run.Owe("the test");
            int drawn = 0, ofKit = 0;
            for (int f = 0; f < 2; ++f) {
                ++g_serial;
                Clear(k);
                Common(k);
                DepthPass(k);
                ArmsDepth(k);
                for (int again = 0; again < 2; ++again) {
                    const gunhost::HostOut out = PrimeOne(k, run, g_now, g_serial);
                    drawn += out.draws, ofKit += out.made;
                }
                ColourPass(k);
                ArmsColour(k, k.psArms);
                for (int again = 0; again < 2; ++again) {
                    const gunhost::HostOut out = PrimeOne(k, run, g_now, g_serial);
                    drawn += out.draws, ofKit += out.made;
                }
                g_now += 14;
            }
            ReadBack(k, primed);
            const m67prime::End end = run.Ends();
            CheckF(end == m67prime::End::kDone && run.passes == 3 && run.frames == 2 && drawn == 3 && ofKit == 3 && run.colour[1] && run.depth[1] &&
                       Covered(bare.target[0]) > 0 && DifferColour(bare, primed) == 0 && DifferDepth(bare, primed) == 0 &&
                       !Said("the run's first grenade", mark) && !Said("not one of them drawn", mark) && m67kit::Adopted(),
                   "k25 the run's first take made ready before it (m67prime.h, as skin.cpp's PrimeGrenade): the kit's draws at all-zero bones after the arms' "
                   "in each pass, asked twice in each: %d drawn (%d of the kit's) in %d passes over %u frames, done: %s; nothing of them on the picture (%d "
                   "differ from the arms' alone, %d covered; depth %d); the kit not told of a grenade drawn",
                   drawn, ofKit, run.passes, run.frames, end == m67prime::End::kDone ? "yes" : "no", DifferColour(bare, primed), Covered(bare.target[0]),
                   DifferDepth(bare, primed));
            g_serial += 10;  // (the take after it as at a level: its first frame's depth waits on its colour, k11)
        }
        // The hand: two frames (the first's depth waits on its colour, as each eye's), the second's picture.
        Picture ref, got, refOther, gotOther;
        Reference(k, k.psArms, k.armsProbe, k.diffuse, nullptr, ref);
        mark = LogMark();
        const Hosted h1 = HostFrame(k, k.psArms, g_now, ++g_serial);
        const Hosted h2 = HostFrame(k, k.psArms, g_now + 14, ++g_serial);
        ReadBack(k, got);
        CheckF(h1.colour.draws == 1 && h2.depth.draws == 1 && h2.colour.draws == 1 && h2.colour.made == 1 && h2.colour.passBlock &&
                   DifferColour(ref, got) == 0 && DifferDepth(ref, got) == 0 && Covered(got.target[0]) > 100 && Said("the run's first grenade", mark),
               "k11 drawn in the hand from the kit (made %d, its light the arms' own: %s): the game's own draw's pixels there, its colour (%d differ of %d "
               "covered) and its depth (%d differ), the arms' pass's texture where it reads one, nothing for the world's array",
               h2.colour.made, h2.colour.passBlock ? "yes" : "no", DifferColour(ref, got), Covered(got.target[0]), DifferDepth(ref, got));
        Reference(k, k.psOther, k.savedProbe, k.diffuse, nullptr, refOther);
        HostFrame(k, k.psOther, g_now + 28, ++g_serial);
        const Hosted h3 = HostFrame(k, k.psOther, g_now + 42, ++g_serial);
        ReadBack(k, gotOther);
        CheckF(h3.colour.made == 1 && !h3.colour.passBlock && DifferColour(refOther, gotOther) == 0 && DifferDepth(refOther, gotOther) == 0 &&
                   DifferColour(ref, gotOther) > 0,
               "k12 after an arms' draw that reads another light block: the light as saved at the throw (%d differ from the game's own draw with it, %d "
               "from the arms' light)", DifferColour(refOther, gotOther), DifferColour(ref, gotOther));
    }

    // ---- k13-k15: a capture refused leaves it; the game's own draw replaces it, its larger texture saved again (to the first place, the second gone).
    {
        gunhost::TakeStats();  // (counted from here)
        Clear(k);
        Common(k);
        ColourPass(k);
        ArmsColour(k, k.psArms);
        WriteProbe(k.imm, k.probe, kGameProbe);
        M67Colour(k, kHeld, k.probe, k.diffuse64, k.world, true, g_now, k.loose);  // (its per-draw block bound nowhere: refused)
        const gunhost::Stats st = gunhost::TakeStats();
        CheckF(st.refused >= 1 && KeptMadeOnly(), "k13 the game's own draw refused (%s): the kit's draws drawn on", st.refusal);
        DeleteFileW(blocker.c_str());  // (the first place writable now)
        size_t mark = LogMark();
        for (int f = 0; f < 4; ++f) {
            GameFrame(k, kGameProbe, k.diffuse64, true, g_now);
            Frames(k, true, [] { return false; }, 1);
        }
        bool madeOnly = true;
        const bool game = gunhost::KeptAsDrawn(m67kit::kKind, &madeOnly) && !madeOnly;
        const gunhost::OwnKept own = gunhost::Own(m67kit::kKind);
        Picture ref, got;
        WriteProbe(k.imm, k.probe, kGameProbe);
        Reference(k, k.psArms, k.probe, k.diffuse64, k.world, ref);
        HostFrame(k, k.psArms, g_now, ++g_serial);
        const Hosted h = HostFrame(k, k.psArms, g_now + 14, ++g_serial);
        ReadBack(k, got);
        Frames(k, true, [] { return !m67kit::Adopted(); }, 200);
        CheckF(game && own.colour == 1 && own.depth == 1 && h.colour.draws == 1 && h.colour.made == 0 && DifferColour(ref, got) == 0 &&
                   DifferDepth(ref, got) == 0 && !m67kit::Adopted() && Said("kept in its place", mark),
               "k14 the game draws its own M67: kept in the kit's place (its own %d and %d), drawn as the game drew it (%d differ, depth %d), the kit's "
               "let go of",
               own.colour, own.depth, DifferColour(ref, got), DifferDepth(ref, got));
        m67kit::TakeCounts();
        const int took = Frames(k, true, [] { return m67kit::Now() == m67kit::Stage::kSaved; }, 2000);
        std::vector<uint8_t> inFile, inOther;
        ReadFileWhole(file, inFile);
        ReadFileWhole(other, inOther);
        const char* whole = inFile.empty() ? "none written" : kf::Check(inFile.data(), inFile.size(), kStamp);
        const kf::Texture* t0 = nullptr;
        if (!whole) {
            const kf::File& f = *reinterpret_cast<const kf::File*>(inFile.data());
            if (f.draw[0].psSrv[0].how == kf::kSrvSaved)
                t0 = &f.head.texture[f.draw[0].psSrv[0].texture - 1];
        }
        CheckF(took > 0 && !whole && t0 && t0->width == 64 && t0->mips == 7 && inOther.empty() && Said("saved again", mark),
               "k15 its throw over, its texture larger than the kit's (%ux%u, %u mips): saved again, in the first place now (%zu bytes: %s), the second "
               "gone (%zu)",
               t0 ? t0->width : 0, t0 ? t0->height : 0, t0 ? t0->mips : 0, inFile.size(), whole ? whole : "whole", inOther.size());
        if (!whole)
            kit = inFile;
    }

    // ---- k16-k17: let go of (weapon.txt "lyinghost 0") and adopted again; grenades.txt "first 0" and back.
    {
        gunhost::Clear();
        size_t mark = LogMark();
        const int took = Frames(k, true, [] { return KeptMadeOnly(); }, 400);
        CheckF(took > 0 && Said("adopted again", mark), "k16 everything kept let go of (lyinghost 0): the kit's draws adopted again in %d frames", took);
        adoptions[1] = m67kit::Adoptions();
        mark = LogMark();
        const int off = Frames(k, false, [] { return m67kit::Now() == m67kit::Stage::kOff; }, 400);
        const bool gone = !gunhost::KeptAsDrawn(m67kit::kKind);
        const uint32_t before = m67kit::TakeCounts().makes;
        const int on = Frames(k, true, [] { return KeptMadeOnly() && m67kit::Now() == m67kit::Stage::kAdopted; }, 400);
        const uint32_t made = m67kit::TakeCounts().makes - before;
        CheckF(off > 0 && gone && Said("let go of (grenades.txt", mark) && on > 0 && made == 1 && !m67kit::Learning(),
               "k17 \"first 0\": the kit's draws let go of (%d frames, nothing kept of it: %s); \"first 1\" again: made again from the file and adopted (%d "
               "frames, %u made), nothing learnt", off, gone ? "yes" : "no", on, made);
        adoptions[2] = m67kit::Adoptions();
    }

    // ---- k18-k19: another device: made again there; the old one let go of whole.
    Scene m;
    {
        const float blue[4] = {0.25f, 0.25f, 0.75f, 1};
        const bool made = MakeScene(m, blue);
        size_t mark = LogMark();
        const uint32_t before = m67kit::TakeCounts().makes;
        const int took = Frames(m, true, [&] { return m67kit::TakeCounts().makes > before && KeptMadeOnly() && m67kit::Now() == m67kit::Stage::kAdopted; },
                                400);
        const uint32_t makes = m67kit::TakeCounts().makes - before;
        HostFrame(m, m.psArms, g_now, ++g_serial);
        const Hosted h = HostFrame(m, m.psArms, g_now + 14, ++g_serial);
        CheckF(made && took > 0 && makes == 1 && Said("another graphics device", mark) && h.colour.made == 1 && h.depth.made == 1,
               "k18 the game's device another: the kit made again on it and adopted (%d frames, %u made), drawn there (colour %d, depth %d of the kit's)",
               took, makes, h.colour.made, h.depth.made);
        adoptions[3] = m67kit::Adoptions();
        const ULONG left = k.ReleaseDevice();
        CheckF(left == 0, "k19 the first run's device let go of with nothing of it held: the kit's objects made on it twice, the draws taken from the game "
               "and the staging copies all let go of (references left: %lu)", left);
    }
    // ---- k26: the kit's adoptions counted (m67kit::Adoptions: skin.cpp's PrimeAtPresent owes the run's first take its readying at each): one at the
    // run's start, one more at each adoption again.
    CheckF(adoptions[0] == 1 && adoptions[1] == 2 && adoptions[2] == 3 && adoptions[3] == 4,
           "k26 the kit's adoptions counted, the run's first take owed its readying at each: %u at the run's start (k10), then %u, %u and %u (everything "
           "kept let go of, \"first 0\" and back, another device)",
           adoptions[0], adoptions[1], adoptions[2], adoptions[3]);

    // ---- k20: the run after (its look at the game's own draws is once a run), the game drawing its M67 in another kind of pass (2 targets: a graphics
    // setting changed): the kit forgotten, learnt anew in the next run.
    {
        m67kit::StartOver();
        gunhost::Clear();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool ready = m67kit::Now() == m67kit::Stage::kReady;
        const int took = Frames(m, true, [] { return KeptMadeOnly() && m67kit::Now() == m67kit::Stage::kAdopted; }, 400);
        size_t mark = LogMark();
        for (int f = 0; f < 4; ++f) {
            GameFrame(m, kGameProbe, m.diffuse, true, g_now, 2);
            Frames(m, true, [] { return false; }, 1);
        }
        Frames(m, true, [&] { return Said("another kind of pass", mark); }, 2000);
        CheckF(ready && took > 0 && Said("another kind of pass", mark) && !Exists(file) && !Exists(other) && m67kit::Now() == m67kit::Stage::kGivenUp,
               "k20 the next run, the kit adopted (%d frames), the game's own M67 then drawn into 2 targets, not the kit's 3: the kit forgotten (deleted in "
               "both places), said (%s)", took, StageName(m67kit::Now()));
    }

    // ---- k21: no kit, and the game's M67 drawn with shaders made before the mod watched (made while there was a kit: nothing kept on them): none
    // saved that run, said, nothing written.
    {
        m67kit::StartOver();
        gunhost::Clear();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool learning = m67kit::Now() == m67kit::Stage::kLearning;
        size_t mark = LogMark();
        for (int f = 0; f < 6; ++f) {
            GameFrame(m, kLearnProbe, m.diffuse, true, g_now);
            Frames(m, true, [] { return false; }, 1);
        }
        const int took = Frames(m, true, [] { return m67kit::Now() != m67kit::Stage::kLearning; }, 2000);
        CheckF(learning && took > 0 && m67kit::Now() == m67kit::Stage::kGivenUp && Said("none this run: no code kept on the M67's vertex shader", mark) &&
                   !Exists(file) && !Exists(other) && !m67kit::Learning(),
               "k21 no kit, the M67 drawn with shaders made before the mod kept anything of them: none saved that run (%s), said, nothing written, learning "
               "off", StageName(m67kit::Now()));
    }

    // ---- k22: CreateInputLayout couldn't be hooked: no kit can be learnt, nothing kept. Said with the kit's first line when the hook failed before the
    // file was read; failed after it (the game's start: the file is read on the mod's thread while the hooks go in), the run gives up at its next look,
    // the throw's draws left alone, nothing more said (shaders.cpp's line says it).
    {
        m67kit::StartOver();
        gunhost::Clear();
        m67kit::NoLayoutHook();
        size_t mark = LogMark();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool before = m67kit::Now() == m67kit::Stage::kGivenUp && !m67kit::Learning() && Said("none can be learnt: CreateInputLayout isn't hooked", mark);
        const m67kit::Stage first = m67kit::Now();

        m67kit::StartOver();
        gunhost::Clear();
        m67kit::BeginAt(kStamp, true, file, other);
        WaitIdle();
        const bool wasLearning = m67kit::Now() == m67kit::Stage::kLearning && m67kit::Learning();
        m67kit::NoLayoutHook();
        mark = LogMark();
        for (int f = 0; f < 6; ++f) {
            GameFrame(m, kLearnProbe, m.diffuse, true, g_now);
            Frames(m, true, [] { return false; }, 1);
        }
        const int took = Frames(m, true, [] { return m67kit::Now() != m67kit::Stage::kLearning; }, 400);
        Frames(m, true, [] { return false; }, 200);  // (the throw over, 2.8 s quiet: nothing taken, planned or said)
        const bool after = wasLearning && took >= 0 && m67kit::Now() == m67kit::Stage::kGivenUp && !m67kit::Learning() && !Said("Grenade kit:", mark) &&
                           !Exists(file) && !Exists(other);
        CheckF(before && after,
               "k22 CreateInputLayout not hooked: before the file's read, no kit learnt and said with its first line (%s); after it, the run's learning given up "
               "at its next look (%s in %d frames), nothing taken from the throw nor said, nothing written",
               StageName(first), StageName(m67kit::Now()), took);
    }

    // ---- k23: through the creation hooks, learning on, the game gets just what Direct3D gives it: the same answer and the same out pointer as with the
    // hooks taken out (MinHook's own), for a layout made, one only checked (no out: S_FALSE), one refused (an element its shader reads left out), a
    // pixel shader only checked and one refused, a vertex shader only checked; only the layout made keeps anything.
    {
        m67kit::StartOver();
        gunhost::Clear();
        m67kit::BeginAt(kStamp, true, file, other);  // (no kit in either place since k20: learning on)
        WaitIdle();
        const bool learning = m67kit::Learning();
        Codes& c = TheCodes();
        ID3D11Device* const d = m.device;
        void** const table = *reinterpret_cast<void***>(d);
        void* const hooked[] = {table[11], table[12], table[15]};  // CreateInputLayout, CreateVertexShader, CreatePixelShader
        const D3D11_INPUT_ELEMENT_DESC good[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"BLENDINDICES", 0, DXGI_FORMAT_R32_UINT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        const uint8_t junk[64] = {'D', 'X', 'B', 'C', 1, 2, 3, 4};
        struct Answer {
            HRESULT hr[6] = {};
            bool made[6] = {};
        };
        const auto ask = [&](Answer& a) {
            ID3D11InputLayout* layout = nullptr;
            a.hr[0] = d->CreateInputLayout(good, 2, c.vsDepth.data(), c.vsDepth.size(), &layout);
            a.made[0] = layout != nullptr;
            SafeRelease(layout);
            a.hr[1] = d->CreateInputLayout(good, 2, c.vsDepth.data(), c.vsDepth.size(), nullptr);
            a.hr[2] = d->CreateInputLayout(good, 1, c.vsDepth.data(), c.vsDepth.size(), &layout);  // (its BLENDINDICES left out)
            a.made[2] = layout != nullptr;
            SafeRelease(layout);
            a.hr[3] = d->CreatePixelShader(c.psOther.data(), c.psOther.size(), nullptr, nullptr);
            ID3D11PixelShader* ps = nullptr;
            a.hr[4] = d->CreatePixelShader(junk, sizeof(junk), nullptr, &ps);
            a.made[4] = ps != nullptr;
            SafeRelease(ps);
            a.hr[5] = d->CreateVertexShader(c.vsDepth.data(), c.vsDepth.size(), nullptr, nullptr);
        };
        m67kit::TakeCounts();
        Answer through, without;
        ask(through);
        const m67kit::Counts kept = m67kit::TakeCounts();
        bool out = true;
        for (void* f : hooked)
            out = MH_DisableHook(f) == MH_OK && out;
        ask(without);
        bool back = true;
        for (void* f : hooked)
            back = MH_EnableHook(f) == MH_OK && back;
        bool same = true;
        for (int i = 0; i < 6; ++i)
            same = same && through.hr[i] == without.hr[i] && through.made[i] == without.made[i];
        CheckF(learning && out && back && same && through.made[0] && through.hr[1] == S_FALSE && FAILED(through.hr[2]) && !through.made[2] &&
                   kept.layouts == 1 && kept.shaders == 0,
               "k23 through the creation hooks, learning (%s), the game gets what Direct3D gives: a layout made (0x%08X), only checked with no out (0x%08X), "
               "refused (0x%08X), a pixel shader only checked (0x%08X) and refused (0x%08X), a vertex shader only checked (0x%08X): each the same with "
               "the hooks taken out (%s); kept: %u layouts, %u shaders (only the layout made)",
               learning ? "on" : "off", static_cast<unsigned>(through.hr[0]), static_cast<unsigned>(through.hr[1]), static_cast<unsigned>(through.hr[2]),
               static_cast<unsigned>(through.hr[3]), static_cast<unsigned>(through.hr[4]), static_cast<unsigned>(through.hr[5]),
               same ? "the same" : "another", kept.layouts, kept.shaders);
    }

    // ---- k24: what learning keeps on the game's objects in a run never passes kMostKept (the game's 32-bit memory), said once when it's reached.
    {
        m67kit::StartOver();
        const size_t mark = LogMark();
        std::vector<uint8_t> code(1u << 20, 7);
        std::memcpy(code.data(), "DXBC", 4);
        const int noted = 48;
        for (int i = 0; i < noted; ++i)
            m67kit::NoteShader(m.psOther, code.data(), code.size(), 0, false);
        const m67kit::Counts c = m67kit::TakeCounts();
        int said = 0;
        {
            std::lock_guard lock(logx::g_mutex);
            for (size_t i = mark; i < logx::g_lines.size(); ++i)
                said += logx::g_lines[i].find("the most it keeps") != std::string::npos ? 1 : 0;
        }
        CheckF(c.bytes <= m67kit::kMostKept && c.shaders == m67kit::kMostKept / code.size() && said == 1,
               "k24 learning past its most (%u MB): %d shaders' code of 1 MB each noted, %u kept (%.1f MB), its most said %d time(s)",
               m67kit::kMostKept >> 20, noted, c.shaders, c.bytes / 1048576.0, said);
    }
    m67kit::StartOver();
    gunhost::Clear();
    const ULONG left = m.ReleaseDevice();
    InfoF("k the last device let go of: %lu references left (gunhost's own palette buffer for this thread, kept for its device as in the game)", left);
    Tidy(root);
}

}  // namespace

int main() {
    FileChecks();
    ShaderdefChecks();
    PrimeChecks();
    GpuChecks();
    std::printf("%d of %d checks failed\n", g_failures, g_checks);
    return g_failures;
}
