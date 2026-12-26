#include "palmgaprun.h"

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cstdio>
#include <mutex>
#include <string>
#include <thread>

#include "gripicon.h"
#include "log.h"

namespace {

using palmgap::kPoints;
constexpr int kAll = 2 * kPoints + 1;  // both hands' places, and which reading it is
constexpr int kLate = 4;               // readings on their way

const char kHlsl[] = R"(
Texture2D<float> g_depth : register(t0);
Texture2D<uint2> g_marks : register(t1);
Buffer<float4> g_at : register(t2);
RWBuffer<float2> g_out : register(u0);
[numthreads(ALL, 1, 1)] void CS(uint3 id : SV_DispatchThreadID) {
    float4 at = g_at[id.x];
    if (at.z < 0.5)
        g_out[id.x] = float2(at.x, 2.0);
    else
        g_out[id.x] = float2(g_depth.Load(int3(at.xy, 0)), (g_marks.Load(int3(at.xy, 0)).g & MARK) != 0 ? 1.0 : 0.0);
}
)";

template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

std::mutex g_mutex;  // all below
palmgap::Look g_want[2];
palmgaprun::Answer g_answer[2];
bool g_news[2] = {};

std::atomic<int> g_compiled{0};  // 1 under way, 2 done, 3 failed
ID3DBlob* g_code = nullptr;
std::string g_trouble;
bool g_said = false;

ID3D11Device* g_device = nullptr;
ID3D11ComputeShader* g_cs = nullptr;
ID3D11Buffer *g_at = nullptr, *g_got = nullptr;
ID3D11ShaderResourceView* g_atView = nullptr;
ID3D11UnorderedAccessView* g_gotView = nullptr;
ID3D11Texture2D* g_depth = nullptr;  // (held by its views)
ID3D11ShaderResourceView *g_depthView = nullptr, *g_marksView = nullptr;

struct Way {  // one eye's reading on its way back
    ID3D11Buffer* back = nullptr;
    bool out = false;
    float serial = 0.0f;
    palmgap::Look look[2];
    palmgap::Camera camera;
    palmgap::Read read[2][kPoints];
    int width = 0, height = 0;
};
Way g_way[kLate][2];
int g_pairAt = 0;             // the pair being filled
float g_serial = 0.0f;
palmgap::Look g_pair[2];   // the looks the left eye's picture was asked with: the right's are the same

void Compile() {
    char mark[16], all[16];
    std::snprintf(mark, sizeof(mark), "%u", gripicon::kHandsMark);
    std::snprintf(all, sizeof(all), "%d", kAll);
    const D3D_SHADER_MACRO macros[] = {{"MARK", mark}, {"ALL", all}, {nullptr, nullptr}};
    ID3DBlob *code = nullptr, *errors = nullptr;
    const HRESULT hr = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "palmgap", macros, nullptr, "CS", "cs_5_0", 0, 0, &code, &errors);
    std::lock_guard lock(g_mutex);
    if (FAILED(hr))
        g_trouble = errors ? std::string(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize()) : "its shader didn't compile";
    Let(errors);
    g_code = code;
    g_compiled.store(FAILED(hr) ? 3 : 2, std::memory_order_release);
}

bool Refuse(const char* why) {
    if (g_trouble.empty())
        g_trouble = why;
    return false;
}

