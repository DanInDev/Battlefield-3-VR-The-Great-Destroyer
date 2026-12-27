#include "gunshape.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "log.h"
#include "shaperecipes.h"

namespace {

struct Field {
    int n[3] = {};
    float origin[3] = {}, cell = 0.0f;
    std::vector<int16_t> tenths;  // signed tenths of a millimetre, x fastest
};
std::mutex g_mutex;
std::map<std::string, std::unique_ptr<Field>> g_fields;  // each gun's, null when it has none
std::atomic<const Field*> g_current{nullptr};
std::wstring g_folder;  // tools: where the shapes are, instead of guns\ next to the module (under g_mutex)
std::set<std::string> g_reading;  // UseSoon: names being read on a thread of their own (under g_mutex)
std::atomic<bool> g_soon{false};    // SetSoon (weapon.txt "firsthold 1"; off without the line)

// The field from the file at path; null when it can't.
std::unique_ptr<Field> LoadFile(const wchar_t* path, const char* name) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"rb") || !f) {
        Log("Gun shape: guns\\%s.bin isn't there (it's made on this PC from the game's own mesh once the gun is held: shapemake.h); till then the hand goes through this gun", name);
        return nullptr;
    }
    char magic[4] = {};
    int32_t version = 0;
    auto loaded = std::make_unique<Field>();
    Field& field = *loaded;
    // Version 2: tenths of a millimetre in an int16 a cell; version 1 (whole millimetres in a byte)
    // was too coarse: the glove pushed out of the gun by it jittered.
    bool ok = fread(magic, 1, 4, f) == 4 && !std::memcmp(magic, "GSDF", 4) && fread(&version, 4, 1, f) == 1 &&
              version == 2 && fread(field.n, 4, 3, f) == 3 && fread(field.origin, 4, 3, f) == 3 &&
              fread(&field.cell, 4, 1, f) == 1 && field.cell > 0.0005f && field.n[0] > 1 && field.n[1] > 1 &&
              field.n[2] > 1 && field.n[0] < 2000 && field.n[1] < 2000 && field.n[2] < 2000;
    if (ok) {
        const uint64_t cells = static_cast<uint64_t>(field.n[0]) * field.n[1] * field.n[2];
        try {
            ok = cells <= field.tenths.max_size();
            if (ok) {
                field.tenths.resize(static_cast<size_t>(cells));
                ok = fread(field.tenths.data(), 2, field.tenths.size(), f) == field.tenths.size();
            }
        } catch (const std::bad_alloc&) {  // a damaged file, or no room left in 32 bits: no shape, not the game gone
            ok = false;
        }
    }
    fclose(f);
    if (!ok) {
        Log("Gun shape: guns\\%s.bin can't be read (version %d; tools/gunshape.exe writes version 2)", name, version);
        return nullptr;
    }
    Log("Gun shape: %s's shape loaded, %d x %d x %d cells of %.0f mm", name, field.n[0], field.n[1], field.n[2], field.cell * 1000.0f);
    return loaded;
}

// The file at path as the shape of the gun of that name: one whose grid isn't its recipe's (made by an older row: the standalone M320 with its front grip
// folded, 2026-12-02) counts as none, so it's made again from the game's own mesh over the old one (shapemake.h).
std::unique_ptr<Field> LoadNamed(const wchar_t* path, const char* name) {
    std::unique_ptr<Field> field = LoadFile(path, name);
    const shaperecipes::Recipe* recipe = field ? shaperecipes::Find(name) : nullptr;
    if (!recipe || shaperecipes::GridIs(*recipe, field->n, field->cell))
        return field;
    Log("Gun shape: guns\\%s.bin is an old one, %d x %d x %d cells where this gun's are %d x %d x %d now: not used, made again once the gun is held still",
        name, field->n[0], field->n[1], field->n[2], recipe->cells[0], recipe->cells[1], recipe->cells[2]);
    return nullptr;
}

// guns\<name>.bin next to the module (the mod's DLL).
std::unique_ptr<Field> LoadBesideModule(const char* name) {
    std::wstring folder;
    {
        std::lock_guard lock(g_mutex);
        folder = g_folder;
    }
    if (!folder.empty()) {
        wchar_t file[64];
        swprintf_s(file, L"%S.bin", name);
        return LoadNamed((folder + file).c_str(), name);
    }
    wchar_t path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&LoadBesideModule), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    if (wchar_t* slash = wcsrchr(path, L'\\'))
        *(slash + 1) = 0;
    wchar_t file[64];
    swprintf_s(file, L"guns\\%S.bin", name);
    wcscat_s(path, file);
    return LoadNamed(path, name);
}

