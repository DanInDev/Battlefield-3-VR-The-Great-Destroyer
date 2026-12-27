#pragma once
// weapon.txt "scenefocus" in the game: src/scenefocus.h's word, the toy as it's drawn (sceneholdrun.h), the blur's draw with the mod's shader (effects.cpp, skin.cpp),
// its amount kept under 1 so that the game makes that draw (scopeview.cpp).

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>

#include "eyefx.h"
#include "log.h"
#include "scenefocus.h"
#include "shaders.h"
#include "weaponwords.h"

namespace scenefocusrun {

inline std::atomic<bool> g_on{scenefocus::kOnByDefault};
inline std::atomic<ULONGLONG> g_toyAt{0};

// From the whole of weapon.txt (null: no file): its line blanked, so no other word sees it.
inline void ReadWord(char* text) {
    bool on = scenefocus::kOnByDefault;
    constexpr char kWord[] = "scenefocus";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            const char* p = at + sizeof(kWord) - 1;
            while (*p == ' ' || *p == '\t')
                ++p;
            on = *p != '0';
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    static int s_said = -1;
    g_on.store(on, std::memory_order_relaxed);
    if (s_said == static_cast<int>(on))
        return;
    s_said = on;
    Log("Scene focus: %s", on ? "with the toy in his hands the picture's blur is behind it, never on it (weapon.txt scenefocus 1, the default: scenefocus.h)"
                              : "the game's own blur over all of the picture with the toy in his hands too (weapon.txt scenefocus 0)");
}

inline void NoteToy() { g_toyAt.store(GetTickCount64(), std::memory_order_relaxed); }
inline bool Wanted() {
    const ULONGLONG at = g_toyAt.load(std::memory_order_relaxed);
    return at && g_on.load(std::memory_order_relaxed) && GetTickCount64() - at < scenefocus::kHeldFor;
}

// The mod's shader on this device, null if it can't be made (said once: the game's own blur then). The render thread alone.
inline ID3D11PixelShader* Shader(ID3D11DeviceContext* ctx) {
    static ID3D11Device* s_device = nullptr;
    static ID3D11PixelShader* s_shader = nullptr;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    if (device && device != s_device) {
        if (s_shader)
            s_shader->Release();
        s_shader = nullptr;
        s_device = device;
        char sharp[24], soft[24];
        std::snprintf(sharp, sizeof(sharp), "%.4f", scenefocus::kSharp);
        std::snprintf(soft, sizeof(soft), "%.4f", scenefocus::kSoft);
        const D3D_SHADER_MACRO numbers[] = {{"SHARP", sharp}, {"SOFT", soft}, {nullptr, nullptr}};
        ID3DBlob *code = nullptr, *errors = nullptr;
        if (SUCCEEDED(D3DCompile(scenefocus::kShader, sizeof(scenefocus::kShader) - 1, "scenefocus", numbers, nullptr, "main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)) &&
            SUCCEEDED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &s_shader)))
            shaders::NoteAs(s_shader, eyefx::kDofByDistance);  // (overlay.cpp tells each view's blur by it, for that view's own eye)
        else
            Log("Scene focus: its shader can't be made (%s): the game's own blur", errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no message");
        if (code)
            code->Release();
        if (errors)
            errors->Release();
    }
    if (device)
        device->Release();
    return s_shader;
}

// Around a draw of a few corners: the blur's with the mod's shader in the game's place, the game's bound again after it.
class Focus {
public:
    Focus(ID3D11DeviceContext* ctx, UINT count) {
        if (count <= 6 && Wanted())
            Begin(ctx);
    }
    ~Focus() {
        if (!m_game)
            return;
        m_ctx->PSSetShader(m_game, nullptr, 0);
        m_game->Release();
    }
    Focus(const Focus&) = delete;
    Focus& operator=(const Focus&) = delete;

private:
    void Begin(ID3D11DeviceContext* ctx) {
        ID3D11PixelShader* game = nullptr;
        ctx->PSGetShader(&game, nullptr, nullptr);
        ID3D11PixelShader* const mine = game && shaders::ChecksumOf(game) == eyefx::kDofByDistance ? Shader(ctx) : nullptr;
        if (!mine || mine == game) {
            if (game)
                game->Release();
            return;
        }
        ctx->PSSetShader(mine, nullptr, 0);
        m_ctx = ctx, m_game = game;
        static bool s_said = false;
        if (!s_said)
            Log("Scene focus: the scene's blur drawn with the toy in his hands: sharp to %.2f m, the game's own from %.2f m on (scenefocus 1)", scenefocus::kSharp, scenefocus::kSoft);
        s_said = true;
    }
    ID3D11DeviceContext* m_ctx = nullptr;
    ID3D11PixelShader* m_game = nullptr;
};

// Around the game's post-processing of one view (0x0068F600; scopeview.cpp's hook of it, the render thread): with the toy in his hands the blur's amount under 1 for the call, the view's
// own back after it. self +4: the post-processing's settings, +DCh an amount forced by the console (-1: none, as always here); arg +44h: the view's depth of field as its looks are
// blended, its amount +18h; arg +50h: another blur or null, its amount +60h, added by the game.
class Amount {
public:
    Amount(const void* self, const void* arg) {
        if (!self || !arg || !Wanted())
            return;
        const auto at = [](const void* from, size_t by) { return *reinterpret_cast<uint8_t* const*>(static_cast<const uint8_t*>(from) + by); };
        const uint8_t* const settings = at(self, 0x4);
        const uint8_t* const other = at(arg, 0x50);
        uint8_t* const own = at(arg, 0x44);
        if (!settings || !own || *reinterpret_cast<const float*>(settings + 0xDC) != -1.0f)
            return;
        float* const amount = reinterpret_cast<float*>(own + 0x18);
        const float to = scenefocus::Under(*amount, other ? *reinterpret_cast<const float*>(other + 0x60) : 0.0f);
        if (to == *amount)
            return;
        m_at = amount, m_was = *amount;
        *amount = to;
        static bool s_said = false;
        if (!s_said)
            Log("Scene focus: the scene's blur has an amount of %.1f, the game would lay the soft picture down alone: told %.3f with the toy in his hands, so it's put over the sharp one (scenefocus 1)",
                m_was, to);
        s_said = true;
    }
    ~Amount() {
        if (m_at)
            *m_at = m_was;
    }
    Amount(const Amount&) = delete;
    Amount& operator=(const Amount&) = delete;

private:
    float* m_at = nullptr;
    float m_was = 0.0f;
};

}  // namespace scenefocusrun