// Under g_mutex.
bool MakeNow(ID3D11Device* device) {
    if (g_device)
        return g_cs && g_gotView;
    if (g_compiled.load(std::memory_order_acquire) != 2 || !g_code)
        return false;
    g_device = device;
    device->AddRef();
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = kAll * 16, b.Usage = D3D11_USAGE_DEFAULT, b.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = DXGI_FORMAT_R32G32B32A32_FLOAT, v.ViewDimension = D3D11_SRV_DIMENSION_BUFFER, v.Buffer.NumElements = kAll;
    bool ok = SUCCEEDED(device->CreateComputeShader(g_code->GetBufferPointer(), g_code->GetBufferSize(), nullptr, &g_cs)) &&
              SUCCEEDED(device->CreateBuffer(&b, nullptr, &g_at)) && SUCCEEDED(device->CreateShaderResourceView(g_at, &v, &g_atView));
    b.ByteWidth = kAll * 8, b.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
    D3D11_UNORDERED_ACCESS_VIEW_DESC u{};
    u.Format = DXGI_FORMAT_R32G32_FLOAT, u.ViewDimension = D3D11_UAV_DIMENSION_BUFFER, u.Buffer.NumElements = kAll;
    ok = ok && SUCCEEDED(device->CreateBuffer(&b, nullptr, &g_got)) && SUCCEEDED(device->CreateUnorderedAccessView(g_got, &u, &g_gotView));
    b.Usage = D3D11_USAGE_STAGING, b.BindFlags = 0, b.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    for (auto& pair : g_way)
        for (Way& w : pair)
            ok = ok && SUCCEEDED(device->CreateBuffer(&b, nullptr, &w.back));
    if (!ok)
        Let(g_gotView), Refuse("its buffers couldn't be made");
    return ok;
}

// The depth and the marks of the hands in it, read in place. Under g_mutex.
bool ViewsOf(ID3D11Texture2D* depth, D3D11_TEXTURE2D_DESC& d) {
    depth->GetDesc(&d);
    if (g_depth == depth)
        return true;
    Let(g_depthView), Let(g_marksView);
    g_depth = nullptr;
    const bool wide = d.Format == DXGI_FORMAT_R32G8X24_TYPELESS, narrow = d.Format == DXGI_FORMAT_R24G8_TYPELESS;
    if (!wide && !narrow)
        return Refuse("the depth picture has no marks of the hands in it, or can't be read in place");
    if (!(d.BindFlags & D3D11_BIND_SHADER_RESOURCE) || d.SampleDesc.Count != 1 || d.ArraySize != 1)
        return Refuse("the depth picture can't be read in place");
    D3D11_SHADER_RESOURCE_VIEW_DESC v{};
    v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    v.Texture2D.MipLevels = 1;
    v.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    if (FAILED(g_device->CreateShaderResourceView(depth, &v, &g_depthView)))
        return Refuse("no view of the depth picture");
    v.Format = wide ? DXGI_FORMAT_X32_TYPELESS_G8X24_UINT : DXGI_FORMAT_X24_TYPELESS_G8_UINT;
    if (FAILED(g_device->CreateShaderResourceView(depth, &v, &g_marksView))) {
        Let(g_depthView);
        return Refuse("no view of the hands' marks");
    }
    g_depth = depth;
    return true;
}

// What a reading touches of the context's own state, put back as it was. (The targets go first: a depth picture still drawn into can't be read.)
struct Kept {
    ID3D11DeviceContext* const ctx;
    ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* depth = nullptr;
    ID3D11ComputeShader* cs = nullptr;
    ID3D11ClassInstance* parts[256];
    UINT partCount = 256;
    ID3D11ShaderResourceView* views[3] = {};
    ID3D11UnorderedAccessView* out = nullptr;
    explicit Kept(ID3D11DeviceContext* c) : ctx(c) {
        ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, &depth);
        ctx->CSGetShader(&cs, parts, &partCount);
        ctx->CSGetShaderResources(0, 3, views);
        ctx->CSGetUnorderedAccessViews(0, 1, &out);
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    ~Kept() {
        ID3D11ShaderResourceView* const none[3] = {};
        ID3D11UnorderedAccessView* const noOut = nullptr;
        const UINT keep = static_cast<UINT>(-1);
        ctx->CSSetUnorderedAccessViews(0, 1, &noOut, &keep);
        ctx->CSSetShaderResources(0, 3, none);
        ctx->CSSetUnorderedAccessViews(0, 1, &out, &keep);
        ctx->CSSetShaderResources(0, 3, views);
        ctx->CSSetShader(cs, parts, partCount);
        ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, depth);
        for (auto*& t : targets)
            Let(t);
        for (auto*& v : views)
            Let(v);
        for (UINT i = 0; i < partCount; ++i)
            Let(parts[i]);
        Let(depth), Let(cs), Let(out);
    }
};

