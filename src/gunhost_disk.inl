// Part of gunhost.cpp: a kind's kept draws to a file and back (gunhostdisk.h). Included at its end, with its State, Draw and Kind; not compiled alone.

namespace {

constexpr char kDiskMagic[8] = {'B', 'F', 'V', 'R', 'I', 'T', 'M', '1'};
constexpr uint64_t kDiskMost = 160ull << 20;  // bytes of one item: more is refused, and a file that says so isn't believed
constexpr UINT kDiskMostSide = 4096;

// The file: DiskHead, its tables in the order of its counts, then each resource's bytes (rows without padding), then the hash of everything before.
struct DiskHead {
    char magic[8];
    uint32_t version;  // the tables' sizes: a build with others reads none of it
    uint32_t kind;
    int32_t convention;
    uint32_t resources, views, samplers, codes, layouts, draws, subs;
    uint64_t payload;
    gunhost::Mark mark;
    gunhost::Tag tag;
};
struct DiskResource {
    uint32_t texture;  // 1 a 2D texture, 0 a buffer
    uint32_t bind;
    uint32_t width, height, mips, array, format, cube;  // a buffer: width its bytes
};
struct DiskView {
    int32_t resource;
    D3D11_SHADER_RESOURCE_VIEW_DESC desc;
};
struct DiskLayout {
    int32_t code;  // the vertex shader's
    uint32_t n;
    shadercode::Element e[shadercode::kMostElements];
};
struct DiskCb {
    int32_t resource;
    uint32_t size;
    int32_t rule;
};
struct DiskDraw {
    uint32_t count, start;
    int32_t base;
    uint32_t asDrawn, subs;
    hostrules::Pass pass;
    int32_t topology, layout, vs, ps, ib;
    uint32_t ibFormat, ibOffset;
    int32_t vb[kVbSlots];
    uint32_t stride[kVbSlots], offset[kVbSlots];
    DiskCb vsCb[kCbSlots], psCb[kCbSlots];
    int32_t vsSrv[kVsSrvs], psSrv[kPsSrvs], vsSampler[kVsSamplers], psSampler[kPsSamplers];
    uint32_t haveBlend, haveDepth, sampleMask, stencilRef, vsPalette, psPalette;
    float blendFactor[4];
    D3D11_BLEND_DESC blend;
    D3D11_DEPTH_STENCIL_DESC depth;
    hostrules::Depth depthDesc;
};
struct DiskSub {
    uint32_t count, start;
    int32_t base;
    uint32_t haveRs;
    D3D11_RASTERIZER_DESC rs;
    float rel[kBones * 12];
    uint8_t tail[kPalette - kBoneBytes];
};
constexpr uint32_t kDiskVersion = static_cast<uint32_t>(sizeof(DiskHead) + sizeof(DiskDraw) * 3 + sizeof(DiskSub) * 5 + sizeof(DiskLayout) * 7) ^ (1u << 28);

// FNV-1a by 32-bit words (the last bytes by themselves): quick enough for tens of MB on the caller's own thread.
struct Hash {
    uint32_t a = 2166136261u, b = 0x9E3779B9u;
    void Add(const void* data, size_t size) {
        const auto* p = static_cast<const uint8_t*>(data);
        for (; size >= 4; p += 4, size -= 4) {
            uint32_t w;
            std::memcpy(&w, p, 4);
            a = (a ^ w) * 16777619u;
            b = (b ^ a) + (b << 5) + (b >> 27);
        }
        for (; size; ++p, --size)
            a = (a ^ *p) * 16777619u, b = (b ^ a) + (b << 5);
    }
    uint64_t Value() const { return static_cast<uint64_t>(a) << 32 | b; }
};

// A row's bytes and the rows of one level of a texture; false: a format not known here.
bool RowOf(UINT format, UINT width, UINT height, UINT& row, UINT& rows) {
    UINT block = 0, texel = 0;
    if (format >= DXGI_FORMAT_R32G32B32A32_TYPELESS && format <= DXGI_FORMAT_R32G32B32A32_SINT)
        texel = 16;
    else if (format >= DXGI_FORMAT_R16G16B16A16_TYPELESS && format <= DXGI_FORMAT_R32G32_SINT)
        texel = 8;
    else if ((format >= DXGI_FORMAT_R10G10B10A2_TYPELESS && format <= DXGI_FORMAT_R16G16_SINT) || (format >= DXGI_FORMAT_R32_TYPELESS && format <= DXGI_FORMAT_R32_SINT) ||
             (format >= DXGI_FORMAT_B8G8R8A8_UNORM && format <= DXGI_FORMAT_B8G8R8X8_UNORM_SRGB) || format == DXGI_FORMAT_R9G9B9E5_SHAREDEXP)
        texel = 4;
    else if (format >= DXGI_FORMAT_R8G8_TYPELESS && format <= DXGI_FORMAT_R16_SINT)
        texel = 2;
    else if (format >= DXGI_FORMAT_R8_TYPELESS && format <= DXGI_FORMAT_A8_UNORM)
        texel = 1;
    else if ((format >= DXGI_FORMAT_BC1_TYPELESS && format <= DXGI_FORMAT_BC1_UNORM_SRGB) || (format >= DXGI_FORMAT_BC4_TYPELESS && format <= DXGI_FORMAT_BC4_SNORM))
        block = 8;
    else if ((format >= DXGI_FORMAT_BC2_TYPELESS && format <= DXGI_FORMAT_BC3_UNORM_SRGB) || (format >= DXGI_FORMAT_BC5_TYPELESS && format <= DXGI_FORMAT_BC5_SNORM) ||
             (format >= DXGI_FORMAT_BC6H_TYPELESS && format <= DXGI_FORMAT_BC7_UNORM_SRGB))
        block = 16;
    else
        return false;
    row = block ? (width + 3) / 4 * block : width * texel;
    rows = block ? (height + 3) / 4 : height;
    return true;
}

// Each part of a resource, in the file's order: call(subresource, row bytes, rows). False: not a resource this file can hold.
template <typename F>
bool EachPart(const DiskResource& r, F&& call) {
    if (!r.texture)
        return r.width && r.width <= kDiskMost && call(0u, r.width, 1u);
    if (!r.width || !r.height || r.width > kDiskMostSide || r.height > kDiskMostSide || !r.mips || r.mips > 13 || !r.array || r.array > 64)
        return false;
    for (UINT slice = 0; slice < r.array; ++slice)
        for (UINT mip = 0; mip < r.mips; ++mip) {
            UINT row = 0, rows = 0;
            if (!RowOf(r.format, std::max(1u, r.width >> mip), std::max(1u, r.height >> mip), row, rows) || !call(slice * r.mips + mip, row, rows))
                return false;
        }
    return true;
}
uint64_t BytesOf(const DiskResource& r) {
    uint64_t n = 0;
    return EachPart(r, [&](UINT, UINT row, UINT rows) { n += static_cast<uint64_t>(row) * rows; return true; }) ? n : 0;
}

struct FileCloser {
    void operator()(FILE* f) const { fclose(f); }
};
using File = std::unique_ptr<FILE, FileCloser>;

}  // namespace

