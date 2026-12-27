#include "rimshift.h"

#include <windows.h>
#include <d3d11.h>

#include <cmath>
#include <mutex>
#include <vector>

#include "lensfitrun.h"
#include "log.h"
#include "rimpatch.h"
#include "shaders.h"
#include "views.h"

namespace rimshift {
namespace {

constexpr float kThere = 0.002f;  // a middle within this share of the picture is there (a tenth of a degree or two)

struct One {
    uint64_t checksum = 0;
    std::vector<uint8_t> code;
    ID3D11PixelShader* made[2] = {};
    ID3D11PixelShader* old[2] = {};  // the one before it (the headset's field changed): let go when the next is made
    float at[2][2] = {};
    bool never = false;  // its middle isn't to be found, or Direct3D doesn't take it changed
};
std::mutex g_mutex;
std::vector<One> g_all;
ID3D11Device* g_device = nullptr;  // the game's, held
int g_said = 0;

bool At(const One& o, int eye, float x, float y) {
    return o.made[eye] && std::fabs(o.at[eye][0] - x) < kThere && std::fabs(o.at[eye][1] - y) < kThere;
}
bool Middle(float x, float y) { return std::fabs(x - 0.5f) < kThere && std::fabs(y - 0.5f) < kThere; }

}  // namespace

void NoteShader(ID3D11PixelShader* ps, uint64_t checksum, const void* code, size_t size) {
    if (!ps || !code || !size)
        return;
    std::lock_guard lock(g_mutex);
    if (!g_device)
        ps->GetDevice(&g_device);
    for (const One& o : g_all)
        if (o.checksum == checksum)
            return;
    One o;
    o.checksum = checksum;
    const auto* p = static_cast<const uint8_t*>(code);
    o.code.assign(p, p + size);
    g_all.push_back(std::move(o));
}

void Step() {
    if (!lensfitrun::On())
        return;
    lensfit::Rim want[2];
    for (int e = 0; e < 2; ++e) {
        float right = 0.0f, up = 0.0f;
        if (!views::OffCentre(e, right, up) && !views::AskedWindow(e, right, up))
            return;
        want[e] = lensfit::RimOf(right, up);
    }
    std::vector<uint8_t> code;
    ID3D11Device* device = nullptr;
    uint64_t checksum = 0;
    int eye = -1;
    size_t left = 0;
    {
        std::lock_guard lock(g_mutex);
        for (const One& o : g_all)
            for (int e = 0; e < 2; ++e)
                if (!o.never && !Middle(want[e].x, want[e].y) && !At(o, e, want[e].x, want[e].y)) {
                    if (eye < 0)
                        code = o.code, checksum = o.checksum, eye = e, device = g_device;
                    ++left;
                }
    }
    if (eye < 0 || !device)
        return;
    std::vector<uint8_t> changed;
    ID3D11PixelShader* made = nullptr;
    const bool ok = rimpatch::Make(code.data(), code.size(), want[eye].x, want[eye].y, changed) &&
                    SUCCEEDED(device->CreatePixelShader(changed.data(), changed.size(), nullptr, &made)) && made;
    if (ok)
        shaders::NoteAs(made, checksum);  // (whoever tells the game's passes by their shaders takes it for the game's own)
    std::lock_guard lock(g_mutex);
    for (One& o : g_all)
        if (o.checksum == checksum) {
            if (!ok) {
                o.never = true;
                Log("Rim: the shader %016llx can't be drawn with another middle: its dark rim stays about the picture's own", static_cast<unsigned long long>(checksum));
                break;
            }
            if (o.old[eye])
                o.old[eye]->Release();
            o.old[eye] = o.made[eye];
            o.made[eye] = made;
            o.at[eye][0] = want[eye].x, o.at[eye][1] = want[eye].y;
        }
    if (left == 1 && ok && g_said < 8) {
        ++g_said;
        Log("Rim: %u of the game's shaders with a dark rim or a clear middle made ready for each eye: the left eye's middle at %.4f %.4f of its picture, the right eye's at %.4f %.4f "
            "(straight ahead), the rim reaching %.4f of the game's own numbers",
            static_cast<unsigned>(g_all.size()), want[0].x, want[0].y, want[1].x, want[1].y, want[0].reach);
    }
}

bool For(uint64_t checksum, int eye, float x, float y, ID3D11PixelShader*& out) {
    out = nullptr;
    if (eye != 0 && eye != 1)
        return false;
    if (Middle(x, y))
        return true;
    std::lock_guard lock(g_mutex);
    for (const One& o : g_all)
        if (o.checksum == checksum && At(o, eye, x, y)) {
            out = o.made[eye];
            return true;
        }
    return false;
}

}  // namespace rimshift