bool ReadNow(ID3D11DeviceContext* ctx, int eye, const palmgap::Look looks[2], const palmgap::Camera& camera, ID3D11Texture2D* depth) {
    D3D11_TEXTURE2D_DESC d;
    if (!g_cs || !g_gotView || !ViewsOf(depth, d))
        return false;
    if (eye == 0) {
        g_pairAt = (g_pairAt + 1) % kLate;
        g_way[g_pairAt][0].out = g_way[g_pairAt][1].out = false;
        g_pair[0] = looks[0], g_pair[1] = looks[1];
        g_serial = g_serial >= 1000000.0f ? 1.0f : g_serial + 1.0f;
    }
    Way& w = g_way[g_pairAt][eye];
    float at[kAll][4] = {};
    int asked = 0;
    for (int s = 0; s < 2; ++s) {
        const palmgap::Look& l = w.look[s] = g_pair[s];
        const bool sees = l.want && palmgap::Sees(camera, l);
        for (int k = 0; k < kPoints; ++k) {
            palmgap::Read& r = w.read[s][k] = palmgap::Read{};
            float along, across;
            palmgap::PlaceOf(k, along, across);
            double p[3];
            for (int i = 0; i < 3; ++i)
                p[i] = l.p[i] + static_cast<double>(l.along[i] * along + l.across[i] * across);
            r.have = sees && palmgap::Pixel(camera, p, static_cast<int>(d.Width), static_cast<int>(d.Height), r.pixel);
            if (r.have) {
                float* const a = at[s * kPoints + k];
                a[0] = static_cast<float>(r.pixel[0]), a[1] = static_cast<float>(r.pixel[1]), a[2] = 1.0f;
                ++asked;
            }
        }
    }
    if (!asked)
        return false;
    w.camera = camera, w.width = static_cast<int>(d.Width), w.height = static_cast<int>(d.Height);
    w.serial = at[kAll - 1][0] = 2.0f * g_serial + static_cast<float>(eye);
    ctx->UpdateSubresource(g_at, 0, nullptr, at, 0, 0);
    {
        const Kept kept(ctx);
        ID3D11ShaderResourceView* const views[3] = {g_depthView, g_marksView, g_atView};
        const UINT keep = static_cast<UINT>(-1);
        ctx->CSSetShader(g_cs, nullptr, 0);
        ctx->CSSetShaderResources(0, 3, views);
        ctx->CSSetUnorderedAccessViews(0, 1, &g_gotView, &keep);
        ctx->Dispatch(1, 1, 1);
    }
    ctx->CopyResource(w.back, g_got);
    w.out = true;
    return true;
}

// The pairs that are back, the oldest first. Under g_mutex.
void FetchNow(ID3D11DeviceContext* immediate) {
    for (int n = 1; n <= kLate; ++n) {
        Way* const pair = g_way[(g_pairAt + n) % kLate];
        if (!pair[0].out || !pair[1].out)
            continue;
        bool back = true;
        for (int eye = 0; eye < 2 && back; ++eye) {
            Way& w = pair[eye];
            D3D11_MAPPED_SUBRESOURCE m;
            back = SUCCEEDED(immediate->Map(w.back, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m));
            if (!back)
                break;
            const float(*got)[2] = static_cast<const float(*)[2]>(m.pData);
            back = got[kAll - 1][0] == w.serial;  // (else its copy isn't made yet)
            for (int s = 0; s < 2 && back; ++s)
                for (int k = 0; k < kPoints; ++k) {
                    w.read[s][k].depth = got[s * kPoints + k][0];
                    w.read[s][k].have = w.read[s][k].have && got[s * kPoints + k][1] == 0.0f;
                }
            immediate->Unmap(w.back, 0);
        }
        if (!back)
            continue;
        pair[0].out = pair[1].out = false;
        for (int s = 0; s < 2; ++s) {
            if (!pair[0].look[s].want)
                continue;
            palmgaprun::Answer& a = g_answer[s] = palmgaprun::Answer{};
            a.look = pair[0].look[s];
            bool sure = true;
            for (int eye = 0; eye < 2; ++eye)
                sure = palmgap::Judge(pair[eye].camera, a.look, pair[eye].read[s], pair[eye].width, pair[eye].height, a.seen[eye]) && sure;
            a.sure = sure && std::fabs(a.seen[0].off - a.seen[1].off) < palmgap::kAgree;
            a.off = 0.5f * (a.seen[0].off + a.seen[1].off);
            g_news[s] = true;
        }
    }
}