namespace gunhost {

class Save {
public:
    enum Phase { kCopy, kWait, kMapped, kWritten, kDone, kFailed };
    DiskHead head{};
    std::vector<ID3D11Resource*> source;  // referenced
    std::vector<DiskResource> resources;
    std::vector<DiskView> views;
    std::vector<D3D11_SAMPLER_DESC> samplers;
    std::vector<std::vector<uint8_t>> codes;
    std::vector<DiskLayout> layouts;
    std::vector<DiskDraw> draws;
    std::vector<DiskSub> subs;

    int live = 0;  // its draws left out (ReadsLive)

    std::atomic<int> phase{kCopy};
    size_t at = 0, until = 0;               // the resources of this step
    std::vector<ID3D11Resource*> staging;   // ... their copies the processor can read
    std::vector<D3D11_MAPPED_SUBRESOURCE> maps;  // ... each part's, in order
    size_t mapped = 0;                      // ... of staging, the ones mapped

    ~Save() {
        for (ID3D11Resource*& r : source)
            SafeRelease(r);
        DropStaging();
    }
    void DropStaging() {
        for (ID3D11Resource*& r : staging)
            SafeRelease(r);
        staging.clear();
        maps.clear();
        mapped = 0;
    }
    static inline char said[256] = "";  // (one save at a time)
    int AddResource(ID3D11Resource* r, const char*& why) {
        for (size_t i = 0; i < source.size(); ++i)
            if (source[i] == r)
                return static_cast<int>(i);
        DiskResource d{};
        D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
        r->GetType(&dimension);
        if (dimension == D3D11_RESOURCE_DIMENSION_BUFFER) {
            D3D11_BUFFER_DESC b{};
            static_cast<ID3D11Buffer*>(r)->GetDesc(&b);
            d.width = b.ByteWidth;
            d.bind = b.BindFlags & (D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER | D3D11_BIND_CONSTANT_BUFFER);
            // (One the card may write too, the M1911's: what's kept is the mod's own copy of it as it was at the draw.)
        } else if (dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
            D3D11_TEXTURE2D_DESC t{};
            static_cast<ID3D11Texture2D*>(r)->GetDesc(&t);
            if (t.BindFlags & (D3D11_BIND_RENDER_TARGET | D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_UNORDERED_ACCESS)) {
                why = "a texture its shaders read is one the game draws into";
                return -1;
            }
            if (t.SampleDesc.Count != 1) {
                why = "a texture its shaders read is multisampled";
                return -1;
            }
            d.texture = 1;
            d.bind = D3D11_BIND_SHADER_RESOURCE;
            d.width = t.Width, d.height = t.Height, d.mips = t.MipLevels, d.array = t.ArraySize, d.format = t.Format;
            d.cube = (t.MiscFlags & D3D11_RESOURCE_MISC_TEXTURECUBE) != 0;
        } else {
            why = "a resource that's neither a buffer nor a 2D texture";
            return -1;
        }
        const uint64_t bytes = BytesOf(d);
        if (!bytes) {
            why = "a texture of a format or size not known";
            return -1;
        }
        head.payload += bytes;
        if (d.texture)
            head.mark.textures += bytes;
        if (head.payload > kDiskMost) {
            why = "more than 160 MB";
            return -1;
        }
        source.push_back(Ref(r));
        resources.push_back(d);
        return static_cast<int>(resources.size()) - 1;
    }
    int AddView(ID3D11ShaderResourceView* v, const char*& why) {
        ID3D11Resource* r = nullptr;
        v->GetResource(&r);
        const int resource = r ? AddResource(r, why) : -1;
        SafeRelease(r);
        if (resource < 0)
            return -1;
        DiskView d{};
        d.resource = resource;
        v->GetDesc(&d.desc);
        if (!resources[static_cast<size_t>(resource)].texture) {
            why = "a buffer read as a texture";
            return -1;
        }
        for (size_t i = 0; i < views.size(); ++i)
            if (std::memcmp(&views[i], &d, sizeof(d)) == 0)
                return static_cast<int>(i);
        views.push_back(d);
        return static_cast<int>(views.size()) - 1;
    }
    int AddSampler(ID3D11SamplerState* s) {
        D3D11_SAMPLER_DESC d{};
        s->GetDesc(&d);
        for (size_t i = 0; i < samplers.size(); ++i)
            if (std::memcmp(&samplers[i], &d, sizeof(d)) == 0)
                return static_cast<int>(i);
        samplers.push_back(d);
        return static_cast<int>(samplers.size()) - 1;
    }
    int AddCode(std::vector<uint8_t>&& code) {
        for (size_t i = 0; i < codes.size(); ++i)
            if (codes[i] == code)
                return static_cast<int>(i);
        codes.push_back(std::move(code));
        return static_cast<int>(codes.size()) - 1;
    }
    bool AddCbs(const KeptCb* cbs, DiskCb* out, const char*& why) {
        for (int i = 0; i < kCbSlots; ++i) {
            out[i] = DiskCb{-1, cbs[i].size, static_cast<int32_t>(cbs[i].rule)};
            if (cbs[i].rule != Cb::kOriginal && cbs[i].rule != Cb::kCopy)
                continue;
            ID3D11Buffer* b = cbs[i].rule == Cb::kCopy && cbs[i].copy ? cbs[i].copy : cbs[i].original;
            if (!b || (out[i].resource = AddResource(b, why)) < 0)
                return false;
            out[i].rule = static_cast<int32_t>(Cb::kCopy);  // (the mod's own when it's made again)
        }
        return true;
    }
    bool AddDraw(const Draw& d, const Codes& code, Hash& hash, const char*& why) {
        const State& s = d.state;
        DiskDraw o{};
        o.count = d.count, o.start = d.start, o.base = d.base;
        o.asDrawn = d.asDrawn;
        o.subs = static_cast<uint32_t>(d.sub.size());
        o.pass = s.pass;
        o.topology = static_cast<int32_t>(s.topology);
        std::vector<uint8_t> vs, ps;
        if (!code.vs(s.vs, vs) || (s.ps && !code.ps(s.ps, ps))) {
            why = "a shader's bytecode not known";
            return false;
        }
        bool all = false;
        const uint32_t vsReads = shadercode::TextureSlots(vs.data(), vs.size(), all);
        const uint32_t psReads = s.ps ? shadercode::TextureSlots(ps.data(), ps.size(), all) : 0;
        o.vs = AddCode(std::move(vs));
        o.ps = s.ps ? AddCode(std::move(ps)) : -1;
        std::vector<shadercode::Element> elements;
        if (!shadercode::LayoutOf(s.layout, elements)) {
            why = "its input layout's elements not known";
            return false;
        }
        DiskLayout layout{};
        layout.code = o.vs;
        layout.n = static_cast<uint32_t>(elements.size());
        std::copy(elements.begin(), elements.end(), layout.e);
        o.layout = -1;
        for (size_t i = 0; i < layouts.size(); ++i)
            if (std::memcmp(&layouts[i], &layout, sizeof(layout)) == 0)
                o.layout = static_cast<int32_t>(i);
        if (o.layout < 0) {
            layouts.push_back(layout);
            o.layout = static_cast<int32_t>(layouts.size()) - 1;
        }
        if ((o.ib = AddResource(s.ib, why)) < 0)
            return false;
        o.ibFormat = s.ibFormat, o.ibOffset = s.ibOffset;
        for (int i = 0; i < kVbSlots; ++i) {
            o.vb[i] = -1;
            o.stride[i] = s.stride[i], o.offset[i] = s.offset[i];
            if (s.vb[i] && (o.vb[i] = AddResource(s.vb[i], why)) < 0)
                return false;
        }
        if (!AddCbs(s.vsCb, o.vsCb, why) || !AddCbs(s.psCb, o.psCb, why))
            return false;
        // (Only what its shaders read: the other slots hold what draws before left bound.)
        for (int i = 0; i < kVsSrvs; ++i) {
            o.vsSrv[i] = -1;
            if (s.vsSrv[i] && (vsReads >> i & 1u) && (o.vsSrv[i] = AddView(s.vsSrv[i], why)) < 0)
                return false;
        }
        for (int i = 0; i < kPsSrvs; ++i) {
            o.psSrv[i] = -1;
            if (s.psSrv[i] && (psReads >> i & 1u) && (o.psSrv[i] = AddView(s.psSrv[i], why)) < 0) {
                D3D11_SHADER_RESOURCE_VIEW_DESC v{};
                s.psSrv[i]->GetDesc(&v);
                std::snprintf(said, sizeof(said), "%s (draw %u/%u %s, pixel shader slot %d, format %d, dimension %d, reads %08x, targets %u)", why, d.count, d.start,
                              s.pass.colour ? "colour" : "depth", i, static_cast<int>(v.Format), static_cast<int>(v.ViewDimension), psReads, s.pass.targets);
                why = said;
                return false;
            }
            if (o.psSrv[i] >= 0)
                hash.Add(&resources[static_cast<size_t>(views[static_cast<size_t>(o.psSrv[i])].resource)], sizeof(DiskResource));
        }
        for (int i = 0; i < kVsSamplers; ++i)
            o.vsSampler[i] = s.vsSampler[i] ? AddSampler(s.vsSampler[i]) : -1;
        for (int i = 0; i < kPsSamplers; ++i)
            o.psSampler[i] = s.psSampler[i] ? AddSampler(s.psSampler[i]) : -1;
        if ((o.haveBlend = s.blend != nullptr) != 0)
            s.blend->GetDesc(&o.blend);
        if ((o.haveDepth = s.depth != nullptr) != 0)
            s.depth->GetDesc(&o.depth);
        std::memcpy(o.blendFactor, s.blendFactor, sizeof(o.blendFactor));
        o.sampleMask = s.sampleMask, o.stencilRef = s.stencilRef;
        o.vsPalette = s.vsPalette, o.psPalette = s.psPalette;
        o.depthDesc = s.depthDesc;
        draws.push_back(o);
        const uint32_t shape[] = {o.count, o.start, static_cast<uint32_t>(o.base), s.pass.colour ? 1u : 0u, static_cast<uint32_t>(codes[static_cast<size_t>(o.vs)].size()),
                                  o.ps >= 0 ? static_cast<uint32_t>(codes[static_cast<size_t>(o.ps)].size()) : 0u};
        hash.Add(shape, sizeof(shape));
        for (const Sub& each : d.sub) {
            subs.emplace_back();
            DiskSub& u = subs.back();
            u = DiskSub{};
            u.count = each.count, u.start = each.start, u.base = each.base;
            if ((u.haveRs = each.rs != nullptr) != 0)
                each.rs->GetDesc(&u.rs);
            std::memcpy(u.rel, each.rel, sizeof(u.rel));
            std::memcpy(u.tail, each.tail, sizeof(u.tail));
        }
        return true;
    }
};

int LeftOut(const Save& save) {
    return save.live;
}

// A draw whose pixel shader reads a picture the game draws as it goes (the M1911's 144 indices drawn over the lit picture, the reflections round the
// player in a cube map: 2026-12-27): left out of the save, so that part shows once the game has drawn the gun.
static bool ReadsLive(const Draw& d, const Codes& code) {
    std::vector<uint8_t> ps;
    if (!d.state.ps || !code.ps(d.state.ps, ps))
        return false;
    bool all = false;
    const uint32_t reads = shadercode::TextureSlots(ps.data(), ps.size(), all);
    bool live = false;
    for (int i = 0; i < kPsSrvs && !all; ++i) {
        if (!d.state.psSrv[i] || !(reads >> i & 1u))
            continue;
        ID3D11Resource* r = nullptr;
        d.state.psSrv[i]->GetResource(&r);
        bool ok = false;
        const D3D11_TEXTURE2D_DESC t = TextureDesc(r, ok);
        live = live || (ok && (t.BindFlags & (D3D11_BIND_RENDER_TARGET | D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_UNORDERED_ACCESS)) != 0);
        SafeRelease(r);
    }
    return live;
}

std::shared_ptr<Save> BeginSave(uint32_t kind, const Codes& codes, const Tag& tag, const char*& why) {
    why = "";
    std::lock_guard lock(g_mutex);
    const Kind* k = FindKind(kind);
    if (!k || !codes.vs || !codes.ps) {
        why = "nothing kept of it";
        return nullptr;
    }
    auto save = std::make_shared<Save>();
    std::memcpy(save->head.magic, kDiskMagic, sizeof(kDiskMagic));
    save->head.version = kDiskVersion;
    save->head.kind = kind;
    save->head.convention = k->convention ? k->convention : g_convention;
    save->head.tag = tag;
    Hash hash;
    bool colour = false;
    // (In an order of their own, so the same item gives the same mark whichever was drawn first.)
    std::vector<const Draw*> todo;
    for (const auto& d : k->draws)
        if (d->haveState && !d->made && !d->sub.empty() && hostrules::NotedLately(d->notedAt, k->keptAt))
            todo.push_back(d.get());
    std::sort(todo.begin(), todo.end(), [](const Draw* a, const Draw* b) { return a->start != b->start ? a->start < b->start : a->count < b->count; });
    for (const Draw* d : todo) {
        if (ReadsLive(*d, codes)) {
            ++save->live;
            continue;
        }
        if (!save->AddDraw(*d, codes, hash, why))
            return nullptr;
        colour = colour || d->state.pass.colour;
    }
    if (!colour) {
        why = "no colour draw kept of it";
        return nullptr;
    }
    save->head.mark.draws = hash.Value();
    save->head.resources = static_cast<uint32_t>(save->resources.size());
    save->head.views = static_cast<uint32_t>(save->views.size());
    save->head.samplers = static_cast<uint32_t>(save->samplers.size());
    save->head.codes = static_cast<uint32_t>(save->codes.size());
    save->head.layouts = static_cast<uint32_t>(save->layouts.size());
    save->head.draws = static_cast<uint32_t>(save->draws.size());
    save->head.subs = static_cast<uint32_t>(save->subs.size());
    return save;
}

Mark MarkOf(const Save& save) {
    return save.head.mark;
}

bool StepSave(ID3D11DeviceContext* ctx, Save& s) {
    const int phase = s.phase.load(std::memory_order_acquire);
    if (phase == Save::kDone || phase == Save::kFailed) {
        // (Given up with some still mapped: unmapped here, on the context's own thread.)
        size_t part = 0;
        for (size_t i = 0; i < s.mapped; ++i)
            EachPart(s.resources[s.at + i], [&](UINT sub, UINT, UINT) { ctx->Unmap(s.staging[i], sub); ++part; return true; });
        s.DropStaging();
        return false;
    }
    if (phase == Save::kMapped)
        return true;  // (being written)
    if (phase == Save::kWritten) {
        for (size_t i = 0; i < s.mapped; ++i)
            EachPart(s.resources[s.at + i], [&](UINT sub, UINT, UINT) { ctx->Unmap(s.staging[i], sub); return true; });
        s.DropStaging();
        s.at = s.until;
        if (s.at >= s.resources.size()) {
            s.phase.store(Save::kDone, std::memory_order_release);
            return false;
        }
        s.phase.store(Save::kCopy, std::memory_order_release);
        return true;
    }
    if (phase == Save::kCopy) {
        // One big one a step, or a run of small ones up to 1 MB: a frame never waits on more.
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        uint64_t bytes = 0;
        s.until = s.at;
        bool ok = device != nullptr;
        while (ok && s.until < s.resources.size() && (s.until == s.at || bytes + BytesOf(s.resources[s.until]) <= (1u << 20)) && s.until - s.at < 32) {
            const DiskResource& r = s.resources[s.until];
            ID3D11Resource* made = nullptr;
            if (r.texture) {
                D3D11_TEXTURE2D_DESC t{};
                static_cast<ID3D11Texture2D*>(s.source[s.until])->GetDesc(&t);
                t.Usage = D3D11_USAGE_STAGING, t.BindFlags = 0, t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                t.MiscFlags &= D3D11_RESOURCE_MISC_TEXTURECUBE;
                ID3D11Texture2D* texture = nullptr;
                ok = SUCCEEDED(device->CreateTexture2D(&t, nullptr, &texture));
                made = texture;
            } else {
                const D3D11_BUFFER_DESC b{r.width, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
                ID3D11Buffer* buffer = nullptr;
                ok = SUCCEEDED(device->CreateBuffer(&b, nullptr, &buffer));
                made = buffer;
            }
            if (!ok || !made) {
                ok = false;
                break;
            }
            ctx->CopyResource(made, s.source[s.until]);
            s.staging.push_back(made);
            bytes += BytesOf(r);
            ++s.until;
        }
        SafeRelease(device);
        s.phase.store(ok ? Save::kWait : Save::kFailed, std::memory_order_release);
        return true;
    }
    // kWait: mapped as the card gets done with each.
    while (s.mapped < s.staging.size()) {
        bool busy = false, failed = false;
        const size_t had = s.maps.size();
        EachPart(s.resources[s.at + s.mapped], [&](UINT sub, UINT, UINT) {
            D3D11_MAPPED_SUBRESOURCE m{};
            const HRESULT hr = ctx->Map(s.staging[s.mapped], sub, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m);
            busy = hr == DXGI_ERROR_WAS_STILL_DRAWING;
            failed = !busy && (FAILED(hr) || !m.pData);
            if (busy || failed)
                return false;
            s.maps.push_back(m);
            return true;
        });
        if (busy || failed) {
            for (size_t i = had, sub = 0; i < s.maps.size(); ++i, ++sub)
                ctx->Unmap(s.staging[s.mapped], static_cast<UINT>(sub));
            s.maps.resize(had);
            if (failed)
                s.phase.store(Save::kFailed, std::memory_order_release);
            return true;
        }
        ++s.mapped;
    }
    s.phase.store(Save::kMapped, std::memory_order_release);
    return true;
}

bool WriteSave(Save& s, const wchar_t* path, const std::atomic<bool>& stop, const char*& why) {
    why = "";
    const std::wstring temp = std::wstring(path) + L".tmp";
    FILE* opened = nullptr;
    _wfopen_s(&opened, temp.c_str(), L"wb");
    File file(opened);
    Hash hash;
    bool ok = file != nullptr;
    auto put = [&](const void* data, size_t size) {
        if (ok && size) {
            hash.Add(data, size);
            ok = fwrite(data, 1, size, file.get()) == size;
        }
    };
    auto table = [&](const auto& v) { put(v.data(), v.size() * sizeof(v[0])); };
    put(&s.head, sizeof(s.head));
    table(s.resources), table(s.views), table(s.samplers);
    for (const auto& c : s.codes) {
        // (Padded to 4 bytes, as the hash and the reader take them.)
        const uint32_t size = static_cast<uint32_t>(c.size());
        std::vector<uint8_t> padded = c;
        padded.resize((c.size() + 3) & ~size_t{3});
        put(&size, sizeof(size));
        table(padded);
    }
    table(s.layouts), table(s.draws), table(s.subs);
    std::vector<uint8_t> row;
    while (ok) {
        const int phase = s.phase.load(std::memory_order_acquire);
        if (phase == Save::kDone)
            break;
        if (phase == Save::kFailed) {
            why = "a copy of it couldn't be made or read";
            ok = false;
            break;
        }
        if (stop.load(std::memory_order_relaxed)) {
            why = "stopped";
            ok = false;
            break;
        }
        if (phase != Save::kMapped) {
            Sleep(2);
            continue;
        }
        size_t part = 0;
        for (size_t i = s.at; i < s.until; ++i)
            EachPart(s.resources[i], [&](UINT, UINT bytes, UINT rows) {
                const D3D11_MAPPED_SUBRESOURCE& m = s.maps[part++];
                row.resize((static_cast<size_t>(bytes) * rows + 3) & ~size_t{3});
                for (UINT y = 0; y < rows; ++y)
                    std::memcpy(row.data() + static_cast<size_t>(y) * bytes, static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, bytes);
                put(row.data(), row.size());
                return ok;
            });
        s.phase.store(Save::kWritten, std::memory_order_release);
    }
    if (ok) {
        const uint64_t value = hash.Value();
        ok = fwrite(&value, 1, sizeof(value), file.get()) == sizeof(value) && fflush(file.get()) == 0;
    }
    if (file)
        ok = fclose(file.release()) == 0 && ok;
    ok = ok && MoveFileExW(temp.c_str(), path, MOVEFILE_REPLACE_EXISTING);
    if (!ok) {
        s.phase.store(Save::kFailed, std::memory_order_release);
        DeleteFileW(temp.c_str());
        if (!why[0])
            why = "the file couldn't be written";
    }
    return ok;
}

bool Load(ID3D11Device* device, const wchar_t* path, unsigned long long now, Loaded& out, const char*& why) {
    why = "";
    out = Loaded{};
    FILE* opened = nullptr;
    _wfopen_s(&opened, path, L"rb");
    File file(opened);
    if (!file || !device) {
        why = "no file of it";
        return false;
    }
    _fseeki64(file.get(), 0, SEEK_END);
    const long long size = _ftelli64(file.get());
    _fseeki64(file.get(), 0, SEEK_SET);
    Hash hash;
    long long left = size - 8;  // (the hash at its end)
    auto get = [&](void* data, size_t n) {
        if (left < 0 || n > static_cast<unsigned long long>(left) || fread(data, 1, n, file.get()) != n)
            return false;
        left -= static_cast<long long>(n);
        hash.Add(data, n);
        return true;
    };
    auto table = [&](auto& v, uint32_t n, uint32_t most) {
        if (n > most)
            return false;
        v.resize(n);
        return n == 0 || get(v.data(), n * sizeof(v[0]));
    };
    DiskHead head{};
    if (!get(&head, sizeof(head)) || std::memcmp(head.magic, kDiskMagic, sizeof(kDiskMagic)) != 0 || head.version != kDiskVersion || !head.kind) {
        why = "not a file of this build's";
        return false;
    }
    std::vector<DiskResource> resources;
    std::vector<DiskView> views;
    std::vector<D3D11_SAMPLER_DESC> samplers;
    std::vector<std::vector<uint8_t>> codes;
    std::vector<DiskLayout> layouts;
    std::vector<DiskDraw> draws;
    std::vector<DiskSub> subs;
    bool ok = table(resources, head.resources, 2048) && table(views, head.views, 1024) && table(samplers, head.samplers, 1024) && head.codes <= 256;
    for (uint32_t i = 0; ok && i < head.codes; ++i) {
        uint32_t n = 0;
        ok = get(&n, sizeof(n)) && n && n <= (4u << 20);
        if (ok) {
            codes.emplace_back((n + 3) & ~3u);
            ok = get(codes.back().data(), codes.back().size());
            codes.back().resize(n);
        }
    }
    ok = ok && table(layouts, head.layouts, 256) && table(draws, head.draws, kMostDraws) && table(subs, head.subs, kMostDraws * kMostSubs) && head.draws > 0;
    if (!ok) {
        why = "cut short or damaged";
        return false;
    }
    // Everything made here is let go of at the end, the kind's own references apart.
    struct Made {
        std::vector<ID3D11Resource*> resource;
        std::vector<ID3D11ShaderResourceView*> view;
        std::vector<ID3D11SamplerState*> sampler;
        std::vector<ID3D11InputLayout*> layout;
        std::vector<ID3D11VertexShader*> vs;
        std::vector<ID3D11PixelShader*> ps;
        std::vector<std::unique_ptr<Draw>> draw;
        ~Made() {
            auto drop = [](auto& v) {
                for (auto*& p : v)
                    SafeRelease(p);
            };
            drop(resource), drop(view), drop(sampler), drop(layout), drop(vs), drop(ps);
            for (auto& d : draw)
                d->Release();
        }
    } made;
    uint64_t total = 0;
    for (const DiskResource& r : resources) {
        std::vector<uint8_t> bytes;
        std::vector<D3D11_SUBRESOURCE_DATA> init;
        std::vector<size_t> starts;
        size_t n = 0;
        total += BytesOf(r);
        ok = BytesOf(r) != 0 && total <= kDiskMost && static_cast<long long>(BytesOf(r)) <= left &&
             EachPart(r, [&](UINT, UINT row, UINT rows) {
                 starts.push_back(n);
                 init.push_back({nullptr, row, 0});
                 n += (static_cast<size_t>(row) * rows + 3) & ~size_t{3};
                 return true;
             });
        if (!ok || static_cast<long long>(n) > left) {
            why = "cut short or damaged";
            return false;
        }
        bytes.resize(n);
        // (Part by part, as it was hashed.)
        for (size_t i = 0; ok && i < starts.size(); ++i)
            ok = get(bytes.data() + starts[i], (i + 1 < starts.size() ? starts[i + 1] : n) - starts[i]);
        if (!ok) {
            why = "cut short or damaged";
            return false;
        }
        for (size_t i = 0; i < init.size(); ++i)
            init[i].pSysMem = bytes.data() + starts[i];
        ID3D11Resource* resource = nullptr;
        if (r.texture) {
            const D3D11_TEXTURE2D_DESC t{r.width, r.height, r.mips, r.array, static_cast<DXGI_FORMAT>(r.format), {1, 0}, D3D11_USAGE_IMMUTABLE,
                                         D3D11_BIND_SHADER_RESOURCE, 0, r.cube ? static_cast<UINT>(D3D11_RESOURCE_MISC_TEXTURECUBE) : 0u};
            ID3D11Texture2D* texture = nullptr;
            ok = SUCCEEDED(device->CreateTexture2D(&t, init.data(), &texture));
            resource = texture;
        } else {
            // (Never immutable: a constant buffer's copy is written again by the game's next draw of it, KeepCbs.)
            const D3D11_BUFFER_DESC b{r.width, D3D11_USAGE_DEFAULT, r.bind & (D3D11_BIND_VERTEX_BUFFER | D3D11_BIND_INDEX_BUFFER | D3D11_BIND_CONSTANT_BUFFER), 0, 0, 0};
            ID3D11Buffer* buffer = nullptr;
            ok = SUCCEEDED(device->CreateBuffer(&b, init.data(), &buffer));
            resource = buffer;
        }
        if (!ok || !resource) {
            why = "the graphics card took no copy of its mesh or textures";
            return false;
        }
        made.resource.push_back(resource);
    }
    uint64_t written = 0;
    if (left != 0 || fread(&written, 1, sizeof(written), file.get()) != sizeof(written) || written != hash.Value()) {
        why = "cut short or damaged";
        return false;
    }
    file.reset();
    auto in = [](int32_t i, size_t n) { return i >= 0 && static_cast<size_t>(i) < n; };
    auto none = [&in](int32_t i, size_t n) { return i == -1 || in(i, n); };
    for (const DiskView& v : views) {
        ID3D11ShaderResourceView* view = nullptr;
        if (!in(v.resource, resources.size()) || !resources[static_cast<size_t>(v.resource)].texture ||
            FAILED(device->CreateShaderResourceView(made.resource[static_cast<size_t>(v.resource)], &v.desc, &view))) {
            why = "a view of its textures couldn't be made";
            return false;
        }
        made.view.push_back(view);
    }
    for (const D3D11_SAMPLER_DESC& d : samplers) {
        ID3D11SamplerState* sampler = nullptr;
        if (FAILED(device->CreateSamplerState(&d, &sampler))) {
            why = "a sampler of it couldn't be made";
            return false;
        }
        made.sampler.push_back(sampler);
    }
    made.vs.resize(codes.size());
    made.ps.resize(codes.size());
    for (const DiskLayout& l : layouts) {
        ID3D11InputLayout* layout = nullptr;
        D3D11_INPUT_ELEMENT_DESC e[shadercode::kMostElements] = {};
        if (!in(l.code, codes.size()) || !l.n || l.n > shadercode::kMostElements) {
            why = "cut short or damaged";
            return false;
        }
        for (uint32_t i = 0; i < l.n; ++i) {
            if (!std::memchr(l.e[i].name, 0, sizeof(l.e[i].name))) {
                why = "cut short or damaged";
                return false;
            }
            e[i] = {l.e[i].name, l.e[i].index, static_cast<DXGI_FORMAT>(l.e[i].format), l.e[i].slot, l.e[i].offset,
                    l.e[i].perInstance ? D3D11_INPUT_PER_INSTANCE_DATA : D3D11_INPUT_PER_VERTEX_DATA, l.e[i].step};
        }
        const auto& code = codes[static_cast<size_t>(l.code)];
        if (FAILED(device->CreateInputLayout(e, l.n, code.data(), code.size(), &layout))) {
            why = "its input layout couldn't be made";
            return false;
        }
        shadercode::MarkLayout(layout, e, l.n);
        made.layout.push_back(layout);
    }
    size_t subAt = 0;
    bool colour = false;
    int convention = 0;
    for (const DiskDraw& o : draws) {
        ok = in(o.layout, layouts.size()) && in(o.vs, codes.size()) && none(o.ps, codes.size()) && in(o.ib, resources.size()) && in(o.vb[0], resources.size()) && o.subs &&
             o.subs <= static_cast<uint32_t>(kMostSubs) && subs.size() - subAt >= o.subs && o.pass.targets <= static_cast<unsigned>(kTargets) &&
             !(o.pass.colour && o.ps < 0);
        for (int i = 0; ok && i < kVbSlots; ++i)
            ok = none(o.vb[i], resources.size());
        for (const DiskCb* cbs : {o.vsCb, o.psCb})
            for (int i = 0; ok && i < kCbSlots; ++i)
                ok = cbs[i].rule == static_cast<int32_t>(Cb::kCopy) ? in(cbs[i].resource, resources.size())
                                                                   : cbs[i].rule == static_cast<int32_t>(Cb::kNone) || cbs[i].rule == static_cast<int32_t>(Cb::kView) ||
                                                                         cbs[i].rule == static_cast<int32_t>(Cb::kPalette);
        for (int i = 0; ok && i < kVsSrvs; ++i)
            ok = none(o.vsSrv[i], views.size());
        for (int i = 0; ok && i < kPsSrvs; ++i)
            ok = none(o.psSrv[i], views.size());
        for (int i = 0; ok && i < kVsSamplers; ++i)
            ok = none(o.vsSampler[i], samplers.size());
        for (int i = 0; ok && i < kPsSamplers; ++i)
            ok = none(o.psSampler[i], samplers.size());
        auto buffer = [&](int32_t i, UINT bind) -> ID3D11Buffer* {
            const DiskResource& r = resources[static_cast<size_t>(i)];
            return !r.texture && (r.bind & bind) ? static_cast<ID3D11Buffer*>(made.resource[static_cast<size_t>(i)]) : nullptr;
        };
        if (ok && !made.vs[static_cast<size_t>(o.vs)]) {
            const auto& c = codes[static_cast<size_t>(o.vs)];
            ok = SUCCEEDED(device->CreateVertexShader(c.data(), c.size(), nullptr, &made.vs[static_cast<size_t>(o.vs)]));
        }
        if (ok && o.ps >= 0 && !made.ps[static_cast<size_t>(o.ps)]) {
            const auto& c = codes[static_cast<size_t>(o.ps)];
            ok = SUCCEEDED(device->CreatePixelShader(c.data(), c.size(), nullptr, &made.ps[static_cast<size_t>(o.ps)]));
        }
        if (!ok) {
            why = "cut short or damaged, or a shader of it refused";
            return false;
        }
        made.draw.push_back(std::make_unique<Draw>());
        Draw& d = *made.draw.back();
        d.count = o.count, d.start = o.start, d.base = o.base;
        d.asDrawn = o.asDrawn != 0;
        d.restored = true;
        d.haveState = true;
        d.notedAt = now;
        d.stateAt = 0;  // (the game's own state taken at its first draw of it)
        State& s = d.state;
        s.device = device;  // (hosted on the device it's made on alone: gunhost.cpp)
        s.pass = o.pass;
        s.passHash = hostrules::PassHash(o.pass);
        s.layout = Ref(made.layout[static_cast<size_t>(o.layout)]);
        s.topology = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(o.topology);
        s.ib = Ref(buffer(o.ib, D3D11_BIND_INDEX_BUFFER));
        s.ibFormat = static_cast<DXGI_FORMAT>(o.ibFormat), s.ibOffset = o.ibOffset;
        for (int i = 0; i < kVbSlots; ++i) {
            s.vb[i] = o.vb[i] >= 0 ? Ref(buffer(o.vb[i], D3D11_BIND_VERTEX_BUFFER)) : nullptr;
            s.stride[i] = o.stride[i], s.offset[i] = o.offset[i];
        }
        s.vs = Ref(made.vs[static_cast<size_t>(o.vs)]);
        s.ps = o.ps >= 0 ? Ref(made.ps[static_cast<size_t>(o.ps)]) : nullptr;
        auto constants = [&](const DiskCb* from, KeptCb* to) {
            for (int i = 0; i < kCbSlots; ++i) {
                to[i].rule = static_cast<Cb>(from[i].rule);
                to[i].size = from[i].size;
                if (from[i].resource >= 0 && !(to[i].copy = Ref(buffer(from[i].resource, D3D11_BIND_CONSTANT_BUFFER))))
                    return false;
            }
            return true;
        };
        ok = s.ib && s.vb[0] && constants(o.vsCb, s.vsCb) && constants(o.psCb, s.psCb);
        for (int i = 0; i < kVsSrvs; ++i)
            s.vsSrv[i] = o.vsSrv[i] >= 0 ? Ref(made.view[static_cast<size_t>(o.vsSrv[i])]) : nullptr;
        for (int i = 0; i < kPsSrvs; ++i)
            s.psSrv[i] = o.psSrv[i] >= 0 ? Ref(made.view[static_cast<size_t>(o.psSrv[i])]) : nullptr;
        for (int i = 0; i < kVsSamplers; ++i)
            s.vsSampler[i] = o.vsSampler[i] >= 0 ? Ref(made.sampler[static_cast<size_t>(o.vsSampler[i])]) : nullptr;
        for (int i = 0; i < kPsSamplers; ++i)
            s.psSampler[i] = o.psSampler[i] >= 0 ? Ref(made.sampler[static_cast<size_t>(o.psSampler[i])]) : nullptr;
        ok = ok && (!o.haveBlend || SUCCEEDED(device->CreateBlendState(&o.blend, &s.blend))) &&
             (!o.haveDepth || SUCCEEDED(device->CreateDepthStencilState(&o.depth, &s.depth)));
        std::memcpy(s.blendFactor, o.blendFactor, sizeof(s.blendFactor));
        s.sampleMask = o.sampleMask, s.stencilRef = o.stencilRef;
        s.vsPalette = o.vsPalette, s.psPalette = o.psPalette;
        s.depthDesc = o.depthDesc;
        if (!s.pass.colour && s.depthDesc.enable && s.depthDesc.writes)
            convention = s.depthDesc.func;
        for (uint32_t i = 0; ok && i < o.subs; ++i) {
            const DiskSub& u = subs[subAt++];
            d.sub.emplace_back();
            Sub& sub = d.sub.back();
            sub.count = u.count, sub.start = u.start, sub.base = u.base;
            ok = hostrules::Finite(u.rel, kBones * 12) && (!u.haveRs || SUCCEEDED(device->CreateRasterizerState(&u.rs, &sub.rs)));
            std::memcpy(sub.rel, u.rel, sizeof(sub.rel));
            std::memcpy(sub.tail, u.tail, sizeof(sub.tail));
        }
        if (!ok) {
            why = "a state of it couldn't be made";
            return false;
        }
        colour = colour || s.pass.colour;
    }
    if (!colour) {
        why = "no colour draw in it";
        return false;
    }
    head.tag.name[sizeof(head.tag.name) - 1] = 0;
    out.kind = head.kind;
    out.tag = head.tag;
    out.mark = head.mark;
    out.bytes = static_cast<uint64_t>(size);
    out.draws = static_cast<int>(made.draw.size());
    std::lock_guard lock(g_mutex);
    Kind* k = FindKind(head.kind);
    if (k && std::any_of(k->draws.begin(), k->draws.end(), [](const auto& d) { return d->haveState && d->state.pass.colour; }))
        return true;  // (the game's own kept meanwhile)
    if (!k)
        k = MakeKind(head.kind, now);
    if (!k) {
        why = "no room among the kinds kept";
        return false;
    }
    for (auto& d : k->draws)
        d->Release();
    k->draws = std::move(made.draw);
    made.draw.clear();
    k->keptAt = now;
    k->convention = convention ? convention : head.convention;
    if (!g_convention)
        g_convention = k->convention;
    return true;
}

}  // namespace gunhost
