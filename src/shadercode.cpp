// The game's shaders' bytecode kept in one file for the run, its layouts' elements on the layouts (shadercode.h).
#include "shadercode.h"

#include <windows.h>

#include <cstring>
#include <cwchar>
#include <mutex>
#include <unordered_map>

namespace {

struct Where {
    uint64_t at = 0;
    uint32_t size = 0;
};
std::mutex g_mutex;
HANDLE g_file = INVALID_HANDLE_VALUE;
uint64_t g_end = 0;
std::unordered_map<uint64_t, Where> g_where;
// {6B0C1D52-3F0E-4D7B-9A51-2C5E8B7F1A60}: the elements on a layout.
constexpr GUID kElements = {0x6b0c1d52, 0x3f0e, 0x4d7b, {0x9a, 0x51, 0x2c, 0x5e, 0x8b, 0x7f, 0x1a, 0x60}};

OVERLAPPED At(uint64_t at) {
    OVERLAPPED o{};
    o.Offset = static_cast<DWORD>(at);
    o.OffsetHigh = static_cast<DWORD>(at >> 32);
    return o;
}

}  // namespace

namespace shadercode {

void MarkLayout(ID3D11InputLayout* layout, const D3D11_INPUT_ELEMENT_DESC* elements, UINT n) {
    if (!layout || !elements || !n || n > kMostElements)
        return;
    Element e[kMostElements] = {};
    for (UINT i = 0; i < n; ++i) {
        const char* name = elements[i].SemanticName;
        if (!name || std::strlen(name) >= sizeof(e[i].name))
            return;
        std::memcpy(e[i].name, name, std::strlen(name));
        e[i].index = elements[i].SemanticIndex;
        e[i].format = static_cast<UINT>(elements[i].Format);
        e[i].slot = elements[i].InputSlot;
        e[i].offset = elements[i].AlignedByteOffset;
        e[i].perInstance = elements[i].InputSlotClass == D3D11_INPUT_PER_INSTANCE_DATA;
        e[i].step = elements[i].InstanceDataStepRate;
    }
    layout->SetPrivateData(kElements, n * static_cast<UINT>(sizeof(Element)), e);
}

bool LayoutOf(ID3D11InputLayout* layout, std::vector<Element>& out) {
    Element e[kMostElements] = {};
    UINT size = sizeof(e);
    out.clear();
    if (!layout || FAILED(layout->GetPrivateData(kElements, &size, e)) || !size || size % sizeof(Element) != 0)
        return false;
    out.assign(e, e + size / sizeof(Element));
    return true;
}

void Open(const wchar_t* folder) {
    std::lock_guard lock(g_mutex);
    if (g_file != INVALID_HANDLE_VALUE || !folder)
        return;
    wchar_t path[MAX_PATH];
    if (swprintf_s(path, L"%sshaders-%lu.tmp", folder, GetCurrentProcessId()) < 0)
        return;
    g_file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
}

void Note(uint64_t checksum, const void* code, size_t size) {
    if (!checksum || !code || !size || size > (4u << 20))
        return;
    std::lock_guard lock(g_mutex);
    if (g_file == INVALID_HANDLE_VALUE || g_where.count(checksum))
        return;
    OVERLAPPED o = At(g_end);
    DWORD wrote = 0;
    if (!WriteFile(g_file, code, static_cast<DWORD>(size), &wrote, &o) || wrote != size)
        return;
    g_where[checksum] = Where{g_end, static_cast<uint32_t>(size)};
    g_end += size;
}

bool Get(uint64_t checksum, std::vector<uint8_t>& out) {
    std::lock_guard lock(g_mutex);
    const auto it = g_where.find(checksum);
    if (it == g_where.end())
        return false;
    out.resize(it->second.size);
    OVERLAPPED o = At(it->second.at);
    DWORD read = 0;
    return ReadFile(g_file, out.data(), it->second.size, &read, &o) && read == it->second.size;
}

void Totals(uint32_t& shaders, uint64_t& bytes) {
    std::lock_guard lock(g_mutex);
    shaders = static_cast<uint32_t>(g_where.size());
    bytes = g_end;
}

}  // namespace shadercode