void OnPicture(ID3D11DeviceContext* ctx, int picture, const gripicon::Camera& c, ID3D11Texture2D* depth, float nearPlane, float farPlane) {
    if (!ctx || !depth || picture < 0 || picture > 1 || !(farPlane > nearPlane && nearPlane > 0.0f) || !(c.fov > 0.1f))
        return;
    std::lock_guard lock(g_mutex);
    if (!g_want[0].want && !g_want[1].want)
        return;
    palmgap::Camera e;
    std::memcpy(e.rows, c.rows, sizeof(e.rows));
    for (int i = 0; i < 3; ++i)
        e.eye[i] = static_cast<double>(c.eye[i]) + static_cast<double>(c.rows[i] * c.along[picture]);
    e.high = std::tan(0.5f * c.fov), e.wide = e.high * c.aspect;
    e.off[0] = c.off[picture][0], e.off[1] = c.off[picture][1];
    e.nearPlane = nearPlane, e.farPlane = farPlane;
    ReadNow(ctx, picture, g_want, e, depth);
}

void OnPresent(IDXGISwapChain* swap) {
    std::lock_guard lock(g_mutex);
    ID3D11Device* device = nullptr;
    if (!swap || FAILED(swap->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) || !device)
        return;
    if (MakeNow(device)) {
        ID3D11DeviceContext* immediate = nullptr;
        device->GetImmediateContext(&immediate);
        if (immediate)
            FetchNow(immediate);
        Let(immediate);
    }
    device->Release();
    if (!g_trouble.empty() && !g_said) {
        g_said = true;
        Log("Palm: a hand lies on the game's own shapes, not on what's drawn: %s", g_trouble.c_str());
    }
}

void StartCompile() {
    int none = 0;
    if (g_compiled.compare_exchange_strong(none, 1))
        std::thread(Compile).detach();
}

}  // namespace

namespace palmgaprun {

void Want(const palmgap::Look looks[2]) {
    const bool any = looks && (looks[0].want || looks[1].want);
    if (!any && !Wanted())
        return;
    {
        std::lock_guard lock(g_mutex);
        for (int s = 0; s < 2; ++s)
            g_want[s] = any ? looks[s] : palmgap::Look{};
    }
    if (any && !g_picture.load(std::memory_order_relaxed)) {
        StartCompile();
        g_present.store(&OnPresent, std::memory_order_release);
        g_picture.store(&OnPicture, std::memory_order_release);
    }
    g_idle.store(0, std::memory_order_relaxed);
    g_wanted.store(any, std::memory_order_relaxed);
}

bool Take(int side, Answer& out) {
    std::lock_guard lock(g_mutex);
    if (!g_news[side])
        return false;
    g_news[side] = false;
    out = g_answer[side];
    return true;
}

bool Make(ID3D11Device* device) {
    int none = 0;
    if (g_compiled.compare_exchange_strong(none, 1))
        Compile();
    std::lock_guard lock(g_mutex);
    return MakeNow(device);
}
bool Read(ID3D11DeviceContext* ctx, int eye, const palmgap::Look looks[2], const palmgap::Camera& camera, ID3D11Texture2D* depth) {
    std::lock_guard lock(g_mutex);
    return ReadNow(ctx, eye, looks, camera, depth);
}
void Fetch(ID3D11DeviceContext* immediate) {
    std::lock_guard lock(g_mutex);
    FetchNow(immediate);
}
const char* Trouble() {
    std::lock_guard lock(g_mutex);
    return g_trouble.empty() ? nullptr : g_trouble.c_str();
}
void Release() {
    std::lock_guard lock(g_mutex);
    Let(g_depthView), Let(g_marksView), Let(g_cs), Let(g_at), Let(g_got), Let(g_atView), Let(g_gotView);
    g_depth = nullptr;
    for (auto& pair : g_way)
        for (Way& w : pair)
            Let(w.back), w = Way{};
    Let(g_device);
}

}  // namespace palmgaprun