// A field of boxes (gunshape::Box): 6 mm cells, 5 cm of air round them; farther off than that it says 5 cm.
std::unique_ptr<Field> OfBoxes(const gunshape::Box* boxes, int count) {
    constexpr float kCell = 0.006f, kAir = 0.05f;
    if (!boxes || count <= 0)
        return nullptr;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int b = 0; b < count; ++b)
        for (int i = 0; i < 3; ++i)
            lo[i] = std::min(lo[i], boxes[b].at[i] * 0.0001f), hi[i] = std::max(hi[i], boxes[b].at[3 + i] * 0.0001f);
    auto made = std::make_unique<Field>();
    Field& f = *made;
    f.cell = kCell;
    for (int i = 0; i < 3; ++i) {
        f.origin[i] = lo[i] - kAir;
        f.n[i] = static_cast<int>(std::ceil((hi[i] - lo[i] + 2.0f * kAir) / kCell)) + 1;
        if (f.n[i] < 2 || f.n[i] > 400)
            return nullptr;
    }
    f.tenths.assign(static_cast<size_t>(f.n[0]) * f.n[1] * f.n[2], static_cast<int16_t>(kAir * 10000.0f));
    for (int b = 0; b < count; ++b) {
        int from[3], to[3];
        float low[3], high[3];
        for (int i = 0; i < 3; ++i) {
            low[i] = boxes[b].at[i] * 0.0001f, high[i] = boxes[b].at[3 + i] * 0.0001f;
            from[i] = std::max(0, static_cast<int>(std::floor((low[i] - kAir - f.origin[i]) / kCell)));
            to[i] = std::min(f.n[i] - 1, static_cast<int>(std::ceil((high[i] + kAir - f.origin[i]) / kCell)));
        }
        for (int z = from[2]; z <= to[2]; ++z)
            for (int y = from[1]; y <= to[1]; ++y) {
                int16_t* row = &f.tenths[(static_cast<size_t>(z) * f.n[1] + y) * f.n[0]];
                const float pz = f.origin[2] + z * kCell, py = f.origin[1] + y * kCell;
                const float dz = std::max(low[2] - pz, pz - high[2]), dy = std::max(low[1] - py, py - high[1]);
                for (int x = from[0]; x <= to[0]; ++x) {
                    const float px = f.origin[0] + x * kCell, dx = std::max(low[0] - px, px - high[0]);
                    const float in = std::max({dx, dy, dz}), ox = std::max(dx, 0.0f), oy = std::max(dy, 0.0f), oz = std::max(dz, 0.0f);
                    const float d = in > 0.0f ? std::sqrt(ox * ox + oy * oy + oz * oz) : in;
                    row[x] = std::min(row[x], static_cast<int16_t>(std::lround(d * 10000.0f)));
                }
            }
    }
    return made;
}

// The field at p by trilinear interpolation (metres); false off the grid.
bool Sample(const Field& field, const float* p, float& out) {
    float f[3];
    int i[3];
    for (int k = 0; k < 3; ++k) {
        const float c = (p[k] - field.origin[k]) / field.cell;
        i[k] = static_cast<int>(std::floor(c));
        f[k] = c - static_cast<float>(i[k]);
        if (i[k] < 0 || i[k] >= field.n[k] - 1)
            return false;
    }
    auto at = [&](int x, int y, int z) {
        return static_cast<float>(field.tenths[(static_cast<size_t>(z) * field.n[1] + y) * field.n[0] + x]);
    };
    float v = 0.0f;
    for (int dz = 0; dz < 2; ++dz)
        for (int dy = 0; dy < 2; ++dy)
            for (int dx = 0; dx < 2; ++dx) {
                const float w = (dx ? f[0] : 1 - f[0]) * (dy ? f[1] : 1 - f[1]) * (dz ? f[2] : 1 - f[2]);
                v += w * at(i[0] + dx, i[1] + dy, i[2] + dz);
            }
    out = v * 0.0001f;
    return true;
}

}

namespace gunshape {

bool Use(const char* name) {
    std::unique_lock lock(g_mutex);
    auto it = g_fields.find(name);
    if (it == g_fields.end()) {
        lock.unlock();  // (the file is read with the lock not held: LoadBesideModule takes it for the folder)
        auto loaded = LoadBesideModule(name);
        lock.lock();
        it = g_fields.try_emplace(name, std::move(loaded)).first;
    }
    g_current = it->second.get();
    return g_current.load() != nullptr;
}

bool UseSoon(const char* name, bool& pending, bool always) {
    pending = false;
    if (!name) {
        g_current = nullptr;
        return false;
    }
    if (!always && !g_soon.load(std::memory_order_relaxed))
        return Use(name);  // (no "firsthold 1": on this thread, as before; the held Javelin's always on a thread of its own)
    std::unique_lock lock(g_mutex);
    try {
        const auto it = g_fields.find(name);
        if (it != g_fields.end()) {
            g_current = it->second.get();
            return g_current.load() != nullptr;
        }
        g_current = nullptr;  // (none till it's read: nothing's kept out meanwhile)
        pending = true;
        if (!g_reading.insert(name).second)
            return false;  // being read already
        std::string named(name);
        std::thread([named] {
            std::unique_ptr<Field> loaded;
            try {
                loaded = LoadBesideModule(named.c_str());
            } catch (...) {  // (no memory for it: no shape, as a damaged file)
            }
            std::lock_guard done(g_mutex);
            try {
                g_fields.try_emplace(named, std::move(loaded));  // (one a Reload put there meanwhile is kept)
            } catch (...) {
            }
            g_reading.erase(named);
        }).detach();
        return false;
    } catch (...) {
        // No thread (or no memory for the name): read here, as Use.
        g_reading.erase(name);
        pending = false;
        lock.unlock();
        return Use(name);
    }
}

While::While(const char* name, const Box* boxes, int count) : before_(g_current.load()) {
    const Field* now = nullptr;
    if (name && boxes && count > 0) {
        std::unique_lock lock(g_mutex);
        try {
            if (const auto it = g_fields.find(name); it != g_fields.end()) {
                now = it->second.get();
            } else if (g_reading.insert(name).second) {
                std::string named(name);
                std::thread([named, boxes, count] {
                    std::unique_ptr<Field> made;
                    try {
                        made = OfBoxes(boxes, count);
                    } catch (...) {  // (no memory for it: no shape)
                    }
                    if (made)
                        Log("Gun shape: %s's metal made of %d boxes, %d x %d x %d cells of %.0f mm", named.c_str(), count, made->n[0], made->n[1], made->n[2], made->cell * 1000.0f);
                    std::lock_guard done(g_mutex);
                    try {
                        g_fields.try_emplace(named, std::move(made));
                    } catch (...) {
                    }
                    g_reading.erase(named);
                }).detach();
            }
        } catch (...) {  // (no thread, no memory: none, asked for again next time)
            g_reading.erase(name);
        }
    }
    g_current = now;
    ready = now != nullptr;
}

While::~While() {
    g_current = static_cast<const Field*>(before_);
}

void SetSoon(bool on) {
    g_soon.store(on, std::memory_order_relaxed);
}

bool Reload(const char* name) {
    {
        std::lock_guard lock(g_mutex);
        const auto it = g_fields.find(name);
        if (it != g_fields.end() && it->second)
            return true;
    }
    auto loaded = LoadBesideModule(name);
    if (!loaded)
        return false;
    std::lock_guard lock(g_mutex);
    std::unique_ptr<Field>& slot = g_fields[name];
    if (!slot)  // (a null is all that's ever replaced: nothing reads through it)
        slot = std::move(loaded);
    return true;
}

void SetFolder(const wchar_t* folder) {
    std::lock_guard lock(g_mutex);
    g_folder = folder ? folder : L"";
}

bool Load(const wchar_t* path) {
    std::lock_guard lock(g_mutex);
    auto field = LoadFile(path, "the file's");
    if (!field)
        return false;
    g_current = field.get();
    g_fields["(file)"] = std::move(field);
    return true;
}

// As asked for: none is none, and not the M416's for a gun with no shape.
static const Field* Current() {
    return g_current.load();
}

bool Distance(const float* p, float& distance) {
    const Field* field = Current();
    return field && Sample(*field, p, distance);
}

const void* Shape() {
    return Current();
}
bool DistanceIn(const void* shape, const float* p, float& distance) {
    return shape && Sample(*static_cast<const Field*>(shape), p, distance);
}

bool Distance(const float* p, float& distance, float* normal) {
    const Field* field = Current();
    if (!field || !Sample(*field, p, distance))
        return false;
    // The way out: the field's slope over half a cell each way.
    const float h = field->cell * 0.5f;
    float slope[3];
    for (int k = 0; k < 3; ++k) {
        float a[3] = {p[0], p[1], p[2]}, b[3] = {p[0], p[1], p[2]};
        a[k] += h, b[k] -= h;
        float va, vb;
        if (!Sample(*field, a, va) || !Sample(*field, b, vb))
            return false;
        slope[k] = va - vb;
    }
    const float length = std::sqrt(slope[0] * slope[0] + slope[1] * slope[1] + slope[2] * slope[2]);
    if (length < 1e-6f)
        return false;
    for (int k = 0; k < 3; ++k)
        normal[k] = slope[k] / length;
    return true;
}

}
